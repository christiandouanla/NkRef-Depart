#include "regles/Grille.h"
#include "regles/Objets.h"

namespace pluie {
	Partie::Partie(uint32 g) : graine(g) {
		// Le quartier descend vers le bas de l'ecran.
		for (int32 y = 0; y < HAUTEUR; ++y)
			for (int32 x = 0; x < LARGEUR; ++x)
				c[y * LARGEUR + x].sol = (HAUTEUR - y) * 3 + static_cast<int32>(Hasard(3));
		for (int32 y = 5; y < HAUTEUR - 1; y += 4)
			for (int32 x = 3; x < LARGEUR - 2; x += 4) {
				c[y * LARGEUR + x].maison = true;
				++maisons;
			}
		for (int32 x = 2; x < LARGEUR; x += 5) Ajouter(new Caniveau(x, HAUTEUR - 1));
	}

	Partie::~Partie() {
		for (size_t i = 0; i < objets.Size(); ++i) delete objets[i];
	}

	void Partie::Ajouter(ObjetTerrain *o) {
		o->Poser(*this);
		objets.PushBack(o);
	}

	uint32 Partie::Hasard(uint32 n) {
		graine = graine * 1103515245u + 12345u;
		return (graine >> 16) % n;
	}

	ObjetTerrain *Partie::ObjetEn(int32 x, int32 y) const {
		for (size_t i = 0; i < objets.Size(); ++i)
			if (objets[i]->X() == x && objets[i]->Y() == y) return objets[i];
		return nullptr;
	}

	bool Partie::Agir(Outil o, int32 x, int32 y) {
		if (x < 0 || y < 0 || x >= LARGEUR || y >= HAUTEUR || Resultat() != Etat::EN_COURS) return false;
		ObjetTerrain *present = ObjetEn(x, y);
		if (o == Outil::DEBOUCHER) {
			Caniveau *cn = dynamic_cast<Caniveau *>(present);
			if (!cn || !cn->Bouche()) return false;
			cn->Deboucher();
			return true;
		}
		if (present || c[y * LARGEUR + x].maison) return false;
		if (o == Outil::RIGOLE) {
			if (c[y * LARGEUR + x].sol < 4) return false;
			Ajouter(new Rigole(x, y));
			return true;
		}
		if (sacs == 0) return false;
		--sacs;
		Ajouter(new Sac(x, y));
		return true;
	}

	void Partie::Ecouler() {
		int32 delta[CASES] = {};
		const int32 dx[4] = {0, -1, 1, 0};
		const int32 dy[4] = {1, 0, 0, -1};
		for (int32 i = 0; i < CASES; ++i) {
			int32 reste = c[i].eau;
			for (int32 d = 0; d < 4 && reste > 0; ++d) {
				const int32 x = i % LARGEUR + dx[d], y = i / LARGEUR + dy[d];
				if (x < 0 || y < 0 || x >= LARGEUR || y >= HAUTEUR) continue;
				const int32 j = y * LARGEUR + x;
				const int32 ecart = (c[i].sol + c[i].eau) - (c[j].sol + c[j].eau);
				if (ecart < 2) continue;
				int32 q = ecart / 4 > 0 ? ecart / 4 : 1;
				if (q > reste) q = reste;
				reste -= q;
				delta[i] -= q;
				delta[j] += q;
			}
		}
		for (int32 i = 0; i < CASES; ++i) c[i].eau += delta[i];
	}

	void Partie::Pas() {
		if (Resultat() != Etat::EN_COURS) return;
		++pas;
		const int32 gouttes = (pas > DUREE / 3 && pas < 2 * DUREE / 3) ? 70 : 35;
		for (int32 n = 0; n < gouttes; ++n) {
			c[Hasard(CASES)].eau += 1;
			++tombee;
		}
		// Les ordures bouchent un caniveau.
		if (pas % 12 == 0) {
			Caniveau *cn = dynamic_cast<Caniveau *>(ObjetEn(2 + 5 * static_cast<int32>(Hasard(4)), HAUTEUR - 1));
			if (cn) cn->Boucher();
		}
		for (int32 s = 0; s < 3; ++s) Ecouler();
		// Les objets agissent, puis ceux qui sont finis sont detruits.
		for (size_t i = 0; i < objets.Size(); ++i) objets[i]->Pas(*this);
		for (size_t i = 0; i < objets.Size();) {
			if (objets[i]->Termine()) {
				objets[i]->Retirer(*this);
				delete objets[i];
				objets.Erase(objets.Begin() + i);
			} else {
				++i;
			}
		}
		for (int32 i = 0; i < CASES; ++i)
			if (c[i].maison && !c[i].inondee && c[i].eau >= SEUIL) {
				c[i].inondee = true;
				++perdues;
			}
	}

	Etat Partie::Resultat() const {
		if (perdues * 2 > maisons) return Etat::DEFAITE;
		return pas >= DUREE ? Etat::VICTOIRE : Etat::EN_COURS;
	}

	int32 Partie::EauAuSol() const {
		int32 t = 0;
		for (int32 i = 0; i < CASES; ++i) t += c[i].eau;
		return t;
	}
}

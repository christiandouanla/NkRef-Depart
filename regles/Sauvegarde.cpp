#include "regles/Sauvegarde.h"
#include "regles/Objets.h"
#include "NKFileSystem/NkFile.h"
#include "NKCore/Text/NkSnprintf.h"

namespace pluie {
	using namespace nkentseu;

	namespace {
		const uint8 MAGIE_PARTIE[4] = {'P', 'L', 'U', 'I'};
		const uint8 MAGIE_REGLAGES[4] = {'P', 'L', 'R', 'G'};

		uint32 Somme(const uint8 *d, size_t n) { // FNV-1a
			uint32 h = 2166136261u;
			for (size_t i = 0; i < n; ++i) { h ^= d[i]; h *= 16777619u; }
			return h;
		}

		void E32(NkVector<uint8> &o, int32 v) {
			for (int k = 0; k < 4; ++k) o.PushBack(static_cast<uint8>((static_cast<uint32>(v) >> (8 * k)) & 0xFF));
		}

		// Lecteur qui ne depasse jamais la fin du fichier : un fichier tronque n'est jamais lu "a moitie".
		struct Lecteur {
			const uint8 *d;
			size_t n, pos;
			bool ok;
			Lecteur(const uint8 *donnees, size_t taille) : d(donnees), n(taille), pos(0), ok(true) {}
			int32 L() {
				if (pos + 4 > n) { ok = false; return 0; }
				uint32 v = 0;
				for (int k = 0; k < 4; ++k) v |= static_cast<uint32>(d[pos + k]) << (8 * k);
				pos += 4;
				return static_cast<int32>(v);
			}
		};

		// Verifie la magie, la version et la somme de controle.
		Lecture Verifier(const NkVector<uint8> &e, const uint8 *magie, uint32 versionAttendue) {
			if (e.Size() < 16) return Lecture::CORROMPU;
			for (int i = 0; i < 4; ++i) if (e[i] != magie[i]) return Lecture::CORROMPU;
			Lecteur l(&e[0], e.Size());
			l.pos = 4;
			if (static_cast<uint32>(l.L()) != versionAttendue) return Lecture::VERSION_INCONNUE;
			const size_t fin = e.Size() - 4;
			Lecteur s(&e[0], e.Size());
			s.pos = fin;
			if (static_cast<uint32>(s.L()) != Somme(&e[0], fin)) return Lecture::CORROMPU;
			return Lecture::OK;
		}

		void Fermer(NkVector<uint8> &o) { // ajoute la somme de controle de tout ce qui precede
			const uint32 h = Somme(&o[0], o.Size());
			E32(o, static_cast<int32>(h));
		}

		struct Objet { int32 type, x, y, sig; };
	}

	void Sauvegarde::Encoder(const Partie &p, NkVector<uint8> &o) {
		o.Clear();
		for (int i = 0; i < 4; ++i) o.PushBack(MAGIE_PARTIE[i]);
		E32(o, static_cast<int32>(VERSION_PARTIE));
		E32(o, p.pas); E32(o, p.tombee); E32(o, p.evacuee); E32(o, p.sacs);
		E32(o, p.maisons); E32(o, p.perdues); E32(o, static_cast<int32>(p.graine)); E32(o, p.fini ? 1 : 0);
		for (int32 i = 0; i < CASES; ++i) {
			E32(o, p.c[i].sol);
			E32(o, p.c[i].eau);
			E32(o, (p.c[i].maison ? 1 : 0) | (p.c[i].inondee ? 2 : 0));
		}
		E32(o, static_cast<int32>(p.objets.Size()));
		for (size_t i = 0; i < p.objets.Size(); ++i) {
			const char t = p.objets[i]->Nom()[0];
			E32(o, t == 'R' ? 0 : (t == 'S' ? 1 : 2));
			E32(o, p.objets[i]->X());
			E32(o, p.objets[i]->Y());
			E32(o, p.objets[i]->Signature());
		}
		Fermer(o);
	}

	Lecture Sauvegarde::Decoder(const NkVector<uint8> &e, Partie &p) {
		const Lecture v = Verifier(e, MAGIE_PARTIE, VERSION_PARTIE);
		if (v != Lecture::OK) return v;
		// On lit tout dans des variables locales : la partie n'est touchee que si le fichier est entierement valide.
		Lecteur l(&e[0], e.Size() - 4);
		l.pos = 8;
		const int32 pas = l.L(), tombee = l.L(), evacuee = l.L(), sacs = l.L();
		const int32 maisons = l.L(), perdues = l.L(), graine = l.L(), fini = l.L();
		Case cases[CASES];
		for (int32 i = 0; i < CASES; ++i) {
			cases[i].sol = l.L();
			cases[i].eau = l.L();
			const int32 f = l.L();
			cases[i].maison = (f & 1) != 0;
			cases[i].inondee = (f & 2) != 0;
		}
		const int32 nb = l.L();
		if (!l.ok || nb < 0 || nb > CASES || pas < 0 || pas > DUREE + 1) return Lecture::CORROMPU;
		Objet objets[CASES];
		for (int32 i = 0; i < nb; ++i) {
			objets[i].type = l.L(); objets[i].x = l.L(); objets[i].y = l.L(); objets[i].sig = l.L();
			if (objets[i].type < 0 || objets[i].type > 2 || objets[i].x < 0 || objets[i].x >= LARGEUR ||
				objets[i].y < 0 || objets[i].y >= HAUTEUR) return Lecture::CORROMPU;
		}
		if (!l.ok || l.pos != e.Size() - 4) return Lecture::CORROMPU;

		for (size_t i = 0; i < p.objets.Size(); ++i) delete p.objets[i];
		p.objets.Clear();
		p.evenements.Clear();
		for (int32 i = 0; i < CASES; ++i) p.c[i] = cases[i];
		p.pas = pas; p.tombee = tombee; p.evacuee = evacuee; p.sacs = sacs;
		p.maisons = maisons; p.perdues = perdues; p.graine = static_cast<uint32>(graine); p.fini = fini != 0;
		for (int32 i = 0; i < nb; ++i) {
			ObjetTerrain *o = objets[i].type == 0 ? static_cast<ObjetTerrain *>(new Rigole(objets[i].x, objets[i].y))
							  : objets[i].type == 1 ? static_cast<ObjetTerrain *>(new Sac(objets[i].x, objets[i].y))
													: static_cast<ObjetTerrain *>(new Caniveau(objets[i].x, objets[i].y));
			o->Restaurer(objets[i].sig);
			p.objets.PushBack(o);
		}
		return Lecture::OK;
	}

	static void Nom(char *tampon, size_t taille, const char *chemin, const char *suffixe) {
		NkSnprintf(tampon, taille, "%s%s", chemin, suffixe);
	}

	bool Sauvegarde::Ecrire(const Partie &p, const char *chemin) {
		char tmp[300], bak[300];
		Nom(tmp, sizeof(tmp), chemin, ".tmp");
		Nom(bak, sizeof(bak), chemin, ".bak");
		NkVector<uint8> octets;
		Encoder(p, octets);
		if (!NkFile::WriteAllBytes(tmp, octets)) return false;   // 1. le nouveau fichier, complet, a cote
		if (NkFile::Exists(bak)) NkFile::Delete(bak);
		if (NkFile::Exists(chemin)) NkFile::Move(chemin, bak);   // 2. l'ancien devient la copie de secours
		return NkFile::Move(tmp, chemin);                         // 3. le nouveau prend sa place
	}

	static Lecture LireUn(const char *chemin, Partie &p) {
		if (!NkFile::Exists(chemin)) return Lecture::ABSENT;
		NkVector<uint8> octets = NkFile::ReadAllBytes(chemin);
		return Sauvegarde::Decoder(octets, p);
	}

	Lecture Sauvegarde::Charger(const char *chemin, Partie &p) {
		char tmp[300], bak[300];
		Nom(tmp, sizeof(tmp), chemin, ".tmp");
		Nom(bak, sizeof(bak), chemin, ".bak");
		const char *ordre[3] = {chemin, tmp, bak};
		Lecture pire = Lecture::ABSENT;
		for (int i = 0; i < 3; ++i) {
			const Lecture r = LireUn(ordre[i], p);
			if (r == Lecture::OK) return r;
			if (r != Lecture::ABSENT) pire = r;
		}
		return pire;
	}

	bool Sauvegarde::Existe(const char *chemin) {
		Partie essai;
		return Charger(chemin, essai) == Lecture::OK;
	}

	void Sauvegarde::Effacer(const char *chemin) {
		char tmp[300], bak[300];
		Nom(tmp, sizeof(tmp), chemin, ".tmp");
		Nom(bak, sizeof(bak), chemin, ".bak");
		if (NkFile::Exists(chemin)) NkFile::Delete(chemin);
		if (NkFile::Exists(tmp)) NkFile::Delete(tmp);
		if (NkFile::Exists(bak)) NkFile::Delete(bak);
	}

	bool Sauvegarde::EcrireReglages(const Reglages &r, const char *chemin) {
		NkVector<uint8> o;
		for (int i = 0; i < 4; ++i) o.PushBack(MAGIE_REGLAGES[i]);
		E32(o, static_cast<int32>(VERSION_REGLAGES));
		E32(o, r.volume); E32(o, r.muet ? 1 : 0); E32(o, r.meilleur);
		Fermer(o);
		return NkFile::WriteAllBytes(chemin, o);
	}

	Lecture Sauvegarde::LireReglages(const char *chemin, Reglages &r) {
		if (!NkFile::Exists(chemin)) return Lecture::ABSENT;
		NkVector<uint8> e = NkFile::ReadAllBytes(chemin);
		const Lecture v = Verifier(e, MAGIE_REGLAGES, VERSION_REGLAGES);
		if (v != Lecture::OK) return v;
		Lecteur l(&e[0], e.Size() - 4);
		l.pos = 8;
		const int32 vol = l.L(), muet = l.L(), meilleur = l.L();
		if (!l.ok || vol < 0 || vol > 100 || meilleur < 0) return Lecture::CORROMPU;
		r.volume = vol; r.muet = muet != 0; r.meilleur = meilleur;
		return Lecture::OK;
	}
}

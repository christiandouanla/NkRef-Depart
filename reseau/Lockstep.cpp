#include "reseau/Lockstep.h"

namespace pluie {
	namespace {
		// Format des messages (tout en octets, petit-boutiste) :
		//   PAS       : 1, cible(4), n(1), puis n x [joueur(1) outil(1) x(4) y(4)]
		//   EMPREINTE : 2, pas(4), hash(4)
		void Ecrire32(uint8 *&p, int32 v) {
			for (int k = 0; k < 4; ++k) *p++ = static_cast<uint8>((static_cast<uint32>(v) >> (8 * k)) & 0xFF);
		}
		int32 Lire32(const uint8 *&p) {
			uint32 v = 0;
			for (int k = 0; k < 4; ++k) v |= static_cast<uint32>(*p++) << (8 * k);
			return static_cast<int32>(v);
		}
	}

	void Lockstep::Proposer(Outil o, int32 x, int32 y) {
		if (mNbFile >= MAX_ACTIONS) return;
		Action a;
		a.joueur = mId;
		a.outil = static_cast<uint8>(o);
		a.x = x;
		a.y = y;
		mFile[mNbFile++] = a;
	}

	void Lockstep::EnvoyerPaquet(Transport &t, const Paquet &p) {
		uint8 buf[6 + MAX_ACTIONS * 10];
		uint8 *w = buf;
		*w++ = 1;
		Ecrire32(w, p.cible);
		*w++ = static_cast<uint8>(p.n);
		for (int32 i = 0; i < p.n; ++i) {
			*w++ = p.a[i].joueur;
			*w++ = p.a[i].outil;
			Ecrire32(w, p.a[i].x);
			Ecrire32(w, p.a[i].y);
		}
		t.Envoyer(buf, static_cast<uint32>(w - buf));
	}

	void Lockstep::EnvoyerEmpreinte(Transport &t, int32 pas, uint32 h) {
		uint8 buf[9];
		uint8 *w = buf;
		*w++ = 2;
		Ecrire32(w, pas);
		Ecrire32(w, static_cast<int32>(h));
		t.Envoyer(buf, 9);
	}

	void Lockstep::ComparerEmpreintes(int32 pas) {
		const int32 i = pas % RING;
		if (mHashMienPas[i] == pas && mHashLeurPas[i] == pas && mHashMien[i] != mHashLeur[i]) mDiverge = true;
	}

	void Lockstep::Lire(Transport &t) {
		uint8 buf[256];
		for (;;) {
			const uint32 n = t.Recevoir(buf, sizeof(buf));
			if (n == 0) return;
			const uint8 *r = buf;
			const uint8 type = *r++;
			if (type == 1 && n >= 6) {
				Paquet p;
				p.cible = Lire32(r);
				p.n = *r++;
				if (p.n > MAX_ACTIONS || n < static_cast<uint32>(6 + p.n * 10)) continue;
				for (int32 i = 0; i < p.n; ++i) {
					p.a[i].joueur = *r++;
					p.a[i].outil = *r++;
					p.a[i].x = Lire32(r);
					p.a[i].y = Lire32(r);
				}
				// Un doublon (message renvoye) ou un paquet trop ancien est ignore.
				if (p.cible >= mJeu.pas && p.cible < mJeu.pas + RING) mLeurs[p.cible % RING] = p;
			} else if (type == 2 && n >= 9) {
				const int32 pas = Lire32(r);
				const uint32 h = static_cast<uint32>(Lire32(r));
				mHashLeur[pas % RING] = h;
				mHashLeurPas[pas % RING] = pas;
				ComparerEmpreintes(pas);
			}
		}
	}

	bool Lockstep::Avancer(Transport &t) {
		if (!mInit) {
			for (int32 i = 0; i < RING; ++i) mHashMienPas[i] = mHashLeurPas[i] = -1;
			mInit = true;
		}
		// 1. Envoyer nos paquets pour toutes les cibles jusqu'a pas + DELAI.
		while (mEnvoye < mJeu.pas + DELAI) {
			++mEnvoye;
			Paquet &p = mMiens[mEnvoye % RING];
			p = Paquet();
			p.cible = mEnvoye;
			if (mEnvoye == mJeu.pas + DELAI) { // les actions du moment visent le pas pas + DELAI
				for (int32 i = 0; i < mNbFile; ++i) p.a[p.n++] = mFile[i];
				mNbFile = 0;
			}
			EnvoyerPaquet(t, p);
		}
		// 2. Lire ce que l'autre a envoye.
		Lire(t);
		// 3. Pouvons-nous jouer le pas courant ? Il faut le paquet de l'autre.
		const int32 cible = mJeu.pas;
		const Paquet &leur = mLeurs[cible % RING];
		if (leur.cible != cible) {
			// Un message a pu se perdre : on renvoie de temps en temps nos paquets en attente.
			// L'autre machine peut etre en retard de DELAI pas : on renvoie aussi les paquets deja joues chez nous.
			if (++mBloque % 5 == 0)
				for (int32 c = (cible - DELAI - 1 > 0 ? cible - DELAI - 1 : 0); c <= mEnvoye; ++c) {
					EnvoyerPaquet(t, mMiens[c % RING]);
					++mRenvois;
				}
			return false;
		}
		mBloque = 0;
		const Paquet &mien = mMiens[cible % RING];
		// 4. Memes actions, dans le meme ordre sur les deux machines : l'hote d'abord.
		const Paquet &premier = (mId == 0) ? mien : leur;
		const Paquet &second = (mId == 0) ? leur : mien;
		for (int32 i = 0; i < premier.n; ++i)
			mJeu.Agir(static_cast<Outil>(premier.a[i].outil), premier.a[i].x, premier.a[i].y);
		for (int32 i = 0; i < second.n; ++i)
			mJeu.Agir(static_cast<Outil>(second.a[i].outil), second.a[i].x, second.a[i].y);
		mJeu.Pas();
		mLeurs[cible % RING].cible = -1;
		// 5. Tous les 10 pas, on compare l'empreinte de l'etat.
		if (mJeu.pas % PERIODE_EMPREINTE == 0) {
			const uint32 h = mJeu.Empreinte();
			mHashMien[mJeu.pas % RING] = h;
			mHashMienPas[mJeu.pas % RING] = mJeu.pas;
			EnvoyerEmpreinte(t, mJeu.pas, h);
			ComparerEmpreintes(mJeu.pas);
		}
		return true;
	}
}

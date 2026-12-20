#pragma once
#include "reseau/Lockstep.h"

// Deux tuyaux en memoire pour tester la synchronisation sans reseau.
// Un tuyau peut perdre des messages (tirage reproductible) pour prouver
// qu'un message perdu ne fait pas diverger les deux parties.
namespace pluie {
	struct File {
		uint8 d[512][96];
		uint32 t[512];
		int32 debut = 0, fin = 0;
	};

	class TuyauMemoire : public Transport {
	public:
		TuyauMemoire(File *envoi, File *reception, int32 pertePourCent, uint32 graine)
			: mE(envoi), mR(reception), mPerte(pertePourCent), mG(graine) {}
		bool Envoyer(const uint8 *data, uint32 taille) override {
			mG = mG * 1103515245u + 12345u;
			if (static_cast<int32>((mG >> 16) % 100) < mPerte) return true; // message perdu
			const int32 i = mE->fin % 512;
			for (uint32 k = 0; k < taille && k < 96; ++k) mE->d[i][k] = data[k];
			mE->t[i] = taille;
			++mE->fin;
			return true;
		}
		uint32 Recevoir(uint8 *tampon, uint32 max) override {
			if (mR->debut >= mR->fin) return 0;
			const int32 i = mR->debut++ % 512;
			const uint32 n = mR->t[i] < max ? mR->t[i] : max;
			for (uint32 k = 0; k < n; ++k) tampon[k] = mR->d[i][k];
			return n;
		}
	private:
		File *mE, *mR;
		int32 mPerte;
		uint32 mG;
	};
}

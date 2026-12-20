#pragma once
#include "reseau/Lockstep.h"
#include "NKNetwork/NKNetwork.h"

// Le vrai reseau local, par NKNetwork : une machine accueille, l'autre rejoint par son adresse.
namespace pluie {
	class LienReseau : public Transport {
	public:
		LienReseau();
		~LienReseau();
		bool Heberger(nkentseu::uint16 port);
		bool Rejoindre(const char *adresse, nkentseu::uint16 port);
		void Fermer();
		bool Connecte() const;
		bool EstHote() const { return mHote; }

		bool Envoyer(const uint8 *data, uint32 taille) override;
		uint32 Recevoir(uint8 *tampon, uint32 max) override;

		// Mesures pour MESURES.md : latence aller-retour (ms) et octets envoyes depuis le debut.
		float RttMs() const;
		nkentseu::uint64 OctetsEnvoyes() const;

	private:
		void Pomper();
		nkentseu::net::NkConnectionManager mGestionnaire;
		nkentseu::net::NkPeerId mAutre;
		nkentseu::NkVector<nkentseu::net::NkReceiveMsg> mRecus;
		size_t mLecture = 0;
		bool mHote = false;
		bool mActif = false;
		nkentseu::uint64 mOctets = 0;
	};
}

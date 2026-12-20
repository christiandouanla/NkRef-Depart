#include "reseau/Lien.h"

namespace pluie {
	using namespace nkentseu;
	using namespace nkentseu::net;

	LienReseau::LienReseau() {}
	LienReseau::~LienReseau() { Fermer(); }

	bool LienReseau::Heberger(uint16 port) {
		NkSocket::PlatformInit();
		mHote = true;
		mActif = mGestionnaire.StartServer(port, 2) == NkNetResult::NK_NET_OK;
		return mActif;
	}

	bool LienReseau::Rejoindre(const char *adresse, uint16 port) {
		NkSocket::PlatformInit();
		mHote = false;
		mAutre.value = 1; // convention du kit : le serveur est le pair 1
		mActif = mGestionnaire.Connect(NkAddress(adresse, port)) == NkNetResult::NK_NET_OK;
		return mActif;
	}

	void LienReseau::Fermer() {
		if (!mActif) return;
		mGestionnaire.Shutdown();
		mActif = false;
	}

	bool LienReseau::Connecte() const {
		return mActif && mGestionnaire.ConnectedPeerCount() > 0;
	}

	bool LienReseau::Envoyer(const uint8 *data, uint32 taille) {
		if (!Connecte()) return false;
		mOctets += taille; // volume envoye par notre jeu (messages, sans les en-tetes du reseau)
		if (mHote) return mGestionnaire.Broadcast(data, taille) == NkNetResult::NK_NET_OK;
		return mGestionnaire.SendTo(mAutre, data, taille) == NkNetResult::NK_NET_OK;
	}

	void LienReseau::Pomper() {
		if (mLecture >= mRecus.Size()) {
			mRecus.Clear();
			mLecture = 0;
			mGestionnaire.DrainAll(mRecus);
		}
	}

	uint32 LienReseau::Recevoir(uint8 *tampon, uint32 max) {
		if (!mActif) return 0;
		Pomper();
		if (mLecture >= mRecus.Size()) return 0;
		const NkReceiveMsg &m = mRecus[mLecture++];
		if (mHote && !mAutre.IsValid()) mAutre = m.from; // l'hote apprend l'identifiant de l'invite
		const uint32 n = m.size < max ? m.size : max;
		for (uint32 i = 0; i < n; ++i) tampon[i] = m.data[i];
		return n;
	}

	float LienReseau::RttMs() const {
		NkConnectionStats s;
		if (!mActif) return 0.f;
		// Le client interroge le serveur ; l'hote interroge le premier pair connecte.
		return mGestionnaire.GetConnectionStats(mAutre, s) ? s.rttMs : 0.f;
	}

	uint64 LienReseau::OctetsEnvoyes() const {
		return mOctets;
	}
}

#include "son/Sons.h"
#include "NKAudio/NkAudio.h"
#include "NKCore/Text/NkSnprintf.h"

namespace pluie {
	using namespace nkentseu;
	using namespace nkentseu::audio;

	enum Son { PLUIE, TONNERRE, CREUSER, SAC, DEBOUCHER, ALERTE, INONDEE, VICTOIRE, DEFAITE, MUSIQUE, NB };
	static const char *NOMS[NB] = {"pluie", "tonnerre", "creuser", "sac", "deboucher",
								   "alerte", "inondee", "victoire", "defaite", "musique"};

	struct Sons::Impl {
		AudioSample ech[NB];
		AudioHandle pluie = AUDIO_HANDLE_INVALID;
		AudioHandle musique = AUDIO_HANDLE_INVALID;
	};

	Sons::Sons() : mImpl(new Impl()) {}

	Sons::~Sons() {
		if (mActif) {
			AudioEngine::Instance().StopAll();
			for (int i = 0; i < NB; ++i) AudioLoader::Free(mImpl->ech[i]);
			AudioEngine::Instance().Shutdown();
		}
		delete mImpl;
	}

	bool Sons::Init(const char *dossier) {
		AudioEngine &moteur = AudioEngine::Instance();
		if (!moteur.Initialize()) return false;
		for (int i = 0; i < NB; ++i) {
			char chemin[256];
			NkSnprintf(chemin, sizeof(chemin), "%s/%s.wav", dossier, NOMS[i]);
			mImpl->ech[i] = AudioLoader::Load(chemin);
			if (!mImpl->ech[i].IsValid()) { moteur.Shutdown(); return false; }
		}
		mActif = true;
		VoiceParams fond;
		fond.looping = true;
		fond.volume = 0.4f;
		mImpl->pluie = moteur.Play(mImpl->ech[PLUIE], fond);
		fond.volume = 0.25f;
		fond.bus = "Music";
		mImpl->musique = moteur.Play(mImpl->ech[MUSIQUE], fond);
		Volume(mVolume);
		return true;
	}

	void Sons::Jouer(Ev e) {
		if (!mActif) return;
		Son s;
		switch (e) {
			case Ev::POSE_RIGOLE: s = CREUSER; break;
			case Ev::POSE_SAC: s = SAC; break;
			case Ev::DEBOUCHE: s = DEBOUCHER; break;
			case Ev::CANIVEAU_BOUCHE: s = ALERTE; break;
			case Ev::MAISON_INONDEE: s = INONDEE; break;
			case Ev::SAC_EMPORTE: s = CREUSER; break;
			case Ev::TONNERRE: s = TONNERRE; break;
			case Ev::VICTOIRE: s = VICTOIRE; break;
			default: s = DEFAITE; break;
		}
		VoiceParams p;
		p.volume = 0.9f;
		AudioEngine::Instance().Play(mImpl->ech[s], p);
	}

	void Sons::Intensite(int32 gouttes) {
		if (!mActif) return;
		AudioEngine::Instance().SetVolume(mImpl->pluie, gouttes >= 70 ? 0.7f : 0.35f);
	}

	void Sons::Volume(float v) {
		mVolume = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		if (mActif) AudioEngine::Instance().SetMasterVolume(mMuet ? 0.f : mVolume);
	}

	void Sons::Muet(bool m) {
		mMuet = m;
		if (mActif) AudioEngine::Instance().SetMasterVolume(mMuet ? 0.f : mVolume);
	}
}

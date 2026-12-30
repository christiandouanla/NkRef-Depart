#include "calcul/FilDeCalcul.h"
#include "NKThreading/NkScopedLock.h"
#include "NKTime/NkChrono.h"

namespace pluie {
	using namespace nkentseu;
	using namespace nkentseu::threading;

	FilDeCalcul::FilDeCalcul(Simulation *s, int32 periodeMs) : mSim(s), mPeriode(periodeMs) {
		Photographier(mSim->Jeu(), mVue); // l'ecran a une image des le premier tour
	}

	FilDeCalcul::~FilDeCalcul() {
		Arreter();
		delete mSim;
	}

	void FilDeCalcul::Demarrer() {
		if (mTourne) return;
		mArret = false;
		mTourne = true;
		mFil = NkThread([this](void *) { Boucle(); });
	}

	void FilDeCalcul::Arreter() {
		if (!mTourne) return;
		{
			threading::NkScopedLock<threading::NkMutex> l(mVerrou);
			mArret = true;
		}
		mFil.Join();
		mTourne = false;
	}

	void FilDeCalcul::Pause(bool p) {
		threading::NkScopedLock<threading::NkMutex> l(mVerrou);
		mPause = p;
	}

	void FilDeCalcul::Proposer(Outil o, int32 x, int32 y) {
		threading::NkScopedLock<threading::NkMutex> l(mVerrou);
		if (mNbAttente >= 64) return;
		Action a;
		a.outil = static_cast<uint8>(o);
		a.x = x;
		a.y = y;
		mAttente[mNbAttente++] = a;
	}

	void FilDeCalcul::Lire(Vue &v, Infos &infos, NkVector<Evenement> &evenements) {
		threading::NkScopedLock<threading::NkMutex> l(mVerrou);
		v = mVue;
		infos = mInfos;
		for (size_t i = 0; i < mEvenements.Size(); ++i) evenements.PushBack(mEvenements[i]);
		mEvenements.Clear();
	}

	// Photographie la partie, puis la publie : le verrou n'est tenu que le temps de copier.
	void FilDeCalcul::Publier() {
		Vue v;
		Photographier(mSim->Jeu(), v);
		Partie &j = mSim->Jeu();
		Infos in;
		mSim->Mesures(in.rttMs, in.octets);
		in.diverge = mSim->Diverge();
		threading::NkScopedLock<threading::NkMutex> l(mVerrou);
		in.pasFaits = j.pas;
		mVue = v;
		mInfos = in;
		for (size_t i = 0; i < j.evenements.Size(); ++i) mEvenements.PushBack(j.evenements[i]);
		j.evenements.Clear();
	}

	void FilDeCalcul::Boucle() {
		NkChrono horloge;
		float64 derniere = horloge.Elapsed().ToMilliseconds();
		float64 cumul = 0.0;
		for (;;) {
			Action file[64];
			int32 n = 0;
			bool pause;
			{
				threading::NkScopedLock<threading::NkMutex> l(mVerrou);
				if (mArret) return;
				for (int32 i = 0; i < mNbAttente; ++i) file[n++] = mAttente[i];
				mNbAttente = 0;
				pause = mPause;
			}
			const float64 maintenant = horloge.Elapsed().ToMilliseconds();
			float64 dt = maintenant - derniere;
			derniere = maintenant;
			if (dt > 1000.0) dt = 1000.0;
			bool change = false;
			for (int32 i = 0; i < n; ++i)
				change = mSim->Proposer(static_cast<Outil>(file[i].outil), file[i].x, file[i].y) || change;
			if (!pause) cumul += dt;
			if (cumul >= mPeriode) {
				if (mSim->Avancer()) {
					cumul -= mPeriode;
					if (mObs) mObs->ApresPas(mSim->Jeu());
					change = true;
				} else if (cumul > 2 * mPeriode) {
					cumul = 2 * mPeriode; // on attend l'autre machine sans rattraper ensuite
				}
			}
			if (change) Publier();
			NkChrono::SleepMilliseconds(2);
		}
	}
}

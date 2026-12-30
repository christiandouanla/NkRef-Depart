#pragma once
#include "regles/Vue.h"
#include "reseau/Lien.h"
#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"

// Le calcul de l'eau dans un fil a part : l'ecran ne l'attend jamais.
// Le fil possede la vraie partie ; l'ecran ne voit que des photographies (Vue).
namespace pluie {
	// Ce que le fil fait avancer : une partie seule, ou deux parties synchronisees.
	class Simulation {
	public:
		virtual ~Simulation() {}
		virtual bool Avancer() = 0;                       // true : la partie a avance d'un pas
		virtual Partie &Jeu() = 0;
		virtual bool Proposer(Outil o, int32 x, int32 y) = 0; // true : l'etat a change tout de suite
		virtual bool Diverge() const { return false; }
		virtual void Mesures(float &, nkentseu::uint64 &) {}
	};

	class SimulationSolo : public Simulation {
	public:
		explicit SimulationSolo(Partie *p) : mJeu(p) {}
		~SimulationSolo() { delete mJeu; }
		bool Avancer() override {
			if (mJeu->Resultat() != Etat::EN_COURS) return false; // partie finie : plus rien a calculer
			mJeu->Pas();
			return true;
		}
		Partie &Jeu() override { return *mJeu; }
		bool Proposer(Outil o, int32 x, int32 y) override { return mJeu->Agir(o, x, y); }
	private:
		Partie *mJeu;
	};

	class SimulationReseau : public Simulation {
	public:
		SimulationReseau(Lockstep *l, LienReseau *lien) : mLock(l), mLien(lien) {}
		~SimulationReseau() { delete mLock; }
		bool Avancer() override {
			if (mLock->Jeu().Resultat() != Etat::EN_COURS) return false;
			return mLock->Avancer(*mLien);
		}
		Partie &Jeu() override { return mLock->Jeu(); }
		bool Proposer(Outil o, int32 x, int32 y) override { mLock->Proposer(o, x, y); return false; }
		bool Diverge() const override { return mLock->Diverge(); }
		void Mesures(float &rtt, nkentseu::uint64 &octets) override { rtt = mLien->RttMs(); octets = mLien->OctetsEnvoyes(); }
	private:
		Lockstep *mLock;
		LienReseau *mLien;
	};

	// Appele par le fil apres chaque pas (par exemple pour sauvegarder).
	class Observateur {
	public:
		virtual ~Observateur() {}
		virtual void ApresPas(const Partie &p) = 0;
	};

	struct Infos {
		float rttMs = 0.f;
		nkentseu::uint64 octets = 0;
		bool diverge = false;
		int32 pasFaits = 0;
	};

	class FilDeCalcul {
	public:
		// Prend la propriete de la simulation. periodeMs : duree d'un pas (500 dans le jeu).
		FilDeCalcul(Simulation *s, int32 periodeMs = 500);
		~FilDeCalcul();
		void Observer(Observateur *o) { mObs = o; }
		void Demarrer();
		void Arreter();
		void Pause(bool p);
		void Proposer(Outil o, int32 x, int32 y);          // appelable depuis l'ecran
		// Copie la derniere photographie et les evenements arrives depuis le dernier appel.
		void Lire(Vue &v, Infos &infos, nkentseu::NkVector<Evenement> &evenements);

	private:
		void Boucle();
		void Publier();

		Simulation *mSim;
		int32 mPeriode;
		Observateur *mObs = nullptr;
		nkentseu::threading::NkThread mFil;
		nkentseu::threading::NkMutex mVerrou;
		// Tout ce qui suit est protege par mVerrou :
		Vue mVue;
		Infos mInfos;
		nkentseu::NkVector<Evenement> mEvenements;
		Action mAttente[64];
		int32 mNbAttente = 0;
		bool mArret = false, mPause = false, mTourne = false;
	};
}

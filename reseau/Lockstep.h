#pragma once
#include "regles/Grille.h"

// Synchronisation des deux joueurs : on ne s'envoie que les ACTIONS, jamais l'etat de l'eau.
// Chaque machine calcule la meme partie parce que la logique est en entiers,
// a pas fixe, avec la meme graine, et qu'elle applique les memes actions au meme pas.
namespace pluie {
	using nkentseu::uint8;

	// Un tuyau d'octets : un vrai reseau (reseau/Lien.h) ou une memoire pour les tests.
	class Transport {
	public:
		virtual ~Transport() {}
		virtual bool Envoyer(const uint8 *data, uint32 taille) = 0;
		virtual uint32 Recevoir(uint8 *tampon, uint32 max) = 0; // 0 : rien a lire
	};

	struct Action {
		uint8 joueur = 0;   // 0 : l'hote, 1 : l'invite
		uint8 outil = 0;
		int32 x = 0, y = 0;
	};

	class Lockstep {
	public:
		static constexpr int32 DELAI = 2;        // une action jouee au pas p s'applique au pas p + DELAI
		static constexpr int32 MAX_ACTIONS = 8;  // par joueur et par pas
		static constexpr int32 PERIODE_EMPREINTE = 10;

		Lockstep(uint8 monId, uint32 graine) : mId(monId), mJeu(graine) {}

		Partie &Jeu() { return mJeu; }
		const Partie &Jeu() const { return mJeu; }
		void Proposer(Outil o, int32 x, int32 y);
		// Tente d'avancer d'un pas. false : on attend encore l'autre machine.
		bool Avancer(Transport &t);
		bool Diverge() const { return mDiverge; }
		int32 PaquetsRenvoyes() const { return mRenvois; }

	private:
		struct Paquet {
			int32 cible = -1;
			int32 n = 0;
			Action a[MAX_ACTIONS];
		};
		static constexpr int32 RING = 64;

		void EnvoyerPaquet(Transport &t, const Paquet &p);
		void EnvoyerEmpreinte(Transport &t, int32 pas, uint32 h);
		void Lire(Transport &t);
		void ComparerEmpreintes(int32 pas);

		uint8 mId;
		Partie mJeu;
		Action mFile[MAX_ACTIONS];   // actions proposees, pas encore planifiees
		int32 mNbFile = 0;
		Paquet mMiens[RING];
		Paquet mLeurs[RING];
		int32 mEnvoye = -1;          // plus grande cible deja envoyee
		int32 mBloque = 0;
		int32 mRenvois = 0;
		uint32 mHashMien[RING] = {};
		int32 mHashMienPas[RING];
		uint32 mHashLeur[RING] = {};
		int32 mHashLeurPas[RING];
		bool mDiverge = false;
		bool mInit = false;
	};
}

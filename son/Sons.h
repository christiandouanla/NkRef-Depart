#pragma once
#include "regles/Evenements.h"

// Le son : lit les evenements de la logique et joue les bruitages.
// La logique n'appelle jamais le son ; c'est l'ecran qui lui passe les evenements.
namespace pluie {
	class Sons {
	public:
		Sons();
		~Sons();
		bool Init(const char *dossier);   // false : pas de peripherique audio, le jeu continue sans son
		void Jouer(Ev e);
		void Intensite(nkentseu::int32 gouttes); // volume de la pluie selon l'averse
		void Volume(float v);                    // 0 a 1
		float VolumeActuel() const { return mVolume; }
		void Muet(bool m);
		bool EstMuet() const { return mMuet; }
		bool Actif() const { return mActif; }
	private:
		struct Impl;
		Impl *mImpl;
		float mVolume = 0.7f;
		bool mMuet = false;
		bool mActif = false;
	};
}

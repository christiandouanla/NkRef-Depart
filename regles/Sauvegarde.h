#pragma once
#include "regles/Grille.h"

// Sauvegarde et reprise d'une partie, des reglages et du meilleur score.
// Le format est decrit dans FORMAT.md ; il porte un numero de version.
namespace pluie {
	using nkentseu::uint8;

	constexpr uint32 VERSION_PARTIE = 1;
	constexpr uint32 VERSION_REGLAGES = 1;

	enum class Lecture { OK, ABSENT, CORROMPU, VERSION_INCONNUE };

	struct Reglages {
		int32 volume = 70;      // 0 a 100
		bool muet = false;
		int32 meilleur = 0;     // meilleur score
	};

	class Sauvegarde {
	public:
		// En memoire (c'est ce que testent les tests console).
		static void Encoder(const Partie &p, nkentseu::NkVector<uint8> &sortie);
		static Lecture Decoder(const nkentseu::NkVector<uint8> &entree, Partie &p);

		// Sur disque. Ecrire n'abime jamais la sauvegarde precedente : on ecrit
		// d'abord un fichier ".tmp" complet, puis on le fait prendre la place de l'ancien.
		static bool Ecrire(const Partie &p, const char *chemin);
		// Essaie le fichier, puis ".tmp", puis ".bak" : le premier qui est valide gagne.
		static Lecture Charger(const char *chemin, Partie &p);
		static bool Existe(const char *chemin);   // une sauvegarde valide existe-t-elle ?
		static void Effacer(const char *chemin);

		static bool EcrireReglages(const Reglages &r, const char *chemin);
		static Lecture LireReglages(const char *chemin, Reglages &r);
	};
}

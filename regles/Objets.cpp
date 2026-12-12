#include "regles/Grille.h"
#include "regles/Objets.h"

namespace pluie {
	int32 ObjetTerrain::vivants = 0;

	void Rigole::Poser(Partie &p) { p.c[mY * LARGEUR + mX].sol -= 4; }
	void Sac::Poser(Partie &p) { p.c[mY * LARGEUR + mX].sol += 6; }
	void Sac::Retirer(Partie &p) { p.c[mY * LARGEUR + mX].sol -= 6; }

	void Caniveau::Pas(Partie &p) {
		Case &k = p.c[mY * LARGEUR + mX];
		if (mBouche) return;
		const int32 q = k.eau < 20 ? k.eau : 20;
		k.eau -= q;
		p.evacuee += q;
	}
}

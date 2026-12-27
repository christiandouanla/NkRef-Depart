#pragma once
#include "regles/Grille.h"

// Une photographie de la partie, copiable et sans pointeur : l'ecran la lit
// pendant que le fil de calcul continue de faire avancer la vraie partie.
namespace pluie {
	struct VueObjet {
		char type = ' ';   // 'R' rigole, 'S' sac, 'C' caniveau
		int32 x = 0, y = 0;
		bool bouche = false;
	};

	struct Vue {
		Case c[CASES];
		VueObjet objets[CASES];
		int32 nbObjets = 0;
		int32 pas = 0, tombee = 0, evacuee = 0, sacs = 0, maisons = 0, perdues = 0;
		int32 score = 0, intensite = 0;
		Etat etat = Etat::EN_COURS;

		const VueObjet *ObjetEn(int32 x, int32 y) const {
			for (int32 i = 0; i < nbObjets; ++i)
				if (objets[i].x == x && objets[i].y == y) return &objets[i];
			return nullptr;
		}
	};

	void Photographier(const Partie &p, Vue &v);
}

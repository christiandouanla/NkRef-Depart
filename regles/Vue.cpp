#include "regles/Vue.h"
#include "regles/Objets.h"

namespace pluie {
	void Photographier(const Partie &p, Vue &v) {
		for (int32 i = 0; i < CASES; ++i) v.c[i] = p.c[i];
		v.nbObjets = 0;
		for (size_t i = 0; i < p.objets.Size() && v.nbObjets < CASES; ++i) {
			VueObjet &o = v.objets[v.nbObjets++];
			o.type = p.objets[i]->Nom()[0];
			o.x = p.objets[i]->X();
			o.y = p.objets[i]->Y();
			const Caniveau *cn = dynamic_cast<const Caniveau *>(p.objets[i]);
			o.bouche = cn && cn->Bouche();
		}
		v.pas = p.pas; v.tombee = p.tombee; v.evacuee = p.evacuee; v.sacs = p.sacs;
		v.maisons = p.maisons; v.perdues = p.perdues;
		v.score = p.Score();
		v.intensite = p.Intensite();
		v.etat = p.Resultat();
	}
}

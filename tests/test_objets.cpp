#include "NKCore/Text/NkSortie.h"
#include "regles/Grille.h"
#include "regles/Objets.h"
using namespace pluie;
using nkentseu::NkPrintfSortie;

static int echecs = 0;
#define VERIFIER(cond, msg) do { if (!(cond)) { NkPrintfSortie("ECHEC : %s\n", msg); ++echecs; } } while (0)

static void TestObjetsSansFuite() {
	const int32 avant = ObjetTerrain::vivants;
	{
		Partie p(3);
		VERIFIER(ObjetTerrain::vivants > avant, "les caniveaux n'existent pas");
		VERIFIER(p.Agir(Outil::SAC, 4, 9), "pose du sac refusee");
		VERIFIER(p.Agir(Outil::RIGOLE, 5, 9), "creusage refuse");
		const int32 apres = ObjetTerrain::vivants;
		for (int i = 0; i < 55; ++i) p.Pas(); // le sac dure 50 pas
		VERIFIER(ObjetTerrain::vivants < apres, "le sac n'a pas ete detruit");
	}
	VERIFIER(ObjetTerrain::vivants == avant, "fuite d'objets");
}


int TestsObjets() {
	TestObjetsSansFuite();
	return echecs;
}

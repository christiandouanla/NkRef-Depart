#include "NKCore/Text/NkSortie.h"
#include "regles/Grille.h"
using namespace pluie;
using nkentseu::NkPrintfSortie;

static int echecs = 0;
#define VERIFIER(cond, msg) do { if (!(cond)) { NkPrintfSortie("ECHEC : %s\n", msg); ++echecs; } } while (0)

static void TestVolumeEtCopies() {
	Partie a(7), b(7);
	while (a.Resultat() == Etat::EN_COURS) {
		if (a.pas % 3 == 0) {
			a.Agir(Outil::RIGOLE, a.pas % LARGEUR, 4);
			b.Agir(Outil::RIGOLE, b.pas % LARGEUR, 4);
			a.Agir(Outil::SAC, (a.pas * 7) % LARGEUR, 9);
			b.Agir(Outil::SAC, (b.pas * 7) % LARGEUR, 9);
		}
		a.Pas();
		b.Pas();
		VERIFIER(a.EauAuSol() + a.evacuee == a.tombee, "volume non conserve");
		for (int32 i = 0; i < CASES; ++i)
			VERIFIER(a.c[i].eau == b.c[i].eau && a.c[i].sol == b.c[i].sol, "copies divergentes");
		if (echecs) return;
	}
	NkPrintfSortie("  partie : %d pas, maisons perdues %d/%d\n", a.pas, a.perdues, a.maisons);
}

static void TestVictoireDefaite() {
	Partie p(1);
	while (p.Resultat() == Etat::EN_COURS) p.Pas();
	VERIFIER(p.Resultat() != Etat::EN_COURS, "la partie ne se termine pas");
	VERIFIER(p.Score() >= 0, "score negatif");
	NkPrintfSortie("  sans action : %s\n", p.Resultat() == Etat::VICTOIRE ? "victoire" : "defaite");
}

int TestsObjets();  // tests/test_objets.cpp
int TestsReseau();  // tests/test_reseau.cpp

int TestsFil();     // tests/test_fil.cpp
int TestsSauvegarde(); // tests/test_sauvegarde.cpp


int main() {
	TestVolumeEtCopies();
	echecs += TestsObjets();
	echecs += TestsReseau();

	echecs += TestsFil();
	echecs += TestsSauvegarde();


	TestVictoireDefaite();
	if (echecs) { NkPrintfSortie("%d ECHEC(S)\n", echecs); return 1; }
	NkPrintfSortie("OK : tous les tests passent\n");
	return 0;
}

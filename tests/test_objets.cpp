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


static bool A(const Partie &p, Ev t) {
	for (size_t i = 0; i < p.evenements.Size(); ++i) if (p.evenements[i].type == t) return true;
	return false;
}

static void TestEvenements() {
	Partie p(3);
	p.Agir(Outil::SAC, 4, 9);
	p.Agir(Outil::RIGOLE, 5, 9);
	VERIFIER(A(p, Ev::POSE_SAC), "pas d'evenement a la pose du sac");
	VERIFIER(A(p, Ev::POSE_RIGOLE), "pas d'evenement au creusage");
	p.evenements.Clear();
	bool tonnerre = false, emporte = false, fin = false;
	while (p.Resultat() == Etat::EN_COURS) {
		p.Pas();
		tonnerre = tonnerre || A(p, Ev::TONNERRE);
		emporte = emporte || A(p, Ev::SAC_EMPORTE);
		fin = fin || A(p, Ev::VICTOIRE) || A(p, Ev::DEFAITE);
		p.evenements.Clear();
	}
	VERIFIER(tonnerre, "le tonnerre n'annonce pas l'averse");
	VERIFIER(emporte, "pas d'evenement quand le sac est emporte");
	VERIFIER(fin, "pas d'evenement de fin de partie");
	VERIFIER(p.Score() >= 0, "score negatif");
}

static void TestEmpreinte() {
	Partie a(9), b(9), c(10);
	for (int i = 0; i < 20; ++i) { a.Pas(); b.Pas(); c.Pas(); }
	VERIFIER(a.Empreinte() == b.Empreinte(), "deux copies identiques ont des empreintes differentes");
	VERIFIER(a.Empreinte() != c.Empreinte(), "deux parties differentes ont la meme empreinte");
	b.Agir(Outil::SAC, 4, 9);
	VERIFIER(a.Empreinte() != b.Empreinte(), "l'empreinte ne voit pas un objet pose");
}

int TestsObjets() {
	TestObjetsSansFuite();
	TestEvenements();
	TestEmpreinte();
	return echecs;
}

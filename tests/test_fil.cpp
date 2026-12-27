#include "NKCore/Text/NkSortie.h"
#include "NKTime/NkChrono.h"
#include "calcul/FilDeCalcul.h"
using namespace pluie;
using nkentseu::NkPrintfSortie;
using nkentseu::NkVector;
using nkentseu::NkChrono;

static int echecs = 0;
#define VERIFIER(cond, msg) do { if (!(cond)) { NkPrintfSortie("ECHEC : %s\n", msg); ++echecs; } } while (0)

// Une simulation volontairement lente : chaque pas prend 150 ms.
class SimulationLente : public SimulationSolo {
public:
	explicit SimulationLente(Partie *p) : SimulationSolo(p) {}
	bool Avancer() override { NkChrono::SleepMilliseconds(150); return SimulationSolo::Avancer(); }
};

class Compteur : public Observateur {
public:
	int appels = 0;
	void ApresPas(const Partie &) override { ++appels; }
};

static void TestMemeResultatQueSansFil() {
	Partie direct(7);
	while (direct.Resultat() == Etat::EN_COURS) direct.Pas();
	Compteur c;
	FilDeCalcul fil(new SimulationSolo(new Partie(7)), 5);
	fil.Observer(&c);
	fil.Demarrer();
	Vue v; Infos in; NkVector<Evenement> evs;
	NkChrono t;
	while (v.etat == Etat::EN_COURS && t.Elapsed().ToMilliseconds() < 10000) {
		fil.Lire(v, in, evs);
		NkChrono::SleepMilliseconds(5);
	}
	fil.Arreter();
	VERIFIER(v.etat != Etat::EN_COURS, "le fil ne termine pas la partie");
	VERIFIER(v.pas == direct.pas && v.score == direct.Score() && v.evacuee == direct.evacuee, "le fil ne donne pas le meme resultat que le calcul direct");
	VERIFIER(c.appels == direct.pas, "l'observateur n'est pas appele a chaque pas");
	bool fin = false;
	for (size_t i = 0; i < evs.Size(); ++i) fin = fin || evs[i].type == Ev::VICTOIRE || evs[i].type == Ev::DEFAITE;
	VERIFIER(fin, "l'evenement de fin n'arrive pas a l'ecran");
	VERIFIER(v.evacuee + [&] { int32 s = 0; for (int32 i = 0; i < CASES; ++i) s += v.c[i].eau; return s; }() == v.tombee, "volume non conserve dans la photographie");
	NkPrintfSortie("  fil : %d pas, score %d, identique au calcul direct\n", v.pas, v.score);
}

static void TestL_ecranNeSeFigePas() {
	FilDeCalcul fil(new SimulationLente(new Partie(3)), 20);
	fil.Demarrer();
	Vue v; Infos in; NkVector<Evenement> evs;
	double pire = 0.0;
	int lectures = 0;
	NkChrono t;
	while (t.Elapsed().ToMilliseconds() < 1500) {
		NkChrono une;
		fil.Lire(v, in, evs);
		const double d = une.Elapsed().ToMilliseconds();
		if (d > pire) pire = d;
		++lectures;
		NkChrono::SleepMilliseconds(3);
	}
	fil.Proposer(Outil::SAC, 4, 9);
	fil.Arreter();
	VERIFIER(pire < 16.0, "une lecture de l'ecran a dure plus d'une trame (16 ms)");
	VERIFIER(v.pas >= 5, "le fil n'a pas avance");
	NkPrintfSortie("  ecran : %d lectures, la plus longue %.2f ms pendant que le calcul prend 150 ms par pas\n", lectures, pire);
}

static void TestActionsEtPause() {
	FilDeCalcul fil(new SimulationSolo(new Partie(5)), 20);
	fil.Demarrer();
	fil.Proposer(Outil::SAC, 4, 9);
	Vue v; Infos in; NkVector<Evenement> evs;
	fil.Lire(v, in, evs);
	NkChrono t;
	while (v.sacs == 25 && t.Elapsed().ToMilliseconds() < 3000) { fil.Lire(v, in, evs); NkChrono::SleepMilliseconds(5); }
	VERIFIER(v.sacs == 24, "l'action proposee n'est pas appliquee par le fil");
	fil.Pause(true);
	NkChrono::SleepMilliseconds(60);
	fil.Lire(v, in, evs);
	const int32 figee = v.pas;
	NkChrono::SleepMilliseconds(150);
	fil.Lire(v, in, evs);
	VERIFIER(v.pas == figee, "la pause n'arrete pas le calcul");
	fil.Arreter();
}

int TestsFil() {
	TestMemeResultatQueSansFil();
	TestL_ecranNeSeFigePas();
	TestActionsEtPause();
	return echecs;
}

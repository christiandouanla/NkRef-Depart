#include "NKCore/Text/NkSortie.h"
#include "NKTime/NkChrono.h"
#include "reseau/Lien.h"
#include "tests/memoire.h"
using namespace pluie;
using nkentseu::NkPrintfSortie;

static int echecs = 0;
#define VERIFIER(cond, msg) do { if (!(cond)) { NkPrintfSortie("ECHEC : %s\n", msg); ++echecs; } } while (0)

// Les deux joueurs agissent, parfois dans le meme pas : on joue des parties
// complete sur deux copies et on exige le meme etat final.
static void ActionsDeTest(Lockstep &a, Lockstep &b) {
	const int32 pas = a.Jeu().pas;
	if (pas % 4 == 0) a.Proposer(Outil::RIGOLE, (pas / 4) % LARGEUR, 4);
	if (pas % 5 == 0) b.Proposer(Outil::SAC, (pas * 3) % LARGEUR, 8);
	if (pas % 9 == 0) b.Proposer(Outil::DEBOUCHER, 2 + 5 * ((pas / 9) % 4), HAUTEUR - 1);
	if (pas % 9 == 0) a.Proposer(Outil::RIGOLE, (pas * 7) % LARGEUR, 6); // meme pas que b
}

static void PartieEnMemoire(int32 pertePourCent, const char *nom) {
	File ab, ba;
	TuyauMemoire ta(&ab, &ba, pertePourCent, 11), tb(&ba, &ab, pertePourCent, 29);
	Lockstep a(0, 2026), b(1, 2026);
	int32 tours = 0;
	while ((a.Jeu().Resultat() == Etat::EN_COURS || b.Jeu().Resultat() == Etat::EN_COURS) && tours < 20000) {
		ActionsDeTest(a, b);
		a.Avancer(ta);
		b.Avancer(tb);
		++tours;
	}
	VERIFIER(a.Jeu().Resultat() != Etat::EN_COURS && b.Jeu().Resultat() != Etat::EN_COURS, "la partie ne se termine pas");
	VERIFIER(a.Jeu().Empreinte() == b.Jeu().Empreinte(), "les deux copies finissent dans un etat different");
	VERIFIER(a.Jeu().pas == b.Jeu().pas, "pas differents");
	VERIFIER(!a.Diverge() && !b.Diverge(), "divergence detectee");
	VERIFIER(a.Jeu().EauAuSol() + a.Jeu().evacuee == a.Jeu().tombee, "volume non conserve apres synchronisation");
	NkPrintfSortie("  %s : %d pas, score %d, renvois %d+%d\n", nom, a.Jeu().pas, a.Jeu().Score(),
				   a.PaquetsRenvoyes(), b.PaquetsRenvoyes());
}

static void Attendre(int ms) {
	nkentseu::NkChrono c;
	while (c.Elapsed().ToMilliseconds() < ms) {}
}

// Le vrai reseau, en boucle locale : un hote et un invite dans le meme programme.
static void PartieSurReseau() {
	LienReseau hote, invite;
	VERIFIER(hote.Heberger(47801), "l'hote n'a pas pu ecouter");
	VERIFIER(invite.Rejoindre("127.0.0.1", 47801), "l'invite n'a pas pu se connecter");
	Lockstep a(0, 2026), b(1, 2026);
	int32 tours = 0;
	nkentseu::NkChrono horloge;
	while (a.Jeu().pas < 40 && horloge.Elapsed().ToMilliseconds() < 20000) {
		if (hote.Connecte() && invite.Connecte()) {
			ActionsDeTest(a, b);
			a.Avancer(hote);
			b.Avancer(invite);
		}
		Attendre(2);
		++tours;
	}
	VERIFIER(a.Jeu().pas >= 40, "le reseau n'a pas fait avancer la partie");
	VERIFIER(!a.Diverge() && !b.Diverge(), "divergence detectee sur le reseau");
	// Les deux copies sont a des pas proches ; on les amene au meme pas avant de comparer.
	for (int32 k = 0; k < 2000 && (a.Jeu().pas != b.Jeu().pas); ++k) {
		if (a.Jeu().pas < b.Jeu().pas) a.Avancer(hote); else b.Avancer(invite);
		Attendre(2);
	}
	VERIFIER(a.Jeu().pas == b.Jeu().pas && b.Jeu().pas >= 40, "les deux copies ne sont pas au meme pas");
	if (a.Jeu().pas == b.Jeu().pas)
		VERIFIER(a.Jeu().Empreinte() == b.Jeu().Empreinte(), "etats differents apres jeu reseau");
	NkPrintfSortie("  reseau local : %d pas, RTT hote %.1f ms\n", a.Jeu().pas, hote.RttMs());
	invite.Fermer();
	hote.Fermer();
}

int TestsReseau() {
	PartieEnMemoire(0, "memoire sans perte");
	PartieEnMemoire(30, "memoire avec 30% de messages perdus");
	PartieSurReseau();
	return echecs;
}

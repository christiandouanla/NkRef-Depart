#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "regles/Sauvegarde.h"
#include "regles/Objets.h"
using namespace pluie;
using nkentseu::NkPrintfSortie;
using nkentseu::NkVector;
using nkentseu::NkFile;

static int echecs = 0;
#define VERIFIER(cond, msg) do { if (!(cond)) { NkPrintfSortie("ECHEC : %s\n", msg); ++echecs; } } while (0)

static const char *F = "test_partie.sav";

static void Nettoyer() {
	Sauvegarde::Effacer(F);
	if (NkFile::Exists("test_reglages.sav")) NkFile::Delete("test_reglages.sav");
}

static void Jouer(Partie &p, int pas) {
	for (int i = 0; i < pas; ++i) {
		if (p.pas % 4 == 0) { p.Agir(Outil::RIGOLE, p.pas % LARGEUR, 4); p.Agir(Outil::SAC, (p.pas * 3) % LARGEUR, 8); }
		p.Pas();
	}
}

// Une partie sauvegardee puis relue est identique, et la suite du jeu reste identique.
static void TestRelectureIdentique() {
	Partie a(11);
	Jouer(a, 37);
	NkVector<uint8> octets;
	Sauvegarde::Encoder(a, octets);
	Partie b(1);
	VERIFIER(Sauvegarde::Decoder(octets, b) == Lecture::OK, "la relecture echoue");
	VERIFIER(a.Empreinte() == b.Empreinte(), "la partie relue n'est pas identique");
	VERIFIER(a.Score() == b.Score() && a.sacs == b.sacs, "score ou sacs differents apres relecture");
	Jouer(a, 40);
	Jouer(b, 40);
	VERIFIER(a.Empreinte() == b.Empreinte(), "la reprise ne continue pas comme l'original");
	NkPrintfSortie("  relecture : %d octets, reprise identique apres 40 pas de plus\n", static_cast<int>(octets.Size()));
}

static void TestFichiers() {
	Nettoyer();
	Partie a(5), r(1);
	VERIFIER(Sauvegarde::Charger(F, r) == Lecture::ABSENT, "une sauvegarde absente n'est pas signalee");
	Jouer(a, 30);
	VERIFIER(Sauvegarde::Ecrire(a, F), "l'ecriture echoue");
	VERIFIER(Sauvegarde::Charger(F, r) == Lecture::OK && r.Empreinte() == a.Empreinte(), "relecture du fichier differente");
	Jouer(a, 10);
	VERIFIER(Sauvegarde::Ecrire(a, F), "deuxieme ecriture");
	const uint32 e40 = a.Empreinte();
	Partie r2(1);
	VERIFIER(Sauvegarde::Charger(F, r2) == Lecture::OK && r2.Empreinte() == e40, "la derniere sauvegarde n'est pas relue");
	Nettoyer();
}

// Fermeture brutale : le jeu est tue au milieu d'une ecriture, on teste chaque moment possible.
static void TestFermetureBrutale() {
	Nettoyer();
	Partie a(5), r(1);
	Jouer(a, 30);
	Sauvegarde::Ecrire(a, F);               // sauvegarde valide au pas 30
	const uint32 e30 = a.Empreinte();
	Jouer(a, 10);
	NkVector<uint8> neuf;
	Sauvegarde::Encoder(a, neuf);           // ce que le jeu etait en train d'ecrire au pas 40
	const uint32 e40 = a.Empreinte();

	// Cas 1 : coupe pendant l'ecriture du .tmp (fichier tronque). L'ancien fichier est intact.
	NkVector<uint8> moitie;
	for (size_t i = 0; i < neuf.Size() / 2; ++i) moitie.PushBack(neuf[i]);
	NkFile::WriteAllBytes("test_partie.sav.tmp", moitie);
	Partie p1(1);
	VERIFIER(Sauvegarde::Charger(F, p1) == Lecture::OK && p1.Empreinte() == e30, "cas 1 : on ne retrouve pas la sauvegarde du pas 30");

	// Cas 2 : coupe entre "l'ancien devient .bak" et "le .tmp devient le fichier".
	NkFile::WriteAllBytes("test_partie.sav.tmp", neuf);
	NkFile::Move(F, "test_partie.sav.bak");
	Partie p2(1);
	VERIFIER(Sauvegarde::Charger(F, p2) == Lecture::OK && p2.Empreinte() == e40, "cas 2 : on ne retrouve pas la sauvegarde du pas 40");

	// Cas 3 : le fichier principal est abime (un octet change) : on retombe sur la copie de secours.
	Nettoyer();
	Sauvegarde::Ecrire(a, F);               // pas 40, devient le principal
	Jouer(a, 10);
	Sauvegarde::Ecrire(a, F);               // pas 50 ; le pas 40 passe en .bak
	NkVector<uint8> abime = NkFile::ReadAllBytes(F);
	abime[abime.Size() / 2] ^= 0xFF;
	NkFile::WriteAllBytes(F, abime);
	Partie p3(1);
	VERIFIER(Sauvegarde::Charger(F, p3) == Lecture::OK && p3.pas == 40, "cas 3 : la copie de secours n'est pas utilisee");

	// Cas 4 : tout est abime. On le sait, et on ne plante pas.
	NkFile::WriteAllBytes("test_partie.sav.bak", abime);
	Partie p4(1);
	VERIFIER(Sauvegarde::Charger(F, p4) == Lecture::CORROMPU, "cas 4 : un fichier abime n'est pas detecte");
	VERIFIER(p4.pas == 0, "cas 4 : une sauvegarde invalide a modifie la partie");

	// Cas 5 : numero de version inconnu (par exemple fichier d'une version future).
	NkVector<uint8> futur = neuf;
	futur[4] = 9;
	Partie p5(1);
	VERIFIER(Sauvegarde::Decoder(futur, p5) == Lecture::VERSION_INCONNUE, "cas 5 : version inconnue non detectee");
	NkPrintfSortie("  fermeture brutale : 5 cas verifies (tronque, entre deux renommages, abime, tout abime, version)\n");
	Nettoyer();
}

static void TestReglages() {
	Nettoyer();
	Reglages w, r;
	w.volume = 40; w.muet = true; w.meilleur = 703;
	VERIFIER(Sauvegarde::EcrireReglages(w, "test_reglages.sav"), "ecriture des reglages");
	VERIFIER(Sauvegarde::LireReglages("test_reglages.sav", r) == Lecture::OK, "lecture des reglages");
	VERIFIER(r.volume == 40 && r.muet && r.meilleur == 703, "reglages differents apres relecture");
	NkVector<uint8> o = NkFile::ReadAllBytes("test_reglages.sav");
	o[9] ^= 0x01;
	NkFile::WriteAllBytes("test_reglages.sav", o);
	Reglages d;
	VERIFIER(Sauvegarde::LireReglages("test_reglages.sav", d) == Lecture::CORROMPU && d.volume == 70, "reglages abimes mal geres");
	Nettoyer();
}

int TestsSauvegarde() {
	TestRelectureIdentique();
	TestFichiers();
	TestFermetureBrutale();
	TestReglages();
	return echecs;
}

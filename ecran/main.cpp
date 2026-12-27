#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkPointerEvent.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKImage/NKImage.h"
#include "regles/Sauvegarde.h"
#include "regles/Vue.h"
#include "reseau/Lien.h"
#include "calcul/FilDeCalcul.h"
#include "son/Sons.h"

using namespace nkentseu;
using pluie::Outil;

enum class Mode { MENU, SAISIE, ATTENTE, JEU };

static const char *FICHIER_PARTIE = "partie.sav";
static const char *FICHIER_REGLAGES = "reglages.sav";

// Appele par le fil de calcul apres chaque pas : sauvegarde toutes les 5 secondes de jeu (10 pas).
class AutoSauvegarde : public pluie::Observateur {
public:
	void ApresPas(const pluie::Partie &p) override {
		if (p.Resultat() != pluie::Etat::EN_COURS) pluie::Sauvegarde::Effacer(FICHIER_PARTIE); // partie finie : rien a reprendre
		else if (p.pas % 10 == 0) pluie::Sauvegarde::Ecrire(p, FICHIER_PARTIE);
	}
};

class JeuPluie : public renderer::NkCanvasGuiApp {
	static constexpr float32 T = 32.f, X0 = 20.f, Y0 = 100.f;
	static constexpr uint32 TEX_SPLASH = 0x50554C31u, TEX_RUISS = 0x50554C32u, TEX_FLAQUE = 0x50554C33u;
	static constexpr uint16 PORT = 47800;

	Mode mMode = Mode::MENU;
	pluie::FilDeCalcul *mFil = nullptr;
	pluie::LienReseau *mLien = nullptr;
	AutoSauvegarde mAuto;
	pluie::Vue mVue;
	pluie::Infos mInfos;
	pluie::Reglages mReg;
	pluie::Sons mSons;
	bool mReseau = false, mFinTraitee = false, mSauvegardeDispo = false;
	Outil mOutil = Outil::RIGOLE;
	char mAdresse[40] = "";
	int32 mLongAdresse = 0;
	const char *mErreur = "";
	float32 mTemps = 0.f;
	bool mPause = false;
	bool mImages[3] = {false, false, false};
	// mesures a noter dans MESURES.md
	float32 mSomme = 0.f, mPire = 0.f;
	int32 mNbImages = 0;
	float32 mDepuisOctets = 0.f;
	uint64 mOctetsAvant = 0;
	float32 mOctetsParSeconde = 0.f;

	bool Charger(uint32 id, const char *chemin, int index) {
		NkImage img;
		if (img.Load(chemin, 4) && img.Pixels() != nullptr)
			mImages[index] = TeleverserImage(id, img.Pixels(), img.Width(), img.Height());
		return mImages[index];
	}

	bool OnGuiInit() override {
		// Planches de 4 images de 32x32. Lancer le jeu depuis la racine du depot.
		Charger(TEX_SPLASH, "ressources/eclaboussure.png", 0);
		Charger(TEX_RUISS, "ressources/ruissellement.png", 1);
		Charger(TEX_FLAQUE, "ressources/flaque.png", 2);
		mSons.Init("ressources/sons");
		// Reglages et meilleur score enregistres au lancement precedent.
		pluie::Sauvegarde::LireReglages(FICHIER_REGLAGES, mReg);
		mSons.Volume(mReg.volume / 100.f);
		mSons.Muet(mReg.muet);
		mSauvegardeDispo = pluie::Sauvegarde::Existe(FICHIER_PARTIE);
		return true;
	}

	void EnregistrerReglages() {
		mReg.volume = static_cast<int32>(mSons.VolumeActuel() * 100.f + 0.5f);
		mReg.muet = mSons.EstMuet();
		pluie::Sauvegarde::EcrireReglages(mReg, FICHIER_REGLAGES);
	}

	void Quitter() {
		delete mFil; mFil = nullptr;   // arrete le fil avant de fermer le reseau
		delete mLien; mLien = nullptr;
		mMode = Mode::MENU;
		mReseau = false;
		mPause = false;
		mSauvegardeDispo = pluie::Sauvegarde::Existe(FICHIER_PARTIE);
	}

	void LancerSolo(pluie::Partie *p) {
		mFil = new pluie::FilDeCalcul(new pluie::SimulationSolo(p));
		mFil->Observer(&mAuto);
		mFil->Demarrer();
		mReseau = false;
		mFinTraitee = false;
		mMode = Mode::JEU;
	}

	void NouvellePartie() {
		pluie::Sauvegarde::Effacer(FICHIER_PARTIE);
		LancerSolo(new pluie::Partie());
	}

	void Continuer() {
		pluie::Partie *p = new pluie::Partie();
		if (pluie::Sauvegarde::Charger(FICHIER_PARTIE, *p) != pluie::Lecture::OK) {
			delete p;
			mErreur = "La sauvegarde est illisible";
			mSauvegardeDispo = false;
			return;
		}
		LancerSolo(p);
	}

	void Heberger() {
		mLien = new pluie::LienReseau();
		if (!mLien->Heberger(PORT)) { mErreur = "Impossible d'écouter sur le port 47800"; delete mLien; mLien = nullptr; return; }
		mErreur = "";
		mMode = Mode::ATTENTE;
	}

	void Rejoindre() {
		mLien = new pluie::LienReseau();
		if (!mLien->Rejoindre(mAdresse, PORT)) { mErreur = "Connexion impossible"; delete mLien; mLien = nullptr; mMode = Mode::MENU; return; }
		mErreur = "";
		mMode = Mode::ATTENTE;
	}

	void OnTick(float32 dt) override {
		mTemps += dt;
		if (mNbImages < 100000) { mSomme += dt; ++mNbImages; if (dt > mPire) mPire = dt; }
		if (mMode == Mode::ATTENTE && mLien && mLien->Connecte()) {
			pluie::Lockstep *l = new pluie::Lockstep(mLien->EstHote() ? 0 : 1, 2026);
			mFil = new pluie::FilDeCalcul(new pluie::SimulationReseau(l, mLien));
			mFil->Demarrer();
			mReseau = true;
			mFinTraitee = false;
			mMode = Mode::JEU;
		}
		if (mMode != Mode::JEU || !mFil) return;
		// L'ecran ne fait que lire la derniere photographie : il n'attend jamais le calcul.
		NkVector<pluie::Evenement> evs;
		mFil->Lire(mVue, mInfos, evs);
		for (size_t i = 0; i < evs.Size(); ++i) mSons.Jouer(evs[i].type);
		mSons.Intensite(mVue.intensite);
		if (mReseau) {
			mDepuisOctets += dt;
			if (mDepuisOctets >= 1.f) {
				mOctetsParSeconde = static_cast<float32>(mInfos.octets - mOctetsAvant) / mDepuisOctets;
				mOctetsAvant = mInfos.octets;
				mDepuisOctets = 0.f;
			}
		}
		if (!mFinTraitee && mVue.etat != pluie::Etat::EN_COURS) { // fin de partie : meilleur score
			mFinTraitee = true;
			if (mVue.score > mReg.meilleur) { mReg.meilleur = mVue.score; EnregistrerReglages(); }
		}
	}

	bool OnPointer(const NkPointer &p) override {
		if (mMode != Mode::JEU || !mFil || p.phase != NkPointerPhase::NK_POINTER_DOWN || p.x < X0 || p.y < Y0) return false;
		mFil->Proposer(mOutil, static_cast<int32>((p.x - X0) / T), static_cast<int32>((p.y - Y0) / T));
		return true;
	}

	static int Chiffre(NkKey k) {
		const NkKey t[10] = {NkKey::NK_NUM0, NkKey::NK_NUM1, NkKey::NK_NUM2, NkKey::NK_NUM3, NkKey::NK_NUM4,
							 NkKey::NK_NUM5, NkKey::NK_NUM6, NkKey::NK_NUM7, NkKey::NK_NUM8, NkKey::NK_NUM9};
		for (int i = 0; i < 10; ++i) if (k == t[i]) return i;
		return -1;
	}

	bool OnKeyPress(const NkKeyPressEvent &e) override {
		const NkKey k = e.GetKey();
		if (mMode == Mode::MENU) {
			if (k == NkKey::NK_S) NouvellePartie();
			else if (k == NkKey::NK_C && mSauvegardeDispo) Continuer();
			else if (k == NkKey::NK_H) Heberger();
			else if (k == NkKey::NK_J) { mMode = Mode::SAISIE; mErreur = ""; }
			else return false;
			return true;
		}
		if (mMode == Mode::SAISIE) {
			const int c = Chiffre(k);
			if (c >= 0 && mLongAdresse < 15) { mAdresse[mLongAdresse++] = static_cast<char>('0' + c); mAdresse[mLongAdresse] = 0; }
			else if (k == NkKey::NK_PERIOD && mLongAdresse < 15) { mAdresse[mLongAdresse++] = '.'; mAdresse[mLongAdresse] = 0; }
			else if (k == NkKey::NK_BACK && mLongAdresse > 0) mAdresse[--mLongAdresse] = 0;
			else if (k == NkKey::NK_ENTER && mLongAdresse > 0) Rejoindre();
			else if (k == NkKey::NK_ESCAPE) mMode = Mode::MENU;
			else return false;
			return true;
		}
		if (k == NkKey::NK_ESCAPE) { Quitter(); return true; }
		if (mMode != Mode::JEU) return false;
		if (k == NkKey::NK_NUM1) mOutil = Outil::RIGOLE;
		else if (k == NkKey::NK_NUM2) mOutil = Outil::SAC;
		else if (k == NkKey::NK_NUM3) mOutil = Outil::DEBOUCHER;
		else if (k == NkKey::NK_M) { mSons.Muet(!mSons.EstMuet()); EnregistrerReglages(); }
		else if (k == NkKey::NK_UP) { mSons.Volume(mSons.VolumeActuel() + 0.1f); EnregistrerReglages(); }
		else if (k == NkKey::NK_DOWN) { mSons.Volume(mSons.VolumeActuel() - 0.1f); EnregistrerReglages(); }
		else if (k == NkKey::NK_P && !mReseau) { mPause = !mPause; mFil->Pause(mPause); }
		else if (k == NkKey::NK_R && !mReseau) { Quitter(); NouvellePartie(); }
		else return false;
		return true;
	}

	void Ligne(nkgui::NkGuiDrawList &dl, float32 y, const char *s, nkgui::NkColor c = {255, 255, 255, 255}) {
		Text(dl, FontSmall(), X0, y, s, c);
	}

	void DessinerMenu(nkgui::NkGuiDrawList &dl) {
		Text(dl, FontBody(), X0, 40.f, "La saison des pluies au quartier", {255, 255, 255, 255});
		if (mMode == Mode::MENU) {
			Ligne(dl, 90.f, "S : nouvelle partie, seul");
			Ligne(dl, 115.f, mSauvegardeDispo ? "C : continuer la partie enregistrée" : "C : continuer (aucune partie enregistrée)",
				  mSauvegardeDispo ? nkgui::NkColor{255, 255, 255, 255} : nkgui::NkColor{130, 130, 130, 255});
			Ligne(dl, 140.f, "H : héberger une partie à deux (réseau local)");
			Ligne(dl, 165.f, "J : rejoindre une partie par son adresse");
		} else if (mMode == Mode::SAISIE) {
			char l[80];
			NkSnprintf(l, sizeof(l), "Adresse de l'hôte : %s_", mAdresse);
			Ligne(dl, 90.f, l);
			Ligne(dl, 115.f, "Chiffres et point, Entrée pour valider, Échap pour revenir");
		} else {
			Ligne(dl, 90.f, mLien && mLien->EstHote() ? "En attente de l'autre joueur (port 47800)..." : "Connexion en cours...");
			Ligne(dl, 115.f, "Échap pour annuler");
		}
		if (mErreur[0]) Ligne(dl, 200.f, mErreur, {255, 120, 120, 255});
		char r[100];
		NkSnprintf(r, sizeof(r), "Meilleur score : %d", mReg.meilleur);
		Ligne(dl, 240.f, r, {255, 230, 120, 255});
		Ligne(dl, 265.f, mSons.Actif() ? "Son : actif" : "Son : aucun périphérique audio détecté", {180, 180, 180, 255});
	}

	void OnDraw(nkgui::NkGuiDrawList &dl) override {
		if (mMode != Mode::JEU) { DessinerMenu(dl); return; }
		const pluie::Vue &p = mVue;
		for (int32 i = 0; i < pluie::CASES; ++i) {
			const pluie::Case &k = p.c[i];
			const int32 cx = i % pluie::LARGEUR, cy = i / pluie::LARGEUR;
			const float32 x = X0 + cx * T, y = Y0 + cy * T;
			const pluie::VueObjet *o = p.ObjetEn(cx, cy);
			const char nom = o ? o->type : ' ';
			const uint8 h = static_cast<uint8>(70 + k.sol * 3);
			dl.AddRectFilled({x, y, T - 1.f, T - 1.f}, {h, static_cast<uint8>(h * 3 / 4), 50, 255});
			if (k.eau > 0) {
				const int32 a = 60 + k.eau * 15;
				dl.AddRectFilled({x, y, T - 1.f, T - 1.f}, {30, 110, 230, static_cast<uint8>(a > 230 ? 230 : a)});
			}
			const int32 f = (static_cast<int32>(mTemps * 8.f) + i) % 4;
			const nkgui::NkVec2 u0 = {f * 0.25f, 0.f}, u1 = {(f + 1) * 0.25f, 1.f};
			const nkgui::NkColor blanc = {255, 255, 255, 255};
			// Ruissellement : l'eau qui descend vers une case plus basse.
			if (mImages[1] && k.eau > 0 && cy + 1 < pluie::HAUTEUR &&
				p.c[i + pluie::LARGEUR].sol + p.c[i + pluie::LARGEUR].eau < k.sol + k.eau)
				dl.AddImage(TEX_RUISS, {x, y, T - 1.f, T - 1.f}, u0, u1, blanc);
			// Flaque : les ondes sur l'eau qui s'accumule.
			if (mImages[2] && k.eau >= 4) dl.AddImage(TEX_FLAQUE, {x, y, T - 1.f, T - 1.f}, u0, u1, blanc);
			// Eclaboussure : les gouttes de l'averse.
			if (mImages[0] && k.eau > 0 && (i + p.pas) % 6 == 0) dl.AddImage(TEX_SPLASH, {x, y, T - 1.f, T - 1.f}, u0, u1, blanc);
			if (nom == 'R') dl.AddRectFilled({x + 4.f, y + 12.f, 23.f, 6.f}, {90, 50, 20, 255});
			if (nom == 'S') dl.AddRectFilled({x + 5.f, y + 5.f, 21.f, 21.f}, {200, 180, 120, 255});
			if (k.maison)
				dl.AddRectFilled({x + 6.f, y + 6.f, 19.f, 19.f},
								 k.inondee ? nkgui::NkColor{220, 40, 40, 255} : nkgui::NkColor{240, 240, 220, 255});
			if (nom == 'C')
				dl.AddRectFilled({x + 3.f, y + 20.f, 25.f, 8.f},
								 o->bouche ? nkgui::NkColor{230, 150, 20, 255} : nkgui::NkColor{20, 20, 20, 255});
		}
		const char *outil = mOutil == Outil::RIGOLE ? "Rigole" : mOutil == Outil::SAC ? "Sac de sable" : "Déboucher";
		char l[200];
		NkSnprintf(l, sizeof(l), "Score : %d (meilleur %d)   Outil : %s   Sacs : %d   Maisons sauvées : %d/%d   Pluie : %d/%d",
				   p.score, mReg.meilleur, outil, p.sacs, p.maisons - p.perdues, p.maisons, p.pas, pluie::DUREE);
		Ligne(dl, 12.f, l);
		const char *msg = mPause ? "PAUSE (P pour reprendre)"
						  : "1 rigole, 2 sac, 3 déboucher, clic pour agir, M son, haut/bas volume, Échap menu";
		if (p.etat == pluie::Etat::VICTOIRE) msg = "VICTOIRE : le quartier est sauvé ! (Échap)";
		if (p.etat == pluie::Etat::DEFAITE) msg = "DÉFAITE : le quartier est inondé. (Échap)";
		Ligne(dl, 40.f, msg, {255, 230, 120, 255});
		char r[200];
		if (mReseau) {
			NkSnprintf(r, sizeof(r), "%s   RTT %.0f ms   %.0f octets/s   %s", mLien->EstHote() ? "Hôte" : "Invité",
					   mInfos.rttMs, mOctetsParSeconde, mInfos.diverge ? "DIVERGENCE !" : "parties identiques");
			Ligne(dl, 66.f, r, mInfos.diverge ? nkgui::NkColor{255, 80, 80, 255} : nkgui::NkColor{150, 230, 150, 255});
		} else {
			Ligne(dl, 66.f, "Sauvegarde automatique toutes les 5 secondes de jeu", {150, 200, 150, 255});
		}
		NkSnprintf(r, sizeof(r), "Image moyenne %.1f ms, pire %.1f ms   Volume %d%%%s", mNbImages ? mSomme / mNbImages * 1000.f : 0.f,
				   mPire * 1000.f, static_cast<int>(mSons.VolumeActuel() * 100.f + 0.5f), mSons.EstMuet() ? " (muet)" : "");
		Ligne(dl, Y0 + pluie::HAUTEUR * T + 4.f, r, {200, 200, 200, 255});
	}

public:
	~JeuPluie() { Quitter(); }
	JeuPluie() {
		Config().title = "La saison des pluies au quartier";
		Config().width = 680;
		Config().height = 620;
	}
	float32 TaillePoliceCorps(const renderer::NkLayoutInfo &) const noexcept override { return 15.f; }
};

int nkmain(const NkEntryState &state) {
	return renderer::NkCanvasApp::Run<JeuPluie>(state);
}

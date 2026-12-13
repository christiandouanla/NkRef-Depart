#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkPointerEvent.h"
#include "NKCore/Text/NkSnprintf.h"
#include "regles/Grille.h"
#include "regles/Objets.h"
#include "NKImage/NKImage.h"

using namespace nkentseu;
using pluie::Outil;

class JeuPluie : public renderer::NkCanvasGuiApp {
	static constexpr float32 T = 32.f, X0 = 20.f, Y0 = 70.f;
	pluie::Partie *mP = new pluie::Partie();
	Outil mOutil = Outil::RIGOLE;
	float32 mReste = 0.f;
	float32 mTemps = 0.f;   // temps ecoule : la cadence de l'animation ne depend pas des images
	bool mPause = false;
	bool mSplashPret = false;
	static constexpr uint32 TEX_SPLASH = 0x50554C31u;

	bool OnGuiInit() override {
		// Planche de 4 images de 32x32. Lancer le jeu depuis la racine du depot.
		NkImage img;
		if (img.Load("ressources/eclaboussure.png", 4) && img.Pixels() != nullptr)
			mSplashPret = TeleverserImage(TEX_SPLASH, img.Pixels(), img.Width(), img.Height());
		return true;
	}

	// Mesure du temps entre deux images (a noter dans MESURES.md).
	float32 mSomme = 0.f, mPire = 0.f;
	int32 mImages = 0;

	void OnTick(float32 dt) override {
		if (mImages < 100000) { mSomme += dt; ++mImages; if (dt > mPire) mPire = dt; }
		mTemps += dt;
		if (mPause) return;
		mReste += dt;
		while (mReste >= 0.5f) {
			mP->Pas();
			mReste -= 0.5f;
		}
	}

	bool OnPointer(const NkPointer &p) override {
		if (p.phase != NkPointerPhase::NK_POINTER_DOWN || p.x < X0 || p.y < Y0) return false;
		mP->Agir(mOutil, static_cast<int32>((p.x - X0) / T), static_cast<int32>((p.y - Y0) / T));
		return true;
	}

	bool OnKeyPress(const NkKeyPressEvent &e) override {
		if (e.GetKey() == NkKey::NK_NUM1) mOutil = Outil::RIGOLE;
		else if (e.GetKey() == NkKey::NK_NUM2) mOutil = Outil::SAC;
		else if (e.GetKey() == NkKey::NK_NUM3) mOutil = Outil::DEBOUCHER;
		else if (e.GetKey() == NkKey::NK_P) mPause = !mPause;
		else if (e.GetKey() == NkKey::NK_R) { delete mP; mP = new pluie::Partie(); }
		else return false;
		return true;
	}

	void OnDraw(nkgui::NkGuiDrawList &dl) override {
		for (int32 i = 0; i < pluie::CASES; ++i) {
			const pluie::Case &k = mP->c[i];
			const int32 cx = i % pluie::LARGEUR, cy = i / pluie::LARGEUR;
			pluie::ObjetTerrain *o = mP->ObjetEn(cx, cy);
			const char *nom = o ? o->Nom() : "";
			const float32 x = X0 + (i % pluie::LARGEUR) * T, y = Y0 + (i / pluie::LARGEUR) * T;
			const uint8 h = static_cast<uint8>(70 + k.sol * 3);
			dl.AddRectFilled({x, y, T - 1.f, T - 1.f}, {h, static_cast<uint8>(h * 3 / 4), 50, 255});
			if (k.eau > 0) {
				const int32 a = 60 + k.eau * 15;
				dl.AddRectFilled({x, y, T - 1.f, T - 1.f}, {30, 110, 230, static_cast<uint8>(a > 230 ? 230 : a)});
			}
			if (mSplashPret && k.eau > 0 && (i + mP->pas) % 6 == 0) {
				const int32 f = (static_cast<int32>(mTemps * 8.f) + i) % 4;
				dl.AddImage(TEX_SPLASH, {x, y, T - 1.f, T - 1.f}, {f * 0.25f, 0.f}, {(f + 1) * 0.25f, 1.f},
							{255, 255, 255, 255});
			}
			if (nom[0] == 'R') dl.AddRectFilled({x + 4.f, y + 12.f, 23.f, 6.f}, {90, 50, 20, 255});
			if (nom[0] == 'S') dl.AddRectFilled({x + 5.f, y + 5.f, 21.f, 21.f}, {200, 180, 120, 255});
			if (k.maison)
				dl.AddRectFilled({x + 6.f, y + 6.f, 19.f, 19.f},
								 k.inondee ? nkgui::NkColor{220, 40, 40, 255} : nkgui::NkColor{240, 240, 220, 255});
			if (nom[0] == 'C')
				dl.AddRectFilled({x + 3.f, y + 20.f, 25.f, 8.f},
								 static_cast<pluie::Caniveau *>(o)->Bouche() ? nkgui::NkColor{230, 150, 20, 255}
																			  : nkgui::NkColor{20, 20, 20, 255});
		}
		const char *outil = mOutil == Outil::RIGOLE ? "Rigole" : mOutil == Outil::SAC ? "Sac de sable" : "Déboucher";
		char ligne[160];
		NkSnprintf(ligne, sizeof(ligne), "Outil : %s   Sacs : %d   Maisons sauvées : %d/%d   Pluie : %d/%d", outil,
				   mP->sacs, mP->maisons - mP->perdues, mP->maisons, mP->pas, pluie::DUREE);
		Text(dl, FontSmall(), X0, 12.f, ligne, {255, 255, 255, 255});
		char mesure[100];
		NkSnprintf(mesure, sizeof(mesure), "Image moyenne %.1f ms, pire %.1f ms",
				   mImages ? mSomme / mImages * 1000.f : 0.f, mPire * 1000.f);
		Text(dl, FontSmall(), X0, Y0 + pluie::HAUTEUR * T + 4.f, mesure, {200, 200, 200, 255});
		const char *msg = mPause ? "PAUSE (P pour reprendre)" : "1 rigole, 2 sac, 3 déboucher, clic pour agir, P pause, R recommencer";
		if (mP->Resultat() == pluie::Etat::VICTOIRE) msg = "VICTOIRE : le quartier est sauvé ! (R)";
		if (mP->Resultat() == pluie::Etat::DEFAITE) msg = "DÉFAITE : le quartier est inondé. (R)";
		Text(dl, FontSmall(), X0, 40.f, msg, {255, 230, 120, 255});
	}

	public:
		~JeuPluie() { delete mP; }
		JeuPluie() {
			Config().title = "La saison des pluies au quartier";
			Config().width = 680;
			Config().height = 580;
		}
		float32 TaillePoliceCorps(const renderer::NkLayoutInfo &) const noexcept override {
			return 15.f;
		}
};

int nkmain(const NkEntryState &state) {
	return renderer::NkCanvasApp::Run<JeuPluie>(state);
}

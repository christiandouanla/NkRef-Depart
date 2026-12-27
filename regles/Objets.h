#pragma once
#include "regles/Grille.h"

// Famille d'objets du quartier. Aucun include d'ecran, de son ou de reseau.
namespace pluie {
	struct Partie;

	class ObjetTerrain {
	public:
		static int32 vivants; // pour prouver l'absence de fuite dans les tests
		ObjetTerrain(int32 x, int32 y) : mX(x), mY(y) { ++vivants; }
		virtual ~ObjetTerrain() { --vivants; }
		ObjetTerrain(const ObjetTerrain &) = delete;
		ObjetTerrain &operator=(const ObjetTerrain &) = delete;

		int32 X() const { return mX; }
		int32 Y() const { return mY; }
		virtual const char *Nom() const = 0;
		virtual void Poser(Partie &p) = 0;               // effet immediat sur le sol
		virtual void Pas(Partie &p) = 0;                 // effet a chaque pas
		virtual int32 Signature() const { return 0; }          // sert a l'empreinte de la partie
		virtual bool Termine() const { return false; }   // true : a detruire
		virtual void Retirer(Partie &) {}
		virtual void Restaurer(int32) {}                  // relit sa signature depuis une sauvegarde                // effet quand on le detruit

	protected:
		int32 mX, mY;
	};

	class Rigole : public ObjetTerrain {
	public:
		using ObjetTerrain::ObjetTerrain;
		const char *Nom() const override { return "Rigole"; }
		void Poser(Partie &p) override;
		void Pas(Partie &) override {}
	};

	// Un sac de sable tient 50 pas, puis l'eau l'emporte.
	class Sac : public ObjetTerrain {
	public:
		using ObjetTerrain::ObjetTerrain;
		const char *Nom() const override { return "Sac"; }
		void Poser(Partie &p) override;
		void Pas(Partie &) override { ++mAge; }
		int32 Signature() const override { return mAge; }
		void Restaurer(int32 s) override { mAge = s; }
		bool Termine() const override { return mAge >= 50; }
		void Retirer(Partie &p) override;
	private:
		int32 mAge = 0;
	};

	class Caniveau : public ObjetTerrain {
	public:
		using ObjetTerrain::ObjetTerrain;
		const char *Nom() const override { return "Caniveau"; }
		void Poser(Partie &) override {}
		void Pas(Partie &p) override;
		int32 Signature() const override { return mBouche ? 1 : 0; }
		void Restaurer(int32 s) override { mBouche = s != 0; }
		bool Bouche() const { return mBouche; }
		void Boucher() { mBouche = true; }
		void Deboucher() { mBouche = false; }
	private:
		bool mBouche = false;
	};
}

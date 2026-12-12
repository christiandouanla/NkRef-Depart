#pragma once
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

// Logique seule. Tout est en entiers : meme resultat sur deux machines,
// aucune eau creee ou perdue.
namespace pluie {
	using nkentseu::int32;
	using nkentseu::uint32;

	constexpr int32 LARGEUR = 20;
	constexpr int32 HAUTEUR = 14;
	constexpr int32 CASES = LARGEUR * HAUTEUR;
	constexpr int32 DUREE = 120;   // pas de pluie
	constexpr int32 SEUIL = 12;    // eau qui inonde une maison

	enum class Outil { RIGOLE, SAC, DEBOUCHER };
	enum class Etat { EN_COURS, VICTOIRE, DEFAITE };

	struct Case {
		int32 sol = 0;
		int32 eau = 0;
		bool maison = false;
		bool inondee = false;
	};

	class ObjetTerrain;
	class Caniveau;

	struct Partie {
		Case c[CASES];
		nkentseu::NkVector<ObjetTerrain *> objets;
		uint32 graine;
		int32 pas = 0, tombee = 0, evacuee = 0, sacs = 25;
		int32 maisons = 0, perdues = 0;

		explicit Partie(uint32 g = 2026);
		~Partie();
		Partie(const Partie &) = delete;
		Partie &operator=(const Partie &) = delete;

		uint32 Hasard(uint32 n);
		bool Agir(Outil o, int32 x, int32 y);
		void Pas();
		Etat Resultat() const;
		int32 EauAuSol() const;
		ObjetTerrain *ObjetEn(int32 x, int32 y) const;

	private:
		void Ecouler();
		void Ajouter(ObjetTerrain *o);
	};
}

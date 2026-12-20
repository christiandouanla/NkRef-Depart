#pragma once
#include "NKCore/NkTypes.h"

// Les evenements que la logique signale a l'ecran et au son.
// La logique ne joue rien elle-meme : elle les note, les autres les lisent.
namespace pluie {
	enum class Ev {
		POSE_RIGOLE, POSE_SAC, DEBOUCHE, CANIVEAU_BOUCHE,
		MAISON_INONDEE, SAC_EMPORTE, TONNERRE, VICTOIRE, DEFAITE
	};

	struct Evenement {
		Ev type;
		nkentseu::int32 x;
		nkentseu::int32 y;
	};
}

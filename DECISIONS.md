# Décisions

## Semaine 1 (rattrapée en semaine 2) : réseau local ou même machine ?

**Problème.** Le mode à deux doit garder la même partie chez les deux joueurs.

**Option A : deux joueurs sur la même machine.** Plus simple, aucun risque de divergence, mais le sujet demande une partie « la même sur les deux machines ».

**Option B : réseau local.** Plus difficile (messages perdus, latence), mais c'est le cœur du point difficile du sujet, et le kit publié contient NKNetwork (présent dans `Kits/NKCanvasReseau/include/NKNetwork`).

**Choix.** Réseau local, avec un repli sur la même machine si le réseau ne marche pas à la fin de la semaine 3.

**Raison.** La logique est en entiers, à pas fixe, avec une graine imposée : deux copies qui reçoivent les mêmes actions restent identiques. Seules les actions circulent sur le réseau, pas l'état de l'eau.

## Semaine 2 : comment représenter l'eau ?

**Problème.** L'eau doit se conserver exactement et rester identique sur deux machines.

**Option A : nombres décimaux.** Écoulement plus fluide, mais les arrondis peuvent différer d'une machine à l'autre.

**Option B : entiers.** Moins fin, mais identique partout et facile à vérifier.

**Choix.** Des entiers, avec un second tableau de transferts appliqué à la fin de chaque étape de calcul.

**Raison.** Aucune case ne donne plus d'eau qu'elle n'en contient, et le test « eau sur la grille + eau évacuée = eau tombée » est exact à chaque pas.

## Semaine 2 : qui s'occupe de quoi ?

**Problème.** Répartir le travail pour que chacun ait une part qu'il peut expliquer en soutenance.

**Option A : DOUANLA fait la logique, METOMO fait l'écran.** Simple, mais METOMO n'a pas de code de règles à défendre.

**Option B : DOUANLA fait l'eau et ses tests, METOMO fait les objets, leurs tests, l'écran et la fiche.**

**Choix.** Option B.

**Raison.** Chacun écrit, teste et défend une partie de `regles/` et de `tests/`.

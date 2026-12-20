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

**Option A : A fait la logique, B fait l'écran.** Simple, mais B n'a pas de code de règles à défendre.

**Option B : A fait l'eau et ses tests, B fait les objets, leurs tests, l'écran et la fiche.**

**Choix.** Option B.

**Raison.** Chacun écrit, teste et défend une partie de `regles/` et de `tests/`.

## Semaine 3 : que s'envoient les deux machines ?

**Problème.** Les deux joueurs doivent voir la même partie, avec une eau calculée chez chacun.

**Option A : envoyer l'état de l'eau (toutes les cases) à chaque pas.** Simple à comprendre, mais 280 cases à envoyer à chaque pas, et un message perdu laisse les écrans différents.

**Option B : envoyer seulement les actions des joueurs.** Peu de données ; les deux copies calculent la même chose parce que la logique est en entiers, à pas fixe, avec la même graine.

**Choix.** Option B, avec un délai de 2 pas entre l'action et son effet, et une empreinte de l'état comparée tous les 10 pas pour détecter une divergence.

**Raison.** C'est la seule qui reste légère et qui prouve que la logique est déterministe. Le prix à payer : environ une seconde de délai entre un clic et son effet.

## Semaine 3 : un message perdu

**Problème.** Si un message d'actions se perd, une machine attend l'autre ou, pire, joue sans l'action.

**Option A : avancer quand même et corriger plus tard.** Risque de divergence.

**Option B : attendre le message de l'autre avant de jouer un pas, et le redemander.**

**Choix.** Option B : un pas n'est joué que lorsque les actions des deux joueurs sont arrivées ; en attente, on renvoie les derniers paquets.

**Raison.** Testé avec 30 % de messages perdus : les deux copies finissent dans le même état.

# Fiche du jeu : La saison des pluies au quartier (AN2-J14)

**But.** Une averse arrive sur un quartier vu de dessus. L'eau coule selon la pente, remplit les creux et menace les maisons. Deux joueurs coopèrent pour sauver le plus de maisons.

**Règles.**
- La grille fait 20 x 14 cases. Chaque case a une hauteur de sol et une quantité d'eau (entiers).
- L'eau passe d'une case à une voisine plus basse. Elle ne se crée ni ne se perd : eau sur la grille + eau évacuée = eau tombée.
- La pluie dure 120 pas, plus forte au milieu de l'averse. Le tonnerre l'annonce.
- Les joueurs ont trois outils : creuser une **rigole** (baisse le sol), poser un **sac de sable** (monte le sol, 25 sacs, chaque sac tient 50 pas), **déboucher** un caniveau.
- Les **caniveaux** avalent l'eau. Les ordures en bouchent un toutes les douze étapes, jusqu'à ce qu'on le débouche.
- Une maison est perdue quand l'eau de sa case atteint le seuil de 12 unités.

**Victoire.** À la fin des 120 pas, plus de la moitié des maisons est sauvée.

**Défaite.** Plus de la moitié des maisons est inondée avant la fin.

**Mode à deux.** Réseau local : une machine accueille, l'autre rejoint par son adresse. Les deux machines calculent la même partie à partir des mêmes actions (voir DECISIONS.md).

**Ce que le sujet ajoute.** Volume d'eau conservé, calculé dans un fil à part ; pluie et tonnerre sonores ; caniveaux bouchés par les ordures ; eau animée (ruissellement, flaques, éclaboussures).

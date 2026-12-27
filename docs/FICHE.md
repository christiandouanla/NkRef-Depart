# Fiche du jeu : La saison des pluies au quartier (AN2-J14)

**But.** Une averse arrive sur un quartier vu de dessus. L'eau coule selon la pente, remplit les creux et menace les maisons. Deux joueurs coopèrent, en réseau local, pour sauver le plus de maisons.

**Règles.**
- La grille fait 20 x 14 cases. Chaque case a une hauteur de sol et une quantité d'eau (entiers). L'eau passe vers une case voisine plus basse et ne se crée ni ne se perd : eau sur la grille + eau évacuée = eau tombée.
- La pluie dure 120 pas (un pas = une demi-seconde), plus forte au milieu de l'averse. Un coup de tonnerre l'annonce quelques pas avant.
- Trois outils : **rigole** (creuse le sol), **sac de sable** (monte le sol ; 25 sacs, chaque sac est emporté par l'eau après 50 pas), **déboucher** un caniveau.
- Les **caniveaux** avalent l'eau. Les ordures en bouchent un toutes les douze étapes, jusqu'à ce qu'on le débouche.
- Une maison est perdue quand l'eau de sa case atteint le seuil de 12 unités.
- **Score** : 100 points par maison sauvée, plus 1 point par 10 unités d'eau évacuées.

**Victoire.** À la fin des 120 pas, plus de la moitié des maisons est sauvée.

**Défaite.** Plus de la moitié des maisons est inondée avant la fin.

**Mode à deux.** Réseau local : une machine accueille (touche H), l'autre rejoint par son adresse (touche J). Les deux machines calculent la même partie : seules les actions des joueurs circulent, appliquées au même pas sur les deux machines. Une action jouée au pas p s'applique au pas p + 2 (environ une seconde de délai).

**Son.** Pluie en fond selon l'intensité, musique, tonnerre, bruitages (creuser, sac, déboucher, caniveau bouché, maison inondée, victoire, défaite). Volume et coupure dans le jeu.

**Ce que le sujet ajoute.** Eau conservée au centième près, calculée à pas fixe et identique sur les deux machines ; caniveaux bouchés par les ordures ; eau animée (ruissellement, flaques, éclaboussures) ; pluie qui s'entend.

**Sauvegarde.** La partie seule s'enregistre toute seule toutes les 5 secondes de jeu ; le menu propose « Continuer ». Les réglages (volume, son coupé) et le meilleur score sont aussi conservés. Une partie à deux n'est pas reprise.

**Calcul de l'eau.** Dans un fil à part : l'image ne se fige pas.

**Pas encore fait.** Livraison en zip sur une autre machine.

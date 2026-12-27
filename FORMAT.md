# Format des fichiers de sauvegarde

Deux fichiers binaires, tous les nombres sont des entiers 32 bits, petit-boutiste (octet de poids faible d'abord). Chaque fichier se termine par une **somme de contrôle** (FNV-1a, 32 bits) de tout ce qui précède : un fichier tronqué ou abîmé est reconnu et refusé.

## `partie.sav` : une partie en cours (version 1)

| Contenu | Taille |
|---|---|
| Marque `PLUI` | 4 octets |
| Numéro de version (actuellement 1) | 4 |
| `pas`, `tombee`, `evacuee`, `sacs`, `maisons`, `perdues`, `graine`, `fini` | 8 x 4 |
| Pour chacune des 280 cases : `sol`, `eau`, drapeaux (1 = maison, 2 = inondée) | 280 x 3 x 4 |
| Nombre d'objets | 4 |
| Pour chaque objet : type (0 rigole, 1 sac, 2 caniveau), `x`, `y`, signature (âge du sac, ou 1 si caniveau bouché) | 4 x 4 |
| Somme de contrôle | 4 |

Ce que la sauvegarde **ne** contient **pas** : les événements en attente (sons), l'état d'une partie à deux (une partie en réseau n'est pas reprise).

## `reglages.sav` : réglages et meilleur score (version 1)

Marque `PLRG`, version, `volume` (0 à 100), `muet` (0 ou 1), `meilleur` score, somme de contrôle.

## Version et compatibilité

- Un fichier d'une **autre version** est reconnu (`VERSION_INCONNUE`) et refusé : le jeu démarre une partie neuve au lieu de lire des octets mal compris.
- Si le format change, on passe à la version 2 et on garde un lecteur de la version 1.

## Fermeture brutale

On n'écrit jamais directement dans `partie.sav` : on écrit d'abord un fichier complet `partie.sav.tmp`, puis l'ancien fichier devient `partie.sav.bak`, puis le `.tmp` prend la place. Au chargement on essaie `partie.sav`, puis `.tmp`, puis `.bak`, et on garde le premier valide. Une coupure à n'importe quel moment laisse donc au moins une sauvegarde valide. Le jeu sauvegarde tous les 10 pas (5 secondes de jeu) : au pire, les dernières secondes sont perdues.

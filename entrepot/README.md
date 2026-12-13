# Simulateur d'entrepôt logistique

Projet de fin de semestre : une équipe de robots prépare des commandes dans un entrepôt avec un sens de circulation.
Niveaux 1 et 2 du cahier des charges.

## Compilation

```
make          # compile entrepot.exe et generateur.exe
make clean    # supprime les exécutables
```

Options : `-std=c11 -Wall -Wextra -Werror -O2`, aucun avertissement.

## Utilisation

Le programme ne prend aucun argument. Tous les paramètres sont dans `src/config.h` :

| Constante | Rôle |
| `DOSSIER_SCENARIO` | dossier du scénario, relatif au dossier `entrepot/` (ex. `"scenarios/04_grand"`) |
| `AFFICHAGE_ACTIVE` | `1` : affichage interactif, `0` : mode sans affichage (rapport + ligne `SCORE`) |
| `GRAINE` | graine passée à `srand` |
| `TICKS_MAX` | nombre maximal de ticks (50 000) |
| `DELAI_AFFICHAGE_MS` | vitesse de l'affichage |
| `RACCOURCIS_ACTIFS` | `0` : règle de base seulement, `1` : raccourcis (niveau 2) |

Après modification : `make` puis, **depuis le dossier `entrepot/`** :

```
./entrepot.exe
```

En cas de scénario invalide, le programme affiche `fichier:ligne: cause` et se termine avec le code 1.

### Commandes interactives

| Touche | Action |
| Entrée | en pause : avance d'un tick ; en marche : avance de 20 ticks |
| `s` | pas à pas (un tick) |
| `p` | pause / reprise |
| `+` / `-` | plus vite / plus lent |
| `r R01` | détail du robot R01 |
| `c C0001` | détail de la commande C0001 |
| `b` / `n` | **en pause** : tick précédent / suivant dans l'historique (300 derniers ticks) |
| `q` | quitter (les statistiques sont affichées) |

## Générateur de scénarios

Programme séparé (`generateur.c`). Le dossier de sortie doit exister.

```
mkdir scenarios/mon_scenario
./generateur.exe scenarios/mon_scenario [largeur hauteur robots produits commandes graine]
```

Valeurs par défaut : `41 15 15 120 500 42`. Le scénario de référence `scenarios/05_reference`
(15 robots, 120 produits, 500 commandes) a été produit avec ces valeurs.

## Organisation du code

| Module | Contenu |
| `liste`, `pile`, `file`, `historique` | structures de données (liste simple, triée, pile, file, liste double) |
| `types.h`, `config.h` | énumérés, structures, constantes |
| `lecture` | lecture et vérification des 4 fichiers |
| `trajet` | construction des trajets (règle de base + raccourcis) |
| `mission` | tournées, affectation des commandes, calculs de batterie |
| `simulation` | un tick : arrivées, affectation, actions et déplacements, files des stations, blocage |
| `verificateur` | contrôle indépendant de chaque tick (collisions, déplacements interdits) |
| `affichage` | affichage ANSI, historique, détails |
| `main` | boucle principale et commandes interactives |

## Choix du niveau 2

- **Tournées** : un robot prend plusieurs lignes d'une commande en un trajet (`planifier_tournee`).
  Les arrêts sont dans une liste triée par ordre de passage (allées de gauche à droite, puis de haut en bas ;
  ce qui est derrière le robot passe au tour suivant). Poids max respecté ; au plus un produit fragile
  par tournée, toujours en dernier. Sinon la commande est découpée en plusieurs tournées.
- **Raccourcis** : sur le couloir haut, si la destination n'est pas devant le robot, il descend par la première allée qui le fait arriver sur le couloir bas à droite de sa destination. Chaque case faite en trop sur le couloir haut serait à refaire sur le couloir bas, donc c'est la plus courte.
- **Batterie** : avant chaque tournée, le robot compte les cases des listes (trajet + retour vers une station de charge). S'il n'a pas assez, il va d'abord se recharger. Une sécurité envoie aussi en charge un robot qui risque de ne plus atteindre une station (en gardant de quoi faire un ou deux tours si la station est occupée).
- **Affectation** : une commande va au robot libre et compatible le plus proche de son premier arrêt (on préfère ceux qui ont assez de batterie). Les express passent toujours avant les standard ; si aucun robot libre ne peut prendre une commande (ex. volumineux et robot lourd occupé), on regarde la suivante au lieu de bloquer toute la file.
- **Files des stations** : un robot s'inscrit dans la file quand il arrive devant la station. S'il n'est pas premier, il refait un tour. Un robot avec une commande qui est premier attend sur la case juste avant la case d'accès (attendre est une action autorisée), ce qui évite un tour complet. Un robot sans commande ne s'arrête jamais : il circule, et se gare dans une station de charge libre.
- **Historique** : liste doublement chaînée des 300 derniers ticks, parcourue avec `b` / `n` en pause.
- **Blocage** : si rien ne progresse pendant 20 ticks alors que des missions sont en cours, le programme affiche les robots concernés et s'arrête proprement. Un robot qui prend, dépose ou se recharge compte comme une progression (il n'est pas bloqué, il travaille).
- **Stock** : à l'arrivée d'une commande, on vérifie le stock moins ce qui est déjà promis aux commandes acceptées (`reserve`), sinon elle est refusée. Une commande qu'aucun robot de l'équipe ne peut porter est aussi refusée.

## Effet des raccourcis (mode sans affichage, graine 42)

Scénario 01_exemple :
- Sans raccourcis : 3 commandes terminées sur 3, 1 en retard, un temps moyen de 124 ticks, aucune panne et un score de 23.
- Avec raccourcis : 3 commandes terminées sur 3, aucune en retard, un temps moyen de 58 ticks, aucune panne et un score de 30.
Scénario 03_moyen :
- Sans raccourcis : 424 commandes terminées sur 500, 295 en retard, un temps moyen de 1 558 ticks, 2 pannes avec arrêt sur blocage et un score de 2 135.
- Avec raccourcis : 491 commandes terminées sur 500 (9 refusées), 339 en retard, un temps moyen de 2 613 ticks, aucune panne et un score de 2 537.
Scénario 04_grand :
- Sans raccourcis : 663 commandes terminées sur 1 000, 637 en retard, un temps moyen de 17 959 ticks, aucune panne et un score de 2 171. La simulation a atteint la limite de 50 000 ticks.
- Avec raccourcis : 968 commandes terminées sur 1 000 (32 refusées), 851 en retard, un temps moyen de 5 004 ticks, aucune panne et un score de 3 723.
Scénario 05_reference :
- Sans raccourcis : 420 commandes terminées sur 500, 350 en retard, un temps moyen de 3 246 ticks, 1 panne avec arrêt sur blocage et un score de 1 730.
- Avec raccourcis : 500 commandes terminées sur 500, 385 en retard, un temps moyen de 2 940 ticks, aucune panne et un score de 2 305.

Sans raccourcis, un robot qui rate une station doit refaire le tour complet de l'entrepôt : les trajets
sont beaucoup plus longs, et sur les grands scénarios certains robots tombent en panne.
Avec les raccourcis : 0 erreur du vérificateur et 0 panne sur les scénarios fournis, le scénario de
référence et 32 scénarios générés.

## Performance

`04_grand` (60 × 30, 20 robots, 1 000 commandes) en mode sans affichage : environ 2 s.

## Limites connues

- Beaucoup de commandes finissent en retard sur les gros scénarios : les robots lourds (lents) sont la limite du programme.
- Un robot qui n'est pas premier dans la file d'une station refait un tour : c'est la règle du sujet, mais cela coûte du temps quand les stations sont très demandées.

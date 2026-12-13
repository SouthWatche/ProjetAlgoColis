# Utilisation de l'IA

Nous avons utilisé l'ia pour realiser certaines taches du projet ainsi que l'architecture de celui ci.


## Outils utilisés

- Claude : aide pour le niveau 2.

## Pour quelles parties

- Niveau 2 : modules `trajet` (raccourcis), `mission` (tournées, affectation, batterie),
  la logique des robots dans `simulation.c` (files des stations, charge, blocage),
  `historique.c`, `generateur.c`, le Makefile et le README.
- Corrections du niveau 1 : taille de l'identifiant des stations (`id[16]`, erreur de compilation en `-O2`),
  robots qui rentraient et sortaient d'une station de charge en boucle, file de commandes standard
  bloquée par une commande qu'aucun robot libre ne pouvait prendre.
  module : `lecture.c`(comprehension)

## Erreurs rencontrées

- Pannes de batterie sur les grands scénarios : des robots attendaient leur tour devant une station
  occupée en faisant des tours complets et se vidaient. Corrigé en laissant le premier robot de la file
  (s'il a une commande) attendre juste avant la station, et en faisant charger les robots libres plus tôt.
- Robots qui changeaient de station de charge à chaque tick sans jamais en atteindre une.
- Un robot garé quittait la station pour laisser la place, puis revenait aussitôt s'y garer.
- Toutes les commandes standard bloquées derrière une commande qui demandait le seul robot lourd.

## Vérifications faites

- `gcc` et `clang` avec `-Wall -Wextra -Werror` : aucun avertissement.
- AddressSanitizer / UndefinedBehaviorSanitizer : aucune erreur mémoire, aucune fuite.
- Les 6 scénarios de `erreurs/` sont refusés avec fichier, ligne et cause (code de retour 1).
- Deux exécutions identiques donnent exactement le même résultat (déterminisme).

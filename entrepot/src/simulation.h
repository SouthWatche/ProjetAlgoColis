#ifndef SIMULATION_H
#define SIMULATION_H

#include "types.h"

void entrepot_init(Entrepot *e);
void entrepot_liberer(Entrepot *e);

/* Fait avancer toute la simulation d'un tick (arrivée des commandes, affectations,
   déplacements, prélèvements, dépôts, recharge, historique, vérificateur) */
void simulation_tick(Entrepot *e);

/* 1 si toutes les commandes sont terminées ou refusées */
int simulation_terminee(const Entrepot *e);

/* Aucun robot n'a bougé depuis TICKS_BLOCAGE ticks alors que des missions sont en cours */
int simulation_bloquee(const Entrepot *e);

/* Boucle principale (interactive ou sans affichage selon config.h) */
void simulation_lancer(Entrepot *e);

/* Statistiques de fin et ligne SCORE (dernière ligne obligatoire du mode sans affichage) */
void stats_afficher(const Entrepot *e);
void stats_afficher_score(const Entrepot *e);

#endif

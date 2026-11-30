#ifndef SIMULATION_H
#define SIMULATION_H

#include "types.h"

void entrepot_init(Entrepot *e);
void entrepot_liberer(Entrepot *e);


void simulation_tick(Entrepot *e);


int simulation_terminee(const Entrepot *e);


int simulation_bloquee(const Entrepot *e);


void simulation_lancer(Entrepot *e);


void stats_afficher(const Entrepot *e);
void stats_afficher_score(const Entrepot *e);

#endif

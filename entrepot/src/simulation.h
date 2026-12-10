#ifndef SIMULATION_H
#define SIMULATION_H

#include "types.h"

void simulation_tick(Entrepot *e);

int simulation_terminee(const Entrepot *e);

int simulation_bloquee(const Entrepot *e);
void simulation_afficher_blocage(const Entrepot *e);

void stats_afficher(const Entrepot *e);
void stats_afficher_score(const Entrepot *e);

#endif

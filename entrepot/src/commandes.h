#ifndef COMMANDES_H
#define COMMANDES_H

#include "types.h"

void quitter_files(Entrepot *e, Robot *r);
int commande_complete(Commande *c);
void terminer(Entrepot *e, Commande *c, int refusee);
void arrivees(Entrepot *e);
void affecter(Entrepot *e);

#endif
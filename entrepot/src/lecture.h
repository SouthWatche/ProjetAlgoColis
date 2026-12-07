#ifndef LECTURE_H
#define LECTURE_H

#include "types.h"




int lire_scenario(const char *dossier, Entrepot *e);

int lire_carte(const char *chemin, Entrepot *e);
int lire_produits(const char *chemin, Entrepot *e);
int lire_robots(const char *chemin, Entrepot *e);
int lire_commandes(const char *chemin, Entrepot *e);


int verifier_carte(const char *chemin, const Entrepot *e);

#endif

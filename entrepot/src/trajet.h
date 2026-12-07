#ifndef TRAJET_H
#define TRAJET_H

#include "types.h"


int construire_trajet(const Entrepot *e, Position depart, Position arrivee, Liste *trajet);


int longueur_trajet(const Liste *trajet);


int planifier_tournee(Entrepot *e, Robot *r, Commande *c);


Robot *choisir_robot(Entrepot *e, Commande *c);


int batterie_suffisante(const Entrepot *e, const Robot *r);

#endif

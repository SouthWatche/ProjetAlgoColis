#ifndef TRAJET_H
#define TRAJET_H

#include "types.h"

Position case_suivante(const Entrepot *e, Position courant, Position arrivee);

int construire_trajet(const Entrepot *e, Position depart, Position arrivee, Liste *trajet);

int longueur_trajet(const Liste *trajet);

int distance_trajet(const Entrepot *e, Position depart, Position arrivee);

#endif

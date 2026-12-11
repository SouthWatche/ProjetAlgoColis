#ifndef MISSION_H
#define MISSION_H

#include "types.h"

double robot_capacite(const Robot *r);
double robot_consommation(const Robot *r);

int robot_compatible(const Robot *r, const Commande *c);

Position position_depart(const Entrepot *e, const Robot *r, int *en_station);

Station *station_charge_proche(const Entrepot *e, Position depart);

Station *station_charge_choisir(const Entrepot *e, const Robot *r);

int planifier_tournee(const Entrepot *e, const Robot *r, Commande *c, Liste *arrets);

int longueur_tournee(const Entrepot *e, Position depart, const Liste *arrets, const Station *prep);

int batterie_suffisante(const Robot *r, int longueur);

Robot *choisir_robot(const Entrepot *e, Commande *c);

#endif

#ifndef TRAJET_H
#define TRAJET_H

#include "types.h"

/* Construit le trajet de depart vers arrivee en respectant les flèches (règle de base).
   Le trajet est une Liste de Position* (sans la case de départ). 0 si OK, -1 sinon. */
int construire_trajet(const Entrepot *e, Position depart, Position arrivee, Liste *trajet);

/* Nombre de cases du trajet */
int longueur_trajet(const Liste *trajet);

/* Construit la tournée d'un robot pour une commande : arrêts triés selon l'ordre
   de passage, en respectant poids, fragilité (dernier pris) et produits volumineux. */
int planifier_tournee(Entrepot *e, Robot *r, Commande *c);

/* Robot libre et compatible dont le trajet vers le premier arrêt est le plus court (NULL si aucun) */
Robot *choisir_robot(Entrepot *e, Commande *c);

/* Le robot a-t-il assez de batterie pour son trajet + le retour vers une station de charge ? */
int batterie_suffisante(const Entrepot *e, const Robot *r);

#endif

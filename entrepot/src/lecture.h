#ifndef LECTURE_H
#define LECTURE_H

#include "types.h"

/* Toutes les fonctions renvoient 0 si OK, -1 en cas d'erreur.
   En cas d'erreur, un message "fichier:ligne: cause" est écrit sur stderr. */

/* Lit les 4 fichiers du dossier (carte.txt, produits.csv, robots.csv, commandes.csv) */
int lire_scenario(const char *dossier, Entrepot *e);

int lire_carte(const char *chemin, Entrepot *e);
int lire_produits(const char *chemin, Entrepot *e);
int lire_robots(const char *chemin, Entrepot *e);
int lire_commandes(const char *chemin, Entrepot *e);

/* Vérifie l'organisation imposée de la carte (couloirs, colonne de retour, étagères...) */
int verifier_carte(const char *chemin, const Entrepot *e);

#endif

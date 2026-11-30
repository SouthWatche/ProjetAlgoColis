#ifndef PILE_H
#define PILE_H

#include "liste.h"

/* Pile (LIFO) : sert de bac pour les robots. Le dernier produit pris est au-dessus. */

typedef struct {
    Noeud *sommet;
    int taille;
} Pile;

void  pile_init(Pile *p);
int   pile_est_vide(const Pile *p);
int   pile_empiler(Pile *p, void *donnee);   /* 0 si OK, -1 si erreur */
void *pile_depiler(Pile *p);                 /* NULL si vide */
void *pile_sommet(const Pile *p);            /* NULL si vide, sans retirer */
void  pile_liberer(Pile *p, FonctionLiberation lib);

#endif

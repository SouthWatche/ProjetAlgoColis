#ifndef PILE_H
#define PILE_H

#include "liste.h"



typedef struct {
    Noeud *sommet;
    int taille;
} Pile;

void  pile_init(Pile *p);
int   pile_est_vide(const Pile *p);
int   pile_empiler(Pile *p, void *donnee);   
void *pile_depiler(Pile *p);                
void *pile_sommet(const Pile *p);            
void  pile_liberer(Pile *p, FonctionLiberation lib);

#endif

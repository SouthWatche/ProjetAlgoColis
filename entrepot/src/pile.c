#include <stdlib.h>
#include "pile.h"


void pile_init(Pile *p)
{
    p->sommet = NULL;
    p->taille = 0;
}


int pile_est_vide(const Pile *p)
{
    return p->taille == 0;
}


int pile_empiler(Pile *p, void *donnee)
{
    Noeud *n = malloc(sizeof(Noeud));
    if (n == NULL)
        return -1;

    n->donnee = donnee;
    n->suivant = p->sommet;   
    p->sommet = n;           
    p->taille++;
    return 0;
}


void *pile_depiler(Pile *p)
{
    Noeud *n;
    void *donnee;

    if (p->sommet == NULL)
        return NULL;

    n = p->sommet;
    donnee = n->donnee;
    p->sommet = n->suivant;  
    free(n);
    p->taille--;
    return donnee;
}


void *pile_sommet(const Pile *p)
{
    if (p->sommet == NULL)
        return NULL;
    return p->sommet->donnee;
}


void pile_liberer(Pile *p, FonctionLiberation liberation)
{
    Noeud *n = p->sommet;
    Noeud *suivant;

    while (n != NULL)
    {
        suivant = n->suivant;   
        if (liberation != NULL)
            liberation(n->donnee);
        free(n);
        n = suivant;
    }

    p->sommet = NULL;
    p->taille = 0;
}

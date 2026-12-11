#include <stdlib.h>
#include "historique.h"

void historique_init(Historique *h, int capacite)
{
    h->debut = NULL;
    h->fin = NULL;
    h->courant = NULL;
    h->taille = 0;
    h->capacite = capacite;
}

void instantane_liberer(Instantane *inst)
{
    if (inst == NULL)
        return;
    free(inst->robots);
    free(inst);
}

static void supprimer_debut(Historique *h)
{
    NoeudHisto *n = h->debut;

    if (n == NULL)
        return;
    h->debut = n->suivant;
    if (h->debut != NULL)
        h->debut->precedent = NULL;
    else
        h->fin = NULL;
    if (h->courant == n)
        h->courant = h->debut;
    instantane_liberer(n->instantane);
    free(n);
    h->taille--;
}

int historique_ajouter(Historique *h, Instantane *inst)
{
    NoeudHisto *n = malloc(sizeof(NoeudHisto));

    if (n == NULL)
        return -1;
    n->instantane = inst;
    n->suivant = NULL;
    n->precedent = h->fin;
    if (h->fin != NULL)
        h->fin->suivant = n;
    else
        h->debut = n;
    h->fin = n;
    h->courant = n;
    h->taille++;

    while (h->taille > h->capacite)
        supprimer_debut(h);
    return 0;
}

Instantane *historique_reculer(Historique *h)
{
    if (h->courant == NULL)
        return NULL;
    if (h->courant->precedent != NULL)
        h->courant = h->courant->precedent;
    return h->courant->instantane;
}

Instantane *historique_avancer(Historique *h)
{
    if (h->courant == NULL)
        return NULL;
    if (h->courant->suivant != NULL)
        h->courant = h->courant->suivant;
    return h->courant->instantane;
}

void historique_liberer(Historique *h)
{
    while (h->debut != NULL)
        supprimer_debut(h);
    h->courant = NULL;
}

#include <stdlib.h>
#include "liste.h"

void liste_init(Liste *l)
{
    l->tete = NULL;
    l->taille = 0;
}

int liste_est_vide(const Liste *l)
{
    return l->tete == NULL;
}

int liste_ajouter_debut(Liste *l, void *donnee)
{
    Noeud *n = malloc(sizeof(Noeud));
    if (n == NULL)
        return -1;
    n->donnee = donnee;
    n->suivant = l->tete;
    l->tete = n;
    l->taille++;
    return 0;
}

int liste_ajouter_fin(Liste *l, void *donnee)
{
    Noeud *n = malloc(sizeof(Noeud));
    if (n == NULL)
        return -1;
    n->donnee = donnee;
    n->suivant = NULL;
    if (l->tete == NULL) {
        l->tete = n;
    } else {
        Noeud *courant = l->tete;
        while (courant->suivant != NULL)
            courant = courant->suivant;
        courant->suivant = n;
    }
    l->taille++;
    return 0;
}

int liste_inserer_trie(Liste *l, void *donnee, FonctionComparaison cmp)
{
    Noeud *n = malloc(sizeof(Noeud));
    if (n == NULL)
        return -1;
    n->donnee = donnee;

    /* insertion en tête si la liste est vide ou si donnee passe avant la tête */
    if (l->tete == NULL || cmp(donnee, l->tete->donnee) < 0) {
        n->suivant = l->tete;
        l->tete = n;
    } else {
        Noeud *courant = l->tete;
        /* <= 0 : à égalité, le nouvel élément passe après les anciens (ordre stable) */
        while (courant->suivant != NULL && cmp(courant->suivant->donnee, donnee) <= 0)
            courant = courant->suivant;
        n->suivant = courant->suivant;
        courant->suivant = n;
    }
    l->taille++;
    return 0;
}

void *liste_retirer_tete(Liste *l)
{
    Noeud *n;
    void *donnee;

    if (l->tete == NULL)
        return NULL;
    n = l->tete;
    donnee = n->donnee;
    l->tete = n->suivant;
    free(n);
    l->taille--;
    return donnee;
}

void *liste_retirer_fin(Liste *l)
{
    Noeud *courant;
    void *donnee;

    if (l->tete == NULL)
        return NULL;
    if (l->tete->suivant == NULL)
        return liste_retirer_tete(l);
    courant = l->tete;
    while (courant->suivant->suivant != NULL)
        courant = courant->suivant;
    donnee = courant->suivant->donnee;
    free(courant->suivant);
    courant->suivant = NULL;
    l->taille--;
    return donnee;
}

int liste_supprimer(Liste *l, const void *donnee)
{
    Noeud *courant = l->tete;
    Noeud *precedent = NULL;

    while (courant != NULL) {
        if (courant->donnee == donnee) {
            if (precedent == NULL)
                l->tete = courant->suivant;
            else
                precedent->suivant = courant->suivant;
            free(courant);
            l->taille--;
            return 1;
        }
        precedent = courant;
        courant = courant->suivant;
    }
    return 0;
}

void *liste_rechercher(const Liste *l, FonctionRecherche f, const void *cle)
{
    Noeud *courant = l->tete;

    while (courant != NULL) {
        if (f(courant->donnee, cle))
            return courant->donnee;
        courant = courant->suivant;
    }
    return NULL;
}

void liste_liberer(Liste *l, FonctionLiberation lib)
{
    Noeud *courant = l->tete;

    while (courant != NULL) {
        Noeud *suivant = courant->suivant;
        if (lib != NULL)
            lib(courant->donnee);
        free(courant);
        courant = suivant;
    }
    l->tete = NULL;
    l->taille = 0;
}

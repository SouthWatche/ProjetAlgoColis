#include <stdlib.h>
#include "file.h"


void file_init(File *f)
{
    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
}


int file_est_vide(const File *f)
{
    return f->taille == 0;
}


int file_enfiler(File *f, void *donnee)
{
    Noeud *n = malloc(sizeof(Noeud));
    if (n == NULL)
        return -1;

    n->donnee = donnee;
    n->suivant = NULL;

    if (f->queue == NULL)        
        f->tete = n;
    else
        f->queue->suivant = n;   

    f->queue = n;
    f->taille++;
    return 0;
}


void *file_defiler(File *f)
{
    Noeud *n;
    void *donnee;

    if (f->tete == NULL)
        return NULL;

    n = f->tete;
    donnee = n->donnee;
    f->tete = n->suivant;

    if (f->tete == NULL)         
        f->queue = NULL;

    free(n);
    f->taille--;
    return donnee;
}


void *file_tete(const File *f)
{
    if (f->tete == NULL)
        return NULL;
    return f->tete->donnee;
}


void file_liberer(File *f, FonctionLiberation liberation)
{
    Noeud *n = f->tete;
    Noeud *suivant;

    while (n != NULL)
    {
        suivant = n->suivant;    
        if (liberation != NULL)
            liberation(n->donnee);
        free(n);
        n = suivant;
    }

    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
}


int file_contient(const File *f, const void *donnee)
{
    Noeud *n = f->tete;

    while (n != NULL)
    {
        if (n->donnee == donnee)
            return 1;
        n = n->suivant;
    }
    return 0;
}


int file_retirer(File *f, const void *donnee)
{
    Noeud *courant = f->tete;
    Noeud *precedent = NULL;

    while (courant != NULL)
    {
        if (courant->donnee == donnee)
        {
            if (precedent == NULL)
                f->tete = courant->suivant;
            else
                precedent->suivant = courant->suivant;
            if (f->queue == courant)
                f->queue = precedent;
            free(courant);
            f->taille--;
            return 1;
        }
        precedent = courant;
        courant = courant->suivant;
    }
    return 0;
}

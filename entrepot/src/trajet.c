#include <stdlib.h>
#include "trajet.h"

static int case_valide(const Entrepot *e, Position p)
{
    TYPE_CASE t;
    if (p.x < 0 || p.x >= e->largeur || p.y < 0 || p.y >= e->hauteur)
        return 0;
    t = e->carte[p.y][p.x];
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

int construire_trajet(const Entrepot *e, Position depart, Position arrivee, Liste *trajet)
{
    Position courant = depart;
    Liste nouveau;
    int compteur = 0;

    if (e == NULL || trajet == NULL || e->carte == NULL)
        return -1;
    if (!case_valide(e, depart) || !case_valide(e, arrivee))
        return -1;

    liste_init(&nouveau);
    while (courant.x != arrivee.x || courant.y != arrivee.y)
    {
        TYPE_CASE t = e->carte[courant.y][courant.x];
        Position *p;

        if (courant.y == 1 && courant.x == arrivee.x && arrivee.y > 1 &&
            e->carte[2][courant.x] == VERS_BAS)
            courant.y++;
        else if (t == VERS_DROITE)
            courant.x++;
        else if (t == VERS_GAUCHE)
            courant.x--;
        else if (t == VERS_HAUT)
            courant.y--;
        else if (t == VERS_BAS)
            courant.y++;

        compteur++;
        if (!case_valide(e, courant) || compteur > 2L * e->largeur * e->hauteur)
        {
            liste_liberer(&nouveau, free);
            return -1;
        }
        p = malloc(sizeof(Position));
        if (p == NULL)
        {
            liste_liberer(&nouveau, free);
            return -1;
        }
        *p = courant;
        if (liste_ajouter_fin(&nouveau, p) != 0)
        {
            free(p);
            liste_liberer(&nouveau, free);
            return -1;
        }
    }
    liste_liberer(trajet, free);
    *trajet = nouveau;
    return 0;
}

int longueur_trajet(const Liste *trajet)
{
    if (trajet == NULL)
        return 0;
    return trajet->taille;
}

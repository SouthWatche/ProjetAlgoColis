#include <stdlib.h>
#include "trajet.h"
#include "config.h"

static int case_valide(const Entrepot *e, Position p)
{
    TYPE_CASE t;
    if (p.x < 0 || p.x >= e->largeur || p.y < 0 || p.y >= e->hauteur)
        return 0;
    t = e->carte[p.y][p.x];
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

static int descendre_ici(const Entrepot *e, Position c, Position dest)
{
    int x;
    int xmin;

    if (c.y != 1 || c.x >= e->largeur - 2 || e->carte[2][c.x] != VERS_BAS)
        return 0;

    if (dest.x == c.x && dest.y > 1)
        return 1;

    if (!RACCOURCIS_ACTIFS)
        return 0;

    if (dest.y == 1 && dest.x >= c.x)
        return 0;

    if (dest.x > c.x && dest.y > 1 && dest.y < e->hauteur - 2
        && e->carte[dest.y][dest.x] == VERS_BAS)
        return 0;

    xmin = c.x;
    if (dest.y == e->hauteur - 2 && dest.x > xmin)
        xmin = dest.x;

    for (x = xmin; x < e->largeur - 2; x++) {
        if (e->carte[2][x] == VERS_BAS)
            return x == c.x;
    }
    return 0;
}

Position case_suivante(const Entrepot *e, Position courant, Position arrivee)
{
    TYPE_CASE t = e->carte[courant.y][courant.x];

    if (descendre_ici(e, courant, arrivee))
        courant.y++;
    else if (t == VERS_DROITE)
        courant.x++;
    else if (t == VERS_GAUCHE)
        courant.x--;
    else if (t == VERS_HAUT)
        courant.y--;
    else if (t == VERS_BAS)
        courant.y++;
    return courant;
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
        Position *p;

        courant = case_suivante(e, courant, arrivee);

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

int distance_trajet(const Entrepot *e, Position depart, Position arrivee)
{
    Position courant = depart;
    int compteur = 0;

    if (!case_valide(e, depart) || !case_valide(e, arrivee))
        return -1;
    while (courant.x != arrivee.x || courant.y != arrivee.y) {
        courant = case_suivante(e, courant, arrivee);
        compteur++;
        if (!case_valide(e, courant) || compteur > 2 * e->largeur * e->hauteur)
            return -1;
    }
    return compteur;
}

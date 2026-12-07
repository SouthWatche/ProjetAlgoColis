
#include <stdlib.h>
#include "trajet.h"

/* Verifie si une case peut etre utilisee */
static int case_valide(const Entrepot *e, int x, int y)
{
    if (x < 0 || x >= e->largeur)
        return 0;

    if (y < 0 || y >= e->hauteur)
        return 0;

    if (e->carte[y][x] == MUR || e->carte[y][x] == ETAGERE)
        return 0;

    if (e->carte[y][x] == STATION_PREPARATION ||
        e->carte[y][x] == STATION_CHARGE)
        return 0;

    return 1;
}

/* Construit le trajet entre deux positions */
int construire_trajet(const Entrepot *e, Position depart,
                      Position arrivee, Liste *trajet)
{
    int total;
    int *visite;
    int *precedent;
    int *file;
    int debut = 0;
    int fin = 0;
    int depart_num;
    int arrivee_num;
    int trouve = 0;
    int i;

    if (e == NULL || trajet == NULL || e->carte == NULL)
        return -1;

    if (!case_valide(e, depart.x, depart.y) ||
        !case_valide(e, arrivee.x, arrivee.y))
        return -1;

    total = e->largeur * e->hauteur;

    visite = calloc(total, sizeof(int));
    precedent = malloc(total * sizeof(int));
    file = malloc(total * sizeof(int));

    if (visite == NULL || precedent == NULL || file == NULL)
    {
        free(visite);
        free(precedent);
        free(file);
        return -1;
    }

    for (i = 0; i < total; i++)
        precedent[i] = -1;

    depart_num = depart.y * e->largeur + depart.x;
    arrivee_num = arrivee.y * e->largeur + arrivee.x;

    file[fin++] = depart_num;
    visite[depart_num] = 1;

    /* Recherche du chemin */
    while (debut < fin)
    {
        int courant = file[debut++];
        int x = courant % e->largeur;
        int y = courant / e->largeur;
        int nx = x;
        int ny = y;

        if (courant == arrivee_num)
        {
            trouve = 1;
            break;
        }

        /* Suit la direction de la fleche */
        if (e->carte[y][x] == VERS_DROITE)
            nx++;

        else if (e->carte[y][x] == VERS_GAUCHE)
            nx--;

        else if (e->carte[y][x] == VERS_HAUT)
            ny--;

        else if (e->carte[y][x] == VERS_BAS)
            ny++;

        /* Descend dans l'allee si la destination s'y trouve */
        if (y == 1 && arrivee.y > 1 && x == arrivee.x)
        {
            nx = x;
            ny = y + 1;
        }

        if (case_valide(e, nx, ny))
        {
            int suivant = ny * e->largeur + nx;

            if (!visite[suivant])
            {
                visite[suivant] = 1;
                precedent[suivant] = courant;
                file[fin++] = suivant;
            }
        }
    }

    /* Aucun chemin trouve */
    if (!trouve)
    {
        free(visite);
        free(precedent);
        free(file);
        return -1;
    }

    /* Reconstruit le trajet dans le bon ordre */
    {
        Liste temporaire;
        int courant = arrivee_num;

        liste_init(&temporaire);

        while (courant != depart_num)
        {
            Position *p = malloc(sizeof(Position));

            if (p == NULL)
            {
                liste_liberer(&temporaire, free);
                free(visite);
                free(precedent);
                free(file);
                return -1;
            }

            p->x = courant % e->largeur;
            p->y = courant / e->largeur;

            if (liste_ajouter_debut(&temporaire, p) != 0)
            {
                free(p);
                liste_liberer(&temporaire, free);
                free(visite);
                free(precedent);
                free(file);
                return -1;
            }

            courant = precedent[courant];
        }

        liste_liberer(trajet, free);
        *trajet = temporaire;
    }

    free(visite);
    free(precedent);
    free(file);

    return 0;
}

/* Renvoie le nombre de cases du trajet */
int longueur_trajet(const Liste *trajet)
{
    if (trajet == NULL)
        return 0;

    return trajet->taille;
}

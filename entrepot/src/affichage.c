#include <stdio.h>
#include "affichage.h"

/* Codes couleurs ANSI */
#define RESET   "\033[0m"
#define ROUGE   "\033[31m"
#define VERT    "\033[32m"
#define JAUNE   "\033[33m"
#define BLEU    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define GRIS    "\033[90m"
#define GRAS    "\033[1m"

#define EFFACER_ECRAN "\033[2J\033[H"

/* Affiche une case de la carte (sans robot dessus) */
static void afficher_case(TYPE_CASE type)
{
    switch (type) {
        case MUR:                  printf(GRIS "#" RESET);    break;
        case ETAGERE:              printf(JAUNE "S" RESET);   break;
        case VERS_HAUT:            printf(BLEU "^" RESET);    break;
        case VERS_BAS:             printf(BLEU "v" RESET);    break;
        case VERS_GAUCHE:          printf(BLEU "<" RESET);    break;
        case VERS_DROITE:          printf(BLEU ">" RESET);    break;
        case STATION_PREPARATION:  printf(MAGENTA "P" RESET); break;
        case STATION_CHARGE:       printf(VERT "C" RESET);    break;
        default:                   printf("?");               break;
    }
}

/* Cherche un robot a la position (x, y), NULL s'il n'y en a pas */
static const Robot *robot_en(const Entrepot *e, int x, int y)
{
    const Robot *r = e->robots;                 /* ADAPTER : liste des robots */
    while (r != NULL) {
        if (r->x == x && r->y == y)             /* ADAPTER : position */
            return r;
        r = r->suivant;
    }
    return NULL;
}

/* Affiche un robot avec une couleur selon son etat */
static void afficher_robot(const Robot *r)
{
    const char *couleur = VERT;

    switch (r->etat) {
        case LIBRE:      couleur = VERT;   break;
        case EN_MISSION: couleur = CYAN;   break;
        case EN_ATTENTE: couleur = JAUNE;  break;
        case EN_CHARGE:  couleur = MAGENTA; break;
        case EN_PANNE:   couleur = ROUGE;  break;
    }
    /* Dernier chiffre de l'id pour que ce soit lisible : R02 -> 2 */
    printf(GRAS "%s%c" RESET, couleur, r->id[strlen(r->id) - 1]);
}

static void afficher_carte(const Entrepot *e)
{
    for (int y = 0; y < e->hauteur; y++) {      /* ADAPTER : hauteur */
        for (int x = 0; x < e->largeur; x++) {  /* ADAPTER : largeur */
            const Robot *r = robot_en(e, x, y);
            if (r != NULL)
                afficher_robot(r);
            else
                afficher_case(e->carte[y][x]);
        }
        printf("\n");
    }
}

/* Affiche la liste des robots avec leur etat et leur batterie */
static void afficher_robots(const Entrepot *e)
{
    printf(GRAS "\nRobots :\n" RESET);
    const Robot *r = e->robots;
    while (r != NULL) {
        const char *couleur_bat = VERT;
        if (r->batterie < 20) couleur_bat = ROUGE;
        else if (r->batterie < 50) couleur_bat = JAUNE;

        printf(" %s (%d,%d) batterie : %s%.1f%%" RESET " charge : %.1f kg\n",
               r->id, r->x, r->y, couleur_bat, r->batterie, r->charge);
        r = r->suivant;
    }
}

/* Affiche les stations et leur file d'attente */
static void afficher_stations(const Entrepot *e)
{
    printf(GRAS "\nStations :\n" RESET);
    const Station *s = e->stations;             /* ADAPTER : liste des stations */
    while (s != NULL) {
        printf(" %s : file = %d/3\n", s->id, s->taille_file);  /* ADAPTER */
        s = s->suivant;
    }
}

/* Fonction principale : appelee a chaque tick */
void afficher_entrepot(const Entrepot *e)
{
    printf(EFFACER_ECRAN);
    printf(GRAS "=== Simulateur d'entrepot === tick %d ===\n\n" RESET,
           e->tick);                            /* ADAPTER : tick courant */

    afficher_carte(e);
    afficher_robots(e);
    afficher_stations(e);
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "config.h"
#include "types.h"
#include "lecture.h"
#include "affichage.h"
#include "simulation.h"

static void attendre(int ms)
{
    clock_t fin = clock() + (clock_t)ms * CLOCKS_PER_SEC / 1000;

    while (clock() < fin) {
    }
}

static void attendre_entree(void)
{
    char ligne[100];

    printf("\nAppuie sur Entree pour continuer\n");
    if (fgets(ligne, sizeof(ligne), stdin) == NULL)
        return;
}

static void liberer_commandes(Liste *l)
{
    Commande *c = liste_retirer_tete(l);

    while (c != NULL) {
        liste_liberer(&c->lignes, free);
        free(c);
        c = liste_retirer_tete(l);
    }
}

int main(void)
{
    Entrepot e;
    char argument[50];
    int delai = DELAI_AFFICHAGE_MS;
    int quitter = 0;
    int i;
    int y;
    ACTION action;

    memset(&e, 0, sizeof(e));

    if (lire_scenario(DOSSIER_SCENARIO, &e) != 0)
        return 1;

    printf("%d robots, %d produits, %d commandes lus\n",
           e.robots.taille, e.produits.taille, e.commandes_a_venir.taille);
    attendre_entree();

    while (!quitter && e.tick < TICKS_MAX) {
        afficher_entrepot(&e);
        action = lire_action(argument, sizeof(argument));

        if (action == ACTION_QUITTER) {
            quitter = 1;
        } else if (action == ACTION_PAUSE) {
            for (i = 0; i < 20; i++) {
                simulation_tick(&e);
                afficher_entrepot(&e);
                attendre(delai);
            }
        } else if (action == ACTION_PLUS_VITE) {
            if (delai > 10)
                delai = delai / 2;
        } else if (action == ACTION_PLUS_LENT) {
            delai = delai * 2;
        } else if (action == ACTION_DETAIL_ROBOT) {
            afficher_detail_robot(&e, argument);
            attendre_entree();
        } else if (action == ACTION_DETAIL_COMMANDE) {
            afficher_detail_commande(&e, argument);
            attendre_entree();
        } else if (action == ACTION_PAS_A_PAS || action == ACTION_AUCUNE) {
            simulation_tick(&e);
        }
    }

    liste_liberer(&e.robots, free);
    liste_liberer(&e.produits, free);
    liste_liberer(&e.stations, free);
    liberer_commandes(&e.commandes_a_venir);
    for (y = 0; y < e.hauteur; y++)
        free(e.carte[y]);
    free(e.carte);
    return 0;
}
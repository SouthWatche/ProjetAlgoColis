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

static void liberer_commande(void *donnee)
{
    Commande *c = donnee;
    if (c != NULL) {
        liste_liberer(&c->lignes, free);
        free(c);
    }
}

static void liberer_entrepot(Entrepot *e)
{
    Noeud *n = e->robots.tete;
    int y;
    while (n != NULL) {
        Robot *r = n->donnee;
        pile_liberer(&r->bac, NULL);
        liste_liberer(&r->trajet, free);
        liste_liberer(&r->arrets, free);
        liberer_commande(r->commande);
        n = n->suivant;
    }
    n = e->stations.tete;
    while (n != NULL) {
        Station *s = n->donnee;
        file_liberer(&s->file_attente, NULL);
        n = n->suivant;
    }
    liste_liberer(&e->robots, free);
    liste_liberer(&e->stations, free);
    liste_liberer(&e->commandes_a_venir, liberer_commande);
    liste_liberer(&e->commandes_express, liberer_commande);
    file_liberer(&e->commandes_standard, liberer_commande);
    liste_liberer(&e->commandes_terminees, liberer_commande);
    liste_liberer(&e->produits, free);
    if (e->carte != NULL) {
        for (y = 0; y < e->hauteur; y++)
            free(e->carte[y]);
        free(e->carte);
    }
}

int main(void)
{
    Entrepot e;
    char argument[50];
    char ligne[100];
    int delai = DELAI_AFFICHAGE_MS;
    int pause = 1;
    int quitter = 0;
    int i;
    ACTION action;

    memset(&e, 0, sizeof(e));
    if (lire_scenario(DOSSIER_SCENARIO, &e) != 0) {
        liberer_entrepot(&e);
        return 1;
    }
    while (!quitter && e.tick < TICKS_MAX && !simulation_terminee(&e)) {
        if (!AFFICHAGE_ACTIVE) {
            simulation_tick(&e);
            continue;
        }
        afficher_entrepot(&e);
        printf("Entree : %s\n", pause ? "un tick" : "20 ticks");
        action = lire_action(argument, sizeof(argument));
        if (action == ACTION_QUITTER)
            quitter = 1;
        else if (action == ACTION_PAUSE)
            pause = !pause;
        else if (action == ACTION_PLUS_VITE && delai > 10)
            delai /= 2;
        else if (action == ACTION_PLUS_LENT && delai < 2000)
            delai *= 2;
        else if (action == ACTION_DETAIL_ROBOT || action == ACTION_DETAIL_COMMANDE) {
            if (action == ACTION_DETAIL_ROBOT)
                afficher_detail_robot(&e, argument);
            else
                afficher_detail_commande(&e, argument);
            printf("Appuie sur Entree\n");
            if (fgets(ligne, sizeof(ligne), stdin) == NULL)
                quitter = 1;
        } else if (action == ACTION_PAS_A_PAS || action == ACTION_AUCUNE) {
            int nombre = 1;
            if (!pause && action == ACTION_AUCUNE)
                nombre = 20;
            for (i = 0; i < nombre && e.tick < TICKS_MAX && !simulation_terminee(&e); i++) {
                simulation_tick(&e);
                afficher_entrepot(&e);
                attendre(delai);
            }
        }
    }
    stats_afficher(&e);
    stats_afficher_score(&e);
    liberer_entrepot(&e);
    return 0;
}

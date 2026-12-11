#include <stdio.h>
#include <stdlib.h>
#include "commandes.h"
#include "mission.h"
#include "config.h"

void quitter_files(Entrepot *e, Robot *r)
{
    Noeud *n;
    for (n = e->stations.tete; n != NULL; n = n->suivant)
        file_retirer(&((Station *)n->donnee)->file_attente, r);
}

int commande_complete(Commande *c)
{
    Noeud *n;
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->deposee < l->quantite)
            return 0;
    }
    return 1;
}

static int stock_suffisant(Commande *c)
{
    Noeud *n, *m;
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        int besoin = 0;
        for (m = c->lignes.tete; m != NULL; m = m->suivant) {
            LigneCommande *autre = m->donnee;
            if (autre->produit == l->produit)
                besoin += autre->quantite;
        }
        if (besoin > l->produit->stock - l->produit->reserve)
            return 0;
    }
    return 1;
}

static void reserver_stock(Commande *c)
{
    Noeud *n;
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        l->produit->reserve += l->quantite;
    }
}

static int robot_disponible(Entrepot *e, Commande *c, int libre_seulement)
{
    Noeud *n;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (libre_seulement && r->commande != NULL)
            continue;
        if (r->etat != ROBOT_EN_PANNE && robot_compatible(r, c))
            return 1;
    }
    return 0;
}

static int comparer_echeance(const void *a, const void *b)
{
    const Commande *c1 = a;
    const Commande *c2 = b;
    return c1->echeance - c2->echeance;
}

void terminer(Entrepot *e, Commande *c, int refusee)
{
    c->tick_fin = e->tick + 1;
    if (refusee) {
        c->etat = CMD_REFUSEE;
        e->stats.refusees++;
    } else if (c->tick_fin > c->echeance) {
        c->etat = CMD_EN_RETARD;
        e->stats.terminees++;
        e->stats.en_retard++;
    } else {
        c->etat = CMD_TERMINEE;
        e->stats.terminees++;
    }
    if (!refusee)
        e->stats.somme_temps_preparation += c->tick_fin - c->tick_arrivee;
    liste_ajouter_fin(&e->commandes_terminees, c);
}

void arrivees(Entrepot *e)
{
    while (e->commandes_a_venir.tete != NULL) {
        Commande *c = e->commandes_a_venir.tete->donnee;
        if (c->tick_arrivee > e->tick)
            return;
        liste_retirer_tete(&e->commandes_a_venir);
        if (!stock_suffisant(c)) {
            if (!AFFICHAGE_ACTIVE)
                printf("Tick %d : commande %s refusee (stock insuffisant)\n", e->tick, c->id);
            terminer(e, c, 1);
        } else if (!robot_disponible(e, c, 0)) {
            if (!AFFICHAGE_ACTIVE)
                printf("Tick %d : commande %s refusee (aucun robot compatible)\n", e->tick, c->id);
            terminer(e, c, 1);
        } else {
            reserver_stock(c);
            c->etat = CMD_EN_ATTENTE;
            if (c->priorite == PRIO_EXPRESS)
                liste_inserer_trie(&e->commandes_express, c, comparer_echeance);
            else
                file_enfiler(&e->commandes_standard, c);
        }
    }
}

static Station *station_preparation_choisir(Entrepot *e)
{
    Station *meilleure = NULL;
    int meilleure_charge = 0;
    Noeud *n, *m;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        int charge = s->file_attente.taille;
        if (s->type != STATION_PREPARATION)
            continue;
        for (m = e->robots.tete; m != NULL; m = m->suivant) {
            Robot *r = m->donnee;
            if (r->commande != NULL && r->commande->station == s && !file_contient(&s->file_attente, r))
                charge++;
        }
        if (meilleure == NULL || charge < meilleure_charge) {
            meilleure = s;
            meilleure_charge = charge;
        }
    }
    return meilleure;
}

static int lancer_commande(Entrepot *e, Commande *c)
{
    Robot *r;

    if (!robot_disponible(e, c, 1))
        return 0;
    c->station = station_preparation_choisir(e);
    if (c->station == NULL)
        return 0;
    r = choisir_robot(e, c);
    if (r == NULL) {
        c->station = NULL;
        return 0;
    }
    c->etat = CMD_EN_PREPARATION;
    quitter_files(e, r);
    r->cible_station = NULL;
    r->commande = c;
    liste_liberer(&r->arrets, free);
    r->etat = ROBOT_EN_MISSION;
    return 1;
}

void affecter(Entrepot *e)
{
    Noeud *n, *suivant;

    for (n = e->commandes_express.tete; n != NULL; n = suivant) {
        suivant = n->suivant;
        if (lancer_commande(e, n->donnee))
            liste_supprimer(&e->commandes_express, n->donnee);
    }
    for (n = e->commandes_standard.tete; n != NULL; n = suivant) {
        suivant = n->suivant;
        if (lancer_commande(e, n->donnee))
            file_retirer(&e->commandes_standard, n->donnee);
    }
}
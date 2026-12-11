#include <stdlib.h>
#include "mission.h"
#include "trajet.h"
#include "config.h"

#define ORDRE_FRAGILE 1000000

static const double CAPACITE[] = {10, 40, 150};
static const double CONSOMMATION[] = {0.1, 0.2, 0.3};

double robot_capacite(const Robot *r)
{
    return CAPACITE[r->type];
}

double robot_consommation(const Robot *r)
{
    return CONSOMMATION[r->type];
}

int robot_compatible(const Robot *r, const Commande *c)
{
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit->poids_kg > robot_capacite(r))
            return 0;
        if (l->produit->categorie == CAT_VOLUMINEUX && r->type != ROBOT_LOURD)
            return 0;
    }
    return 1;
}

Position position_depart(const Entrepot *e, const Robot *r, int *en_station)
{
    Noeud *n;

    if (en_station != NULL)
        *en_station = 0;
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->pos.x == r->pos.x && s->pos.y == r->pos.y) {
            if (en_station != NULL)
                *en_station = 1;
            return s->acces;
        }
    }
    return r->pos;
}

static int distance_max(const Entrepot *e)
{
    return 2 * e->largeur * e->hauteur + 2;
}

Station *station_charge_proche(const Entrepot *e, Position depart)
{
    Station *meilleure = NULL;
    int meilleur_score = 0;
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        int score;

        if (s->type != STATION_CHARGE)
            continue;
        score = distance_trajet(e, depart, s->acces);
        if (score < 0)
            continue;
        if (s->file_attente.taille >= TAILLE_FILE_STATION)
            score += distance_max(e);
        if (meilleure == NULL || score < meilleur_score) {
            meilleure = s;
            meilleur_score = score;
        }
    }
    return meilleure;
}

static int robot_occupe_station(const Robot *r)
{
    return r->commande != NULL || r->batterie < SEUIL_BATTERIE_LIBRE;
}

static int robots_avant(const Station *s, const Robot *r)
{
    int nb = 0;
    Noeud *n;

    if (s->robot_present != NULL && s->robot_present != r && robot_occupe_station(s->robot_present))
        nb++;
    for (n = s->file_attente.tete; n != NULL; n = n->suivant) {
        if (n->donnee == r)
            return nb;
        nb++;
    }
    return nb;
}

static int robots_en_route(const Entrepot *e, const Station *s, const Robot *r)
{
    int nb = 0;
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        const Robot *autre = n->donnee;

        if (autre == r || autre->cible_station != s || !robot_occupe_station(autre))
            continue;
        if (file_contient(&s->file_attente, autre))
            continue;
        if (autre->pos.x == s->pos.x && autre->pos.y == s->pos.y)
            continue;
        nb++;
    }
    return nb;
}

static int tour_de_station(const Entrepot *e, const Station *s)
{
    Position apres = case_suivante(e, s->acces, s->acces);
    int d = distance_trajet(e, apres, s->acces);

    if (d < 0)
        return 2 * (e->largeur + e->hauteur);
    return d + 1;
}

Station *station_charge_choisir(const Entrepot *e, const Robot *r)
{
    Station *meilleure = NULL;
    int meilleur_score = 0;
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        int d, attente, score;

        if (s->type != STATION_CHARGE)
            continue;
        if (s->file_attente.taille >= TAILLE_FILE_STATION && !file_contient(&s->file_attente, r))
            continue;
        d = distance_trajet(e, r->pos, s->acces);
        if (d < 0)
            continue;
        attente = robots_avant(s, r) + robots_en_route(e, s, r);
        score = d + attente * tour_de_station(e, s);
        if (meilleure == NULL || score < meilleur_score) {
            meilleure = s;
            meilleur_score = score;
        }
    }
    if (meilleure == NULL)
        meilleure = station_charge_proche(e, r->pos);
    return meilleure;
}

static int ordre_passage(const Entrepot *e, Position depart, Position p)
{
    int tour = 0;
    int dans_allee = depart.y > 1 && depart.y < e->hauteur - 2
                     && e->carte[depart.y][depart.x] == VERS_BAS;

    if (depart.y == 1 && p.x < depart.x)
        tour = 1;
    if (dans_allee && (p.x != depart.x || p.y < depart.y))
        tour = 1;
    return tour * e->largeur * e->hauteur + p.x * e->hauteur + p.y;
}

static int comparer_arrets(const void *a, const void *b)
{
    const Arret *x = a;
    const Arret *y = b;

    return x->ordre - y->ordre;
}

int planifier_tournee(const Entrepot *e, const Robot *r, Commande *c, Liste *arrets)
{
    Position depart = position_depart(e, r, NULL);
    double poids = 0;
    int fragile_pris = 0;
    Noeud *n;

    liste_liberer(arrets, free);
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        int fragile = l->produit->categorie == CAT_FRAGILE;
        int nombre = l->quantite - l->deposee;
        Arret *a;

        if (nombre <= 0)
            continue;
        if (fragile) {
            if (fragile_pris)
                continue;
            nombre = 1;
        }
        while (nombre > 0 && poids + nombre * l->produit->poids_kg > robot_capacite(r))
            nombre--;
        if (nombre == 0)
            continue;

        a = malloc(sizeof(Arret));
        if (a == NULL)
            break;
        a->produit = l->produit;
        a->ligne = l;
        a->quantite = nombre;
        a->case_prelevement = l->produit->case_prelevement;
        a->ordre = ordre_passage(e, depart, a->case_prelevement);
        if (fragile) {
            a->ordre += ORDRE_FRAGILE;
            fragile_pris = 1;
        }
        poids += nombre * l->produit->poids_kg;
        if (liste_inserer_trie(arrets, a, comparer_arrets) != 0) {
            free(a);
            break;
        }
    }
    return arrets->taille;
}

static int ajouter_segment(const Entrepot *e, Position *pos, Position arrivee, int *total)
{
    Liste segment;

    liste_init(&segment);
    if (construire_trajet(e, *pos, arrivee, &segment) != 0)
        return -1;
    *total += longueur_trajet(&segment);
    liste_liberer(&segment, free);
    *pos = arrivee;
    return 0;
}

int longueur_tournee(const Entrepot *e, Position depart, const Liste *arrets, const Station *prep)
{
    Position pos = depart;
    int total = 0;
    Station *charge;
    Noeud *n;

    for (n = arrets->tete; n != NULL; n = n->suivant) {
        Arret *a = n->donnee;
        if (ajouter_segment(e, &pos, a->case_prelevement, &total) != 0)
            return -1;
    }
    if (prep != NULL) {
        if (ajouter_segment(e, &pos, prep->acces, &total) != 0)
            return -1;
        total += 2;
    }
    charge = station_charge_proche(e, pos);
    if (charge != NULL) {
        if (ajouter_segment(e, &pos, charge->acces, &total) != 0)
            return -1;
        total += 1;
    }
    return total;
}

int batterie_suffisante(const Robot *r, int longueur)
{
    if (longueur < 0)
        return 0;
    return r->batterie >= longueur * robot_consommation(r) + MARGE_BATTERIE;
}

Robot *choisir_robot(const Entrepot *e, Commande *c)
{
    Robot *meilleur = NULL;
    int meilleur_score = 0;
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        Liste arrets;
        Position depart, premier;
        int en_station, score, longueur;

        if (r->etat == ROBOT_EN_PANNE || r->commande != NULL || !robot_compatible(r, c))
            continue;
        liste_init(&arrets);
        if (planifier_tournee(e, r, c, &arrets) == 0) {
            liste_liberer(&arrets, free);
            continue;
        }
        depart = position_depart(e, r, &en_station);
        premier = ((Arret *)arrets.tete->donnee)->case_prelevement;
        score = distance_trajet(e, depart, premier);
        longueur = en_station + longueur_tournee(e, depart, &arrets, c->station);
        liste_liberer(&arrets, free);
        if (score < 0)
            continue;
        score += en_station;
        if (!batterie_suffisante(r, longueur))
            score += distance_max(e);
        if (meilleur == NULL || score < meilleur_score) {
            meilleur = r;
            meilleur_score = score;
        }
    }
    return meilleur;
}

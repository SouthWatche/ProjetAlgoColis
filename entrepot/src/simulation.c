#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simulation.h"
#include "commandes.h"
#include "trajet.h"
#include "mission.h"
#include "verificateur.h"
#include "config.h"

static int meme(Position a, Position b)
{
    return a.x == b.x && a.y == b.y;
}

static Station *station_en(Entrepot *e, Position p)
{
    Noeud *n;
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (meme(s->pos, p))
            return s;
    }
    return NULL;
}

static Position fleche(Entrepot *e, Position p)
{
    TYPE_CASE t = e->carte[p.y][p.x];
    if (t == VERS_HAUT)
        p.y--;
    else if (t == VERS_BAS)
        p.y++;
    else if (t == VERS_GAUCHE)
        p.x--;
    else if (t == VERS_DROITE)
        p.x++;
    return p;
}

static int dans_une_file(Entrepot *e, Robot *r)
{
    Noeud *n;
    for (n = e->stations.tete; n != NULL; n = n->suivant)
        if (file_contient(&((Station *)n->donnee)->file_attente, r))
            return 1;
    return 0;
}

static Position prochaine_case(Entrepot *e, Robot *r, Position dest)
{
    if (liste_est_vide(&r->trajet) || !meme(r->cible, dest)) {
        if (construire_trajet(e, r->pos, dest, &r->trajet) != 0 || liste_est_vide(&r->trajet))
            return fleche(e, r->pos);
        r->cible = dest;
    }
    return *(Position *)r->trajet.tete->donnee;
}

static Position entrer_file(Entrepot *e, Robot *r, Station *s)
{
    Station *autre;
    Position suivante;

    if (!meme(r->pos, s->acces)) {
        suivante = prochaine_case(e, r, s->acces);
        if (meme(suivante, s->acces) && s->robot_present != NULL && r->commande != NULL
            && (file_est_vide(&s->file_attente) || file_tete(&s->file_attente) == r)) {
            if (!file_contient(&s->file_attente, r))
                file_enfiler(&s->file_attente, r);
            return r->pos;
        }
        return suivante;
    }

    if (!file_contient(&s->file_attente, r) && s->file_attente.taille < TAILLE_FILE_STATION)
        file_enfiler(&s->file_attente, r);
    if (file_tete(&s->file_attente) == r && s->robot_present == NULL)
        return s->pos;
    if (s->type == STATION_CHARGE) {
        file_retirer(&s->file_attente, r);
        autre = station_charge_choisir(e, r);
        if (autre != NULL)
            r->cible_station = autre;
    }
    liste_liberer(&r->trajet, free);
    return fleche(e, r->pos);
}

static int robot_attend_station(Entrepot *e, Station *s, Robot *sauf)
{
    Noeud *n;

    if (!file_est_vide(&s->file_attente))
        return 1;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r != sauf && r->cible_station == s && (r->commande != NULL || r->batterie < SEUIL_BATTERIE_LIBRE))
            return 1;
    }
    return 0;
}

static int batterie_critique(Entrepot *e, Robot *r, int tours_securite)
{
    double conso = robot_consommation(r);
    double besoin, secours;
    Station *s;
    int d, tour;

    if (r->batterie > conso * (2 + 2 * tours_securite) * (e->largeur + e->hauteur) + MARGE_BATTERIE)
        return 0;
    s = station_charge_proche(e, r->pos);
    if (s == NULL)
        return 0;
    d = distance_trajet(e, r->pos, s->acces);
    tour = 1 + distance_trajet(e, fleche(e, s->acces), s->acces);
    besoin = conso * (d + 1) + MARGE_BATTERIE;
    secours = conso * tours_securite * tour;
    if (besoin + secours > RESERVE_MAX)
        secours = RESERVE_MAX - besoin;
    if (secours < 0)
        secours = 0;
    return r->batterie < besoin + secours;
}

static Station *station_libre_ici(Entrepot *e, Robot *r)
{
    int urgent = batterie_critique(e, r, TOURS_SECURITE);
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type != STATION_CHARGE || !meme(s->acces, r->pos) || s->robot_present != NULL)
            continue;
        if (urgent && file_est_vide(&s->file_attente))
            return s;
        if (!robot_attend_station(e, s, r))
            return s;
    }
    return NULL;
}

static Position deposer(Entrepot *e, Robot *r, Station *ici, int *actif)
{
    LigneCommande *l;

    if (r->commande == NULL || r->commande->station != ici || pile_est_vide(&r->bac))
        return ici->acces;
    l = pile_depiler(&r->bac);
    l->deposee++;
    r->charge_kg -= l->produit->poids_kg;
    if (r->charge_kg < 0)
        r->charge_kg = 0;
    if (pile_est_vide(&r->bac) && commande_complete(r->commande)) {
        terminer(e, r->commande, 0);
        r->commande = NULL;
    }
    *actif = 1;
    return r->pos;
}

static Position recharger(Entrepot *e, Robot *r, Station *ici, int *actif)
{
    if (r->commande == NULL && r->batterie >= SEUIL_BATTERIE_LIBRE && robot_attend_station(e, ici, r)) {
        r->cible_station = NULL;
        return ici->acces;
    }
    if (r->batterie < 100) {
        r->batterie += RECHARGE_PAR_TICK;
        if (r->batterie > 100)
            r->batterie = 100;
        *actif = 1;
        return r->pos;
    }
    r->cible_station = NULL;
    if (r->commande == NULL && !robot_attend_station(e, ici, r))
        return r->pos;
    return ici->acces;
}

static Position avancer_mission(Entrepot *e, Robot *r, int *actif)
{
    Arret *a;
    int longueur;

    if (liste_est_vide(&r->arrets) && pile_est_vide(&r->bac)) {
        planifier_tournee(e, r, r->commande, &r->arrets);
        longueur = longueur_tournee(e, r->pos, &r->arrets, r->commande->station);
        while (r->arrets.taille > 1 && longueur * robot_consommation(r) + MARGE_BATTERIE > 100) {
            free(liste_retirer_fin(&r->arrets));
            longueur = longueur_tournee(e, r->pos, &r->arrets, r->commande->station);
        }
        if (!batterie_suffisante(r, longueur) && r->batterie < 100 - RECHARGE_PAR_TICK) {
            liste_liberer(&r->arrets, free);
            r->cible_station = station_charge_choisir(e, r);
            if (r->cible_station != NULL)
                return entrer_file(e, r, r->cible_station);
        }
    }
    if (liste_est_vide(&r->arrets))
        return entrer_file(e, r, r->commande->station);
    a = r->arrets.tete->donnee;
    if (!meme(r->pos, a->case_prelevement))
        return prochaine_case(e, r, a->case_prelevement);
    if (a->produit->stock > 0 && pile_empiler(&r->bac, a->ligne) == 0) {
        a->produit->stock--;
        a->produit->reserve--;
        r->charge_kg += a->produit->poids_kg;
    }
    a->quantite--;
    if (a->quantite <= 0)
        free(liste_retirer_tete(&r->arrets));
    *actif = 1;
    return r->pos;
}

static int renoncer_charge(Entrepot *e, Robot *r)
{
    Station *s = r->cible_station;

    if (s == NULL || r->commande != NULL || r->batterie < SEUIL_BATTERIE_LIBRE)
        return 0;
    if (file_contient(&s->file_attente, r))
        return 0;
    return s->robot_present != NULL || robot_attend_station(e, s, r);
}

static Position proposer(Entrepot *e, Robot *r, int *actif)
{
    Station *ici = station_en(e, r->pos);
    Station *libre;
    Noeud *n;

    *actif = 0;
    if (r->etat == ROBOT_EN_PANNE)
        return r->pos;
    if (ici != NULL && ici->type == STATION_PREPARATION)
        return deposer(e, r, ici, actif);
    if (ici != NULL)
        return recharger(e, r, ici, actif);

    if (r->cible_station == NULL && batterie_critique(e, r, TOURS_SECURITE)) {
        quitter_files(e, r);
        r->cible_station = station_charge_choisir(e, r);
    }
    if (renoncer_charge(e, r))
        r->cible_station = NULL;
    if (r->cible_station != NULL || r->batterie < SEUIL_RECHARGE_PASSAGE) {
        libre = station_libre_ici(e, r);
        if (libre != NULL && libre != r->cible_station) {
            quitter_files(e, r);
            r->cible_station = libre;
        }
    }
    if (r->cible_station != NULL)
        return entrer_file(e, r, r->cible_station);
    if (r->commande != NULL)
        return avancer_mission(e, r, actif);

    if (batterie_critique(e, r, TOURS_SECURITE + 1)) {
        r->cible_station = station_charge_choisir(e, r);
        if (r->cible_station != NULL)
            return entrer_file(e, r, r->cible_station);
    }
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE && s->robot_present == NULL && !robot_attend_station(e, s, r)) {
            r->cible_station = s;
            return entrer_file(e, r, s);
        }
    }
    liste_liberer(&r->trajet, free);
    return fleche(e, r->pos);
}

static void mettre_a_jour_etat(Entrepot *e, Robot *r)
{
    Station *ici = station_en(e, r->pos);

    if (r->etat == ROBOT_EN_PANNE)
        return;
    if (ici != NULL && ici->type == STATION_CHARGE)
        r->etat = ROBOT_EN_CHARGE;
    else if (ici == NULL && dans_une_file(e, r))
        r->etat = ROBOT_EN_ATTENTE;
    else if (r->commande != NULL)
        r->etat = ROBOT_EN_MISSION;
    else
        r->etat = ROBOT_LIBRE;
}

static Instantane *instantane_creer(const Entrepot *e)
{
    Instantane *inst = malloc(sizeof(Instantane));
    Noeud *n;
    int i = 0;

    if (inst == NULL)
        return NULL;
    inst->tick = e->tick;
    inst->nb_robots = e->robots.taille;
    inst->robots = malloc((e->robots.taille + 1) * sizeof(InstantaneRobot));
    if (inst->robots == NULL) {
        free(inst);
        return NULL;
    }
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        inst->robots[i].x = r->pos.x;
        inst->robots[i].y = r->pos.y;
        inst->robots[i].etat = r->etat;
        inst->robots[i].batterie = r->batterie;
        i++;
    }
    return inst;
}

static int rang_priorite(Entrepot *e, Robot *r, Position dest)
{
    TYPE_CASE t = e->carte[r->pos.y][r->pos.x];

    if (t == STATION_CHARGE || t == STATION_PREPARATION)
        return 2;
    if (t == VERS_BAS && r->pos.x != e->largeur - 2 && dest.y == e->hauteur - 2)
        return 1;
    return 0;
}

static int case_libre(Entrepot *e, Instantane *avant, Position p)
{
    Noeud *n;
    int j;

    for (j = 0; j < avant->nb_robots; j++)
        if (avant->robots[j].x == p.x && avant->robots[j].y == p.y)
            return 0;
    for (n = e->robots.tete; n != NULL; n = n->suivant)
        if (meme(((Robot *)n->donnee)->pos, p))
            return 0;
    return 1;
}

static void deplacer(Entrepot *e, Robot *r, Position dest)
{
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (meme(s->pos, r->pos))
            s->robot_present = NULL;
        if (meme(s->pos, dest)) {
            s->robot_present = r;
            file_retirer(&s->file_attente, r);
        }
    }
    r->pos = dest;
    r->distance_totale++;
    e->stats.distance_totale++;
    r->batterie -= robot_consommation(r);
    if (r->batterie <= 0) {
        r->batterie = 0;
        if (e->carte[dest.y][dest.x] != STATION_CHARGE) {
            r->etat = ROBOT_EN_PANNE;
            e->stats.pannes++;
            quitter_files(e, r);
        }
    }
    if (r->trajet.tete != NULL && meme(*(Position *)r->trajet.tete->donnee, dest))
        free(liste_retirer_tete(&r->trajet));
    else
        liste_liberer(&r->trajet, free);
}

void simulation_tick(Entrepot *e)
{
    Instantane *avant, *apres;
    Noeud *n;
    int i, priorite, actif;
    int progres = 0;
    Position *dest = malloc((e->robots.taille + 1) * sizeof(Position));

    avant = instantane_creer(e);
    if (dest == NULL || avant == NULL) {
        free(dest);
        instantane_liberer(avant);
        e->tick = TICKS_MAX;
        return;
    }
    arrivees(e);
    affecter(e);

    i = 0;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        dest[i] = proposer(e, r, &actif);
        if (actif)
            progres = 1;
        if (r->type == ROBOT_LOURD && e->tick % 2 != 0)
            dest[i] = r->pos;
        i++;
    }

    for (priorite = 0; priorite < 3; priorite++) {
        i = 0;
        for (n = e->robots.tete; n != NULL; n = n->suivant) {
            Robot *r = n->donnee;
            if (rang_priorite(e, r, dest[i]) == priorite && !meme(r->pos, dest[i])
                && case_libre(e, avant, dest[i])) {
                deplacer(e, r, dest[i]);
                progres = 1;
            }
            i++;
        }
    }

    for (n = e->robots.tete; n != NULL; n = n->suivant)
        mettre_a_jour_etat(e, n->donnee);
    verifier_tick(e, avant);

    if (progres)
        e->ticks_sans_mouvement = 0;
    else
        e->ticks_sans_mouvement++;
    e->tick++;

    apres = instantane_creer(e);
    if (apres != NULL && historique_ajouter(&e->historique, apres) != 0)
        instantane_liberer(apres);
    free(dest);
    instantane_liberer(avant);
}

int simulation_terminee(const Entrepot *e)
{
    Noeud *n;

    if (e->commandes_a_venir.taille > 0 || e->commandes_express.taille > 0 || e->commandes_standard.taille > 0)
        return 0;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != ROBOT_EN_PANNE)
            return 0;
    }
    return 1;
}

int simulation_bloquee(const Entrepot *e)
{
    Noeud *n;

    if (e->ticks_sans_mouvement < TICKS_BLOCAGE)
        return 0;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != ROBOT_EN_PANNE)
            return 1;
    }
    return 0;
}

void simulation_afficher_blocage(const Entrepot *e)
{
    Noeud *n;

    printf("\nBLOCAGE : aucun robot n'a bouge depuis %d ticks (tick %d)\n", e->ticks_sans_mouvement, e->tick);
    printf("Robots concernes :\n");
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL)
            printf(" %s en (%d,%d), commande %s, batterie %.1f%%\n",
                   r->id, r->pos.x, r->pos.y, r->commande->id, r->batterie);
    }
}

void stats_afficher(const Entrepot *e)
{
    printf("Terminees : %d\nEn retard : %d\nRefusees : %d\nErreurs : %d\nPannes : %d\nDistance : %ld\n",
           e->stats.terminees, e->stats.en_retard, e->stats.refusees, e->stats.erreurs,
           e->stats.pannes, e->stats.distance_totale);
    printf("Raccourcis : %s\n", RACCOURCIS_ACTIFS ? "actives" : "desactives");
    if (e->stats.terminees > 0)
        printf("Temps moyen : %.2f ticks\n", (double)e->stats.somme_temps_preparation / e->stats.terminees);
}

void stats_afficher_score(const Entrepot *e)
{
    int a_l_heure = e->stats.terminees - e->stats.en_retard;
    int score = 10 * a_l_heure + 3 * e->stats.en_retard - 50 * e->stats.erreurs - 20 * e->stats.pannes;

    printf("SCORE;%d;terminees=%d;en_retard=%d;refusees=%d;erreurs=%d;pannes=%d;ticks=%d\n",
           score, e->stats.terminees, e->stats.en_retard, e->stats.refusees,
           e->stats.erreurs, e->stats.pannes, e->tick);
}
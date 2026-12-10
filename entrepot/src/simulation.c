#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simulation.h"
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
    if (t == VERS_HAUT) p.y--;
    else if (t == VERS_BAS) p.y++;
    else if (t == VERS_GAUCHE) p.x--;
    else if (t == VERS_DROITE) p.x++;
    return p;
}

static void quitter_files(Entrepot *e, Robot *r)
{
    Noeud *n;
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        file_retirer(&s->file_attente, r);
    }
}

static int dans_une_file(Entrepot *e, Robot *r)
{
    Noeud *n;
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (file_contient(&s->file_attente, r))
            return 1;
    }
    return 0;
}

static int commande_complete(Commande *c)
{
    Noeud *n = c->lignes.tete;
    while (n != NULL) {
        LigneCommande *l = n->donnee;
        if (l->deposee < l->quantite) return 0;
        n = n->suivant;
    }
    return 1;
}

static int stock_suffisant(Entrepot *e, Commande *c)
{
    Noeud *n = c->lignes.tete;
    (void)e;
    while (n != NULL) {
        LigneCommande *l = n->donnee;
        Noeud *m = c->lignes.tete;
        long besoin = 0;
        while (m != NULL) {
            LigneCommande *a = m->donnee;
            if (a->produit == l->produit) besoin += a->quantite;
            m = m->suivant;
        }
        if (besoin > l->produit->stock - l->produit->reserve) return 0;
        n = n->suivant;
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

static int robot_compatible_existe(Entrepot *e, Commande *c)
{
    Noeud *n;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->etat != ROBOT_EN_PANNE && robot_compatible(r, c))
            return 1;
    }
    return 0;
}

static int comparer(const void *a, const void *b)
{
    const Commande *c = a, *d = b;
    return (c->echeance > d->echeance) - (c->echeance < d->echeance);
}

static void terminer(Entrepot *e, Commande *c, int refusee)
{
    c->tick_fin = e->tick + 1;
    if (refusee) { c->etat = CMD_REFUSEE; e->stats.refusees++; }
    else {
        c->etat = CMD_TERMINEE;
        e->stats.terminees++;
        if (c->tick_fin > c->echeance) { c->etat = CMD_EN_RETARD; e->stats.en_retard++; }
        e->stats.somme_temps_preparation += c->tick_fin - c->tick_arrivee;
    }
    liste_ajouter_fin(&e->commandes_terminees, c);
}

static void arrivees(Entrepot *e)
{
    while (e->commandes_a_venir.tete != NULL) {
        Commande *c = e->commandes_a_venir.tete->donnee;
        if (c->tick_arrivee > e->tick) break;
        liste_retirer_tete(&e->commandes_a_venir);
        if (!stock_suffisant(e, c) || !robot_compatible_existe(e, c)) {
            if (!AFFICHAGE_ACTIVE)
                printf("Tick %d : commande %s refusee (%s)\n", e->tick, c->id,
                       stock_suffisant(e, c) ? "aucun robot compatible" : "stock insuffisant");
            terminer(e, c, 1);
        } else {
            reserver_stock(c);
            c->etat = CMD_EN_ATTENTE;
            if (c->priorite == PRIO_EXPRESS) liste_inserer_trie(&e->commandes_express, c, comparer);
            else file_enfiler(&e->commandes_standard, c);
        }
    }
}

static Station *station_preparation_choisir(Entrepot *e)
{
    Noeud *n;
    Station *meilleure = NULL;
    int meilleure_charge = 0;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        Noeud *m;
        int charge = s->file_attente.taille;
        if (s->type != STATION_PREPARATION)
            continue;
        for (m = e->robots.tete; m != NULL; m = m->suivant) {
            Robot *r = m->donnee;
            if (r->commande != NULL && r->commande->station == s
                && !file_contient(&s->file_attente, r))
                charge++;
        }
        if (meilleure == NULL || charge < meilleure_charge) {
            meilleure = s;
            meilleure_charge = charge;
        }
    }
    return meilleure;
}

static int robot_libre_compatible(Entrepot *e, Commande *c)
{
    Noeud *n;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande == NULL && r->etat != ROBOT_EN_PANNE && robot_compatible(r, c))
            return 1;
    }
    return 0;
}

static int lancer_commande(Entrepot *e, Commande *c)
{
    Robot *r;
    Station *s;

    if (!robot_libre_compatible(e, c))
        return 0;
    s = station_preparation_choisir(e);
    if (s == NULL)
        return 0;
    c->station = s;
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

static void affecter(Entrepot *e)
{
    Noeud *n;
    Noeud *suivant;

    for (n = e->commandes_express.tete; n != NULL; n = suivant) {
        Commande *c = n->donnee;
        suivant = n->suivant;
        if (lancer_commande(e, c))
            liste_supprimer(&e->commandes_express, c);
    }
    for (n = e->commandes_standard.tete; n != NULL; n = suivant) {
        Commande *c = n->donnee;
        suivant = n->suivant;
        if (lancer_commande(e, c))
            file_retirer(&e->commandes_standard, c);
    }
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
        if (r != sauf && r->cible_station == s
            && (r->commande != NULL || r->batterie < SEUIL_BATTERIE_LIBRE))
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
    Noeud *n;
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE && meme(s->acces, r->pos) && s->robot_present == NULL
            && !robot_attend_station(e, s, r))
            return s;
    }
    return NULL;
}

static Position action_station(Entrepot *e, Robot *r, Station *ici, int *actif)
{
    if (ici->type == STATION_PREPARATION) {
        if (r->commande != NULL && r->commande->station == ici && !pile_est_vide(&r->bac)) {
            LigneCommande *a = pile_depiler(&r->bac);
            a->deposee++;
            r->charge_kg -= a->produit->poids_kg;
            if (r->charge_kg < 0) r->charge_kg = 0;
            if (pile_est_vide(&r->bac) && commande_complete(r->commande)) {
                terminer(e, r->commande, 0);
                r->commande = NULL;
            }
            *actif = 1;
            return r->pos;
        }
        return ici->acces;
    }

    if (r->commande == NULL && r->batterie >= SEUIL_BATTERIE_LIBRE && robot_attend_station(e, ici, r)) {
        r->cible_station = NULL;
        return ici->acces;
    }
    if (r->batterie < 100) {
        r->batterie += RECHARGE_PAR_TICK;
        if (r->batterie > 100) r->batterie = 100;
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

    if (liste_est_vide(&r->arrets) && pile_est_vide(&r->bac)) {
        int longueur;
        planifier_tournee(e, r, r->commande, &r->arrets);
        longueur = longueur_tournee(e, r->pos, &r->arrets, r->commande->station);
        while (r->arrets.taille > 1
               && longueur * robot_consommation(r) + MARGE_BATTERIE > 100) {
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

    if (!liste_est_vide(&r->arrets)) {
        a = r->arrets.tete->donnee;
        if (meme(r->pos, a->case_prelevement)) {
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
        return prochaine_case(e, r, a->case_prelevement);
    }

    return entrer_file(e, r, r->commande->station);
}

static Position proposer(Entrepot *e, Robot *r, int *actif)
{
    Station *ici = station_en(e, r->pos);
    Noeud *n;

    *actif = 0;
    if (r->etat == ROBOT_EN_PANNE)
        return r->pos;
    if (ici != NULL)
        return action_station(e, r, ici, actif);

    if (r->cible_station == NULL && batterie_critique(e, r, TOURS_SECURITE)) {
        quitter_files(e, r);
        r->cible_station = station_charge_choisir(e, r);
    }

    if (r->cible_station != NULL && r->commande == NULL && r->batterie >= SEUIL_BATTERIE_LIBRE
        && !file_contient(&r->cible_station->file_attente, r)
        && (r->cible_station->robot_present != NULL || robot_attend_station(e, r->cible_station, r)))
        r->cible_station = NULL;

    if (r->cible_station != NULL || r->batterie < SEUIL_RECHARGE_PASSAGE) {
        Station *libre = station_libre_ici(e, r);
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
        if (s->type == STATION_CHARGE && s->robot_present == NULL
            && !robot_attend_station(e, s, r)) {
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

    if (r->etat == ROBOT_EN_PANNE) return;
    if (ici != NULL && ici->type == STATION_CHARGE) r->etat = ROBOT_EN_CHARGE;
    else if (dans_une_file(e, r) && ici == NULL) r->etat = ROBOT_EN_ATTENTE;
    else if (r->commande != NULL) r->etat = ROBOT_EN_MISSION;
    else r->etat = ROBOT_LIBRE;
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

void simulation_tick(Entrepot *e)
{
    Instantane *avant;
    Instantane *apres;
    Noeud *n;
    int i, j, priorite;
    int nb = e->robots.taille;
    int progres = 0;
    Position *dest = malloc((nb + 1) * sizeof(Position));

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
        int actif;
        dest[i] = proposer(e, r, &actif);
        if (actif) progres = 1;
        if (r->type == ROBOT_LOURD && e->tick % 2 != 0) dest[i] = r->pos;
        i++;
    }

    for (priorite = 0; priorite < 3; priorite++) {
        i = 0;
        for (n = e->robots.tete; n != NULL; n = n->suivant, i++) {
            Robot *r = n->donnee;
            TYPE_CASE t = e->carte[r->pos.y][r->pos.x];
            int rang = 0, libre = 1;
            Noeud *m;
            if (t == STATION_CHARGE || t == STATION_PREPARATION) rang = 2;
            else if (t == VERS_BAS && r->pos.x != e->largeur - 2 && dest[i].y == e->hauteur - 2) rang = 1;
            if (rang != priorite || meme(r->pos, dest[i])) continue;
            for (j = 0; j < nb; j++) if (avant->robots[j].x == dest[i].x && avant->robots[j].y == dest[i].y) libre = 0;
            for (m = e->robots.tete; m != NULL; m = m->suivant) if (meme(((Robot *)m->donnee)->pos, dest[i])) libre = 0;
            if (!libre) continue;
            for (m = e->stations.tete; m != NULL; m = m->suivant) {
                Station *s = m->donnee;
                if (meme(s->pos, r->pos)) s->robot_present = NULL;
                if (meme(s->pos, dest[i])) {
                    s->robot_present = r;
                    file_retirer(&s->file_attente, r);
                }
            }
            r->pos = dest[i];
            r->distance_totale++;
            e->stats.distance_totale++;
            r->batterie -= robot_consommation(r);
            progres = 1;
            if (r->batterie <= 0) {
                r->batterie = 0;
                if (e->carte[r->pos.y][r->pos.x] != STATION_CHARGE) {
                    r->etat = ROBOT_EN_PANNE;
                    e->stats.pannes++;
                    quitter_files(e, r);
                }
            }
            if (r->trajet.tete != NULL && meme(*(Position *)r->trajet.tete->donnee, r->pos))
                free(liste_retirer_tete(&r->trajet));
            else
                liste_liberer(&r->trajet, free);
            dest[i] = r->pos;
        }
    }

    for (n = e->robots.tete; n != NULL; n = n->suivant)
        mettre_a_jour_etat(e, n->donnee);

    verifier_tick(e, avant);

    if (progres) e->ticks_sans_mouvement = 0;
    else e->ticks_sans_mouvement++;

    e->tick++;
    apres = instantane_creer(e);
    if (apres != NULL && historique_ajouter(&e->historique, apres) != 0)
        instantane_liberer(apres);
    free(dest);
    instantane_liberer(avant);
}

int simulation_terminee(const Entrepot *e)
{
    Noeud *n = e->robots.tete;
    if (e->commandes_a_venir.taille || e->commandes_express.taille || e->commandes_standard.taille) return 0;
    while (n != NULL) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != ROBOT_EN_PANNE) return 0;
        n = n->suivant;
    }
    return 1;
}

int simulation_bloquee(const Entrepot *e)
{
    Noeud *n;
    int missions = 0;

    if (e->ticks_sans_mouvement < TICKS_BLOCAGE)
        return 0;
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != ROBOT_EN_PANNE)
            missions = 1;
    }
    return missions;
}

void simulation_afficher_blocage(const Entrepot *e)
{
    Noeud *n;

    printf("\nBLOCAGE : aucun robot n'a bouge depuis %d ticks (tick %d)\n",
           e->ticks_sans_mouvement, e->tick);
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
    if (e->stats.terminees) printf("Temps moyen : %.2f ticks\n", (double)e->stats.somme_temps_preparation / e->stats.terminees);
}

void stats_afficher_score(const Entrepot *e)
{
    int score = 10 * (e->stats.terminees - e->stats.en_retard) + 3 * e->stats.en_retard - 50 * e->stats.erreurs - 20 * e->stats.pannes;
    printf("SCORE;%d;terminees=%d;en_retard=%d;refusees=%d;erreurs=%d;pannes=%d;ticks=%d\n", score, e->stats.terminees, e->stats.en_retard, e->stats.refusees, e->stats.erreurs, e->stats.pannes, e->tick);
}

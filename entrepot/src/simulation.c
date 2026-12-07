#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simulation.h"
#include "trajet.h"
#include "verificateur.h"
#include "config.h"

static int meme(Position a, Position b)
{
    return a.x == b.x && a.y == b.y;
}

static double capacite(Robot *r)
{
    if (r->type == ROBOT_LEGER) return 10;
    if (r->type == ROBOT_STANDARD) return 40;
    return 150;
}

static double consommation(Robot *r)
{
    if (r->type == ROBOT_LEGER) return 0.1;
    if (r->type == ROBOT_STANDARD) return 0.2;
    return 0.3;
}

static LigneCommande *ligne_restante(Commande *c)
{
    Noeud *n = c->lignes.tete;
    while (n != NULL) {
        LigneCommande *l = n->donnee;
        if (l->deposee < l->quantite) return l;
        n = n->suivant;
    }
    return NULL;
}

static int compatible(Robot *r, Commande *c)
{
    Noeud *n = c->lignes.tete;
    while (n != NULL) {
        LigneCommande *l = n->donnee;
        if (l->produit->poids_kg > capacite(r)) return 0;
        if (l->produit->categorie == CAT_VOLUMINEUX && r->type != ROBOT_LOURD) return 0;
        n = n->suivant;
    }
    return 1;
}

static int stock_suffisant(Entrepot *e, Commande *c)
{
    Noeud *n = c->lignes.tete;
    while (n != NULL) {
        LigneCommande *l = n->donnee;
        Noeud *m = c->lignes.tete;
        long besoin = 0;
        while (m != NULL) {
            LigneCommande *a = m->donnee;
            if (a->produit == l->produit) besoin += a->quantite;
            m = m->suivant;
        }
        if (besoin > l->produit->stock) return 0;
        (void)e;
        n = n->suivant;
    }
    return 1;
}

static int comparer(const void *a, const void *b)
{
    const Commande *c = a, *d = b;
    return (c->echeance > d->echeance) - (c->echeance < d->echeance);
}

static Station *station_choisir(Entrepot *e, TYPE_CASE type)
{
    Noeud *n = e->stations.tete;
    Station *s = NULL;
    while (n != NULL) {
        Station *t = n->donnee;
        if (t->type == type && (s == NULL || t->file_attente.taille < s->file_attente.taille)) s = t;
        n = n->suivant;
    }
    return s;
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
        if (!stock_suffisant(e,c)) terminer(e,c,1);
        else {
            c->etat = CMD_EN_ATTENTE;
            if (c->priorite == PRIO_EXPRESS) liste_inserer_trie(&e->commandes_express,c,comparer);
            else file_enfiler(&e->commandes_standard,c);
        }
    }
}

static void affecter(Entrepot *e)
{
    Noeud *n = e->robots.tete;
    while (n != NULL) {
        Robot *r = n->donnee;
        Commande *c = NULL;
        if (e->commandes_express.tete != NULL) c = e->commandes_express.tete->donnee;
        else c = file_tete(&e->commandes_standard);
        if (c == NULL) return;
        if (r->etat == ROBOT_LIBRE && r->commande == NULL && r->batterie > 30 && compatible(r,c)) {
            Station *s = station_choisir(e,STATION_PREPARATION);
            if (s == NULL) return;
            if (c->priorite == PRIO_EXPRESS) liste_retirer_tete(&e->commandes_express);
            else file_defiler(&e->commandes_standard);
            c->station = s;
            c->etat = CMD_EN_PREPARATION;
            r->commande = c;
            r->etat = ROBOT_EN_MISSION;
        }
        n = n->suivant;
    }
}

static int entrer_file(Station *s, Robot *r)
{
    Noeud *n = s->file_attente.tete;
    while (n != NULL) {
        if (n->donnee == r) return 1;
        n = n->suivant;
    }
    if (s->file_attente.taille >= TAILLE_FILE_STATION) return 0;
    return file_enfiler(&s->file_attente,r) == 0;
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

static Position proposer(Entrepot *e, Robot *r)
{
    Noeud *n = e->stations.tete;
    LigneCommande *l = NULL;
    Station *s = NULL;
    Position p = r->pos;
    if (r->etat == ROBOT_EN_PANNE) return p;
    while (n != NULL) {
        Station *t = n->donnee;
        if (meme(t->pos,p)) {
            if (t->type == STATION_CHARGE && r->batterie < 100) {
                r->batterie += RECHARGE_PAR_TICK;
                if (r->batterie > 100) r->batterie = 100;
                return p;
            }
            if (t->type == STATION_PREPARATION && !pile_est_vide(&r->bac)) {
                LigneCommande *a = pile_depiler(&r->bac);
                a->deposee++;
                r->charge_kg -= a->produit->poids_kg;
                if (pile_est_vide(&r->bac) && ligne_restante(r->commande) == NULL) {
                    terminer(e,r->commande,0);
                    r->commande = NULL;
                }
                return p;
            }
            return t->acces;
        }
        n = n->suivant;
    }
    if (r->commande != NULL) l = ligne_restante(r->commande);
    if (r->batterie <= 30 && pile_est_vide(&r->bac)) s = station_choisir(e,STATION_CHARGE);
    if (s == NULL && l != NULL) {
        if (r->bac.taille > 0 && (r->bac.taille >= l->quantite-l->deposee || r->charge_kg+l->produit->poids_kg > capacite(r) || l->produit->categorie == CAT_FRAGILE || l->produit->stock == 0)) s = r->commande->station;
        else if (meme(p,l->produit->case_prelevement)) {
            if (l->produit->stock > 0 && pile_empiler(&r->bac,l) == 0) {
                l->produit->stock--;
                r->charge_kg += l->produit->poids_kg;
            } else if (pile_est_vide(&r->bac)) {
                terminer(e,r->commande,1);
                r->commande = NULL;
                r->etat = ROBOT_LIBRE;
            }
            return p;
        }
    }
    if (s != NULL) {
        if (entrer_file(s,r) && meme(p,s->acces) && file_tete(&s->file_attente) == r && s->robot_present == NULL) return s->pos;
        if (!meme(p,s->acces) && construire_trajet(e,p,s->acces,&r->trajet) == 0 && r->trajet.tete != NULL) return *(Position *)r->trajet.tete->donnee;
    } else if (l != NULL && construire_trajet(e,p,l->produit->case_prelevement,&r->trajet) == 0 && r->trajet.tete != NULL) return *(Position *)r->trajet.tete->donnee;
    return fleche(e,p);
}

void simulation_tick(Entrepot *e)
{
    Instantane avant;
    Noeud *n;
    int i,j,priorite;
    int nb = e->robots.taille;
    Position *dest = malloc((nb+1)*sizeof(Position));
    avant.robots = malloc((nb+1)*sizeof(InstantaneRobot));
    if (dest == NULL || avant.robots == NULL) { free(dest); free(avant.robots); e->tick = TICKS_MAX; return; }
    avant.tick = e->tick;
    avant.nb_robots = nb;
    arrivees(e);
    affecter(e);
    i=0;
    for (n=e->robots.tete;n!=NULL;n=n->suivant) {
        Robot *r=n->donnee;
        avant.robots[i].x=r->pos.x;
        avant.robots[i].y=r->pos.y;
        avant.robots[i].etat=r->etat;
        avant.robots[i].batterie=r->batterie;
        dest[i]=proposer(e,r);
        if (r->type==ROBOT_LOURD && e->tick%2!=0) dest[i]=r->pos;
        i++;
    }
    for (priorite=0;priorite<3;priorite++) {
        i=0;
        for (n=e->robots.tete;n!=NULL;n=n->suivant,i++) {
            Robot *r=n->donnee;
            TYPE_CASE t=e->carte[r->pos.y][r->pos.x];
            int rang=0, libre=1;
            Noeud *m;
            if (t==STATION_CHARGE || t==STATION_PREPARATION) rang=2;
            else if (t==VERS_BAS && r->pos.x!=e->largeur-2 && dest[i].y==e->hauteur-2) rang=1;
            if (rang!=priorite || meme(r->pos,dest[i])) continue;
            for(j=0;j<nb;j++) if(avant.robots[j].x==dest[i].x && avant.robots[j].y==dest[i].y) libre=0;
            for(m=e->robots.tete;m!=NULL;m=m->suivant) if(meme(((Robot *)m->donnee)->pos,dest[i])) libre=0;
            if(!libre) continue;
            for(m=e->stations.tete;m!=NULL;m=m->suivant) {
                Station *s=m->donnee;
                if(meme(s->pos,r->pos)) { s->robot_present=NULL; r->etat=r->commande?ROBOT_EN_MISSION:ROBOT_LIBRE; }
                if(meme(s->pos,dest[i])) { s->robot_present=r; file_defiler(&s->file_attente); if(s->type==STATION_CHARGE) r->etat=ROBOT_EN_CHARGE; }
            }
            r->pos=dest[i];
            r->distance_totale++;
            e->stats.distance_totale++;
            r->batterie-=consommation(r);
            if(r->batterie<=0) {
                r->batterie=0;
                if(e->carte[r->pos.y][r->pos.x]!=STATION_CHARGE) { r->etat=ROBOT_EN_PANNE; e->stats.pannes++; }
            }
            if(r->trajet.tete!=NULL && meme(*(Position *)r->trajet.tete->donnee,r->pos)) free(liste_retirer_tete(&r->trajet));
            dest[i]=r->pos;
        }
    }
    verifier_tick(e,&avant);
    e->tick++;
    free(dest);
    free(avant.robots);
}

int simulation_terminee(const Entrepot *e)
{
    Noeud *n=e->robots.tete;
    if(e->commandes_a_venir.taille || e->commandes_express.taille || e->commandes_standard.taille) return 0;
    while(n!=NULL) { if(((Robot *)n->donnee)->commande!=NULL) return 0; n=n->suivant; }
    return 1;
}

void stats_afficher(const Entrepot *e)
{
    printf("Terminees : %d\nEn retard : %d\nRefusees : %d\nErreurs : %d\nDistance : %ld\n",e->stats.terminees,e->stats.en_retard,e->stats.refusees,e->stats.erreurs,e->stats.distance_totale);
    if(e->stats.terminees) printf("Temps moyen : %.2f ticks\n",(double)e->stats.somme_temps_preparation/e->stats.terminees);
}

void stats_afficher_score(const Entrepot *e)
{
    int score=10*(e->stats.terminees-e->stats.en_retard)+3*e->stats.en_retard-50*e->stats.erreurs-20*e->stats.pannes;
    printf("SCORE;%d;terminees=%d;en_retard=%d;refusees=%d;erreurs=%d;pannes=%d;ticks=%d\n",score,e->stats.terminees,e->stats.en_retard,e->stats.refusees,e->stats.erreurs,e->stats.pannes,e->tick);
}

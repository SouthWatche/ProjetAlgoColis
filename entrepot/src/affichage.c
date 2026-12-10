#include <stdio.h>
#include <string.h>
#include "affichage.h"
#include "config.h"

#define RESET "\033[0m"
#define ROUGE "\033[31m"
#define VERT  "\033[32m"
#define JAUNE "\033[33m"
#define BLEU  "\033[34m"
#define CYAN  "\033[36m"

static const char *noms_etat[] = {"LIBRE", "EN_MISSION", "EN_ATTENTE", "EN_CHARGE", "EN_PANNE"};
static const char *noms_type[] = {"LEGER", "STANDARD", "LOURD"};
static const char *noms_cmd[] = {"A_VENIR", "EN_ATTENTE", "EN_PREPARATION", "TERMINEE", "EN_RETARD", "REFUSEE"};
static const char symboles[] = {'#', 'S', '^', 'v', '<', '>', 'P', 'C'};

void effacer_ecran(void)
{
    printf("\033[2J\033[H");
}

static const Robot *robot_en(const Entrepot *e, int x, int y)
{
    const Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        const Robot *r = (const Robot *)n->donnee;
        if (r->pos.x == x && r->pos.y == y)
            return r;
    }
    return NULL;
}

void afficher_entrepot(const Entrepot *e)
{
    int x, y;
    int largeur_case = 3;
    const Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        const Robot *r = n->donnee;
        if ((int)strlen(r->id) > largeur_case)
            largeur_case = (int)strlen(r->id);
    }

    effacer_ecran();
    printf("Tick %d\n\n", e->tick);

    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            const Robot *r = robot_en(e, x, y);
            TYPE_CASE t = e->carte[y][x];

            if (r != NULL)
                printf(CYAN "%*s " RESET, largeur_case, r->id);
            else if (t == ETAGERE)
                printf(BLEU "%*s " RESET, largeur_case, "S");
            else if (t == STATION_PREPARATION)
                printf(JAUNE "%*s " RESET, largeur_case, "P");
            else if (t == STATION_CHARGE)
                printf(VERT "%*s " RESET, largeur_case, "C");
            else
                printf("%*c ", largeur_case, symboles[t]);
        }
        printf("\n");
    }

    printf("\nRobots :\n");
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        const Robot *r = (const Robot *)n->donnee;
        printf(" %s (%d,%d) %s batterie %.0f%%\n",
               r->id, r->pos.x, r->pos.y, noms_etat[r->etat], r->batterie);
    }

    printf("\nStations :\n");
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        const Station *s = (const Station *)n->donnee;
        const Noeud *tmp = s->file_attente.tete;
        printf(" %s (%d,%d) : file %d/%d", s->id, s->pos.x, s->pos.y,
               s->file_attente.taille, TAILLE_FILE_STATION);
        while (tmp != NULL) {
            const Robot *r = tmp->donnee;
            printf(" %s", r->id);
            tmp = tmp->suivant;
        }
        if (s->robot_present != NULL)
            printf(" | Present : %s", s->robot_present->id);
        printf("\n");
    }

    printf("\nterminees : %d  en retard : %d  refusees : %d  pannes : %d  erreurs : %d\n",
           e->stats.terminees, e->stats.en_retard, e->stats.refusees,
           e->stats.pannes, e->stats.erreurs);
    printf("Legende : # mur | S etagere | P preparation | C charge\n");
    printf("p pause/reprise | s pas a pas | + / - vitesse\n");
    printf("r ID : detail robot | c ID : detail commande | q quitter\n");
    printf("en pause : b tick precedent | n tick suivant (historique)\n");
}

void afficher_instantane(const Entrepot *e, const Instantane *inst)
{
    int x, y, i;
    const Noeud *n;

    effacer_ecran();
    printf("HISTORIQUE - tick %d (tick actuel : %d)\n\n", inst->tick, e->tick);
    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            const char *id = NULL;
            TYPE_CASE t = e->carte[y][x];

            i = 0;
            for (n = e->robots.tete; n != NULL && i < inst->nb_robots; n = n->suivant, i++) {
                if (inst->robots[i].x == x && inst->robots[i].y == y)
                    id = ((const Robot *)n->donnee)->id;
            }
            if (id != NULL)
                printf(CYAN "%4s " RESET, id);
            else if (t == ETAGERE)
                printf(BLEU "%4s " RESET, "S");
            else if (t == STATION_PREPARATION)
                printf(JAUNE "%4s " RESET, "P");
            else if (t == STATION_CHARGE)
                printf(VERT "%4s " RESET, "C");
            else
                printf("%4c ", symboles[t]);
        }
        printf("\n");
    }
    printf("\nRobots :\n");
    i = 0;
    for (n = e->robots.tete; n != NULL && i < inst->nb_robots; n = n->suivant, i++) {
        const Robot *r = n->donnee;
        printf(" %s (%d,%d) %s batterie %.0f%%\n", r->id, inst->robots[i].x, inst->robots[i].y,
               noms_etat[inst->robots[i].etat], inst->robots[i].batterie);
    }
    printf("\nb : reculer | n : avancer | s ou p : reprendre la simulation | q : quitter\n");
}

void afficher_detail_robot(const Entrepot *e, const char *id)
{
    const Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        const Robot *r = (const Robot *)n->donnee;
        if (strcmp(r->id, id) == 0) {
            printf("\nRobot %s (%s)\n", r->id, noms_type[r->type]);
            printf(" etat : %s\n", noms_etat[r->etat]);
            printf(" position : (%d,%d)\n", r->pos.x, r->pos.y);
            printf(" batterie : %.1f%%\n", r->batterie);
            printf(" charge : %.1f kg\n", r->charge_kg);
            printf(" distance : %d\n", r->distance_totale);
            if (r->commande != NULL)
                printf(" commande : %s\n", r->commande->id);
            printf(" cases restantes : %d\n", r->trajet.taille);
            printf(" arrets restants : %d, produits dans le bac : %d\n",
                   r->arrets.taille, r->bac.taille);
            return;
        }
    }
    printf("\nRobot %s introuvable\n", id);
}

static const Commande *chercher_commande(const Noeud *n, const char *id)
{
    for (; n != NULL; n = n->suivant) {
        const Commande *c = (const Commande *)n->donnee;
        if (strcmp(c->id, id) == 0)
            return c;
    }
    return NULL;
}

void afficher_detail_commande(const Entrepot *e, const char *id)
{
    const Commande *c = chercher_commande(e->commandes_a_venir.tete, id);
    const Noeud *n;

    if (c == NULL)
        c = chercher_commande(e->commandes_express.tete, id);
    if (c == NULL)
        c = chercher_commande(e->commandes_standard.tete, id);
    if (c == NULL)
        c = chercher_commande(e->commandes_terminees.tete, id);
    if (c == NULL) {
        n = e->robots.tete;
        while (n != NULL && c == NULL) {
            const Robot *r = n->donnee;
            if (r->commande != NULL && strcmp(r->commande->id, id) == 0)
                c = r->commande;
            n = n->suivant;
        }
    }
    if (c == NULL) {
        printf("\nCommande %s introuvable\n", id);
        return;
    }

    printf("\nCommande %s\n", c->id);
    printf(" etat : %s\n", noms_cmd[c->etat]);
    printf(" arrivee : %d, echeance : %d\n", c->tick_arrivee, c->echeance);
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        const LigneCommande *l = (const LigneCommande *)n->donnee;
        printf(" %s : %d/%d\n", l->produit->reference, l->deposee, l->quantite);
    }
}

ACTION lire_action(char *argument, size_t taille)
{
    char ligne[100];
    char texte[100] = "";
    char lettre;

    if (argument == NULL || taille == 0)
        return ACTION_AUCUNE;
    argument[0] = '\0';
    printf("> ");
    if (fgets(ligne, sizeof(ligne), stdin) == NULL)
        return ACTION_QUITTER;
    if (sscanf(ligne, " %c %99s", &lettre, texte) < 1)
        return ACTION_AUCUNE;
    snprintf(argument, taille, "%s", texte);

    if (lettre == 'p') return ACTION_PAUSE;
    if (lettre == 's') return ACTION_PAS_A_PAS;
    if (lettre == '+') return ACTION_PLUS_VITE;
    if (lettre == '-') return ACTION_PLUS_LENT;
    if (lettre == 'r') return ACTION_DETAIL_ROBOT;
    if (lettre == 'c') return ACTION_DETAIL_COMMANDE;
    if (lettre == 'b') return ACTION_RECULER;
    if (lettre == 'n') return ACTION_AVANCER;
    if (lettre == 'q') return ACTION_QUITTER;
    return ACTION_AUCUNE;
}
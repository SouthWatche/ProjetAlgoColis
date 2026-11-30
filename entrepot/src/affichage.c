
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "affichage.h"
#include "config.h"

#define RESET "\033[0m"
#define GRIS "\033[90m"
#define ROUGE "\033[91m"
#define VERT "\033[92m"
#define JAUNE "\033[93m"
#define BLEU "\033[94m"
#define VIOLET "\033[95m"
#define CYAN "\033[96m"
#define BLANC "\033[97m"

void effacer_ecran(void)
{
    printf("\033[2J\033[H");
    fflush(stdout);
}

static void afficher_entete(const Entrepot *e)
{
    printf(CYAN);
    printf("============================================================\n");
    printf("             SIMULATEUR D'ENTREPOT LOGISTIQUE\n");
    printf("============================================================\n");
    printf(RESET);

    printf("\n");
    printf("  TICK : %d", e->tick);
    printf("       CARTE : %d x %d\n\n",
           e->largeur, e->hauteur);
}

static void afficher_case(TYPE_CASE type)
{
    switch (type)
    {
        case MUR:
            printf(GRIS "## " RESET);
            break;

        case ETAGERE:
            printf(BLEU "SS " RESET);
            break;

        case VERS_HAUT:
            printf(BLANC "^^ " RESET);
            break;

        case VERS_BAS:
            printf(BLANC "vv " RESET);
            break;

        case VERS_GAUCHE:
            printf(BLANC "<< " RESET);
            break;

        case VERS_DROITE:
            printf(BLANC ">> " RESET);
            break;

        case STATION_PREPARATION:
            printf(VIOLET "PP " RESET);
            break;

        case STATION_CHARGE:
            printf(VERT "CC " RESET);
            break;

        default:
            printf(ROUGE "?? " RESET);
            break;
    }
}

static const Robot *trouver_robot(const Entrepot *e, int x, int y)
{
    Noeud *n = e->robots.tete;

    while (n != NULL)
    {
        const Robot *r = n->donnee;

        if (r->pos.x == x && r->pos.y == y)
            return r;

        n = n->suivant;
    }

    return NULL;
}

static const Station *trouver_station(const Entrepot *e, int x, int y)
{
    Noeud *n = e->stations.tete;

    while (n != NULL)
    {
        const Station *s = n->donnee;

        if (s->pos.x == x && s->pos.y == y)
            return s;

        n = n->suivant;
    }

    return NULL;
}

static void afficher_carte(const Entrepot *e)
{
    printf(CYAN "  PLAN DE L'ENTREPOT\n" RESET);
    printf("  ------------------\n\n");

    printf("     ");

    for (int x = 0; x < e->largeur; x++)
    {
        printf(GRIS "%02d " RESET, x);
    }

    printf("\n\n");

    for (int y = 0; y < e->hauteur; y++)
    {
        printf(GRIS "%02d   " RESET, y);

        for (int x = 0; x < e->largeur; x++)
        {
            const Robot *r = trouver_robot(e, x, y);
            const Station *s = trouver_station(e, x, y);

            if (r != NULL)
            {
                if (r->etat == ROBOT_EN_PANNE)
                    printf(ROUGE "%-2.2s " RESET, r->id);
                else
                    printf(JAUNE "%-2.2s " RESET, r->id);
            }
            else if (s != NULL)
            {
                if (s->type == STATION_CHARGE)
                    printf(VERT "%-2.2s " RESET, s->id);
                else
                    printf(VIOLET "%-2.2s " RESET, s->id);
            }
            else
            {
                afficher_case(e->carte[y][x]);
            }
        }

        printf("\n\n");
    }

    printf(GRIS "  ## Mur    " RESET);
    printf(BLEU "SS Etagere    " RESET);
    printf(JAUNE "R Robot    " RESET);
    printf(VIOLET "P Preparation    " RESET);
    printf(VERT "C Recharge\n\n" RESET);
}

static void afficher_batterie(double batterie)
{
    int nb = (int)(batterie / 10);

    if (batterie >= 60)
        printf(VERT);
    else if (batterie >= 30)
        printf(JAUNE);
    else
        printf(ROUGE);

    printf("[");

    for (int i = 0; i < 10; i++)
    {
        if (i < nb)
            printf("#");
        else
            printf("-");
    }

    printf("] %5.1f%%" RESET, batterie);
}

static const char *texte_etat_robot(ETAT_ROBOT etat)
{
    switch (etat)
    {
        case ROBOT_LIBRE:
            return "Libre";

        case ROBOT_EN_MISSION:
            return "En mission";

        case ROBOT_EN_ATTENTE:
            return "En attente";

        case ROBOT_EN_CHARGE:
            return "En charge";

        case ROBOT_EN_PANNE:
            return "En panne";

        default:
            return "Inconnu";
    }
}

static const char *texte_type_robot(TYPE_ROBOT type)
{
    switch (type)
    {
        case ROBOT_LEGER:
            return "Leger";

        case ROBOT_STANDARD:
            return "Standard";

        case ROBOT_LOURD:
            return "Lourd";

        default:
            return "Inconnu";
    }
}

static void afficher_robots(const Entrepot *e)
{
    Noeud *n = e->robots.tete;

    printf(CYAN "\n  ETAT DES ROBOTS\n" RESET);
    printf("  -----------------------------------------------------------------------------\n");

    printf("  %-8s %-10s %-10s %-15s %-22s %s\n",
           "ID", "Type", "Position", "Etat",
           "Batterie", "Charge");

    printf("  -----------------------------------------------------------------------------\n");

    while (n != NULL)
    {
        const Robot *r = n->donnee;

        if (r->etat == ROBOT_EN_PANNE)
            printf(ROUGE "  %-8s " RESET, r->id);
        else
            printf(JAUNE "  %-8s " RESET, r->id);

        printf("%-10s ", texte_type_robot(r->type));

        printf("(%02d,%02d)    ", r->pos.x, r->pos.y);

        printf("%-15s ", texte_etat_robot(r->etat));

        afficher_batterie(r->batterie);

        printf("    %6.2f kg\n", r->charge_kg);

        n = n->suivant;
    }

    if (e->robots.tete == NULL)
        printf("  Aucun robot disponible.\n");

    printf("\n");
}

static const char *texte_type_station(TYPE_CASE type)
{
    switch (type)
    {
        case STATION_PREPARATION:
            return "Preparation";

        case STATION_CHARGE:
            return "Recharge";

        default:
            return "Inconnu";
    }
}

static void afficher_stations(const Entrepot *e)
{
    Noeud *n = e->stations.tete;

    printf(CYAN "\n  ETAT DES STATIONS\n" RESET);
    printf("  -----------------------------------------------------------------------------\n");

    printf("  %-8s %-15s %-12s %-12s %-15s %s\n",
           "ID", "Type", "Position", "Acces",
           "Robot present", "Attente");

    printf("  -----------------------------------------------------------------------------\n");

    while (n != NULL)
    {
        const Station *s = n->donnee;

        if (s->type == STATION_CHARGE)
            printf(VERT "  %-8s " RESET, s->id);
        else
            printf(VIOLET "  %-8s " RESET, s->id);

        printf("%-15s ", texte_type_station(s->type));

        printf("(%02d,%02d)      ", s->pos.x, s->pos.y);

        printf("(%02d,%02d)      ", s->acces.x, s->acces.y);

        if (s->robot_present != NULL)
            printf(JAUNE "%-15s " RESET, s->robot_present->id);
        else
            printf(VERT "%-15s " RESET, "Libre");

        if (s->file_attente.taille >= TAILLE_FILE_STATION)
        {
            printf(ROUGE "%d/%d\n" RESET,
                   s->file_attente.taille,
                   TAILLE_FILE_STATION);
        }
        else
        {
            printf("%d/%d\n",
                   s->file_attente.taille,
                   TAILLE_FILE_STATION);
        }

        n = n->suivant;
    }

    if (e->stations.tete == NULL)
        printf("  Aucune station disponible.\n");

    printf("\n");
}

static void afficher_statistiques(const Entrepot *e)
{
    int a_temps = e->stats.terminees - e->stats.en_retard;

    int score = 10 * a_temps
              + 3 * e->stats.en_retard
              - 50 * e->stats.erreurs
              - 20 * e->stats.pannes;

    printf(CYAN "\n  STATISTIQUES EN TEMPS REEL\n" RESET);
    printf("  ----------------------------------------\n");

    printf(VERT "  Commandes terminees : %d\n" RESET,
           e->stats.terminees);

    printf(VERT "  Commandes a temps   : %d\n" RESET,
           a_temps);

    printf(JAUNE "  Commandes en retard : %d\n" RESET,
           e->stats.en_retard);

    printf("  Commandes refusees  : %d\n",
           e->stats.refusees);

    printf(ROUGE "  Erreurs             : %d\n" RESET,
           e->stats.erreurs);

    printf(ROUGE "  Pannes              : %d\n" RESET,
           e->stats.pannes);

    printf("  Distance totale     : %ld cases\n",
           e->stats.distance_totale);

    if (e->stats.terminees > 0)
    {
        printf("  Temps moyen         : %.2f ticks\n",
               (double)e->stats.somme_temps_preparation
               / e->stats.terminees);
    }
    else
    {
        printf("  Temps moyen         : N/A\n");
    }

    printf("  ----------------------------------------\n");

    if (score >= 0)
        printf(VERT "  SCORE : %d points\n" RESET, score);
    else
        printf(ROUGE "  SCORE : %d points\n" RESET, score);
}

void afficher_detail_robot(const Entrepot *e, const char *id)
{
    Noeud *n = e->robots.tete;

    while (n != NULL)
    {
        const Robot *r = n->donnee;

        if (strcmp(r->id, id) == 0)
        {
            printf(CYAN "\n  DETAIL DU ROBOT %s\n" RESET,
                   r->id);

            printf("  ----------------------------------------\n");

            printf("  Identifiant    : %s\n", r->id);

            printf("  Type           : %s\n",
                   texte_type_robot(r->type));

            printf("  Etat           : %s\n",
                   texte_etat_robot(r->etat));

            printf("  Position       : (%d,%d)\n",
                   r->pos.x, r->pos.y);

            printf("  Batterie       : ");
            afficher_batterie(r->batterie);
            printf("\n");

            printf("  Charge         : %.2f kg\n",
                   r->charge_kg);

            printf("  Distance       : %d cases\n",
                   r->distance_totale);

            printf("  Ticks restants : %d\n",
                   r->ticks_restants);

            if (r->commande != NULL)
                printf("  Commande       : %s\n",
                       r->commande->id);
            else
                printf("  Commande       : Aucune\n");

            printf(CYAN "\n  ARRETS PREVUS\n" RESET);

            Noeud *arret = r->arrets.tete;

            while (arret != NULL)
            {
                const Arret *a = arret->donnee;

                if (a->produit != NULL)
                {
                    printf("  %s - %d unite(s) - (%d,%d)\n",
                           a->produit->reference,
                           a->quantite,
                           a->case_prelevement.x,
                           a->case_prelevement.y);
                }

                arret = arret->suivant;
            }

            if (r->arrets.tete == NULL)
                printf("  Aucun arret prevu.\n");

            printf("\n");
            return;
        }

        n = n->suivant;
    }

    printf(ROUGE "  Robot %s introuvable.\n" RESET, id);
}

static const char *texte_etat_commande(ETAT_COMMANDE etat)
{
    switch (etat)
    {
        case CMD_A_VENIR:
            return "A venir";

        case CMD_EN_ATTENTE:
            return "En attente";

        case CMD_EN_PREPARATION:
            return "En preparation";

        case CMD_TERMINEE:
            return "Terminee";

        case CMD_EN_RETARD:
            return "En retard";

        case CMD_REFUSEE:
            return "Refusee";

        default:
            return "Inconnu";
    }
}

static const Commande *chercher_commande_noeuds(
    const Noeud *n, const char *id)
{
    while (n != NULL)
    {
        const Commande *c = n->donnee;

        if (strcmp(c->id, id) == 0)
            return c;

        n = n->suivant;
    }

    return NULL;
}

static const Commande *trouver_commande(
    const Entrepot *e, const char *id)
{
    const Commande *c;

    c = chercher_commande_noeuds(
        e->commandes_a_venir.tete, id);

    if (c != NULL)
        return c;

    c = chercher_commande_noeuds(
        e->commandes_express.tete, id);

    if (c != NULL)
        return c;

    c = chercher_commande_noeuds(
        e->commandes_standard.tete, id);

    if (c != NULL)
        return c;

    c = chercher_commande_noeuds(
        e->commandes_terminees.tete, id);

    if (c != NULL)
        return c;

    Noeud *n = e->robots.tete;

    while (n != NULL)
    {
        const Robot *r = n->donnee;

        if (r->commande != NULL &&
            strcmp(r->commande->id, id) == 0)
        {
            return r->commande;
        }

        n = n->suivant;
    }

    return NULL;
}

void afficher_detail_commande(const Entrepot *e, const char *id)
{
    const Commande *c = trouver_commande(e, id);

    if (c == NULL)
    {
        printf(ROUGE "  Commande %s introuvable.\n" RESET, id);
        return;
    }

    printf(CYAN "\n  DETAIL DE LA COMMANDE %s\n" RESET, c->id);
    printf("  ----------------------------------------\n");

    printf("  Identifiant : %s\n", c->id);

    printf("  Etat        : %s\n",
           texte_etat_commande(c->etat));

    printf("  Priorite    : %s\n",
           c->priorite == PRIO_EXPRESS ? "Express" : "Standard");

    printf("  Arrivee     : tick %d\n", c->tick_arrivee);

    printf("  Echeance    : tick %d\n", c->echeance);

    if (c->etat == CMD_TERMINEE || c->etat == CMD_EN_RETARD)
        printf("  Fin         : tick %d\n", c->tick_fin);

    if (c->station != NULL)
        printf("  Station     : %s\n", c->station->id);
    else
        printf("  Station     : Aucune\n");

    printf(CYAN "\n  PRODUITS DE LA COMMANDE\n" RESET);

    printf("  %-16s %-25s %-10s %s\n",
           "Reference", "Produit", "Quantite", "Deposee");

    Noeud *n = c->lignes.tete;

    while (n != NULL)
    {
        const LigneCommande *l = n->donnee;

        if (l->produit != NULL)
        {
            printf("  %-16s %-25s %-10d %d\n",
                   l->produit->reference,
                   l->produit->nom,
                   l->quantite,
                   l->deposee);
        }

        n = n->suivant;
    }

    printf("\n");
}

static void afficher_historique(const Entrepot *e)
{
    printf(CYAN "\n  HISTORIQUE\n" RESET);
    printf("  ----------------------------------------\n");

    printf("  Ticks memorises : %d / %d\n",
           e->historique.taille,
           e->historique.capacite);

    if (e->historique.courant != NULL &&
        e->historique.courant->instantane != NULL)
    {
        printf("  Tick consulte   : %d\n",
               e->historique.courant->instantane->tick);
    }
}

static void afficher_menu(void)
{
    printf(CYAN "\n  COMMANDES DU SIMULATEUR\n" RESET);
    printf("  --------------------------------------------------\n");

    printf("  [p]     Pause / Reprendre\n");
    printf("  [n]     Pas a pas\n");
    printf("  [+]     Accelerer\n");
    printf("  [-]     Ralentir\n");
    printf("  [r ID]  Detail d'un robot\n");
    printf("  [c ID]  Detail d'une commande\n");
    printf("  [b]     Reculer dans l'historique\n");
    printf("  [f]     Avancer dans l'historique\n");
    printf("  [q]     Quitter\n");

    printf("  --------------------------------------------------\n");
}

ACTION lire_action(char *argument, size_t taille)
{
    char ligne[128];
    char commande;
    char id[64];

    if (argument != NULL && taille > 0)
        argument[0] = '\0';

    if (fgets(ligne, sizeof(ligne), stdin) == NULL)
        return ACTION_AUCUNE;

    int nb = sscanf(ligne, " %c %63s", &commande, id);

    if (nb < 1)
        return ACTION_AUCUNE;

    switch (commande)
    {
        case 'p':
            return ACTION_PAUSE;

        case 'n':
            return ACTION_PAS_A_PAS;

        case '+':
            return ACTION_PLUS_VITE;

        case '-':
            return ACTION_PLUS_LENT;

        case 'r':
            if (nb == 2 && argument != NULL &&
                taille > strlen(id))
            {
                snprintf(argument, taille, "%s", id);
                return ACTION_DETAIL_ROBOT;
            }

            return ACTION_AUCUNE;

        case 'c':
            if (nb == 2 && argument != NULL &&
                taille > strlen(id))
            {
                snprintf(argument, taille, "%s", id);
                return ACTION_DETAIL_COMMANDE;
            }

            return ACTION_AUCUNE;

        case 'b':
            return ACTION_RECULER;

        case 'f':
            return ACTION_AVANCER;

        case 'q':
            return ACTION_QUITTER;

        default:
            return ACTION_AUCUNE;
    }
}

void afficher_entrepot(const Entrepot *e)
{
    effacer_ecran();

    afficher_entete(e);
    afficher_carte(e);
    afficher_robots(e);
    afficher_stations(e);
    afficher_statistiques(e);
    afficher_historique(e);
    afficher_menu();

    fflush(stdout);
}

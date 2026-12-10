#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "lecture.h"

#define TAILLE_LIGNE 1024

static const char SYMBOLES[] = "#S^v<>PC";

static int erreur(FILE *f, const char *chemin, int numero, const char *cause)
{
    fprintf(stderr, "%s:%d: %s\n", chemin, numero, cause);
    if (f != NULL)
        fclose(f);
    return -1;
}

static int erreur_case(const char *chemin, int x, int y, const char *cause)
{
    fprintf(stderr, "%s:%d: %s (colonne %d)\n", chemin, y + 2, cause, x);
    return -1;
}

static int ligne_vide(const char *ligne)
{
    return ligne[0] == '\n' || ligne[0] == '\r' || ligne[0] == '\0';
}

static int chercher_nom(const char *noms[], int nb, const char *texte)
{
    int i;

    for (i = 0; i < nb; i++) {
        if (strcmp(noms[i], texte) == 0)
            return i;
    }
    return -1;
}

static int est_fleche(TYPE_CASE t)
{
    return t >= VERS_HAUT && t <= VERS_DROITE;
}

static int est_bord(TYPE_CASE t)
{
    return t == MUR || t == STATION_PREPARATION || t == STATION_CHARGE;
}

static int dans_carte(const Entrepot *e, int x, int y)
{
    return x >= 0 && x < e->largeur && y >= 0 && y < e->hauteur;
}

static const char *probleme_case(const Entrepot *e, int x, int y)
{
    TYPE_CASE **c = e->carte;
    int L = e->largeur;
    int H = e->hauteur;
    TYPE_CASE attendu;
    int nb = 0;

    if (x == 0 || y == 0 || x == L - 1 || y == H - 1) {
        if (!est_bord(c[y][x]))
            return "le tour doit etre mur ou station";
        return NULL;
    }
    if (y == 1) {
        attendu = VERS_DROITE;
        if (x == L - 2)
            attendu = VERS_BAS;
        if (c[y][x] != attendu)
            return "couloir haut incorrect";
        return NULL;
    }
    if (y == H - 2) {
        attendu = VERS_GAUCHE;
        if (x == 1)
            attendu = VERS_HAUT;
        if (c[y][x] != attendu)
            return "couloir bas incorrect";
        return NULL;
    }
    if (x == 1) {
        if (c[y][x] != VERS_HAUT)
            return "colonne de retour incorrecte";
        return NULL;
    }
    if (x == L - 2) {
        if (c[y][x] != VERS_BAS)
            return "derniere allee incorrecte";
        return NULL;
    }
    if (c[2][x] == VERS_BAS) {
        if (c[y][x] != VERS_BAS)
            return "allee descendante incomplete";
        return NULL;
    }
    if (c[y][x] == MUR)
        return NULL;
    if (c[y][x] != ETAGERE)
        return "colonne ni allee complete ni etageres";
    if (c[y][x - 1] == VERS_BAS)
        nb++;
    if (c[y][x + 1] == VERS_BAS)
        nb++;
    if (nb == 0)
        return "etagere sans case de prelevement";
    if (nb == 2)
        return "etagere avec deux cases de prelevement";
    return NULL;
}

int verifier_carte(const char *chemin, const Entrepot *e)
{
    int x, y;

    if (e->largeur < 5 || e->hauteur < 5)
        return erreur(NULL, chemin, 1, "dimensions trop petites (minimum 5 x 5)");
    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            const char *cause = probleme_case(e, x, y);
            if (cause != NULL)
                return erreur_case(chemin, x, y, cause);
        }
    }
    return 0;
}

static int calculer_acces(Entrepot *e, const char *chemin)
{
    int dx[4] = {1, 0, -1, 0};
    int dy[4] = {0, -1, 0, 1};
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        int trouve = 0;
        int k;

        for (k = 0; k < 4 && !trouve; k++) {
            int x = s->pos.x + dx[k];
            int y = s->pos.y + dy[k];

            if (dans_carte(e, x, y) && est_fleche(e->carte[y][x])
                && (x == 1 || y == e->hauteur - 2)) {
                s->acces.x = x;
                s->acces.y = y;
                trouve = 1;
            }
        }
        if (!trouve)
            return erreur_case(chemin, s->pos.x, s->pos.y, "station sans case d'acces");
    }
    return 0;
}

static int ajouter_station(Entrepot *e, TYPE_CASE type, int numero, int x, int y)
{
    Station *s = calloc(1, sizeof(Station));

    if (s == NULL)
        return -1;
    if (type == STATION_PREPARATION)
        snprintf(s->id, sizeof(s->id), "P%d", numero);
    else
        snprintf(s->id, sizeof(s->id), "C%d", numero);
    s->type = type;
    s->pos.x = x;
    s->pos.y = y;
    s->acces = s->pos;
    if (liste_ajouter_fin(&e->stations, s) != 0) {
        free(s);
        return -1;
    }
    return 0;
}

int lire_carte(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[TAILLE_LIGNE];
    char extra;
    int nb_p = 0;
    int nb_c = 0;
    int numero;
    int x, y;

    if (f == NULL)
        return erreur(NULL, chemin, 0, "impossible d'ouvrir le fichier");
    if (fgets(ligne, sizeof(ligne), f) == NULL
        || sscanf(ligne, "%d %d %c", &e->largeur, &e->hauteur, &extra) != 2
        || e->largeur <= 0 || e->hauteur <= 0 || e->largeur >= TAILLE_LIGNE - 2)
        return erreur(f, chemin, 1, "premiere ligne invalide (attendu : largeur hauteur)");

    e->carte = calloc(e->hauteur, sizeof(TYPE_CASE *));
    if (e->carte == NULL)
        return erreur(f, chemin, 1, "memoire insuffisante");
    for (y = 0; y < e->hauteur; y++) {
        e->carte[y] = calloc(e->largeur, sizeof(TYPE_CASE));
        if (e->carte[y] == NULL)
            return erreur(f, chemin, 1, "memoire insuffisante");
    }

    for (y = 0; y < e->hauteur; y++) {
        if (fgets(ligne, sizeof(ligne), f) == NULL)
            return erreur(f, chemin, y + 2, "ligne manquante (hauteur annoncee trop grande)");
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if ((int)strlen(ligne) != e->largeur)
            return erreur(f, chemin, y + 2, "longueur de ligne differente de la largeur annoncee");

        for (x = 0; x < e->largeur; x++) {
            const char *symbole = strchr(SYMBOLES, ligne[x]);
            int resultat = 0;

            if (symbole == NULL) {
                fclose(f);
                return erreur_case(chemin, x, y, "caractere inconnu");
            }
            e->carte[y][x] = (TYPE_CASE)(symbole - SYMBOLES);
            if (e->carte[y][x] == STATION_PREPARATION) {
                nb_p++;
                resultat = ajouter_station(e, STATION_PREPARATION, nb_p, x, y);
            }
            if (e->carte[y][x] == STATION_CHARGE) {
                nb_c++;
                resultat = ajouter_station(e, STATION_CHARGE, nb_c, x, y);
            }
            if (resultat != 0)
                return erreur(f, chemin, y + 2, "memoire insuffisante");
        }
    }

    numero = e->hauteur + 2;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        if (!ligne_vide(ligne))
            return erreur(f, chemin, numero, "ligne en trop (hauteur annoncee trop petite)");
        numero++;
    }
    fclose(f);

    if (verifier_carte(chemin, e) != 0)
        return -1;
    return calculer_acces(e, chemin);
}

static FILE *ouvrir_csv(const char *chemin)
{
    char entete[TAILLE_LIGNE];
    FILE *f = fopen(chemin, "r");

    if (f == NULL) {
        erreur(NULL, chemin, 0, "impossible d'ouvrir le fichier");
        return NULL;
    }
    if (fgets(entete, sizeof(entete), f) == NULL) {
        erreur(f, chemin, 1, "fichier vide");
        return NULL;
    }
    return f;
}

int lire_robots(const char *chemin, Entrepot *e)
{
    static const char *types[] = {"LEGER", "STANDARD", "LOURD"};
    FILE *f = ouvrir_csv(chemin);
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL)
        return -1;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char id[16];
        char type[16];
        char extra;
        int x, y, t;
        double batterie;
        Noeud *n;
        Robot *r;

        numero++;
        if (ligne_vide(ligne))
            continue;
        if (sscanf(ligne, "%15[^;];%15[^;];%d;%d;%lf %c", id, type, &x, &y, &batterie, &extra) != 5)
            return erreur(f, chemin, numero, "ligne mal formee");
        t = chercher_nom(types, 3, type);
        if (t < 0)
            return erreur(f, chemin, numero, "type de robot inconnu");
        if (!dans_carte(e, x, y))
            return erreur(f, chemin, numero, "position hors de la carte");
        if (!est_fleche(e->carte[y][x]))
            return erreur(f, chemin, numero, "le robot n'est pas sur une case de circulation");
        if (!isfinite(batterie) || batterie < 0 || batterie > 100)
            return erreur(f, chemin, numero, "batterie invalide");
        for (n = e->robots.tete; n != NULL; n = n->suivant) {
            Robot *autre = n->donnee;
            if (strcmp(autre->id, id) == 0)
                return erreur(f, chemin, numero, "identifiant de robot deja utilise");
            if (autre->pos.x == x && autre->pos.y == y)
                return erreur(f, chemin, numero, "case deja occupee par un robot");
        }

        r = calloc(1, sizeof(Robot));
        if (r == NULL)
            return erreur(f, chemin, numero, "memoire insuffisante");
        strcpy(r->id, id);
        r->type = (TYPE_ROBOT)t;
        r->etat = ROBOT_LIBRE;
        r->pos.x = x;
        r->pos.y = y;
        r->batterie = batterie;
        if (liste_ajouter_fin(&e->robots, r) != 0) {
            free(r);
            return erreur(f, chemin, numero, "memoire insuffisante");
        }
    }
    fclose(f);
    return 0;
}

static int meme_reference(const void *donnee, const void *cle)
{
    const Produit *p = donnee;

    return strcmp(p->reference, (const char *)cle) == 0;
}

int lire_produits(const char *chemin, Entrepot *e)
{
    static const char *categories[] = {"STANDARD", "FRAGILE", "VOLUMINEUX"};
    FILE *f = ouvrir_csv(chemin);
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL)
        return -1;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char reference[16];
        char nom[64];
        char categorie[16];
        char extra;
        double poids;
        int x, y, stock, cat;
        Produit *p;

        numero++;
        if (ligne_vide(ligne))
            continue;
        if (sscanf(ligne, "%15[^;];%63[^;];%lf;%15[^;];%d;%d;%d %c",
                   reference, nom, &poids, categorie, &x, &y, &stock, &extra) != 7)
            return erreur(f, chemin, numero, "ligne mal formee");
        if (liste_rechercher(&e->produits, meme_reference, reference) != NULL)
            return erreur(f, chemin, numero, "reference deja utilisee");
        if (!isfinite(poids) || poids <= 0)
            return erreur(f, chemin, numero, "poids invalide");
        if (stock < 0)
            return erreur(f, chemin, numero, "stock invalide");
        cat = chercher_nom(categories, 3, categorie);
        if (cat < 0)
            return erreur(f, chemin, numero, "categorie inconnue");
        if (!dans_carte(e, x, y))
            return erreur(f, chemin, numero, "position hors de la carte");
        if (e->carte[y][x] != ETAGERE)
            return erreur(f, chemin, numero, "le produit n'est pas sur une etagere");

        p = calloc(1, sizeof(Produit));
        if (p == NULL)
            return erreur(f, chemin, numero, "memoire insuffisante");
        strcpy(p->reference, reference);
        strcpy(p->nom, nom);
        p->poids_kg = poids;
        p->categorie = (CATEGORIE_PRODUIT)cat;
        p->etagere.x = x;
        p->etagere.y = y;
        p->stock = stock;
        p->case_prelevement.y = y;
        if (e->carte[y][x - 1] == VERS_BAS)
            p->case_prelevement.x = x - 1;
        else
            p->case_prelevement.x = x + 1;
        if (liste_ajouter_fin(&e->produits, p) != 0) {
            free(p);
            return erreur(f, chemin, numero, "memoire insuffisante");
        }
    }
    fclose(f);
    return 0;
}

static int meme_id_commande(const void *donnee, const void *cle)
{
    const Commande *c = donnee;

    return strcmp(c->id, (const char *)cle) == 0;
}

static int comparer_arrivee(const void *a, const void *b)
{
    const Commande *ca = a;
    const Commande *cb = b;

    return ca->tick_arrivee - cb->tick_arrivee;
}

static void liberer_commande(Commande *c)
{
    liste_liberer(&c->lignes, free);
    free(c);
}

static const char *lire_lignes_commande(Commande *c, char *texte, const Entrepot *e)
{
    char *morceau;

    if (texte[0] == '|' || texte[strlen(texte) - 1] == '|' || strstr(texte, "||") != NULL)
        return "ligne de commande mal formee";

    for (morceau = strtok(texte, "|"); morceau != NULL; morceau = strtok(NULL, "|")) {
        char reference[16];
        char extra;
        int quantite;
        LigneCommande *l;
        Produit *p;

        if (sscanf(morceau, "%15[^x]x%d %c", reference, &quantite, &extra) != 2)
            return "ligne de commande mal formee";
        p = liste_rechercher(&e->produits, meme_reference, reference);
        if (p == NULL)
            return "produit inconnu";
        if (quantite <= 0)
            return "quantite invalide";

        l = calloc(1, sizeof(LigneCommande));
        if (l == NULL)
            return "memoire insuffisante";
        l->produit = p;
        l->quantite = quantite;
        if (liste_ajouter_fin(&c->lignes, l) != 0) {
            free(l);
            return "memoire insuffisante";
        }
    }
    return NULL;
}

int lire_commandes(const char *chemin, Entrepot *e)
{
    static const char *priorites[] = {"STANDARD", "EXPRESS"};
    FILE *f = ouvrir_csv(chemin);
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL)
        return -1;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char id[16];
        char priorite[16];
        char texte[900];
        char extra;
        int tick_arrivee, echeance, prio;
        const char *cause;
        Commande *c;

        numero++;
        if (ligne_vide(ligne))
            continue;
        if (sscanf(ligne, "%15[^;];%d;%15[^;];%d;%899[^\n\r] %c",
                   id, &tick_arrivee, priorite, &echeance, texte, &extra) != 5)
            return erreur(f, chemin, numero, "ligne mal formee");
        if (liste_rechercher(&e->commandes_a_venir, meme_id_commande, id) != NULL)
            return erreur(f, chemin, numero, "identifiant de commande deja utilise");
        if (tick_arrivee < 0)
            return erreur(f, chemin, numero, "tick d'arrivee invalide");
        if (echeance < tick_arrivee)
            return erreur(f, chemin, numero, "echeance avant l'arrivee");
        prio = chercher_nom(priorites, 2, priorite);
        if (prio < 0)
            return erreur(f, chemin, numero, "priorite inconnue");

        c = calloc(1, sizeof(Commande));
        if (c == NULL)
            return erreur(f, chemin, numero, "memoire insuffisante");
        strcpy(c->id, id);
        c->tick_arrivee = tick_arrivee;
        c->echeance = echeance;
        c->priorite = (PRIORITE)prio;
        c->etat = CMD_A_VENIR;
        cause = lire_lignes_commande(c, texte, e);
        if (cause == NULL && liste_inserer_trie(&e->commandes_a_venir, c, comparer_arrivee) != 0)
            cause = "memoire insuffisante";
        if (cause != NULL) {
            liberer_commande(c);
            return erreur(f, chemin, numero, cause);
        }
    }
    fclose(f);
    return 0;
}

int lire_scenario(const char *dossier, Entrepot *e)
{
    const char *fichiers[] = {"carte.txt", "robots.csv", "produits.csv", "commandes.csv"};
    int (*lecteurs[])(const char *, Entrepot *) = {lire_carte, lire_robots, lire_produits, lire_commandes};
    char chemin[256];
    int i;

    for (i = 0; i < 4; i++) {
        snprintf(chemin, sizeof(chemin), "%s/%s", dossier, fichiers[i]);
        if (lecteurs[i](chemin, e) != 0)
            return -1;
    }
    return 0;
}

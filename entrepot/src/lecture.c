#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "lecture.h"

#define TAILLE_LIGNE 1024

static void enlever_fin_ligne(char *ligne)
{
    int n = (int)strlen(ligne);

    while (n > 0 && (ligne[n - 1] == '\n' || ligne[n - 1] == '\r')) {
        ligne[n - 1] = '\0';
        n--;
    }
}

static void liberer_carte(TYPE_CASE **carte, int hauteur)
{
    int y;

    if (carte == NULL)
        return;
    for (y = 0; y < hauteur; y++)
        free(carte[y]);
    free(carte);
}

static TYPE_CASE **allouer_carte(int largeur, int hauteur)
{
    TYPE_CASE **carte = malloc(hauteur * sizeof(TYPE_CASE *));
    int x, y;

    if (carte == NULL)
        return NULL;
    for (y = 0; y < hauteur; y++) {
        carte[y] = malloc(largeur * sizeof(TYPE_CASE));
        if (carte[y] == NULL) {
            liberer_carte(carte, y);
            return NULL;
        }
        for (x = 0; x < largeur; x++)
            carte[y][x] = MUR;
    }
    return carte;
}

static void nettoyer(Entrepot *e)
{
    liberer_carte(e->carte, e->hauteur);
    e->carte = NULL;
    e->largeur = 0;
    e->hauteur = 0;
    liste_liberer(&e->stations, free);
    liste_init(&e->stations);
}

static int abandonner(FILE *f, Entrepot *e)
{
    fclose(f);
    nettoyer(e);
    return -1;
}

static int convertir_caractere(char c, TYPE_CASE *t)
{
    switch (c) {
    case '#': *t = MUR;                 return 0;
    case 'S': *t = ETAGERE;             return 0;
    case '^': *t = VERS_HAUT;           return 0;
    case 'v': *t = VERS_BAS;            return 0;
    case '<': *t = VERS_GAUCHE;         return 0;
    case '>': *t = VERS_DROITE;         return 0;
    case 'P': *t = STATION_PREPARATION; return 0;
    case 'C': *t = STATION_CHARGE;      return 0;
    default:  return -1;
    }
}

static int est_fleche(TYPE_CASE t)
{
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

static int est_bord(TYPE_CASE t)
{
    return t == MUR || t == STATION_PREPARATION || t == STATION_CHARGE;
}

static int ajouter_station(Entrepot *e, char lettre, int numero, TYPE_CASE type, Position pos)
{
    Station *s = malloc(sizeof(Station));

    if (s == NULL)
        return -1;
    snprintf(s->id, sizeof(s->id), "%c%d", lettre, numero);
    s->type = type;
    s->pos = pos;
    s->acces = pos;
    file_init(&s->file_attente);
    s->robot_present = NULL;

    if (liste_ajouter_fin(&e->stations, s) != 0) {
        free(s);
        return -1;
    }
    return 0;
}

static int erreur_case(const char *chemin, int x, int y, const char *cause)
{
    fprintf(stderr, "%s:%d: %s (colonne %d)\n", chemin, y + 2, cause, x);
    return -1;
}

int verifier_carte(const char *chemin, const Entrepot *e)
{
    TYPE_CASE **c = e->carte;
    int L = e->largeur;
    int H = e->hauteur;
    int x, y;

    if (L < 5 || H < 5) {
        fprintf(stderr, "%s:1: dimensions trop petites (minimum 5 x 5)\n", chemin);
        return -1;
    }

    for (x = 0; x < L; x++) {
        if (!est_bord(c[0][x]))
            return erreur_case(chemin, x, 0, "le tour doit etre mur ou station");
        if (!est_bord(c[H - 1][x]))
            return erreur_case(chemin, x, H - 1, "le tour doit etre mur ou station");
    }
    for (y = 0; y < H; y++) {
        if (!est_bord(c[y][0]))
            return erreur_case(chemin, 0, y, "le tour doit etre mur ou station");
        if (!est_bord(c[y][L - 1]))
            return erreur_case(chemin, L - 1, y, "le tour doit etre mur ou station");
    }

    for (x = 1; x <= L - 2; x++) {
        TYPE_CASE attendu = VERS_DROITE;
        if (x == L - 2)
            attendu = VERS_BAS;
        if (c[1][x] != attendu)
            return erreur_case(chemin, x, 1, "couloir haut incorrect");
    }

    for (x = 1; x <= L - 2; x++) {
        TYPE_CASE attendu = VERS_GAUCHE;
        if (x == 1)
            attendu = VERS_HAUT;
        if (c[H - 2][x] != attendu)
            return erreur_case(chemin, x, H - 2, "couloir bas incorrect");
    }

    for (y = 2; y <= H - 3; y++) {
        if (c[y][1] != VERS_HAUT)
            return erreur_case(chemin, 1, y, "colonne de retour incorrecte");
        if (c[y][L - 2] != VERS_BAS)
            return erreur_case(chemin, L - 2, y, "derniere allee incorrecte");
    }

    for (x = 2; x <= L - 3; x++) {
        int est_une_allee = (c[2][x] == VERS_BAS);

        for (y = 2; y <= H - 3; y++) {
            if (est_une_allee && c[y][x] != VERS_BAS)
                return erreur_case(chemin, x, y, "allee descendante incomplete");
            if (!est_une_allee && c[y][x] != ETAGERE && c[y][x] != MUR)
                return erreur_case(chemin, x, y, "colonne ni allee complete ni etageres");
        }
    }

    for (y = 2; y <= H - 3; y++) {
        for (x = 2; x <= L - 3; x++) {
            if (c[y][x] == ETAGERE) {
                int nb = 0;

                if (c[y][x - 1] == VERS_BAS)
                    nb++;
                if (c[y][x + 1] == VERS_BAS)
                    nb++;
                if (nb == 0)
                    return erreur_case(chemin, x, y, "etagere sans case de prelevement");
                if (nb == 2)
                    return erreur_case(chemin, x, y, "etagere avec deux cases de prelevement");
            }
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
        Station *s = (Station *)n->donnee;
        int k;
        int trouve = 0;

        for (k = 0; k < 4 && !trouve; k++) {
            int nx = s->pos.x + dx[k];
            int ny = s->pos.y + dy[k];

            if (nx >= 0 && nx < e->largeur && ny >= 0 && ny < e->hauteur
                && est_fleche(e->carte[ny][nx])
                && (nx == 1 || ny == e->hauteur - 2)) {
                s->acces.x = nx;
                s->acces.y = ny;
                trouve = 1;
            }
        }
        if (!trouve) {
            fprintf(stderr, "%s:%d: station %s sans case d'acces\n", chemin, s->pos.y + 2, s->id);
            return -1;
        }
    }
    return 0;
}

int lire_carte(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[TAILLE_LIGNE];
    int largeur = 0;
    int hauteur = 0;
    char extra;
    int nb_p = 0;
    int nb_c = 0;
    int x, y, numero;

    if (f == NULL) {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier\n", chemin);
        return -1;
    }

    if (fgets(ligne, sizeof(ligne), f) == NULL
        || sscanf(ligne, "%d %d %c", &largeur, &hauteur, &extra) != 2
        || largeur <= 0 || hauteur <= 0 || largeur >= TAILLE_LIGNE - 2) {
        fprintf(stderr, "%s:1: premiere ligne invalide (attendu : largeur hauteur)\n", chemin);
        fclose(f);
        return -1;
    }

    e->largeur = largeur;
    e->hauteur = hauteur;
    e->carte = allouer_carte(largeur, hauteur);
    if (e->carte == NULL) {
        fprintf(stderr, "%s: memoire insuffisante\n", chemin);
        e->largeur = 0;
        e->hauteur = 0;
        fclose(f);
        return -1;
    }

    for (y = 0; y < hauteur; y++) {
        int longueur;

        if (fgets(ligne, sizeof(ligne), f) == NULL) {
            fprintf(stderr, "%s:%d: ligne manquante (hauteur annoncee : %d)\n", chemin, y + 2, hauteur);
            return abandonner(f, e);
        }
        enlever_fin_ligne(ligne);
        longueur = (int)strlen(ligne);
        if (longueur != largeur) {
            fprintf(stderr, "%s:%d: longueur %d au lieu de %d (largeur annoncee)\n",
                    chemin, y + 2, longueur, largeur);
            return abandonner(f, e);
        }

        for (x = 0; x < largeur; x++) {
            TYPE_CASE t;

            if (convertir_caractere(ligne[x], &t) != 0) {
                fprintf(stderr, "%s:%d: caractere inconnu '%c' (colonne %d)\n",
                        chemin, y + 2, ligne[x], x);
                return abandonner(f, e);
            }
            e->carte[y][x] = t;

            if (t == STATION_PREPARATION || t == STATION_CHARGE) {
                Position p;
                int resultat;

                p.x = x;
                p.y = y;
                if (t == STATION_PREPARATION)
                    resultat = ajouter_station(e, 'P', ++nb_p, t, p);
                else
                    resultat = ajouter_station(e, 'C', ++nb_c, t, p);
                if (resultat != 0) {
                    fprintf(stderr, "%s:%d: memoire insuffisante\n", chemin, y + 2);
                    return abandonner(f, e);
                }
            }
        }
    }

    numero = hauteur + 2;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        enlever_fin_ligne(ligne);
        if (ligne[0] != '\0') {
            fprintf(stderr, "%s:%d: ligne en trop (hauteur annoncee : %d)\n", chemin, numero, hauteur);
            return abandonner(f, e);
        }
        numero++;
    }
    fclose(f);

    if (verifier_carte(chemin, e) != 0 || calculer_acces(e, chemin) != 0) {
        nettoyer(e);
        return -1;
    }
    return 0;
}

static int erreur_csv(FILE *f, const char *chemin, int numero, const char *cause)
{
    fprintf(stderr, "%s:%d: %s\n", chemin, numero, cause);
    fclose(f);
    return -1;
}

int lire_robots(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[200];
    int numero = 1;

    if (f == NULL) {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier\n", chemin);
        return -1;
    }
    if (fgets(ligne, sizeof(ligne), f) == NULL)
        return erreur_csv(f, chemin, 1, "fichier vide");

    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char id[16];
        char type[16];
        int x, y;
        char extra;
        Noeud *n;
        double batterie;
        TYPE_ROBOT type_robot = ROBOT_LEGER;
        TYPE_CASE t;
        Robot *r;

        numero++;
        if (ligne[0] == '\n' || ligne[0] == '\r')
            continue;

        if (sscanf(ligne, "%15[^;];%15[^;];%d;%d;%lf %c", id, type, &x, &y, &batterie, &extra) != 5)
            return erreur_csv(f, chemin, numero, "ligne mal formee");

        if (strcmp(type, "LEGER") == 0)
            type_robot = ROBOT_LEGER;
        else if (strcmp(type, "STANDARD") == 0)
            type_robot = ROBOT_STANDARD;
        else if (strcmp(type, "LOURD") == 0)
            type_robot = ROBOT_LOURD;
        else
            return erreur_csv(f, chemin, numero, "type de robot inconnu");

        if (x < 0 || x >= e->largeur || y < 0 || y >= e->hauteur)
            return erreur_csv(f, chemin, numero, "position hors de la carte");

        t = e->carte[y][x];
        if (!est_fleche(t))
            return erreur_csv(f, chemin, numero, "le robot n'est pas sur une case de circulation");

        if (!isfinite(batterie) || batterie < 0 || batterie > 100)
            return erreur_csv(f, chemin, numero, "batterie invalide");

        for (n = e->robots.tete; n != NULL; n = n->suivant) {
            Robot *autre = n->donnee;
            if (strcmp(autre->id, id) == 0)
                return erreur_csv(f, chemin, numero, "identifiant de robot deja utilise");
            if (autre->pos.x == x && autre->pos.y == y)
                return erreur_csv(f, chemin, numero, "case deja occupee par un robot");
        }

        r = malloc(sizeof(Robot));
        if (r == NULL)
            return erreur_csv(f, chemin, numero, "memoire insuffisante");
        memset(r, 0, sizeof(Robot));
        strcpy(r->id, id);
        r->type = type_robot;
        r->etat = ROBOT_LIBRE;
        r->pos.x = x;
        r->pos.y = y;
        r->batterie = batterie;
        pile_init(&r->bac);
        liste_init(&r->arrets);
        liste_init(&r->trajet);

        if (liste_ajouter_fin(&e->robots, r) != 0) {
            free(r);
            return erreur_csv(f, chemin, numero, "memoire insuffisante");
        }
    }

    fclose(f);
    return 0;
}

static int meme_reference(const void *donnee, const void *cle)
{
    const Produit *p = (const Produit *)donnee;

    return strcmp(p->reference, (const char *)cle) == 0;
}

int lire_produits(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[200];
    int numero = 1;

    if (f == NULL) {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier\n", chemin);
        return -1;
    }
    if (fgets(ligne, sizeof(ligne), f) == NULL)
        return erreur_csv(f, chemin, 1, "fichier vide");

    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char reference[16];
        char nom[64];
        char categorie[16];
        double poids;
        int x, y, stock;
        char extra;
        CATEGORIE_PRODUIT cat = CAT_STANDARD;
        Produit *p;

        numero++;
        if (ligne[0] == '\n' || ligne[0] == '\r')
            continue;

        if (sscanf(ligne, "%15[^;];%63[^;];%lf;%15[^;];%d;%d;%d %c",
                   reference, nom, &poids, categorie, &x, &y, &stock, &extra) != 7)
            return erreur_csv(f, chemin, numero, "ligne mal formee");

        if (liste_rechercher(&e->produits, meme_reference, reference) != NULL)
            return erreur_csv(f, chemin, numero, "reference deja utilisee");

        if (!isfinite(poids) || poids <= 0)
            return erreur_csv(f, chemin, numero, "poids invalide");

        if (stock < 0)
            return erreur_csv(f, chemin, numero, "stock invalide");

        if (strcmp(categorie, "STANDARD") == 0)
            cat = CAT_STANDARD;
        else if (strcmp(categorie, "FRAGILE") == 0)
            cat = CAT_FRAGILE;
        else if (strcmp(categorie, "VOLUMINEUX") == 0)
            cat = CAT_VOLUMINEUX;
        else
            return erreur_csv(f, chemin, numero, "categorie inconnue");

        if (x < 0 || x >= e->largeur || y < 0 || y >= e->hauteur)
            return erreur_csv(f, chemin, numero, "position hors de la carte");

        if (e->carte[y][x] != ETAGERE)
            return erreur_csv(f, chemin, numero, "le produit n'est pas sur une etagere");

        p = malloc(sizeof(Produit));
        if (p == NULL)
            return erreur_csv(f, chemin, numero, "memoire insuffisante");
        memset(p, 0, sizeof(Produit));
        strcpy(p->reference, reference);
        strcpy(p->nom, nom);
        p->poids_kg = poids;
        p->categorie = cat;
        p->etagere.x = x;
        p->etagere.y = y;
        p->stock = stock;

        if (e->carte[y][x - 1] == VERS_BAS) {
            p->case_prelevement.x = x - 1;
            p->case_prelevement.y = y;
        } else {
            p->case_prelevement.x = x + 1;
            p->case_prelevement.y = y;
        }

        if (liste_ajouter_fin(&e->produits, p) != 0) {
            free(p);
            return erreur_csv(f, chemin, numero, "memoire insuffisante");
        }
    }

    fclose(f);
    return 0;
}

static int meme_id_commande(const void *donnee, const void *cle)
{
    const Commande *c = (const Commande *)donnee;

    return strcmp(c->id, (const char *)cle) == 0;
}

static int comparer_arrivee(const void *a, const void *b)
{
    const Commande *ca = (const Commande *)a;
    const Commande *cb = (const Commande *)b;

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

    if (texte[0] == '\0' || texte[0] == '|' ||
        texte[strlen(texte) - 1] == '|' || strstr(texte, "||") != NULL)
        return "ligne de commande mal formee";

    morceau = strtok(texte, "|");

    if (morceau == NULL)
        return "aucune ligne de commande";

    while (morceau != NULL) {
        char reference[16];
        int quantite;
        char extra;
        Produit *p;
        LigneCommande *l;

        if (sscanf(morceau, "%15[^x]x%d %c", reference, &quantite, &extra) != 2)
            return "ligne de commande mal formee";

        p = liste_rechercher(&e->produits, meme_reference, reference);
        if (p == NULL)
            return "produit inconnu";

        if (quantite <= 0)
            return "quantite invalide";

        l = malloc(sizeof(LigneCommande));
        if (l == NULL)
            return "memoire insuffisante";
        l->produit = p;
        l->quantite = quantite;
        l->deposee = 0;

        if (liste_ajouter_fin(&c->lignes, l) != 0) {
            free(l);
            return "memoire insuffisante";
        }
        morceau = strtok(NULL, "|");
    }
    return NULL;
}

int lire_commandes(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL) {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier\n", chemin);
        return -1;
    }
    if (fgets(ligne, sizeof(ligne), f) == NULL)
        return erreur_csv(f, chemin, 1, "fichier vide");

    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char id[16];
        char priorite[16];
        char texte[900];
        int tick_arrivee, echeance;
        char extra;
        const char *cause;
        Commande *c;

        numero++;
        if (ligne[0] == '\n' || ligne[0] == '\r')
            continue;

        if (sscanf(ligne, "%15[^;];%d;%15[^;];%d;%899[^\n\r] %c",
                   id, &tick_arrivee, priorite, &echeance, texte, &extra) != 5)
            return erreur_csv(f, chemin, numero, "ligne mal formee");

        if (liste_rechercher(&e->commandes_a_venir, meme_id_commande, id) != NULL)
            return erreur_csv(f, chemin, numero, "identifiant de commande deja utilise");

        if (tick_arrivee < 0)
            return erreur_csv(f, chemin, numero, "tick d'arrivee invalide");

        if (echeance < tick_arrivee)
            return erreur_csv(f, chemin, numero, "echeance avant l'arrivee");

        if (strcmp(priorite, "STANDARD") != 0 && strcmp(priorite, "EXPRESS") != 0)
            return erreur_csv(f, chemin, numero, "priorite inconnue");

        c = malloc(sizeof(Commande));
        if (c == NULL)
            return erreur_csv(f, chemin, numero, "memoire insuffisante");
        memset(c, 0, sizeof(Commande));
        strcpy(c->id, id);
        c->tick_arrivee = tick_arrivee;
        c->echeance = echeance;
        c->etat = CMD_A_VENIR;
        if (strcmp(priorite, "EXPRESS") == 0)
            c->priorite = PRIO_EXPRESS;
        else
            c->priorite = PRIO_STANDARD;
        liste_init(&c->lignes);

        cause = lire_lignes_commande(c, texte, e);
        if (cause != NULL) {
            liberer_commande(c);
            return erreur_csv(f, chemin, numero, cause);
        }

        if (liste_inserer_trie(&e->commandes_a_venir, c, comparer_arrivee) != 0) {
            liberer_commande(c);
            return erreur_csv(f, chemin, numero, "memoire insuffisante");
        }
    }

    fclose(f);
    return 0;
}

int lire_scenario(const char *dossier, Entrepot *e)
{
    char chemin[256];

    snprintf(chemin, sizeof(chemin), "%s/carte.txt", dossier);
    if (lire_carte(chemin, e) != 0)
        return -1;

    snprintf(chemin, sizeof(chemin), "%s/robots.csv", dossier);
    if (lire_robots(chemin, e) != 0)
        return -1;

    snprintf(chemin, sizeof(chemin), "%s/produits.csv", dossier);
    if (lire_produits(chemin, e) != 0)
        return -1;

    snprintf(chemin, sizeof(chemin), "%s/commandes.csv", dossier);
    if (lire_commandes(chemin, e) != 0)
        return -1;

    return 0;
}
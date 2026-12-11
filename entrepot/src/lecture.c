#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lecture.h"

#define TAILLE_LIGNE 1024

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
    int i = 0;
    while (ligne[i] == ' ' || ligne[i] == '\t')
        i++;
    return ligne[i] == '\n' || ligne[i] == '\r' || ligne[i] == '\0';
}

static int chercher_nom(const char *noms[], int nb, const char *texte)
{
    int i;
    for (i = 0; i < nb; i++)
        if (strcmp(noms[i], texte) == 0)
            return i;
    return -1;
}

static int convertir_symbole(char c)
{
    char symboles[] = "#S^v<>PC";
    int i;
    for (i = 0; i < 8; i++)
        if (symboles[i] == c)
            return i;
    return -1;
}

static int est_fleche(TYPE_CASE t)
{
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

static int dans_carte(const Entrepot *e, int x, int y)
{
    return x >= 0 && x < e->largeur && y >= 0 && y < e->hauteur;
}

static Produit *chercher_produit(const Entrepot *e, const char *reference)
{
    Noeud *n;
    for (n = e->produits.tete; n != NULL; n = n->suivant) {
        Produit *p = n->donnee;
        if (strcmp(p->reference, reference) == 0)
            return p;
    }
    return NULL;
}

static int commande_existe(const Entrepot *e, const char *id)
{
    Noeud *n;
    for (n = e->commandes_a_venir.tete; n != NULL; n = n->suivant) {
        Commande *c = n->donnee;
        if (strcmp(c->id, id) == 0)
            return 1;
    }
    return 0;
}

static const char *probleme_case(const Entrepot *e, int x, int y)
{
    TYPE_CASE **c = e->carte;
    int L = e->largeur, H = e->hauteur;
    int nb = 0;

    if (x == 0 || y == 0 || x == L - 1 || y == H - 1) {
        if (c[y][x] != MUR && c[y][x] != STATION_PREPARATION && c[y][x] != STATION_CHARGE)
            return "le tour doit etre mur ou station";
        return NULL;
    }
    if (y == 1) {
        if (c[y][x] != (x == L - 2 ? VERS_BAS : VERS_DROITE))
            return "couloir haut incorrect";
        return NULL;
    }
    if (y == H - 2) {
        if (c[y][x] != (x == 1 ? VERS_HAUT : VERS_GAUCHE))
            return "couloir bas incorrect";
        return NULL;
    }
    if (x == 1 && c[y][x] != VERS_HAUT)
        return "colonne de retour incorrecte";
    if (x == L - 2 && c[y][x] != VERS_BAS)
        return "derniere allee incorrecte";
    if (x == 1 || x == L - 2)
        return NULL;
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
    for (y = 0; y < e->hauteur; y++)
        for (x = 0; x < e->largeur; x++) {
            const char *cause = probleme_case(e, x, y);
            if (cause != NULL)
                return erreur_case(chemin, x, y, cause);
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
            if (dans_carte(e, x, y) && est_fleche(e->carte[y][x]) && (x == 1 || y == e->hauteur - 2)) {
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
    sprintf(s->id, "%c%d", type == STATION_PREPARATION ? 'P' : 'C', numero);
    s->type = type;
    s->pos.x = x;
    s->pos.y = y;
    s->acces = s->pos;
    return liste_ajouter_fin(&e->stations, s);
}

int lire_carte(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[TAILLE_LIGNE];
    char extra;
    int nb_p = 0, nb_c = 0;
    int x, y, numero;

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
            int type = convertir_symbole(ligne[x]);
            int resultat = 0;

            if (type < 0) {
                fclose(f);
                return erreur_case(chemin, x, y, "caractere inconnu");
            }
            e->carte[y][x] = type;
            if (type == STATION_PREPARATION)
                resultat = ajouter_station(e, type, ++nb_p, x, y);
            if (type == STATION_CHARGE)
                resultat = ajouter_station(e, type, ++nb_c, x, y);
            if (resultat != 0)
                return erreur(f, chemin, y + 2, "memoire insuffisante");
        }
    }

    for (numero = e->hauteur + 2; fgets(ligne, sizeof(ligne), f) != NULL; numero++)
        if (!ligne_vide(ligne))
            return erreur(f, chemin, numero, "ligne en trop (hauteur annoncee trop petite)");
    fclose(f);

    if (verifier_carte(chemin, e) != 0)
        return -1;
    return calculer_acces(e, chemin);
}

static FILE *ouvrir_csv(const char *chemin, const char *attendu)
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
    entete[strcspn(entete, "\r\n")] = '\0';
    if (strcmp(entete, attendu) != 0) {
        erreur(f, chemin, 1, "en-tete incorrect");
        return NULL;
    }
    return f;
}

int lire_robots(const char *chemin, Entrepot *e)
{
    const char *types[] = {"LEGER", "STANDARD", "LOURD"};
    FILE *f = ouvrir_csv(chemin, "id;type;x;y;batterie");
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL)
        return -1;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char id[16], type[16], extra;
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
        if (!(batterie >= 0 && batterie <= 100))
            return erreur(f, chemin, numero, "batterie invalide");
        for (n = e->robots.tete; n != NULL; n = n->suivant) {
            Robot *autre = n->donnee;
            if (strcmp(autre->id, id) == 0)
                return erreur(f, chemin, numero, "identifiant de robot deja utilise");
            if (autre->pos.x == x && autre->pos.y == y)
                return erreur(f, chemin, numero, "case deja occupee par un robot");
        }

        r = calloc(1, sizeof(Robot));
        if (r == NULL || liste_ajouter_fin(&e->robots, r) != 0) {
            free(r);
            return erreur(f, chemin, numero, "memoire insuffisante");
        }
        strcpy(r->id, id);
        r->type = t;
        r->etat = ROBOT_LIBRE;
        r->pos.x = x;
        r->pos.y = y;
        r->batterie = batterie;
    }
    fclose(f);
    return 0;
}

int lire_produits(const char *chemin, Entrepot *e)
{
    const char *categories[] = {"STANDARD", "FRAGILE", "VOLUMINEUX"};
    FILE *f = ouvrir_csv(chemin, "reference;nom;poids_kg;categorie;x;y;stock");
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL)
        return -1;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char reference[16], nom[64], categorie[16], extra;
        double poids;
        int x, y, stock, cat;
        Produit *p;

        numero++;
        if (ligne_vide(ligne))
            continue;
        if (sscanf(ligne, "%15[^;];%63[^;];%lf;%15[^;];%d;%d;%d %c",
                   reference, nom, &poids, categorie, &x, &y, &stock, &extra) != 7)
            return erreur(f, chemin, numero, "ligne mal formee");
        if (chercher_produit(e, reference) != NULL)
            return erreur(f, chemin, numero, "reference deja utilisee");
        if (!(poids > 0) || stock < 0)
            return erreur(f, chemin, numero, "poids ou stock invalide");
        cat = chercher_nom(categories, 3, categorie);
        if (cat < 0)
            return erreur(f, chemin, numero, "categorie inconnue");
        if (!dans_carte(e, x, y))
            return erreur(f, chemin, numero, "position hors de la carte");
        if (e->carte[y][x] != ETAGERE)
            return erreur(f, chemin, numero, "le produit n'est pas sur une etagere");

        p = calloc(1, sizeof(Produit));
        if (p == NULL || liste_ajouter_fin(&e->produits, p) != 0) {
            free(p);
            return erreur(f, chemin, numero, "memoire insuffisante");
        }
        strcpy(p->reference, reference);
        strcpy(p->nom, nom);
        p->poids_kg = poids;
        p->categorie = cat;
        p->etagere.x = x;
        p->etagere.y = y;
        p->stock = stock;
        p->case_prelevement.y = y;
        p->case_prelevement.x = (e->carte[y][x - 1] == VERS_BAS) ? x - 1 : x + 1;
    }
    fclose(f);
    return 0;
}

static int comparer_arrivee(const void *a, const void *b)
{
    const Commande *ca = a;
    const Commande *cb = b;
    return ca->tick_arrivee - cb->tick_arrivee;
}

static const char *lire_lignes_commande(Commande *c, char *texte, const Entrepot *e)
{
    char *morceau;

    if (texte[0] == '|' || texte[strlen(texte) - 1] == '|' || strstr(texte, "||") != NULL)
        return "ligne de commande mal formee";

    for (morceau = strtok(texte, "|"); morceau != NULL; morceau = strtok(NULL, "|")) {
        char reference[16], extra;
        int quantite;
        LigneCommande *l;
        Produit *p;

        if (sscanf(morceau, "%15[^x]x%d %c", reference, &quantite, &extra) != 2)
            return "ligne de commande mal formee";
        p = chercher_produit(e, reference);
        if (p == NULL)
            return "produit inconnu";
        if (quantite <= 0)
            return "quantite invalide";

        l = calloc(1, sizeof(LigneCommande));
        if (l == NULL || liste_ajouter_fin(&c->lignes, l) != 0) {
            free(l);
            return "memoire insuffisante";
        }
        l->produit = p;
        l->quantite = quantite;
    }
    return NULL;
}

int lire_commandes(const char *chemin, Entrepot *e)
{
    const char *priorites[] = {"STANDARD", "EXPRESS"};
    FILE *f = ouvrir_csv(chemin, "id;tick_arrivee;priorite;echeance;lignes");
    char ligne[TAILLE_LIGNE];
    int numero = 1;

    if (f == NULL)
        return -1;
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        char id[16], priorite[16], texte[900], extra;
        int tick_arrivee, echeance, prio;
        const char *cause;
        Commande *c;

        numero++;
        if (ligne_vide(ligne))
            continue;
        if (sscanf(ligne, "%15[^;];%d;%15[^;];%d;%899[^\n\r] %c",
                   id, &tick_arrivee, priorite, &echeance, texte, &extra) != 5)
            return erreur(f, chemin, numero, "ligne mal formee");
        if (commande_existe(e, id))
            return erreur(f, chemin, numero, "identifiant de commande deja utilise");
        if (tick_arrivee < 0 || echeance < tick_arrivee)
            return erreur(f, chemin, numero, "tick d'arrivee ou echeance invalide");
        prio = chercher_nom(priorites, 2, priorite);
        if (prio < 0)
            return erreur(f, chemin, numero, "priorite inconnue");

        c = calloc(1, sizeof(Commande));
        if (c == NULL)
            return erreur(f, chemin, numero, "memoire insuffisante");
        strcpy(c->id, id);
        c->tick_arrivee = tick_arrivee;
        c->echeance = echeance;
        c->priorite = prio;
        c->etat = CMD_A_VENIR;
        cause = lire_lignes_commande(c, texte, e);
        if (cause == NULL && liste_inserer_trie(&e->commandes_a_venir, c, comparer_arrivee) != 0)
            cause = "memoire insuffisante";
        if (cause != NULL) {
            liste_liberer(&c->lignes, free);
            free(c);
            return erreur(f, chemin, numero, cause);
        }
    }
    fclose(f);
    return 0;
}

int lire_scenario(const char *dossier, Entrepot *e)
{
    char chemin[256];

    sprintf(chemin, "%s/carte.txt", dossier);
    if (lire_carte(chemin, e) != 0)
        return -1;
    sprintf(chemin, "%s/robots.csv", dossier);
    if (lire_robots(chemin, e) != 0)
        return -1;
    sprintf(chemin, "%s/produits.csv", dossier);
    if (lire_produits(chemin, e) != 0)
        return -1;
    sprintf(chemin, "%s/commandes.csv", dossier);
    return lire_commandes(chemin, e);
}

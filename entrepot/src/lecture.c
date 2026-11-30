#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lecture.h"

#define TAILLE_LIGNE 1024

static void enlever_fin_ligne(char *ligne)
{
    size_t n = strlen(ligne);
    while (n > 0 && (ligne[n - 1] == '\n' || ligne[n - 1] == '\r'))
    {
        ligne[n - 1] = '\0';
        n--;
    }
}


static TYPE_CASE **allouer_carte(int largeur, int hauteur)
{
    TYPE_CASE **carte = malloc((size_t)hauteur * sizeof(TYPE_CASE *));
    int x, y;

    if (carte == NULL)
        return NULL;
    for (y = 0; y < hauteur; y++)
    {
        carte[y] = malloc((size_t)largeur * sizeof(TYPE_CASE));
        if (carte[y] == NULL)
        {
            while (y > 0)
                free(carte[--y]);
            free(carte);
            return NULL;
        }
        for (x = 0; x < largeur; x++)
            carte[y][x] = MUR;
    }
    return carte;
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


static void nettoyer(Entrepot *e)
{
    liberer_carte(e->carte, e->hauteur);
    e->carte = NULL;
    e->largeur = 0;
    e->hauteur = 0;
    liste_liberer(&e->stations, free);
    liste_init(&e->stations);
}

static int echec(FILE *f, Entrepot *e)
{
    fclose(f);
    nettoyer(e);
    return -1;
}


static int ajouter_station(Entrepot *e, char prefixe, int numero,
                           TYPE_CASE type, Position pos)
{
    Station *s = malloc(sizeof(Station));
    if (s == NULL)
        return -1;

    snprintf(s->id, sizeof s->id, "%c%d", prefixe, numero);
    s->type = type;
    s->pos = pos;
    s->acces = pos;
    file_init(&s->file_attente);
    s->robot_present = NULL;

    if (liste_ajouter_fin(&e->stations, s) != 0)
    {
        free(s);
        return -1;
    }
    return 0;
}


static int convertir_caractere(char c, TYPE_CASE *t)
{
    switch (c)
    {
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
    return t >= VERS_HAUT && t <= VERS_DROITE;
}

static int erreur_case(const char *chemin, int x, int y, const char *cause)
{
   
    fprintf(stderr, "%s:%d: %s (colonne %d)\n", chemin, y + 2, cause, x);
    return -1;
}

int verifier_carte(const char *chemin, const Entrepot *e)
{
    TYPE_CASE **c = e->carte;
    int L = e->largeur, H = e->hauteur;
    int x, y;

    if (L < 5 || H < 5)
    {
        fprintf(stderr, "%s:1: dimensions trop petites (minimum 5 x 5)\n",
                chemin);
        return -1;
    }


    for (x = 0; x < L; x++)
    {
        if (c[0][x] != MUR && c[0][x] != STATION_PREPARATION
            && c[0][x] != STATION_CHARGE)
            return erreur_case(chemin, x, 0, "le tour doit etre mur ou station");
        if (c[H - 1][x] != MUR && c[H - 1][x] != STATION_PREPARATION
            && c[H - 1][x] != STATION_CHARGE)
            return erreur_case(chemin, x, H - 1,
                               "le tour doit etre mur ou station");
    }
    for (y = 0; y < H; y++)
    {
        if (c[y][0] != MUR && c[y][0] != STATION_PREPARATION
            && c[y][0] != STATION_CHARGE)
            return erreur_case(chemin, 0, y, "le tour doit etre mur ou station");
        if (c[y][L - 1] != MUR && c[y][L - 1] != STATION_PREPARATION
            && c[y][L - 1] != STATION_CHARGE)
            return erreur_case(chemin, L - 1, y,
                               "le tour doit etre mur ou station");
    }

    
    for (x = 1; x <= L - 2; x++)
        if (c[1][x] != ((x == L - 2) ? VERS_BAS : VERS_DROITE))
            return erreur_case(chemin, x, 1, "couloir haut incorrect");

   
    for (x = 1; x <= L - 2; x++)
        if (c[H - 2][x] != ((x == 1) ? VERS_HAUT : VERS_GAUCHE))
            return erreur_case(chemin, x, H - 2, "couloir bas incorrect");

    
    for (y = 2; y <= H - 3; y++)
    {
        if (c[y][1] != VERS_HAUT)
            return erreur_case(chemin, 1, y, "colonne de retour incorrecte");
        if (c[y][L - 2] != VERS_BAS)
            return erreur_case(chemin, L - 2, y, "derniere allee incorrecte");
    }

   
    for (x = 2; x <= L - 3; x++)
    {
        int allee = (c[2][x] == VERS_BAS);
        for (y = 2; y <= H - 3; y++)
        {
            if (allee && c[y][x] != VERS_BAS)
                return erreur_case(chemin, x, y,
                                   "allee descendante incomplete");
            if (!allee && c[y][x] != ETAGERE && c[y][x] != MUR)
                return erreur_case(chemin, x, y,
                                   "colonne ni allee complete ni etageres");
        }
    }

    
    for (y = 2; y <= H - 3; y++)
        for (x = 2; x <= L - 3; x++)
            if (c[y][x] == ETAGERE)
            {
                int n = (c[y][x - 1] == VERS_BAS) + (c[y][x + 1] == VERS_BAS);
                if (n == 0)
                    return erreur_case(chemin, x, y,
                                       "etagere sans case de prelevement");
                if (n == 2)
                    return erreur_case(chemin, x, y,
                                       "etagere avec deux cases de prelevement");
            }
    return 0;
}


static int calculer_acces(Entrepot *e, const char *chemin)
{
    static const int dx[4] = { 1, 0, -1, 0 };
    static const int dy[4] = { 0, -1, 0, 1 };
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant)
    {
        Station *s = n->donnee;
        int k, trouve = 0;

        for (k = 0; k < 4 && !trouve; k++)
        {
            int nx = s->pos.x + dx[k];
            int ny = s->pos.y + dy[k];

            if (nx >= 0 && nx < e->largeur && ny >= 0 && ny < e->hauteur
                && est_fleche(e->carte[ny][nx])
                && (nx == 1 || ny == e->hauteur - 2))
            {
                s->acces.x = nx;
                s->acces.y = ny;
                trouve = 1;
            }
        }
        if (!trouve)
        {
            fprintf(stderr, "%s:%d: station %s sans case d'acces\n",
                    chemin, s->pos.y + 2, s->id);
            return -1;
        }
    }
    return 0;
}

int lire_carte(const char *chemin, Entrepot *e)
{
    FILE *f = fopen(chemin, "r");
    char ligne[TAILLE_LIGNE];
    int largeur = 0, hauteur = 0;
    int nb_p = 0, nb_c = 0;
    int x, y, numero;

    if (f == NULL)
    {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier\n", chemin);
        return -1;
    }

    
    if (fgets(ligne, sizeof ligne, f) == NULL
        || sscanf(ligne, "%d %d", &largeur, &hauteur) != 2
        || largeur <= 0 || hauteur <= 0 || largeur >= TAILLE_LIGNE - 2)
    {
        fprintf(stderr, "%s:1: premiere ligne invalide (attendu : largeur hauteur)\n",
                chemin);
        fclose(f);
        return -1;
    }

    e->largeur = largeur;
    e->hauteur = hauteur;
    e->carte = allouer_carte(largeur, hauteur);
    if (e->carte == NULL)
    {
        fprintf(stderr, "%s: memoire insuffisante\n", chemin);
        e->largeur = 0;
        e->hauteur = 0;
        fclose(f);
        return -1;
    }

    
    for (y = 0; y < hauteur; y++)
    {
        int len;

        if (fgets(ligne, sizeof ligne, f) == NULL)
        {
            fprintf(stderr, "%s:%d: ligne manquante (hauteur annoncee : %d)\n",
                    chemin, y + 2, hauteur);
            return echec(f, e);
        }
        enlever_fin_ligne(ligne);
        len = (int)strlen(ligne);
        if (len != largeur)
        {
            fprintf(stderr, "%s:%d: longueur %d au lieu de %d (largeur annoncee)\n",
                    chemin, y + 2, len, largeur);
            return echec(f, e);
        }

        for (x = 0; x < largeur; x++)
        {
            TYPE_CASE t;

            if (convertir_caractere(ligne[x], &t) != 0)
            {
                fprintf(stderr, "%s:%d: caractere inconnu '%c' (colonne %d)\n",
                        chemin, y + 2, ligne[x], x);
                return echec(f, e);
            }
            e->carte[y][x] = t;

            if (t == STATION_PREPARATION || t == STATION_CHARGE)
            {
                Position p;
                int r;

                p.x = x;
                p.y = y;
                if (t == STATION_PREPARATION)
                    r = ajouter_station(e, 'P', ++nb_p, t, p);
                else
                    r = ajouter_station(e, 'C', ++nb_c, t, p);
                if (r != 0)
                {
                    fprintf(stderr, "%s:%d: memoire insuffisante\n",
                            chemin, y + 2);
                    return echec(f, e);
                }
            }
        }
    }

    numero = hauteur + 2;
    while (fgets(ligne, sizeof ligne, f) != NULL)
    {
        enlever_fin_ligne(ligne);
        if (ligne[0] != '\0')
        {
            fprintf(stderr, "%s:%d: ligne en trop (hauteur annoncee : %d)\n",
                    chemin, numero, hauteur);
            return echec(f, e);
        }
        numero++;
    }
    fclose(f);

    if (verifier_carte(chemin, e) != 0 || calculer_acces(e, chemin) != 0)
    {
        nettoyer(e);
        return -1;
    }
    return 0;
}

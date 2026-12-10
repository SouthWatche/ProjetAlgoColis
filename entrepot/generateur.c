#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int x, y;
} Case;

typedef struct {
    char categorie[16];
    double poids;
} InfoProduit;

static int hasard(int min, int max)
{
    return min + rand() % (max - min + 1);
}

static double hasard_reel(double min, double max)
{
    return hasard((int)(min * 10), (int)(max * 10)) / 10.0;
}

static FILE *ouvrir(const char *dossier, const char *nom)
{
    char chemin[512];

    snprintf(chemin, sizeof(chemin), "%s/%s", dossier, nom);
    return fopen(chemin, "w");
}

static char **creer_carte(int largeur, int hauteur, int nb_robots)
{
    char **carte = malloc(hauteur * sizeof(char *));
    int nb_p = largeur / 12;
    int nb_c = (nb_robots + 3) / 4;
    int x, y, k;

    if (carte == NULL)
        return NULL;
    for (y = 0; y < hauteur; y++) {
        carte[y] = malloc(largeur + 1);
        if (carte[y] == NULL)
            return NULL;
        memset(carte[y], '#', largeur);
        carte[y][largeur] = '\0';
    }

    for (x = 1; x <= largeur - 2; x++) {
        carte[1][x] = '>';
        carte[hauteur - 2][x] = '<';
    }
    for (y = 2; y <= hauteur - 3; y++) {
        carte[y][1] = '^';
        carte[y][largeur - 2] = 'v';
    }
    carte[1][largeur - 2] = 'v';
    carte[hauteur - 2][1] = '^';

    for (x = 2; x <= largeur - 3; x++) {
        char symbole = 'S';
        if (x % 3 == 0)
            symbole = 'v';
        else if (x == largeur - 3 && (x - 1) % 3 == 0)
            symbole = '#';
        for (y = 2; y <= hauteur - 3; y++)
            carte[y][x] = symbole;
    }

    if (nb_p < 1)
        nb_p = 1;
    for (k = 0; k < nb_p; k++) {
        x = 2 + (k * (largeur - 5)) / nb_p + (largeur - 5) / (2 * nb_p);
        if (x > largeur - 3)
            x = largeur - 3;
        carte[hauteur - 1][x] = 'P';
    }

    if (nb_c < 2)
        nb_c = 2;
    if (nb_c > hauteur - 4)
        nb_c = hauteur - 4;
    for (k = 0; k < nb_c; k++)
        carte[2 + (k * (hauteur - 4)) / nb_c][0] = 'C';
    return carte;
}

static int lister_cases(char **carte, int largeur, int hauteur, const char *symboles, Case *t)
{
    int nb = 0;
    int x, y;

    for (y = 0; y < hauteur; y++) {
        for (x = 0; x < largeur; x++) {
            if (strchr(symboles, carte[y][x]) != NULL) {
                t[nb].x = x;
                t[nb].y = y;
                nb++;
            }
        }
    }
    return nb;
}

static void ecrire_produits(FILE *f, Case *etageres, int nb_etageres, int nb_produits, InfoProduit *infos)
{
    int i;

    fprintf(f, "reference;nom;poids_kg;categorie;x;y;stock\n");
    for (i = 0; i < nb_produits; i++) {
        Case e = etageres[hasard(0, nb_etageres - 1)];
        int t = hasard(1, 100);

        if (t <= 70) {
            strcpy(infos[i].categorie, "STANDARD");
            infos[i].poids = hasard_reel(0.1, 8.0);
        } else if (t <= 85) {
            strcpy(infos[i].categorie, "FRAGILE");
            infos[i].poids = hasard_reel(0.2, 3.0);
        } else {
            strcpy(infos[i].categorie, "VOLUMINEUX");
            infos[i].poids = hasard_reel(15.0, 90.0);
        }
        fprintf(f, "P%04d;Produit %d;%.1f;%s;%d;%d;%d\n", i + 1, i + 1,
                infos[i].poids, infos[i].categorie, e.x, e.y, hasard(60, 300));
    }
}

static void ecrire_robots(FILE *f, Case *cases, int nb_cases, int nb_robots)
{
    const char *types[] = {"LOURD", "STANDARD", "STANDARD", "LEGER", "LEGER"};
    int i;

    fprintf(f, "id;type;x;y;batterie\n");
    for (i = 0; i < nb_robots; i++) {
        int k = hasard(0, nb_cases - 1);
        Case p = cases[k];

        cases[k] = cases[nb_cases - 1];
        nb_cases--;
        fprintf(f, "R%02d;%s;%d;%d;%d\n", i + 1, types[i % 5], p.x, p.y, hasard(50, 100));
    }
}

static void ecrire_commandes(FILE *f, int nb_commandes, int nb_produits, InfoProduit *infos)
{
    int tick = 0;
    int i, l;

    fprintf(f, "id;tick_arrivee;priorite;echeance;lignes\n");
    for (i = 0; i < nb_commandes; i++) {
        int express = hasard(1, 100) <= 20;
        int nb_lignes = hasard(1, 3);
        int deja[3];
        int echeance;

        if (express)
            echeance = tick + hasard(200, 600);
        else
            echeance = tick + hasard(400, 1600);
        if (express)
            fprintf(f, "C%04d;%d;EXPRESS;%d;", i + 1, tick, echeance);
        else
            fprintf(f, "C%04d;%d;STANDARD;%d;", i + 1, tick, echeance);

        for (l = 0; l < nb_lignes; l++) {
            int p, j, quantite;
            int deja_pris;

            do {
                p = hasard(0, nb_produits - 1);
                deja_pris = 0;
                for (j = 0; j < l; j++) {
                    if (deja[j] == p)
                        deja_pris = 1;
                }
            } while (deja_pris && nb_produits > nb_lignes);
            deja[l] = p;

            quantite = 1;
            if (strcmp(infos[p].categorie, "VOLUMINEUX") != 0)
                quantite = hasard(1, 4);
            if (l > 0)
                fprintf(f, "|");
            fprintf(f, "P%04dx%d", p + 1, quantite);
        }
        fprintf(f, "\n");
        tick += hasard(0, 30);
    }
}

int main(int argc, char **argv)
{
    int valeurs[6] = {41, 15, 15, 120, 500, 42};
    int largeur, hauteur, nb_robots, nb_produits, nb_commandes;
    FILE *f_carte, *f_produits, *f_robots, *f_commandes;
    InfoProduit *infos;
    Case *cases;
    char **carte;
    int i, nb;

    if (argc < 2) {
        printf("Utilisation : %s dossier [largeur hauteur robots produits commandes graine]\n", argv[0]);
        printf("Par defaut  : 41 15 15 120 500 42 (le dossier doit exister)\n");
        return 1;
    }
    for (i = 2; i < argc && i < 8; i++)
        valeurs[i - 2] = atoi(argv[i]);
    largeur = valeurs[0];
    hauteur = valeurs[1];
    nb_robots = valeurs[2];
    nb_produits = valeurs[3];
    nb_commandes = valeurs[4];
    srand(valeurs[5]);

    if (largeur < 8 || hauteur < 6 || largeur > 1000 || hauteur > 1000
        || nb_robots < 1 || nb_produits < 1 || nb_commandes < 1) {
        printf("Parametres invalides (minimum : carte 8 x 6, 1 robot, 1 produit, 1 commande)\n");
        return 1;
    }

    carte = creer_carte(largeur, hauteur, nb_robots);
    infos = malloc(nb_produits * sizeof(InfoProduit));
    cases = malloc(largeur * hauteur * sizeof(Case));
    if (carte == NULL || infos == NULL || cases == NULL) {
        printf("Memoire insuffisante\n");
        return 1;
    }

    f_carte = ouvrir(argv[1], "carte.txt");
    f_produits = ouvrir(argv[1], "produits.csv");
    f_robots = ouvrir(argv[1], "robots.csv");
    f_commandes = ouvrir(argv[1], "commandes.csv");
    if (f_carte == NULL || f_produits == NULL || f_robots == NULL || f_commandes == NULL) {
        printf("Impossible d'ecrire dans %s (le dossier existe-t-il ?)\n", argv[1]);
        return 1;
    }

    fprintf(f_carte, "%d %d\n", largeur, hauteur);
    for (i = 0; i < hauteur; i++)
        fprintf(f_carte, "%s\n", carte[i]);

    nb = lister_cases(carte, largeur, hauteur, "S", cases);
    ecrire_produits(f_produits, cases, nb, nb_produits, infos);

    nb = lister_cases(carte, largeur, hauteur, "<>^v", cases);
    if (nb < nb_robots) {
        printf("Carte trop petite pour %d robots\n", nb_robots);
        return 1;
    }
    ecrire_robots(f_robots, cases, nb, nb_robots);
    ecrire_commandes(f_commandes, nb_commandes, nb_produits, infos);

    fclose(f_carte);
    fclose(f_produits);
    fclose(f_robots);
    fclose(f_commandes);
    printf("Scenario ecrit dans %s\n", argv[1]);

    for (i = 0; i < hauteur; i++)
        free(carte[i]);
    free(carte);
    free(infos);
    free(cases);
    return 0;
}

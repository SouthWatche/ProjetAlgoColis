#ifndef LISTE_H
#define LISTE_H

typedef struct Noeud {
    void *donnee;
    struct Noeud *suivant;
} Noeud;

typedef struct {
    Noeud *tete;
    int taille;
} Liste;

typedef int  (*FonctionComparaison)(const void *a, const void *b);

typedef int  (*FonctionRecherche)(const void *donnee, const void *cle);

typedef void (*FonctionLiberation)(void *donnee);

void  liste_init(Liste *l);
int   liste_est_vide(const Liste *l);

int   liste_ajouter_debut(Liste *l, void *donnee);
int   liste_ajouter_fin(Liste *l, void *donnee);
int   liste_inserer_trie(Liste *l, void *donnee, FonctionComparaison cmp);

void *liste_retirer_tete(Liste *l);
void *liste_retirer_fin(Liste *l);

int   liste_supprimer(Liste *l, const void *donnee);

void *liste_rechercher(const Liste *l, FonctionRecherche f, const void *cle);

void  liste_liberer(Liste *l, FonctionLiberation lib);

#endif

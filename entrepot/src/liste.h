#ifndef LISTE_H
#define LISTE_H

/* Liste simplement chaînée générique (données stockées via void *).
   Elle sert aussi de base à la pile et à la file. */

typedef struct Noeud {
    void *donnee;
    struct Noeud *suivant;
} Noeud;

typedef struct {
    Noeud *tete;
    int taille;
} Liste;

/* cmp(a, b) : <0 si a avant b, 0 si égaux, >0 si a après b */
typedef int  (*FonctionComparaison)(const void *a, const void *b);
/* renvoie 1 si la donnée correspond à la clé, 0 sinon */
typedef int  (*FonctionRecherche)(const void *donnee, const void *cle);
/* libère une donnée (peut être NULL si on ne veut pas libérer les données) */
typedef void (*FonctionLiberation)(void *donnee);

void  liste_init(Liste *l);
int   liste_est_vide(const Liste *l);

/* Les fonctions d'ajout renvoient 0 si OK, -1 si l'allocation échoue */
int   liste_ajouter_debut(Liste *l, void *donnee);
int   liste_ajouter_fin(Liste *l, void *donnee);
int   liste_inserer_trie(Liste *l, void *donnee, FonctionComparaison cmp);

/* Retire et renvoie la donnée de tête (NULL si liste vide) */
void *liste_retirer_tete(Liste *l);
/* Retire le noeud contenant exactement ce pointeur ; renvoie 1 si trouvé, 0 sinon */
int   liste_supprimer(Liste *l, const void *donnee);
/* Renvoie la première donnée qui correspond, ou NULL */
void *liste_rechercher(const Liste *l, FonctionRecherche f, const void *cle);

/* Libère tous les noeuds, et les données si lib != NULL */
void  liste_liberer(Liste *l, FonctionLiberation lib);

#endif

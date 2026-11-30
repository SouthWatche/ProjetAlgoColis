#ifndef HISTORIQUE_H
#define HISTORIQUE_H

/* Liste doublement chaînée des derniers ticks (état + position de chaque robot).
   Au-delà de la capacité, le plus ancien est supprimé. */

typedef struct {
    int x, y;
    int etat;          /* valeur de ETAT_ROBOT */
    double batterie;
} InstantaneRobot;

typedef struct {
    int tick;
    int nb_robots;
    InstantaneRobot *robots;   /* tableau alloué de nb_robots éléments */
} Instantane;

typedef struct NoeudHisto {
    Instantane *instantane;
    struct NoeudHisto *precedent;
    struct NoeudHisto *suivant;
} NoeudHisto;

typedef struct {
    NoeudHisto *debut;      /* le plus ancien */
    NoeudHisto *fin;        /* le plus récent */
    NoeudHisto *courant;    /* position de lecture (pour reculer / avancer en pause) */
    int taille;
    int capacite;
} Historique;

void historique_init(Historique *h, int capacite);
/* Ajoute un instantané alloué (l'historique en devient propriétaire) ; 0 si OK, -1 si erreur */
int  historique_ajouter(Historique *h, Instantane *inst);
/* Se déplace dans l'historique ; renvoie l'instantané atteint, ou NULL si on est au bout */
Instantane *historique_reculer(Historique *h);
Instantane *historique_avancer(Historique *h);
void instantane_liberer(Instantane *inst);
void historique_liberer(Historique *h);

#endif

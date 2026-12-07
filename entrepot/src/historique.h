#ifndef HISTORIQUE_H
#define HISTORIQUE_H



typedef struct {
    int x, y;
    int etat;          
    double batterie;
} InstantaneRobot;

typedef struct {
    int tick;
    int nb_robots;
    InstantaneRobot *robots;  
} Instantane;

typedef struct NoeudHisto {
    Instantane *instantane;
    struct NoeudHisto *precedent;
    struct NoeudHisto *suivant;
} NoeudHisto;

typedef struct {
    NoeudHisto *debut;     
    NoeudHisto *fin;       
    NoeudHisto *courant;   
    int taille;
    int capacite;
} Historique;

void historique_init(Historique *h, int capacite);

int  historique_ajouter(Historique *h, Instantane *inst);

Instantane *historique_reculer(Historique *h);
Instantane *historique_avancer(Historique *h);
void instantane_liberer(Instantane *inst);
void historique_liberer(Historique *h);

#endif

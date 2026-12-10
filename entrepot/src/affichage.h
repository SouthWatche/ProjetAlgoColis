#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include <stddef.h>
#include "types.h"

void effacer_ecran(void);
void afficher_entrepot(const Entrepot *e);   
void afficher_detail_robot(const Entrepot *e, const char *id);
void afficher_detail_commande(const Entrepot *e, const char *id);

void afficher_instantane(const Entrepot *e, const Instantane *inst);

typedef enum {
    ACTION_AUCUNE,
    ACTION_PAUSE,
    ACTION_PAS_A_PAS,
    ACTION_PLUS_VITE,
    ACTION_PLUS_LENT,
    ACTION_DETAIL_ROBOT,
    ACTION_DETAIL_COMMANDE,
    ACTION_RECULER,
    ACTION_AVANCER,
    ACTION_QUITTER
} ACTION;

ACTION lire_action(char *argument, size_t taille);

#endif

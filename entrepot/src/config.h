#ifndef CONFIG_H
#define CONFIG_H

/* Tous les paramètres du programme sont ici (pas d'arguments au lancement).
   Le jour de la soutenance : changer DOSSIER_SCENARIO puis recompiler. */

#define DOSSIER_SCENARIO     "scenarios/01_exemple"
#define AFFICHAGE_ACTIVE     1       /* 1 = mode interactif, 0 = mode sans affichage */
#define GRAINE               42      /* passée à srand() */
#define TICKS_MAX            50000
#define DELAI_AFFICHAGE_MS   100     /* vitesse de l'affichage */

/* Règles du sujet */
#define TAILLE_HISTORIQUE    300     /* nombre de ticks conservés */
#define TICKS_BLOCAGE        20      /* ticks sans mouvement avant de déclarer un blocage */
#define TAILLE_FILE_STATION  3       /* robots en attente max par station */
#define RECHARGE_PAR_TICK    5.0     /* % rechargés par tick */

#endif

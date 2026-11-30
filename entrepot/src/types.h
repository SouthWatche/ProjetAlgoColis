#ifndef TYPES_H
#define TYPES_H

#include "liste.h"
#include "pile.h"
#include "file.h"
#include "historique.h"

/* ---------- Énumérés ----------
   En C, les constantes d'énumérés partagent un seul espace de noms :
   STANDARD ou EN_ATTENTE ne peuvent pas apparaître dans deux énumérés.
   On les préfixe donc. */

typedef enum {
    MUR, ETAGERE,
    VERS_HAUT, VERS_BAS, VERS_GAUCHE, VERS_DROITE,
    STATION_PREPARATION, STATION_CHARGE
} TYPE_CASE;

typedef enum { ROBOT_LEGER, ROBOT_STANDARD, ROBOT_LOURD } TYPE_ROBOT;

typedef enum {
    ROBOT_LIBRE, ROBOT_EN_MISSION, ROBOT_EN_ATTENTE, ROBOT_EN_CHARGE, ROBOT_EN_PANNE
} ETAT_ROBOT;

typedef enum { CAT_STANDARD, CAT_FRAGILE, CAT_VOLUMINEUX } CATEGORIE_PRODUIT;

typedef enum { PRIO_STANDARD, PRIO_EXPRESS } PRIORITE;

typedef enum {
    CMD_A_VENIR, CMD_EN_ATTENTE, CMD_EN_PREPARATION,
    CMD_TERMINEE, CMD_EN_RETARD, CMD_REFUSEE
} ETAT_COMMANDE;

/* ---------- Structures ---------- */

typedef struct { int x, y; } Position;

typedef struct {
    char reference[16];
    char nom[64];
    double poids_kg;
    CATEGORIE_PRODUIT categorie;
    Position etagere;
    Position case_prelevement;
    int stock;
} Produit;

typedef struct {
    Produit *produit;
    int quantite;      /* demandée */
    int deposee;       /* déjà déposée à la station */
} LigneCommande;

typedef struct Station Station;
typedef struct Robot Robot;

typedef struct {
    char id[16];
    int tick_arrivee;
    PRIORITE priorite;
    int echeance;
    Liste lignes;              /* Liste de LigneCommande* */
    Station *station;          /* station de préparation affectée */
    ETAT_COMMANDE etat;
    int tick_fin;
} Commande;

/* Un arrêt de la tournée d'un robot : où il s'arrête et quoi prendre */
typedef struct {
    Produit *produit;
    int quantite;
    Position case_prelevement;
    int ordre;                 /* ordre de passage sur le circuit (clé du tri) */
} Arret;

struct Robot {
    char id[16];
    TYPE_ROBOT type;
    ETAT_ROBOT etat;
    Position pos;
    double batterie;           /* en % */
    double charge_kg;          /* charge actuelle */
    Pile bac;                  /* Pile de Produit* */
    Liste arrets;              /* liste triée d'Arret* */
    Liste trajet;              /* Liste de Position*, cases retirées en tête */
    int distance_totale;
    Commande *commande;        /* commande en cours, NULL si aucune */
    int ticks_restants;        /* ticks restants pour l'action en cours (prise, dépôt, lourd) */
};

struct Station {
    char id[8];                /* "P1", "C2"... */
    TYPE_CASE type;            /* STATION_PREPARATION ou STATION_CHARGE */
    Position pos;
    Position acces;            /* case d'accès */
    File file_attente;         /* File de Robot*, 3 au plus */
    Robot *robot_present;
};

typedef struct {
    int terminees;
    int en_retard;
    int refusees;
    int erreurs;
    int pannes;
    long somme_temps_preparation;
    long distance_totale;
} Statistiques;

typedef struct {
    int largeur, hauteur;
    TYPE_CASE **carte;                 /* tableau 2D dynamique [y][x] */
    Liste robots;                      /* Robot* */
    Liste produits;                    /* Produit* (recherche par référence) */
    Liste stations;                    /* Station* */
    Liste commandes_a_venir;           /* Commande*, triée par tick d'arrivée */
    Liste commandes_express;           /* Commande*, triée par échéance */
    File  commandes_standard;          /* Commande* */
    Liste commandes_terminees;         /* Commande* */
    Historique historique;
    int tick;
    Statistiques stats;
} Entrepot;

#endif

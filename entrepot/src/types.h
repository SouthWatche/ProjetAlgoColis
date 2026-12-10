#ifndef TYPES_H
#define TYPES_H

#include "liste.h"
#include "pile.h"
#include "file.h"
#include "historique.h"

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

typedef struct { int x, y; } Position;

typedef struct {
    char reference[16];
    char nom[64];
    double poids_kg;
    CATEGORIE_PRODUIT categorie;
    Position etagere;
    Position case_prelevement;
    int stock;
    int reserve;
} Produit;

typedef struct {
    Produit *produit;
    int quantite;    
    int deposee;      
} LigneCommande;

typedef struct Station Station;
typedef struct Robot Robot;

typedef struct {
    char id[16];
    int tick_arrivee;
    PRIORITE priorite;
    int echeance;
    Liste lignes;            
    Station *station;          
    ETAT_COMMANDE etat;
    int tick_fin;
} Commande;

typedef struct {
    Produit *produit;
    LigneCommande *ligne;
    int quantite;
    Position case_prelevement;
    int ordre;
} Arret;

struct Robot {
    char id[16];
    TYPE_ROBOT type;
    ETAT_ROBOT etat;
    Position pos;
    double batterie;          
    double charge_kg;         
    Pile bac;                 
    Liste arrets;             
    Liste trajet;              
    int distance_totale;
    Commande *commande;        
    int ticks_restants;       
    Station *cible_station;
    Position cible;
};

struct Station {
    char id[16];              
    TYPE_CASE type;           
    Position pos;
    Position acces;            
    File file_attente;         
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
    TYPE_CASE **carte;                
    Liste robots;                      
    Liste produits;                   
    Liste stations;                   
    Liste commandes_a_venir;         
    Liste commandes_express;          
    File  commandes_standard;         
    Liste commandes_terminees;         
    Historique historique;
    int tick;
    int ticks_sans_mouvement;
    Statistiques stats;
} Entrepot;

#endif

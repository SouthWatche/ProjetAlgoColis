#ifndef FILE_H
#define FILE_H

#include "liste.h"

/* File (FIFO) : files d'attente des stations, commandes standard en attente. */

typedef struct {
    Noeud *tete;
    Noeud *queue;
    int taille;
} File;

void  file_init(File *f);
int   file_est_vide(const File *f);
int   file_enfiler(File *f, void *donnee);   /* 0 si OK, -1 si erreur */
void *file_defiler(File *f);                 /* NULL si vide */
void *file_tete(const File *f);              /* NULL si vide, sans retirer */
void  file_liberer(File *f, FonctionLiberation lib);

#endif

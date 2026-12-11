#ifndef FILE_H
#define FILE_H

#include "liste.h"

typedef struct {
    Noeud *tete;
    Noeud *queue;
    int taille;
} File;

void  file_init(File *f);
int   file_est_vide(const File *f);
int   file_enfiler(File *f, void *donnee);  
void *file_defiler(File *f);                 
void *file_tete(const File *f);              
void  file_liberer(File *f, FonctionLiberation lib);

int   file_contient(const File *f, const void *donnee);
int   file_retirer(File *f, const void *donnee);

#endif

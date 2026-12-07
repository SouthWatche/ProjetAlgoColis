#include <stdio.h>
#include <stdlib.h>
#include "verificateur.h"

int verifier_tick(Entrepot *e, const Instantane *avant)
{
    Noeud *n;
    Noeud *tmp;
    int erreurs = 0;
    int i = 0;

    if (e == NULL || e->carte == NULL)
        return -1;

    n = e->robots.tete;

    while (n != NULL)
    {
        Robot *r = n->donnee;

        if (r->pos.x < 0 || r->pos.x >= e->largeur ||
            r->pos.y < 0 || r->pos.y >= e->hauteur)
        {
            printf("Erreur : robot %s hors de la carte\n", r->id);
            erreurs++;
        }
        else
        {
            TYPE_CASE t = e->carte[r->pos.y][r->pos.x];

            if (t == MUR || t == ETAGERE)
            {
                printf("Erreur : position interdite pour %s\n", r->id);
                erreurs++;
            }
        }

        if (r->batterie < 0 || r->batterie > 100)
        {
            printf("Erreur : batterie invalide pour %s\n", r->id);
            erreurs++;
        }

        tmp = n->suivant;

        while (tmp != NULL)
        {
            Robot *r2 = tmp->donnee;

            if (r->pos.x == r2->pos.x &&
                r->pos.y == r2->pos.y)
            {
                printf("Collision entre %s et %s\n", r->id, r2->id);
                erreurs++;
            }

            tmp = tmp->suivant;
        }

        if (avant != NULL && avant->robots != NULL &&
            i < avant->nb_robots)
        {
            int dx = abs(r->pos.x - avant->robots[i].x);
            int dy = abs(r->pos.y - avant->robots[i].y);

            if (dx + dy > 1)
            {
                printf("Erreur : deplacement invalide de %s\n", r->id);
                erreurs++;
            }
        }

        i++;
        n = n->suivant;
    }

    e->stats.erreurs += erreurs;

    return erreurs;
}

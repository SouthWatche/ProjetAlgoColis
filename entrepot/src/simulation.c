#include <stddef.h>
#include "simulation.h"

void simulation_tick(Entrepot *e)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = (Robot *)n->donnee;
        TYPE_CASE t = e->carte[r->pos.y][r->pos.x];
        int dx = 0;
        int dy = 0;

        if (r->type == ROBOT_LOURD && e->tick % 2 == 1)
            continue;

        if (t == VERS_DROITE)
            dx = 1;
        else if (t == VERS_GAUCHE)
            dx = -1;
        else if (t == VERS_HAUT)
            dy = -1;
        else if (t == VERS_BAS)
            dy = 1;

        r->pos.x = r->pos.x + dx;
        r->pos.y = r->pos.y + dy;
        if (dx != 0 || dy != 0)
            r->distance_totale++;
    }
    e->tick++;
}
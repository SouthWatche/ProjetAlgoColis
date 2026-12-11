#include <stdio.h>
#include "verificateur.h"

static int deplacement_valide(const Entrepot *e, Position a, Position b)
{
    int dx = b.x - a.x;
    int dy = b.y - a.y;
    TYPE_CASE t;
    Noeud *n;

    if (a.x < 0 || a.x >= e->largeur || a.y < 0 || a.y >= e->hauteur)
        return 0;
    if (b.x < 0 || b.x >= e->largeur || b.y < 0 || b.y >= e->hauteur)
        return 0;
    if (dx == 0 && dy == 0)
        return 1;

    n = e->stations.tete;
    while (n != NULL)
    {
        Station *s = n->donnee;
        if (a.x == s->acces.x && a.y == s->acces.y &&
            b.x == s->pos.x && b.y == s->pos.y)
            return 1;
        if (a.x == s->pos.x && a.y == s->pos.y &&
            b.x == s->acces.x && b.y == s->acces.y)
            return 1;
        n = n->suivant;
    }

    if (e->carte[b.y][b.x] < VERS_HAUT ||
        e->carte[b.y][b.x] > VERS_DROITE)
        return 0;

    t = e->carte[a.y][a.x];
    if (t == VERS_HAUT && dx == 0 && dy == -1)
        return 1;
    if (t == VERS_BAS && dx == 0 && dy == 1)
        return 1;
    if (t == VERS_GAUCHE && dx == -1 && dy == 0)
        return 1;
    if (t == VERS_DROITE && dx == 1 && dy == 0)
        return 1;
    if (t == VERS_DROITE && a.y == 1 && dx == 0 && dy == 1 &&
        e->carte[b.y][b.x] == VERS_BAS)
        return 1;
    return 0;
}

int verifier_tick(Entrepot *e, const Instantane *avant)
{
    Noeud *n;
    Noeud *tmp;
    int erreurs = 0;
    int i = 0;
    int j;

    if (e == NULL || e->carte == NULL)
        return -1;
    if (avant != NULL && (avant->nb_robots != e->robots.taille ||
        (avant->nb_robots > 0 && avant->robots == NULL)))
        return -1;

    n = e->robots.tete;
    while (n != NULL)
    {
        Robot *r = n->donnee;
        if (r->pos.x < 0 || r->pos.x >= e->largeur ||
            r->pos.y < 0 || r->pos.y >= e->hauteur)
        {
            printf("Position hors carte : %s\n", r->id);
            erreurs++;
        }
        else if (e->carte[r->pos.y][r->pos.x] == MUR ||
                 e->carte[r->pos.y][r->pos.x] == ETAGERE)
        {
            printf("Position interdite : %s\n", r->id);
            erreurs++;
        }
        if (!(r->batterie >= 0 && r->batterie <= 100))
        {
            printf("Batterie invalide : %s\n", r->id);
            erreurs++;
        }
        tmp = n->suivant;
        while (tmp != NULL)
        {
            Robot *r2 = tmp->donnee;
            if (r->pos.x == r2->pos.x && r->pos.y == r2->pos.y)
            {
                printf("Collision : %s et %s\n", r->id, r2->id);
                erreurs++;
            }
            tmp = tmp->suivant;
        }
        if (avant != NULL)
        {
            Position a;
            a.x = avant->robots[i].x;
            a.y = avant->robots[i].y;
            if (!deplacement_valide(e, a, r->pos))
            {
                printf("Deplacement interdit : %s\n", r->id);
                erreurs++;
            }
            if (a.x != r->pos.x || a.y != r->pos.y)
            {
                if (r->type == ROBOT_LOURD && avant->tick % 2 != 0)
                {
                    printf("Vitesse interdite : %s\n", r->id);
                    erreurs++;
                }
                for (j = 0; j < avant->nb_robots; j++)
                {
                    if (j != i && avant->robots[j].x == r->pos.x &&
                        avant->robots[j].y == r->pos.y)
                    {
                        printf("Case deja occupee : %s\n", r->id);
                        erreurs++;
                        break;
                    }
                }
            }
        }
        i++;
        n = n->suivant;
    }
    e->stats.erreurs += erreurs;
    return erreurs;
}

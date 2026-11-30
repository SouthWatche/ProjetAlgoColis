#include <stdio.h>
#include "liste.h"

static int comparer(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

int main(void)
{
    Liste l;
    int a = 5, b = 2, c = 8;
    Noeud *n;

    liste_init(&l);
    liste_inserer_trie(&l, &a, comparer);
    liste_inserer_trie(&l, &b, comparer);
    liste_inserer_trie(&l, &c, comparer);

    for (n = l.tete; n != NULL; n = n->suivant)
        printf("%d ", *(int *)n->donnee);   /* attendu : 2 5 8 */
    printf("\ntaille = %d\n", l.taille);    /* attendu : 3 */

    liste_liberer(&l, NULL);
    return 0;
}

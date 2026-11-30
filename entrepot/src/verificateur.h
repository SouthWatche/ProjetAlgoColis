#ifndef VERIFICATEUR_H
#define VERIFICATEUR_H

#include "types.h"

/* Vérificateur indépendant du code qui déplace les robots.
   Compare l'état courant à l'état d'avant le tick et contrôle :
   - pas deux robots sur la même case
   - pas de déplacement interdit (sens des flèches, murs, étagères)
   Renvoie le nombre d'erreurs trouvées et les ajoute à e->stats.erreurs. */
int verifier_tick(Entrepot *e, const Instantane *avant);

#endif

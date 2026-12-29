#ifndef STAR_DESTROYER_SETUP_H
#define STAR_DESTROYER_SETUP_H

// The part that the set-up functions of star destroyers have in common.

#include "vehicles/star_destroyer.h"

// What the set-up functions of both star destroyer classes begin with: none of the objects that belong to it are there yet.
inline void RS_starDestroyerSetUp(OBJstarDestroyer *ship)
{
    ship->node_names = &star_destroyer_node_names;
    for (int i = 3; i >= 0; i--)
        ship->part_handles[i] = NO_HANDLE;
    for (int i = 7; i >= 0; i--)
        ship->ion_cannon_handles[i] = NO_HANDLE;
    for (int i = 41; i >= 0; i--)
        ship->small_gun_handles[i] = NO_HANDLE;
    RS_objectAddDrawFlags(ship, 0, DRAW_ENGINES);
    RS_eventTurnOnAtObject(*ship, "stardestroyer_engine");
}

#endif

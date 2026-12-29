#ifndef TURRET_H
#define TURRET_H

// What the turrets with an AI remember about their models: see RS_turretFindMiddle.

#include "characters/character.h"

#define TURRET_MIDDLE_COUNT 8

// The middle that a gun turns around, for one model.
struct TurretMiddle {
    const char *model_name; // the pointer is compared, not the text; 0: free
    int node; // these two as in AIturretBase
    int second_node;
    Vec3 middle; // from the turret's own position
};

extern "C" {

extern TurretMiddle turret_middles[TURRET_MIDDLE_COUNT];

void RS_turretsForgetMiddles(void); // forgets all of them

}

#endif

#ifndef OBJECT_HEALTH_H
#define OBJECT_HEALTH_H

#include "objects/object.h"

// Gives an object all of its health, and as much against ion weapons as it can have.
inline void RS_setHealth(R3Object *object, int ion_resistance, int health)
{
    object->max_health = health;
    object->max_ion_health = ion_resistance;
    object->health = health;
    object->ion_health = ion_resistance;
}

#endif

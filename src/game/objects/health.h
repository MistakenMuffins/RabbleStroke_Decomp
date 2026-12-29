#ifndef HEALTH_H
#define HEALTH_H

#include "objects/object.h"

// How much of its health an object still has: 0 to 1.
inline float RS_getHealthShare(const R3Object *object)
{
    return object->max_health > 0 ? (float)object->health / (float)object->max_health : 1.0f;
}

#endif

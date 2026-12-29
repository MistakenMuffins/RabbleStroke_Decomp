#ifndef VELOCITY_H
#define VELOCITY_H

#include "math/vector.h"

// Gives something a velocity along the axes, instead of its speed forwards.
inline void RS_setVelocity(Transform *transform, float x, float y, float z)
{
    transform->speed = 0.0f;
    transform->velocity.u.values[0] = x;
    transform->velocity.u.values[1] = y;
    transform->velocity.u.values[2] = z;
}

#endif

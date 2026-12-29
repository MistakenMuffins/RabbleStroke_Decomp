#ifndef ROAMING_H
#define ROAMING_H

#include "characters/character.h"
#include "globals.h"

// What the functions that move roaming objects share.

// How far something moves while it brakes from its speed to new_speed. acceleration: how much the speed changes per second.
inline float RS_speedChangeDistance(float speed, float new_speed, float acceleration)
{
    float time = (speed - new_speed) / acceleration;
    return new_speed * time + 0.5f * acceleration * time * time;
}

// Brings the speed of a roaming object closer to another one, for one frame, and updates its velocity. With ROAMING_STOP it brakes until it stands.
// acceleration: how much the speed changes in one frame of the picture, a 60th or a 50th of a second.
inline void RS_approachSpeed(AIMOVEfreeRoaming *roaming, Transform *transform, float speed, float acceleration)
{
    if (roaming->flags & ROAMING_STOP)
        speed = 0.0f;

    if (transform->speed != speed) {
        if (transform->speed > speed) {
            transform->speed -= acceleration * frame_seconds * game_frame_rate;
            if (transform->speed < speed)
                transform->speed = speed;
        } else if (transform->speed < speed) {
            transform->speed += acceleration * frame_seconds * game_frame_rate;
            if (transform->speed > speed)
                transform->speed = speed;
        }
    }
    RS_roamUpdateVelocity(roaming, transform);
}

#endif

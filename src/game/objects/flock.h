#ifndef FLOCK_H
#define FLOCK_H

// How the members of a flock keep their places.

#include "characters/character.h"

// In flags of RS_roamMoveInFlockFlying and RS_roamMoveInFlockOnGround.
enum {
    FLOCK_MOVE_AVOIDS_ALL = 1, // it goes around what is in its way
    FLOCK_MOVE_AVOIDS_NOTHING = 2 // else it only gets out of the way of the players; with this one not even that (only when it flies)
};

extern "C" {

// Looks whether a member of a flock is too near to another one. is_blocked: gets whether one is right in front of it; away_heading: which way leads
// away from the nearest one, if is_too_near gets 1 and not 0.
void RS_flockCheckNeighbours(OBJflock *flock, R3Object *object, int member, unsigned char *is_blocked, float *away_heading, float *is_too_near);
float RS_roamTurnToPitch(AIMOVEfreeRoaming *, Transform *transform, float wanted, float pitch, float seconds, float most); // like RS_roamTurnToHeading, up or down

}

#endif

#ifndef GUN_AIM_H
#define GUN_AIM_H

// How a player turns a gun with the sticks: for player_gun.h and the walkers.

#include "player/mml_misc.h"
#include "physics/physics.h"

extern "C" {

extern float falcon_mini_gun_min_turn_speed; // the slowest that the Falcon's small gun turns, in degrees per second
void RS_directionGetAngles(const Vec3 *direction, float *pitch, float *heading); // the angles of a direction, in degrees; pitch is above 0 for upwards

}

// Where a gun points, and what turns it smoothly to where the player aims.
struct GunAim {
    Vec3 angles; // in degrees: up, to the side, and 0
    DirectionTurner turner;
};

#endif

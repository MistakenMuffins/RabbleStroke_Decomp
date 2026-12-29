#ifndef GUN_HANDLER_H
#define GUN_HANDLER_H

#include "system/array.h"
#include "collision/clsn.h"
#include "common.h"
#include "math_asm.h"
#include "player/player.h"

// A gun of a player's craft that turns by itself, like the head of the AT-ST.
struct PLAYERgunHandler {
    PLAYERcraft *owner;
    float first_angle; // these two say how far it is turned, in degrees: the models use one for each direction
    float second_angle;
    float wanted_first_angle; // it turns to these two
    float wanted_second_angle;
    float first_max; // the limits of the two angles
    float first_min;
    float second_max;
    float second_min;
    int muzzle; // a node of the ship's model, or -1
    // How far to the sides it looks for something to aim at, in radians: where the player aims, and from ahead_axis. BUG: RS_init gives them 5 and
    // 90, which are degrees.
    float aimed_search_angle;
    float free_search_angle;
    float range; // 500 or 900
    int ahead_axis; // which of its directions points ahead: two for each axis, the second one is the opposite
    float search_wait; // the time until it looks for something to aim at again; 0.1 to 0.3
    float unk_3c;
    float turn_speed; // in degrees per second
    int target_handle; // what it aims at, or -1
    int is_flat; // it looks for that in a plane
    Array<unsigned int> target_types; // the types of objects that it aims at: GRP_AIMING_AID_...
    int model_handle; // the model of the ship that it is on
    R3Object *ship;
    int has_limits; // the two angles stay in them

    PLAYERgunHandler(PLAYERcraft *owner) NAMED(PLAYERgunHandler__ctor);
    virtual ~PLAYERgunHandler();
    virtual void RS_getMuzzleTransform(Transform *result) NAMED(PLAYERgunHandler__RS_getMuzzlePlace); // where its muzzle is, but turned like the ship
    virtual void RS_getMuzzlePlace(Transform *result) const NAMED(PLAYERgunHandler__RS_getMuzzleTransform); // where it is and how it is turned
    virtual void RS_center(); // turns it back (PLAYERgunHandler::RS_center)
    virtual void RS_init() NAMED(PLAYERgunHandler__RS_init); // gives everything its first values
    int RS_findTarget(const Vec3 *aim) NAMED(PLAYERgunHandler__RS_findTarget); // the handle of what it could aim at, or -1. aim: where the player aims; may be 0
    void RS_getAngles(int handle, const Transform *from, Vec3 *angles) NAMED(PLAYERgunHandler__RS_getAngles); // where to turn to for an object, in degrees
    void RS_aimAt(int handle) NAMED(PLAYERgunHandler__RS_aimAt);
    void RS_aimAlong(const Vec3 *aim) NAMED(PLAYERgunHandler__RS_aimAlong); // to where the player aims; (0, 0, 0): straight ahead
    void RS_turn(float seconds, const float *angles) NAMED(PLAYERgunHandler__RS_turn); // turns it for one frame. angles: where to; may be 0

    // Both ways, by the same angle in radians.
    void RS_setLimits(float angle)
    {
        aimed_search_angle = angle;
        free_search_angle = angle;

        float limit = RS_toDegrees(angle);

        first_min = -limit;
        first_max = limit;
        second_min = -limit;
        second_max = limit;
    }

    // Both ways, by one angle for each direction, in degrees.
    void RS_setAngleLimits(float first, float second)
    {
        first_min = -first;
        first_max = first;
        second_min = -second;
        second_max = second;
    }
};

#endif

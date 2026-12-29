#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"

extern "C" {

// ROAMING_GO_NEAR_OBJECT, for one frame: a roaming object goes to a place next to another object, which may move. From there it flies on
// straight ahead, and tells its AI when it flies level.
void RS_roamUpdateAirDrop(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    switch (roaming->state_data.go_near.step) {
    case GO_NEAR_ON_WAY: {
        R3Object *object = RS_handleToObject(roaming->state_data.go_near.object_handle);
        if (object) {
            roaming->state_data.go_near.place.RS_setAlong(object->transform.position, object->transform.rotation[2],
                                                          roaming->state_data.go_near.ahead);
            roaming->state_data.go_near.place.RS_addScaled(object->transform.rotation[0], roaming->state_data.go_near.side);
            roaming->state_data.go_near.place.RS_addScaled(object->transform.rotation[1], roaming->state_data.go_near.up);
        }
        break;
    }
    case GO_NEAR_LEVELS_OUT:
    case GO_NEAR_DONE:
        roaming->state_data.go_near.place = roaming->state_data.go_near.far_place;
        break;
    }

    RS_roamSteerTowards(roaming, &transform, &roaming->state_data.go_near.place, 0, 0, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
    float distance = RS_vec3Distance(&transform.position, &roaming->state_data.go_near.place);
    switch (roaming->state_data.go_near.step) {
    case GO_NEAR_ON_WAY:
        if (distance < roaming->state_data.go_near.distance) {
            roaming->state_data.go_near.step = GO_NEAR_LEVELS_OUT;
            roaming->state_data.go_near.far_place.u.values[0] = transform.rotation[2].u.values[0];
            roaming->state_data.go_near.far_place.u.values[1] = 0.0f;
            roaming->state_data.go_near.far_place.u.values[2] = transform.rotation[2].u.values[2];
            RS_vec3Normalize(&roaming->state_data.go_near.far_place); // a direction until here
            roaming->state_data.go_near.far_place.RS_setAlong(transform.position, roaming->state_data.go_near.far_place, 10000.0f);
        }
        break;
    case GO_NEAR_LEVELS_OUT: {
        float roll;
        float pitch;
        float heading;
        RS_transformGetAngles(&transform, &roll, &pitch, &heading);
        if (roll > 3.1415927f)
            roll -= 6.2831855f;
        if (pitch > 3.1415927f)
            pitch -= 6.2831855f;
        if (RS_abs(roll) < 0.017453292f && RS_abs(pitch) < 0.017453292f) { // 1 degree
            roaming->state_data.go_near.step = GO_NEAR_DONE;
            roaming->move->RS_aiMoveDropCargo();
        }
        break;
    }
    case GO_NEAR_DONE:
        break;
    }
    RS_roamApproachSpeedDefault(roaming, &transform, roaming->speed);
    RS_transformStraighten(&transform);
}

// ROAMING_SPEED_AWAY, for one frame: the object leaves the level towards a waypoint. It turns until it points there and does not lean, then it flies
// straight on, faster and faster: up to 500 within a second, then by 187.5 per second. At 2000 it is removed.
void RS_roamUpdateEnterHyperspace(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    if (roaming->state_data.speed_away.step == SPEED_AWAY_ON_WAY) {
        float aside; // how far to the side or up or down the place is, as a part of how far ahead it is
        float roll;
        RS_roamSteerTowards(roaming, &transform, &roaming->state_data.speed_away.place, &aside, 0, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, &roll);
        if (roll > 3.1415927f) {
            roll -= 6.2831855f;
            roll = RS_abs(roll);
        }
        RS_roamApproachSpeedDefault(roaming, &transform, transform.speed);
        if (aside < 0.01f && roll < 0.034906585f) // 2 degrees
            roaming->state_data.speed_away.step++;
        return;
    }

    float speed;
    if (roaming->state_data.speed_away.step == SPEED_AWAY_FIRST) {
        speed = (500.0f - roaming->state_data.speed_away.start_speed) * roaming->state_data.speed_away.time
            + roaming->state_data.speed_away.start_speed;
        roaming->state_data.speed_away.time += frame_seconds;
        if (roaming->state_data.speed_away.time >= 1.0f) {
            roaming->state_data.speed_away.step++;
            roaming->state_data.speed_away.time -= 1.0f;
        }
    } else {
        speed = roaming->state_data.speed_away.time * 187.5f + 500.0f;
        roaming->state_data.speed_away.time += frame_seconds;
        if (speed >= 2000.0f) {
            RS_objectRemove(roaming->move->object);
            return;
        }
    }
    transform.RS_setVelocity(transform.rotation[2], speed);
}

// A roaming object goes to a place that is given as seen from another object: how far to the side, up and ahead of it. It is there when it is as near as
// distance. See RS_roamUpdateAirDrop.
void RS_roamStartAirDrop(AIMOVEfreeRoaming *roaming, int object_handle, float side, float up, float ahead, float distance)
{
    RS_roamChangeState(roaming, ROAMING_GO_NEAR_OBJECT);
    roaming->state_data.go_near.object_handle = object_handle;
    roaming->state_data.go_near.side = side;
    roaming->state_data.go_near.up = up;
    roaming->state_data.go_near.ahead = ahead;
    roaming->state_data.go_near.distance = distance;
    roaming->state_data.go_near.place = roaming->move->object->transform.position;
    roaming->state_data.go_near.step = GO_NEAR_ON_WAY;
}

// A roaming object turns to a waypoint and leaves the level that way, very fast (RS_roamUpdateEnterHyperspace). waypoint: NO_WAYPOINT: it leaves at once,
// straight ahead.
void RS_roamStartEnterHyperspace(AIMOVEfreeRoaming *roaming, int waypoint)
{
    RS_roamChangeState(roaming, ROAMING_SPEED_AWAY);
    if (waypoint != NO_WAYPOINT) {
        roaming->state_data.speed_away.place = RS_waypointGetPosition(waypoint);
        roaming->state_data.speed_away.step = SPEED_AWAY_ON_WAY;
    } else
        roaming->state_data.speed_away.step = SPEED_AWAY_FIRST;
    roaming->state_data.speed_away.time = 0.0f;
    roaming->state_data.speed_away.start_speed = roaming->move->object->transform.speed;
}

}

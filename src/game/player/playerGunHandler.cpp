// The class PLAYERgunHandler.

class type_info;
#pragma implementation "PLAYERgunHandler"

#include "characters/character.h"
#include "collision/clsn.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/mml_misc.h"
#include "player_craft/gun_handler.h"
#include "system/array_code.h"

int PLAYERgunHandler::RS_findTarget(const Vec3 *aim)
{
    Transform gun;
    Vec3 direction;
    int types[12];
    int target;
    unsigned int i;

    RS_getMuzzlePlace(&gun);

    float angle = free_search_angle;

    if (aim && !RS_isNear(*aim, zero_vector)) {
        direction = *aim;
        angle = aimed_search_angle;
    } else {
        switch (ahead_axis) {
        case 4:
            direction = gun.rotation[2];
            break;
        case 5:
            direction.RS_setNegative(gun.rotation[2]);
            break;
        case 0:
            direction = gun.rotation[0];
            break;
        case 1:
            direction.RS_setNegative(gun.rotation[0]);
            break;
        case 2:
            direction = gun.rotation[1];
            break;
        case 3:
            direction.RS_setNegative(gun.rotation[1]);
            break;
        }
    }
    angle = RS_toDegrees(angle);
    for (i = 0; i < target_types.RS_getCount(); i++)
        types[i] = target_types[i];
    types[target_types.RS_getCount()] = OBJECT_TYPE_COUNT;
    if (is_flat)
        target = RS_objectFindNearestInConeOnPlane(ship->handle, -1, &gun.position, &direction, 0.0f, range, angle, types,
                                                   &owner->RS_getTransform()->rotation[1]);
    else
        target = RS_objectFindNearestInCone(ship->handle, -1, &gun.position, &direction, 0.0f, range, angle, types, 0);
    search_wait = RS_randFloatMax(0.2f) + 0.1f;
    return target;
}

// Where to turn to so that an object is ahead, seen from a place: two angles in degrees. (0, 0, 0) if there is no such object.
void PLAYERgunHandler::RS_getAngles(int handle, const Transform *from, Vec3 *angles)
{
    angles->RS_clear();
    if (handle == -1)
        return;

    R3Object *object = (R3Object *)RS_handleResolve(handle);

    if (!object)
        return;

    Transform place = object->transform;
    Vec3 line;

    line.RS_setDifference(place.position, from->position);
    if (!RS_isNear(line, zero_vector))
        RS_vec3Normalize(&line);
    else
        line = from->rotation[2];
    RS_objectGetAimPoint(handle, &from->position, &line, &place.position);
    RS_transformGetAnglesToPlace(&place, from, angles);
}

void PLAYERgunHandler::RS_aimAt(int handle)
{
    Vec3 angles;
    Transform from;

    target_handle = handle;
    RS_getMuzzlePlace(&from);
    RS_getAngles(handle, &from, &angles);
    wanted_first_angle = RS_wrapDegrees(angles.u.values[0]);
    wanted_second_angle = RS_wrapDegrees(angles.u.values[1]);
}

// The gun turns to where the player aims.
void PLAYERgunHandler::RS_aimAlong(const Vec3 *aim)
{
    target_handle = -1;
    if (RS_isNear(*aim, zero_vector)) {
        wanted_second_angle = wanted_first_angle = 0.0f;
    } else {
        Vec3 angles;
        Transform from;

        RS_getMuzzlePlace(&from);
        RS_transformGetAnglesToDirection(aim, &from, &angles);
        wanted_first_angle = RS_wrapDegrees(angles.u.values[0]);
        wanted_second_angle = RS_wrapDegrees(angles.u.values[1]);
    }
}

// How far it is from one angle to another, the shorter way: from -180 to 180.
static inline float RS_getAngleBetween(float from, float to)
{
    float start = RS_wrapDegrees(from) + 360.0f;
    float way = RS_wrapDegrees(to) + 360.0f - start;
    float other_way = way > 0.0f ? way - 360.0f : way + 360.0f;

    if (RS_abs(way) < RS_abs(other_way))
        return way;
    return other_way;
}

// Turns a gun of the player's craft for one frame, towards the angles that it should have.
void PLAYERgunHandler::RS_turn(float seconds, const float *angles)
{
    float way;

    search_wait = RS_maxPlain(0.0f, search_wait - seconds);
    if (angles) {
        wanted_first_angle = angles[0];
        wanted_second_angle = angles[1];
    }

    way = RS_getAngleBetween(first_angle, wanted_first_angle);
    if (!RS_isNearZero(way))
        first_angle = RS_wrapDegrees(first_angle + turn_speed * seconds * RS_clamp(way * 0.05f, -1.0f, 1.0f));
    if (has_limits)
        first_angle = RS_clamp(first_angle, first_min, first_max);

    way = RS_getAngleBetween(second_angle, wanted_second_angle);
    if (!RS_isNearZero(way))
        second_angle = RS_wrapDegrees(second_angle + turn_speed * seconds * RS_clamp(way * 0.05f, -1.0f, 1.0f));
    if (has_limits)
        second_angle = RS_clamp(second_angle, second_min, second_max);
}

PLAYERgunHandler::PLAYERgunHandler(PLAYERcraft *new_owner) : owner(new_owner), target_types(0)
{
    ship = owner->RS_getObject();
    model_handle = owner->RS_getObject()->model_handle;
    PLAYERgunHandler::RS_init();
}

PLAYERgunHandler::~PLAYERgunHandler()
{
}

// Where the muzzle of a gun of the player's craft is; it is turned like the craft.
void PLAYERgunHandler::RS_getMuzzleTransform(Transform *result)
{
    *result = ship->transform;
    RS_modelGetNodePosition(&result->position, model_handle, &ship->transform, muzzle);
}

// Where a gun of the player's craft is and how it is turned.
void PLAYERgunHandler::RS_getMuzzlePlace(Transform *result) const
{
    *result = ship->transform;
    RS_modelGetNodeTransform(result, model_handle, &ship->transform, muzzle);
}

// The gun aims at nothing and turns back to where it points straight ahead at once.
void PLAYERgunHandler::RS_center()
{
    target_handle = -1;
    first_angle = 0.0f;
    second_angle = 0.0f;
    wanted_first_angle = 0.0f;
    wanted_second_angle = 0.0f;
    search_wait = 0.0f;
}

// Gives everything of a gun of the player's craft its first values.
void PLAYERgunHandler::RS_init()
{
    RS_center();
    muzzle = -1;
    aimed_search_angle = 5.0f;
    turn_speed = free_search_angle = 90.0f;
    range = 500.0f;
    ahead_axis = 4;
    first_max = 90.0f;
    first_min = -90.0f;
    second_max = 360.0f;
    second_min = -360.0f;
    unk_3c = 600.0f;

    target_types.RS_clear();
    target_types.RS_add(GRP_AIMING_AID_TEAM_1);
    is_flat = 1;
    has_limits = 0;
}

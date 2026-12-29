// The classes OBJimperialLandingShip and OBJimperialLandingShipAI.

class type_info;
#pragma implementation "OBJimperialLandingShip"
#pragma implementation "OBJimperialLandingShipAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/blinking_lights.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "scripts/script.h"

extern const NodeNames landing_ship_node_names;
extern const EngineGlows landing_ship_engine_glows;

// How high the floor of the landing ship is at a place: it is higher between its two doors, and behind each one a ramp leads down to the ground.
float OBJimperialLandingShip::RS_getFloorHeight(float x, float z)
{
    const Transform &transform = RS_seeTransform();
    Matrix34 inverse;
    Matrix34 matrix;
    Vec3 place;
    Vec3 local; // seen from the ship

    Mtx43ToMtxScaled(&transform, matrix);
    RS_mtxInverse(inverse, matrix);
    place.u.values[0] = x;
    place.u.values[1] = 0.0f;
    place.u.values[2] = z;
    PSMTXMultVec(&local, inverse, &place);

    float ground = transform.position.u.values[1] - 39.5f;
    float height = transform.position.u.values[1] - 25.5f;
    if (local.u.values[2] <= 35.0f && local.u.values[2] >= -35.0f)
        return height;
    if (local.u.values[2] > 128.0f || local.u.values[2] < -83.0f)
        height = ground;
    else if (local.u.values[2] > 35.0f) {
        float slope = (ground - height) / (128.0f - 35.0f);
        height += (local.u.values[2] - 35.0f) * slope;
    } else {
        float way = local.u.values[2] - -35.0f;
        float slope = (ground - height) / (-83.0f - -35.0f);
        height += way * slope;
    }
    return height;
}

// Sets up a landing ship of the Empire, without its AI. In the first part of the Dantooine level its four searchlights are on, and each one swings in
// its own way.
void OBJimperialLandingShip::RS_init()
{
    OBJcraft::RS_init();
    node_names = &landing_ship_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, DRAW_ENGINES);
    RS_setSoundOn(1);
    is_posed_at_once = 1;
    part_1_angle = 0.0f;

    has_searchlights = current_level && dynamic_cast<LEVEL_L_02_Dantooine *>(current_level) && RS_levelGetPart(current_level) == 1;
    if (has_searchlights) {
        for (unsigned int i = 0; i < 4; i++) {
            searchlights[i].angles[0] = RS_randRange(0.0f, 3.1415927f);
            searchlights[i].speeds[0] = RS_randRange(0.1f, 0.6f) * 3.0f;
            searchlights[i].angles[1] = RS_randRange(0.0f, 3.1415927f);
            searchlights[i].speeds[1] = RS_randRange(0.1f, 0.6f) * 3.0f;
        }
    }
}

// Updates a landing ship of the Empire for one frame, without its AI: the swinging of its searchlights, its engines and the part of its model that
// goes around all the time.
void OBJimperialLandingShip::RS_update()
{
    if (has_searchlights) {
        for (unsigned int i = 0; i < 4; i++) {
            static const int first_parts[4] = {17, 19, 21, 23}; // of the model, one for each searchlight
            static const int second_parts[4] = {18, 20, 22, 24};
            float swing[2];

            swing[0] = RS_sin(searchlights[i].angles[0]);
            swing[1] = RS_sin(searchlights[i].angles[1]);
            searchlights[i].angles[0] += searchlights[i].speeds[0] * frame_seconds;
            while (searchlights[i].angles[0] > 6.2831855f)
                searchlights[i].angles[0] -= 6.2831855f;
            searchlights[i].angles[1] += searchlights[i].speeds[1] * frame_seconds;
            while (searchlights[i].angles[1] > 6.2831855f)
                searchlights[i].angles[1] -= 6.2831855f;
            RS_simaSetPart(*this, first_parts[i], swing[0] * 0.5f);
            RS_simaSetPart(*this, second_parts[i], swing[1] * 0.045f);
        }
    }
    WObject::RS_update();
    RS_updateEngine(frame_seconds);
    RS_blinkingLightsSetBeamLength(model_handle, 0, has_searchlights ? 1.0f : 0.0f);
    part_1_angle += frame_seconds * 2.0f;
    if (part_1_angle >= 6.2831855f)
        part_1_angle -= 6.2831855f;
    RS_simaSetPart(*this, 1, part_1_angle);
    if (is_posed_at_once) {
        RS_simaUpdateModel(*this);
        RS_modelInstanceUpdatePose(model_handle);
    }
}

extern "C" {

// Marks what the large landing ship brings as not there yet. Always returns 0. The smaller one has the same for its cargo (RS_imperialLanderHoldCargo).
int RS_landingShipPrepareLevelData(const L3DlandingShip *l3d_ship)
{
    for (int i = 0; i < 4; i++) {
        L3Dobject *cargo = RS_l3dFromHandle(l3d_ship->cargo[i]);
        if (cargo) {
            L3DpickupPart *part = cargo->RS_getPickupPart();
            if (part)
                part->is_held = 1;
        }
    }
    return 0;
}

}

// Sets up an imperial landing ship that the computer controls: the ship itself, its AI and its weapon, and where it lands. It can also
// stand on the ground at first, with its door open.
void OBJimperialLandingShipAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DlandingShip *l3d_ship = static_cast<L3DlandingShip *>(l3d_obj);

    RS_init();
    is_posed_at_once = 0;
    pickup_handle = -1;
    pickup_state = PICKUP_NONE;
    RS_aiInit(l3d_ship, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, l3d_ship, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    leave_flag = RS_getFlagNumber(l3d_ship->leave_flag);
    braking_time = l3d_ship->braking_time;
    acceleration_time = l3d_ship->acceleration_time;
    if (path)
        landing_place = RS_pathDistanceOfLink(path, l3d_ship->landing_event);
    else
        landing_place = 0.0f;

    if (braking_time >= 0.0f) {
        landing_state = LANDING_SHIP_ON_ITS_WAY;
        doors[0] = 0.0f;
        doors[1] = 0.0f;
        RS_simaSetPart(*this, 0, 1.0f);
    } else {
        doors[0] = 1.0f;
        doors[1] = 1.0f;
        RS_simaSetPart(*this, 2, doors[0]);
        RS_simaSetPart(*this, 3, doors[1]);
        landing_state = LANDING_SHIP_LANDED;

        Transform &transform = RS_changeTransform();
        AIMOVE &move = *this;
        float ground = RS_aiMoveGetGroundHeight(&move, transform.position.u.values[0], transform.position.u.values[1], transform.position.u.values[2],
                                                0, 0, 0, 0);
        Vec3 foot;
        RS_modelGetNodePosition(&foot, model_handle, &transform, 10);
        height = ground - (foot.u.values[1] - transform.position.u.values[1]);
        RS_applyTransform();
        if (path) {
            way_speed = path->speed;
            RS_pathSetSpeedTarget(path, 0.0f, 0.0f, 0);
            way_speed = 0.0f;
        }
    }
    cargo_time = l3d_ship->cargo_time;
    landed_time = l3d_ship->landed_time;
    sparks_handle = -1;
    RS_simaUpdateModel(*this);
    RS_modelInstanceUpdatePose(model_handle);
}

// Faster and faster, up to 18.
static inline void RS_speedUp(OBJimperialLandingShipAI *ship)
{
    if (ship->height_speed != 18.0f) {
        ship->height_speed += frame_seconds * 5.0f;
        if (ship->height_speed > 18.0f)
            ship->height_speed = 18.0f;
    }
}

// Updates a computer-controlled landing ship of the Empire for one frame. It lands at a place of its line, opens its doors, stays there for some time
// or until a flag is set, and takes off again. It can also take along another object, which docks above it.
void OBJimperialLandingShipAI::RS_update()
{
    OBJimperialLandingShip::RS_update();
    RS_aiUpdate(frame_seconds);

    AIMOVE &move = *this;
    if (move.control == 0) {
        const Transform &transform = RS_seeTransform();

        switch (landing_state) {
        case LANDING_SHIP_ON_ITS_WAY:
            if (landing_place == -1.0f)
                break;
            if (path->distance > landing_place - braking_time * path->speed) {
                landing_state = LANDING_SHIP_LANDS;
                way_speed = path->speed;
                RS_pathSetSpeedTarget(path, 0.0f, landing_place, 1);
                height_speed = 0.0f;
                height = -10000.0f;
            }
            break;
        case LANDING_SHIP_LANDS:
            if (transform.speed <= 12.0f) {
                if (height == -10000.0f)
                    height = transform.position.u.values[1];
                Transform &moved = RS_changeTransform();
                float ground = RS_aiMoveGetGroundHeight(&move, moved.position.u.values[0], moved.position.u.values[1],
                                                        moved.position.u.values[2], 0, 0, 0, 0);
                Vec3 foot;
                RS_modelGetNodePosition(&foot, model_handle, &moved, 10);
                ground -= foot.u.values[1] - moved.position.u.values[1];
                float distance = height - ground;
                if (distance < 50.0f) {
                    height_speed = distance / 50.0f * 18.0f;
                    if (height_speed < 1.0f)
                        height_speed = 1.0f;
                } else
                    RS_speedUp(this);
                height -= height_speed * frame_seconds;
                if (cargo_time > 0.0f) {
                    cargo_time -= frame_seconds;
                    if (cargo_time <= 0.0f)
                        cargo_time = -1.0f;
                }
                if (height <= ground) {
                    height = ground;
                    landing_state = LANDING_SHIP_LANDED;
                    if (cargo_time != -2.0f)
                        cargo_time = -1.0f;
                }
                if (cargo_time == -1.0f) {
                    cargo_time = -2.0f;
                    doors[0] = 0.0f;
                    doors[1] = RS_randRange(10.3f, 10.5f);
                    const L3DlandingShip *l3d_ship = (const L3DlandingShip *)l3d_obj;
                    for (int i = 0; i < 4; i++) {
                        L3Dobject *cargo = RS_l3dFromHandle(l3d_ship->cargo[i]);
                        if (cargo) {
                            L3DpickupPart *part = cargo->RS_getPickupPart();
                            if (part) {
                                part->is_held = 0;
                                L3Dcommon *common = cargo->RS_getCommon();
                                if (common)
                                    common->flags |= L3D_COMMON_HAS_CARRIER;
                            }
                        }
                    }
                } else if (cargo_time == -2.0f)
                    RS_landingShipOpenDoors(this);
                moved.position.u.values[1] = height;
            }
            RS_landingShipSetFlightPart(this, transform.speed);
            break;
        case LANDING_SHIP_LANDED:
            RS_changeTransform().position.u.values[1] = height;
            RS_landingShipOpenDoors(this);
            // Either its time is over, or its flag is set.
            if (leave_flag == 0 ? (landed_time -= frame_seconds) <= 0.0f
                : leave_flag & 0x80 ? RS_isHighFlagSet(leave_flag)
                : RS_isFlagSet(leave_flag)) {
                landing_state = LANDING_SHIP_CLOSES;
                doors[0] = 1.0f;
                doors[1] = RS_randRange(10.3f, 10.5f);
            }
            break;
        case LANDING_SHIP_CLOSES:
            RS_changeTransform().position.u.values[1] = height;
            if (doors[0] > 10.0f) {
                doors[0] -= frame_seconds;
                if (doors[0] <= 10.0f)
                    doors[0] = 1.0f;
            } else if (doors[0] > 0.0f) {
                doors[0] -= frame_seconds * 0.5f;
                if (doors[0] < 0.0f)
                    doors[0] = 0.0f;
                RS_simaSetPart(*this, 2, doors[0]);
            }
            if (doors[1] > 10.0f) {
                doors[1] -= frame_seconds;
                if (doors[1] <= 10.0f)
                    doors[1] = 1.0f;
            } else if (doors[1] > 0.0f) {
                doors[1] -= frame_seconds * 0.5f;
                if (doors[1] < 0.0f)
                    doors[1] = 0.0f;
                RS_simaSetPart(*this, 3, doors[1]);
            }
            if (doors[0] == 0.0f && doors[1] == 0.0f) {
                height_speed = 0.0f;
                landing_state = LANDING_SHIP_RISES;
            }
            break;
        case LANDING_SHIP_RISES:
            RS_speedUp(this);
            height += height_speed * frame_seconds;
            if (way_speed != -1.0f && height > transform.position.u.values[1] - 10.0f) {
                RS_pathSetSpeedTarget(path, way_speed, acceleration_time, 0);
                way_speed = -1.0f;
                flight_part = 0.0f;
            }
            if (way_speed == -1.0f) {
                flight_part += frame_seconds * 0.5f;
                if (flight_part >= 1.0f) {
                    flight_part = 1.0f;
                    landing_state = LANDING_SHIP_LEAVES;
                }
                RS_simaSetPart(*this, 0, flight_part);
            }
            if (height < transform.position.u.values[1])
                RS_changeTransform().position.u.values[1] = height;
            else if (flight_part == 1.0f)
                landing_state = LANDING_SHIP_LEAVES;
            break;
        case LANDING_SHIP_LEAVES:
            break;
        }
    }

    if (pickup_state != PICKUP_NONE) {
        if (free_roaming)
            free_roaming->flags |= ROAMING_SKIP_AXES;
        WObject *object = RS_handleResolve(pickup_handle);
        if (object) {
            AIMOVE *object_move = dynamic_cast<AIMOVE *>(object);
            AIMOVEfreeRoaming *roaming = object_move->free_roaming;
            const Transform &ship_transform = RS_seeTransform();
            Transform &transform = object->RS_changeTransform();
            float speed = 0.0f;
            Vec3 place;

            switch (pickup_state) {
            case PICKUP_COMES_BEHIND: {
                // Behind it by 400, and as much more as the object needs for turning around.
                float turn_distance = transform.speed * (3.1415927f / (roaming->turn_speed * game_frame_rate));
                place.RS_setAlong(ship_transform.position, ship_transform.rotation[2], -400.0f - turn_distance);
                place.RS_addScaledBy(ship_transform.rotation[1], 100.0f);
                RS_roamApproachSpeedDefault(roaming, &transform, roaming->speed);
                break;
            }
            case PICKUP_COMES_ABOVE:
                place.RS_setAlong(ship_transform.position, ship_transform.rotation[1], 100.0f);
                break;
            case PICKUP_DOCKS: {
                // By at most 5 degrees per second.
                RS_transformTurnLike(&transform, &ship_transform, frame_seconds * 0.08726646f);
                place.RS_setAlong(ship_transform.position, ship_transform.rotation[1], 51.0f);
                place.RS_subtract(transform.position);
                float length = RS_vec3Normalize(&place);
                float most = frame_seconds * 10.0f;
                float distance;
                if (length * 0.05f > most)
                    distance = most;
                else
                    distance = length * 0.05f;
                transform.position.RS_addScaledBy(place, distance);
                RS_roamApproachSpeed(roaming, &transform, speed, 1.0f / game_frame_rate * 60.0f);
                if (distance < 0.001f)
                    pickup_state++;
                break;
            }
            case PICKUP_CARRIED:
                object_move->control = 4;
                object_move->ground_handle = this->WObject::handle;
                break;
            case PICKUP_RELEASED:
                transform.position.RS_addScaledBy(transform.rotation[1], frame_seconds * 20.0f);
                pickup_time += frame_seconds;
                if (pickup_time > 5.0f) {
                    RS_roamStart(object_move);
                    pickup_state = PICKUP_NONE;
                }
                break;
            }

            if (pickup_state == PICKUP_COMES_BEHIND || pickup_state == PICKUP_COMES_ABOVE) {
                float ahead;
                int is_avoiding;
                RS_roamSteerTowards(roaming, &transform, &place, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 1, 0.0f, 0);
                float distance = RS_vec3Distance(&transform.position, &place);
                if (pickup_state == PICKUP_COMES_ABOVE) {
                    // It brakes so that it stands after four seconds.
                    float time = 4.0f;
                    float braking = roaming->speed / time;
                    speed = roaming->speed;
                    if (distance < transform.speed * time - 0.5f * braking * time * time)
                        speed = 0.0f;
                    RS_roamApproachSpeed(roaming, &transform, speed, braking * (1.0f / game_frame_rate));
                }
                if (distance < transform.speed)
                    pickup_state++;
            }
            object->RS_applyTransform();
        } else
            pickup_state = PICKUP_NONE;
    }
    RS_simaUpdateModel(*this);
    RS_modelInstanceUpdatePose(model_handle);
}

// Returns the handle of the landing ship that brings an object, or -1: the first one whose level data has the object in its list.
int RS_landingShipFindForCargo(L3Dobject *l3d_obj)
{
    int ship_handle = NO_HANDLE;
    unsigned int handle = RS_l3dFindByClass(L3D_CLASS_IMPERIAL_LANDING_SHIP, 0);

    while (handle != 0xffff) {
        const L3DlandingShip *l3d_ship = (const L3DlandingShip *)RS_l3dFromHandle(handle);
        if (l3d_ship) {
            for (int i = 0; i < 4; i++) {
                if (RS_l3dFromHandle(l3d_ship->cargo[i]) == l3d_obj) {
                    RS_l3dAddObjectHandles(&ship_handle, 1, handle, 0);
                    break;
                }
            }
            if (ship_handle != NO_HANDLE)
                break;
        }
        handle = RS_l3dFindByClass(L3D_CLASS_IMPERIAL_LANDING_SHIP, handle);
    }
    return ship_handle;
}

// Moves the two doors of the landing ship on while they open. A door above 10 waits first, until the time above 10 is over, and is shut then.
void RS_landingShipOpenDoors(OBJimperialLandingShipAI *ship)
{
    if (ship->doors[0] < 1.0f) {
        ship->doors[0] += frame_seconds * 0.5f;
        if (ship->doors[0] > 1.0f)
            ship->doors[0] = 1.0f;
        RS_simaSetPart(*ship, 2, ship->doors[0]);
    } else if (ship->doors[0] > 10.0f) {
        ship->doors[0] -= frame_seconds;
        if (ship->doors[0] <= 10.0f)
            ship->doors[0] = 0.0f;
    }

    if (ship->doors[1] < 1.0f) {
        ship->doors[1] += frame_seconds * 0.5f;
        if (ship->doors[1] > 1.0f)
            ship->doors[1] = 1.0f;
        RS_simaSetPart(*ship, 3, ship->doors[1]);
    } else if (ship->doors[1] > 10.0f) {
        ship->doors[1] -= frame_seconds;
        if (ship->doors[1] <= 10.0f)
            ship->doors[1] = 0.0f;
    }
}

OBJimperialLandingShip *OBJimperialLandingShip::RS_create(int type)
{
    return new OBJimperialLandingShip(type);
}

void OBJimperialLandingShip::RS_delete()
{
    RS_free();
    delete this;
}

// Whether a place is inside the landing ship or on one of its two ramps; only its distance to the front or back counts.
int OBJimperialLandingShip::RS_isInside(float x, float z)
{
    Matrix34 inverse;
    Matrix34 matrix;
    Vec3 place;
    Vec3 local; // seen from the ship

    Mtx43ToMtxScaled(&transform, matrix);
    RS_mtxInverse(inverse, matrix);
    place.u.values[0] = x;
    place.u.values[1] = 0.0f;
    place.u.values[2] = z;
    PSMTXMultVec(&local, inverse, &place);
    if (local.u.values[2] > 128.0f || local.u.values[2] < -83.0f)
        return 0;
    return 1;
}

void OBJimperialLandingShip::RS_free()
{
    RS_setSoundOn(0);
    OBJcraft::RS_free();
}

extern "C" {

int RS_implandingshipDestroyed(OBJimperialLandingShip *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_implandingshipXplo");
    RS_eventPlayFromHitAtObject(object, message, "imperial_landing_ship_xplo");
    return 1;
}

void RS_imperialLandingShipSetEngineEffect(OBJimperialLandingShip *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "imperial_landing_ship_engine");
    else
        RS_eventTurnOffAtObject(*object, "imperial_landing_ship_engine");
}

}

const EngineGlows *OBJimperialLandingShip::RS_getEngineGlows()
{
    return &landing_ship_engine_glows;
}

OBJimperialLandingShipAI *OBJimperialLandingShipAI::RS_create(int type)
{
    return new OBJimperialLandingShipAI(type);
}

// Whether the landing ship is ready for troops: it has landed, and both of its doors are open.
int OBJimperialLandingShipAI::RS_isDoorOpen()
{
    if (landing_state == LANDING_SHIP_LANDED && doors[0] == 1.0f && doors[1] == 1.0f)
        return 1;
    return 0;
}

// A script lets the landing ship take an object along: the object leaves its path and comes to the ship.
void OBJimperialLandingShipAI::RS_pickUpObject(int target, int)
{
    WObject *object = RS_handleResolve(target);
    if (!object)
        return;

    AIMOVE *move = dynamic_cast<AIMOVE *>(object);
    if (!move->free_roaming)
        RS_aiMoveWake(move, 1);
    else
        move->control = 1;
    if (move->free_roaming) {
        move->free_roaming->RS_startDoingNothing(this->WObject::handle);
        move->free_roaming->flags |= ROAMING_KEEPS_AXES;
        pickup_state = PICKUP_COMES_BEHIND;
        pickup_handle = move->object->WObject::handle;
        pickup_time = 0.0f;
    }
}

// The landing ship lets go of the object that it carries: that flies on its own again a little later.
void OBJimperialLandingShipAI::RS_releaseCargo(AIMOVE *cargo)
{
    pickup_state = PICKUP_RELEASED;
    cargo->control = 5;
}

// Whether ion weapons can switch a landing ship off: not while its control is 4 or 5.
int OBJimperialLandingShipAI::RS_canBeIonDisabled()
{
    switch (control) {
    case 4:
        return 0;
    case 5:
        return 0;
    default:
        return 1;
    }
}

AIMOVE *OBJimperialLandingShipAI::RS_getMove()
{
    return this;
}

// Moves one part of the landing ship's model: value goes from 0 up to way_speed.
void RS_landingShipSetFlightPart(OBJimperialLandingShipAI *ship, float value)
{
    float position = ship->way_speed != 0.0f ? value / ship->way_speed : 0.0f;
    if (position < 0.0f)
        position = 0.0f;
    else if (position > 1.0f)
        position = 1.0f;
    RS_simaSetPart(*ship, 0, position);
}

AIfire *OBJimperialLandingShipAI::RS_getMainWeapon()
{
    return &weapon;
}

float OBJimperialLandingShipAI::RS_getHitSpin()
{
    return 0.0f;
}

int OBJimperialLandingShipAI::RS_getRoamingFlags()
{
    return ROAMING_NO_SWAY+ROAMING_TURNS_BY_SPEED+ROAMING_NO_TUMBLE;
}

// On a line it heads for the place that it reaches in this many seconds.
float OBJimperialLandingShipAI::RS_getLineLookAhead()
{
    return 5.0f;
}

// How fast it can lean to the side when it roams, in radians per frame.
float OBJimperialLandingShipAI::RS_getLeanSpeed()
{
    return 0.002f;
}

// Removes the sparks of an ion weapon from the landing ship.
void OBJimperialLandingShipAI::RS_userEvent(unsigned int, int, float)
{
    if (sparks_handle != NO_HANDLE)
        RS_objectRemoveByHandle(sparks_handle);
}

// An ion weapon has switched the landing ship off: it gets sparks and a sound, unless the version of all ships does that.
int OBJimperialLandingShipAI::RS_ionDisabled(Message *message)
{
    if (!OBJcraft::RS_ionDisabled(message)) {
        sparks_handle = RS_ionSparksAdd(WObject::handle, 0, 1);
        RS_eventTurnOnAtObject(*this, "ion_disabled");
    }
    return 1;
}

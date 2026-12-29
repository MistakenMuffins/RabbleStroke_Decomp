// The classes OBJdoor, OBJdoorAI, DOORspecfic, DOORds1Standard, DOORds1Cell and more.

class type_info;
#pragma implementation "OBJdoor"
#pragma implementation "OBJdoorAI"
#pragma implementation "DOORspecfic"
#pragma implementation "DOORds1Standard"
#pragma implementation "DOORds1Cell"
#pragma implementation "DOORds1Elevator"
#pragma implementation "DOORyavinAudienceChamber"
#pragma implementation "DOORfondorStation"
#pragma implementation "DOORyavinAudienceChamber2"
#pragma implementation "DOORtatooineHomestead"
#pragma implementation "DOORtatooineHomestead2"
#pragma implementation "DOORendorInterior"
#pragma implementation "DOORswitchZone"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "objects/door.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

#define DOOR_KIND(NAME, CLASS, NUMBER) \
    if (RS_stringCompareNoCase(NAME, model_name) == 0) { \
        if (action == 0) { \
            result->specific = new CLASS(door); \
            return 1; \
        } \
        if (action == 1) { \
            result->unk_4 = NUMBER; \
            return 1; \
        } \
    }

extern const NodeNames door_parts;

// Where players can open or close each kind of door that has a switch.
const DoorBox ds1_door_switch_box = {VEC3(0.0f, 1.5f, 0.7f), VEC3(0.8f, 2.0f, 0.2f)}; // center and half_size

const DoorBox cell_door_switch_box = {VEC3(0.0f, 1.5f, 0.3f), VEC3(2.0f, 2.0f, 1.5f)};
const DoorBox yavin_door_switch_box = {VEC3(0.0f, 1.5f, 0.8f), VEC3(2.0f, 2.0f, 0.3f)};
const DoorBox homestead_door_switch_box = {VEC3(0.0f, 1.5f, 0.8f), VEC3(2.0f, 2.0f, 0.3f)};

// Makes the special part of a door, by the name of its model.
int RS_doorMakeSpecific(const char *model_name, int action, OBJdoor *door, DoorKindResult *result)
{
    DOOR_KIND("grndDeathStarDoor02", DOORds1Standard, 1)
    DOOR_KIND("grndDeathstarCellblockDoor", DOORds1Cell, 1)
    DOOR_KIND("grndDeathStarDoorElev", DOORds1Elevator, 0)
    DOOR_KIND("grndYavinAudChamEntranceDoor", DOORyavinAudienceChamber, 0)
    DOOR_KIND("grndYavinAudChamStageDoor", DOORyavinAudienceChamber2, 0)
    DOOR_KIND("fltFondorStationDoor", DOORfondorStation, 1)
    DOOR_KIND("grndHomesteadDoor01", DOORtatooineHomestead, 0)
    DOOR_KIND("grndHomesteadIglooDoor01", DOORtatooineHomestead2, 0)
    DOOR_KIND("grndendorinteriordoor01", DOORendorInterior, 1)
    if (action == 0) {
        result->specific = new DOORspecfic(door);
        return 1;
    }
    if (action == 1) {
        result->unk_4 = 1;
        return 1;
    }
    return 0;
}

// Opens or closes a door a bit more, for one frame.
void OBJdoor::RS_update()
{
    if (specific) {
        switch (state) {
        case DOOR_CLOSED:
            break;
        case DOOR_OPENING:
            openness += frame_seconds * opening_speed;
            if (openness >= 1.0f) {
                openness = 1.0f;
                state = DOOR_OPEN;
                specific->RS_playMoving(0);
            }
            break;
        case DOOR_OPEN:
            break;
        case DOOR_CLOSING:
            openness -= frame_seconds * closing_speed;
            if (openness <= 0.0f) {
                state = DOOR_CLOSED;
                openness = 0.0f;
                RS_portalSetClosed(portal, 1);
                if (specific)
                    specific->RS_playMoving(0);
            }
            break;
        }
        specific->RS_setOpenness(openness);
        specific->RS_update(frame_seconds);
        RS_simaUpdateModel(*this);
    }
}

// Finds the opening between two rooms that a door is in and puts it there. Returns 0 if there is none.
int RS_doorPutInPortal(OBJdoor *door, int keeps_angle, float distance)
{
    Portals *portals = current_portals;
    if (portals) {
        Transform *transform = &door->transform;
        door->portal = RS_portalsFindNearest(portals, &door->transform.position);
        if (door->portal) {
            Vec3 center;
            Vec3 down;
            Vec3 old_position;
            Matrix34 matrix;
            GroundHit hit;
            RS_portalGetCenter(&center, portals, door->portal);
            RS_portalGetMatrix(matrix, portals, door->portal);
            door->flags |= TRANSFORM_CHANGED;
            old_position = door->transform.position;
            RS_transformFromMtx(transform, matrix);
            if (!keeps_angle && door->transform.rotation[1].RS_dot(y_vector) < 0.9f) {
                door->transform.rotation[1] = y_vector;
                RS_transformStraightenAround(transform, 1);
            }
            down.RS_setScaled(transform->rotation[1], -1.0f);
            if (RS_collideSweepRef(center, down, distance, 0.1f, RAY_TILES, &hit, 0, 0, 0, 0))
                transform->position = hit.position;
            else
                transform->position = old_position;
            return 1;
        }
    }
    return 0;
}

inline bool RS_isClosing(const OBJdoor *door) { return door->state == DOOR_CLOSING; }

// Whether it is open, or opening.
inline int RS_isOpen(const OBJdoor *door)
{
    int is_open = 0;
    if (door->openness != 0.0f)
        is_open = !RS_isClosing(door);
    return is_open;
}

inline void RS_setOpen(L3Ddoor *l3d_door, int is_open) { l3d_door->is_open = is_open; }

inline void RS_setLocked(L3Ddoor *l3d_door, int is_locked)
{
    int value = 0;
    if (is_locked)
        value = 1;
    l3d_door->is_locked = value;
}

// Removes a door of a level: its level data keeps whether it is open and locked.
void OBJdoorAI::RS_delete()
{
    if (this->l3d_door) {
        RS_setOpen(this->l3d_door, RS_isOpen(this));
        L3Ddoor *l3d_door = this->l3d_door;
        RS_setLocked(l3d_door, RS_doorIsLocked(this));
        RS_l3dRemoveObject(this->l3d_door, handle);
        if (this->l3d_door->number >> 15)
            RS_l3dOnObjectRemoved(this->l3d_door);
    }
    RS_doorRelease(this);
    delete this;
}

// Opens a door of a level and runs its script. Returns 0 if it is locked.
int OBJdoorAI::RS_open()
{
    if (!RS_doorOpen(this))
        return 0;
    if (l3d_door) {
        if (l3d_door->open_script)
            RS_scriptRun(l3d_door->RS_getAddress(l3d_door->open_script), 1, l3d_door, l3d_door);
        open_time = l3d_door->open_time;
    }
    return 1;
}

// Closes a door of a level and runs its script. Returns 0 if it is locked.
int OBJdoorAI::RS_close()
{
    if (!RS_doorClose(this))
        return 0;
    if (l3d_door && l3d_door->close_script)
        RS_scriptRun(l3d_door->RS_getAddress(l3d_door->close_script), 1, l3d_door, l3d_door);
    return 1;
}

// Switches on the hint to open or close a door for the players who stand in a box next to it.
void RS_doorSwitchInit(DOORswitchZone &door_switch, const DoorBox *box, int has_two_sides)
{
    Vec3 center;
    Mtx43ToMtxScaled(&door_switch.switch_door->transform, door_switch.to_box[0]);
    PSMTXMultVec(&center, door_switch.to_box[0], &box->center);
    door_switch.to_box[0][0][3] = center.u.values[0];
    door_switch.to_box[0][1][3] = center.u.values[1];
    door_switch.to_box[0][2][3] = center.u.values[2];
    RS_mtxInverse(door_switch.to_box[0], door_switch.to_box[0]);
    if (has_two_sides) {
        Matrix34 turn;
        Mtx43ToMtxScaled(&door_switch.switch_door->transform, door_switch.to_box[1]);
        RS_mtxFromRotY(turn, 180.0f);
        PSMTXConcat(door_switch.to_box[1], door_switch.to_box[1], turn);
        PSMTXMultVec(&center, door_switch.to_box[1], &box->center);
        door_switch.to_box[1][0][3] = center.u.values[0];
        door_switch.to_box[1][1][3] = center.u.values[1];
        door_switch.to_box[1][2][3] = center.u.values[2];
        RS_mtxInverse(door_switch.to_box[1], door_switch.to_box[1]);
    }
    door_switch.box = *box;
    door_switch.is_on = 1;
    door_switch.has_two_sides = has_two_sides;
    OBJdoorAI *door = dynamic_cast<OBJdoorAI *>(door_switch.switch_door);
    if (door && door->l3d_door && door->l3d_door->has_no_switch)
        door_switch.is_on = 0;
}

// Looks which players stand next to a door and shows them the hint that they can open or close it.
void RS_doorSwitchUpdate(DOORswitchZone &door_switch)
{
    if (!door_switch.is_on)
        return;
    PLAYER *player = player_manager->RS_getPlayer(0);
    for (int i = 0; player; player = player_manager->RS_getPlayer(i)) {
        if (!RS_playerStateGet(&player->player_state) && (door_switch.RS_isNear(i)
            || RS_vec3DistanceSquared(&player->RS_getTransform()->position, &door_switch.switch_door->transform.position) <= 25.0f)) {
        float margin;
        if (!door_switch.RS_isNear(i))
            margin = 0.0f;
        else
            margin = 0.05f; // so that the hint doesn't flicker
        int side = door_switch.has_two_sides ? 1 : 0;
        int is_inside = 0;
        for (; side >= 0; side--) {
            Vec3 place;
            PSMTXMultVec(&place, door_switch.to_box[side], &player->RS_getTransform()->position);
            if (RS_abs(place.u.values[0]) < door_switch.box.half_size.u.values[0] + margin
                && RS_abs(place.u.values[1]) < door_switch.box.half_size.u.values[1] + margin
                && RS_abs(place.u.values[2]) < door_switch.box.half_size.u.values[2] + margin)
                is_inside = 1;
        }
        if (is_inside && !RS_doorIsLocked(door_switch.switch_door)) {
            if (!(door_switch.RS_isNear(i))) {
                door_switch.players_near |= 1 << i;
                RS_hintsShowDoor(&hints_switch, i, door_switch.switch_door->handle);
            }
        } else if (door_switch.RS_isNear(i)) {
            door_switch.players_near &= ~(1 << i);
            RS_hintsHideDoor(&hints_switch, i, door_switch.switch_door->handle);
        }
        }
        i++;
        if (i > 1)
            break;
    }
}

// Sets up a door of a cell on the Death Star: it stands upright and turns towards the middle of the opening.
void DOORds1Cell::RS_init()
{
    RS_doorPutInPortal(this->door, 1, 20.0f);
    OBJdoor *door = this->door;
    door->flags |= TRANSFORM_CHANGED;
    door->transform.rotation[1] = y_vector;
    RS_transformStraightenAround(&door->transform, 1);
    if (this->door->portal) {
        Vec3 way;
        RS_portalGetCenter(&way, current_portals, this->door->portal);
        way.RS_setDifference(way, door->transform.position);
        RS_vec3RemoveAxis(&way, &way, &door->transform.rotation[1]);
        RS_vec3Normalize(&way);
        RS_transformTurnToDirection(&door->transform, &way, 6.2831855f);
    }
    RS_doorSwitchInit(*this, &cell_door_switch_box, 1);
}

const NodeNames *DOORspecfic::RS_getParts()
{
    return &door_parts;
}

// Puts a door into the opening between two rooms.
void DOORspecfic::RS_init()
{
    RS_doorPutInPortal(door, 0, 20.0f);
}

void DOORspecfic::RS_update(float)
{
}

int DOORspecfic::RS_handleMessage(Message *)
{
    return -1;
}

void DOORds1Elevator::RS_init()
{
}

void DOORyavinAudienceChamber2::RS_init()
{
}

void DOORtatooineHomestead2::RS_init()
{
}

OBJdoor *OBJdoor::RS_create(int type)
{
    return new OBJdoor(type);
}

void OBJdoor::RS_delete()
{
    RS_free();
    delete this;
}

// Removes what a door has: its sound, its special part and its model.
void OBJdoor::RS_free()
{
    RS_doorRelease(this);
}

// A door gets a message.
int OBJdoor::RS_handleMessage(Message *message)
{
    if (specific)
        specific->RS_handleMessage(message);
    return R3Object::RS_handleMessage(message);
}

void OBJdoor::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_doorHit");
}

extern "C" {

int RS_doorDestroyed(OBJdoor *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_doorXplo");
    RS_eventPlayFromHitAtObject(object, message, "door_xplo");
    return 1;
}

}

// An event of a cutscene for a door: opens or closes it.
int OBJdoor::RS_csSendEvent(const CSEventMessage *event, int *is_done)
{
    if (event->type == CUTEVENT_TYPE_controlDoor) {
        const int *is_open = (const int *)event->values;
        if (!is_open) {
            *is_done = 0;
            return 4;
        }
        if (*is_open == 0)
            RS_close();
        else
            RS_open();
        *is_done = 1;
        return 3;
    }
    return CSObjServices::RS_csSendEvent(event, is_done);
}

// Opens a door. Returns 0 if it is locked.
int OBJdoor::RS_open()
{
    return RS_doorOpen(this);
}

// Closes a door. Returns 0 if it is locked.
int OBJdoor::RS_close()
{
    return RS_doorClose(this);
}

// Locks or unlocks a door.
int RS_doorSetLocked(OBJdoor *door, int is_locked)
{
    door->is_locked = is_locked;
    return 1;
}

OBJdoorAI *OBJdoorAI::RS_create(int type)
{
    return new OBJdoorAI(type);
}

// Sets a door of a level up.
void OBJdoorAI::RS_initFromLevel(L3Ddoor *l3d_door)
{
    this->l3d_door = l3d_door;
    flags |= TRANSFORM_CHANGED;
    open_time = l3d_door->open_time;
    RS_l3dGetTransform(&transform, l3d_door);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    OBJdoor::RS_initDoor(this->l3d_door->model_name, this->l3d_door->is_open ? 1 : 0);
    if (this->l3d_door->is_locked)
        is_locked = 1;
    opening_speed *= this->l3d_door->opening_speed;
    closing_speed *= this->l3d_door->closing_speed;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_applyTransform();
}

// Sets a door up. The name of the model decides which kind it is.
void OBJdoor::RS_initDoor(const char *model_name, int is_open)
{
    specific = 0;
    portal = 0;
    DoorKindResult result;
    RS_doorMakeSpecific(model_name, 0, this, &result);
    specific = result.specific;
    specific->RS_init();
    node_names = specific->RS_getParts();
    RS_objectSetModelByName(this, model_name, 0, 0);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DOORS);
    if (is_open) {
        openness = 1.0f;
        state = DOOR_OPEN;
    } else {
        openness = 0.0f;
        state = DOOR_CLOSED;
        RS_portalSetClosed(portal, 1);
    }
    is_locked = 0;
    closing_speed = opening_speed = 2.0f;
    specific->RS_setOpenness(openness);
    RS_simaUpdateModel(*this);
}

// Moves a door of a level for one frame. One that is open closes by itself after a while, unless a player stands in it.
void OBJdoorAI::RS_update()
{
    OBJdoor::RS_update();
    if (openness == 1.0f && open_time > 0.0f) {
        open_time -= frame_seconds;
        if (open_time <= 0.0f) {
            if (RS_doorFindPlayerInside(this) < 0)
                RS_close();
            else
                open_time = 0.1f;
        }
    }
}

// Looks for a player who stands in a door. Returns his number, or -1.
int RS_doorFindPlayerInside(OBJdoor *door)
{
    const Sphere *sphere = door->RS_getSphere();
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        const Sphere *player_sphere = player_manager->RS_getPlayer(i)->RS_getObject()->RS_getSphere();
        float distance = player_sphere->radius + sphere->radius;
        if (RS_vec3Distance(&player_sphere->center, &sphere->center) < distance)
            return i;
    }
    return -1;
}

// Whether a door that has no object now is closed.
int RS_l3dDoorIsClosed(L3Ddoor *l3d_door)
{
    return !l3d_door->is_open;
}

// Whether a door that has no object now is locked.
int RS_l3dDoorIsLocked(L3Ddoor *l3d_door)
{
    return l3d_door->is_locked ? 1 : 0;
}

inline int RS_isLocked(const L3Ddoor *l3d_door) { return l3d_door->is_locked ? 1 : 0; }

// Opens a door that has no object now: its object will be made open. Returns 0 if it is locked.
int RS_l3dDoorOpen(L3Ddoor *l3d_door)
{
    int result;
    if (RS_isLocked(l3d_door)) {
        result = 0;
    } else {
        l3d_door->is_open = 1;
        result = 1;
    }
    return result;
}

// Closes a door that has no object now. Returns 0 if it is locked.
int RS_l3dDoorClose(L3Ddoor *l3d_door)
{
    int result;
    if (RS_isLocked(l3d_door)) {
        result = 0;
    } else {
        l3d_door->is_open = 0;
        result = 1;
    }
    return result;
}

// Locks or unlocks a door that has no object now.
int RS_l3dDoorSetLocked(L3Ddoor *l3d_door, int is_locked)
{
    if (is_locked)
        l3d_door->is_locked = 1;
    else
        l3d_door->is_locked = 0;
    return 0;
}

// Moves the parts of a door.
int DOORspecfic::RS_setOpenness(float openness)
{
    this->openness = openness;
    RS_simaSetPart(*door, 0, openness);
    return 1;
}

// Constructor.
DOORswitchZone::DOORswitchZone(OBJdoor *new_door)
{
    switch_door = new_door;
    has_two_sides = 0;
    is_on = 0;
}

void DOORspecfic::RS_playMoving(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*door, "door_moving");
    else
        RS_eventTurnOffAtObject(*door, "door_moving");
}

void DOORspecfic::RS_playLocked()
{
    RS_eventPlayAtPlace(&door->transform, "door_locked");
}

// Sets up a door of the Death Star.
void DOORds1Standard::RS_init()
{
    RS_doorPutInPortal(door, 0, 20.0f);
    RS_doorSwitchInit(*this, &ds1_door_switch_box, 1);
}

void DOORds1Standard::RS_update(float)
{
    RS_doorSwitchUpdate(*this);
}

void DOORds1Standard::RS_playMoving(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*door, "door_ds1std_moving");
    else
        RS_eventTurnOffAtObject(*door, "door_ds1std_moving");
}

void DOORds1Standard::RS_playLocked()
{
    RS_eventPlayAtPlace(&door->transform, "door_locked");
}

void DOORds1Cell::RS_update(float)
{
    RS_doorSwitchUpdate(*this);
}

void DOORds1Cell::RS_playMoving(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*door, "door_prison_moving");
    else
        RS_eventTurnOffAtObject(*door, "door_prison_moving");
}

void DOORds1Cell::RS_playLocked()
{
    RS_eventPlayAtPlace(&door->transform, "door_locked");
}

// Sets the switch of a door up.
void DOORyavinAudienceChamber::RS_init()
{
    RS_doorSwitchInit(*this, &yavin_door_switch_box, 1);
}

void DOORyavinAudienceChamber::RS_update(float)
{
    RS_doorSwitchUpdate(*this);
}

void DOORyavinAudienceChamber::RS_playMoving(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*door, "door_yavinaudience_moving");
    else
        RS_eventTurnOffAtObject(*door, "door_yavinaudience_moving");
}

void DOORyavinAudienceChamber::RS_playLocked()
{
    RS_eventPlayAtPlace(&door->transform, "door_locked");
}

void DOORds1Elevator::RS_playMoving(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*door, "door_ds1lift_moving");
    else
        RS_eventTurnOffAtObject(*door, "door_ds1lift_moving");
}

void DOORds1Elevator::RS_playLocked()
{
    RS_eventPlayAtPlace(&door->transform, "door_locked");
}

// Sets up a door of the station at Fondor.
void DOORfondorStation::RS_init()
{
    RS_doorPutInPortal(door, 0, 200.0f);
    door->portal = 0;
    ion_time_left = 0.0f;
    ion_sparks_handle = -1;
}

// Closes a door of the station at Fondor when the effect of the ion weapon is over.
void DOORfondorStation::RS_update(float seconds)
{
    if (ion_time_left > 0.0f) {
        ion_time_left -= seconds;
        if (ion_time_left <= 0.0f) {
            ion_time_left = 0.0f;
            door->RS_close();
            RS_eventTurnOffAtObject(*door, "ion_disabled");
            RS_objectRemoveByHandle(ion_sparks_handle);
            ion_sparks_handle = -1;
        }
    }
}

// A door of the station at Fondor gets a message: a hit of an ion weapon opens it for ten seconds.
int DOORfondorStation::RS_handleMessage(Message *message_base)
{
    const Message *message = static_cast<const Message *>(message_base);

    if (message->type == MESSAGE_ION_HIT && door->openness != 1.0f) {
        if (ion_time_left == 0.0f) {
            ion_sparks_handle = RS_ionSparksAdd(door->handle, 0, 0);
            RS_eventTurnOnAtObject(*door, "ion_disabled");
            door->RS_open();
        }
        ion_time_left = 10.0f;
    }
    return -1;
}

// Sets the switch of a door up.
void DOORtatooineHomestead::RS_init()
{
    RS_doorSwitchInit(*this, &homestead_door_switch_box, 1);
}

void DOORtatooineHomestead::RS_update(float)
{
    RS_doorSwitchUpdate(*this);
}

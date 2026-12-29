// The classes HangarCraft, OBJhangarCraftPlaceholder, OBJhangarCraft, OBJaWingHangar, OBJbWingHangar and more.

class type_info;
#pragma implementation "HangarCraft"
#pragma implementation "OBJhangarCraftPlaceholder"
#pragma implementation "OBJhangarCraft"
#pragma implementation "OBJaWingHangar"
#pragma implementation "OBJbWingHangar"
#pragma implementation "OBJxWingHangar"
#pragma implementation "OBJyWingHangar"
#pragma implementation "OBJsnowSpeederHangar"
#pragma implementation "OBJmilleniumFalconHangar"
#pragma implementation "OBJtieFighterHangar"
#pragma implementation "OBJtieVaderHangar"
#pragma implementation "OBJtieBomberHangar"
#pragma implementation "OBJtieHunterHangar"
#pragma implementation "OBJjsfHangar"
#pragma implementation "OBJcloudCarHangar"
#pragma implementation "OBJNSFHangar"
#pragma implementation "OBJSlave1Hangar"
#pragma implementation "OBJImperialShuttleHangar"
#pragma implementation "OBJrudisCarHangar"
#pragma implementation "OBJcockpitPilot"

#include "ai/homing.h"
#include "characters/character.h"
#include "globals.h"
#include "levels/hangar.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "vehicles/hangar_craft.h"

extern "C" {

// Whether the ship of a place in the hangar is there. It is not when the players have the ship of its other place, which is there instead.
int RS_hangarCraftIsThere(const L3DhangarCraft *l3d_craft, int is_other_ok)
{
    if (l3d_craft->is_always_there)
        return 1;
    if (is_other_ok) {
        if (RS_hangarCraftIsThere(l3d_craft, 0))
            return 1;

        L3DhangarCraft *other = (L3DhangarCraft *)RS_l3dFromHandle(l3d_craft->other_handle);
        if (other)
            return RS_hangarCraftIsThere(other, 0);
        return 0;
    }

    L3DhangarCraft *other = (L3DhangarCraft *)RS_l3dFromHandle(l3d_craft->other_handle);
    if (other && RS_hangarIsCraftShown(RS_hangarCraftGetPlayerType(other)))
        return 0;
    return RS_hangarIsCraftShown(RS_hangarCraftGetPlayerType(l3d_craft));
}

// Whether the ship that is at a place in the hangar can be flown.
int RS_hangarCraftIsFlyable(const L3DhangarCraft *l3d_craft, int is_other_ok)
{
    if (!RS_hangarCraftIsThere(l3d_craft, is_other_ok))
        return 0;
    if (is_other_ok) {
        L3DhangarCraft *other = (L3DhangarCraft *)RS_l3dFromHandle(l3d_craft->other_handle);
        if (other && RS_hangarCraftIsThere(other, 0)) {
            if (other->is_not_flyable)
                return 0;
            return RS_hangarIsCraftUnlocked(RS_hangarCraftGetPlayerType(other));
        }
    }
    if (l3d_craft->is_not_flyable)
        return 0;
    return RS_hangarIsCraftUnlocked(RS_hangarCraftGetPlayerType(l3d_craft));
}

// Lets a ship in the hangar sway in its place, each one differently.
void RS_hangarCraftStartSwaying(HangarCraft &hangar, int is_chosen)
{
    hangar.is_swaying = 1;
    if (!is_chosen) {
        hangar.start_transform = hangar.object->transform;
        hangar.phase.height = RS_randFloatAroundZero(1.0f);
        hangar.phase.roll = RS_randFloatAroundZero(1.0f);
        hangar.phase.pitch = RS_randFloatAroundZero(1.0f);
        hangar.phase.yaw = RS_randFloatAroundZero(1.0f);
        hangar.speed.height = RS_randFloatMax(0.5f);
        hangar.speed.roll = RS_randFloatMax(0.5f);
        hangar.speed.pitch = RS_randFloatMax(0.5f);
        hangar.speed.yaw = RS_randFloatMax(0.5f);
        hangar.amount.height = RS_randFloatMax(0.07f) + 0.03f;
        hangar.amount.roll = RS_randFloatMax(1.8f);
        hangar.amount.pitch = RS_randFloatMax(1.5f);
        hangar.amount.yaw = RS_randFloatMax(0.3f);
    } else {
        if (hangar.l3d_obj->ship == HANGAR_RUDIS_CAR) {
            hangar.is_swaying = 0;
            return;
        }
        hangar.start_transform = hangar.object->transform;
        hangar.phase.yaw = hangar.phase.pitch = hangar.phase.roll = hangar.phase.height = 0.0f;
        hangar.speed.height = RS_randFloatMax(0.5f);
        hangar.speed.roll = RS_randFloatMax(0.5f);
        hangar.speed.pitch = RS_randFloatMax(0.5f);
        hangar.speed.yaw = RS_randFloatMax(0.5f);
        if (current_level && dynamic_cast<LEVEL_Hangar_Yavin *>(current_level))
            hangar.amount.height = 0.0f;
        else
            hangar.amount.height = RS_randFloatMax(0.5f) + 1.0f;
        hangar.amount.roll = RS_randFloatMax(10.0f);
        hangar.amount.pitch = RS_randFloatMax(0.5f);
        hangar.amount.yaw = RS_randFloatMax(5.0f);
    }
}

// Moves a ship in the hangar: it turns and goes up and down a little around its place.
void RS_hangarCraftUpdateSway(HangarCraft &hangar, float frame_time)
{
    if (!hangar.is_swaying)
        return;

    Transform &transform = hangar.object->RS_changeTransform();
    if (!hangar.l3d_obj->is_still) {
        while ((hangar.phase.height += hangar.speed.height * frame_time) > 1.0f)
            hangar.phase.height -= 2.0f;
        while ((hangar.phase.roll += hangar.speed.roll * frame_time) > 1.0f)
            hangar.phase.roll -= 2.0f;
        while ((hangar.phase.pitch += hangar.speed.pitch * frame_time) > 1.0f)
            hangar.phase.pitch -= 2.0f;
        while ((hangar.phase.yaw += hangar.speed.yaw * frame_time) > 1.0f)
            hangar.phase.yaw -= 2.0f;

        Matrix34 matrix;
        Quaternion rotation;
        Vec3 sway;
        sway.RS_set(hangar.phase.roll * 3.1415927f, hangar.phase.yaw * 3.1415927f, hangar.phase.pitch * 3.1415927f);
        fn_8003D6A4(&sway);
        RS_mtxFromRotZ(matrix, sway.u.values[0] * hangar.amount.roll);
        RS_mtxRotY(matrix, sway.u.values[1] * hangar.amount.yaw);
        RS_mtxRotX(matrix, sway.u.values[2] * hangar.amount.pitch);
        RS_quatFromMtx(&rotation, matrix);
        transform = hangar.start_transform;
        RS_transformRotate(&transform, &rotation);
        transform.position.u.values[1] += sinf(hangar.phase.height * 3.1415927f) * hangar.amount.height;
    }
    hangar.object->RS_applyTransform();
}

// Puts a pilot into a ship in the hangar, or takes him away again.
void RS_hangarCraftShowPilot(HangarCraft *hangar, int is_visible)
{
    if (!is_visible) {
        if (hangar->object_handle != -1) {
            RS_objectRemoveByHandle(hangar->object_handle);
            hangar->object_handle = -1;
        }
        return;
    }

    OBJcraft *ship = dynamic_cast<OBJcraft *>(hangar->object);

    if (ship && ship->RS_getPilotCount()) {
        int priority = ship->priority;
        OBJcockpitPilot *pilot = new OBJcockpitPilot(priority);

        hangar->object_handle = pilot->handle;
        pilot->ship_handle = ship->handle;
        RS_objectSetModelByName(pilot, "PilotPlayerHangar", 0, 0);
        RS_objectAddType(pilot, GRP_DRAW_IN_TGT_COMP);
    }
}

// The craft of a player that a ship in the hangar stands for.
int RS_hangarShipGetPlayerType(unsigned int ship)
{
    switch (ship) {
    case HANGAR_X_WING:
        return PLAYER::PLAYER_TYPE_XWING;
    case HANGAR_Y_WING:
        return PLAYER::PLAYER_TYPE_YWING;
    case HANGAR_A_WING:
        return PLAYER::PLAYER_TYPE_AWING;
    case HANGAR_B_WING:
        return PLAYER::PLAYER_TYPE_BWING;
    case HANGAR_SNOW_SPEEDER:
        return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
    case HANGAR_MILLENIUM_FALCON:
        return PLAYER::PLAYER_TYPE_FALCON;
    case HANGAR_TIE_FIGHTER:
        return PLAYER::PLAYER_TYPE_TIE_FIGHTER;
    case HANGAR_TIE_VADER:
        return PLAYER::PLAYER_TYPE_TIE_VADER;
    case HANGAR_TIE_BOMBER:
        return PLAYER::PLAYER_TYPE_TIE_BOMBER;
    case HANGAR_TIE_HUNTER:
        return PLAYER::PLAYER_TYPE_TIE_HUNTER;
    case HANGAR_CLOUD_CAR:
        return PLAYER::PLAYER_TYPE_CLOUD_CAR;
    case HANGAR_NSF:
        return PLAYER::PLAYER_TYPE_NSF;
    case HANGAR_SLAVE_1:
        return PLAYER::PLAYER_TYPE_SLAVE;
    case HANGAR_RUDIS_CAR:
        return PLAYER::PLAYER_TYPE_RUDI;
    case HANGAR_UNK_14:
        return PLAYER::PLAYER_TYPE_SKY_HOPPER;
    case HANGAR_IMPERIAL_SHUTTLE:
        return PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE;
    case HANGAR_JSF:
        return PLAYER::PLAYER_TYPE_JSF;
    case HANGAR_UNK_17:
        return 51;
    case HANGAR_UNK_18:
        return 52;
    case HANGAR_UNK_19:
        return 53;
    default:
        return PLAYER::PLAYER_TYPE_COUNT;
    }
}

// The craft that stands at a place in the hangar, or the one that can be there instead.
int RS_hangarPlaceGetPlayerType(const L3DhangarPlace *place, int is_other)
{
    L3DhangarCraft *l3d_craft = (L3DhangarCraft *)RS_l3dFromHandle(place->craft_handle);

    if (l3d_craft) {
        if (!is_other)
            return RS_getHangarCraft(l3d_craft);

        L3DhangarCraft *other = (L3DhangarCraft *)RS_l3dFromHandle(l3d_craft->other_handle);
        if (other)
            return RS_getHangarCraft(other);
    }
    return PLAYER::PLAYER_TYPE_COUNT;
}

// Creates a ship that stands in the hangar.
R3Object *RS_hangarCraftCreate(int type, const L3DhangarCraft *l3d_craft)
{
    switch (l3d_craft->ship) {
    case HANGAR_X_WING:
        return OBJxWingHangar::RS_create(type);
    case HANGAR_Y_WING:
        return OBJyWingHangar::RS_create(type);
    case HANGAR_A_WING:
        return OBJaWingHangar::RS_create(type);
    case HANGAR_B_WING:
        return OBJbWingHangar::RS_create(type);
    case HANGAR_SNOW_SPEEDER:
        return OBJsnowSpeederHangar::RS_create(type);
    case HANGAR_MILLENIUM_FALCON:
        return OBJmilleniumFalconHangar::RS_create(type);
    case HANGAR_TIE_FIGHTER:
        return OBJtieFighterHangar::RS_create(type);
    case HANGAR_TIE_VADER:
        return new OBJtieVaderHangar(type);
    case HANGAR_TIE_BOMBER:
        return new OBJtieBomberHangar(type);
    case HANGAR_TIE_HUNTER:
        return new OBJtieHunterHangar(type);
    case HANGAR_CLOUD_CAR:
        return OBJcloudCarHangar::RS_create(type);
    case HANGAR_NSF:
        return OBJNSFHangar::RS_create(type);
    case HANGAR_SLAVE_1:
        return OBJSlave1Hangar::RS_create(type);
    case HANGAR_IMPERIAL_SHUTTLE:
        return OBJImperialShuttleHangar::RS_create(type);
    case HANGAR_JSF:
        return new OBJjsfHangar(type);
    case HANGAR_RUDIS_CAR:
        return new OBJrudisCarHangar(type);
    case HANGAR_UNK_14:
    case HANGAR_UNK_17:
    case HANGAR_UNK_18:
    default:
        return new OBJhangarCraftPlaceholder(type);
    }
}

void RS_hangarCraftInit(R3Object *object, L3DhangarCraft *l3d_craft)
{
    switch (l3d_craft->ship) {
    case HANGAR_X_WING:
        ((OBJxWingHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_Y_WING:
        ((OBJyWingHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_A_WING:
        ((OBJaWingHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_B_WING:
        ((OBJbWingHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_SNOW_SPEEDER:
        ((OBJsnowSpeederHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_MILLENIUM_FALCON:
        ((OBJmilleniumFalconHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_TIE_FIGHTER:
        ((OBJtieFighterHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_TIE_VADER:
        ((OBJtieVaderHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_TIE_BOMBER:
        ((OBJtieBomberHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_TIE_HUNTER:
        ((OBJtieHunterHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_CLOUD_CAR:
        ((OBJcloudCarHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_NSF:
        ((OBJNSFHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_SLAVE_1:
        ((OBJSlave1Hangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_IMPERIAL_SHUTTLE:
        ((OBJImperialShuttleHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_JSF:
        ((OBJjsfHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_RUDIS_CAR:
        ((OBJrudisCarHangar *)object)->RS_initFromLevel(l3d_craft);
        break;
    case HANGAR_UNK_14:
    case HANGAR_UNK_17:
    case HANGAR_UNK_18:
    default:
        ((OBJhangarCraftPlaceholder *)object)->RS_init(l3d_craft);
        break;
    }
}

}

// What is the same for all ships in the hangar when they are set up: the place, the model, the shadow and that it sways. The ship goes
// away again when the players don't have it.
void RS_hangarCraftInitShared(HangarCraft &hangar, OBJcraft *craft, L3DhangarCraft *l3d_craft)
{
    RS_l3dGetTransform(&craft->RS_changeTransform(), l3d_craft);
    craft->RS_applyTransform();

    L3Dcommon *common = l3d_craft->RS_getCommon();
    if (common) {
        RS_objectAddType(craft, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml)
            RS_objectSetModelByName(craft, common->vrml, 0, 0);
    }
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
    RS_objectAddType(craft, GRP_HANGAR_CRAFT);
    RS_objectAddType(craft, GRP_HARMLESS);
    RS_objectAddType(craft, GRP_CAM_COLLIDES);
    RS_objectClearDrawFlags(craft, SHADOW_NEARER, 0);
    RS_objectAddDrawFlags(craft, SHADOW_ON | SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND | SHADOW_ON_OBJECTS, 0);
    hangar.object = craft;
    hangar.l3d_obj = l3d_craft;
    if (!RS_isShipThere(l3d_craft)) {
        RS_objectRemove(craft);
    } else {
        RS_hangarCraftStartSwaying(hangar, 0);
        hangar.RS_setEnginesOn(0);
    }
}

void OBJhangarCraftPlaceholder::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

OBJhangarCraft::~OBJhangarCraft()
{
}

const char *OBJaWingHangar::RS_getEngineNodeName()
{
    return "awing_engine";
}

void OBJaWingHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

const char *OBJbWingHangar::RS_getEngineNodeName()
{
    return "bwing_engine";
}

OBJbWingHangar::OBJbWingHangar(int type) : OBJbWing(type)
{
}

void OBJbWingHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

const char *OBJxWingHangar::RS_getEngineNodeName()
{
    return "xwing_engine";
}

void OBJxWingHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

const char *OBJyWingHangar::RS_getEngineNodeName()
{
    return "ywing_engine";
}

void OBJyWingHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJsnowSpeederHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

const char *OBJmilleniumFalconHangar::RS_getEngineNodeName()
{
    return "millennium_falcon_engine";
}

void OBJmilleniumFalconHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJtieFighterHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJtieVaderHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

OBJtieBomberHangar::OBJtieBomberHangar(int type) : OBJtieBomber(type)
{
}

void OBJtieBomberHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

OBJtieHunterHangar::OBJtieHunterHangar(int type) : OBJtieHunter(type)
{
}

void OBJtieHunterHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJjsfHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJcloudCarHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJNSFHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

const char *OBJSlave1Hangar::RS_getEngineNodeName()
{
    return "slave1_engine";
}

void OBJSlave1Hangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

const char *OBJImperialShuttleHangar::RS_getEngineNodeName()
{
    return "imperialshuttle_engine";
}

void OBJImperialShuttleHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJrudisCarHangar::RS_applyTransform()
{
    RS_hangarCraftUpdatePilot(*this);
    R3Object::RS_applyTransform();
}

void OBJcockpitPilot::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}

// Updates a pilot who sits in the cockpit of a ship in the hangar: he moves with the ship.
void OBJcockpitPilot::RS_update()
{
    Transform &transform = RS_changeTransform();

    RS_craftGetPilotPlace((OBJcraft *)RS_handleToObject(ship_handle), &transform, 0);
    RS_modelInstanceForgetSphere(model_handle);
    RS_applyTransform();
}

HangarCraft::HangarCraft()
{
    l3d_obj = 0;
    object = 0;
    is_swaying = 0;
    object_handle = -1;
}

// Destructor of what all ships in the hangar have in common: removes the object that belongs to it and takes the ship off the list
// of those made from its level data.
HangarCraft::~HangarCraft()
{
    if (object_handle != -1)
        RS_objectRemoveByHandle(object_handle);
    if (l3d_obj)
        RS_l3dRemoveObject(l3d_obj, object->handle);
}

extern "C" {

// Before the objects of the hangar are made: when two ships share a place, the one that is not there gets the flag 4 in its level data.
int RS_hangarCraftPrepareLevelData(L3DhangarCraft *l3d_craft)
{
    L3DhangarCraft *other = (L3DhangarCraft *)RS_l3dFromHandle(l3d_craft->other_handle);

    if (other) {
        if (RS_hangarCraftIsThere(other, 0))
            l3d_craft->common.flags |= L3D_COMMON_NEVER_FAR;
        else
            other->common.flags |= L3D_COMMON_NEVER_FAR;
    }
    return 0;
}

}

// Updates the object that belongs to a ship in the hangar, if it still exists.
void RS_hangarCraftUpdatePilot(HangarCraft &hangar)
{
    hangar.RS_updatePilot();
}

// Stops a ship in the hangar from swaying and turns its engines on: a player takes it.
void RS_hangarCraftGetReady(HangarCraft *hangar)
{
    hangar->is_swaying = 0;
    hangar->RS_setEnginesOn(1);
}

// Turns the engines of a ship in the hangar on or off, if it has any.
void HangarCraft::RS_setEnginesOn(int is_on)
{
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(object);

    if (engine) {
        if (!is_on)
            engine->RS_setEngineState(0, 0.0f, 0.0f);
        else
            engine->RS_setEngineState(1, 0.0f, 0.0f);
    }
}

// The craft of a player that a place in the hangar is for.
int RS_hangarCraftGetPlayerType(const L3Dobject *l3d_obj)
{
    if (l3d_obj->object_class == L3D_CLASS_HANGAR_CRAFT)
        return RS_hangarShipGetPlayerType(((const L3DhangarCraft *)l3d_obj)->ship);
    return PLAYER::PLAYER_TYPE_COUNT;
}

// The ship in the hangar that was made from this level data, or 0.
HangarCraft *RS_hangarCraftFromLevelData(L3Dobject *l3d_craft)
{
    if (l3d_craft) {
        int handle = RS_recordObjectIterFirst(l3d_craft, 0);
        if (handle != NO_HANDLE) {
            R3Object *object = RS_handleToObject(handle);
            if (object)
                return dynamic_cast<HangarCraft *>(object);
        }
    }
    return 0;
}

void OBJhangarCraftPlaceholder::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// Sets up the empty place of a ship in the hangar. It goes away again when the players don't have the ship.
void OBJhangarCraftPlaceholder::RS_init(L3Dobject *l3d_obj)
{
    L3DhangarCraft *l3d_craft = static_cast<L3DhangarCraft *>(l3d_obj);

    RS_simpleObjectInit(this, l3d_craft);
    RS_objectAddType(this, GRP_HANGAR_CRAFT);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, DRAW_SINKS);
    RS_modelInstanceChangeFlags(model_handle, 0x20, 0);

    RS_setShip(l3d_craft, this);
    if (!RS_isShipThere(l3d_craft))
        RS_objectRemove(this);
    RS_hangarCraftStartSwaying(*this, 0);
}

// A ship's update (OBJaWingHangar::RS_update) without a ship.
void OBJhangarCraftPlaceholder::RS_update()
{
    HangarCraft &hangar = *this;
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJaWingHangar *OBJaWingHangar::RS_create(int type)
{
    return new OBJaWingHangar(type);
}

void OBJaWingHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJaWingHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJaWingHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJaWing::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJbWingHangar *OBJbWingHangar::RS_create(int type)
{
    return new OBJbWingHangar(type);
}

void OBJbWingHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

// The wings are closed in the hangar.
void OBJbWingHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
    RS_setWingsClosed();
}

void OBJbWingHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJbWing::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJxWingHangar *OBJxWingHangar::RS_create(int type)
{
    return new OBJxWingHangar(type);
}

void OBJxWingHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

// The wings are closed in the hangar.
void OBJxWingHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
    RS_setWingsClosed();
}

void OBJxWingHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJxWing::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJyWingHangar *OBJyWingHangar::RS_create(int type)
{
    return new OBJyWingHangar(type);
}

void OBJyWingHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJyWingHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJyWingHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJyWing::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJsnowSpeederHangar *OBJsnowSpeederHangar::RS_create(int type)
{
    return new OBJsnowSpeederHangar(type);
}

void OBJsnowSpeederHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJsnowSpeederHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJsnowSpeederHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJsnowSpeeder::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJmilleniumFalconHangar *OBJmilleniumFalconHangar::RS_create(int type)
{
    return new OBJmilleniumFalconHangar(type);
}

void OBJmilleniumFalconHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJmilleniumFalconHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJmilleniumFalconHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJmilleniumFalcon::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJtieFighterHangar *OBJtieFighterHangar::RS_create(int type)
{
    return new OBJtieFighterHangar(type);
}

void OBJtieFighterHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJtieFighterHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJtieFighterHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJtieFighter::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

void OBJtieFighterHangar::RS_setEnginesOn(int is_on)
{
    HangarCraft &hangar = *this;
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(hangar.object);

    if (engine) {
        if (!is_on)
            engine->RS_setEngineState(0, 0.0f, 0.0f);
        else
            engine->RS_setEngineState(1, 0.0f, 0.0f);
    }
    RS_tieSetEngineEffect(this, is_on);
}

void OBJtieVaderHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJtieVaderHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJtieVaderHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJtieVader::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

void OBJtieVaderHangar::RS_setEnginesOn(int is_on)
{
    HangarCraft &hangar = *this;
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(hangar.object);

    if (engine) {
        if (!is_on)
            engine->RS_setEngineState(0, 0.0f, 0.0f);
        else
            engine->RS_setEngineState(1, 0.0f, 0.0f);
    }
    RS_vaderTieSetEngineEffect(this, is_on);
}

void OBJtieBomberHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJtieBomberHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJtieBomberHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJtieBomber::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

void OBJtieBomberHangar::RS_setEnginesOn(int is_on)
{
    HangarCraft &hangar = *this;
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(hangar.object);

    if (engine) {
        if (!is_on)
            engine->RS_setEngineState(0, 0.0f, 0.0f);
        else
            engine->RS_setEngineState(1, 0.0f, 0.0f);
    }
    RS_tiebomberSetEngineEffect(this, is_on);
}

void OBJtieHunterHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJtieHunterHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJtieHunterHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJtieHunter::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

void OBJtieHunterHangar::RS_setEnginesOn(int is_on)
{
    HangarCraft &hangar = *this;
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(hangar.object);

    if (engine) {
        if (!is_on)
            engine->RS_setEngineState(0, 0.0f, 0.0f);
        else
            engine->RS_setEngineState(1, 0.0f, 0.0f);
    }
    RS_tiehunterSetEngineEffect(this, is_on);
}

void OBJjsfHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJjsfHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJjsfHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJjSF::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJcloudCarHangar *OBJcloudCarHangar::RS_create(int type)
{
    return new OBJcloudCarHangar(type);
}

void OBJcloudCarHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJcloudCarHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJcloudCarHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJcloudCar::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJNSFHangar *OBJNSFHangar::RS_create(int type)
{
    return new OBJNSFHangar(type);
}

void OBJNSFHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJNSFHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJNSFHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJnSF::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJSlave1Hangar *OBJSlave1Hangar::RS_create(int type)
{
    return new OBJSlave1Hangar(type);
}

void OBJSlave1Hangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

// The wings are closed in the hangar.
void OBJSlave1Hangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
    RS_setWingsClosed();
}

void OBJSlave1Hangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJslave::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

OBJImperialShuttleHangar *OBJImperialShuttleHangar::RS_create(int type)
{
    return new OBJImperialShuttleHangar(type);
}

void OBJImperialShuttleHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

// The wings are closed in the hangar.
void OBJImperialShuttleHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
    RS_setWingsClosed();
}

void OBJImperialShuttleHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJimperialShuttle::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

void OBJrudisCarHangar::RS_delete()
{
    HangarCraft &hangar = *this;
    RS_free();
    if (hangar.object->model_handle) {
        RS_modelInstanceRemove(hangar.object->model_handle);
        hangar.object->model_handle = 0;
    }
    delete this;
}

void OBJrudisCarHangar::RS_initFromLevel(L3DhangarCraft *l3d_craft)
{
    RS_init();
    RS_hangarCraftInitShared(*this, this, l3d_craft);
}

void OBJrudisCarHangar::RS_update()
{
    HangarCraft &hangar = *this;
    OBJrudisCar::RS_update();
    RS_hangarCraftUpdateSway(hangar, frame_seconds);
    hangar.RS_updatePilot();
}

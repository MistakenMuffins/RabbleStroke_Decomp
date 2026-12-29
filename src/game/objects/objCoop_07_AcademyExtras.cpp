// The classes OBJacademyBuilding, OBJacademyRadar, OBJacademyRadarAI, OBJacademyRadioTower, OBJacademySearchLight and more.

class type_info;
#pragma implementation "OBJacademyBuilding"
#pragma implementation "OBJacademyRadar"
#pragma implementation "OBJacademyRadarAI"
#pragma implementation "OBJacademyRadioTower"
#pragma implementation "OBJacademySearchLight"
#pragma implementation "OBJacademySearchLightAI"
#pragma implementation "OBJacademyPlatform"
#pragma implementation "OBJacademyShuttlePlatform"
#pragma implementation "OBJacademyShuttlePlatformAI"
#pragma implementation "OBJacademyAABuilding"
#pragma implementation "OBJacademyAABuildingAI"
#pragma implementation "WPNacademyAABuildingTurrets"
#pragma implementation "OBJacademyAABuildingTurrets"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/blinking_lights.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"

extern const NodeNames academy_building_parts;
extern const NodeNames academy_radar_parts;
extern const NodeNames academy_search_light_parts;
extern const NodeNames academy_platform_node_names;
extern const NodeNames academy_shuttle_platform_parts;
extern const LaserParams academy_building_turret_laser_params;
extern const SalvoShotParams academy_building_turret_shot_params;
extern const float academy_building_turret_aim_limit;

// How far the nearest player is from a place.
static inline float RS_getNearestPlayer(const Transform &place)
{
    float nearest = 100000000.0f;

    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        float distance = RS_vec3Distance(&player_manager->RS_getObject(i)->transform.position, &place.position);
        if (distance < nearest)
            nearest = distance;
    }
    return nearest;
}

// Updates the radar of the academy for one frame: its AI, its turning dish, and the alarm when a player comes near.
void OBJacademyRadarAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    if (object_flags & OBJECT_ION_DISABLED) { // it comes to a stop
        is_alarmed = 0;
        if (turn_speed > 0.0f) {
            turn_speed -= frame_seconds * 0.5f;
            if (turn_speed < 0.0f)
                turn_speed = 0.0f;
        }
    } else {
        L3DacademyRadar *l3d_radar = static_cast<L3DacademyRadar *>(AI::l3d_obj);

        if (turn_speed < 2.0f / 3.0f) {
            turn_speed += frame_seconds;
            if (turn_speed > 2.0f / 3.0f)
                turn_speed = 2.0f / 3.0f;
        }
        if (l3d_radar->alarm_distance > 0) {
            float nearest = RS_getNearestPlayer(RS_seeTransform());

            if (!is_alarmed) {
                if (nearest < l3d_radar->alarm_distance) {
                    is_alarmed = 1;
                    if (l3d_radar->alarm_script)
                        RS_scriptRun(l3d_radar->RS_getAddress(l3d_radar->alarm_script), 1, l3d_radar, l3d_radar);
                }
            } else if (nearest > l3d_radar->alarm_distance * 1.1f)
                is_alarmed = 0;
        }
    }
    if (turn_speed > 0.0f) {
        turn = RS_remainder(turn_speed * frame_seconds + turn, 1.0f);
        if (RS_modelInstanceGetVisibleViews(model_handle)) {
            RS_simaSetPart(*this, 0, turn);
            RS_simaUpdateModel(*this);
            RS_modelInstanceUpdatePose(model_handle);
        }
    }
}

// Updates a search light of the academy for one frame: once its flag is set it goes on, turns, and nods up and down.
void OBJacademySearchLightAI::RS_update()
{
    RS_aiUpdate(frame_seconds);

    L3DacademySearchLight *l3d_light = static_cast<L3DacademySearchLight *>(AI::l3d_obj);
    if (!is_on && RS_isFlagSet(RS_getFlagNumber(l3d_light->flag)))
        is_on = 1;
    if (is_on) {
        if (power < 1.0f) {
            power += frame_seconds;
            if (power > 1.0f)
                power = 1.0f;
        }
        turn = RS_remainder(power * frame_seconds + turn, 6.2831855f);
        nod = RS_remainder(power * 0.6f * frame_seconds + nod, 6.2831855f);
        RS_simaSetPart(*this, 0, turn);
        RS_simaSetPart(*this, 1, (RS_sin(nod) + 1.0f) * 0.5497787f);
        RS_simaUpdateModel(*this);
        RS_modelInstanceUpdatePose(model_handle);
        RS_blinkingLightsSetBeamLength(model_handle, 0, power);
    } else
        RS_blinkingLightsSetBeamLength(model_handle, 0, 0.0f);
}

// Updates the platform of the academy where a shuttle waits, for one frame. When its flag is set it rises at once, and the shuttle of the craft selection that
// stands on it goes up with it: that is taken away, and will be made again above the platform.
void OBJacademyShuttlePlatformAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    if (is_raised)
        return;

    L3DacademyShuttlePlatform *l3d_platform = static_cast<L3DacademyShuttlePlatform *>(AI::l3d_obj);
    if (!RS_isFlagSet(RS_getFlagNumber(l3d_platform->flag)))
        return;
    is_raised = 1;
    RS_simaSetPart(*this, 0, 1.0f);
    RS_simaUpdateModel(*this);
    RS_modelInstanceUpdatePose(model_handle);

    unsigned int handle = RS_l3dFindByClass(L3D_CLASS_CRAFT_SELECT_SHUTTLE, 0);
    L3Dobject *shuttle;
    while ((shuttle = RS_l3dObjectFromHandle(handle)) != 0) {
        if (RS_vec3Distance(&RS_seeTransform().position, &shuttle->position) < 50.0f) {
            int shuttle_handle = RS_recordObjectIterFirst(shuttle, 0);
            if (shuttle_handle != -1)
                RS_objectRemoveByHandle(shuttle_handle);
            shuttle->position.u.values[1] = RS_seeTransform().position.u.values[1] + 10.0f;
            break;
        }
        handle = RS_l3dFindByClass(L3D_CLASS_CRAFT_SELECT_SHUTTLE, handle);
    }
}

// Sets up a building of the academy with anti-aircraft guns: its AI, its types and its two turrets.
void OBJacademyAABuildingAI::RS_init(L3Dobject *l3d_obj)
{
    object_flags |= OBJECT_FLAT_ON_RADAR;
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
    turret_handles[1] = -1;
    turret_handles[0] = -1;

    if (!RS_isDestroyed(l3d_obj)) {
        for (int i = 0; i < 2; i++) {
            OBJacademyAABuildingTurrets *turret = OBJacademyAABuildingTurrets::RS_create(priority, i);
            turret_handles[i] = turret->WObject::handle;
            turret->RS_initFromLevel(l3d_obj, this);
        }
    }
}

// Creates one of the two turrets of an academy building, with its gun.
OBJacademyAABuildingTurrets *OBJacademyAABuildingTurrets::RS_create(int type, int gun)
{
    return new OBJacademyAABuildingTurrets(type, gun);
}

OBJacademyBuilding *OBJacademyBuilding::RS_create(int type)
{
    return new OBJacademyBuilding(type);
}

// Sets up a building of the academy.
void OBJacademyBuilding::RS_init(L3Dobject *l3d_obj)
{
    node_names = &academy_building_parts;
    OBJsimpleAI::RS_init(l3d_obj);
}

void OBJacademyBuilding::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academybuildingHit");
}

// A building of the academy is destroyed: starts the effects of its explosion, which depend on its model.
int OBJacademyBuilding::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);

    L3Dcommon *common = OBJsimple::l3d_obj->RS_getCommon();
    if (RS_gsysStrncmpNoCase(common->vrml, "grndDeathStarCellCam", 20) == 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_academyBldCellCamExplo");
    else if (RS_stringCompareNoCase(common->vrml, "fltWaterRelayDish") == 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_omega4relaydishXplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_academyBldGenericXplo");
    RS_eventPlayFromHitAtObject(this, message, "academy_building_xplo");
    return 1;
}

void OBJacademyRadar::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyradarHit");
}

int OBJacademyRadar::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyRadarXplo");
    RS_eventPlayFromHitAtObject(this, message, "academy_radar_xplo");
    return 1;
}

OBJacademyRadarAI *OBJacademyRadarAI::RS_create(int type)
{
    return new OBJacademyRadarAI(type);
}

// Sets up the radar of the academy: its AI and its types. Its dish turns at full speed from the start.
void OBJacademyRadarAI::RS_init(L3Dobject *l3d_obj)
{
    object_flags |= OBJECT_FLAT_ON_RADAR;
    node_names = &academy_radar_parts;
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
    is_alarmed = 0;
    turn = 0.0f;
    turn_speed = 2.0f / 3.0f;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_REFLECTION);
}

int OBJacademyRadarAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJacademyRadioTower *OBJacademyRadioTower::RS_create(int type)
{
    return new OBJacademyRadioTower(type);
}

// Sets up the radio tower of the academy.
void OBJacademyRadioTower::RS_init(L3Dobject *l3d_obj)
{
    OBJsimpleAI::RS_init(l3d_obj);
    object_flags |= OBJECT_FLAT_ON_RADAR;
}

void OBJacademyRadioTower::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyradiotowerHit");
}

int OBJacademyRadioTower::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyradiotowerXplo");
    RS_eventPlayFromHitAtObject(this, message, "academy_radio_tower_xplo");
    return 1;
}

void OBJacademySearchLight::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_academysearchlightHit");
    RS_hitPlaySound(message);
}

int OBJacademySearchLight::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academysearchlightXplo");
    RS_eventPlayFromHitAtObject(this, message, "academy_search_light_xplo");
    return 1;
}

OBJacademySearchLightAI *OBJacademySearchLightAI::RS_create(int type)
{
    return new OBJacademySearchLightAI(type);
}

// Sets up a search light of the academy: its AI and its types. At first it is off.
void OBJacademySearchLightAI::RS_init(L3Dobject *l3d_obj)
{
    object_flags |= OBJECT_FLAT_ON_RADAR;
    node_names = &academy_search_light_parts;
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
    is_on = 0;
    nod = 0.0f;
    turn = 0.0f;
    power = 0.0f;
}

OBJacademyPlatform *OBJacademyPlatform::RS_create(int type)
{
    return new OBJacademyPlatform(type);
}

// Sets up a platform of the academy.
void OBJacademyPlatform::RS_init(L3Dobject *l3d_obj)
{
    node_names = &academy_platform_node_names;
    OBJsimpleAI::RS_init(l3d_obj);
    object_flags |= OBJECT_FLAT_ON_RADAR;
}

void OBJacademyPlatform::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyplatformHit");
    RS_hitPlaySound(message);
}

int OBJacademyPlatform::RS_destroyed(Message *)
{
    RS_simpleObjectRemoveShadow(this);
    return 1;
}

void OBJacademyShuttlePlatform::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyshuttleplatformHit");
    RS_hitPlaySound(message);
}

int OBJacademyShuttlePlatform::RS_destroyed(Message *)
{
    RS_simpleObjectRemoveShadow(this);
    return 1;
}

OBJacademyShuttlePlatformAI *OBJacademyShuttlePlatformAI::RS_create(int type)
{
    return new OBJacademyShuttlePlatformAI(type);
}

// Sets up the platform of the academy where a shuttle waits: its AI and its types. At first it is down.
void OBJacademyShuttlePlatformAI::RS_init(L3Dobject *l3d_obj)
{
    object_flags |= OBJECT_FLAT_ON_RADAR;
    node_names = &academy_shuttle_platform_parts;
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
    is_raised = 0;
}

int OBJacademyShuttlePlatformAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void OBJacademyAABuilding::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_academybuildingHit");
    RS_hitPlaySound(message);
}

int OBJacademyAABuilding::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyBldGenericXplo");
    RS_eventPlayFromHitAtObject(this, message, "academy_aa_building_xplo");
    return 1;
}

OBJacademyAABuildingAI *OBJacademyAABuildingAI::RS_create(int type)
{
    return new OBJacademyAABuildingAI(type);
}

// Updates a building of the academy with anti-aircraft guns for one frame: its AI and its two turrets.
void OBJacademyAABuildingAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    for (int i = 0; i < 2; i++) {
        int handle = turret_handles[i];
        if (handle != -1) {
            WObject *object = RS_handleResolve(handle);
            if (object) {
                OBJacademyAABuildingTurrets *turret = dynamic_cast<OBJacademyAABuildingTurrets *>(object);
                if (turret)
                    RS_academyTurretUpdate(turret);
            }
        }
    }
}

int OBJacademyAABuildingAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// The building has no weapons of its own: what it may attack is passed on to its two turrets.
void OBJacademyAABuildingAI::RS_setTargetObject(int is_added, int target)
{
    for (int i = 0; i < 2; i++) {
        int handle = turret_handles[i];
        if (handle != -1) {
            WObject *object = RS_handleResolve(handle);
            if (object) {
                AI *turret = dynamic_cast<AI *>(object);
                if (turret)
                    turret->RS_setTargetObject(is_added, target);
            }
        }
    }
}

void OBJacademyAABuildingAI::RS_setTargetType(int is_added, int target)
{
    for (int i = 0; i < 2; i++) {
        int handle = turret_handles[i];
        if (handle != -1) {
            WObject *object = RS_handleResolve(handle);
            if (object) {
                AI *turret = dynamic_cast<AI *>(object);
                if (turret)
                    turret->RS_setTargetType(is_added, target);
            }
        }
    }
}

void OBJacademyAABuildingAI::RS_setTargetKind(int is_added, int target)
{
    for (int i = 0; i < 2; i++) {
        int handle = turret_handles[i];
        if (handle != -1) {
            WObject *object = RS_handleResolve(handle);
            if (object) {
                AI *turret = dynamic_cast<AI *>(object);
                if (turret)
                    turret->RS_setTargetKind(is_added, target);
            }
        }
    }
}

void WPNacademyAABuildingTurrets::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSalvoSetSettings(&laser, &academy_building_turret_laser_params, &academy_building_turret_shot_params,
                             &academy_building_turret_aim_limit);
}

// A gun that shares the model of the ship or building it is on (model_handle) is removed from the level: the model is not its own, so it stays.
void OBJacademyAABuildingTurrets::RS_delete()
{
    RS_weaponsRelease(*this);
    model_handle = 0;
    OBJturret::RS_delete();
    delete this;
}

// Sets up one of the two turrets of an academy building: which parts of the building's model it turns, its AI, and its weapon.
void OBJacademyAABuildingTurrets::RS_initFromLevel(L3Dobject *l3d_obj, OBJacademyAABuildingAI *building)
{
    building_handle = building->WObject::handle;
    if (!this->turret)
        OBJturret::RS_init(4, 5, 0);
    else
        OBJturret::RS_init(6, 7, 0);
    affiliation = building->affiliation;
    RS_aiInit(l3d_obj, 0, 0);
    model_handle = building->model_handle;
    RS_objectTellModelChanged(this);
    if (!this->turret)
        RS_turretSetNodes(*this, 0, 1);
    else
        RS_turretSetNodes(*this, 2, 3);
    RS_setPitchLimits(0.0f, 1.3962634f); // 80 degrees
    RS_initWeapon(building);
}

// Updates a turret of an academy building for one frame: its weapons and its AI.
int RS_academyTurretUpdate(OBJacademyAABuildingTurrets *turret)
{
    RS_weaponsUpdate(*turret);
    turret->RS_aiUpdate(frame_seconds);
    turret->RS_updateModel(0);
    return 1;
}

void OBJacademyAABuildingTurrets::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_academyaabuildingturretHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_academyaabuildingturretDestroyed(OBJacademyAABuildingTurrets *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_academyaabuildingturretXplo");
    RS_eventPlayFromHitAtObject(object, message, "academy_AAbuilding_turret_xplo");
    return 1;
}

}

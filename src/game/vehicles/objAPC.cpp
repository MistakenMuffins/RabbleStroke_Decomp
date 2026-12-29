// The classes OBJaPC, OBJaPCAI, WPNaPCfrontGun, OBJaPCfrontGun, OBJaPCfrontGunAI and more.

class type_info;
#pragma implementation "OBJaPC"
#pragma implementation "OBJaPCAI"
#pragma implementation "WPNaPCfrontGun"
#pragma implementation "OBJaPCfrontGun"
#pragma implementation "OBJaPCfrontGunAI"
#pragma implementation "WPNaPCslaveGun"
#pragma implementation "OBJaPCslaveGun"
#pragma implementation "OBJaPCturretTrooper"

#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/health.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "vehicles/apc_smoke.h"
#include "vehicles/lamp.h"

extern const Color apc_lamp_color;
extern const NodeNames apc_front_gun_node_names;
extern const NodeNames apc_node_names;
extern const LaserParams apc_front_gun_laser_params;
extern const LaserParams apc_front_gun_laser_params_no_landscape;
extern const SalvoShotParams apc_front_gun_shot_params;
extern const SalvoShotParams apc_front_gun_shot_params_no_landscape;
extern const float apc_front_gun_aim_limit;
extern const LaserParams apc_slave_gun_laser_params;
extern const LaserParams apc_slave_gun_laser_params_no_landscape;
extern const SalvoShotParams apc_slave_gun_shot_params;
extern const SalvoShotParams apc_slave_gun_shot_params_no_landscape;
extern const float apc_slave_gun_aim_limit;
extern const NodeNames apc_turret_trooper_node_names;

// The two kinds of smoke of an APC.
const FXPARAM_Smoke apc_smoke_with_landscape = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0, bsphere: {VEC3(0.0f, 0.0f, 0.0f), 8.0f, 1.0f},
    lod: {{70.0f, 110.0f, 170.0f}}, startsAtHit: false, isUpright: 1, blend: true, additiveBlend: 0, sizeOfPool: 64, numParticles: -1,
    preRollSec: 0.0f, emitRadiusMin: 0.1f, emitRadiusMax: 0.1f, emitAngleMin: 1.0f, emitAngleMax: 10.0f, releasePerSec: 30.0f,
    releasePerSecVariation: 0.0f, releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 1.0f, lifeTimeVariation: 0.5f, size: 0.8f,
    sizeVariation: 0.0f, sizeScale: 0.0f, sizeScaleGrow: 4.0f, endSize: 1.9f, endSizeVariation: 0.5f, sizeSquish: 0.8f, unk_9c: 1.2f,
    speed: 2.0f, speedVariation: 0.2f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 8.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20,
    alphaDecrease: 40.0f, stopsLoopingEarly: 0, colors: {{0, 0, 0, 40}, {0, 0, 0, 70}}, withHeat: 0, useOffset: true, attachOffset: VEC3(0.0f, 0.0f, -0.3f),
    attachPartName: "loc_smoke_03", attachToObject: true, stopsWithoutOwner: 1,
};

const FXPARAM_Smoke apc_smoke_without_landscape = {
    pPrio: 0, pProtected: true, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0, bsphere: {VEC3(0.0f, 0.0f, 0.0f), 35.0f, 1.0f},
    lod: {{400.0f, 600.0f, 800.0f}}, startsAtHit: false, isUpright: 1, blend: true, additiveBlend: 0, sizeOfPool: 64, numParticles: -1,
    preRollSec: 0.0f, emitRadiusMin: 0.01f, emitRadiusMax: 0.01f, emitAngleMin: 1.0f, emitAngleMax: 5.0f, releasePerSec: 35.0f,
    releasePerSecVariation: 0.0f, releaseDecrease: 0.0f, releaseDecreaseVariation: 0.0f, lifeTime: 1.0f, lifeTimeVariation: 0.5f, size: 2.5f,
    sizeVariation: 0.0f, sizeScale: 0.0f, sizeScaleGrow: 4.0f, endSize: 5.0f, endSizeVariation: 0.2f, sizeSquish: 0.8f, unk_9c: 1.2f,
    speed: 8.0f, speedVariation: 0.2f, riseMin: 0.0f, riseMax: 0.0f, frameSpeed: 6.0f, frameSpeedVariation: 0.0f, rotMinDPS: 12, rotMaxDPS: 20,
    alphaDecrease: 40.0f, stopsLoopingEarly: 0, colors: {{0, 0, 0, 40}, {0, 0, 0, 70}}, withHeat: 0, useOffset: true, attachOffset: VEC3(0.0f, 0.0f, -0.3f),
    attachPartName: "loc_smoke_03", attachToObject: true, stopsWithoutOwner: 1,
};

// Updates the model of an APC for one frame. When it has lost half of its health, it explodes a little and smokes from then on.
void OBJaPC::RS_update()
{
    RS_simaUpdateModel(*this);
    if (smoke_effect == -1 && RS_getHealthShare(this) < 0.5f) {
        if (current_game->has_no_landscape) {
            RS_fxAttachToObject(this, EffectPlace(this), &fxparam_apc_xplo_flt);
            smoke_effect = RS_fxSpawnSmoke(this, EffectPlace(this), &apc_smoke_without_landscape, 0);
        } else {
            RS_fxAttachToObject(this, EffectPlace(this), &fxparam_apc_xplo_grnd);
            smoke_effect = RS_fxSpawnSmoke(this, EffectPlace(this), &apc_smoke_with_landscape, 0);
        }
    }
}

// How high the floor of an APC is at a place, for the troops that it carries: its ramp falls from the door to the ground.
float OBJaPC::RS_getFloorHeight(float x, float z)
{
    const Transform &transform = this->transform;
    Vec3 way;

    way.u.values[0] = x - transform.position.u.values[0];
    way.u.values[1] = 0.0f;
    way.u.values[2] = z - transform.position.u.values[2];
    float ahead = way.RS_dot(transform.rotation[2]);
    float height = transform.position.u.values[1] + 0.18f;

    if (ahead < 4.5f) // where the ramp begins
        return height;

    Vec3 ramp_end;
    RS_modelGetNodePosition(&ramp_end, model_handle, &transform, 4);
    way.u.values[0] = ramp_end.u.values[0] - transform.position.u.values[0];
    way.u.values[1] = 0.0f;
    way.u.values[2] = ramp_end.u.values[2] - transform.position.u.values[2];
    float end = way.RS_dot(transform.rotation[2]);
    if (ahead > end)
        ahead = end;
    return ramp_end.u.values[1] + (height - ramp_end.u.values[1]) * (end - ahead) / (end - 4.5f);
}

// Whether a place is inside an APC or on its ramp.
int OBJaPC::RS_isInside(float x, float z)
{
    const Transform &transform = this->transform;
    Vec3 way;

    way.u.values[0] = x - transform.position.u.values[0];
    way.u.values[1] = 0.0f;
    way.u.values[2] = z - transform.position.u.values[2];
    float ahead = way.RS_dot(transform.rotation[2]);

    if (ahead < 4.5f) { // where the ramp begins
        return 1;
    } else {
        Vec3 ramp_end;

        RS_modelGetNodePosition(&ramp_end, model_handle, &transform, 4);
        way.u.values[0] = ramp_end.u.values[0] - transform.position.u.values[0];
        way.u.values[1] = 0.0f;
        way.u.values[2] = ramp_end.u.values[2] - transform.position.u.values[2];
        return ahead < way.RS_dot(transform.rotation[2]);
    }
}

// Makes one.
static inline OBJaPCfrontGunAI *RS_frontGunNew(int priority) { return new OBJaPCfrontGunAI(priority); }

// Sets up an APC: its AI, its weapon and its ramp, then makes the two guns on its front and the one on top.
void OBJaPCAI::RS_initFromLevel(L3DaPC *l3d_obj)
{
    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, l3d_obj, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    ramp_users = 0;
    ramp = 0.0f;
    is_ramp_opening = 0;
    wanted_ramp = 0.0f;
    is_ramp_closing = 0;

    L3Dobject *gun_l3d_obj = RS_l3dFromHandle(l3d_obj->front_gun);
    if (!gun_l3d_obj)
        gun_l3d_obj = level_data.table->class_defaults[L3D_CLASS_GUN_241];
    OBJaPCfrontGunAI *gun = RS_frontGunNew(priority);
    gun->RS_initFromLevel(gun_l3d_obj);
    front_gun_handles[0] = gun->WObject::handle;
    gun = RS_frontGunNew(priority);
    gun->RS_initFromLevel(gun_l3d_obj);
    front_gun_handles[1] = gun->WObject::handle;

    gun_l3d_obj = RS_l3dFromHandle(l3d_obj->turret);
    if (!gun_l3d_obj)
        gun_l3d_obj = level_data.table->class_defaults[L3D_CLASS_GUN_241];
    OBJaPCslaveGun *turret = OBJaPCslaveGun::RS_create(priority);
    turret->RS_initFromLevel(gun_l3d_obj, this);
    turret_handle = turret->WObject::handle;
    sway_height = 0.0f;
    sway_speed = 1.0f;
}

// Updates an APC for one frame: it sways while it moves, takes its guns with it, and opens or closes its ramp.
void OBJaPCAI::RS_update()
{
    OBJaPC::RS_update();
    if (!stands_still) {
        RS_changeTransform().position.u.values[1] -= sway_height * 0.05f;
        RS_aiUpdate(frame_seconds);
        sway_height += sway_speed * frame_seconds;
        sway_speed -= sway_height * frame_seconds;
        RS_changeTransform().position.u.values[1] += sway_height * 0.05f;
    }

    RS_objectsMoveToNodes(front_gun_handles, model_handle, &transform, apc_front_gun_nodes, 2);
    R3Object *object = RS_handleToObject(turret_handle);
    if (object) {
        OBJaPCslaveGun *turret = dynamic_cast<OBJaPCslaveGun *>(object);

        if (turret) {
            turret->RS_changeTransform() = transform;
            turret->RS_applyTransform();
            turret->RS_updateOnApc();
            turret->RS_updateModel(1);
        }
    }

    if (ramp != wanted_ramp) {
        float step = frame_seconds * 0.3f;

        if (ramp > wanted_ramp) {
            ramp -= step;
            if (ramp < wanted_ramp)
                ramp = wanted_ramp;
        } else {
            Vec3 ramp_end;

            RS_modelGetNodePosition(&ramp_end, model_handle, &transform, 4);
            if (RS_aiMoveGetGroundHeight(this, ramp_end.u.values[0], ramp_end.u.values[1] + 1.0f, ramp_end.u.values[2], 0, 0, 0,
                                         0) >= ramp_end.u.values[1]) {
                wanted_ramp = ramp; // it has reached the ground
            } else {
                ramp += step;
                if (ramp > wanted_ramp)
                    ramp = wanted_ramp;
            }
        }
        RS_simaSetPart(*this, 5, ramp);
    } else if (is_ramp_opening) {
        is_ramp_opening = 0;
        RS_eventTurnOffAtObject(*this, "apc_door_open");
    } else if (is_ramp_closing) {
        is_ramp_closing = 0;
        RS_eventTurnOffAtObject(*this, "apc_door_close");
    }
}

static inline void RS_hideGun(int handle, int is_hidden, int is_in_cutscene)
{
    R3Object *gun = RS_handleToObject(handle);

    if (gun) {
        gun->RS_setHidden(is_hidden, is_in_cutscene);
        if (is_hidden && is_in_cutscene)
            gun->RS_hideFromTypes(0);
    }
}

// Hides an APC with its guns, or shows them again. It neither moves nor sways while a cutscene does that. The guns are found again then by what goes
// through the objects of a type.
void OBJaPCAI::RS_setHidden(int is_hidden, int is_in_cutscene)
{
    CSObjServices::RS_setHidden(is_hidden, is_in_cutscene);
    stands_still = is_in_cutscene;
    RS_hideGun(turret_handle, is_hidden, is_in_cutscene);
    RS_hideGun(front_gun_handles[0], is_hidden, is_in_cutscene);
    RS_hideGun(front_gun_handles[1], is_hidden, is_in_cutscene);
}

// Draws the gun on the front of an APC. When the lights are added in the level on Ralltiir, its lamp lights up what is ahead of it.
void OBJaPCfrontGun::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
    if (mode == DRAW_LIGHTS && is_ralltiir)
        RS_addLampLight(this, &apc_lamp_color);
}

static inline void RS_setUpFrontGun(OBJaPCfrontGun *gun)
{
    gun->node_names = &apc_front_gun_node_names;
    gun->RS_initWeapon(gun);
    gun->RS_init(2, 3, 0);
    gun->min_turn = -1.5707964f; // -90 degrees
    gun->max_turn = 1.5707964f;
    gun->min_pitch = 0.0f;
    gun->max_pitch = 1.4835298f; // 85 degrees
    gun->has_turn_from_zero = 0;
    gun->is_ralltiir = dynamic_cast<LEVEL_L_03_Ralltiir *>(current_level) != 0;
    if (gun->is_ralltiir)
        RS_objectAddType(gun, GRP_ADD_LIGHTS);
}

// Sets up a gun on the front of an APC: its laser, the limits of its angles, its AI and its model.
void OBJaPCfrontGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpFrontGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectSetModelByName(this, RS_modelIsLoaded("grndImpApcFrontTurret") ? "grndImpApcFrontTurret" : "fltImpApcFrontTurret", 0, 0);
    RS_turretSetNodes(*this, 1, -1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Sets up the gun on top of an APC: it is part of the APC's model, and does not fire before its trooper is there.
void OBJaPCslaveGun::RS_initFromLevel(L3Dobject *l3d_obj, OBJaPCAI *apc)
{
    apc_handle = apc->WObject::handle;
    OBJturret::RS_init(6, 7, 0);
    has_turn_from_zero = 0;
    affiliation = apc->affiliation;
    RS_aiInit(l3d_obj, 0, 0);
    burst_size = RS_getMainWeapon()->burst_size;
    RS_getMainWeapon()->burst_size = 0;
    trooper_state = APC_GUN_CLOSED;
    trooper_handle = NO_HANDLE;
    RS_setTurn(0.0f);
    model_handle = apc->model_handle;
    RS_objectTellModelChanged(this);
    RS_turretSetNodes(*this, 2, -1);
    RS_initWeapon(apc);
}

// Makes one.
static inline OBJaPCturretTrooper *RS_trooperNew(int priority) { return new OBJaPCturretTrooper(priority); }

// Updates the gun on top of an APC for one frame: its hatch opens, the trooper rises out of it, and then the gun may fire.
int OBJaPCslaveGun::RS_updateOnApc()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
    switch (trooper_state) {
    case APC_GUN_CLOSED:
        break;
    case APC_GUN_OPENING:
        state_time += frame_seconds;
        if (state_time >= 1.0f) {
            OBJaPCturretTrooper *trooper = RS_trooperNew(priority);

            trooper->RS_initFromLevel(l3d_obj, this);
            trooper_handle = trooper->WObject::handle;
            trooper_state = APC_GUN_TROOPER_RISES;
            state_time = 0.0f;
            RS_simaSetPart(*this, 8, 1.0f);
        } else {
            RS_simaSetPart(*this, 8, state_time);
        }
        break;
    case APC_GUN_TROOPER_RISES: {
        float time = state_time + frame_seconds;
        if (time > 1.0f)
            time = 1.0f;
        state_time = time;

        R3Object *trooper = RS_handleToObject(trooper_handle);
        if (trooper)
            trooper->RS_userEvent(TROOPER_STAND_UP, 0, state_time);
        if (state_time >= 1.0f) {
            trooper_state = APC_GUN_ACTIVE;
            RS_getMainWeapon()->burst_size = burst_size;
        }
        break;
    }
    case APC_GUN_ACTIVE:
    case APC_GUN_TROOPER_DEAD:
        break;
    }
    if (trooper_handle != NO_HANDLE) {
        R3Object *trooper = RS_handleToObject(trooper_handle);

        if (!trooper) {
            trooper_handle = NO_HANDLE;
        } else {
            trooper->RS_changeTransform() = transform;
            trooper->RS_applyTransform();
        }
    }
    OBJturret::RS_updateModel(0);
    return 1;
}

static inline void RS_raise(float *value, float most)
{
    if (*value < most) {
        *value += frame_seconds * 4.0f;
        if (*value > most)
            *value = most;
    }
}

// BUG: the value does not get lower bit by bit. It stays until one frame's step would do.
static inline void RS_lower(float *value, float least)
{
    if (*value > least) {
        if (*value - frame_seconds * 4.0f < least)
            *value = least;
    }
}

// Updates the trooper at the gun on top of an APC for one frame. Once he is dead, the values of his parts move on by themselves: he comes out of the
// gun completely if he hadn't yet, his two aiming angles go to 0 (but see RS_lower), and part 3 goes to 1 within two seconds.
void OBJaPCturretTrooper::RS_update()
{
    OBJsimpleAI::RS_update();
    if (dead_time >= 0.0f) {
        RS_raise(&part_values[0], 0.0f);
        RS_lower(&part_values[0], 0.0f);
        RS_raise(&part_values[1], 0.0f);
        RS_lower(&part_values[1], 0.0f);
        RS_raise(&part_values[2], 1.0f);
        part_values[3] += frame_seconds * 0.5f;
        if (part_values[3] > 1.0f)
            part_values[3] = 1.0f;
        RS_userEvent(TROOPER_POSE, 0, 0.0f);
    }
    RS_simaUpdateModel(*this);
}

OBJaPCfrontGunAI::OBJaPCfrontGunAI(int type) : OBJaPCfrontGun(type), AIturret(this)
{
}

int OBJaPCfrontGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJaPCslaveGun *OBJaPCslaveGun::RS_create(int type)
{
    return new OBJaPCslaveGun(type);
}

// Sets up an APC. Its guns are made later.
void OBJaPC::RS_init()
{
    node_names = &apc_node_names;
    for (unsigned int i = 0; i < 2; i++)
        front_gun_handles[i] = NO_HANDLE;
    turret_handle = NO_HANDLE;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    smoke_effect = -1;
    RS_setSoundOn(1);
}

// Removes what belongs to an APC: its sound, its model and its guns.
void OBJaPC::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    for (unsigned int i = 0; i < 2; i++) {
        if (front_gun_handles[i] != NO_HANDLE)
            RS_objectRemoveByHandle(front_gun_handles[i]);
    }
    if (turret_handle != NO_HANDLE)
        RS_objectRemoveByHandle(turret_handle);
}

void OBJaPC::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

int RS_apcDestroyed(OBJaPC *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_apcXplo");
    RS_eventPlayFromHitAtObject(object, message, "apc_xplo");
    return 1;
}

void RS_apcSetEngineEffect(OBJaPC *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "apc_engine");
    else
        RS_eventTurnOffAtObject(*object, "apc_engine");
}

}

OBJaPCAI *OBJaPCAI::RS_create(int type)
{
    return new OBJaPCAI(type);
}

// Where a part of an APC's model is, the one with its ramp.
void OBJaPCAI::RS_getTransform(Transform *result, int)
{
    RS_modelGetNodeTransform(result, model_handle, &transform, 3);
}

// A place in a row that begins at an APC's ramp and goes on behind it, 1 meter apart, and a little to one side.
void OBJaPCAI::RS_getPassengerStart(Vec3 *result, int number)
{
    Vec3 start;

    RS_modelGetNodePosition(&start, model_handle, &transform, 3);
    result->RS_setAlong(start, transform.rotation[2], -(float)number);
    result->RS_addScaled(transform.rotation[0], RS_randRange(-0.2f, 0.2f));
}

// A place in a row that begins 20 meters in front of an APC and goes on towards it, 1 meter apart, and a little to one side.
void OBJaPCAI::RS_getBoardingPlace(Vec3 *result, int number)
{
    const Transform *transform = &this->transform;

    result->RS_setAlong(transform->position, transform->rotation[2], 20.0f - number);
    result->RS_addScaled(transform->rotation[0], RS_randRange(-0.2f, 0.2f));
}

// One more trooper wants the ramp of an APC open: for the first one it opens.
void OBJaPCAI::RS_startBoarding()
{
    ramp_users++;
    if (wanted_ramp == 0.0f) {
        is_ramp_opening = 1;
        wanted_ramp = 2.0f;
        RS_eventTurnOnAtObject(*this, "apc_door_open");
    }
}

// One trooper less wants the ramp of an APC open: after the last one it closes.
void OBJaPCAI::RS_endBoarding()
{
    ramp_users--;
    if (!ramp_users) {
        is_ramp_closing = 1;
        wanted_ramp = 0.0f;
        RS_eventTurnOnAtObject(*this, "apc_door_close");
    }
}

// Whether troops can get out of an APC: its ramp is open, and does not move any more.
int OBJaPCAI::RS_isDoorOpen()
{
    if (ramp != 0.0f && ramp == wanted_ramp)
        return 1;
    return 0;
}

AIMOVE *OBJaPCAI::RS_getMove()
{
    return this;
}

// The APC passes event 0 on to the gun on top of it.
void OBJaPCAI::RS_userEvent(unsigned int event, int number, float value)
{
    if (event == APC_GUN_START) {
        R3Object *gun = RS_handleToObject(turret_handle);

        if (gun)
            gun->RS_userEvent(APC_GUN_START, number, value);
    }
}

// An APC is destroyed: hurts everything that is within its size, except itself.
int OBJaPCAI::RS_destroyObject(Message *message)
{
    BoundingBox box;

    RS_modelInstanceGetBox(model_handle, &box);
    RS_damageArea(&transform.position, box.maximum.u.values[2], box.maximum.u.values[1], 10000, 0, 0, WObject::handle, 1, message->sender_handle);
    return RS_aiDestroyObject(this, message);
}

// Sets up the laser of one of an APC's guns, with other settings if there is no landscape.
void WPNaPCfrontGun::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_level->has_no_landscape != 1)
        RS_laserSalvoSetSettings(&laser, &apc_front_gun_laser_params, &apc_front_gun_shot_params, &apc_front_gun_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &apc_front_gun_laser_params_no_landscape, &apc_front_gun_shot_params_no_landscape, &apc_front_gun_aim_limit);
}

void OBJaPCfrontGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJaPCfrontGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "apc_laser");
}

extern "C" {

int RS_apcGunTurretDestroyed(OBJaPCfrontGun *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_apcGunTurretXplo");
    RS_eventPlayFromHitAtObject(object, message, "generic_small_xplo");
    return 1;
}

}

void OBJaPCfrontGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJaPCfrontGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

// Sets up the laser of one of an APC's guns, with other settings if there is no landscape.
void WPNaPCslaveGun::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_level->has_no_landscape != 1)
        RS_laserSalvoSetSettings(&laser, &apc_slave_gun_laser_params, &apc_slave_gun_shot_params, &apc_slave_gun_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &apc_slave_gun_laser_params_no_landscape, &apc_slave_gun_shot_params_no_landscape, &apc_slave_gun_aim_limit);
}

// The gun on top of an APC is removed from the level, together with its trooper.
void OBJaPCslaveGun::RS_delete()
{
    RS_weaponsRelease(*this);
    model_handle = 0;
    OBJturret::RS_delete();
    if (trooper_handle != NO_HANDLE)
        RS_objectRemoveByHandle(trooper_handle);
    delete this;
}

// The gun on top of an APC: event 0 lets its trooper come out, 1 says that he is dead, so that it does not fire any more.
void OBJaPCslaveGun::RS_userEvent(unsigned int event, int, float)
{
    if (event == APC_GUN_START && trooper_state == APC_GUN_CLOSED) {
        trooper_state = APC_GUN_OPENING;
        state_time = 0.0f;
    }
    if (event == APC_GUN_STOP && trooper_state != APC_GUN_TROOPER_DEAD) {
        RS_getMainWeapon()->burst_size = 0;
        trooper_state = APC_GUN_TROOPER_DEAD;
    }
}

// Turns the gun on top of an APC to the side or up and down, and its trooper with it.
void OBJaPCslaveGun::RS_setTurn(float angle)
{
    OBJturret::RS_setTurn(angle);
    if (trooper_handle != NO_HANDLE) {
        R3Object *trooper = RS_handleToObject(trooper_handle);

        if (trooper)
            trooper->RS_userEvent(TROOPER_AIM_SIDE, 0, turn);
    }
}

// Turns the gun on top of an APC to the side or up and down, and its trooper with it.
void OBJaPCslaveGun::RS_setPitch(float angle)
{
    OBJturret::RS_setPitch(angle);
    if (trooper_handle != NO_HANDLE) {
        R3Object *trooper = RS_handleToObject(trooper_handle);

        if (trooper)
            trooper->RS_userEvent(TROOPER_AIM_UP, 0, pitch);
    }
}

void OBJaPCslaveGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "apc_laser");
}

// Sets up the trooper at the gun on top of an APC: he is alive, and all parts of his model are at 0.
void OBJaPCturretTrooper::RS_initFromLevel(L3Dobject *l3d_obj, R3Object *gun)
{
    node_names = &apc_turret_trooper_node_names;
    RS_objectSetModelByName(this, RS_modelIsLoaded("grndImpApcMangun") ? "grndImpApcMangun" : "fltImpApcMangun", 0, 0);
    SIMAhandler &model = *this;
    OBJsimpleAI::RS_init(l3d_obj);
    gun_handle = gun->handle;
    dead_time = -1.0f;
    part_values[0] = 0.0f;
    RS_simaSetPart(model, 0, 0.0f);
    part_values[1] = 0.0f;
    RS_simaSetPart(model, 1, 0.0f);
    part_values[2] = 0.0f;
    RS_simaSetPart(model, 2, 0.0f);
    part_values[3] = 0.0f;
    RS_simaSetPart(model, 3, 0.0f);
}

// The trooper at the gun on top of an APC gets a new value for one part of his model, while he is alive; or all of them are passed on.
void OBJaPCturretTrooper::RS_userEvent(unsigned int event, int, float value)
{
    if (event == TROOPER_POSE) {
        SIMAhandler &model = *this;

        RS_simaSetPart(model, 0, part_values[0]);
        RS_simaSetPart(model, 1, part_values[1]);
        RS_simaSetPart(model, 2, part_values[2]);
        RS_simaSetPart(model, 3, part_values[3]);
        RS_simaUpdateModel(model);
    } else if (dead_time < 0.0f) {
        switch (event) {
        case TROOPER_STAND_UP:
            part_values[2] = value;
            RS_simaSetPart(*this, 2, value);
            break;
        case TROOPER_AIM_SIDE:
            part_values[0] = value;
            RS_simaSetPart(*this, 0, value);
            break;
        case TROOPER_AIM_UP:
            part_values[1] = value;
            RS_simaSetPart(*this, 1, value);
            break;
        }
    }
}

// The trooper at the gun on top of an APC is dead: tells the gun, and begins to fall over (OBJaPCturretTrooper::RS_update).
int OBJaPCturretTrooper::RS_destroyObject(Message *message)
{
    RS_destroyed(message);
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    dead_time = 0.0f;
    if (gun_handle != NO_HANDLE) {
        R3Object *gun = RS_handleToObject(gun_handle);

        if (gun)
            gun->RS_userEvent(APC_GUN_STOP, 0, 0.0f);
    }
    return 1;
}

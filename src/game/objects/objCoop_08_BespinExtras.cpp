// The classes OBJbespinBridge, OBJbespinBalloon, OBJbespinBalloonAI, OBJbespinBalloonEngine, OBJbespinBalloonEngineAI and more.

class type_info;
#pragma implementation "OBJbespinBridge"
#pragma implementation "OBJbespinBalloon"
#pragma implementation "OBJbespinBalloonAI"
#pragma implementation "OBJbespinBalloonEngine"
#pragma implementation "OBJbespinBalloonEngineAI"
#pragma implementation "OBJbespinGasPlatform"
#pragma implementation "OBJbespinGasContainer"
#pragma implementation "OBJbespinGasContainerAI"
#pragma implementation "WPNturboLaser"
#pragma implementation "OBJturboLaser"
#pragma implementation "OBJturboLaserAI"
#pragma implementation "OBJbespinPowerGenerator"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "models/model.h"
#include "objects/bespin_balloon.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"

extern const NodeNames bespin_balloon_parts;
extern const NodeNames bespin_gas_platform_parts;
extern const int gas_platform_first_container_nodes[8]; // the nodes of its model for the containers
extern const int gas_platform_second_container_nodes[32];
extern const NodeNames bespin_bridge_parts;
extern const char *balloon_engine_fire_node_names[3]; // the names of the nodes
extern const NodeNames balloon_engine_parts;
extern const LaserParams turbo_laser_params;
extern const SalvoShotParams turbo_laser_shot_params;
extern const float turbo_laser_aim_limit;
extern const NodeNames turbo_laser_parts;

// The fires on the engine of a balloon of Bespin.
const FXPARAM_FireBurst balloon_fire_params = {
    pPrio: 0, pProtected: true, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 26.0f, 0.0f), 30.0f, 1.0f}, lod: {{2200.0f, 3000.0f, 5000.0f}},
    sizeOfPool: 64, numParticlesMin: -1, numParticlesMax: 0, releasePerSecMin: 18.0f, releasePerSecMax: 26.0f, emitSpeedMin: 30.0f,
    emitSpeedMax: 35.0f, animTimeScaleMin: 0.25f, animTimeScaleMax: 0.4f, emitSizeMin: 15.0f, emitSizeMax: 18.0f, sizeGrowMin: 2.0f,
    sizeGrowMax: 5.0f, sizeSquishMin: 0.8f, sizeSquishMax: 1.2f, rotMinDPS: 12, rotMaxDPS: 20, emitRadiusMin: 0.0f, emitRadiusMax: 0.5f,
    emitAngleMin: 2.0f, emitAngleMax: 8.0f, emitOutwardOnly: 0, attached: 1, lightRadius: 0.0f, lightSetting: 0,
    emitterMoveDir: VEC3(0.0f, 0.0f, 0.0f), offsetVector: VEC3(0.0f, 0.0f, 0.0f), enableTint: 0, tint: {{0, 0, 0, 0}, {0, 0, 0, 0}},
};

// Sets up a balloon of Bespin: its AI, its types, its engine and the turrets that are always there.
void OBJbespinBalloonAI::RS_init(L3Dobject *record)
{
    L3DbespinBalloon *l3d_balloon = static_cast<L3DbespinBalloon *>(record);
    int i;

    node_names = &bespin_balloon_parts;
    OBJsimple::l3d_obj = l3d_balloon;
    RS_aiInit(l3d_balloon, AI_SETS_ALL, 0);
    for (i = 0; i < BALLOON_TURRET_COUNT; i++)
        is_turret_destroyed[i] = 0;
    for (i = 0; i < BALLOON_TURRET_COUNT; i++)
        turret_handles[i] = -1;
    turret_count = BALLOON_FAR_TURRET_COUNT;
    RS_objectsCreateAtNodes(turret_handles, l3d_balloon->turret, model_handle, &transform, balloon_turret_nodes,
                            BALLOON_FAR_TURRET_COUNT);
    engine_handle = RS_objectCreateAtNode(l3d_balloon->engine, model_handle, &transform, 6);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a balloon of Bespin for one frame. It is destroyed when its engine is gone. Three of its six turrets are only there while a camera is near; those of
// them that were destroyed don't come back.
void OBJbespinBalloonAI::RS_update()
{
    if (engine_handle != -1 && !RS_handleResolve(engine_handle)) {
        PLAYER *player;
        L3Dobject *engine = RS_l3dFromHandle(static_cast<L3DbespinBalloon *>(AI::l3d_obj)->engine);
        int killer = -1;

        engine_handle = -1;
        if (engine) {
            switch (RS_l3dGetKiller(engine)) {
            case 0:
                player = player_manager->entries[0].player;
                if (player)
                    killer = player->RS_getObject()->WObject::handle;
                break;
            case 1:
                player = player_manager->entries[1].player;
                if (player)
                    killer = player->RS_getObject()->WObject::handle;
                break;
            }
        }
        RS_objectDamageByHandle(WObject::handle, 100000, killer, 0);
        return;
    }

    int i;
    float distance = RS_camerasGetNearestZoomedDistance(&transform.position);
    if (distance < 2000.0f && turret_count < BALLOON_TURRET_COUNT) {
        for (i = BALLOON_FAR_TURRET_COUNT; i < BALLOON_TURRET_COUNT; i++) {
            if (!is_turret_destroyed[i])
                RS_objectsCreateAtNodes(&turret_handles[i], static_cast<L3DbespinBalloon *>(AI::l3d_obj)->turret, model_handle,
                    &transform, &balloon_turret_nodes[i], 1);
        }
        turret_count = i;
    } else if (distance > 2500.0f && turret_count > BALLOON_FAR_TURRET_COUNT) {
        for (i = BALLOON_FAR_TURRET_COUNT; i < BALLOON_TURRET_COUNT; i++) {
            if (turret_handles[i] == -1 || !RS_handleResolve(turret_handles[i]))
                is_turret_destroyed[i] = 1;
            else
                RS_objectRemoveByHandle(turret_handles[i]);
            turret_handles[i] = -1;
        }
        turret_count = BALLOON_FAR_TURRET_COUNT;
    }
}

// Updates the three fires on the engine of a balloon of Bespin: each burns for 5 to 10 seconds and starts again after 5 to 15, or a bit later if
// nobody sees it.
void RS_balloonFiresUpdate(OBJbespinBalloonEngine *engine, float seconds)
{
    for (unsigned int i = 0; i < 3; i++) {
        BalloonFire &fire = engine->fires[i];

        if (fire.effect == -1) {
            fire.time_left -= seconds;
            if (fire.time_left <= 0.0f) {
                Matrix34 matrix;
                Transform transform;

                RS_modelGetNodeMatrix(matrix, engine->model_handle, engine->matrix, fire.node);
                RS_transformFromMtx(&transform, matrix);
                transform.position.u.values[1] -= 10.0f;
                transform.speed = transform.velocity.u.values[0] = transform.velocity.u.values[1] = transform.velocity.u.values[2] = 0.0f;
                if (RS_fxIsSphereVisible(&transform.position, 40.0f, 3000.0f)) {
                    EffectPlace place(&transform);
                    fire.effect = RS_fxSpawnFireBurst(0, &place, &balloon_fire_params, 0, 0, 0.0f);
                    fire.time_left = RS_randIntMax(10) * 0.5f + 5.0f;
                } else
                    fire.time_left = RS_randRange(1.0f, 3.0f);
            }
        } else {
            fire.time_left -= seconds;
            if (fire.time_left <= 0.0f) {
                fire.time_left = RS_randIntMax(20) * 0.5f + 5.0f;
                PDLSystem *system = PDLManager::RS_getPtrById(fire.effect);
                if (system)
                    system->RS_stopEmitting();
                fire.effect = -1;
            }
        }
    }
}

// Sets up a gas platform of Bespin and makes its containers: 8 of one kind and 32 of another one. If the level data wants few of them, 25 of the second
// kind, chosen at random, are removed again.
void OBJbespinGasPlatform::RS_init(L3Dobject *l3d_obj)
{
    L3DbespinGasPlatform *l3d_platform = static_cast<L3DbespinGasPlatform *>(l3d_obj);
    int i;

    node_names = &bespin_gas_platform_parts;
    for (i = 0; i < 8; i++)
        first_container_handles[i] = -1;
    for (i = 0; i < 32; i++)
        second_container_handles[i] = -1;
    RS_simpleObjectInit(this, l3d_platform);
    RS_objectsCreateAtNodes(first_container_handles, l3d_platform->first_container, model_handle, &transform,
                            gas_platform_first_container_nodes, 8);
    RS_objectsCreateAtNodes(second_container_handles, l3d_platform->second_container, model_handle, &transform,
                            gas_platform_second_container_nodes, 32);
    if (l3d_platform->has_few_containers) {
        unsigned char order[32];

        unsigned int k;

        for (k = 0; k < 32; k++)
            order[k] = k;
        for (k = 0; k < 32; k++) {
            int other = RS_randIntMax(31);
            unsigned char number = order[other];
            order[other] = order[k];
            order[k] = number;
        }
        for (k = 7; k < 32; k++) {
            RS_objectRemoveByHandle(second_container_handles[order[k]]);
            second_container_handles[order[k]] = -1;
        }
    }
}

OBJturboLaserAI::OBJturboLaserAI(int type) : OBJturboLaser(type), AIturret(this)
{
}

int OBJturboLaserAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJbespinBridge *OBJbespinBridge::RS_create(int type)
{
    return new OBJbespinBridge(type);
}

// Sets up the bridge of Bespin. It can be a plane that people walk on: three nodes of its model give it.
void OBJbespinBridge::RS_init(L3Dobject *l3d_obj)
{
    L3DbespinBridge *l3d_bridge = static_cast<L3DbespinBridge *>(l3d_obj);

    node_names = &bespin_bridge_parts;
    OBJsimpleAI::RS_init(l3d_bridge);
    if (l3d_bridge->plane != -1) {
        Vec3 a;
        Vec3 b;
        Vec3 c;

        RS_modelGetNodePosition(&a, model_handle, &transform, 0);
        RS_modelGetNodePosition(&b, model_handle, &transform, 1);
        RS_modelGetNodePosition(&c, model_handle, &transform, 2);
        RS_blokePlaneSet(&ai_shared, l3d_bridge->plane, &a, &b, &c, WObject::handle);
    }
}

// The bridge of Bespin is destroyed: so is what the level data names, and then it gets its destroyed model.
int OBJbespinBridge::RS_destroy(Message *message)
{
    L3Dobject *other = RS_l3dObjectFromHandle(static_cast<L3DbespinBridge *>(AI::l3d_obj)->other);

    if (other)
        RS_objectPassOnHit(RS_recordObjectIterFirst(other, 0), 10000, message);
    return OBJsimple::RS_destroy(message);
}

void OBJbespinBridge::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinbridgeHit");
    RS_hitPlaySound(message);
}

int OBJbespinBridge::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinbridgeXplo");
    return 1;
}

// Handles a message for a bridge of Bespin: as all simple objects do.
int OBJbespinBridge::RS_handleMessage(Message *message)
{
    return OBJsimpleAI::RS_handleMessage(message);
}

// Before a balloon of Bespin is made: the level data that its turrets are made from is not for an object of its own. Always returns 0.
int OBJbespinBalloonAI::RS_load(L3Dobject *l3d_obj)
{
    L3Dobject *turret = RS_l3dFromHandle(static_cast<L3DbespinBalloon *>(l3d_obj)->turret);

    if (turret) {
        L3Dcommon *common = turret->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_NEVER_FAR;
    }
    return 0;
}

void OBJbespinBalloon::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinbaloonHit");
    RS_hitPlaySound(message);
}

int OBJbespinBalloon::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinbaloonXplo");
    RS_eventPlayFromHitAtObject(this, message, "bespin_baloon_xplo");
    return 1;
}

OBJbespinBalloonAI *OBJbespinBalloonAI::RS_create(int type)
{
    return new OBJbespinBalloonAI(type);
}

// Deletes a balloon of Bespin, with its turrets and its engine.
void OBJbespinBalloonAI::RS_delete()
{
    for (int i = 0; i < BALLOON_TURRET_COUNT; i++) {
        if (turret_handles[i] != -1 && RS_handleResolve(turret_handles[i]))
            RS_objectRemoveByHandle(turret_handles[i]);
    }
    if (engine_handle != -1 && RS_handleResolve(engine_handle))
        RS_objectRemoveByHandle(engine_handle);
    OBJsimple::RS_delete();
}

int OBJbespinBalloonAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

int OBJbespinBalloonAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

// A balloon of Bespin is destroyed: its turrets are, too, and its cover goes on as a cloth of its own.
int OBJbespinBalloonAI::RS_destroy(Message *message)
{
    for (int i = 0; i < BALLOON_TURRET_COUNT; i++) {
        if (turret_handles[i] != -1)
            RS_objectPassOnHit(turret_handles[i], 100000, message);
    }
    AI::object->RS_destroyed(message);
    OBJballoonCloth::RS_create(GRP_AI)->RS_start(&transform);
    return 0;
}

// Marks the level data so that no object is made of it by itself. Always returns 0.
int OBJbespinBalloonEngineAI::RS_load(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        common->flags |= L3D_COMMON_NEVER_FAR;
    return 0;
}

// Deletes the engine of a balloon, and its fires.
void OBJbespinBalloonEngine::RS_delete()
{
    RS_balloonEngineEndFires(this);
    OBJsimple::RS_delete();
}

// Updates the engine of a balloon for one frame: only its fires.
void OBJbespinBalloonEngine::RS_update()
{
    RS_balloonFiresUpdate(this, frame_seconds);
}

// Ends the fires on the engine of a balloon.
void RS_balloonEngineEndFires(OBJbespinBalloonEngine *engine)
{
    for (unsigned int i = 0; i < 3; i++) {
        PDLManager::RS_remove(engine->fires[i].effect);
        engine->fires[i].effect = -1;
    }
}

void OBJbespinBalloonEngine::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinballoonengineHit");
    RS_hitPlaySound(message);
}

int OBJbespinBalloonEngine::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinballoonengineXplo");
    return 1;
}

OBJbespinBalloonEngineAI *OBJbespinBalloonEngineAI::RS_create(int type)
{
    return new OBJbespinBalloonEngineAI(type);
}

// Sets up the engine of a balloon of Bespin: its AI, its types and its fires.
void OBJbespinBalloonEngineAI::RS_init(L3Dobject *l3d_obj)
{
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    node_names = &balloon_engine_parts;
    RS_balloonEngineInitFires(this);
}

// The fires on the engine of a balloon: none burns yet, and each has a node of the engine's model and a random time until it starts.
void RS_balloonEngineInitFires(OBJbespinBalloonEngine *engine)
{
    for (unsigned int i = 0; i < 3; i++) {
        engine->fires[i].effect = -1;
        engine->fires[i].time_left = RS_randRange(2.0f, 5.0f);
        engine->fires[i].node = RS_modelInstanceFindLocator(engine->model_handle, balloon_engine_fire_node_names[i]);
    }
}

int OBJbespinBalloonEngineAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJbespinGasPlatform *OBJbespinGasPlatform::RS_create(int type)
{
    return new OBJbespinGasPlatform(type);
}

// Deletes a gas platform of Bespin, with the gas containers that stand on it.
void OBJbespinGasPlatform::RS_delete()
{
    for (int i = 0; i < 8; i++) {
        if (first_container_handles[i] != NO_HANDLE)
            RS_objectRemoveByHandle(first_container_handles[i]);
    }
    for (int i = 0; i < 32; i++) {
        if (second_container_handles[i] != NO_HANDLE)
            RS_objectRemoveByHandle(second_container_handles[i]);
    }
    OBJsimple::RS_free();
    delete this;
}

void OBJbespinGasPlatform::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespingasplatformHit");
}

int OBJbespinGasPlatform::RS_destroyed(Message *)
{
    RS_simpleObjectRemoveShadow(this);
    return 1;
}

// Like OBJbespinBalloonEngineAI::RS_load.
int OBJbespinGasContainerAI::RS_load(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        common->flags |= L3D_COMMON_NEVER_FAR;
    return 0;
}

void OBJbespinGasContainer::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespingascontainerHit");
}

int OBJbespinGasContainer::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespingascontainerXplo");
    RS_eventPlayFromHitAtObject(this, message, "bespin_gas_container_xplo");
    return 1;
}

OBJbespinGasContainerAI *OBJbespinGasContainerAI::RS_create(int type)
{
    return new OBJbespinGasContainerAI(type);
}

// Sets up a gas container of Bespin: its AI and its types.
void OBJbespinGasContainerAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_modelInstanceSetFlags(model_handle, 0x100000);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

int OBJbespinGasContainerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Not 0: a player on foot who runs into it takes damage (PLAYERactor::RS_handleCollision).
int OBJbespinGasContainerAI::RS_getCrashDamage()
{
    return 50;
}

void WPNturboLaser::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSalvoSetSettings(&laser, &turbo_laser_params, &turbo_laser_shot_params, &turbo_laser_aim_limit);
}

void OBJturboLaser::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJturboLaser::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJturboLaser::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinturbolaserHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_bespinturbolaserDestroyed(OBJturboLaser *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_bespinturbolaserXplo");
    RS_eventPlayFromHitAtObject(object, message, "bespin_turret_xplo");
    return 1;
}

}

void OBJturboLaserAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// The part without the AI.
static inline void RS_setUpTurboLaser(OBJturboLaser *turret)
{
    turret->node_names = &turbo_laser_parts;
    turret->RS_initWeapon(turret);
    turret->RS_init(1, 2, 0);
    turret->min_pitch = 0.0f;
    turret->max_pitch = 0.7853982f; // 45 degrees
}

// Sets up a turbolaser that has an AI: its weapons, how far it can aim up, and its AI.
void OBJturboLaserAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpTurboLaser(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJturboLaserAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

OBJbespinPowerGenerator *OBJbespinPowerGenerator::RS_create(int type)
{
    return new OBJbespinPowerGenerator(type);
}

// Deletes the power generator of Bespin; its hum stops.
void OBJbespinPowerGenerator::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "bespin_generator_hum");
    OBJsimple::RS_delete();
}

// Sets up the power generator of Bespin; its hum starts.
void OBJbespinPowerGenerator::RS_init(L3Dobject *l3d_obj)
{
    RS_eventTurnOnAtObject(*this, "bespin_generator_hum");
    OBJsimpleAI::RS_init(l3d_obj);
}

void OBJbespinPowerGenerator::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinpowergeneratorHit");
    RS_hitPlaySound(message);
}

int OBJbespinPowerGenerator::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_bespinpowergeneratorXplo");
    RS_eventPlayFromHitAtObject(this, message, "bespin_generator_xplo");
    return 1;
}

// The classes OBJblockadeRunner, OBJblockadeRunnerAI, OBJblockadeRunnerSlaveGunWeapons and OBJblockadeRunnerSlaveGun.

class type_info;
#pragma implementation "OBJblockadeRunner"
#pragma implementation "OBJblockadeRunnerAI"
#pragma implementation "OBJblockadeRunnerSlaveGunWeapons"
#pragma implementation "OBJblockadeRunnerSlaveGun"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/craft_damage.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "levels/level.h"
#include "objects/object.h"
#include "objects/object_table.h"

extern const CraftDamageSettings blockade_runner_damage_settings;
extern const EngineGlows blockade_runner_engine_glows;
extern const LaserParams blockade_runner_gun_laser_params;
extern const SalvoShotParams blockade_runner_gun_shot_params;
extern const float blockade_runner_gun_aim_limit;

extern "C" {

int RS_blockadeRunnerGunUpdate(OBJblockadeRunnerSlaveGun *turret);

OBJblockadeRunnerAI *RS_blockadeRunnerCtorA(int type)
{
    return new OBJblockadeRunnerAI(type);
}

}

// Sets up a blockade runner that the computer controls, with its two turrets.
void OBJblockadeRunnerAI::RS_initFromLevel(void *unk_record)
{
    RS_setUpBlockadeRunner(this);
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    OBJblockadeRunnerSlaveGun *turret = OBJblockadeRunnerSlaveGun::RS_create(priority, 0);
    RS_blockadeRunnerGunInit(turret, unk_record, this);
    gun_handles[0] = turret->WObject::handle;
    turret = OBJblockadeRunnerSlaveGun::RS_create(priority, 1);
    RS_blockadeRunnerGunInit(turret, unk_record, this);
    gun_handles[1] = turret->WObject::handle;
}

// Moves one of its turrets there as well.
static inline void RS_updateGun(OBJblockadeRunnerAI *ship, int gun_handle)
{
    R3Object *object = RS_handleToObject(gun_handle);

    if (object) {
        OBJblockadeRunnerSlaveGun *turret = dynamic_cast<OBJblockadeRunnerSlaveGun *>(object);

        if (!turret)
            return;
        turret->flags |= TRANSFORM_CHANGED;
        turret->transform = ship->transform;
        turret->RS_applyTransform();
        RS_blockadeRunnerGunUpdate(turret);
        turret->RS_updateModel(1);
    }
}

// Updates a blockade runner that the computer controls for one frame: its way, its damage and its engines. Its two turrets stay on it.
void OBJblockadeRunnerAI::RS_update()
{
    int part;

    RS_updateEngine(frame_seconds);
    if (RS_fxGetLevel(&part) != 29)
        RS_fxCraftDamageUpdate(*this, frame_seconds);
    RS_aiUpdate(frame_seconds);
    RS_updateGun(this, gun_handles[0]);
    RS_updateGun(this, gun_handles[1]);
}

// Creates one of the two guns of the blockade runner.
OBJblockadeRunnerSlaveGun *OBJblockadeRunnerSlaveGun::RS_create(int type, int gun)
{
    return new OBJblockadeRunnerSlaveGun(type, gun);
}

extern "C" {

// The settings for the explosions and the debris of a blockade runner that has lost much of its health.
const CraftDamageSettings *RS_fxcdBlockadeRunnerParams(OBJblockadeRunner *ship)
{
    return &blockade_runner_damage_settings;
}

}

const EngineGlows *OBJblockadeRunner::RS_getEngineGlows()
{
    return &blockade_runner_engine_glows;
}

extern "C" {

int RS_blockaderunnerDestroyed(OBJblockadeRunner *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_blockaderunnerXplo");
    RS_eventPlayFromHitAtObject(object, message, "blockade_runner_explo");
    return 1;
}

void RS_blockadeRunnerSetEngineEffect(OBJblockadeRunner *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "blockade_runner_engine");
    else
        RS_eventTurnOffAtObject(*object, "blockade_runner_engine");
}

}

OBJblockadeRunner *RS_blockadeRunnerCtorB(int type)
{
    return new OBJblockadeRunner(type);
}

// A blockade runner is removed from the level.
void OBJblockadeRunner::RS_delete()
{
    RS_setSoundOn(0);
    RS_free();
    delete this;
}

// Sets up a blockade runner: its sound and its values.
void OBJblockadeRunner::RS_init()
{
    RS_setUpBlockadeRunner(this);
}

void OBJblockadeRunner::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

extern "C" {

// Updates the engines of a blockade runner for one frame, and the smoke and sparks of its damage, but not in level 29.
void RS_blockadeRunnerUpdateB(OBJblockadeRunner *runner)
{
    int part;

    runner->RS_updateEngine(frame_seconds);
    if (RS_fxGetLevel(&part) != 29)
        RS_fxCraftDamageUpdate(*runner, frame_seconds);
}

}

// Deletes a blockade runner, with its first gun and its model.
void OBJblockadeRunnerAI::RS_delete()
{
    if (RS_handleToObject(gun_handles[0]))
        RS_objectRemoveByHandle(gun_handles[0]);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

int OBJblockadeRunnerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void OBJblockadeRunnerSlaveGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSalvoSetSettings(&laser, &blockade_runner_gun_laser_params, &blockade_runner_gun_shot_params, &blockade_runner_gun_aim_limit);
}

// A gun that shares the model of the ship or building it is on (model_handle) is removed from the level: the model is not its own, so it stays.
void OBJblockadeRunnerSlaveGun::RS_delete()
{
    RS_weaponsRelease(*this);
    model_handle = 0;
    OBJturret::RS_delete();
    delete this;
}

// Sets up one of the two turrets of a blockade runner: it is a part of the ship's model, and one of them stands on top, the other one below.
void RS_blockadeRunnerGunInit(OBJblockadeRunnerSlaveGun *turret, void *unk_record, OBJblockadeRunner *runner)
{
    turret->runner = runner->WObject::handle;
    if (turret->gun == 0)
        turret->RS_init(15, 16, 0);
    else
        turret->RS_init(17, 18, 0);
    turret->pitch_factor = -1.0f;
    turret->affiliation = runner->affiliation;

    turret->RS_aiInit(unk_record, 0, 0);
    turret->model_handle = runner->model_handle;
    RS_objectTellModelChanged(turret);
    if (turret->gun == 0) {
        RS_turretSetNodes(*turret, 0, 1);
        turret->RS_setPitchLimits(0.0f, 1.3962634f); // 80 degrees
    } else {
        RS_turretSetNodes(*turret, 2, 3);
        turret->RS_setPitchLimits(-1.3962634f, 0.0f);
    }
    turret->RS_initWeapons(runner);
}

extern "C" {

// Updates a turret of a blockade runner for one frame: its weapons and its AI.
int RS_blockadeRunnerGunUpdate(OBJblockadeRunnerSlaveGun *turret)
{
    RS_weaponsUpdate(*turret);
    turret->RS_aiUpdate(frame_seconds);
    turret->RS_updateModel(0);
    return 1;
}

}

void OBJblockadeRunnerSlaveGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "blockade_runner_laser");
}

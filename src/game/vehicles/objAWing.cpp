// The classes OBJaWingAI, OBJaWingLaser, OBJaWingWeapons, OBJaWing and AIMOVEaWing.

class type_info;
#pragma implementation "OBJaWingAI"
#pragma implementation "AIMOVEaWing"
#pragma implementation "OBJaWingWeapons"
#pragma implementation "OBJaWing"
#pragma implementation "OBJaWingLaser"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern int awing_muzzle_order[2]; // {0, 1}: which muzzle to use
extern const LaserParams awing_laser_params;
extern const LaserShotParams awing_laser_shot_params;
extern const float awing_laser_aim_limit;
extern const RocketShotParams awing_rocket_shot_params;
extern const RocketHomingParams awing_rocket_homing_params;
extern const EngineGlows awing_engine_glows;
extern const EngineFlames awing_engine_flames;
extern const ContrailSettings awing_contrail_settings;
extern const DustSettings awing_dust_settings;
extern const NodeNames awing_node_names;

int OBJaWingLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_laserSetMuzzle(this, awing_muzzle_order[next_muzzle]);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, awing_muzzle_order[next_muzzle]);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // both muzzles in order; returns 0 even when both shots were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, awing_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJaWing::OBJaWing(int type)
    : OBJcraft(type), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftContrail(this, 0),
      FXCraftSurfaceDust(this), flap(this, 9)
{
}

int OBJaWing::RS_getPilotCount()
{
    return 1;
}

int OBJaWing::RS_getPilotNode(int pilot)
{
    return 6;
}

void OBJaWingLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJaWingLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJaWingLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    switch (fire_mode) {
    case 1:
        next_muzzle &= ~1;
        break;
    case 2:
        next_muzzle = 0;
        break;
    }
}

// Sets up the weapons of the A-wing and of Slave I: the laser and the rockets.
void OBJaWingWeapons::RS_initWeapons(R3Object *owner)
{
    WPNCtrlLaser &laser = this->laser;

    RS_weaponsSetOwner(this, owner);

    WPNCtrlRocket &rocket = this->rocket;
    RS_laserSetSettings(&laser, &awing_laser_params, &awing_laser_shot_params, &awing_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    rocket.RS_setKind(&awing_rocket_shot_params, &awing_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 6;
}

WPNCtrlBase *OBJaWingWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

unsigned int OBJaWingWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJaWingWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

// Moves part 9 of its model back to 0.
void OBJaWing::RS_resetModelParts()
{
    RS_simaSetPart(*this, 9, 0.0f);
}

const EngineGlows *OBJaWing::RS_getEngineGlows()
{
    return &awing_engine_glows;
}

const EngineFlames *OBJaWing::RS_getEngineFlames()
{
    return &awing_engine_flames;
}

const ContrailSettings *OBJaWing::RS_getContrailSettings()
{
    return &awing_contrail_settings;
}

const DustSettings *OBJaWing::RS_getDustSettings()
{
    return &awing_dust_settings;
}

OBJaWing *OBJaWing::RS_create(int type)
{
    return new OBJaWing(type);
}

void OBJaWing::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up an A-wing: what all ships share, its weapons, its flaps and its sound.
void OBJaWing::RS_init()
{
    OBJcraft::RS_init();
    node_names = &awing_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_setFlapLimits();
    RS_resetParts();
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

// Sets the limits of its flap.
void OBJaWing::RS_setFlapLimits()
{
    flap.RS_setLimits(-1.0f, 1.0f);
}

void OBJaWing::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Moves part 10 of its model back to 0.
void OBJaWing::RS_resetParts()
{
    gun_angle = 0.0f;
    is_gun_angle_changed = 1;
}

// Moves part 10 of its model when its value has changed.
void OBJaWing::RS_poseParts()
{
    if (is_gun_angle_changed) {
        RS_simaSetPart(*this, 10, gun_angle);
        is_gun_angle_changed = 0;
    }
}

// Resets its flaps.
void OBJaWing::RS_resetFlaps()
{
    flap.RS_reset();
}

// Moves its flaps for one frame.
void OBJaWing::RS_updateFlaps()
{
    flap.RS_update(frame_seconds);
}

// Moves the flaps and the model, then updates the weapons, the engine, the contrails and the dust for one frame.
void OBJaWing::RS_update()
{
    RS_updateFlaps();
    RS_poseParts();
    RS_simaUpdateModel(*this);
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJaWing::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_awing_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_awing_laser");
    } else {
        RS_eventPlayAtPlace(sound_object, "awing_missile");
    }
}

extern "C" {

void RS_awingSetEngineEffect(OBJaWing *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_awing_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_awing_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_awing_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_awing_engine");
    }
}

int RS_awingDestroyed(OBJaWing *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_awingXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJaWing::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 200.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 400.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

AIfire *AIMOVEaWing::RS_getMainWeapon()
{
    return &static_cast<OBJaWingAI *>(object)->weapon;
}

OBJaWingAI *OBJaWingAI::RS_create(int type)
{
    return new OBJaWingAI(type);
}

void OBJaWingAI::RS_delete()
{
    RS_free();
    delete this;
}

void OBJaWingAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// The same as OBJaWing::RS_update for the ship itself, then its AI.
void OBJaWingAI::RS_update()
{
    RS_updateFlaps();
    RS_poseParts();
    RS_simaUpdateModel(*this);
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJaWingAI::RS_getMove()
{
    return this;
}

// The classes OBJimperialShuttleAI, OBJimperialShuttleLaser, OBJimperialShuttleRearLaser, OBJimperialShuttleWeapons, OBJimperialShuttle and more.

class type_info;
#pragma implementation "OBJimperialShuttleAI"
#pragma implementation "AIMOVEimperialShuttle"
#pragma implementation "OBJimperialShuttleWeapons"
#pragma implementation "OBJimperialShuttle"
#pragma implementation "OBJimperialShuttleLaser"
#pragma implementation "OBJimperialShuttleRearLaser"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern const int imperial_shuttle_muzzle_order[8]; // {0, 4, 1, 5, 2, 6, 3, 7}: the order of the muzzles
extern int imperial_shuttle_laser_muzzle_order[2]; // {0, 1}: which muzzle to use
extern const LaserParams imperial_shuttle_laser_params;
extern const LaserShotParams imperial_shuttle_laser_shot_params;
extern const float imperial_shuttle_laser_aim_limit;
extern const NodeNames imperial_shuttle_node_names;
extern const EngineGlows imperial_shuttle_engine_glows;
extern const EngineFlames imperial_shuttle_engine_flames;
extern const ContrailSettings imperial_shuttle_contrail_settings;
extern const DustSettings imperial_shuttle_dust_settings;

// Fires a laser with eight muzzles.
int OBJimperialShuttleLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, from each muzzle in turn
        RS_laserSetMuzzle(this, imperial_shuttle_muzzle_order[next_muzzle]);
        next_muzzle = (next_muzzle + 1) & 7;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, imperial_shuttle_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) & 7;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // all muzzles in order; returns 0 even when every shot was fired
        for (unsigned int i = 0; i < 8; i++) {
            RS_laserSetMuzzle(this, imperial_shuttle_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

int OBJimperialShuttleRearLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_laserSetMuzzle(this, imperial_shuttle_laser_muzzle_order[next_muzzle]);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, imperial_shuttle_laser_muzzle_order[next_muzzle]);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // both muzzles in order; returns 0 even when both shots were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, imperial_shuttle_laser_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJimperialShuttle::OBJimperialShuttle(int type)
    : OBJcraft(type), WINGsimple(1, 1.0f, 1.0f), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f),
      FXCraftContrail(this, 0), FXCraftSurfaceDust(this)
{
}

int OBJimperialShuttleAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void OBJimperialShuttleLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJimperialShuttleLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJimperialShuttleLaser::RS_setFireMode(int fire_mode)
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

void OBJimperialShuttleRearLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJimperialShuttleRearLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJimperialShuttleRearLaser::RS_setFireMode(int fire_mode)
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

// Sets up the two lasers of the Imperial shuttle. Both are alike.
void OBJimperialShuttleWeapons::RS_initWeapons(R3Object *owner)
{
    WPNCtrlLaser &laser = this->laser;

    RS_weaponsSetOwner(this, owner);

    RS_laserSetSettings(&laser, &imperial_shuttle_laser_params, &imperial_shuttle_laser_shot_params, &imperial_shuttle_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlLaser &rear_laser = this->rear_laser;
    RS_laserSetSettings(&rear_laser, &imperial_shuttle_laser_params, &imperial_shuttle_laser_shot_params, &imperial_shuttle_laser_aim_limit);
    rear_laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJimperialShuttleWeapons::RS_getWeapon(int index)
{
    switch (index) {
    case 0:
        return &laser;
    case 1:
        return &rear_laser;
    default:
        return 0;
    }
}

unsigned int OBJimperialShuttleWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJimperialShuttleWeapons::RS_fireWeapon(int index)
{
    switch (index) {
    case 0:
        return laser.RS_fire();
    case 1:
        return rear_laser.RS_fire();
    default:
        return 0;
    }
}

void OBJimperialShuttle::RS_poseWings(float position)
{
    RS_simaSetPart(*this, 10, position);
}

// Moves the wings of the imperial shuttle to where they are now: one part of its model.
void OBJimperialShuttle::RS_resetModelParts()
{
    RS_simaSetPart(*this, 10, RS_getWingPosition());
}

OBJimperialShuttle *OBJimperialShuttle::RS_create(int type)
{
    return new OBJimperialShuttle(type);
}

void OBJimperialShuttle::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the imperial shuttle.
void OBJimperialShuttle::RS_init()
{
    OBJcraft::RS_init();
    node_names = &imperial_shuttle_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_resetParts();
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJimperialShuttle::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Moves six parts of its model back to 0.
void OBJimperialShuttle::RS_resetParts()
{
    gun_part_values[0] = 0.0f;
    gun_part_values[1] = 0.0f;
    gun_part_values[2] = 0.0f;
    gun_part_values[3] = 0.0f;
    gun_part_values[4] = 0.0f;
    gun_part_values[5] = 0.0f;
    are_gun_parts_changed = 1;
}

// Moves six parts of its model when their values have changed.
void OBJimperialShuttle::RS_poseParts()
{
    if (are_gun_parts_changed) {
        RS_simaSetPart(*this, 11, gun_part_values[0]);
        RS_simaSetPart(*this, 12, gun_part_values[1]);
        RS_simaSetPart(*this, 13, gun_part_values[2]);
        RS_simaSetPart(*this, 14, gun_part_values[3]);
        RS_simaSetPart(*this, 15, gun_part_values[4]);
        RS_simaSetPart(*this, 16, gun_part_values[5]);
        are_gun_parts_changed = 0;
    }
}

// Moves the wings and the other parts, then the model for one frame.
void OBJimperialShuttle::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_poseParts();
    RS_simaUpdateModel(*this);
}

void OBJimperialShuttle::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

// Plays the sound of the imperial shuttle firing: its laser (weapon 0), which sounds different in cutscenes, or its other weapon, which sounds
// different for a wingman.
void OBJimperialShuttle::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_imperial_shuttle_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_imperial_shuttle_laser");
    } else {
        if (craft_flags & 1)
            RS_eventPlayAtPlace(sound_object, "wingmen_imperial_shuttle_secondary");
        else
            RS_eventPlayAtPlace(sound_object, "imperial_shuttle_secondary");
    }
}

extern "C" {

// Turns the sound of the imperial shuttle's engine on or off. A wingman's and the player's own have the same sound.
void RS_imperialShuttleSetEngineEffect(OBJimperialShuttle *shuttle, int is_on)
{
    if (is_on) {
        if (shuttle->craft_flags & 1)
            RS_eventTurnOnAtObject(*shuttle, "wingmen_imperial_shuttle_engine");
        else
            RS_eventTurnOnAtObject(*shuttle, "wingmen_imperial_shuttle_engine");
    } else {
        if (shuttle->craft_flags & 1)
            RS_eventTurnOffAtObject(*shuttle, "wingmen_imperial_shuttle_engine");
        else
            RS_eventTurnOffAtObject(*shuttle, "wingmen_imperial_shuttle_engine");
    }
}

// The imperial shuttle is destroyed: it explodes, a player's with another effect.
int RS_imperialShuttleDestroyed(OBJimperialShuttle *shuttle, Message *message)
{
    if (shuttle->craft_flags & 1)
        RS_eventPlayFromHitAtObject(shuttle, message, "wingmen_craft_big_xplo");
    else
        RS_eventPlayFromHitAtObject(shuttle, message, "player_craft_big_xplo");
    if (RS_objOwnerPlayerIndex(shuttle) >= 0)
        RS_eventPlayFromHitAtObject(shuttle, message, "VFX_playerCraftXplo");
    else
        RS_eventPlayFromHitAtObject(shuttle, message, "VFX_impshuttleXplo");
    return 1;
}

}

int OBJimperialShuttle::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 100.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 200.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

extern "C" {

void RS_imperialShuttleWingsUpEffect(OBJimperialShuttle *craft)
{
    if (craft->craft_flags & 1)
        RS_eventPlayAtObject(*craft, "wingmen_imperial_shuttle_wings_up");
    else
        RS_eventPlayAtObject(*craft, "imperial_shuttle_wings_up");
}

void RS_imperialShuttleWingsDownEffect(OBJimperialShuttle *craft)
{
    if (craft->craft_flags & 1)
        RS_eventPlayAtObject(*craft, "wingmen_imperial_shuttle_wings_down");
    else
        RS_eventPlayAtObject(*craft, "imperial_shuttle_wings_down");
}

}

WINGbase *AIMOVEimperialShuttle::RS_getWings()
{
    return (OBJimperialShuttle *)object;
}

const EngineGlows *OBJimperialShuttle::RS_getEngineGlows()
{
    return &imperial_shuttle_engine_glows;
}

const EngineFlames *OBJimperialShuttle::RS_getEngineFlames()
{
    return &imperial_shuttle_engine_flames;
}

const ContrailSettings *OBJimperialShuttle::RS_getContrailSettings()
{
    return &imperial_shuttle_contrail_settings;
}

const DustSettings *OBJimperialShuttle::RS_getDustSettings()
{
    return &imperial_shuttle_dust_settings;
}

OBJimperialShuttleAI *OBJimperialShuttleAI::RS_create(int type)
{
    return new OBJimperialShuttleAI(type);
}

void OBJimperialShuttleAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a computer-controlled imperial shuttle: the ship itself, its AI and its weapon.
void OBJimperialShuttleAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Moves the wings, the other parts and the model, then updates its AI.
void OBJimperialShuttleAI::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_poseParts();
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);
}

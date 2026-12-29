// The classes OBJnSFLaser, OBJnSFWeapons and OBJnSF.

class type_info;
#pragma implementation "OBJnSFLaser"
#pragma implementation "OBJnSFWeapons"
#pragma implementation "OBJnSF"

#include "audio/events.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern int nsf_muzzle_order[2]; // {0, 1}: which muzzle to use
extern const LaserParams nsf_laser_params;
extern const LaserShotParams nsf_laser_shot_params;
extern const float nsf_laser_aim_limit;
extern const RocketShotParams nsf_rocket_shot_params;
extern const RocketHomingParams nsf_rocket_homing_params;
extern const NodeNames nsf_node_names;
extern const EngineGlows naboo_starfighter_engine_glows;
extern const EngineFlames nsf_engine_flames;
extern const ContrailSettings nsf_contrail_settings;
extern const DustSettings nsf_dust_settings;

int OBJnSFLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_laserSetMuzzle(this, nsf_muzzle_order[next_muzzle]);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, nsf_muzzle_order[next_muzzle]);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // both muzzles in order; returns 0 even when both shots were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, nsf_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJnSF::OBJnSF(int type)
    : OBJcraft(type), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftContrail(this, 0), FXCraftSurfaceDust(this)
{
}

int OBJnSF::RS_getPilotCount()
{
    return 1;
}

int OBJnSF::RS_getPilotNode(int pilot)
{
    return 7;
}

void OBJnSFLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJnSFLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJnSFLaser::RS_setFireMode(int fire_mode)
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

// Sets up the weapons of the Naboo starfighter: its laser and its rockets, which don't follow a target and jump from side to side.
void OBJnSFWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &nsf_laser_params, &nsf_laser_shot_params, &nsf_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&nsf_rocket_shot_params, &nsf_rocket_homing_params);
    rocket.RS_setMuzzleNode(2);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 6;
}

WPNCtrlBase *OBJnSFWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

unsigned int OBJnSFWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJnSFWeapons::RS_fireWeapon(int index)
{
    switch (index) {
    case 0:
        return laser.RS_fire();
    case 1:
        return rocket.RS_fire();
    default:
        return 0;
    }
}

OBJnSF *OBJnSF::RS_create(int type)
{
    return new OBJnSF(type);
}

void OBJnSF::RS_delete()
{
    RS_free();
    delete this;
}

void OBJnSF::RS_init()
{
    OBJcraft::RS_init();
    node_names = &nsf_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJnSF::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

void OBJnSF::RS_update()
{
}

void OBJnSF::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJnSF::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_nsf1_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_nsf1_laser");
    } else {
        RS_eventPlayAtPlace(sound_object, "nsf1_proton_torpedo");
    }
}

extern "C" {

void RS_nsf1SetEngineEffect(OBJnSF *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_nsf1_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_nsf1_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_nsf1_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_nsf1_engine");
    }
}

}

int OBJnSF::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

int RS_nsfDestroyed(OBJnSF *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_nsfXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

const EngineGlows *OBJnSF::RS_getEngineGlows()
{
    return &naboo_starfighter_engine_glows;
}

const EngineFlames *OBJnSF::RS_getEngineFlames()
{
    return &nsf_engine_flames;
}

const ContrailSettings *OBJnSF::RS_getContrailSettings()
{
    return &nsf_contrail_settings;
}

const DustSettings *OBJnSF::RS_getDustSettings()
{
    return &nsf_dust_settings;
}

// The classes OBJjSFLaser, OBJjSFWeapons and OBJjSF.

class type_info;
#pragma implementation "OBJjSFLaser"
#pragma implementation "OBJjSFWeapons"
#pragma implementation "OBJjSF"

#include "audio/events.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern const int jsf_muzzle_order[4]; // {0, 1, 2, 3}: the order of the muzzles; {2, 0, 3, 1} for the Slave I (slave_muzzle_order)
extern const LaserParams jsf_laser_params;
extern const LaserShotParams jsf_laser_shot_params;
extern const float jsf_laser_aim_limit;
extern const RocketShotParams jsf_rocket_shot_params;
extern const RocketHomingParams jsf_rocket_homing_params;
extern const EngineGlows jedi_starfighter_engine_glows;
extern const EngineFlames jsf_engine_flames;
extern const ContrailSettings jsf_contrail_settings;
extern const DustSettings jsf_dust_settings;
extern const NodeNames jsf_node_names;

// Fires a laser with four muzzles.
int OBJjSFLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, from each muzzle in turn
        RS_laserSetMuzzle(this, jsf_muzzle_order[next_muzzle]);
        next_muzzle = (next_muzzle + 1) & 3;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, jsf_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) & 3;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // all muzzles in order; returns 0 even when every shot was fired
        for (unsigned int i = 0; i < 4; i++) {
            RS_laserSetMuzzle(this, jsf_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJjSF::OBJjSF(int type)
    : OBJcraft(type), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftContrail(this, 0), FXCraftSurfaceDust(this)
{
}

void OBJjSFLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJjSFLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJjSFLaser::RS_setFireMode(int fire_mode)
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

// Sets up the weapons of the JSF: its laser and its rockets, which don't follow a target and fly straight.
void OBJjSFWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &jsf_laser_params, &jsf_laser_shot_params, &jsf_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&jsf_rocket_shot_params, &jsf_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 0;
}

WPNCtrlBase *OBJjSFWeapons::RS_getWeapon(int index)
{
    return index == 1 ? static_cast<WPNCtrlBase *>(&rocket) : &laser;
}

unsigned int OBJjSFWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJjSFWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

const EngineGlows *OBJjSF::RS_getEngineGlows()
{
    return &jedi_starfighter_engine_glows;
}

const EngineFlames *OBJjSF::RS_getEngineFlames()
{
    return &jsf_engine_flames;
}

const ContrailSettings *OBJjSF::RS_getContrailSettings()
{
    return &jsf_contrail_settings;
}

const DustSettings *OBJjSF::RS_getDustSettings()
{
    return &jsf_dust_settings;
}

OBJjSF *OBJjSF::RS_create(int type)
{
    return new OBJjSF(type);
}

void OBJjSF::RS_delete()
{
    RS_free();
    delete this;
}

void OBJjSF::RS_init()
{
    OBJcraft::RS_init();
    node_names = &jsf_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJjSF::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

void OBJjSF::RS_update()
{
}

void OBJjSF::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJjSF::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_jsf_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_jsf_laser");
    }
}

extern "C" {

void RS_jsfSetEngineEffect(OBJjSF *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_jsf_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_jsf_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_jsf_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_jsf_engine");
    }
}

int RS_jsfDestroyed(OBJjSF *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_jsfXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJjSF::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

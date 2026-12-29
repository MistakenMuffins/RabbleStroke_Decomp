// The classes OBJskyHopperLaser, OBJskyHopperWeapons and OBJskyHopper.

class type_info;
#pragma implementation "OBJskyHopperLaser"
#pragma implementation "OBJskyHopperWeapons"
#pragma implementation "OBJskyHopper"

#include "audio/events.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "vehicles/skyhopper_laser.h"
#include "weapons/weapon.h"

extern const LaserParams skyhopper_laser_params;
extern const LaserShotParams skyhopper_laser_shot_params;
extern const float skyhopper_laser_aim_limit;
extern const NodeNames skyhopper_node_names;
extern const EngineGlows sky_hopper_engine_glows;
extern const EngineFlames skyhopper_engine_flames;
extern const ContrailSettings skyhopper_contrail_settings;
extern const DustSettings skyhopper_dust_settings;

OBJskyHopper::OBJskyHopper(int type)
    : OBJcraft(type), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftContrail(this, 0), FXCraftSurfaceDust(this)
{
}

void OBJskyHopperLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJskyHopperLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

// Fires one shot, or one from each of its three muzzles.
int OBJskyHopperLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, from one muzzle after the other
    case 1:
        RS_laserSetMuzzle(this, skyhopper_muzzles[next_muzzle]);
        next_muzzle = (next_muzzle + 1) % 3;
        return RS_projectileFire(this);

    case 2: // all three muzzles; returns 0 even when all shots were fired
        for (unsigned int i = 0; i < 3; i++) {
            RS_laserSetMuzzle(this, skyhopper_muzzles[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

void OBJskyHopperLaser::RS_setFireMode(int fire_mode)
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

void OBJskyHopperWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &skyhopper_laser_params, &skyhopper_laser_shot_params, &skyhopper_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJskyHopperWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJskyHopperWeapons::RS_getWeaponCount()
{
    return 1;
}

// Fires its laser, the only weapon.
int OBJskyHopperWeapons::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return RS_fireSkyHopperLaser(&laser);
}

OBJskyHopper *OBJskyHopper::RS_create(int type)
{
    return new OBJskyHopper(type);
}

void OBJskyHopper::RS_delete()
{
    RS_free();
    delete this;
}

void OBJskyHopper::RS_init()
{
    OBJcraft::RS_init();
    node_names = &skyhopper_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJskyHopper::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

void OBJskyHopper::RS_update()
{
}

void OBJskyHopper::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJskyHopper::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_t16_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_t16_laser");
    }
}

extern "C" {

void RS_wingmenT16SetEngineEffect(OBJskyHopper *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "wingmen_t16_engine");
    else
        RS_eventTurnOffAtObject(*object, "wingmen_t16_engine");
}

int RS_skyhopperDestroyed(OBJskyHopper *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_skyhopperXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJskyHopper::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

const EngineGlows *OBJskyHopper::RS_getEngineGlows()
{
    return &sky_hopper_engine_glows;
}

const EngineFlames *OBJskyHopper::RS_getEngineFlames()
{
    return &skyhopper_engine_flames;
}

const ContrailSettings *OBJskyHopper::RS_getContrailSettings()
{
    return &skyhopper_contrail_settings;
}

const DustSettings *OBJskyHopper::RS_getDustSettings()
{
    return &skyhopper_dust_settings;
}

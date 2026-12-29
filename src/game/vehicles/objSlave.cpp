// The classes OBJslaveLaser, OBJslaveWeapons and OBJslave.

class type_info;
#pragma implementation "OBJslaveLaser"
#pragma implementation "OBJslaveWeapons"
#pragma implementation "OBJslave"

#include "audio/events.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "math/angle.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern const int slave_muzzle_order[4]; // {0, 1, 2, 3}: the order of the muzzles; {2, 0, 3, 1} for the Slave I (slave_muzzle_order)
extern const LaserParams slave_laser_params;
extern const LaserShotParams slave_laser_shot_params;
extern const float slave_laser_aim_limit;
extern const RocketShotParams slave_rocket_shot_params;
extern const RocketHomingParams slave_rocket_homing_params;
extern const DustSettings slave_dust_settings;
extern const NodeNames slave1_node_names;
extern const EngineGlows slave1_engine_glows;
extern const EngineFlames slave_engine_flames;

// Fires a laser with four muzzles.
int OBJslaveLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, from each muzzle in turn
        RS_laserSetMuzzle(this, slave_muzzle_order[next_muzzle]);
        next_muzzle = (next_muzzle + 1) & 3;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, slave_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) & 3;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // all muzzles in order; returns 0 even when every shot was fired
        for (unsigned int i = 0; i < 4; i++) {
            RS_laserSetMuzzle(this, slave_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJslave::OBJslave(int type)
    : OBJcraft(type), WINGsimple(1, 1.2f, 1.2f), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f),
      FXCraftSurfaceDust(this), flap_1(this, 16), flap_2(this, 17), flap_3(this, 14, 15)
{
}

int OBJslave::RS_getPilotCount()
{
    return 1;
}

int OBJslave::RS_getPilotNode(int pilot)
{
    return 11;
}

void OBJslaveLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJslaveLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJslaveLaser::RS_setFireMode(int fire_mode)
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
void OBJslaveWeapons::RS_initWeapons(R3Object *owner)
{
    WPNCtrlLaser &laser = this->laser;

    RS_weaponsSetOwner(this, owner);

    WPNCtrlRocket &rocket = this->rocket;
    RS_laserSetSettings(&laser, &slave_laser_params, &slave_laser_shot_params, &slave_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    rocket.RS_setKind(&slave_rocket_shot_params, &slave_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 6;
}

WPNCtrlBase *OBJslaveWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

unsigned int OBJslaveWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJslaveWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

const DustSettings *OBJslave::RS_getDustSettings()
{
    return &slave_dust_settings;
}

// Turns the part of the ship's model that holds its wings by up to a quarter of a circle.
void OBJslave::RS_poseWings(float position)
{
    RS_simaSetPart(*this, 18, position * 1.5707963267948966f);
}

// Moves the part of its model that its wings turn with.
void OBJslave::RS_resetModelParts()
{
    RS_simaSetPart(*this, 18, RS_getWingPosition() * 1.57079637f);
}

OBJslave *OBJslave::RS_create(int type)
{
    return new OBJslave(type);
}

void OBJslave::RS_delete()
{
    RS_free();
    delete this;
}

void OBJslave::RS_init()
{
    OBJcraft::RS_init();
    node_names = &slave1_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_setFlapLimits();
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

// Sets the limits of Slave I's flaps.
void OBJslave::RS_setFlapLimits()
{
    FLAPsimple &flap_1 = this->flap_1;
    flap_1.first_limit = 0.0f;
    flap_1.second_limit = RS_toRadians(-70.0154419f);

    FLAPsimple &flap_2 = this->flap_2;
    flap_2.first_limit = 0.0f;
    flap_2.second_limit = RS_toRadians(-70.0154419f);

    FLAPsimple &flap_3 = this->flap_3;
    flap_3.first_limit = 0.0f;
    flap_3.second_limit = -RS_toRadians(90.0f);
    flap_3.start_value = -RS_toRadians(90.0f);
}

void OBJslave::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Resets its flaps.
void OBJslave::RS_resetFlaps()
{
    flap_1.RS_reset();
    flap_2.RS_reset();
    flap_3.RS_reset();
}

// Moves its flaps for one frame.
void OBJslave::RS_updateFlaps()
{
    flap_1.RS_update(frame_seconds);
    flap_2.RS_update(frame_seconds);
    flap_3.RS_update(frame_seconds);
}

// Moves the wings, the flaps and the model.
void OBJslave::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_updateFlaps();
    RS_simaUpdateModel(*this);
}

void OBJslave::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

extern "C" {

void RS_slave1SetEngineEffect(OBJslave *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_slave1_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_slave1_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_slave1_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_slave1_engine");
    }
}

}

int OBJslave::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 150.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 300.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

void OBJslave::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_slave1_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_slave1_laser");
    } else {
        RS_eventPlayAtPlace(sound_object, "slave1_missile");
    }
}

extern "C" {

int RS_slave1Destroyed(OBJslave *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_slave1Xplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

const EngineGlows *OBJslave::RS_getEngineGlows()
{
    return &slave1_engine_glows;
}

const EngineFlames *OBJslave::RS_getEngineFlames()
{
    return &slave_engine_flames;
}

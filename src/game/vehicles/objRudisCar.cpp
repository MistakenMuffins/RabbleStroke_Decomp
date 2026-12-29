// The classes OBJrudisCarLaser, OBJrudisCarWeapons and OBJrudisCar.

class type_info;
#pragma implementation "OBJrudisCarLaser"
#pragma implementation "OBJrudisCarWeapons"
#pragma implementation "OBJrudisCar"

#include "audio/events.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"

extern const int rudis_car_muzzle_order[4]; // {0, 3, 2, 1}: the order of the muzzles
extern const LaserParams rudis_car_laser_params;
extern const LaserShotParams rudis_car_laser_shot_params;
extern const float rudis_car_laser_aim_limit;
extern const RocketShotParams rudis_car_rocket_params;
extern const RocketHomingParams rudis_car_rocket_homing_params;
extern const NodeNames rudis_car_node_names;
extern const EngineGlows rudis_car_engine_glows;
extern const EngineFlames rudis_car_engine_flames;
extern const ContrailSettings rudis_car_contrail_settings;

// Fires a laser with four muzzles, unless the ship's wings are not open.
int OBJrudisCarLaser::RS_fire()
{
    if (!wings || wings->RS_areWingsOpen()) {
        switch (fire_mode) {
        case 0: // one shot, from each muzzle in turn
            RS_laserSetMuzzle(this, rudis_car_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) & 3;
            return RS_projectileFire(this);

        case 1: // two shots, starting from the next muzzle
            for (unsigned int i = 0; i < 2; i++) {
                RS_laserSetMuzzle(this, rudis_car_muzzle_order[next_muzzle]);
                next_muzzle = (next_muzzle + 1) & 3;
                if (!RS_projectileFire(this))
                    return 0;
            }
            return 1;

        case 2: // all muzzles in order; returns 0 even when every shot was fired
            for (unsigned int i = 0; i < 4; i++) {
                RS_laserSetMuzzle(this, rudis_car_muzzle_order[i]);
                if (!RS_projectileFire(this))
                    return 0;
            }
            break;
        }
    }
    return 0;
}

OBJrudisCar::OBJrudisCar(int type)
    : OBJcraft(type), SIMAhandler(this), WINGsimple(1, 0.9f, 0.9f), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f),
      FXCraftContrail(this, 0)
{
}

// Also finds the wings: they have to be open to fire.
void OBJrudisCarLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    wings = dynamic_cast<WINGbase *>(owner);
    RS_resetSettings(0);
}

void OBJrudisCarLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJrudisCarLaser::RS_setFireMode(int fire_mode)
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

// Sets up the weapons of a car of the Rudis: the laser and the rockets.
void OBJrudisCarWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    WPNCtrlRocket &rocket = this->rocket;
    const float no_turning = 0.0f; // the turn_speed of rockets that fly straight

    RS_laserSetSettings(&laser, &rudis_car_laser_params, &rudis_car_laser_shot_params, &rudis_car_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    rocket.RS_setKind(&rudis_car_rocket_params, &rudis_car_rocket_homing_params);
    if (rocket.homing.turn_speed > no_turning)
        rocket.is_unguided = 0;
    rocket.flight_pattern = 4;
}

WPNCtrlBase *OBJrudisCarWeapons::RS_getWeapon(int index)
{
    switch (index) {
    case 0:
        return &laser;
    case 1:
        return &rocket;
    default:
        return 0;
    }
}

unsigned int OBJrudisCarWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJrudisCarWeapons::RS_fireWeapon(int index)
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

// Moves the wings of a car of the Rudis: three parts of its model.
void OBJrudisCar::RS_resetModelParts()
{
    RS_simaSetPart(*this, 24, RS_getWingPosition());
    RS_simaSetPart(*this, 26, 1.0f - RS_getWingPosition());
    RS_simaSetPart(*this, 25, 0.0f);
}

// Turns the two parts of the ship's model that are its wings.
void OBJrudisCar::RS_poseWings(float position)
{
    RS_simaSetPart(*this, 24, position);
    RS_simaSetPart(*this, 26, position);
}

// Sets up a car of the Rudis: what all ships share, its weapons and its sound.
void OBJrudisCar::RS_init()
{
    OBJcraft::RS_init();
    node_names = &rudis_car_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_REFLECTION | DRAW_ENGINES);
    RS_setSoundOn(1);
    unk_330 = 0.0f;
}

void OBJrudisCar::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

void OBJrudisCar::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_rudimobil_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_rudimobil_laser");
    }
}

extern "C" {

void RS_rudimobilSetEngineEffect(OBJrudisCar *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_rudimobil_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_rudimobil_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_rudimobil_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_rudimobil_engine");
    }
}

int RS_rudimobilDestroyed(OBJrudisCar *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_xwingXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJrudisCar::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

const EngineGlows *OBJrudisCar::RS_getEngineGlows()
{
    return &rudis_car_engine_glows;
}

const EngineFlames *OBJrudisCar::RS_getEngineFlames()
{
    return &rudis_car_engine_flames;
}

const ContrailSettings *OBJrudisCar::RS_getContrailSettings()
{
    return &rudis_car_contrail_settings;
}

// Its wings, one part of the model and the model itself.
void OBJrudisCar::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_simaSetPart(*this, 25, unk_330);
    RS_simaUpdateModel(*this);
}

// Updates the weapons, the engine and the contrails for one frame.
void OBJrudisCar::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
}

void OBJrudisCar::RS_delete()
{
    RS_free();
    delete this;
}

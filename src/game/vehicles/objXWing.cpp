// The classes OBJxWingAI, OBJxWingLaser, OBJxWingWeapons, OBJxWing and AIMOVExWing.

class type_info;
#pragma implementation "OBJxWingAI"
#pragma implementation "AIMOVExWing"
#pragma implementation "OBJxWingWeapons"
#pragma implementation "OBJxWing"
#pragma implementation "OBJxWingLaser"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern const int laser_muzzle_order[4]; // {0, 3, 2, 1}: the order of the muzzles
extern const LaserParams xwing_laser_params;
extern const LaserShotParams xwing_laser_shot_params;
extern const float xwing_laser_aim_limit;
extern const RocketShotParams xwing_rocket_params;
extern const RocketHomingParams xwing_rocket_homing_params;
extern const NodeNames xwing_node_names;
extern const EngineGlows xwing_engine_glows;
extern const EngineFlames xwing_engine_flames;
extern const ContrailSettings xwing_contrail_settings;
extern const DustSettings xwing_dust_settings;

// Fires a laser with four muzzles, unless the ship's wings are not open.
int OBJxWingLaser::RS_fire()
{
    if (!wings || wings->RS_areWingsOpen()) {
        switch (fire_mode) {
        case 0: // one shot, from each muzzle in turn
            RS_laserSetMuzzle(this, laser_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) & 3;
            return RS_projectileFire(this);

        case 1: // two shots, starting from the next muzzle
            for (unsigned int i = 0; i < 2; i++) {
                RS_laserSetMuzzle(this, laser_muzzle_order[next_muzzle]);
                next_muzzle = (next_muzzle + 1) & 3;
                if (!RS_projectileFire(this))
                    return 0;
            }
            return 1;

        case 2: // all muzzles in order; returns 0 even when every shot was fired
            for (unsigned int i = 0; i < 4; i++) {
                RS_laserSetMuzzle(this, laser_muzzle_order[i]);
                if (!RS_projectileFire(this))
                    return 0;
            }
            break;
        }
    }
    return 0;
}

OBJxWing::OBJxWing(int type)
    : OBJcraft(type), WINGsimple(1, 0.9f, 0.9f), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f),
      FXCraftContrail(this, 0), FXCraftSurfaceDust(this)
{
}

int OBJxWing::RS_getPilotCount()
{
    return 1;
}

int OBJxWing::RS_getPilotNode(int pilot)
{
    return 10;
}

// Also finds the wings: they have to be open to fire.
void OBJxWingLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    wings = dynamic_cast<WINGbase *>(owner);
    RS_resetSettings(0);
}

void OBJxWingLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJxWingLaser::RS_setFireMode(int fire_mode)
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

// Sets up the X-wing's weapons: the laser and the rockets. They only fire while the wings are open.
void OBJxWingWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &xwing_laser_params, &xwing_laser_shot_params, &xwing_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&xwing_rocket_params, &xwing_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 4;

    wings = dynamic_cast<WINGbase *>(owner);
}

WPNCtrlBase *OBJxWingWeapons::RS_getWeapon(int index)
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

unsigned int OBJxWingWeapons::RS_getWeaponCount()
{
    return 2;
}

// Fires one of the two weapons, but only while the wings are open.
int OBJxWingWeapons::RS_fireWeapon(int index)
{
    if (!wings || wings->RS_areWingsOpen()) {
        switch (index) {
        case 0:
            return laser.RS_fire();
        case 1:
            return rocket.RS_fire();
        }
    }
    return 0;
}

void OBJxWing::RS_poseWings(float position)
{
    RS_simaSetPart(*this, 31, position);
}

// Moves the wings of an X-wing to where they are now: one part of its model.
void OBJxWing::RS_resetModelParts()
{
    RS_simaSetPart(*this, 31, RS_getWingPosition());
}

// Sets up an X-wing: the shared version, its weapons, then its sound part (RS_setSoundOn with 1; OBJaWing::RS_free undoes that).
void OBJxWing::RS_init()
{
    OBJcraft::RS_init();
    node_names = &xwing_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_REFLECTION | DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJxWing::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

void OBJxWing::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_xwing_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_xwing_laser");
    } else {
        RS_eventPlayAtPlace(sound_object, "xwing_protontorpedo");
    }
}

extern "C" {

void RS_xwingSetEngineEffect(OBJxWing *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_xwing_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_xwing_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_xwing_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_xwing_engine");
    }
}

int RS_xwingDestroyed(OBJxWing *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_xwingXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJxWing::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

extern "C" {

void RS_xwingOpenFoilEffect(OBJxWing *craft)
{
    if (craft->craft_flags & 1)
        RS_eventPlayAtObject(*craft, "wingmen_xwing_open_foil");
    else
        RS_eventPlayAtObject(*craft, "xwing_open_foil");
}

void RS_xwingCloseFoilEffect(OBJxWing *craft)
{
    if (craft->craft_flags & 1)
        RS_eventPlayAtObject(*craft, "wingmen_xwing_close_foil");
    else
        RS_eventPlayAtObject(*craft, "xwing_close_foil");
}

}

const EngineGlows *OBJxWing::RS_getEngineGlows()
{
    return &xwing_engine_glows;
}

const EngineFlames *OBJxWing::RS_getEngineFlames()
{
    return &xwing_engine_flames;
}

const ContrailSettings *OBJxWing::RS_getContrailSettings()
{
    return &xwing_contrail_settings;
}

const DustSettings *OBJxWing::RS_getDustSettings()
{
    return &xwing_dust_settings;
}

// Moves the wings and then the model for one frame.
void OBJxWing::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_simaUpdateModel(*this);
}

void OBJxWing::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

OBJxWing *OBJxWing::RS_create(int type)
{
    return new OBJxWing(type);
}

void OBJxWing::RS_delete()
{
    RS_free();
    delete this;
}

// The wings of an X-wing that the computer flies.
WINGbase *AIMOVExWing::RS_getWings()
{
    return static_cast<OBJxWing *>(object);
}

AIfire *AIMOVExWing::RS_getMainWeapon()
{
    return &static_cast<OBJxWingAI *>(object)->weapon;
}

OBJxWingAI *OBJxWingAI::RS_create(int type)
{
    return new OBJxWingAI(type);
}

void OBJxWingAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up an X-wing that the game flies: its AI and its weapon.
void OBJxWingAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, l3d_obj, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Moves the wings and the model, then updates its AI.
void OBJxWingAI::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJxWingAI::RS_getMove()
{
    return this;
}

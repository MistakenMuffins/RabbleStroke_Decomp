// The classes OBJbWingAI, OBJbWingLaser, OBJbWingWeapons, OBJbWing, AIMOVEbWing and more.

class type_info;
#pragma implementation "OBJbWingAI"
#pragma implementation "AIMOVEbWing"
#pragma implementation "OBJbWingWeapons"
#pragma implementation "OBJbWing"
#pragma implementation "OBJbWingLaser"
#pragma implementation "WINGbase"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern const int bwing_muzzle_order[3]; // {0, 1, 2}: which muzzle to use
extern const LaserParams bwing_laser_params;
extern const LaserShotParams bwing_laser_shot_params;
extern const float bwing_laser_aim_limit;
extern const LaserParams bwing_ion_laser_params;
extern const SalvoShotParams bwing_ion_shot_params;
extern const float bwing_ion_aim_limit;
extern const RocketShotParams bwing_rocket_shot_params;
extern const RocketHomingParams bwing_rocket_homing_params;
extern const EngineGlows bwing_engine_glows;
extern const EngineFlames bwing_engine_flames;
extern const DustSettings bwing_dust_settings;
extern const NodeNames bwing_node_names;

// Fires a laser with three muzzles, unless the ship's wings are not open.
int OBJbWingLaser::RS_fire()
{
    if (!wings || wings->RS_areWingsOpen()) {
        switch (fire_mode) {
        case 0: // one shot, from each muzzle in turn
            RS_laserSetMuzzle(this, bwing_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) % 3;
            return RS_projectileFire(this);

        case 1: // two shots, starting from the next muzzle
            for (unsigned int i = 0; i < 2; i++) {
                RS_laserSetMuzzle(this, bwing_muzzle_order[next_muzzle]);
                next_muzzle = (next_muzzle + 1) % 3;
                if (!RS_projectileFire(this))
                    return 0;
            }
            return 1;

        case 2: // all muzzles in order; returns 0 even when every shot was fired
            for (unsigned int i = 0; i < 3; i++) {
                RS_laserSetMuzzle(this, bwing_muzzle_order[i]);
                if (!RS_projectileFire(this))
                    return 0;
            }
            break;
        }
    }
    return 0;
}

OBJbWing *OBJbWing::RS_create(int type)
{
    return new OBJbWing(type);
}

// Constructor of the B-wing's weapons. The TIE Hunter has the same.
OBJbWingWeapons::OBJbWingWeapons() : laser(this, 0), ion(this, 2, 3, bwing_ion_muzzles), rocket(this, 1, 2, bwing_rocket_ports)
{
}

int OBJbWing::RS_getPilotCount()
{
    return 1;
}

int OBJbWing::RS_getPilotNode(int pilot)
{
    return 12;
}

OBJbWingAI::OBJbWingAI(int type) : OBJbWing(type), AIMOVEbWing(this)
{
}

// Also finds the wings: they have to be open to fire.
void OBJbWingLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    wings = dynamic_cast<WINGbase *>(owner);
    RS_resetSettings(0);
}

void OBJbWingLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJbWingLaser::RS_setFireMode(int fire_mode)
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

// Sets up the weapons of the B-wing and of the TIE Hunter: the laser, the ion cannon and the rockets. They only fire while the wings are open.
void OBJbWingWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &bwing_laser_params, &bwing_laser_shot_params, &bwing_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlSalvoLaser &ion = this->ion;
    RS_laserSalvoSetSettings(&ion, &bwing_ion_laser_params, &bwing_ion_shot_params, &bwing_ion_aim_limit);
    ion.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&bwing_rocket_shot_params, &bwing_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 1;

    wings = dynamic_cast<WINGbase *>(owner);
}

WPNCtrlBase *OBJbWingWeapons::RS_getWeapon(int index)
{
    switch (index) {
    case 0:
        return &laser;
    case 1:
        return &rocket;
    case 2:
        return &ion;
    default:
        return 0;
    }
}

unsigned int OBJbWingWeapons::RS_getWeaponCount()
{
    return 3;
}

// Fires one of the three weapons, but only while the wings are open.
int OBJbWingWeapons::RS_fireWeapon(int index)
{
    if (!wings || wings->RS_areWingsOpen()) {
        switch (index) {
        case 0:
            return laser.RS_fire();
        case 1:
            return rocket.RS_fire();
        case 2:
            return ion.RS_fire();
        }
    }
    return 0;
}

const EngineGlows *OBJbWing::RS_getEngineGlows()
{
    return &bwing_engine_glows;
}

const EngineFlames *OBJbWing::RS_getEngineFlames()
{
    return &bwing_engine_flames;
}

const DustSettings *OBJbWing::RS_getDustSettings()
{
    return &bwing_dust_settings;
}

// Turns the two parts of the ship's model that are its wings.
void OBJbWing::RS_poseWings(float position)
{
    RS_simaSetPart(*this, 13, position);
    RS_simaSetPart(*this, 14, position);
}

// Turns the two flaps of a B-wing's model to where its wings are.
void OBJbWing::RS_resetModelParts()
{
    RS_simaSetPart(*this, 13, RS_getWingPosition());
    RS_simaSetPart(*this, 14, RS_getWingPosition());
}

void OBJbWing::RS_delete()
{
    RS_free();
    delete this;
}

void OBJbWing::RS_init()
{
    OBJcraft::RS_init();
    node_names = &bwing_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJbWing::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Moves the wings and then the model for one frame.
void OBJbWing::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_simaUpdateModel(*this);
}

void OBJbWing::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

extern "C" {

// Plays the sound of a B-wing firing one of its three weapons: its laser (0), its torpedoes (1) or its ion cannon (2). Each sounds different in cutscenes.
void RS_bwingPlayWeaponSound(OBJbWing *craft, unsigned int weapon, void *sound_object)
{
    switch (weapon) {
    case 0:
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_bwing_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_bwing_laser");
        break;
    case 1:
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "player_bwing_proton_torpedo_ext");
        else
            RS_eventPlayAtPlace(sound_object, "bwing_proton_torpedo");
        break;
    case 2:
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "player_bwing_ion_fire_ext");
        else
            RS_eventPlayAtPlace(sound_object, "bwing_ion_fire");
        break;
    }
}

void RS_bwingSetEngineEffect(OBJbWing *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_bwing_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_bwing_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_bwing_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_bwing_engine");
    }
}

void RS_bwingOpenFoilEffect(OBJbWing *craft)
{
    if (craft->craft_flags & 1)
        RS_eventPlayAtObject(*craft, "wingmen_bwing_open_foil");
    else
        RS_eventPlayAtObject(*craft, "bwing_open_foil");
}

void RS_bwingCloseFoilEffect(OBJbWing *craft)
{
    if (craft->craft_flags & 1)
        RS_eventPlayAtObject(*craft, "wingmen_bwing_close_foil");
    else
        RS_eventPlayAtObject(*craft, "bwing_close_foil");
}

int RS_bwingDestroyed(OBJbWing *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_bwingXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJbWing::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

// The wings of a B-wing that the computer flies, or 0 without an object.
WINGbase *AIMOVEbWing::RS_getWings()
{
    return static_cast<OBJbWing *>(object);
}

AIfire *AIMOVEbWing::RS_getMainWeapon()
{
    return &static_cast<OBJbWingAI *>(object)->weapon;
}

OBJbWingAI *OBJbWingAI::RS_create(int type)
{
    return new OBJbWingAI(type);
}

void OBJbWingAI::RS_delete()
{
    RS_free();
    delete this;
}

void OBJbWingAI::RS_initFromLevel(void *unk_record)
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

// Moves the wings and the model, then updates its AI.
void OBJbWingAI::RS_update()
{
    RS_updateWings(frame_seconds);
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJbWingAI::RS_getMove()
{
    return this;
}

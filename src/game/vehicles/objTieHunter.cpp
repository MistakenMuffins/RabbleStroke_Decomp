// The classes OBJtieHunterLaser, OBJtieHunterWeapons, OBJtieHunter and OBJtieHunterAI.

class type_info;
#pragma implementation "OBJtieHunterLaser"
#pragma implementation "OBJtieHunterWeapons"
#pragma implementation "OBJtieHunter"
#pragma implementation "OBJtieHunterAI"
#pragma implementation "OBJtieCraft"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "vehicles/hangar_craft.h"

extern const int tiehunter_muzzle_order[3]; // {0, 1, 2}: which muzzle to use
extern const LaserParams tiehunter_laser_params;
extern const LaserShotParams tiehunter_laser_shot_params;
extern const float tiehunter_laser_aim_limit;
extern const LaserParams tiehunter_ion_laser_params;
extern const SalvoShotParams tiehunter_ion_shot_params;
extern const float tiehunter_ion_aim_limit;
extern const RocketShotParams tiehunter_rocket_shot_params;
extern const RocketHomingParams tiehunter_rocket_homing_params;
extern const EngineGlows tie_hunter_engine_glows;
extern const EngineFlames tie_hunter_engine_flames;
extern const DustSettings tie_hunter_dust_settings;
extern const NodeNames tie_hunter_node_names;

// Fires a laser with three muzzles, unless the ship's wings are not open.
int OBJtieHunterLaser::RS_fire()
{
    if (!wings || wings->RS_areWingsOpen()) {
        switch (fire_mode) {
        case 0: // one shot, from each muzzle in turn
            RS_laserSetMuzzle(this, tiehunter_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) % 3;
            return RS_projectileFire(this);

        case 1: // two shots, starting from the next muzzle
            for (unsigned int i = 0; i < 2; i++) {
                RS_laserSetMuzzle(this, tiehunter_muzzle_order[next_muzzle]);
                next_muzzle = (next_muzzle + 1) % 3;
                if (!RS_projectileFire(this))
                    return 0;
            }
            return 1;

        case 2: // all muzzles in order; returns 0 even when every shot was fired
            for (unsigned int i = 0; i < 3; i++) {
                RS_laserSetMuzzle(this, tiehunter_muzzle_order[i]);
                if (!RS_projectileFire(this))
                    return 0;
            }
            break;
        }
    }
    return 0;
}

OBJtieHunter *OBJtieHunter::RS_create(int type)
{
    return new OBJtieHunter(type);
}

// Constructor of the B-wing's weapons. The TIE Hunter has the same.
OBJtieHunterWeapons::OBJtieHunterWeapons() : laser(this, 0), ion(this, 2, 3, tie_hunter_ion_muzzles), rocket(this, 1, 2, tie_hunter_rocket_ports)
{
}

int OBJtieHunterAI::RS_destroyObject(Message *message)
{
    return RS_destroyed(message) == 0;
}

// Also finds the wings: they have to be open to fire.
void OBJtieHunterLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    wings = dynamic_cast<WINGbase *>(owner);
    RS_resetSettings(0);
}

void OBJtieHunterLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJtieHunterLaser::RS_setFireMode(int fire_mode)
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
void OBJtieHunterWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &tiehunter_laser_params, &tiehunter_laser_shot_params, &tiehunter_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlSalvoLaser &ion = this->ion;
    RS_laserSalvoSetSettings(&ion, &tiehunter_ion_laser_params, &tiehunter_ion_shot_params, &tiehunter_ion_aim_limit);
    ion.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&tiehunter_rocket_shot_params, &tiehunter_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 5;

    wings = dynamic_cast<WINGbase *>(owner);
}

WPNCtrlBase *OBJtieHunterWeapons::RS_getWeapon(int index)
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

unsigned int OBJtieHunterWeapons::RS_getWeaponCount()
{
    return 3;
}

// Fires one of the three weapons, but only while the wings are open.
int OBJtieHunterWeapons::RS_fireWeapon(int index)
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

const EngineGlows *OBJtieHunter::RS_getEngineGlows()
{
    return &tie_hunter_engine_glows;
}

const EngineFlames *OBJtieHunter::RS_getEngineFlames()
{
    return &tie_hunter_engine_flames;
}

void OBJtieHunter::RS_poseWings(float position)
{
    RS_simaSetPart(*this, 4, position);
}

// Moves the wings of a TIE Hunter's model to where they are now.
void OBJtieHunter::RS_resetModelParts()
{
    RS_simaSetPart(*this, 4, RS_getWingPosition());
}

const DustSettings *OBJtieHunter::RS_getDustSettings()
{
    return &tie_hunter_dust_settings;
}

// Switches the ship's sound off, releases what it holds and deletes it.
void OBJtieHunter::RS_delete()
{
    RS_setSoundOn(0);
    RS_free();
    delete this;
}

// Sets up a TIE Hunter: the version that all TIEs share, its weapons, then its sound, except in the hangars. The version of
// the TIEs that can't open their wings is in OBJtieFighter::RS_init.
void OBJtieHunter::RS_init()
{
    OBJtieCraft__RS_init(this);
    node_names = &tie_hunter_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES | DRAW_ENGINES);

    int level = RS_levelHistoryGet(0, 0);
    if (level < LEVEL_NUMBER_HANGAR_CALAMARI || level > LEVEL_NUMBER_HANGAR_YAVIN)
        RS_setSoundOn(1);
    RS_objectAddType(this, GRP_CHASE_CAM);
}

// Releases its weapons, and what all TIEs have.
void OBJtieHunter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJtieCraft__RS_free(this);
}

// Wings, model, weapons and engine, or its fall once it has no health left. A player's ship is left alone then.
void OBJtieHunter::RS_update()
{
    if (health > 0) {
        RS_updateWings(frame_seconds);
        RS_simaUpdateModel(*this);
        RS_weaponsUpdate(*this);
        RS_updateEngine(frame_seconds);
    } else if (RS_objOwnerPlayerIndex(this) < 0) {
        RS_tieUpdateFall(this);
    }
}

void OBJtieHunter::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

// Plays the sound of a TIE Hunter that fires its laser (weapon 0), a rocket (1) or its ion cannon (2). In cutscenes it is another one.
void OBJtieHunter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_tiehunter_laser");
        else
            RS_eventPlayAtPlace(sound_object, "tiehunter_laser");
    }
    if (weapon == 1) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_missile_ext");
        else
            RS_eventPlayAtPlace(sound_object, "tiehunter_missile");
    }
    if (weapon == 2) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "player_tiehunter_ion_fire_ext");
        else
            RS_eventPlayAtPlace(sound_object, "tiehunter_ion");
    }
}

void RS_tiehunterSetEngineEffect(OBJtieHunter *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "tiehunter_engine");
    else
        RS_eventTurnOffAtObject(*object, "tiehunter_engine");
}

int OBJtieHunter::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

// Sets up a computer-controlled TIE Hunter: what all ships have in common, and how big it is drawn.
void OBJtieHunterAI::RS_initFromLevel(void *unk_record)
{
    RS_initCraftAI(unk_record);
    if (!(current_game->flags & TIES_KEEP_SIZE))
        RS_modelInstanceSetCounterScale(model_handle, 6.0f);
}

// What its laser fires, from the level data. The TIE Hunter has no kind 1.
int OBJtieHunterAI::RS_getWeaponKind(void *unk_record)
{
    L3DtieHunter *l3d_obj = static_cast<L3DtieHunter *>(unk_record);
    int fire_mode = l3d_obj->fire_mode;

    if (fire_mode == 2)
        fire_mode = RS_randIntMax(1);
    if (fire_mode == 1)
        fire_mode = 2;
    return fire_mode;
}

// The wings of a TIE hunter that the computer flies.
WINGbase *OBJtieHunterAI::RS_getWings()
{
    WINGbase &wings = *this;
    return &wings;
}

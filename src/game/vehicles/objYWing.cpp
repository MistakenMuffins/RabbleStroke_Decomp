// The classes OBJyWingAI, OBJyWingLaser, WPNyWingIon, OBJyWingWeapons, OBJyWing and more.

class type_info;
#pragma implementation "OBJyWingAI"
#pragma implementation "AIMOVEyWing"
#pragma implementation "OBJyWingWeapons"
#pragma implementation "OBJyWing"
#pragma implementation "OBJyWingLaser"
#pragma implementation "WPNyWingIon"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern int ywing_muzzle_order[2]; // {0, 1}: which muzzle to use
extern const LaserParams ywing_laser_params;
extern const LaserShotParams ywing_laser_shot_params;
extern const LaserParams ywing_ion_laser_params;
extern const LaserShotParams ywing_ion_shot_params;
extern const BombParams ywing_bomb_params;
extern const float ywing_laser_aim_limit;
extern const float ywing_ion_aim_limit;
extern const DustSettings ywing_dust_settings;
extern const NodeNames ywing_node_names;
extern const EngineGlows ywing_engine_glows;
extern const EngineFlames ywing_engine_flames;

int OBJyWingLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_laserSetMuzzle(this, ywing_muzzle_order[next_muzzle]);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, ywing_muzzle_order[next_muzzle]);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // both muzzles in order; returns 0 even when both shots were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, ywing_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJyWing::OBJyWing(int type)
    : OBJcraft(type), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftSurfaceDust(this)
{
}

int OBJyWing::RS_getPilotCount()
{
    return 1;
}

int OBJyWing::RS_getPilotNode(int pilot)
{
    return 7;
}

void OBJyWingLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJyWingLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJyWingLaser::RS_setFireMode(int fire_mode)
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

// Fires the ion cannon of the Y-wing: one shot from each muzzle. Returns 0 as soon as one of them cannot be fired.
int WPNyWingIon::RS_fire()
{
    for (int i = 0; i < 2; i++) {
        RS_laserSetMuzzle(this, ywing_ion_muzzles[i]);
        if (!RS_projectileFire(this))
            return 0;
    }
    return 1;
}

// Sets up the Y-wing's weapons: the laser, the ion cannon and the bombs.
void OBJyWingWeapons::RS_initWeapons(R3Object *owner)
{
    WPNCtrlLaser &laser = this->laser;

    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &ion = this->ion;
    RS_laserSetSettings(&laser, &ywing_laser_params, &ywing_laser_shot_params, &ywing_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlBomb &bomb = this->bomb;
    RS_laserSetSettings(&ion, &ywing_ion_laser_params, &ywing_ion_shot_params, &ywing_ion_aim_limit);
    ion.weapon_type = WEAPON_ID_LASER;

    RS_bombsSetSettings(&bomb, &ywing_bomb_params);
    RS_bombsSetNode(&bomb, 4);
}

WPNCtrlBase *OBJyWingWeapons::RS_getWeapon(int index)
{
    switch (index) {
    case 0:
        return &laser;
    case 1:
        return &bomb;
    case 2:
        return &ion;
    default:
        return 0;
    }
}

unsigned int OBJyWingWeapons::RS_getWeaponCount()
{
    return 3;
}

int OBJyWingWeapons::RS_fireWeapon(int index)
{
    return WPNbasic::RS_fireWeapon(index);
}

const DustSettings *OBJyWing::RS_getDustSettings()
{
    return &ywing_dust_settings;
}

OBJyWing *OBJyWing::RS_create(int type)
{
    return new OBJyWing(type);
}

void OBJyWing::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Y-wing: the shared version, its weapons, then its sound part (RS_setSoundOn with 1; OBJaWing::RS_free undoes that).
void OBJyWing::RS_init()
{
    OBJcraft::RS_init();
    node_names = &ywing_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_REFLECTION | DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJyWing::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// The update of a Y-wing for one frame: only its model's parts that move.
void OBJyWing::RS_update()
{
    RS_simaUpdateModel(*this);
}

void OBJyWing::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

extern "C" {

// Plays the sound of a Y-wing firing one of its three weapons: its laser (0), its bombs (1) or its ion cannon (2). Each sounds different in cutscenes.
void RS_ywingPlayWeaponSound(OBJyWing *craft, unsigned int weapon, void *sound_object)
{
    switch (weapon) {
    case 0:
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_ywing_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_ywing_laser");
        break;
    case 1:
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "player_ywing_bombdrop_ext");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_ywing_bombdrop");
        break;
    case 2:
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "player_ywing_ion_fire_ext");
        else
            RS_eventPlayAtPlace(sound_object, "ywing_ionfire");
        break;
    }
}

void RS_ywingSetEngineEffect(OBJyWing *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_ywing_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_ywing_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_ywing_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_ywing_engine");
    }
}

int RS_ywingDestroyed(OBJyWing *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_ywingXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

int OBJyWing::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

const EngineGlows *OBJyWing::RS_getEngineGlows()
{
    return &ywing_engine_glows;
}

const EngineFlames *OBJyWing::RS_getEngineFlames()
{
    return &ywing_engine_flames;
}

AIfire *AIMOVEyWing::RS_getMainWeapon()
{
    return &static_cast<OBJyWingAI *>(object)->weapon;
}

OBJyWingAI *OBJyWingAI::RS_create(int type)
{
    return new OBJyWingAI(type);
}

void OBJyWingAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Y-wing that the game flies: its AI and its two weapons.
void OBJyWingAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    second_weapon.RS_set(this, 4, l3d_obj, 1);
    RS_addWeapon(&second_weapon);
    weapon.RS_set(this, -1, l3d_obj, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Moves the model, then updates its AI.
void OBJyWingAI::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJyWingAI::RS_getMove()
{
    return this;
}

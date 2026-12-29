// The classes OBJmilleniumFalconAI, OBJstaticMilleniumFalconAI, OBJmilleniumFalconLaser, OBJmilleniumFalconWeapons, OBJmilleniumFalcon and more.

class type_info;
#pragma implementation "OBJmilleniumFalconAI"
#pragma implementation "AIMOVEmilleniumFalcon"
#pragma implementation "OBJmilleniumFalconWeapons"
#pragma implementation "OBJmilleniumFalcon"
#pragma implementation "OBJstaticMilleniumFalconAI"
#pragma implementation "OBJmilleniumFalconLaser"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "math/angle.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "weapons/weapon.h"

enum { MUZZLE_COUNT = 8 }; // of each gun

extern const LaserParams falcon_laser_params;
extern const LaserShotParams falcon_laser_shot_params;
extern const float falcon_laser_aim_limit;
extern const RocketShotParams falcon_rocket_shot_params;
extern const RocketHomingParams falcon_rocket_homing_params;
extern const DustSettings falcon_dust_settings;
extern const NodeNames falcon_node_names;
extern const EngineGlows millenium_falcon_engine_glows;
extern const EngineFlames falcon_engine_flames;

// Nodes of the model: those of the first gun, then those of the second one.
static const int MUZZLES[2 * MUZZLE_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

// Fires the Millennium Falcon's laser: one muzzle, two, or all eight of the first gun, and the second gun every other time. Returns
// whether there was a shot.
int OBJmilleniumFalconLaser::RS_fire()
{
    if (!is_first_gun_on && !is_second_gun_on)
        return 0;

    int has_fired = 0;

    switch (fire_mode) {
    case FALCON_FIRE_SINGLE:
        if (is_first_gun_on && !fires_second_gun) {
            RS_laserSetMuzzle(this, MUZZLES[next_muzzle]);
            RS_aimAt(&targets[0], targets[0].object_handle != -1 ? 1 : 0);
            if (RS_projectileFire(this))
                has_fired = 1;
            next_muzzle = (next_muzzle + 1) & (MUZZLE_COUNT - 1);
        }
        if (is_second_gun_on && fires_second_gun) {
            RS_laserSetMuzzle(this, MUZZLES[MUZZLE_COUNT + next_muzzle]);
            RS_aimAt(&targets[1], targets[1].object_handle != -1 ? 1 : 0);
            if (RS_projectileFire(this))
                has_fired = 1;
        }
        fires_second_gun ^= 1;
        break;
    case FALCON_FIRE_LINKED:
        for (unsigned int i = 0; i < 2; i++) {
            if (is_first_gun_on) {
                RS_laserSetMuzzle(this, MUZZLES[next_muzzle]);
                RS_aimAt(&targets[0], targets[0].object_handle != -1 ? 1 : 0);
                if (RS_projectileFire(this))
                    has_fired = 1;
            }
            if (is_second_gun_on) {
                if (fires_second_gun) {
                    RS_laserSetMuzzle(this, MUZZLES[MUZZLE_COUNT + next_muzzle]);
                    RS_aimAt(&targets[1], targets[1].object_handle != -1 ? 1 : 0);
                    if (RS_projectileFire(this))
                        has_fired = 1;
                }
                fires_second_gun ^= 1;
            }
            next_muzzle = (next_muzzle + 1) & (MUZZLE_COUNT - 1);
        }
        break;
    case FALCON_FIRE_ALL:
        for (unsigned int i = 0; i < MUZZLE_COUNT; i++) {
            if (is_first_gun_on) {
                RS_laserSetMuzzle(this, MUZZLES[i]);
                RS_aimAt(&targets[0], targets[0].object_handle != -1 ? 1 : 0);
                if (RS_projectileFire(this))
                    has_fired = 1;
            }
            if (is_second_gun_on && fires_second_gun) {
                RS_laserSetMuzzle(this, MUZZLES[MUZZLE_COUNT + next_muzzle]);
                RS_aimAt(&targets[1], targets[1].object_handle != -1 ? 1 : 0);
                if (RS_projectileFire(this))
                    has_fired = 1;
            }
        }
        break;
    }
    return has_fired;
}

OBJmilleniumFalcon::OBJmilleniumFalcon(int type)
    : OBJcraft(type), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftSurfaceDust(this)
{
}

int OBJmilleniumFalcon::RS_getPilotCount()
{
    return 1;
}

int OBJmilleniumFalcon::RS_getPilotNode(int pilot)
{
    return 18;
}

void OBJmilleniumFalconLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

// The usual settings of the Millennium Falcon's laser: both guns are on and aim at nothing.
void OBJmilleniumFalconLaser::RS_resetSettings(int unused)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fires_second_gun = 0;
    is_second_gun_on = 1;
    is_first_gun_on = 1;
    targets[1].object_handle = -1;
    targets[1].point = 0;
    targets[0].object_handle = -1;
    targets[0].point = 0;
    RS_setLeadsTarget(1);
    fire_mode = FALCON_FIRE_SINGLE;
}

// Sets how many shots the Millennium Falcon's laser fires at once.
void OBJmilleniumFalconLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    switch (fire_mode) {
    case FALCON_FIRE_LINKED:
        next_muzzle &= ~1;
        break;
    case FALCON_FIRE_ALL:
        next_muzzle = 0;
        break;
    }
}

// Sets up the weapons of the Millennium Falcon: its laser and its rockets, which don't follow a target and jump from side to side.
void OBJmilleniumFalconWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &falcon_laser_params, &falcon_laser_shot_params, &falcon_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&falcon_rocket_shot_params, &falcon_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 6;
}

WPNCtrlBase *OBJmilleniumFalconWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

unsigned int OBJmilleniumFalconWeapons::RS_getWeaponCount()
{
    return 2;
}

int OBJmilleniumFalconWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

// Moves six parts of the Millennium Falcon's model to where they are now.
void OBJmilleniumFalcon::RS_resetModelParts()
{
    SIMAhandler &parts = *this;

    RS_simaSetPart(parts, 19, part_angles[0]);
    RS_simaSetPart(parts, 20, part_angles[1]);
    RS_simaSetPart(parts, 21, part_angles[2]);
    RS_simaSetPart(parts, 22, part_angles[3]);
    RS_simaSetPart(parts, 23, part_angles[4]);
    RS_simaSetPart(parts, 24, part_angles[5]);
}

const DustSettings *OBJmilleniumFalcon::RS_getDustSettings()
{
    return &falcon_dust_settings;
}

// Sets up the Millennium Falcon.
void OBJmilleniumFalcon::RS_init()
{
    OBJcraft::RS_init();
    node_names = &falcon_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    are_part_angles_changed = 1;
    RS_resetParts();
    part_angles[4] = 0.0f;
    part_angles[5] = 0.0f;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJmilleniumFalcon::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Turns the first of the six moving parts of the Millennium Falcon, in radians: from -90 degrees to 0.
void RS_falconSetTopGunPitch(OBJmilleniumFalcon *falcon, float angle)
{
    if (falcon->part_angles[0] != angle) {
        float lowest = RS_toRadians(-90.0f);
        float highest = 0.0f;
        falcon->are_part_angles_changed = 1;
        falcon->part_angles[0] = RS_clamp(angle, lowest, highest);
    }
}

// Turns the third of the six moving parts of the Millennium Falcon, in radians: from 0 to 90 degrees.
void RS_falconSetBottomGunPitch(OBJmilleniumFalcon *falcon, float angle)
{
    if (falcon->part_angles[2] != angle) {
        float highest = RS_toRadians(90.0f);
        float lowest = 0.0f;
        falcon->are_part_angles_changed = 1;
        falcon->part_angles[2] = RS_clamp(angle, lowest, highest);
    }
}

// Moves four parts of its model back to 0.
void OBJmilleniumFalcon::RS_resetParts()
{
    part_angles[0] = 0.0f;
    part_angles[1] = 0.0f;
    part_angles[2] = 0.0f;
    part_angles[3] = 0.0f;
    are_part_angles_changed = 1;
}

// Moves six parts of its model when their values have changed.
void OBJmilleniumFalcon::RS_poseParts()
{
    if (are_part_angles_changed) {
        RS_simaSetPart(*this, 19, part_angles[0]);
        RS_simaSetPart(*this, 20, part_angles[1]);
        RS_simaSetPart(*this, 21, part_angles[2]);
        RS_simaSetPart(*this, 22, part_angles[3]);
        RS_simaSetPart(*this, 23, part_angles[4]);
        RS_simaSetPart(*this, 24, part_angles[5]);
        are_part_angles_changed = 0;
    }
}

// Updates its model for one frame.
void OBJmilleniumFalcon::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
}

void OBJmilleniumFalcon::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJmilleniumFalcon::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_falcon_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_falcon_laser");
    } else {
        RS_eventPlayAtPlace(sound_object, "falcon_missile");
    }
}

extern "C" {

void RS_falconSetEngineEffect(OBJmilleniumFalcon *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_falcon_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_falcon_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_falcon_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_falcon_engine");
    }
}

int RS_falconDestroyed(OBJmilleniumFalcon *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_falconXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_big_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_big_xplo");
    return 1;
}

}

int OBJmilleniumFalcon::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

OBJmilleniumFalcon *OBJmilleniumFalcon::RS_create(int type)
{
    return new OBJmilleniumFalcon(type);
}

void OBJmilleniumFalcon::RS_delete()
{
    RS_free();
    delete this;
}

const EngineGlows *OBJmilleniumFalcon::RS_getEngineGlows()
{
    return &millenium_falcon_engine_glows;
}

const EngineFlames *OBJmilleniumFalcon::RS_getEngineFlames()
{
    return &falcon_engine_flames;
}

AIfire *AIMOVEmilleniumFalcon::RS_getMainWeapon()
{
    return &static_cast<OBJmilleniumFalconAI *>(object)->weapon;
}

OBJmilleniumFalconAI *OBJmilleniumFalconAI::RS_create(int type)
{
    return new OBJmilleniumFalconAI(type);
}

void OBJmilleniumFalconAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Falcon that the computer flies: the ship, its AI and the AI's weapon.
void OBJmilleniumFalconAI::RS_initFromLevel(void *unk_record)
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

// Moves the model and its parts, then updates its AI.
void OBJmilleniumFalconAI::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
    RS_aiUpdate(frame_seconds);
}

int OBJmilleniumFalconAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void OBJstaticMilleniumFalconAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Falcon that stands in the level and that a player can get into: the ship and its AI, without a weapon for it.
void OBJstaticMilleniumFalconAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    is_entered = 0;
}

// Like OBJmilleniumFalconAI::RS_update. When a player has got in, he gets the Falcon with its mini gun (type 9) in its place and the object is
// removed.
void OBJstaticMilleniumFalconAI::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
    RS_aiUpdate(frame_seconds);
    if (is_entered) {
        RS_playerManagerSwapCraft(player_manager, 0, PLAYER::PLAYER_TYPE_FALCON_MINI_GUN, &transform, 0);
        RS_objectRemove(this);
    }
}

// A player gets into the Falcon that stands there: the only event that it knows (OBJstaticMilleniumFalconAI).
void OBJstaticMilleniumFalconAI::RS_userEvent(unsigned int event, int number, float value)
{
    if (event == 0)
        is_entered = 1;
}

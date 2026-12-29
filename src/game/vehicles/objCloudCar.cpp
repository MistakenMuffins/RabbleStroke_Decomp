// The classes OBJcloudCarLaser, OBJcloudCarWeapons, OBJcloudCar and OBJcloudCarAI.

class type_info;
#pragma implementation "OBJcloudCarLaser"
#pragma implementation "OBJcloudCarWeapons"
#pragma implementation "OBJcloudCar"
#pragma implementation "OBJcloudCarAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern int cloud_car_muzzle_order[2]; // {0, 1}: which muzzle to use
extern const LaserParams cloud_car_laser_params;
extern const LaserShotParams cloud_car_shot_params;
extern const float cloud_car_aim_limit;
extern const NodeNames cloud_car_node_names;
extern const EngineGlows cloud_car_engine_glows;
extern const EngineFlames cloud_car_engine_flames;
extern const DustSettings cloud_car_dust_settings;

int OBJcloudCarLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_laserSetMuzzle(this, cloud_car_muzzle_order[next_muzzle]);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, cloud_car_muzzle_order[next_muzzle]);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // both muzzles in order; returns 0 even when both shots were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, cloud_car_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJcloudCar::OBJcloudCar(int type) : OBJcraft(type), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftSurfaceDust(this)
{
}

void OBJcloudCarLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJcloudCarLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJcloudCarLaser::RS_setFireMode(int fire_mode)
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

void OBJcloudCarWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSetSettings(&laser, &cloud_car_laser_params, &cloud_car_shot_params, &cloud_car_aim_limit);
}

WPNCtrlBase *OBJcloudCarWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJcloudCarWeapons::RS_getWeaponCount()
{
    return 1;
}

int OBJcloudCarWeapons::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return laser.RS_fire();
}

OBJcloudCar *OBJcloudCar::RS_create(int type)
{
    return new OBJcloudCar(type);
}

void OBJcloudCar::RS_delete()
{
    RS_free();
    delete this;
}

void OBJcloudCar::RS_init()
{
    OBJcraft::RS_init();
    node_names = &cloud_car_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJcloudCar::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

void OBJcloudCar::RS_update()
{
}

void OBJcloudCar::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJcloudCar::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_cloudcar_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_cloudcar_laser");
    }
}

extern "C" {

void RS_cloudcarSetEngineEffect(OBJcloudCar *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_cloudcar_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_cloudcar_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_cloudcar_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_cloudcar_engine");
    }
}

}

// The effects when a cloud car is destroyed: other ones for a player's.
int OBJcloudCar::RS_destroyed(Message *message)
{
    if (RS_objOwnerPlayerIndex(this) >= 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_playerCraftXplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_cloudcarXplo");
    if (craft_flags & 1)
        RS_eventPlayFromHitAtObject(this, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "player_craft_small_xplo");
    return 1;
}

const EngineGlows *OBJcloudCar::RS_getEngineGlows()
{
    return &cloud_car_engine_glows;
}

const EngineFlames *OBJcloudCar::RS_getEngineFlames()
{
    return &cloud_car_engine_flames;
}

const DustSettings *OBJcloudCar::RS_getDustSettings()
{
    return &cloud_car_dust_settings;
}

OBJcloudCarAI *OBJcloudCarAI::RS_create(int type)
{
    return new OBJcloudCarAI(type);
}

void OBJcloudCarAI::RS_initFromLevel(void *unk_record)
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

// Only updates its AI.
void OBJcloudCarAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJcloudCarAI::RS_getMove()
{
    return this;
}

AIfire *OBJcloudCarAI::RS_getMainWeapon()
{
    return &weapon;
}

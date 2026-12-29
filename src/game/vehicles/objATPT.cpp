// The classes OBJaTPT, ATPTLaser, ATPTWeapons, OBJaTPTbase, AIMOVEaTPT and more.

class type_info;
#pragma implementation "OBJaTPT"
#pragma implementation "ATPTWeapons"
#pragma implementation "OBJaTPTbase"
#pragma implementation "ATPTLaser"
#pragma implementation "AIMOVEaTPT"
#pragma implementation "OBJaTPTAI"
#pragma implementation "AstHandlerWalker"

#include "ai/ai_collision.h"
#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "effects/blinking_lights.h"
#include "globals.h"
#include "levels/level.h"
#include "objects/object.h"
#include "player_craft/player_walker.h"
#include "tiles/tile_map.h"
#include "vehicles/lamp.h"

extern const int atpt_laser_muzzles[2]; // the muzzles: nodes of the model
extern const NodeNames atpt_node_names;
extern const Color atpt_lamp_color; // white
extern const LaserParams atpt_laser_params;
extern const LaserParams atpt_laser_params_no_landscape;
extern const LaserShotParams atpt_laser_shot_params;
extern const LaserShotParams atpt_laser_shot_params_no_landscape;
extern const float atpt_laser_aim_limit; // how far a shot turns towards its target
extern const RocketShotParams atpt_rocket_shot_params;
extern const RocketHomingParams atpt_rocket_homing_params;
extern const int atpt_aim_nodes[1]; // the node of its model to aim at

// The laser may use another object's muzzle.
static inline void RS_chooseMuzzle(ATPTLaser *laser)
{
    if (laser->shooter_handle == -1)
        RS_laserSetMuzzle(laser, atpt_laser_muzzles[laser->next_muzzle]);
    else
        RS_laserSetMuzzleOfObject(laser, atpt_laser_muzzles[laser->next_muzzle], laser->shooter_handle);
}

// Fires the AT-PT's laser, which has two muzzles. The muzzles that fire recoil, if the walker has an animation.
int ATPTLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_chooseMuzzle(this);
        if (animation)
            RS_muzzleStartRecoil(&recoils[next_muzzle]);
        has_fired[next_muzzle] = 1;
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // one shot from each muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_chooseMuzzle(this);
            next_muzzle ^= 1;
            if (animation)
                RS_muzzleStartRecoil(&recoils[i]);
            has_fired[i] = 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // two shots from the same muzzle, but both recoil
        for (unsigned int i = 0; i < 2; i++) {
            RS_chooseMuzzle(this);
            if (animation)
                RS_muzzleStartRecoil(&recoils[i]);
            has_fired[i] = 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;
    }
    return 0;
}

// Sets up an AT-PT: its model, its weapons, and the lamps that it has in the Maw and on Ralltiir.
void OBJaTPTbase::RS_init()
{
    node_names = &atpt_node_names;
    RS_initWeapons(this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_REFLECTION);
    has_light = dynamic_cast<LEVEL_coop_04_Maw *>(current_level) || dynamic_cast<LEVEL_L_03_Ralltiir *>(current_level);
    if (has_light)
        RS_objectAddType(this, GRP_ADD_LIGHTS);
}

// Draws an AT-PT. When the lights are added its lamps light up what is ahead of it.
void OBJaTPTbase::RS_draw(int mode)
{
    OBJwalker::RS_draw(mode);
    if (mode == DRAW_LIGHTS && has_light)
        RS_addLampLight(this, &atpt_lamp_color);
}

OBJaTPTAI::OBJaTPTAI(int type) : OBJaTPT(type), AIMOVEaTPT(this)
{
    RS_aiCollisionInit(unk_338);
}

// Destructor of an AT-PT that the computer drives: takes it out of the lists of what is near each other.
OBJaTPTAI::~OBJaTPTAI()
{
    RS_aiCollisionRemove(&unk_338);
}

// A step of an AT-PT: the sound of the foot that is put down, on the ground or in water.
void RS_atptOnAnimationEvent(AnimEvent *event)
{
    OBJaTPT *walker = static_cast<OBJaTPT *>(event->player->handler);
    unsigned char foot = (unsigned char)*(const float *)event->values;
    Transform foot_place;
    float ground;
    float water;

    RS_modelGetNodeTransform(&foot_place, walker->model_handle, &walker->transform, atpt_foot_nodes[foot]);
    RS_landscapeGetHeights(foot_place.position.u.values[0], foot_place.position.u.values[2], &ground, &water, 0, 0);
    int is_in_water = water > ground;

    switch (event->number) {
    case ANIMATION_EVENT_FOOT_DOWN:
        if (is_in_water)
            walker->RS_playFootSound(foot, 1, 1);
        else
            walker->RS_playFootSound(foot, 0, 1);
        break;
    }
}

// Sets up an AT-PT that the computer controls, with what the level says about it: its animations, its path and its weapon.
void OBJaTPTAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    if (current_game->has_no_landscape)
        RS_atptInitAnimated(this, atpt_other_animation_names, 11, "ATPTAI");
    else
        RS_atptInitAnimated(this, atpt_animation_names, 11, "ATPTAI");
    AIMOVEwalker::RS_initFromLevel(l3d_obj, 3, 2, 1);
    if (!bot) {
        weapon.RS_set(this, -1, l3d_obj, 0);
        RS_addWeapon(&weapon);
    }
    RS_astStartPlaying(*this);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_aiCollisionAdd(&unk_338, &transform.position, 3.0f, this, 1);
}

// Turns the gun of an AT-PT that the computer controls towards its target, if its model is updated in this frame and it has one: at most 50
// degrees to the side and 70 up or down.
void RS_atptTurnGunToTarget(OBJaTPTAI &walker)
{
    if (RS_isUpdateDue(walker)) {
        R3Object *target;

        if (walker.bot) {
            target = RS_handleToObject(walker.bot->targets.target);
        } else {
            WeaponTarget *weapon_target = RS_aiGetWeaponTarget(&walker);

            if (weapon_target)
                target = RS_handleToObject(weapon_target->object_handle);
            else
                target = 0;
        }
        if (target) {
            Vec3 place = target->transform.position;
            float side = walker.gun_angles[0];
            float up = -walker.gun_angles[1]; // it is the other way round there

            RS_aimNodeAtPlace(0, walker.model_handle, &walker.transform, &place, &side, &up, 0.87266463f, -0.87266463f, 1.2217305f, -1.2217305f,
                              0.87266463f, RS_getUpdateTime(walker), 1);
            if (walker.gun_angles[0] != side) {
                walker.gun_angles[0] = side;
                walker.is_gun_turned = 1;
            }
            if (walker.gun_angles[1] != -up) {
                walker.gun_angles[1] = -up;
                walker.is_gun_turned = 1;
            }
        }
    }
}

// Constructor of the AT-PT's weapons: a laser and rockets.
ATPTWeapons::ATPTWeapons() : laser(this, 0), rocket(this, 1, 2, atpt_rocket_ports)
{
}

unsigned int ATPTWeapons::RS_getWeaponCount()
{
    return 2;
}

// It uses its owner's muzzles at first, and finds the animation that shows the recoil.
void ATPTLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    shooter_handle = -1;
    animation = dynamic_cast<AstHandler *>(owner);
    has_fired[0] = 0;
    has_fired[1] = 0;
    RS_resetSettings(0);
}

// Puts back the settings that it starts with.
void ATPTLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
    has_fired[0] = 0;
    has_fired[1] = 0;
}

// Mode 2 begins with the first muzzle.
void ATPTLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    if (fire_mode == 2)
        next_muzzle = 0;
}

void ATPTLaser::RS_setMuzzle(int object_handle, int muzzle)
{
    shooter_handle = object_handle;
    RS_laserSetMuzzleOfObject(this, muzzle, object_handle);
}

// No muzzle has fired in the new frame yet.
void ATPTLaser::RS_update()
{
    for (unsigned int i = 0; i < 2; i++)
        has_fired[i] = 0;
    WPNCtrlBase::RS_update();
}

// Sets up the weapons of an AT-PT: its laser, with other settings if has_no_landscape of the global object is set, and its rockets.
void ATPTWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSetSettings(&laser, &atpt_laser_params_no_landscape, &atpt_laser_shot_params_no_landscape, &atpt_laser_aim_limit);
    else
        RS_laserSetSettings(&laser, &atpt_laser_params, &atpt_laser_shot_params, &atpt_laser_aim_limit);

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&atpt_rocket_shot_params, &atpt_rocket_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 4;
}

WPNCtrlBase *ATPTWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

int ATPTWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

void ATPTWeapons::RS_setWeaponMuzzle(int object_handle, int muzzle)
{
    ATPTLaser &laser = this->laser;
    laser.shooter_handle = object_handle;
    RS_laserSetMuzzleOfObject(&laser, muzzle, object_handle);
}

OBJaTPTbase *OBJaTPTbase::RS_create(int type)
{
    return new OBJaTPTbase(type);
}

void OBJaTPTbase::RS_delete()
{
    RS_free();
    delete this;
}

void OBJaTPTbase::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Its weapons and its lamps.
void OBJaTPTbase::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_blinkingLightsSetBeamLength(model_handle, 0, has_light ? 1.0f : 0.0f);
}

// A vehicle is destroyed: it explodes, a player's with another effect.
int OBJaTPTbase::RS_destroyed(Message *message)
{
    if (RS_objOwnerPlayerIndex(this) >= 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_playerCraftXplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_atptKill");
    RS_eventPlayFromHitAtObject(this, message, "atpt_xplo");
    return 1;
}

// Sets up the AT-PT of the craft selection, with other animations if has_no_landscape of the level is not 0.
void RS_atptInitForSelection(OBJaTPT *walker)
{
    if (current_game->has_no_landscape)
        RS_atptInitAnimated(walker, atpt_other_animation_names, 11, "ATPTAI");
    else
        RS_atptInitAnimated(walker, atpt_animation_names, 11, "ATPTAI");
}

// Gives an AT-PT the model and the animations that it has as a player's.
void RS_atptInitForPlayer(OBJaTPT *walker)
{
    RS_atptInitAnimated(walker, atpt_player_animation_names, 12, "ATPTPLAYER");
}

// Sets up an AT-PT that has an animation: all of an AT-PT's, its animations and what aims at it.
void RS_atptInitAnimated(OBJaTPT *walker, const char *const *animations, int clips, const char *class_name)
{
    walker->OBJaTPTbase::RS_init();
    RS_astLoadAnimations(*walker, clips, &atpt_animations, class_name, animations, atpt_animations.name_count, 0);
    RS_astSetEventCallback(*walker, RS_atptOnAnimationEvent);
    walker->RS_setAimNodes(atpt_aim_nodes, 1);
    walker->RS_resetParts();
    if (walker->affiliation == SIDE_REBEL)
        RS_objectAddType(walker, GRP_TARGET_CLASS_REBEL_WALKER);
    else
        RS_objectAddType(walker, GRP_TARGET_CLASS_IMPERIAL_WALKER);
}

// The sound of a foot when it is put down: on the ground or in water.
void OBJaTPT::RS_playFootSound(int foot, int is_in_water, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, atpt_foot_nodes[foot]);
        switch (is_in_water) {
        case 0:
            RS_eventPlayAtPlace(&place, "atpt_footstep");
            break;
        case 1:
            RS_eventPlayAtPlace(&place, "atpt_footstep_water");
            break;
        default:
            RS_eventPlayAtPlace(&place, "atpt_footstep");
            break;
        }
    }
}

void OBJaTPT::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "atpt_laser");
}

void OBJaTPT::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJaTPT::RS_resetParts()
{
    gun_angles[0] = 0.0f;
    gun_angles[1] = 0.0f;
    is_gun_turned = 1;
}

// Passes the values of two parts on to the animation, if they have changed.
void OBJaTPT::RS_poseParts()
{
    if (is_gun_turned) {
        RS_astSetPartValue(*this, 11, gun_angles[0]);
        RS_astSetPartValue(*this, 11 + 1, gun_angles[1]);
        is_gun_turned = 0;
    }
}

// Its weapons, its lamps, where it aims, and the animation.
void OBJaTPT::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_blinkingLightsSetBeamLength(model_handle, 0, has_light ? 1.0f : 0.0f);
    RS_poseParts();
    RS_astUpdate(*this);
}

// 0 in a level without a landscape.
int OBJaTPT::RS_getTurnAnimation()
{
    return current_game->has_no_landscape ? 0 : 3;
}

// 0 in a level without a landscape.
int OBJaTPT::RS_getTurnBackAnimation()
{
    return current_game->has_no_landscape ? 0 : 4;
}

AIfire *AIMOVEaTPT::RS_getMainWeapon()
{
    return &static_cast<OBJaTPTAI *>(object)->weapon;
}

AstHandler *AIMOVEaTPT::RS_aiGetAnimation()
{
    return static_cast<OBJaTPTAI *>(object);
}

int AIMOVEaTPT::RS_destroyObject(Message *message)
{
    object->RS_destroyed(message);
    return 0;
}

float AIMOVEaTPT::RS_getObstacleHeight()
{
    return 3.0f;
}

// The spacing of the squad that it leads is a multiple of this.
float AIMOVEaTPT::RS_getSquadSpacing()
{
    return 4.0f;
}

// It is animated up to longer distances in a level without a landscape.
void AIMOVEaTPT::RS_getAnimationRange(float *start, float *end)
{
    if (current_game->has_no_landscape) {
        *start = 40.0f;
        *end = 400.0f;
    } else {
        *start = 20.0f;
        *end = 200.0f;
    }
}

OBJaTPTAI *OBJaTPTAI::RS_create(int type)
{
    return new OBJaTPTAI(type);
}

// An object with weapons is removed from the level: releases its weapons and its model, then deletes it.
void OBJaTPTAI::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// All of an AT-PT's, then it walks and aims.
void OBJaTPTAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_weaponsUpdate(*this);
    RS_blinkingLightsSetBeamLength(model_handle, 0, has_light ? 1.0f : 0.0f);
    RS_poseParts();
    RS_astUpdate(*this);
    AIMOVEwalker::RS_updateWalk();
    if (state != WALKER_DESTROYED)
        RS_atptTurnGunToTarget(*this);
    RS_aiCollisionMove(&unk_338, &transform);
}

// A walker that the computer controls gets a message: remembers it, and passes it on to the AI.
int OBJaTPTAI::RS_handleMessage(Message *message)
{
    was_hit = 1;
    return RS_takeHit(message, 0);
}

// The classes OBJaTST, ATSTLaser, ATSTWeapons, OBJaTSTbase, AIMOVEaTST and more.

class type_info;
#pragma implementation "OBJaTST"
#pragma implementation "ATSTWeapons"
#pragma implementation "OBJaTSTbase"
#pragma implementation "ATSTLaser"
#pragma implementation "AIMOVEaTST"
#pragma implementation "OBJaTSTAI"
#pragma implementation "AstHandlerWalker"

#include "animation/animation.h"
#include "audio/events.h"
#include "effects/effect.h"
#include "effects/fx_event_calls.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "objects/object.h"
#include "player_craft/player_walker.h"
#include "tiles/tile_map.h"

extern const int atst_laser_muzzles[2]; // the muzzles: nodes of the model
extern const int atst_aim_nodes[1]; // the node of its model to aim at
extern const LaserParams atst_laser_params;
extern const LaserParams atst_laser_params_no_landscape;
extern const LaserShotParams atst_laser_shot_params;
extern const LaserShotParams atst_laser_shot_params_no_landscape;
extern const float atst_laser_aim_limit; // how far a shot turns towards its target
extern const RocketShotParams atst_rocket_shot_params;
extern const RocketHomingParams atst_rocket_homing_params;

// The laser may use another object's muzzle.
static inline void RS_chooseMuzzle(ATSTLaser *laser)
{
    if (laser->shooter_handle == -1)
        RS_laserSetMuzzle(laser, atst_laser_muzzles[laser->next_muzzle]);
    else
        RS_laserSetMuzzleOfObject(laser, atst_laser_muzzles[laser->next_muzzle], laser->shooter_handle);
}

// Fires the AT-ST's laser, which has two muzzles.
int ATSTLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_chooseMuzzle(this);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // the same
        RS_chooseMuzzle(this);
        next_muzzle ^= 1;
        if (!RS_projectileFire(this))
            return 0;
        return 1;

    case 2: // one shot from each muzzle; returns 0 even when both were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_chooseMuzzle(this);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJaTSTbase *OBJaTSTbase::RS_create(int type)
{
    return new OBJaTSTbase(type);
}

// Whether there is water at a place.
static inline int RS_isInWater(const Vec3 &place)
{
    float ground;
    float water;

    if (!RS_landscapeGetHeights(place.u.values[0], place.u.values[2], &ground, &water, 0, 0))
        return 0;
    return water > ground;
}

// A step of an AT-ST: the sound of the foot that is put down, on the ground or in water, and its print. From the next event on it crushes for a moment
// what is below it (OBJaTST::RS_update).
void RS_atstOnAnimationEvent(AnimEvent *event)
{
    OBJaTST *walker = static_cast<OBJaTST *>(event->player->handler);
    unsigned char foot = (unsigned char)*(const float *)event->values;

    if (event->number == ANIMATION_EVENT_FOOT_DOWN) {
        Transform foot_place;

        RS_modelGetNodeTransform(&foot_place, walker->model_handle, &walker->transform, atst_foot_nodes[foot]);
        if (RS_isInWater(foot_place.position)) {
            walker->RS_playFootSound(foot, 1, 1);
        } else {
            walker->RS_playFootSound(foot, 0, 1);
            walker->RS_leaveFootprint(foot, 1);
        }
    } else if (walker->feet_crush) {
        walker->foot_times[foot] = 0.7f;
    }
}

// Sets up an AT-ST that has an animation: all of an AT-ST's, its animations and what aims at it.
void RS_atstInitAnimated(OBJaTST *walker, const char *const *animations, int count, const char *class_name)
{
    RS_setUpAtst(walker);
    walker->object_flags |= OBJECT_NO_LOCK_ON;
    RS_astLoadAnimations(*walker, count, &atst_animations, class_name, animations, atst_animations.name_count, 0);
    RS_astSetEventCallback(*walker, RS_atstOnAnimationEvent);
    walker->RS_setAimNodes(atst_aim_nodes, 1);
    walker->RS_resetParts();
    walker->unk_2a0 = 1;
    if (walker->affiliation == SIDE_REBEL)
        RS_objectAddType(walker, GRP_TARGET_CLASS_REBEL_WALKER);
    else
        RS_objectAddType(walker, GRP_TARGET_CLASS_IMPERIAL_WALKER);
    walker->feet_crush = 0;
    walker->foot_times[0] = walker->foot_times[1] = 0.0f;
}

// Updates an AT-ST for one frame: its weapons, then a foot that has just been put down crushes what is below it, and its animation.
void OBJaTST::RS_update()
{
    RS_weaponsUpdate(*this);
    for (int i = 0; i < 2; i++) {
        if (foot_times[i] != 0.0f) {
            Transform foot;

            RS_modelGetNodeTransform(&foot, model_handle, &transform, atst_foot_nodes[i]);
            float size = 0.6f;
            RS_damageArea(&foot.position, size, size, 1000000, 1, 0, WObject::handle, 1, WObject::handle);
            foot_times[i] -= frame_seconds;
            if (foot_times[i] < 0.0f)
                foot_times[i] = 0.0f;
        }
    }
    RS_astUpdate(*this);
}

// Sets up an AT-ST that the computer controls, with what the level says about it: its animations, its path and its weapon.
void OBJaTSTAI::RS_initFromLevel(L3DaTST *l3d_obj)
{
    if (current_game->has_no_landscape)
        RS_atstInitAnimated(this, atst_other_animation_names, 8, "ATSTAI");
    else
        RS_atstInitAnimated(this, atst_animation_names, 8, "ATSTAI");
    AIMOVEwalker::RS_initFromLevel(l3d_obj, 3, 2, l3d_obj->is_attacking);
    if (!bot) {
        weapon.RS_set(this, -1, l3d_obj, 0);
        RS_addWeapon(&weapon);
        if (!current_game->has_no_landscape)
            weapon.fire_flags |= AI_FIRE_NEEDS_VIEW;
    }
    RS_astStartPlaying(*this);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_ATST);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    aim_angles[0] = 0.0f;
    aim_angles[1] = 0.0f;
    feet_crush = 1;
    has_blown_up = 0;
}

// It walks and aims. Once it is destroyed it falls, then its head blows up, and others can walk on what is left.
void OBJaTSTAI::RS_update()
{
    AIMOVEwalker &move = *this;
    int control = move.control;

    RS_aiUpdate(frame_seconds);
    move.RS_updateWalk();
    if (move.control != control && control == 0) { // it has just left its path: puts it on the ground
        Transform &transform = RS_changeTransform();

        transform.position.u.values[1] = RS_aiMoveGetGroundHeight(&move, transform.position.u.values[0], transform.position.u.values[1] + 2.0f,
                                                                  transform.position.u.values[2], 0, 0, 0, 0);
    }
    if (state != WALKER_DESTROYED)
        RS_atstTurnHeadToTarget(*this);
    else
        RS_turnAtstHead(this, aim_angles[0], aim_angles[1]);
    if (state == WALKER_DESTROYED) {
        if (!(walker_flags & WALKER_LIES_DOWN) && RS_astGetProgress(this) >= 1.0f) {
            RS_atstHeadBlowUp(this, is_small_explosion);
            walker_flags |= WALKER_LIES_DOWN;
            if (!RS_objectHasType(this, GRP_WALKABLE))
                RS_objectAddType(this, GRP_WALKABLE);
        }
    }
    OBJaTST::RS_update();
}

// Turns the head of an AT-ST that the computer controls towards its target, or straight ahead if it has none.
void RS_atstTurnHeadToTarget(OBJaTSTAI &walker)
{
    if (RS_isUpdateDue(walker)) {
        R3Object *target = 0;
        int point = 0;

        if (walker.bot) {
            target = RS_handleToObject(walker.bot->targets.target);
            point = walker.bot->targets.target_point;
        } else {
            WeaponTarget *weapon_target = RS_aiGetWeaponTarget(&walker);

            if (weapon_target) {
                target = RS_handleToObject(weapon_target->object_handle);
                point = weapon_target->point;
            }
        }

        int has_target = 0;
        if (target) {
            const Transform &transform = walker.transform;
            Vec3 place;

            if (!target->RS_getAimPoint(point, &place))
                place = target->transform.position;
            RS_aimNodeAtPlace(0, walker.model_handle, &transform, &place, &walker.aim_angles[0], &walker.aim_angles[1], 1.3264502f, -1.3264502f,
                              0.6981317f, -0.80285144f, 2.0943952f, RS_getUpdateTime(walker), 1);
            has_target = 1;
        }
        if (!has_target)
            walker.RS_relaxAim(&walker.aim_angles[0], &walker.aim_angles[1]);
        RS_turnAtstHead(&walker, walker.aim_angles[0], walker.aim_angles[1]);
    }
}

// The head of an AT-ST blows up, once: it goes off with two effects, and is hidden from then on.
void RS_atstHeadBlowUp(OBJaTSTAI *walker, int)
{
    if (!walker->has_blown_up) {
        Vec3 place;
        GroundHit hit;
        Message message;

        RS_modelGetNodePosition(&place, walker->model_handle, &walker->transform, 15);
        hit.RS_setNoObject(place);
        message.RS_setHit(-1, 0, -1, 0, 0, 0, &hit);
        if (walker->is_small_explosion)
            RS_eventPlayFromHitAtObject(walker, &message, "generic_xplo_small");
        else
            RS_eventPlayFromHitAtObject(walker, &message, "atst_head_explo");
        RS_eventPlayFromHitAtObject(walker, &message, "VFX_atstheadBlowUp");
        RS_hideAtstHead(walker);
        walker->has_blown_up = 1;
    }
}

unsigned int ATSTWeapons::RS_getWeaponCount()
{
    return 2;
}

// The callback for the nodes of an AT-AT's or an AT-ST's model once its head has blown up: asks the walker (OBJaTSTbase::RS_changeNodeMatrix).
int RS_atstHeadNodeDrawCb(NodeCallbackInfo *info)
{
    R3Object *walker = static_cast<R3Object *>(info->user);

    return walker->RS_changeNodeMatrix(info);
}

OBJaTST::OBJaTST(int type) : OBJaTSTbase(type), AstHandlerWalker(this)
{
    gun_angles[0] = 0.0f;
    gun_angles[1] = 0.0f;
    is_gun_turned = 0;
}

// It can use another object's muzzle: none at first.
void ATSTLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    shooter_handle = -1;
    RS_resetSettings(0);
}

void ATSTLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

// Mode 2 begins with the first muzzle.
void ATSTLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    if (fire_mode == 2)
        next_muzzle = 0;
}

void ATSTLaser::RS_setMuzzle(int object_handle, int muzzle)
{
    shooter_handle = object_handle;
    RS_laserSetMuzzleOfObject(this, muzzle, object_handle);
}

// Sets up the weapons of an AT-ST: its laser, with other settings if has_no_landscape of the global object is set, and its rockets.
void ATSTWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSetSettings(&laser, &atst_laser_params_no_landscape, &atst_laser_shot_params_no_landscape, &atst_laser_aim_limit);
    else
        RS_laserSetSettings(&laser, &atst_laser_params, &atst_laser_shot_params, &atst_laser_aim_limit);

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&atst_rocket_shot_params, &atst_rocket_homing_params);
    rocket.RS_setMuzzleNode(3);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 2;
}

WPNCtrlBase *ATSTWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

int ATSTWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

void ATSTWeapons::RS_setWeaponMuzzle(int object_handle, int muzzle)
{
    ATSTLaser &laser = this->laser;
    laser.shooter_handle = object_handle;
    RS_laserSetMuzzleOfObject(&laser, muzzle, object_handle);
}

void OBJaTSTbase::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up an AT-ST: its model and its weapons.
void OBJaTSTbase::RS_init()
{
    RS_setUpAtst(this);
}

void OBJaTSTbase::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Only its weapons.
void OBJaTSTbase::RS_update()
{
    RS_weaponsUpdate(*this);
}

extern "C" {

int RS_atstDestroyed(OBJaTSTbase *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_atstDestroy");
    RS_eventPlayFromHitAtObject(object, message, "atst_explo");
    return 1;
}

}

// Leaves the print of one of the AT-ST's feet when it is put down.
void OBJaTSTbase::RS_leaveFootprint(int foot, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, atst_foot_nodes[foot]);
        RS_eventPlayAtPlace(&place, "VFX_footprintATST");
    }
}

// The sound of a walker firing: its laser (weapon 0) or its other weapon.
void OBJaTSTbase::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "atst_laser");
    else
        RS_eventPlayAtPlace(sound_object, "atst_missile");
}

// The sound of a foot when it is put down: on the ground or in water.
void OBJaTSTbase::RS_playFootSound(int foot, int is_in_water, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, atst_foot_nodes[foot]);
        switch (is_in_water) {
        case 0:
            RS_eventPlayAtPlace(&place, "atst_footstep");
            break;
        case 1:
            RS_eventPlayAtPlace(&place, "atst_footstep_water");
            break;
        default:
            RS_eventPlayAtPlace(&place, "atst_footstep");
            break;
        }
    }
}

// Moves the hidden node, the head that has blown up, so far down that nobody sees it.
int OBJaTSTbase::RS_changeNodeMatrix(NodeCallbackInfo *info)
{
    if (info->node == hidden_node) {
        fn_8003ED90(info->matrix, 0.0f, -10000.0f, 0.0f);
        return 1;
    }
    return 0;
}

// Hides the head of an AT-ST, because it has blown up.
void RS_atstHideHead(OBJaTSTbase *walker)
{
    walker->hidden_node = ATST_HEAD_NODE;
    RS_modelInstanceSetNodeCallback(walker->model_handle, 1, 0, RS_atstHeadNodeDrawCb, walker);
}

void OBJaTST::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJaTST::RS_resetParts()
{
    gun_angles[0] = 0.0f;
    gun_angles[1] = 0.0f;
    is_gun_turned = 1;
}

// Passes the values of two parts on to the animation, if they have changed.
void OBJaTST::RS_poseParts()
{
    if (is_gun_turned) {
        RS_astSetPartValue(*this, 7, gun_angles[0]);
        RS_astSetPartValue(*this, 7 + 1, gun_angles[1]);
        is_gun_turned = 0;
    }
}

// 0 in a level without a landscape.
int OBJaTST::RS_getTurnAnimation()
{
    return current_game->has_no_landscape ? 0 : 6;
}

// 0 in a level without a landscape.
int OBJaTST::RS_getTurnBackAnimation()
{
    return current_game->has_no_landscape ? 0 : 7;
}

// Turns an AT-ST's head: to the side by up to 76 degrees, up by up to 40, down by up to 46. The angles are in radians.
void RS_atstTurnHead(OBJaTST *walker, float side, float up)
{
    if (side > 1.3264502f)
        side = 1.3264502f;
    else if (side < -1.3264502f)
        side = -1.3264502f;
    if (up > 0.6981317f)
        up = 0.6981317f;
    else if (up < -0.80285144f)
        up = -0.80285144f;
    RS_astSetPartValue(*walker, 11, side);
    RS_astSetPartValue(*walker, 12, -up);
}

AIfire *AIMOVEaTST::RS_getMainWeapon()
{
    return &static_cast<OBJaTSTAI *>(object)->weapon;
}

AstHandler *AIMOVEaTST::RS_aiGetAnimation()
{
    return static_cast<OBJaTSTAI *>(object);
}

float AIMOVEaTST::RS_getObstacleHeight()
{
    return 3.0f;
}

// It is animated up to longer distances in a level without a landscape.
void AIMOVEaTST::RS_getAnimationRange(float *start, float *end)
{
    if (current_game->has_no_landscape) {
        *start = 40.0f;
        *end = 400.0f;
    } else {
        *start = 20.0f;
        *end = 200.0f;
    }
}

OBJaTSTAI *OBJaTSTAI::RS_create(int type)
{
    return new OBJaTSTAI(type);
}

// An object with weapons is removed from the level: releases its weapons and its model, then deletes it.
void OBJaTSTAI::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

static inline R3Object *RS_getHitObject(const GroundHit &hit)
{
    return RS_handleToObject(hit.object_handle);
}

// What an AT-ST that the computer controls does not do in every frame: it treads on the first object that a ball with a radius of 1.5 meters touches,
// 3 meters above the walker's place and moving forward a little. That gets a message with 100 damage.
int OBJaTSTAI::RS_updateInTurn(float seconds)
{
    AIMOVE &move = *this;
    RS_aiMoveUpdateInTurn(&move, seconds);

    const R3Object *object = move.object;
    const Transform &transform = object->transform;
    GroundHit hit;
    Vec3 start;
    int handle = object->WObject::handle;

    start.u.values[0] = transform.position.u.values[0];
    start.u.values[1] = transform.position.u.values[1] + 3.0f;
    start.u.values[2] = transform.position.u.values[2];
    if (RS_collideSweep(&start, &transform.rotation[2], 0.1f, 1.5f, 28, &hit, 0, 0, &handle, 1)) {
        R3Object *target = RS_getHitObject(hit);

        if (target) {
            Message message;

            RS_initMessage(message);
            message.shot_handle = handle;
            message.damage = 100;
            message.hit = &hit;
            message.type = MESSAGE_CLOSE_HIT;
            RS_objectSendMessage(&message, target);
        }
    }
    return 1;
}

// It shoots from its head: part 0 of its model.
void OBJaTSTAI::RS_aiGetMuzzleTransform(Transform *result)
{
    RS_modelGetNodeTransform(result, model_handle, &transform, 0);
}

// A walker that the computer controls gets a message: remembers it, and passes it on to the AI.
int OBJaTSTAI::RS_handleMessage(Message *message)
{
    was_hit = 1;
    return RS_takeHit(message, 0);
}

// An AT-ST is destroyed: the effects, others for rolling and swinging logs. Returns whether is_falling is set.
int OBJaTSTAI::RS_destroyObject(Message *message)
{
    if (message->weapon == WEAPON_ID_ROLLING_LOG)
        RS_eventPlayFromHitAtObject(this, message, "VFX_atstRollingLog");
    else if (message->weapon == WEAPON_ID_SWINGING_LOG)
        RS_eventPlayFromHitAtObject(this, message, "VFX_atstSwingingLog");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_atstKill");
    return is_falling ? 1 : 0;
}

// Called by an event of the effects when an AT-ST is destroyed: its head blows up, or it falls with sparks and maybe smoke. There is one function for each of the three
// ways.
void RS_atstDestroyedHeadBlowsUp(R3Object *object, const EffectPlace *)
{
    RS_atstFall(static_cast<OBJaTSTAI &>(*object), false, true);
}

// Called by an event of the effects when an AT-ST is destroyed: its head blows up, or it falls with sparks and maybe smoke. There is one function for each of the three
// ways.
void RS_atstDestroyedWithSmoke(R3Object *object, const EffectPlace *)
{
    RS_atstFall(static_cast<OBJaTSTAI &>(*object), true, true);
}

// Called by an event of the effects when an AT-ST is destroyed: its head blows up, or it falls with sparks and maybe smoke. There is one function for each of the three
// ways.
void RS_atstDestroyedWithSparks(R3Object *object, const EffectPlace *)
{
    RS_atstFall(static_cast<OBJaTSTAI &>(*object), true, false);
}

// An AT-ST that the computer controls is destroyed: it stops and falls. With is_burning there are sparks and, seven out of ten times if has_smoke is
// set, smoke; otherwise its head blows up.
void RS_atstFall(OBJaTSTAI &walker, int is_burning, int has_smoke)
{
    walker.is_falling = 1;
    walker.flags |= TRANSFORM_CHANGED;

    Transform &transform = walker.transform;
    transform.speed = 0.0f;
    transform.velocity.u.values[0] = 0.0f;
    transform.velocity.u.values[1] = 0.0f;
    transform.velocity.u.values[2] = 0.0f;
    walker.RS_applyTransform();
    walker.is_small_explosion = is_burning;
    if (is_burning) {
        RS_fxSpawnCustomSparks(&walker, EffectPlace(&walker), &fxparam_atst_spraks);
        if (has_smoke && RS_randIntMax(100) < 70)
            RS_fxSpawnSmoke(&walker, EffectPlace(&walker), &fxparam_atst_head_smoke_grnd, 0);
        walker.RS_destroy(8, 0.8f, -1);
    } else {
        RS_atstHeadBlowUp(&walker, 0);
        walker.RS_destroy(3, 1.0f, -1);
    }
    walker.object_flags |= OBJECT_HAS_DESTROYED_MODEL;
}

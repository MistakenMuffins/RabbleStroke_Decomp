// The classes OBJaTAT, ATATLaser, ATATWeapons, OBJaTATbase, AIMOVEaTAT and more.

#define Transform ST

class type_info;
#pragma implementation "OBJaTAT"
#pragma implementation "AstHandlerWalker"
#pragma implementation "ATATWeapons"
#pragma implementation "OBJaTATbase"
#pragma implementation "ATATLaser"
#pragma implementation "AIMOVEaTAT"
#pragma implementation "OBJaTATAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "characters/character.h"
#include "common.h"
#include "effects/effect.h"
#include "effects/impact.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "levels/level_numbers.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "player_craft/player_gun.h"
#include "player_craft/player_walker.h"
#include "system/array.h"
#include "system/array_code.h"
#include "tiles/tile_map.h"
#include "vehicles/atat_hatch.h"
#include "weapons/laser.h"

// The first two are ANIMATION_EVENT_FOOT_DOWN and ANIMATION_EVENT_FOOT_UP.
enum { ATAT_EVENT_FOOT_CRUSHES = 2, ATAT_EVENT_FALL = 3, ATAT_EVENT_FALL_SIDE = 4, ATAT_EVENT_FALL_OTHER_SIDE = 5 };

enum { ATAT_FALL_DAMAGE = 1000000 };
enum { ATTACH_POINT_COUNT = 8 };

extern const int atat_laser_muzzles[2]; // the muzzles: nodes of the model
extern const LaserParams atat_laser_params;
extern const LaserParams atat_laser_params_no_landscape;
extern const LaserShotParams atat_laser_shot_params;
extern const LaserShotParams atat_laser_shot_params_no_landscape;
extern const float atat_laser_aim_limit;

extern "C" {

void fn_7F231A00(OBJaTATAI *);

}

template <> inline void Array<CAMERAzone *>::RS_resize(unsigned int new_capacity, int keep)
{
    RS_arrayResize((Array4 *)this, new_capacity, keep);
}

// The hatch of an AT-AT.
Vec3 atat_hatch_offset = VEC3(0.0f, 2.0f, 0.0f);

Vec3 atat_hatch_size = VEC3(5.0f, 3.0f, 4.0f);

// Dust and pieces of snow, or water, that fly up where a part of a falling AT-AT hits the ground: puffs of smoke along the way from that part to
// another one. Over water it is a splash with drops, and only where has_no_landscape of the level is set. UNUSED: walker and height.
void RS_atatThrowUpDust(OBJaTATbase *walker, const Vec3 *place, const Vec3 *way, int is_water, float height)
{
    Vec3 direction;
    float length = VecNormalize(&direction, way);
    int count;
    Color color;

    if (current_game->has_no_landscape)
        count = (int)RS_clamp(length * 3.0f, 15.0f, 30.0f);
    else
        count = (int)RS_clamp(length, 1.0f, 4.0f);

    if (!is_water) {
        if (RS_landscapeSampleColor(&color, place)) {
            color.a = 128;
        } else {
            color.r = color.g = color.b = 64;
            color.a = 128;
        }
        RS_vfxColorGetAtPlace(&color, VFX_COLOR_SURFACEDUST, place);
        for (; count > 0; count--) {
            Vec3 position;
            Vec3 velocity;
            Vec3 fall;

            position.RS_setAlong(*place, *way, RS_randFloat());
            if (current_game->has_no_landscape) {
                velocity.RS_setScaled(y_vector, RS_randRange(10.0f, 14.0f));
                RS_rotateAroundAxisDeg(velocity, velocity, direction, RS_randRange(30.0f, 60.0f));
                fall.RS_setScaled(minus_y_vector, RS_randRange(9.0f, 12.0f));
                RS_randDirectionNear(&fall, &fall, 20.0f);
                RS_fxSpawnSmokePuff(&position, 4.0f, 5.0f, RS_randRange(1.0f, 1.4f), 8.0f, 2.0f, RS_randIntMax(7), 0.0f, 40.0f, 1, &color, &velocity,
                    &fall);
            } else {
                velocity.RS_setScaled(y_vector, RS_randRange(3.7f, 7.0f));
                RS_rotateAroundAxisDeg(velocity, velocity, direction, RS_randRange(30.0f, 60.0f));
                fall.RS_setScaled(minus_y_vector, RS_randRange(1.3f, 3.5f));
                RS_randDirectionNear(&fall, &fall, 20.0f);
                RS_fxSpawnSmokePuff(&position, 5.0f, 8.0f, RS_randRange(1.0f, 1.6f), 6.0f, 1.0f, RS_randIntMax(3),
                                    RS_randRange(0.0f, retrace_seconds * 3.0f), 20.0f, 1, &color, &velocity, &fall);
            }
        }
    } else if (current_game->has_no_landscape) {
        Transform middle;
        WaterSplashSettings splash;

        RS_vfxColorGetAtPlace(&color, VFX_COLOR_WATER, place);
        color.a = 64;
        middle.position.RS_setAlong(*place, *way, 0.5f);
        middle.rotation[1] = y_vector;
        VecNormalize(&middle.rotation[2], way);
        RS_vec3Cross(&middle.rotation[0], &middle.rotation[1], &middle.rotation[2]);
        middle.velocity.RS_clear();
        middle.speed = 0.0f;
        middle.scale = 1.0f;
        RS_transformStraightenAround(&middle, 1);
        splash.start_size.RS_set(0.1f, RS_randRange(30.0f, 50.0f), length * 1.2f);
        splash.end_size.RS_set(2.0f, RS_randRange(60.0f, 150.0f), length * 2.5f);
        splash.time = RS_randRange(0.8f, 1.3f);
        splash.start_progress = splash.time * RS_randFloatMax(0.4f);
        splash.fade_start = 0.5f;
        splash.tint_b = color;
        splash.tint_a = color;
        splash.tint_is_range = 0;
        RS_waterSplashAdd(&middle, &splash);
        count = (int)RS_clamp(length, 1.0f, 4.0f);
        for (; count > 0; count--) {
            Vec3 position;
            Vec3 velocity;
            Vec3 fall;

            position.RS_setAlong(*place, *way, RS_randFloat());
            velocity.RS_setScaled(y_vector, RS_randRange(10.0f, 14.0f));
            RS_rotateAroundAxisDeg(velocity, velocity, direction, RS_randRange(5.0f, 10.0f));
            fall.RS_setScaled(minus_y_vector, RS_randRange(9.0f, 12.0f));
            RS_randDirectionNear(&fall, &fall, 20.0f);
            RS_vfxColorGetAtPlace(&color, VFX_COLOR_WATER, &position);
            color.a = RS_randIntRange(16, 48);
            RS_fxSpawnSmokePuff(&position, 10.0f, 6.0f, RS_randRange(2.0f, 5.0f), 8.0f, 2.0f, RS_randIntMax(3), 0.0f,
                                40.0f, 1, &color, &velocity, &fall);
        }
    }
}

// While an AT-AT falls: each part of it that comes to the ground, or below the water, throws up dust towards one or two other parts, once.
// When the fall is over that is done for all that are left, and there is nothing more to look at.
void RS_atatThrowUpFallDust(OBJaTATbase *walker, int is_over)
{
    if (!walker->fall_points)
        return;

    for (int i = 0; i < walker->fall_point_count; i++) {
        if (!walker->has_hit_ground[i]) {
            Vec3 place;
            Vec3 other;
            Vec3 way;
            float ground;
            float water;

            RS_modelGetNodePosition(&place, walker->model_handle, &walker->transform, walker->fall_points[i].node);
            if (!RS_landscapeGetHeights(place.u.values[0], place.u.values[2], &ground, &water, 0, 0))
                return;
            int is_water = water > ground;
            if (place.u.values[1] <= RS_larger(water, ground) || is_over) {
                walker->has_hit_ground[i] = 1;
                if (walker->fall_points[i].other_nodes[0] != -1) {
                    RS_modelGetNodePosition(&other, walker->model_handle, &walker->transform, walker->fall_points[i].other_nodes[0]);
                    way.RS_setDifference(other, place);
                    RS_atatThrowUpDust(walker, &place, &way, is_water, water);
                }
                if (walker->fall_points[i].other_nodes[1] != -1) {
                    RS_modelGetNodePosition(&other, walker->model_handle, &walker->transform, walker->fall_points[i].other_nodes[1]);
                    way.RS_setDifference(other, place);
                    RS_atatThrowUpDust(walker, &place, &way, is_water, water);
                }
            }
        }
    }
    if (is_over)
        walker->fall_points = 0;
}

// What the animations of the AT-AT pass on: a foot is put down or lifted, or a part of it hits the ground when it falls. That crushes what is
// below it and shakes the picture.
void RS_atatOnAnimationEvent(AnimEvent *event)
{
    OBJaTAT *walker = static_cast<OBJaTAT *>(event->player->handler);
    unsigned char foot = (unsigned char)*(const float *)event->values;
    Transform foot_place;
    int is_in_water = 0;
    int part;
    const Transform *transform = &walker->transform;

    RS_modelGetNodeTransform(&foot_place, walker->model_handle, transform, atat_foot_nodes[foot]);
    if (RS_levelHistoryGet(&part, 0) != LEVEL_NUMBER_W_04_OMEGA4 || part != 2) {
        float ground;
        float water;

        RS_landscapeGetHeights(foot_place.position.u.values[0], foot_place.position.u.values[2], &ground, &water, 0, 0);
        is_in_water = water > ground;
    }

    switch (event->number) {
    case ANIMATION_EVENT_FOOT_DOWN:
        if (is_in_water)
            walker->RS_playFootSound(foot, 1, 1);
        else
            walker->RS_playFootSound(foot, 0, 1);
        walker->RS_leaveFootprint(foot, 1);
        RS_playerManagerShake(player_manager, -1, 0, &transform->position, 20.0f);
        break;
    case ANIMATION_EVENT_FOOT_UP:
        if (is_in_water)
            walker->RS_playFootSound(foot, 1, 0);
        else
            walker->RS_playFootSound(foot, 0, 0);
        break;
    case ATAT_EVENT_FOOT_CRUSHES:
        RS_damageArea(&foot_place.position, 2.5f, 2.5f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        break;
    case ATAT_EVENT_FALL:
        RS_damageArea(&transform->position, 10.0f, 5.0f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        RS_playerManagerShake(player_manager, -1, 1, &transform->position, 40.0f);
        break;
    case ATAT_EVENT_FALL_SIDE: {
        Vec3 place;

        place.RS_setAlong(transform->position, transform->rotation[0], 2.0f);
        place.RS_setAlong(place, transform->rotation[2], -6.8f);
        RS_damageArea(&place, 2.0f, 5.0f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        place.RS_setAlong(transform->position, transform->rotation[0], 14.4f);
        place.RS_setAlong(place, transform->rotation[2], 12.8f);
        RS_damageArea(&place, 2.4f, 5.0f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        place.RS_setAlong(transform->position, transform->rotation[0], 10.0f);
        place.RS_setAlong(place, transform->rotation[2], 2.0f);
        RS_damageArea(&place, 10.4f, 5.0f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        RS_playerManagerShake(player_manager, -1, 1, &transform->position, 40.0f);
        break;
    }
    case ATAT_EVENT_FALL_OTHER_SIDE: {
        Vec3 place;

        place.RS_setAlong(transform->position, transform->rotation[0], 0.8f);
        place.RS_setAlong(place, transform->rotation[2], -6.4f);
        RS_damageArea(&place, 3.4f, 5.0f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        place.RS_setAlong(transform->position, transform->rotation[0], -7.2f);
        place.RS_setAlong(place, transform->rotation[2], 2.0f);
        RS_damageArea(&place, 10.8f, 5.0f, ATAT_FALL_DAMAGE, 1, 0, walker->WObject::handle, 1, -1);
        RS_playerManagerShake(player_manager, -1, 1, &transform->position, 40.0f);
        break;
    }
    }
}

// Finds the nearest point of an object that a tow cable can be attached to.
int OBJaTAT::RS_findTowPoint(const Transform *source, float range, int *nearest_point, int any_direction)
{
    const Transform &transform = this->transform;
    Vec3 difference;
    const Sphere *sphere = RS_getSphere();

    if (!sphere)
        difference.RS_setDifference(source->position, transform.position);
    else
        difference.RS_setDifference(source->position, sphere->center);

    if (difference.RS_dot(difference) > range * range)
        return 0;

    float nearest_distance = 1e37f;
    *nearest_point = -1;

    for (int i = 0; i < TOW_CABLE_POINTS; i++) {
        Vec3 position;

        RS_modelGetNodePosition(&position, model_handle, &transform, atat_tow_nodes[i]);
        difference.RS_setDifference(position, source->position);

        float distance = RS_vec3Length(&difference);

        // The number is the cosine of 100 degrees.
        if (distance != 0.0f && distance <= nearest_distance
            && (any_direction || source->rotation[2].RS_dot(difference) / distance <= -0.17364818f)) {
            *nearest_point = i;
            nearest_distance = distance;
        }
    }

    return *nearest_point != -1;
}

// With one of the two lists of animations.
static inline void RS_setUpAnimations(OBJaTATAI *walker, const char *const *animations, const char *class_name)
{
    RS_setUpAtat(walker);
    walker->object_flags |= OBJECT_NO_LOCK_ON;
    RS_astLoadAnimations(*walker, 10, &atat_animations, class_name, animations, atat_animations.name_count, 0);
    RS_astSetEventCallback(*walker, RS_atatOnAnimationEvent);
    walker->RS_setAimNodes(atat_aim_nodes, 5);
}

// Sets up an AT-AT that the computer controls, with what the level says about it: its model and laser, its animations, its path, its weapon and the
// camera zone around it.
void OBJaTATAI::RS_initFromLevel(L3DaTAT *l3d_obj)
{
    if (current_game->has_no_landscape)
        RS_setUpAnimations(this, atat_other_animation_names, "ATATAI");
    else
        RS_setUpAnimations(this, atat_animation_names, "ATATAI");
    hidden_view = -1;
    AIMOVEwalker::RS_initFromLevel(l3d_obj, 3, 2, 1);
    weapon.RS_set(this, -1, l3d_obj, 0);
    RS_addWeapon(&weapon);
    if (!current_game->has_no_landscape)
        weapon.fire_flags |= AI_FIRE_NEEDS_VIEW;
    RS_astStartPlaying(*this);
    RS_objectAddType(this, GRP_AI_TOWCABLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    head_angles[0] = 0.0f;
    head_angles[1] = 0.0f;
    RS_atatResetHatchHints(this);
    craft_after_gun = PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
    hatch = -1.0f;
    RS_atatAddCameraZone(this);
    is_counted = 1;
    if (l3d_obj->unk_214)
        walker_flags |= 1;
    fall_kind = -1;
}

// Turns an angle in radians back to 0 by one frame's part.
static inline void RS_turnBack(float *angle)
{
    if (*angle > 0.0f) {
        *angle -= frame_seconds * 0.87266463f;
        if (*angle < 0.0f)
            *angle = 0.0f;
    } else if (*angle < 0.0f) {
        *angle += frame_seconds * 0.87266463f;
        if (*angle > 0.0f)
            *angle = 0.0f;
    }
}

// Updates an AT-AT that the computer controls for one frame: its way, its animation and its weapons. While it falls: what hits the ground, its head that may
// blow up, and that turns back to the front. Otherwise the head turns towards its target.
void OBJaTATAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    AIMOVEwalker::RS_updateWalk();
    RS_astUpdate(*this);
    RS_weaponsUpdate(*this);
    RS_atatThrowUpFallDust(this, lies_on_ground);
    RS_updateAtatHeadTime(this);

    // Whether it lies on the ground.
    switch (RS_getAnimation()) {
    case ATAT_FALL_FORWARD:
        if (RS_getProgress() >= 0.83f)
            lies_on_ground = 1;
        break;
    case ATAT_FALL_COLLAPSE:
        if (RS_getProgress() >= 0.8f)
            lies_on_ground = 1;
        break;
    case ATAT_FALL_SIDE:
        if (RS_getProgress() >= 0.85f)
            lies_on_ground = 1;
        break;
    }

    if (RS_getAnimation() != 0) {
        if (state != WALKER_DESTROYED) {
            RS_atatTurnHeadToTarget(*this);
        } else {
            RS_turnBack(&head_angles[0]);
            RS_turnBack(&head_angles[1]);
            RS_turnAtatHead(*this, head_angles[0], head_angles[1]);
        }
    }

    RS_atatUpdateHatchHints(this);
    if (hatch >= 0.0f) {
        hatch += frame_seconds;
        if (hatch > 1.0f)
            hatch = 1.0f;
        RS_astSetPartValue(*this, 26, hatch);
    }
}

// An event of the level's script for an AT-AT that the computer controls: whether the player gets the hint that he can get into it, that he gets off its gun
// again, and one that only his gun gets.
void OBJaTATAI::RS_userEvent(unsigned int event, int, float)
{
    switch (event) {
    case 0:
        can_be_boarded = 1;
        break;
    case 1:
        can_be_boarded = 0;
        break;
    case 2:
        if (hidden_view >= 0) {
            Transform place;

            RS_getPartTransform(this, &place, 7);
            place.position.RS_setAlong(place.position, place.rotation[1], -5.0f);
            RS_playerManagerSwapCraft(player_manager, hidden_view, craft_after_gun, &place, 0);
            RS_atatSetGunner(this, -1, 0);
        }
        break;
    case 10:
        if (hidden_view >= 0) {
            PLAYER *player = player_manager->RS_getPlayer(hidden_view);

            if (player) {
                OBJaTATGunPlayer *gun_player = dynamic_cast<OBJaTATGunPlayer *>(player);

                if (gun_player)
                    gun_player->RS_keepWalkerPlace();
            }
        }
        break;
    }
}

// A message for an AT-AT that the computer controls. MESSAGE_SELF_DESTRUCT makes it fall forward, MESSAGE_COLLAPSE in on itself, and
// MESSAGE_FROM_SCRIPT to the side. Anything else hits the player at its gun, if there is one. Hits on three nodes of an AT-AT that lies on the ground
// go to its AI at once.
int OBJaTATAI::RS_handleMessage(Message *message)
{
    int falls = 0;

    was_hit = 1;
    switch (message->type) {
    case MESSAGE_SELF_DESTRUCT:
        AIMOVEwalker::RS_destroy(ATAT_FALL_FORWARD, 1.0f, -1);
        RS_atatFallSound(*this, ATAT_FALL_FORWARD);
        RS_startAtatFall(this, 2);
        falls = 1;
        break;
    case MESSAGE_COLLAPSE:
        if (message->weapon == WEAPON_ID_GRENADE_INSIDE)
            head_time = 0.4f;
        AIMOVEwalker::RS_destroy(ATAT_FALL_COLLAPSE, 1.0f, -1);
        RS_atatFallSound(*this, ATAT_FALL_COLLAPSE);
        RS_startAtatFall(this, 0);
        falls = 1;
        break;
    case MESSAGE_FROM_SCRIPT:
        AIMOVEwalker::RS_destroy(ATAT_FALL_SIDE, 1.0f, -1);
        RS_atatFallSound(*this, ATAT_FALL_SIDE);
        RS_startAtatFall(this, 1);
        falls = 1;
        break;
    default: {
        int is_damaged = 1;

        if (hidden_view >= 0) {
            PLAYER *player = player_manager->RS_getPlayer(hidden_view);

            if (player)
                return player->RS_getObject()->RS_handleMessage(message);
            return -1;
        }
        if (state == WALKER_DESTROYED && message->weapon != WEAPON_ID_SMALL_LASER && message->hit) {
            int node = message->hit->hit_id - 1;

            if (node == RS_modelNamedNode(model_handle, 71) || node == RS_modelNamedNode(model_handle, 72)
                || node == RS_modelNamedNode(model_handle, 73)) {
                RS_takeHit(message, 0);
                is_damaged = 0;
            }
        }
        if (is_damaged)
            RS_showHit(message);
        break;
    }
    }
    if (falls)
        RS_objectRemoveType(this, GRP_AI_TOWCABLE);
    return -1;
}

// An AT-AT is destroyed: the explosions, and a black mark on the ground below the node 74 of its model.
int OBJaTAT::RS_destroyed(Message *message)
{
    Transform place;
    Matrix34 matrix;

    RS_eventPlayFromHitAtObject(this, message, "VFX_atatDestroy");
    RS_eventPlayFromHitAtObject(this, message, "generic_xplo_small");

    PSMTXConcat(matrix, this->matrix, *RS_modelInstanceGetNodeMatrix(model_handle, RS_modelNamedNode(model_handle, 74), 0));
    place = transform;
    RS_mtxGetColumn(&place.position, 3, matrix);
    switch (fall_style) {
    case 0:
    case 1:
        RS_eventPlayAtPlace(&place, "VFX_atatDestroyScorch");
        break;
    case 2:
        RS_eventPlayAtPlace(&place, "VFX_atatDestroyScorch");
        break;
    }
    return 1;
}

extern "C" {

// A tow cable has tripped an AT-AT. It falls in one of three ways, by chance; in water only in the last two, one after the other from frame to frame.
void RS_atatTowTrip(OBJaTATAI *walker, int sender)
{
    RS_objectRemoveType(walker, GRP_AI_TOWCABLE);
    AI &ai = *walker;
    RS_aiRemoveFromSides(&ai);

    int kind = RS_randInt() % 3;
    const Transform &transform = walker->transform;
    float ground;
    float water;
    if (RS_landscapeGetHeights(transform.position.u.values[0], transform.position.u.values[2], &ground, &water, 0, 0))
        if (water > ground)
            kind = (current_game->frame & 1) + 1;

    int animation;
    switch (kind) {
    case 0:
        animation = ATAT_FALL_FORWARD;
        RS_startAtatFall(walker, 2);
        break;
    case 1:
        animation = ATAT_FALL_COLLAPSE;
        RS_startAtatFall(walker, 0);
        break;
    case 2:
    default:
        animation = ATAT_FALL_SIDE;
        RS_startAtatFall(walker, 1);
        break;
    }
    walker->fall_kind = kind;
    switch (animation) {
    case ATAT_FALL_FORWARD:
        RS_eventPlayAtObject(*walker, "atat_die_land_version1");
        break;
    case ATAT_FALL_COLLAPSE:
        RS_eventPlayAtObject(*walker, "atat_die_land_version2");
        break;
    case ATAT_FALL_SIDE:
        RS_eventPlayAtObject(*walker, "atat_die_land_version3");
        break;
    }
    walker->RS_destroy(animation, 1.0f, sender);
    RS_objectSetHealth(walker, 30, 0);
}

}

// The time of one update, or the time of this frame if there is none.
inline float RS_timeOrFrameTime(float interval)
{
    float seconds = interval;

    if (interval == 0.0f)
        seconds = frame_seconds;
    return seconds;
}

// How many seconds one update stands for, as RS_getUpdateTime.
inline float RS_getSeconds(const AstHandler &animation)
{
    float seconds = animation.update_interval;

    seconds = RS_timeOrFrameTime(seconds);
    return seconds;
}

// Turns the head of an AT-AT that the computer controls towards its target, if its model is updated in this frame: at most 26 degrees to the side, 30
// up and 25 down. With a player at its gun (see hidden_view) it looks straight ahead.
void RS_atatTurnHeadToTarget(OBJaTATAI &walker)
{
    if (!RS_isUpdateDue(walker))
        return;

    if (walker.hidden_view >= 0) {
        walker.head_angles[0] = 0.0f;
        walker.head_angles[1] = 0.0f;
    } else {
        WeaponTarget *weapon_target = RS_aiGetWeaponTarget(&walker);

        if (weapon_target) {
            R3Object *target = RS_handleToObject(weapon_target->object_handle);

            if (target) {
                const Transform &transform = walker.transform;
                Vec3 place;

                if (!target->RS_getAimPoint(weapon_target->point, &place))
                    place = target->transform.position;

                // where its two angles are
                float *side = &walker.head_angles[0];
                float *up = &walker.head_angles[1];

                RS_aimNodeAtPlace(0, walker.model_handle, &transform, &place, side, up, 0.4537856f, -0.4537856f, 0.5235988f, -0.43633232f,
                                  0.87266463f, RS_getSeconds(walker), 0);
            }
        }
    }
    RS_turnAtatHead(walker, walker.head_angles[0], walker.head_angles[1]);
}

// Whether a player stood there in the last frame.
static inline int RS_isBelowHatch(OBJaTATAI *walker, int player)
{
    return walker->players_near_hatch >> player & 1;
}

// Looks for each player on foot whether he stands below the hatch of an AT-AT: then he gets a hint what to do there, and it goes away when he leaves.
void RS_atatUpdateHatchHints(OBJaTATAI *walker)
{
    int is_destroyed = walker->state == WALKER_DESTROYED;
    Transform place = walker->transform;

    for (int i = 0; i < 2; i++) {
        PLAYERinfo *info = player_manager->RS_getInfo(i);
        PLAYER *player = info->player;

        if (!player)
            break;
        if (RS_playerStateGet(&player->player_state) || (player->type != PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER && player->type != PLAYER::PLAYER_TYPE_WEDGE))
            continue;
        if (RS_vec3DistanceSquared(&player->RS_getTransform()->position, &walker->transform.position) > 2500.0f)
            continue;

        Matrix34 matrix;
        Vec3 position;

        // BUG: place is not the walker's any more for the second player, but already moved to the hatch.
        Mtx43ToMtxScaled(&place, matrix);
        PSMTXMultVec(&place.position, matrix, &atat_hatch_offset);
        Mtx43ToMtxScaled(&place, matrix);
        RS_mtxInverse(matrix, matrix);
        PSMTXMultVec(&position, matrix, &player->RS_getTransform()->position);

        // He has to go a little farther to leave it.
        float margin = !RS_isBelowHatch(walker, i) ? 0.0f : 1.0f;
        if (!is_destroyed && RS_abs(position.u.values[0]) < atat_hatch_size.u.values[0] + margin
            && RS_abs(position.u.values[1]) < atat_hatch_size.u.values[1] + margin
            && RS_abs(position.u.values[2]) < atat_hatch_size.u.values[2] + margin) {
            int is_shown;

            if (!RS_isBelowHatch(walker, i))
                walker->players_near_hatch |= 1 << i;
            if (walker->can_be_boarded && walker->hidden_view < 0)
                is_shown = RS_hintsShowTowBoarding(&hints_switch, i, walker->WObject::handle, 7);
            else
                is_shown = RS_hintsShowTow(&hints_switch, i, walker->WObject::handle, 7);
            if (is_shown)
                walker->players_with_hint |= 1 << i;
        } else {
            if (RS_isBelowHatch(walker, i))
                walker->players_near_hatch &= ~(1 << i);
            if (walker->players_with_hint >> i & 1) {
                walker->players_with_hint &= ~(1 << i);
                RS_hintsHideTow(&hints_switch, i, walker->WObject::handle);
            }
        }
    }
}

// The hatch below an AT-AT opens after the lightsaber has cut it: sparks and ten puffs of smoke, like RS_csrtSparkExplosionEventHandlerNew with a size of
// 0.25, and its sound.
void RS_atatOpenHatch(OBJaTATAI *walker)
{
    static Color color = {255, 255, 255, 255};
    const float size = 0.25f;
    Transform place;
    Vec3 position;

    walker->hatch = 0.0f;
    RS_getPartTransform(walker, &place, 24);
    RS_eventPlayAtPlace(&place, "VFX_CSRTSparkExplosionEventHandler");
    RS_eventPlayAtPlace(&place, "atat_hatch_open");
    for (unsigned int i = 0; i < 10; i++) {
        position.RS_setAlong(place.position, place.rotation[0], (RS_randByte() - 128.0f) * (size * 1.7f / 255.0f));
        position.RS_addScaled(place.rotation[1], (RS_randByte() - 128.0f) * (size * 1.7f / 255.0f));
        position.RS_setBehind(position, place.rotation[2], RS_randByte() * (size * 0.7f / 255.0f));
        RS_fxSpawnSmokePuff(&position, size * 1.5f, size * 2.0f, 0.0f, 40.0f, RS_randByte() * (10.0f / 255.0f), 0.0f, RS_randByte() * (0.1f / 255.0f),
                            0.0f, 1, &color, 0, 0);
    }
}

// The zone goes as far from the point as the object does.
static inline void RS_putAround(CAMERAzoneObjectSphere *zone, R3Object *object, const TAGpoint &center)
{
    zone->RS_initAroundObject(object->RS_getSphere()->radius, &center);
}

// Makes the camera zone around an AT-AT and adds it to the level's zones, still switched off: in it the camera follows the walker.
void RS_atatAddCameraZone(OBJaTATAI *walker)
{
    if (!(current_camera_manager ? &current_camera_manager->zones : 0)) {
        walker->camera_zone = -1;
        return;
    }

    CAMERAzoneObjectSphere *zone = new CAMERAzoneObjectSphere;
    TAGpoint center;

    center.RS_setTarget(walker->WObject::handle, -1, zero_vector);
    center.flags |= 8; // RS_tagPointUpdate, which works out its place, does not look at this flag
    RS_putAround(zone, walker, center);
    zone->RS_setEnabled(0);

    walker->camera_zone = current_camera_manager->zones.RS_addZone(zone);
}

void ATATLaser::RS_setMuzzle()
{
}

void ATATWeapons::RS_playWeaponSound(int, void *, int)
{
}

// The callback for the nodes of an AT-AT's or an AT-ST's model once its head has blown up: asks the walker (OBJaTSTbase::RS_changeNodeMatrix).
int RS_atatHeadNodeDrawCb(NodeCallbackInfo *info)
{
    R3Object *walker = static_cast<R3Object *>(info->user);

    return walker->RS_changeNodeMatrix(info);
}

OBJaTAT::OBJaTAT(int type) : OBJaTATbase(type), AstHandlerWalker(this)
{
}

// Which of an AT-AT's points to aim at: it is chosen as for all objects.
int OBJaTAT::RS_chooseAimPoint(const Vec3 *start, const Vec3 *line)
{
    return R3Object::RS_chooseAimPoint(start, line);
}

float OBJaTAT::RS_getTowPointCount()
{
    return 8.0f;
}

// Also finds the part of the walker that plays its animations.
void ATATLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
    animation = dynamic_cast<AstHandler *>(owner);
}

// Fires the AT-AT's laser: a shot from each of the two muzzles. The head recoils if the walker has an animation.
int ATATLaser::RS_fire()
{
    for (unsigned int i = 0; i < 2; i++) {
        RS_laserSetMuzzle(this, atat_laser_muzzles[i]);
        if (!RS_projectileFire(this))
            return 0;
    }
    if (animation)
        RS_muzzleStartRecoil(&recoil);
    return 1;
}

// Moves the recoil on for one frame.
void ATATLaser::RS_update()
{
    if (animation)
        RS_muzzleUpdateWalkerRecoil(&recoil, animation, 19, frame_seconds, 3.0f);
}

// It has only one: any index gives it.
WPNCtrlBase *ATATWeapons::RS_getWeapon(int index)
{
    if (index != 0)
        return &laser;
    return &laser;
}

// Sets up the laser of a gun that has only one weapon, with other settings if has_no_landscape of the global object is set.
void ATATWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSetSettings(&laser, &atat_laser_params_no_landscape, &atat_laser_shot_params_no_landscape, &atat_laser_aim_limit);
    else
        RS_laserSetSettings(&laser, &atat_laser_params, &atat_laser_shot_params, &atat_laser_aim_limit);
}

void OBJaTATbase::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up an AT-AT: its model and its weapons.
void OBJaTATbase::RS_init()
{
    node_names = &atat_node_names;
    RS_memClear(has_hit_ground, sizeof(has_hit_ground));
    fall_points = 0;
    fall_point_count = 0;
    lies_on_ground = 0;
    fall_style = 3;
    head_time = 0.0f;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_HAS_BACK, DRAW_REFLECTION);
    hidden_node = -1;
}

void OBJaTATbase::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Updates an AT-AT for one frame that has no animation of its own: its weapons, what hits the ground when it falls, and its head that may blow up.
void OBJaTATbase::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_atatThrowUpFallDust(this, lies_on_ground);

    // As in RS_updateAtatHeadTime.
    if (head_time > 0.0f) {
        head_time -= frame_seconds;
        if (head_time <= 0.0) {
            head_time = 0.0f;
            RS_atatHeadBlowUp(this);
        }
    }
}

// Draws an object with its model: the shared version of all that draw nothing else.
void OBJaTATbase::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
}

// Moves the hidden node, the head that has blown up, so far down that nobody sees it.
int OBJaTATbase::RS_changeNodeMatrix(NodeCallbackInfo *info)
{
    if (info->node == hidden_node) {
        fn_8003ED90(info->matrix, 0.0f, -10000.0f, 0.0f);
        return 1;
    }
    return 0;
}

void OBJaTATbase::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "atat_main_laser");
}

// The sound of a foot of the AT-AT: it is put down on the ground or in water, or it is lifted.
void OBJaTATbase::RS_playFootSound(int foot, int is_in_water, int is_down)
{
    Transform place;

    RS_modelGetNodeTransform(&place, model_handle, &transform, atat_foot_nodes[foot]);
    if (is_down) {
        switch (is_in_water) {
        case 1:
            RS_eventPlayAtPlace(&place, "atat_foot_hitground_water");
            break;
        case 0:
        default:
            RS_eventPlayAtPlace(&place, "atat_foot_hitground");
            break;
        }
    } else {
        RS_eventPlayAtPlace(&place, "atat_foot_getlift");
    }
}

// Leaves the print of one of the AT-AT's feet when it is put down.
void OBJaTATbase::RS_leaveFootprint(int foot, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, atat_foot_nodes[foot]);
        RS_eventPlayAtPlace(&place, "VFX_footprintATAT");
    }
}

// Chooses how an AT-AT falls: style 0 to 2, each with its own list of the parts that hit the ground; no part has hit it yet.
void RS_atatSetFallStyle(OBJaTATbase *walker, int style)
{
    RS_startAtatFall(walker, style);
}

// The head of an AT-AT blows up: its explosion goes off at a node of the model, turned around, and it is hidden from then on.
void RS_atatHeadBlowUp(OBJaTATbase *walker)
{
    Matrix34 matrix;
    Transform place;

    PSMTXConcat(matrix, walker->matrix, *RS_modelInstanceGetNodeMatrix(walker->model_handle, RS_modelNamedNode(walker->model_handle, 73), 0));
    RS_transformFromMtxWithSpeed(&place, matrix);
    RS_mtxRotateLocalAxisDeg(&place, 0, 180.0f);
    RS_mtxRotateLocalAxisDeg(&place, 1, 90.0f);
    RS_eventPlayAtPlace(&place, "VFX_atatHeadBlowUp");
    RS_eventPlayAtObject(*walker, "VFX_atatHeadBlowUpDebris");
    walker->hidden_node = RS_modelNamedNode(walker->model_handle, 75);
    RS_modelInstanceSetNodeCallback(walker->model_handle, 1, 0, RS_atatHeadNodeDrawCb, walker);
    RS_eventPlayAtPlace(&place, "generic_small_xplo");
}

// Updates an AT-AT for one frame: its animation, its weapons, what hits the ground when it falls, and its head that may blow up.
void OBJaTAT::RS_update()
{
    RS_astUpdate(*this);
    RS_weaponsUpdate(*this);
    RS_atatThrowUpFallDust(this, lies_on_ground);
    RS_updateAtatHeadTime(this);
}

// Where a point of an AT-AT is that others can aim at: point 1000 is below the node 25 of its model, where it is going to be in the next frame. The
// others are the same as for any object.
int OBJaTAT::RS_getAimPoint(int point, Vec3 *place)
{
    if (point == 1000) {
        RS_modelGetNodePosition(place, model_handle, &transform, 25);
        place->RS_addScaled(transform.rotation[1], -0.35f);
        place->RS_addScaled(transform.velocity, frame_seconds);
        return 1;
    }
    return R3Object::RS_getAimPoint(point, place);
}

// Where one of its eight places is that the cable can be fixed to. Returns 0 if there is no such place.
int OBJaTAT::RS_getTowPoint(unsigned int index, Vec3 *result)
{
    int is_found;
    if (index >= ATTACH_POINT_COUNT) {
        is_found = 0;
    } else {
        RS_modelGetNodePosition(result, model_handle, &transform, atat_tow_nodes[index]);
        is_found = 1;
    }
    return is_found;
}

// A tow cable is attached to the AT-AT: no other one can be.
void OBJaTAT::RS_attachTowCable()
{
    has_tow_cable = 1;
    RS_objectRemoveType(this, GRP_AI_TOWCABLE);
}

// The tow cable of the AT-AT is off again: others can be attached.
void OBJaTAT::RS_detachTowCable()
{
    has_tow_cable = 0;
    RS_objectAddType(this, GRP_AI_TOWCABLE);
}

// Returns how high the first node of an AT-AT's model is in the world.
float OBJaTAT::RS_getTowMaxHeight()
{
    Vec3 place;

    RS_modelGetNodePosition(&place, model_handle, &transform, 0);
    return place.u.values[1];
}

void OBJaTAT::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

void fn_7F2316C8(AIMOVEaTAT *)
{
}

}

AIfire *AIMOVEaTAT::RS_getMainWeapon()
{
    return &static_cast<OBJaTATAI *>(object)->weapon;
}

AstHandler *AIMOVEaTAT::RS_aiGetAnimation()
{
    return static_cast<OBJaTATAI *>(object);
}

float AIMOVEaTAT::RS_getObstacleHeight()
{
    return 9.0f;
}

int AIMOVEaTAT::RS_destroyObject(Message *message)
{
    object->RS_destroyed(message);
    return 0;
}

// It is animated up to longer distances in a level without a landscape.
void AIMOVEaTAT::RS_getAnimationRange(float *start, float *end)
{
    if (current_game->has_no_landscape) {
        *start = 60.0f;
        *end = 600.0f;
    } else {
        *start = 30.0f;
        *end = 400.0f;
    }
}

OBJaTATAI *OBJaTATAI::RS_create(int type)
{
    return new OBJaTATAI(type);
}

// Removes an AT-AT that the computer controls: its camera zone is switched off, then its weapons, its model and the walker itself go.
void OBJaTATAI::RS_delete()
{
    RS_atatEnableCameraZone(this, 0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    fn_7F231A00(this);
    delete this;
}

// Draws an AT-AT that the computer controls, but not in the view of the player who sits at its gun (hidden_view).
void OBJaTATAI::RS_draw(int mode)
{
    if (hidden_view != current_view_number)
        RS_objectDrawModel(*this, mode, model_handle);
}

// A player takes over the gun of an AT-AT that the computer controls, or leaves it (view -1). The walker is not drawn in that view then, and its head
// looks straight ahead.
void RS_atatSetGunner(OBJaTATAI *walker, int view, int craft_after_gun)
{
    walker->hidden_view = view;
    if (view >= 0) {
        RS_aiFireStop(&walker->weapon);
        walker->craft_after_gun = craft_after_gun;
    }
    walker->head_angles[0] = 0.0f;
    walker->head_angles[1] = 0.0f;
    RS_astSetPartValue(*walker, 17, 0.0f);
    RS_astSetPartValue(*walker, 18, 0.0f);
    RS_modelInstanceUpdatePose(walker->model_handle);
}

// The sound of an AT-AT that lands on the ground after it has fallen; the number of its animation says how it falls.
void RS_atatFallSound(R3Object &walker, int animation)
{
    switch (animation) {
    case ATAT_FALL_FORWARD:
        RS_eventPlayAtObject(walker, "atat_die_land_version1");
        break;
    case ATAT_FALL_COLLAPSE:
        RS_eventPlayAtObject(walker, "atat_die_land_version2");
        break;
    case ATAT_FALL_SIDE:
        RS_eventPlayAtObject(walker, "atat_die_land_version3");
        break;
    }
}

// Sets what an AT-AT that the computer controls keeps about the players at its hatch back to 0 (see OBJaTATAI).
void RS_atatResetHatchHints(OBJaTATAI *walker)
{
    walker->players_near_hatch = 0;
    walker->players_with_hint = 0;
    walker->is_hatch_in_reach = 0;
    walker->can_be_boarded = 0;
}

extern "C" {

void fn_7F231A00(OBJaTATAI *)
{
}

}

// Switches the zone for the players' camera at an AT-AT on or off (RS_atatEnableCameraZone). When it is switched on, the sound of a shot tow cable starts.
void RS_atatSetHarpooned(OBJaTATAI *walker, int is_enabled)
{
    if (is_enabled)
        RS_eventPlayAtObject(*walker, "player_character_harpune_fire");
    RS_atatEnableCameraZone(walker, is_enabled);
}

// Switches the camera zone of an AT-AT on or off, if it has one.
void RS_atatEnableCameraZone(OBJaTATAI *walker, int is_enabled)
{
    if (walker->camera_zone == -1)
        return;

    if (current_camera_manager ? &current_camera_manager->zones : 0)
        current_camera_manager->zones.zones[walker->camera_zone]->RS_setEnabled(is_enabled);
}

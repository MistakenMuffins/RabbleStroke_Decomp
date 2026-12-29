// The classes OBJimperialATSTLanderAI, OBJimperialLander, AIMOVElander, OBJimperialLanderAI, OBJimperialATSTLander and more.

class type_info;
#pragma implementation "OBJimperialATSTLanderAI"
#pragma implementation "AIMOVElander"
#pragma implementation "AIMOVEaTSTLander"
#pragma implementation "WPNimperialATSTLander"
#pragma implementation "OBJimperialATSTLander"
#pragma implementation "OBJimperialLander"
#pragma implementation "OBJimperialLanderAI"
#pragma implementation "OBJimperialLanderBox"
#pragma implementation "AIimperialLanderBox"
#pragma implementation "OBJimperialLanderBoxAI"

#include "audio/atmosphere.h"
#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "effects/effect.h"
#include "effects/engine_glow.h"
#include "effects/impact.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "hud/target_computer.h"
#include "level_data/level_data.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "vehicles/imperial_lander.h"

extern const NodeNames atst_lander_node_names;
extern const LaserParams atst_lander_laser_params;
extern const SalvoShotParams atst_lander_laser_shot_params;
extern const float atst_lander_laser_aim_limit;
extern const int atst_lander_first_laser_muzzles[2]; // the muzzles: nodes of its model
extern const int atst_lander_second_laser_muzzles[2];
extern const NodeNames imperial_lander_node_names;
extern const EngineGlows imperial_lander_engine_glows;
extern const EngineGlows atst_lander_engine_glows;
extern const NodeNames lander_box_node_names;

// Updates the AI of a lander for one frame. It comes along its line, gets slower before the place where it drops what it brings, waits there until a
// flag of the level lets it leave, and flies on. Its nose goes up or down when it gets slower and when it leaves.
void AIMOVElander::RS_aiUpdate(float seconds)
{
    AIMOVE::RS_aiUpdate(seconds);
    if (control != 0)
        return;

    switch (state) {
    case LANDER_COMES:
        if (drop_place != -1.0f && path->distance > drop_place - braking_time * path->speed) {
            state = LANDER_BRAKES;
            way_speed = path->speed;
            if (keeps_moving && (leave_flag <= 0 || RS_isFlagSet(leave_flag)))
                RS_pathSetSpeedTarget(path, way_speed * 0.3f, drop_place, 1);
            else
                RS_pathSetSpeedTarget(path, 0.0f, drop_place, 1);

            Vec3 angles;
            angles.u.values[0] = drop_pitch;
            angles.u.values[1] = 0.0f;
            angles.u.values[2] = 0.0f;
            RS_pathSetAttitudeBlend(path, &angles, 1, drop_pitch_time);
            turn_time_left = drop_pitch_time;
        }
        break;
    case LANDER_BRAKES:
        RS_openRamp(seconds);
        if (turn_time_left != 0.0f) {
            turn_time_left -= seconds;
            if (turn_time_left <= 0.0f) {
                turn_time_left = 0.0f;
                // From now on it turns the way that the place is turned.
                L3Dobject *place = RS_l3dObjectFromHandle(drop_event);
                if (place) {
                    float time = path->speed != 0.0f ? (drop_place - path->distance) / path->speed : 2.0f;
                    RS_pathSetAttitudeBlend(path, &place->angles, 0, time);
                }
            }
        }
        if (path->distance >= drop_place || path->speed < 0.01f) {
            if (leave_flag > 0 && !RS_isFlagSet(leave_flag))
                RS_pathSetSpeedTarget(path, 0.0f, 0.0f, 0);
            state = LANDER_WAITS;
            RS_dropCargo();
        }
        break;
    case LANDER_WAITS:
        RS_openRamp(seconds);
        if (leave_flag <= 0 || RS_isFlagSet(leave_flag)) {
            state = LANDER_LEAVES;
            RS_pathSetSpeedTarget(path, way_speed, leave_pitch_time + level_time, 0);

            Vec3 angles;
            angles.u.values[0] = leave_pitch;
            angles.u.values[1] = 0.0f;
            angles.u.values[2] = 0.0f;
            if (leave_pitch_time != 0.0f) {
                RS_pathSetAttitudeBlend(path, &angles, 1, leave_pitch_time);
                turn_time_left = leave_pitch_time;
            } else
                turn_time_left = 0.0001f; // over in the next frame
        }
        break;
    case LANDER_LEAVES:
        if (ramp_position < 1.0f) {
            if (leave_flag > 0 && !RS_isFlagSet(leave_flag)) {
                float share = path->speed;
                if (way_speed > 0.0f)
                    share /= way_speed;
                ramp_position = share;
            } else
                ramp_position += seconds;
            if (ramp_position > 1.0f)
                ramp_position = 1.0f;
            RS_setRamp(ramp_part, ramp_position);
        }
        if (turn_time_left != 0.0f) {
            turn_time_left -= seconds;
            if (turn_time_left <= 0.0f) {
                turn_time_left = 0.0f;
                RS_pathSetAttitudeBlend(path, 0, 0, level_time);
            }
        }
        break;
    }
}

// The landing ship drops what it carries.
void AIMOVElander::RS_dropCargo()
{
    const L3DimperialLander *l3d_lander = (const L3DimperialLander *)l3d_obj;

    for (int i = 0; i < 3; i++) {
        L3Dobject *cargo = RS_l3dFromHandle(l3d_lander->cargo[i]);
        if (cargo) {
            L3DpickupPart *part = cargo->RS_getPickupPart();
            if (part)
                part->is_held = 0;
        }
    }
}

extern "C" {

// Marks what a landing ship brings as not there yet. Always returns 0.
int RS_imperialLanderHoldCargo(const L3DimperialLander *l3d_lander)
{
    for (int i = 0; i < 3; i++) {
        L3Dobject *cargo = RS_l3dFromHandle(l3d_lander->cargo[i]);
        if (cargo) {
            L3DpickupPart *part = cargo->RS_getPickupPart();
            if (part)
                part->is_held = 1;
        }
    }
    return 0;
}

}

OBJimperialLanderAI *OBJimperialLanderAI::RS_create(int type)
{
    return new OBJimperialLanderAI(type);
}

inline void WPNimperialATSTLander::RS_setUpWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlSalvoLaser &first = first_laser;
    RS_laserSalvoSetSettings(&first, &atst_lander_laser_params, &atst_lander_laser_shot_params, &atst_lander_laser_aim_limit);
    RS_laserSalvoSetMuzzles(&first, 2, atst_lander_first_laser_muzzles);
    first.weapon_type = WEAPON_ID_LASER;

    WPNCtrlSalvoLaser &second = second_laser;
    RS_laserSalvoSetSettings(&second, &atst_lander_laser_params, &atst_lander_laser_shot_params, &atst_lander_laser_aim_limit);
    RS_laserSalvoSetMuzzles(&second, 2, atst_lander_second_laser_muzzles);
    second.weapon_type = WEAPON_ID_LASER;
}

// Sets up the landing ship that brings an AT-ST. It only gets its lasers if a setting of the level asks for them.
void OBJimperialATSTLander::RS_init()
{
    node_names = &atst_lander_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    if (current_game->has_no_landscape) {
        is_armed = 1;
        RS_setUpWeapons(this);
    }
    RS_setSoundOn(1);
}

// Sets up the AI of the lander that brings an AT-ST from its level data: how it flies, the box below it, and in a level without a landscape its two
// weapons. It never waits for a flag.
void AIMOVEaTSTLander::RS_aiInit(void *unk_record, int flags, int unk_r6)
{
    L3DatstLander *l3d_lander = static_cast<L3DatstLander *>(unk_record);

    RS_aiMoveInit(this, l3d_lander, flags, unk_r6);
    l3d_lander->leave_flag = 0;
    RS_setUp((int)l3d_lander->braking_time, l3d_lander->drop_event, l3d_lander->drop_pitch, l3d_lander->leave_pitch,
        l3d_lander->drop_pitch_time, l3d_lander->leave_pitch_time, l3d_lander->level_time, l3d_lander->leave_flag, 1);

    OBJimperialLanderBoxAI *box = OBJimperialLanderBoxAI::RS_create(GRP_AI);
    const void *destroyed_script = l3d_lander->RS_getBoxScript(l3d_lander->destroyed_script);
    const void *drop_script = l3d_lander->RS_getBoxScript(l3d_lander->drop_script);
    box->RS_initFromLander(object, l3d_lander, l3d_lander->cargo, destroyed_script, drop_script, l3d_lander->door_delay,
        l3d_lander->box_health);
    cargo_handle = box_handle = box->handle;

    if (current_game->has_no_landscape) {
        // Whatever the level data says.
        l3d_lander->gun.aim_angle = 45.0f;
        l3d_lander->gun.aim_range = 750.0f;
        l3d_lander->gun.burst_size = 2;
        l3d_lander->gun.shot_gap = 1.5f;
        l3d_lander->gun.burst_gap = 1.5f;
        l3d_lander->missiles.aim_angle = 45.0f;
        l3d_lander->missiles.aim_range = 750.0f;
        l3d_lander->missiles.burst_size = 2;
        l3d_lander->missiles.shot_gap = 1.5f;
        l3d_lander->missiles.burst_gap = 1.5f;
        gun.RS_set(object, 8, l3d_lander, 0);
        RS_addWeapon(&gun);
        missiles.RS_set(object, 10, l3d_lander, 1);
        RS_addWeapon(&missiles);
    }
    ramp_position = ramp_target = 0.5f;
}

// Updates the AI of the lander that brings an AT-ST for one frame. It stays at least 32 above the ground, and takes the box along below it.
void AIMOVEaTSTLander::RS_aiUpdate(float seconds)
{
    AIMOVElander::RS_aiUpdate(seconds);

    GroundHit hit;
    Vec3 down;
    Vec3 start;
    // Where the box hangs; on the ground the models are smaller. Only y is used.
    static Vec3 box_place_flying = VEC3(0.0f, -30.0f, 0.0f);
    static Vec3 box_place_ground = VEC3(0.0f, -8.7f, 0.0f);

    Transform &transform = object->RS_changeTransform();
    down.RS_setScaled(y_vector, -1.0f);
    start.RS_setAlong(transform.position, down, -200.0f);
    if (RS_collideRay(&start, &down, 400.0f, 28, &hit, 0, 0, 0, 0) && hit.distance < 232.0f)
        transform.position.RS_setAlong(start, down, hit.distance - 32.0f);

    if (box_handle != NO_HANDLE) {
        R3Object *box = (R3Object *)RS_handleResolve(box_handle);
        if (box) {
            Transform &box_transform = box->RS_changeTransform();
            box_transform = transform;
            const Vec3 &place = current_game->has_no_landscape ? box_place_flying : box_place_ground;
            box_transform.position.RS_addScaled(box_transform.rotation[1], place.u.values[1]);
            box->RS_applyTransform();
        }
    }
}

extern "C" {

// Marks what the landing ship with the AT-ST brings as not there yet. Always returns 0.
int RS_atstLanderHoldCargo(const L3DatstLander *l3d_lander)
{
    for (int i = 0; i < 4; i++) {
        L3Dobject *cargo = RS_l3dFromHandle(l3d_lander->cargo[i]);
        if (cargo) {
            L3DpickupPart *part = cargo->RS_getPickupPart();
            if (part)
                part->is_held = 1;
        }
    }
    return 0;
}

}

// Updates the landing ship that brings an AT-ST for one frame: its lasers, its engine, its AI and its ramp, which moves for a second and then closes
// again once it is open.
void OBJimperialATSTLanderAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
    RS_aiUpdate(frame_seconds);
    if (ramp_position != ramp_target) {
        float step = frame_seconds;
        if (ramp_position > ramp_target) {
            ramp_position -= step;
            if (ramp_position < ramp_target)
                ramp_position = ramp_target;
        } else {
            ramp_position += step;
            if (ramp_position > ramp_target)
                ramp_position = ramp_target;
        }
        RS_simaSetPart(*this, 1, ramp_position);
        RS_simaUpdateModel(*this);
        RS_modelInstanceUpdatePose(model_handle);
    } else if (ramp_target == 1.0f) {
        ramp_target = 0.0f;
    }
}

// Updates the AI of the box with an AT-ST for one frame. When the lander has dropped it, or is gone, it falls and spins until it hits the ground,
// stands up, opens its doors after a while and lets out what is in it. If the lander was gone and it has fallen for more than a second, the impact
// destroys it.
void AIimperialLanderBox::RS_aiUpdate(float seconds)
{
    GroundHit hit;
    Vec3 direction;
    Vec3 old_way;
    Vec3 new_way;

    AI::RS_aiUpdate(seconds);
    if (lander_handle != NO_HANDLE && !RS_handleResolve(lander_handle)) {
        has_lost_lander = 1;
        RS_landerBoxRelease(this);
    }
    if (lander_handle != NO_HANDLE)
        return;

    R3Object *object = this->object;
    Transform &transform = object->RS_changeTransform();
    if (!has_landed) {
        VecNormalize(&direction, &transform.velocity);
        if (transform.speed > 0.0f
            && RS_collideRay(&transform.position, &direction, transform.speed * seconds * 1.5f, 28, &hit, 0, 0, 0, 0)) {
            has_landed = 1;
            RS_eventPlayAtPlace(&transform, "imperial_atst_lander_boximpact");
            transform.velocity.RS_set(0.0f, 0.0f, 0.0f);
            transform.speed = 0.0f;
            transform.position = hit.position;
            if (RS_visibleWithinRange(object->RS_getSphere(), current_game->has_no_landscape ? 4000.0f : 800.0f))
                RS_landerBoxImpactFx(this);
            if (has_lost_lander && fall_time > 1.0f) {
                RS_objectDamageByHandle(object->handle, 10000, NO_HANDLE, 0);
                return;
            }
        } else {
            transform.velocity.RS_addScaled(transform.velocity, -seconds);
            float gravity = current_game->has_no_landscape ? -200.0f : -58.0f;
            transform.velocity.RS_addScaled(y_vector, gravity * seconds);
            transform.speed = RS_vec3Length(&transform.velocity);
            fall_time += seconds;
            if (y_vector.RS_dot(transform.rotation[1]) < 0.9848f) // the cosine of 10 degrees
                RS_rotateAroundAxisDeg(spin_axis, spin_axis, y_vector, 10.0f);
            RS_transformRotateAxisDeg(&transform, &spin_axis, (float)(RS_randIntRange(6, 14) * 2) * seconds);
            RS_transformStraighten(&transform);
        }
        transform.position.RS_addScaled(transform.velocity, seconds);
    } else {
        if (y_vector.RS_dot(transform.rotation[1]) < 0.999999f) {
            // Turns its y axis up. Once it has turned too far, it is put upright.
            RS_vec3Cross(&old_way, &y_vector, &transform.rotation[0]);
            RS_mtxRotateLocalAxisDeg(&transform, 0, -90.0f);
            RS_transformTurnToDirection(&transform, &y_vector, seconds * 1.7453293f); // 100 degrees per second
            RS_mtxRotateLocalAxisDeg(&transform, 0, 90.0f);
            RS_transformStraighten(&transform);
            RS_vec3Cross(&new_way, &y_vector, &transform.rotation[0]);
            if (!(old_way.RS_dot(new_way) > 0.0f)) {
                transform.rotation[1] = y_vector;
                RS_transformStraightenAround(&transform, 1);
            }
        }
        if (door_delay > 0.0f)
            door_delay -= seconds;
        else if (door_position < 1.0f) {
            door_position += seconds;
            if (door_position > 1.0f)
                door_position = 1.0f;
            RS_landerBoxSetDoorAnim(this, 0, 1.0f - RS_cos(door_position * 1.5707964f));
        } else if (this->cargo) {
            for (int i = 0; i < 4; i++) {
                L3Dobject *cargo = RS_l3dFromHandle(this->cargo[i]);
                if (cargo) {
                    L3DpickupPart *part = cargo->RS_getPickupPart();
                    if (part)
                        part->is_held = 0;
                }
            }
            this->cargo = 0;
        }
    }
}

// The box with an AT-ST hits the ground: throws up dust with the color of the ground along the four edges of its bottom.
void RS_landerBoxImpactFx(AIimperialLanderBox *box)
{
    static const int corner_nodes[4] = {1, 2, 3, 4}; // of its model
    R3Object *object = box->object;

    if (!object)
        return;
    for (int i = 0; i < 4; i++) {
        Transform first;
        Transform second;
        int next = (i + 1) % 4;
        for (int j = 0; j < 2; j++) {
            Transform *corner = j == 0 ? &first : &second;
            RS_modelGetNodeTransform(corner, object->model_handle, &object->transform, corner_nodes[j == 0 ? i : next]);
            float height = corner->position.u.values[1];
            RS_landscapeSampleHeight(corner->position.u.values[0], corner->position.u.values[2], &height, 0);
            if (fn_8003E6EC(corner->position.u.values[1], height, current_game->has_no_landscape ? 2.0f : 0.8f))
                corner->position.u.values[1] = height;
            else {
                // It does not stand on the landscape: looks for something else below it.
                Vec3 start;
                start.RS_setAlong(corner->position, y_vector, 5.0f);
                GroundHit hit;
                if (RS_collideSweepRef(start, minus_y_vector, 20.0f, 0.0f, 12, &hit, 0, 0, 0, 0))
                    corner->position = hit.position;
            }
        }

        Vec3 direction;
        Vec3 edge;
        edge.RS_setDifference(second.position, first.position);
        float length = VecNormalize(&direction, &edge);
        Vec3 side; // away from the box
        RS_vec3CrossNormalized(&side, &direction, &y_vector);
        int count = current_game->has_no_landscape ? (int)RS_clamp(length * 7.0f, 5.0f, 30.0f) : (int)RS_clamp(length * 4.0f, 3.0f, 18.0f);

        Color color;
        if (RS_landscapeSampleColor(&color, &first.position))
            color.a = 96;
        else {
            color.r = color.g = color.b = 64;
            color.a = 96;
        }
        RS_vfxColorGetAtPlace(&color, 0, &first.position);

        for (; count > 0; count--) {
            float along = RS_randFloat();
            float lean; // near the ends of the edge the dust also flies along it
            // BUG: this one is not divided by 0.3f, so it only goes up to 0.43 there.
            if (along > 0.7f)
                lean = (along - 0.7f) / 0.7f;
            else if (along < 0.3f)
                lean = (0.3f - along) / -0.3f;
            else
                lean = 0.0f;

            Vec3 position;
            Vec3 velocity;
            Vec3 acceleration;
            position.RS_setAlong(first.position, edge, along);
            if (current_game->has_no_landscape) {
                position.RS_addScaled(side, RS_randRange(0.6f, 2.0f));
                position.RS_addScaled(y_vector, RS_randRange(2.0f, 5.0f));
                velocity.RS_setScaled(y_vector, RS_randRange(10.0f, 14.0f));
                RS_rotateAroundAxisDeg(velocity, velocity, direction, RS_randRange(30.0f, 60.0f));
                RS_rotateAroundAxisDeg(velocity, velocity, y_vector, lean * 45.0f);
                acceleration.RS_setScaled(minus_y_vector, RS_randRange(9.0f, 12.0f));
                RS_randDirectionNear(&acceleration, &acceleration, 20.0f);
                RS_fxSpawnSmokePuff(&position, 5.0f, 7.0f, RS_randRange(2.0f, 4.0f), 8.0f, 2.0f, (float)RS_randIntMax(7),
                                    (float)RS_randIntMax(2) * retrace_seconds, 40.0f, 1, &color, &velocity, &acceleration);
            } else {
                position.RS_addScaled(side, RS_randRange(0.4f, 1.0f));
                position.RS_addScaled(y_vector, RS_randRange(0.2f, 1.0f));
                velocity.RS_setScaled(y_vector, RS_randRange(1.2f, 3.0f));
                RS_rotateAroundAxisDeg(velocity, velocity, direction, RS_randRange(20.0f, 44.0f));
                RS_rotateAroundAxisDeg(velocity, velocity, y_vector, lean * 45.0f);
                acceleration.RS_setScaled(minus_y_vector, RS_randRange(3.0f, 5.0f));
                RS_randDirectionNear(&acceleration, &acceleration, 10.0f);
                RS_fxSpawnSmokePuff(&position, 1.0f, 3.5f, RS_randRange(0.8f, 1.8f), 8.0f, 3.0f, (float)RS_randIntMax(3),
                                    (float)RS_randIntMax(2) * retrace_seconds, 40.0f, 1, &color, &velocity, &acceleration);
            }
        }
    }
}

// The landing ship drops the box with an AT-ST: it falls at half of the ship's speed. Runs the level's script for that.
void RS_landerBoxRelease(AIimperialLanderBox *box)
{
    R3Object *object = box->object;

    box->lander_handle = NO_HANDLE;
    Transform &transform = object->RS_changeTransform();
    transform.velocity.RS_scale(0.5f);
    transform.speed = RS_vec3Length(&transform.velocity);
    RS_eventPlayAtObject(*object, "imperial_atst_lander_boxdrop");
    object->RS_applyTransform();
    if (box->drop_script)
        RS_scriptRun(box->drop_script, 1, box->l3d_obj, box->l3d_obj);
    box->spin_axis.u.values[1] = 0.0f;
    box->spin_axis.u.values[0] = RS_sinCos(&box->spin_axis.u.values[2], RS_toRadians(RS_randIntRange(0, 72) * 5));
}

extern "C" {

// The box with an AT-ST is destroyed: it explodes as the level data of its ship says, and runs a script of the level. Returns 0: the object goes.
int RS_landerBoxDestroyed(AIimperialLanderBox *box, Message *message)
{
    if (box->destroyed_script)
        RS_scriptRun(box->destroyed_script, 1, box->l3d_obj, box->l3d_obj);

    const L3DatstLander *lander = box->lander_l3d;
    RS_damageArea(&box->object->transform.position, lander->explosion_radius, lander->explosion_height, lander->explosion_damage,
        lander->explosion_hits_players != 0, lander->explosion_is_less_far_away != 0, box->object->handle, 0, -1);
    box->object->RS_destroyed(message);
    return 0;
}

}

// Sets up the box with an AT-ST that a lander brings: it starts where the lander is.
void OBJimperialLanderBoxAI::RS_initFromLander(R3Object *lander, const L3DatstLander *lander_l3d, const unsigned int *cargo,
                                               const void *destroyed_script, const void *drop_script, float door_delay, int health)
{
    RS_init();
    RS_aiInit(0, AI_SETS_ALL, 0);
    affiliation = SIDE_IMPERIAL;
    RS_objectAddType(this, GRP_AI_IMPERIAL_GROUND);
    RS_objectAddType(this, GRP_AI);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_changeTransform() = lander->transform;
    RS_applyTransform();

    lander_handle = lander->handle;
    this->cargo = cargo;
    has_landed = 0;
    door_position = 0.0f;
    fall_time = 0.0f;
    has_lost_lander = 0;
    this->destroyed_script = destroyed_script;
    this->drop_script = drop_script;
    this->door_delay = door_delay;
    this->lander_l3d = lander_l3d;
    spin_axis = x_vector;
    RS_objectSetHealth(this, health, 0);

    if (current_game->has_no_landscape)
        RS_objectSetModelByName(this, "fltImpLoaderAtStBox", 0, 0);
    else
        RS_objectSetModelByName(this, "grndImpLoaderAtStBox", 0, 0);
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// The lasers of the landing ship that brings an AT-ST: two of them.
WPNCtrlBase *WPNimperialATSTLander::RS_getWeapon(int index)
{
    WPNCtrlBase *weapon = &first_laser;
    if (index == 1)
        weapon = &second_laser;
    return weapon;
}

// How many weapons the landing ship that brings an AT-ST uses.
unsigned int WPNimperialATSTLander::RS_getWeaponCount()
{
    unsigned int count = 0;
    if (is_armed)
        count = 2;
    return count;
}

OBJimperialATSTLander::OBJimperialATSTLander(int type) : OBJcraft(type), SIMAhandler(this), FXCraftEngineBase(this)
{
}

OBJimperialLander *OBJimperialLander::RS_create(int type)
{
    return new OBJimperialLander(type);
}

void OBJimperialLander::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the landing ship of the Empire.
void OBJimperialLander::RS_init()
{
    OBJcraft::RS_init();
    node_names = &imperial_lander_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJimperialLander::RS_free()
{
    RS_setSoundOn(0);
    OBJcraft::RS_free();
}

// Updates the landing ship of the Empire for one frame: its engine.
void OBJimperialLander::RS_update()
{
    RS_updateEngine(frame_seconds);
}

extern "C" {

int RS_implanderDestroyed(OBJimperialLander *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_implanderXplo");
    RS_eventPlayFromHitAtObject(object, message, "implander_explo");
    return 1;
}

void RS_implanderSetEngineEffect(OBJimperialLander *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "implander_engine");
    else
        RS_eventTurnOffAtObject(*object, "implander_engine");
}

}

const EngineGlows *OBJimperialLander::RS_getEngineGlows()
{
    return &imperial_lander_engine_glows;
}

// Sets up the AI of the lander that brings objects from its level data.
void AIMOVElander::RS_aiInit(void *unk_record, int flags, int unk_r6)
{
    L3DimperialLander *l3d_lander = static_cast<L3DimperialLander *>(unk_record);

    RS_aiMoveInit(this, l3d_lander, flags, unk_r6);
    RS_setup(l3d_lander, (int)l3d_lander->braking_time, l3d_lander->drop_event, 200, l3d_lander->drop_pitch, l3d_lander->leave_pitch,
                     l3d_lander->drop_pitch_time, l3d_lander->leave_pitch_time, l3d_lander->level_time, l3d_lander->leave_flag, 0);
}

float AIMOVElander::RS_getHitSpin()
{
    return 0.0f;
}

// Sets up how a lander comes, drops what it brings and leaves again. With a braking time below 0 it stands at its place at first, with its ramp at 0.
// UNUSED: l3d_lander and unused.
void AIMOVElander::RS_setup(L3Dobject *l3d_lander, int braking_seconds, unsigned int drop_event, int unused, float drop_pitch, float leave_pitch,
                            float drop_pitch_time, float leave_pitch_time, float level_time, unsigned int leave_flag, int has_box)
{
    ramp_position = 1.0f;
    this->drop_event = drop_event;
    if (control == 0) {
        drop_place = RS_pathDistanceOfLink(path, drop_event);
        braking_time = braking_seconds;
        this->leave_flag = RS_getFlagNumber(leave_flag);
        this->drop_pitch = drop_pitch;
        this->leave_pitch = leave_pitch;
        this->drop_pitch_time = drop_pitch_time;
        this->leave_pitch_time = leave_pitch_time;
        this->level_time = level_time;
    } else
        braking_time = 0.0f;

    if (braking_time < 0.0f) {
        state = LANDER_WAITS;
        ramp_position = 0.0f;
        way_speed = path->speed;
        RS_pathSetSpeedTarget(path, 0.0f, 0.0f, 0);
    } else
        state = LANDER_COMES;

    if (has_box) {
        keeps_moving = 1;
        ramp_part = 0;
    } else {
        keeps_moving = 0;
        ramp_part = 0;
    }
    RS_setRamp(ramp_part, ramp_position);
}

// Moves the ramp of the landing ship of the Empire.
void AIMOVElander::RS_setRamp(int part, float position)
{
    OBJimperialLander *lander = (OBJimperialLander *)object;

    RS_simaSetPart(*lander, part, position);
    RS_simaUpdateModel(*lander);
    RS_modelInstanceUpdatePose(lander->model_handle);
}

void OBJimperialLanderAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the landing ship of the Empire with its AI.
void OBJimperialLanderAI::RS_initFromLevel(L3Dobject *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates the landing ship of the Empire for one frame: its engine and its AI.
void OBJimperialLanderAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_aiUpdate(frame_seconds);
}

int OBJimperialLanderAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Creates the landing ship that brings an AT-ST.
OBJimperialATSTLander *OBJimperialATSTLander::RS_create(int type)
{
    return new OBJimperialATSTLander(type);
}

void OBJimperialATSTLander::RS_delete()
{
    RS_free();
    delete this;
}

void OBJimperialATSTLander::RS_initFromLevel()
{
    return RS_init();
}

// Updates the landing ship that brings an AT-ST for one frame, without its AI: its lasers and its engine.
void OBJimperialATSTLander::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_updateEngine(frame_seconds);
}

void OBJimperialATSTLander::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

extern "C" {

int RS_implanderatstDestroyed(OBJimperialATSTLander *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_implanderatstXplo");
    RS_eventPlayFromHitAtObject(object, message, "imperial_atst_lander_xplo");
    return 1;
}

void RS_imperialAtstLanderSetEngineEffect(OBJimperialATSTLander *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "imperial_atst_lander_engine");
    else
        RS_eventTurnOffAtObject(*object, "imperial_atst_lander_engine");
}

}

const EngineGlows *OBJimperialATSTLander::RS_getEngineGlows()
{
    return &atst_lander_engine_glows;
}

extern "C" {

// The landing ship that brings an AT-ST drops it.
void RS_atstLanderDropCargo(AIMOVEaTSTLander *lander)
{
    lander->RS_dropCargo();
}

}

// The handle of what an AT-ST lander carries, or -1.
int AIMOVEaTSTLander::RS_getCargo()
{
    return cargo_handle;
}

// Moves the ramp of the landing ship that brings an AT-ST.
void AIMOVEaTSTLander::RS_setRamp(int part, float position)
{
    OBJimperialATSTLander *lander = (OBJimperialATSTLander *)object;

    RS_simaSetPart(*lander, part, position);
    RS_simaUpdateModel(*lander);
    RS_modelInstanceUpdatePose(lander->model_handle);
}

// The landing ship drops the box with the AT-ST and opens its ramp.
void AIMOVEaTSTLander::RS_dropCargo()
{
    if (box_handle != NO_HANDLE) {
        WObject *object = RS_handleResolve(box_handle);
        if (object) {
            OBJimperialLanderBoxAI *box = dynamic_cast<OBJimperialLanderBoxAI *>(object);
            if (box) {
                RS_landerBoxRelease(box);
                ramp_target = 1.0f;
            }
        }
    }
    box_handle = NO_HANDLE;
}

OBJimperialATSTLanderAI *OBJimperialATSTLanderAI::RS_create(int type)
{
    return new OBJimperialATSTLanderAI(type);
}

// Sets up the landing ship that brings an AT-ST with its AI.
void OBJimperialATSTLanderAI::RS_initFromLevel(L3Dobject *unk_record)
{
    SIMAhandler &parts = *this;

    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    RS_simaSetPart(parts, 1, ramp_position);
    RS_simaUpdateModel(parts);
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Something has hit the landing ship that brings an AT-ST. If that destroys it, the box goes as well.
int OBJimperialATSTLanderAI::RS_handleMessage(Message *message)
{
    int box_handle = this->box_handle;
    int health = RS_takeHit(message, 0);

    if (!health)
        RS_objectDestroyByHandle(box_handle, -1);
    return health;
}

// Moves the doors of the box with an AT-ST.
void RS_landerBoxSetDoorAnim(AIimperialLanderBox *ai, int part, float position)
{
    OBJimperialLanderBox *box = (OBJimperialLanderBox *)ai->object;

    RS_simaSetPart(*box, part, position);
    RS_simaUpdateModel(*box);
    RS_modelInstanceUpdatePose(box->model_handle);
}

OBJimperialLanderBox *OBJimperialLanderBox::RS_create(int type)
{
    return new OBJimperialLanderBox(type);
}

void OBJimperialLanderBox::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the box in which a landing ship brings an AT-ST.
void OBJimperialLanderBox::RS_init()
{
    node_names = &lander_box_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
}

void OBJimperialLanderBox::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJimperialLanderBox::RS_update()
{
}

// Something has hit the box in which a landing ship brings an AT-ST.
void OBJimperialLanderBox::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_impboxHit");
    RS_eventPlayFromHitAtObject(this, message, "object_metal_hitby_craft_weapon");
}

extern "C" {

int RS_impboxDestroyed(OBJimperialLanderBox *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_impboxXplo");
    RS_eventPlayFromHitAtObject(object, message, "imperial_atst_lander_box_xplo");
    return 1;
}

}

OBJimperialLanderBoxAI *OBJimperialLanderBoxAI::RS_create(int type)
{
    return new OBJimperialLanderBoxAI(type);
}

void OBJimperialLanderBoxAI::RS_delete()
{
    RS_free();
    delete this;
}

// Updates the box in which a landing ship brings an AT-ST for one frame: its AI.
void OBJimperialLanderBoxAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

int OBJimperialLanderBoxAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

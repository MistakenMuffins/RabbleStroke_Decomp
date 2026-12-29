// The classes OBJspeederBikeBase, OBJswoopBikeBase, OBJlukeRiderBase, PLAYERconfigEntrySpeederBike, PLAYERcockpitSpeederBike and more.

class type_info;
#pragma implementation "OBJspeederBikeBase"
#pragma implementation "OBJswoopBikeBase"
#pragma implementation "OBJlukeRiderBase"
#pragma implementation "PLAYERconfigEntrySpeederBike"
#pragma implementation "PLAYERcockpitSpeederBike"
#pragma implementation "PLAYERcockpitSwoopBike"
#pragma implementation "PLAYERcraftBikeBase"
#pragma implementation "PLAYERcraftSpeederBike"
#pragma implementation "PLAYERcraftSwoopBike"
#pragma implementation "PLAYERcameraFollowSpeederBike"
#pragma implementation "PLAYERcamManSpeederBike"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "OBJlukeEndorJediRiderCharacterIK"
#pragma implementation "OBJlukeDantooineRiderCharacterIK"

#include "animation/curve.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/camera_input.h"
#include "camera/player_camera.h"
#include "collision/clsn.h"
#include "common.h"
#include "globals.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_kinds.h"
#include "player/player_rider.h"
#include "player_craft/cockpit.h"
#include "player_craft/craft_config.h"
#include "player_craft/player_gun.h"
#include "tiles/tile_map.h"
#include "vehicles/flap.h"
#include "vehicles/speeder_bike.h"

#define MOST_BIKES 3
#define RAM_TIME 0.2f // as in PLAYERcraftBikeBase::RS_updateRam
#define HINT_DELAY 0.1f

extern const NodeNames speeder_bike_cockpit_parts;

// Sets every value of the settings of the speeder bikes but the name, which the constructor sets: first the general defaults of all craft, then the
// bikes' own numbers. Then the level can change them, and the registry has the last word.
void PLAYERconfigEntrySpeederBike::RS_setDefaults()
{
    PLAYERconfigEntryCraft::RS_setDefaults();

    float lowest_speed = RS_units(14.0f) * 1.4f;
    float middle_speed = RS_units(17.0f) * 1.4f;
    float highest_speed = 185.0f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = speed_scale * middle_speed;
    max_speed = speed_scale * highest_speed;
    accel = max_speed / 10.0f;
    max_accel = accel / 3.0f;
    brake_rate = -max_speed / 10.0f;
    max_brake_rate = brake_rate / 3.0f;
    idle_accel = -brake_rate;
    yaw_speed = 60.0f;
    pitch_speed = 16.0f;
    min_pitch = -35.0f;
    max_pitch = 35.0f;
    roll_speed = 40.0f;
    min_roll = -35.0f;
    max_roll = 35.0f;
    agility = 1.1f;
    roll_agility = 1.5f;
    has_droid = 0;
    heal_time = 100.0f;
    track_count = 1;
    health = RS_craftHealth(150.0f);
    auto_roll_speed = 2.0f;
    cam_dist = 10.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 40.0f;
    look_around_turn_min = -20.0f;
    look_around_turn_max = 20.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_yaw_scale = tight_turn_roll_scale = 1.2f;
    hovers = 1;
    keeps_to_ground = 1;
    hover_ceiling = 30.0f;
    hover_ceiling_soft = 15.0f;
    hover_height = 11.0f;
    hover_speed_blend_scale = 32.0f;
    hover_push_down_time = 1.0f;
    hover_k_damping = 15.0f;
    avoids_ground = 1;
    hover_gravity = -40.0f;
    ground_range_part = 4.0f;
    hover_ceiling_extra = 10.0f;
    co_friction = -0.2f;
    co_reflectance = 0.0f;
    max_ramming_damage = 100.0f;
    fatal_object_collision_angle = 5.0f;
    collision_object_upper_damage = 4;
    float stick_scale = 1.0f;
    yaw_scale *= stick_scale;
    pitch_scale *= stick_scale;
    has_boost = 1;
    boost_time = 1.5f;
    boost_recharge_time = 5.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.75f;

    current_level->RS_adjustSpeederBike(this);
    RS_loadSettings();
}

// Moves the parts of a player's speeder bike that he sees from inside, for one frame: its two flaps, as on the bike itself.
void PLAYERcockpitSpeederBike::RS_updateParts()
{
    if (RS_getCraft()->RS_getCameraManager()->RS_isInCockpitView()) {
        SIMAhandler &model = *this;

        RS_simaSetPart(model, 2, craft->RS_getFirstFlap()->curve.value);
        RS_simaSetPart(model, 3, craft->RS_getSecondFlap()->curve.value);
        RS_simaUpdateModel(model);
    }
}

// Sets up the controls of a player's bike: as for other craft, but it does not lean over, and the main stick is not smoothed.
void PLAYERcraftBikeBase::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SPIN] = 0;
    RS_getInput()->axis_indices[AXIS_C_STICK_Y] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_C_STICK_X] = INPUT_NO_AXIS;
    RS_getInput()->RS_setIsAxisSmooth(AXIS_STICK_X, 0);
    RS_getInput()->RS_setIsAxisSmooth(AXIS_STICK_Y, 0);
}

// Gives the parts of a player's bike their first values: he does not slide or ram anything, and the HUD no longer shows that he can. His rider gets
// them, too.
void PLAYERcraftBikeBase::RS_resetValues(int flags, int reason)
{
    PLAYERcraft::RS_resetValues(flags, reason);
    if (flags & PLAYER_RESET_STATE) {
        RS_endSpeedup();
        slide_side = 0;
        slide_time = 0.0f;
        field_7a8 = 0.0f;
        field_7ac = 0.0f;
        ram_time = 0.0f;
        ram_duration = 1.0f;
        has_rammed = 0;
        ram_direction.RS_clear();
        ram_speed = 0.0f;
        ram_roll = 0.0f;
        ram_yaw = 0.0f;
        can_ram = 1;
        if (is_hint_shown)
            RS_hintsHideBump(&hints_switch, player);
        is_hint_shown = 0;
        hint_time = 0.0f;
        high_time = 0.0f;

        CLSNhandler *handler = RS_getClsnHandler();
        PLAYERclsnHandlerSpeeder *speeder_handler = dynamic_cast<PLAYERclsnHandlerSpeeder *>(handler);

        speeder_handler->rammer_handle = -1;
        speeder_handler->chaser_handle = -1;
    }
    RS_getClsnHandler()->radius_scale = 1.0f;
    if (RS_getRider())
        RS_getRider()->RS_reset(reason);
}

// How much something that a player's bike flies into counts for its damage: little for another bike, all for ground
// that is steep, nothing for water, else as for other craft.
float PLAYERcraftBikeBase::RS_getCollisionDamageScale(const GroundHit *hit)
{
    if (hit->kind == HIT_KIND_WATER)
        return 0.0f;
    if (hit->kind == HIT_KIND_LANDSCAPE) {
        if (hit->normal.u.values[1] < 0.7f)
            return 1.0f;
        return 0.1f;
    }
    if (hit->kind == 0 && dynamic_cast<OBJspeederBike *>((WObject *)RS_handleResolve(hit->object_handle)))
        return 0.01f;
    return PLAYERcraft::RS_getCollisionDamageScale(hit);
}

// A player's bike runs into something. It does not count that he runs into another bike if the damage force is on more than once or he hits it with
// the side; a player who is just ramming him throws him to the other side.
int PLAYERcraftBikeBase::RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal)
{
    u8 unused[184];
    int result = PLAYERcraft::RS_handleCollision(direction, hit, is_fatal);

    if (RS_hitIsObject(hit)) {
        R3Object *object = RS_handleToObject(hit->object_handle);

        if (object && dynamic_cast<OBJspeederBike *>(object)) {
            if (RS_objOwnerPlayerIndex(object) >= 0) {
                PLAYERcraftBikeBase *other = dynamic_cast<PLAYERcraftBikeBase *>(object);

                if (other && other->RS_getRamTime() > 0.0f)
                    RS_onRammed(object->handle);
            }
            if (RS_countForces(1) > 1u)
                return 0;

            float angle_to_front = RS_toDegrees(RS_acos(RS_getTransform()->rotation[2].RS_dot(hit->normal))); // UNUSED: never read
            float angle = RS_toDegrees(RS_acos(RS_getTransform()->rotation[0].RS_dot(hit->normal)));

            return RS_abs(angle) < 45.0f;
        }
    }
    if (result)
        RS_playCollisionSound();
    return result;
}

inline float PLAYERcraftBikeBase::RS_limitToLevel(float ceiling)
{
    return RS_minPlain(PLAYER::RS_getCeilingHeight(), ceiling);
}

// The height of the ceiling for a player's bike: as high above the ground as it can hover, but while it speeds up or where there is no ground,
// above itself. It is never higher than the ceiling of the level.
float PLAYERcraftBikeBase::RS_getCeilingHeight()
{
    if (RS_getSpeedupProgress() < 1.0f || !RS_getGroundConst()->is_found)
        return RS_limitToLevel(RS_getTransform()->position.u.values[1] + RS_getBaseHoverCeiling());
    return RS_limitToLevel(RS_getGroundConst()->smooth_height + RS_getHoverCeiling(0.0f));
}

// How much room a player's bike has left below the greatest height that it can hover at: 1 enough, 0 none. Without ground 0. While it speeds
// up it can hover higher.
float PLAYERcraftBikeBase::RS_getHoverRoom()
{
    if (!RS_getGroundConst()->is_found)
        return 0.0f;

    float part = 0.0f;

    if (RS_getSpeedupProgress() < 1.0f)
        part = 1.0f;

    float ceiling = RS_getHoverCeiling(part);
    float room = PLAYER::RS_getCeilingHeight() - RS_getGroundConst()->smooth_height;

    if (room > ceiling)
        room = ceiling;
    return RS_clamp((room - RS_getGroundConst()->smooth_distance) / RS_getCraftConfigConst()->hover_ceiling_soft, 0.0f, 1.0f);
}

// A speeder bike or swoop bike starts to speed up. Also notes whether he pulls or pushes the stick then.
void PLAYERcraftBikeBase::RS_startSpeedup()
{
    RS_playerCraftStartSpeedup(this);
    steered_at_speedup = 0;
    if (RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) < 0.0f)
        steered_at_speedup = 1;
}

// How fast a player's bike can go and turn, for one frame: while it speeds up it goes faster, at first more and more, and after that it slows down
// again. If he steers up or down hard at the start of a speed-up, that is kept.
void PLAYERcraftBikeBase::RS_updateSpeedFactors(float seconds)
{
    RS_setSpeedFactor(1.0f);
    RS_setSpeedupProgress(RS_getSpeedupTime() / RS_getCraftConfig()->boost_time);
    if (RS_getSpeedupProgress() > 1.0f) {
        if (RS_getSpeedupProgress() < 2.0f)
            RS_setSpeedFactor(RS_getBoostSpeedScale() * (1.0f - (RS_getSpeedupProgress() - 1.0f)) + 1.0f);
        else
            RS_setSpeedFactor(1.0f);
        RS_setAgility(RS_getConfigAgility());
    } else {
        float scale;

        if (RS_getSpeedupProgress() < 0.2f) {
            float part = RS_getSpeedupProgress() * 5.0f;

            scale = RS_lerp(0.0f, RS_getBoostSpeedScale(), part) + 1.0f;
            if (!steered_at_speedup && RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) < -0.3f)
                steered_at_speedup = 1;
        } else {
            scale = RS_getBoostSpeedScale() + 1.0f;
        }
        RS_setSpeedFactor(scale);
        RS_setAgility(RS_getConfigAgility() * RS_getBoostAgilityScale());
    }
    RS_setSpeedupTime(RS_getSpeedupTime() + seconds);
}

// The autopilot of a player's bike, for one frame: what all craft do. If he pulled or pushed the stick when a speed-up started, its nose goes up
// and then down again. Higher above the ground than it can hover, its nose goes down more and more.
void PLAYERcraftBikeBase::RS_updateAutopilot(float seconds)
{
    PLAYERcraft::RS_updateAutopilot(seconds);
    if (!RS_getGround()->is_found) {
        high_time = 0.0f;
        return;
    }
    if (RS_getGroundDistance() < RS_getCraftConfig()->hover_ceiling || RS_getSpeedupProgress() < 1.0f) {
        high_time = 0.0f;
        if (steered_at_speedup == 1) {
            if (RS_getSpeedupProgress() < 0.5f) {
                if (RS_getAngles()->u.values[0] > -45.0f)
                    RS_getWantedTurn()->u.values[0] = seconds * -360.0f;
                player_flags &= ~PLAYER_FLAG_FOLLOWS_GROUND;
            } else if (RS_getSpeedupProgress() < 1.0f) {
                if (RS_getAngles()->u.values[0] < 45.0f)
                    RS_getWantedTurn()->u.values[0] = seconds * 720.0f;
                player_flags &= ~PLAYER_FLAG_FOLLOWS_GROUND;
            }
        }
    } else {
        high_time += seconds;
        if (RS_getSpeedupProgress() >= 1.0f) {
            float part = RS_clamp(high_time * 0.5f, 0.0f, 1.0f);

            if (RS_getAngles()->u.values[0] < 60.0f)
                level_turn.u.values[0] += part * 60.0f;
        }
    }
}

// Whether something that a player's bike can hit is in its way while it moves at this velocity. Gives where.
int PLAYERcraftBikeBase::RS_findObstacle(const Vec3 *velocity, GroundHit *hit)
{
    if (!RS_isNearZero(*velocity)) {
        Vec3 place = RS_getTransform()->position;
        Vec3 direction = *velocity;
        float length = RS_vec3Normalize(&direction);
        float radius = RS_getObject()->RS_getSphere()->radius * 1.1f;
        const int types[1] = { GRP_AI_AVOID };

        if (RS_collideSweepRef(place, direction, length, radius, 10, hit, types, 1, 0, 0))
            return 1;
    }
    return 0;
}

// Lets a player's bike slide along what it runs into instead of stopping there, for one frame: result becomes the part of its velocity along the wall,
// and it turns to that direction. On the ground it goes up or down a bit. Returns whether result is set.
int PLAYERcraftBikeBase::RS_slideAlongObstacle(float seconds, const Vec3 *velocity, Vec3 *result)
{
    RS_getClsnHandler()->radius_scale = 1.0f;

    int found;
    const int types[2] = { GRP_AI, OBJECT_TYPE_COUNT };
    float radius = RS_getObject()->RS_getSphere()->radius;

    if (RS_objectFindInRange(&found, 1, RS_getTransform(), radius, types)) {
        WObject *object = RS_handleResolve(found);

        if (object && dynamic_cast<OBJspeederBike *>(object)) {
            Vec3 away;

            away.RS_setDifference(RS_getTransform()->position, object->transform.position);
            if (!RS_isNearZero(away)) {
                RS_vec3Normalize(&away);

                Vec3 push = away;

                if (away.RS_dot(RS_getTransform()->rotation[0]) > 0.0f)
                    push = RS_getTransform()->rotation[0];
                else
                    push.RS_setNegative(RS_getTransform()->rotation[0]);
                push.u.values[1] = 0.0f;
                if (!RS_isNearZero(push)) {
                    RS_vec3Normalize(&push);

                    float strength = RS_getTransform()->speed * 0.0f; // the push away from the other bike is switched off
                    Vec3 change;

                    change.RS_setScaled(push, strength);
                    result->RS_setSum(*velocity, change);
                }
            }
        }
    }

    GroundHit hit;

    if (RS_isNearZero(*velocity) || RS_countForces(1) || !RS_findObstacle(velocity, &hit)) {
        slide_time += seconds;
        return 0;
    }

    Vec3 direction = *velocity;

    RS_vec3Normalize(&direction);

    Vec3 side = *velocity;

    RS_getClsnHandler()->radius_scale = RS_clamp(hit.fraction, 0.5f, 1.0f);
    if (RS_hitIsObject(&hit)) {
        slide_time += seconds;

        float speed = RS_getConfig()->idle_speed;
        float part = 1.0f - RS_abs(RS_readAxis(RS_getInput(), AXIS_STICK_X));

        float distance; // how far he goes up

        if (hit.normal.u.values[1] < 0.0f)
            distance = speed * -seconds * part;
        else
            distance = speed * seconds * part;
        result->RS_setAlong(*velocity, y_vector, distance);
        return 1;
    }
    side.u.values[1] = 0.0f;
    if (!RS_isNearZero(side)) {
        const Vec3 &normal = hit.normal;

        if (!fn_8003E6EC(RS_abs(normal.RS_dot(direction)), 1.0f, 0.001f)) {
            int new_side = 2;
            Transform wall;

            RS_vec3Normalize(&side);
            RS_transformReset(&wall);
            wall.rotation[2] = direction;
            wall.rotation[1] = y_vector;
            RS_transformStraightenAround(&wall, 1);
            side = wall.rotation[0];
            if (wall.rotation[0].RS_dot(normal) < 0.0f) {
                side.RS_setNegative(side);
                new_side = 1;
            }
            RS_vec3Normalize(&side);
            if (new_side == slide_side || slide_side == 0 || slide_time >= 0.5f) {
                result->RS_setBehind(*velocity, side, velocity->RS_dot(side));
                wall = *RS_getTransform();

                float turn_speed = RS_toRadians(40.0f);
                float fraction = hit.fraction;

                RS_transformTurnToDirection(&wall, &side,
                                            seconds * turn_speed * (1.0f - fraction) * (1.0f - RS_abs(RS_getInput()->RS_getAxisValue(AXIS_STICK_X))));
                RS_setRotationFromTransform(&wall);
                slide_side = new_side;
                slide_time = 0.0f;
            } else {
                slide_time += seconds;
            }
        } else {
            slide_time += seconds;
        }
    } else {
        slide_time += seconds;
    }
    return 1;
}

// To which side of a player's bike there is another one near enough to ram: -1 or 1, or 0 if there is none.
int PLAYERcraftBikeBase::RS_findRamSide()
{
    int found[MOST_BIKES];
    const int types[3] = { GRP_AI, GRP_PLAYER, OBJECT_TYPE_COUNT };
    float radius = RS_getObject()->RS_getSphere()->radius * 2.0f;
    int count = RS_objectFindInRange(found, MOST_BIKES, RS_getTransform(), radius, types);

    if (count > 0) {
        for (int i = 0; i < count; i++) {
            if (found[i] == RS_getObject()->handle)
                continue;

            WObject *object = RS_handleResolve(found[i]);

            if (object && dynamic_cast<OBJspeederBike *>(object)) {
                Vec3 away;

                away.RS_setDifference(RS_getTransform()->position, object->transform.position);
                if (!RS_isNearZero(away)) {
                    RS_vec3Normalize(&away);
                    if (away.RS_dot(RS_getTransform()->rotation[0]) < 0.0f)
                        return -1;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Another bike has run into a player's bike: it is thrown away from it to one side, and his controller shakes. Not while he rams something himself.
void PLAYERcraftBikeBase::RS_onRammed(int object_handle)
{
    R3Object *object = RS_handleToObject(object_handle);

    if (object && !RS_isNear(object->transform.position, RS_getTransform()->position) && ram_time <= 0.0f) {
        ram_direction = RS_getTransform()->rotation[0];
        if (!fn_8003E6EC(RS_abs(ram_direction.u.values[1]), 0.1f, 0.000001f)) {
            ram_direction.u.values[1] = 0.0f;
            RS_vec3Normalize(&ram_direction);
        }
        ram_roll = -RS_getConfig()->roll_speed * 2.0f;
        ram_yaw = RS_getConfig()->yaw_speed;

        Vec3 away;

        away.RS_setDifference(RS_getTransform()->position, object->transform.position);
        if (away.RS_dot(RS_getTransform()->rotation[0]) < 0.0f) {
            ram_direction.RS_setNegative(ram_direction);
            ram_roll = -ram_roll;
            ram_yaw = -ram_yaw;
        }
        ram_speed = RS_getConfig()->max_speed;
        ram_duration = ram_time = RAM_TIME;
        RS_rumbleStart(rumble, RUMBLE_CRASH_MEDIUM);

        CLSNhandler *any_handler = RS_getClsnHandler();
        PLAYERclsnHandlerSpeeder *handler = dynamic_cast<PLAYERclsnHandlerSpeeder *>(any_handler);

        handler->rammer_handle = object_handle;
        has_rammed = 1;
    }
}

// Lets a player throw his bike to one side to ram another one, for one frame. The HUD shows a hint while there is something to ram, and the trigger
// starts it. Returns whether he does it now.
int PLAYERcraftBikeBase::RS_updateRam(float seconds)
{
    CLSNhandler *any_handler = RS_getClsnHandler();
    PLAYERclsnHandlerSpeeder *handler = dynamic_cast<PLAYERclsnHandlerSpeeder *>(any_handler);

    if (!can_ram) {
        ram_time = 0.0f;
        if (has_rammed && handler->rammer_handle != -1) {
            handler->rammer_handle = -1;
            has_rammed = 0;
        }
        return 0;
    }
    if (ram_time == 0.0f) {
        if (has_rammed && handler->rammer_handle != -1) {
            handler->rammer_handle = -1;
            has_rammed = 0;
        }

        int side = RS_findRamSide();

        if (side) {
            if (!is_hint_shown) {
                hint_time += seconds;
                if (hint_time >= HINT_DELAY) {
                    is_hint_shown = 1;
                    RS_hintsShowBump(&hints_switch, player, side < 0);
                    hint_time = 0.0f;
                }
            }
            if (RS_getInput()->RS_getFirstTrigger() != 0.0f) {
                ram_direction = RS_getTransform()->rotation[0];
                if (!fn_8003E6EC(RS_abs(ram_direction.u.values[1]), 0.1f, 0.000001f)) {
                    ram_direction.u.values[1] = 0.0f;
                    RS_vec3Normalize(&ram_direction);
                }
                ram_roll = -RS_getConfig()->roll_speed * 2.0f;
                ram_yaw = RS_getConfig()->yaw_speed;
                if (side > 0.0f) {
                    ram_direction.RS_setNegative(ram_direction);
                    ram_roll = -ram_roll;
                    ram_yaw = -ram_yaw;
                }
                ram_speed = RS_getConfig()->max_speed;
                ram_duration = ram_time = RAM_TIME;
            }
        } else if (is_hint_shown) {
            hint_time += seconds;
            if (hint_time >= HINT_DELAY) {
                is_hint_shown = 0;
                RS_hintsHideBump(&hints_switch, player);
            }
        } else {
            hint_time = 0.0f;
        }
    } else {
        ram_time -= seconds;
        if (ram_time < 0.0f)
            ram_time = 0.0f;
    }
    if (ram_time != 0.0f) {
        float part = ram_time / ram_duration;

        ram_speed = RS_lerp(0.0f, RS_getConfig()->max_speed * 0.5f, part);
        if ((has_rammed && part >= 0.5f) || part >= 0.7f) {
            RS_getWantedTurn()->u.values[2] += ram_roll;
            RS_getWantedTurn()->u.values[1] += ram_yaw;
        } else {
            RS_getWantedTurn()->u.values[1] -= ram_yaw;
        }
    }
    return ram_time > 0.0f;
}

// Finds the animation of the object of a player's speeder bike, then sets the limits of its two flaps and how fast they move.
void PLAYERcraftSpeederBike::RS_initAnimation()
{
    PLAYER::RS_initAnimation();
    RS_getFirstFlap()->first_limit = -0.2f;
    RS_getFirstFlap()->second_limit = 0.5f;
    RS_getFirstFlap()->time_per_unit = 0.5f;
    RS_getSecondFlap()->first_limit = -0.2f;
    RS_getSecondFlap()->second_limit = 0.5f;
    RS_getSecondFlap()->time_per_unit = 0.5f;
}

// Turns the two flaps of a player's speeder bike, for one frame: against each other in a turn, both down while he brakes, and both up while he speeds
// up. While the game flies it they are closed.
void PLAYERcraftSpeederBike::RS_updateSpeedFactors(float seconds)
{
    PLAYERcraftBikeBase::RS_updateSpeedFactors(seconds);

    float rest = 0.1f; // how far they are open while nothing happens
    float open_1; // how far each one is open, -0.2 to 0.5
    float open_2;

    if (RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK || RS_isSwitchingCraft()) {
        rest = 0.0f;
        open_1 = rest;
        open_2 = rest;
    } else {
        float side = RS_clamp(-RS_getInput()->RS_getAxisValue(AXIS_STICK_X), -1.0f, 1.0f);

        if (side < 0.0f) {
            float turn = RS_abs(side);

            open_1 = rest + RS_responseCurve(1, turn, 0.0f, 0.1f, 1);
            open_2 = rest - RS_responseCurve(1, turn, 0.0f, 0.1f, 1);
        } else {
            float turn = RS_abs(side);

            open_2 = rest + RS_responseCurve(1, turn, 0.0f, 0.1f, 1);
            open_1 = rest - RS_responseCurve(1, turn, 0.0f, 0.1f, 1);
        }
        if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.0f) {
            open_1 -= RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 0.3f, 1);
            open_2 -= RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER), 0.0f, 0.3f, 1);
        }
        if (RS_getSpeedFactor() > 1.0f) {
            open_2 += 0.8f;
            open_1 += 0.8f;
        } else if (RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) > 0.0f) {
            open_1 += RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER), 0.0f, 0.3f, 1);
            open_2 += RS_responseCurve(1, RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER), 0.0f, 0.3f, 1);
        }
    }
    open_1 = RS_clamp(open_1, -0.2f, 0.5f);
    open_2 = RS_clamp(open_2, -0.2f, 0.5f);
    RS_getFirstFlap()->RS_moveTo(open_1);
    RS_getSecondFlap()->RS_moveTo(open_2);
    RS_getFirstFlap()->RS_update(seconds);
    RS_getSecondFlap()->RS_update(seconds);
}

CAMERA *PLAYERcameraFollowSpeederBike::RS_clone()
{
    PLAYERcameraFollowSpeederBike *copy = new PLAYERcameraFollowSpeederBike(*this);

    RS_cameraGiveId(copy);
    RS_cameraRegister(copy);
    copy->RS_onCloned();
    return copy;
}

// Moves the camera's value distance_factor towards the one that belongs to the player's speed, by at most a step for this frame.
void PLAYERcameraFollowSpeederBike::RS_updateDistanceFactor(float frame_time)
{
    float value = distance_factor;
    float highest = RS_getMaxDistanceFactor();
    float lowest = RS_getMinDistanceFactor();

    R3Object *target = RS_handleToObject(player_handle);
    if (!target)
        return;

    PLAYER *player = dynamic_cast<PLAYER *>(target);
    float speed = fn_8003E69C(player->RS_getTransform()->speed);
    float low_speed = player->RS_getCraftConfigConst()->min_speed;
    float high_speed = player->RS_getCraftConfigConst()->max_speed;
    float ratio = RS_clamp((speed - low_speed) / (high_speed - player->RS_getCraftConfigConst()->min_speed), 0.0f, 1.4f);

    float wanted = (int)(RS_lerp(lowest, highest, ratio) * 100.0f) * 0.01f;
    if (wanted < value) {
        value -= RS_getDistanceFactorFall() * frame_time;
        if (value < wanted)
            value = wanted;
    } else if (wanted > value) {
        value += RS_getDistanceFactorRise() * frame_time;
        if (value > wanted)
            value = wanted;
    }
    distance_factor = value;
}

// Always 2: how fast he goes is worked out, and then replaced by 1.
float PLAYERcamManSpeederBike::RS_getSpeedFactor()
{
    Transform *transform = RS_getPlayer()->RS_getTransform();
    float lowest = RS_getPlayer()->RS_getCraftConfig()->min_speed;
    float highest = RS_getPlayer()->RS_getCraftConfig()->max_speed;
    float ratio = (transform->speed - lowest) / (highest - RS_getPlayer()->RS_getCraftConfig()->min_speed);
    ratio = 1.0f;
    return ratio + 1.0f;
}

// Sets up the camera that follows a speeder bike: where it is and what it looks at, both as seen from the bike, and how it moves.
void PLAYERcamManSpeederBike::RS_initFollowCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    static Vec3 camera_offset = VEC3(0.0f, 2.1f, 0.0f);
    static Vec3 target_offset = VEC3(0.0f, 1.0f, 10.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 250.0f;
    camera->turn_part = 0.065f;
    camera->follows_target_way = 1;
    camera->RS_setShortensSteepOffset(1);
    camera->follow_mode = FOLLOW_BEHIND;
}

void PLAYERcamManSpeederBike::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    Vec3 offset;
    offset.RS_set(0.0f, 1.5f, RS_quarterUnits(-1.5f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, offset);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 273.0f;
    part.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(part);
}

// Sets up the camera that follows from far away: the places that it goes after and looks at, and how fast it turns.
void PLAYERcamManSpeederBike::RS_initFollowFarCamera(CAMERAfollow *camera_base)
{
    PLAYERcamera *camera = static_cast<PLAYERcamera *>(camera_base);
    Vec3 first;
    first.RS_set(0.0f, RS_quarterUnits(2.25f), -25.0f);
    Vec3 second;
    second.RS_set(0.0f, RS_quarterUnits(0.75f), RS_quarterUnits(0.15f));
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 117.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
    camera->turn_part = 0.065f;
}

// Puts the camera at the point of the cockpit, and lets it look where the bike does. With two players a bike of PLAYER_TYPE_SPEEDER_BIKE has another point for
// this.
void PLAYERcamManSpeederBike::RS_initCockpitCamera(CAMERAfollow *camera)
{
    TAGpoint controller;

    if (RS_getPlayer()->type == PLAYER::PLAYER_TYPE_SPEEDER_BIKE && (unsigned int)current_game->player_count > 1)
        controller.RS_setTarget(cockpit->handle, 6, zero_vector);
    else
        controller.RS_setTarget(cockpit->handle, 1, zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(cockpit->handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

template <class CRAFT, class VEHICLE, class RIDER, PLAYER::PLAYER_TYPE TYPE>
int OBJspeederBikeBase<CRAFT, VEHICLE, RIDER, TYPE>::unk_ad8(int player)
{
    static const WPNPlayerLaser::LevelDamages damages = {{{10, 10, 20}, {15, 15, 30}, {15, 15, 30}, {15, 15, 30}}};
    static const WPNPlayerLaser::PARASalvo laser_settings(&damages, 600.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f, 0.035f, 0.4f, 8, 0.1f, 1.0f, 2.5f,
                                                          0.9f, 0.95f);
    static const WPNPlayerLaser::PARABase *const level_settings[4] = {&laser_settings, &laser_settings, &laser_settings, &laser_settings};
    static const int target_types[] = {GRP_AIMING_AID_TEAM_1, OBJECT_TYPE_COUNT};
    VEHICLE &bike = *this;

    rider = 0;
    RS_init();
    RS_setUpPlayer(player);

    laser = new WPNPlayerLaser(bike, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, level_settings);
    RS_playerLaserSetTargetTypes(laser, target_types);
    RS_laserSetShotFlags(&bike.laser, 1);

    bike.tree_item = RS_collideAddObject(&bike);
    RS_objectFindRooms(&bike);

    int rider_priority = bike.priority;

    rider = new RIDER(this, rider_priority);
    rider->RS_sitDown(1);

    RS_aimingStart(*this, TARGET_COMPUTER_SPEEDER_BIKE);
    return 1;
}

inline float RS_getOtherButton(Input *input, int button)
{
    return (input->other_buttons & input->RS_getMask(button)) ? 1.0f : 0.0f;
}

// Updates Luke's speeder bike as a player for one frame: aiming, the effect for sharp corners, the rider, the bike itself, then the player. What the effect is for is
// read from its name.
template <> void LukeSpeederBikePlayer::RS_update()
{
    RS_aimingUpdate(*this);

    if (RS_getOtherButton(RS_getInput(), 16) != 0.0f
        && RS_abs(RS_getInput()->RS_getAxisValue(AXIS_STICK_X)) > 0.5f) {
        if (RS_isInCockpitView())
            RS_eventPlayAtObject(*this, "player_speederbike_sharp_corner_ext");
        else
            RS_eventPlayAtObject(*this, "player_speederbike_sharp_corner_int");
    }

    if (rider)
        rider->RS_updatePlace(frame_seconds);
    OBJspeederBike::RS_update();
    RS_updatePlayer(frame_seconds);
}

// Updates Luke's speeder bike as a player for one frame: aiming, the effect for sharp corners, the rider, the bike itself, then the player. What the effect is for is
// read from its name.
template <> void LukeDantooineSpeederBikePlayer::RS_update()
{
    RS_aimingUpdate(*this);

    if (RS_getOtherButton(RS_getInput(), 16) != 0.0f
        && RS_abs(RS_getInput()->RS_getAxisValue(AXIS_STICK_X)) > 0.5f) {
        if (RS_isInCockpitView())
            RS_eventPlayAtObject(*this, "player_speederbike_sharp_corner_ext");
        else
            RS_eventPlayAtObject(*this, "player_speederbike_sharp_corner_int");
    }

    if (rider)
        rider->RS_updatePlace(frame_seconds);
    OBJspeederBike::RS_update();
    RS_updatePlayer(frame_seconds);
}

template <class CRAFT, class VEHICLE, class RIDER, PLAYER::PLAYER_TYPE TYPE>
OBJswoopBikeBase<CRAFT, VEHICLE, RIDER, TYPE>::OBJswoopBikeBase(int object_type) : CRAFT(this), VEHICLE(object_type)
{
    type = TYPE;
}

PLAYERcraft *PLAYERcockpitSpeederBike::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitSpeederBike::RS_getCraft()
{
    return craft;
}

extern "C" {

int fn_7F48541C(PLAYERcockpitSpeederBike *)
{
    return 0;
}

int fn_7F485424(PLAYERcockpitSpeederBike *)
{
    return 0;
}

}

PLAYERcraft *PLAYERcockpitSwoopBike::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitSwoopBike::RS_getCraft()
{
    return craft;
}

extern "C" {

int fn_7F485498(PLAYERcockpitSwoopBike *)
{
    return 0;
}

int fn_7F4854A0(PLAYERcockpitSwoopBike *)
{
    return 0;
}

}

PLAYERrider * PLAYERcraftBikeBase::RS_getRider()
{
    return 0;
}

const PLAYERrider *PLAYERcraftBikeBase::RS_getRiderConst()
{
    return 0;
}

// Whether a player's bike turns its nose away from the ground by itself when it hovers too low: not while it speeds up.
int PLAYERcraftBikeBase::RS_avoidsGround()
{
    if (RS_getSpeedupProgress() >= 1.0f)
        return RS_getCraftConfigConst()->avoids_ground;
    return 0;
}

float PLAYERcraftBikeBase::RS_getRamTime()
{
    return ram_time;
}

void PLAYERcraftBikeBase::RS_playCollisionSound()
{
}

FLAPsimple *PLAYERcraftSpeederBike::RS_getFirstFlapConst()
{
    return 0;
}

FLAPsimple *PLAYERcraftSpeederBike::RS_getSecondFlapConst()
{
    return 0;
}

// Its two flaps; 0 in this class.
FLAPsimple* PLAYERcraftSpeederBike::RS_getFirstFlap()
{
    return 0;
}

FLAPsimple* PLAYERcraftSpeederBike::RS_getSecondFlap()
{
    return 0;
}

int PLAYERcameraFollowSpeederBike::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollowSpeederBike::RS_resetPlayerFlags()
{
    player_flags = (PLAYER_CAMERA_SETS_OFFSET_CENTERING | (PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
                                                  | PLAYER_CAMERA_SETS_TARGET_OFFSET))+PLAYER_CAMERA_SETS_FOV;
}

float PLAYERcameraFollowSpeederBike::RS_getMinDistanceFactor()
{
    return own_min_distance_factor;
}

void PLAYERcameraFollowSpeederBike::RS_setMinDistanceFactor(float value)
{
    own_min_distance_factor = value;
}

float PLAYERcameraFollowSpeederBike::RS_getMaxDistanceFactor()
{
    return own_max_distance_factor;
}

void PLAYERcameraFollowSpeederBike::RS_setMaxDistanceFactor(float value)
{
    own_max_distance_factor = value;
}

float PLAYERcameraFollowSpeederBike::RS_getDistanceFactorRise()
{
    return own_distance_factor_rise;
}

void PLAYERcameraFollowSpeederBike::RS_setDistanceFactorRise(float value)
{
    own_distance_factor_rise = value;
}

float PLAYERcameraFollowSpeederBike::RS_getDistanceFactorFall()
{
    return own_distance_factor_fall;
}

void PLAYERcameraFollowSpeederBike::RS_setDistanceFactorFall(float value)
{
    own_distance_factor_fall = value;
}

PLAYER *PLAYERcamManSpeederBike::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManSpeederBike::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManSpeederBike::RS_setPlayer(PLAYER *player)
{
    PLAYERcraftBikeBase *craft = dynamic_cast<PLAYERcraftBikeBase *>(player);
    this->craft = (PLAYERcraftSpeederBike *)craft;
}

float PLAYERcamManSpeederBike::RS_getSpeedupProgress()
{
    if (!craft)
        return 1.0f;
    return craft->RS_getSpeedupProgress();
}

// Constructor of the settings of a speeder bike. There are three of them, with different names.
PLAYERconfigEntrySpeederBike::PLAYERconfigEntrySpeederBike(const char *new_name)
{
    RS_gsysStrncpy(name, new_name, sizeof(name));
    name[sizeof(name) - 1] = 0;
    RS_setDefaults();
}

PLAYERconfigEntrySpeederBike::~PLAYERconfigEntrySpeederBike()
{
}

void PLAYERcockpitSpeederBike::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the cockpit of a player's speeder bike: the parts of its model, then the limits of its flap and how fast it moves. Always returns 1.
int PLAYERcockpitSpeederBike::RS_init(PLAYERcraft *player)
{
    node_names = &speeder_bike_cockpit_parts;
    PLAYERcockpit::RS_init(player);

    FLAPsimple &moving_flap = flap;

    moving_flap.RS_setLimits(-0.2f, 0.5f);
    moving_flap.time_per_unit = 0.5f;
    return 1;
}

void PLAYERcockpitSpeederBike::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftSpeederBike *>(player);
}

// Resets the cockpit of a player's speeder bike: like other cockpits, and its flap.
void PLAYERcockpitSpeederBike::RS_reset()
{
    PLAYERcockpit::RS_reset();
    flap.RS_reset();
}

void PLAYERcockpitSwoopBike::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitSwoopBike::RS_init(PLAYERcraft *player)
{
    node_names = &speeder_bike_cockpit_parts;
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitSwoopBike::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftSwoopBike *>(player);
}

PLAYERcraftBikeBase::~PLAYERcraftBikeBase()
{
}

void PLAYERcraftBikeBase::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManSpeederBike;
    RS_getCameraManager()->RS_init(this);
}

PLAYERclsnHandler *PLAYERcraftBikeBase::RS_createClsnHandler()
{
    return new PLAYERclsnHandlerSpeeder(0);
}

// Makes what finds out where a player's bike ends up when it hits something: only does what it does for all craft.
void PLAYERcraftBikeBase::RS_initClsnHandler()
{
    PLAYERcraft::RS_initClsnHandler();
}

// Ends the speed-up of a player's bike as for other craft; its nose no longer moves by itself, see PLAYERcraftBikeBase::RS_updateAutopilot.
void PLAYERcraftBikeBase::RS_endSpeedup()
{
    PLAYERcraft::RS_endSpeedup();
    steered_at_speedup = 0;
}

// The controls of a player's bike, for one frame: starts a speed-up when he presses the button for it and the last one is long enough ago. Also
// lets him ram another bike.
void PLAYERcraftBikeBase::RS_updateSpecialControls(float seconds)
{
    if (RS_getSpeedupTime() >= RS_getCraftConfig()->boost_recharge_time && RS_isSpecialButtonPressed())
        RS_startSpeedup();
    RS_updateRam(seconds);
}

// Up to which angle a player's bike is destroyed when it flies into something, as for other craft. Another bike never destroys it.
float PLAYERcraftBikeBase::RS_getFatalCollisionAngle(const GroundHit *hit)
{
    if (RS_hitIsObject(hit)) {
        if (dynamic_cast<OBJspeederBike *>((WObject *)RS_handleResolve(hit->object_handle)))
            return 0.0f;
        return RS_getCraftConfigConst()->fatal_object_collision_angle;
    }
    return RS_getCraftConfigConst()->fatal_collision_angle;
}

// How fast a player's bike goes and where to, for one frame: as for other craft, but while he rams another bike it also moves to that side, and back again in
// the second half of that time.
float PLAYERcraftBikeBase::RS_getNewVelocity(float seconds, const Transform *transform, Vec3 *velocity)
{
    float speed = PLAYERcraft::RS_getNewVelocity(seconds, transform, velocity);

    if (ram_time > 0.0f) {
        float side = 1.0f;

        if (ram_time / ram_duration < 0.5f)
            side = -1.0f;
        velocity->RS_addScaled(ram_direction, side * ram_speed);
        speed += side * ram_speed;
    }
    return speed;
}

// What his forces do to a player's bike. While the first half of a speed-up lasts, its nose does not come up by itself.
int PLAYERcraftBikeBase::RS_applyForces(float seconds, Vec3 *way, Quaternion *rotation)
{
    int result = PLAYERcraft::RS_applyForces(seconds, way, rotation);

    if (RS_getSpeedupProgress() < 0.5f)
        player_flags &= ~PLAYER_FLAG_FOLLOWS_GROUND;
    return result;
}

// Whether it is the end of a player's bike when it has no health left. With PLAYERS_ATST_CAMERA_STAYS it always is: it is destroyed where it is.
int PLAYERcraftBikeBase::RS_getDeathKind(const Message *message, int kind, Vec3 *place)
{
    if (player_manager->flags & PLAYERS_ATST_CAMERA_STAYS) {
        if (place)
            *place = RS_getTransform()->position;
        return 1;
    }
    return PLAYERcraft::RS_getDeathKind(message, kind, place);
}

void PLAYERcraftSpeederBike::RS_createCockpit()
{
    PLAYERcockpitSpeederBike *cockpit = new PLAYERcockpitSpeederBike;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftSpeederBike::RS_resetValues(int flags, int reason)
{
    PLAYERcraftBikeBase::RS_resetValues(flags, reason);
    if (flags & PLAYER_RESET_STATE) {
        RS_getFirstFlap()->RS_reset();
        RS_getSecondFlap()->RS_reset();
    }
}

void PLAYERcraftSwoopBike::RS_createCockpit()
{
    PLAYERcockpitSwoopBike *cockpit = new PLAYERcockpitSwoopBike;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

// Sets up the camera that follows a player's speeder bike: the shared version, then its own values.
void PLAYERcameraFollowSpeederBike::RS_reset()
{
    PLAYERcameraFollow::RS_reset();
    follow_mode = FOLLOW_BEHIND;
    RS_setMinDistanceFactor(0.8f);
    RS_setMaxDistanceFactor(1.2f);
    RS_setDistanceFactorRise(0.5f);
    RS_setDistanceFactorFall(0.5f);
    is_time_smoothed = 0;
    distance_factor = 1.0f;
}

void PLAYERcameraFollowSpeederBike::RS_update(float seconds)
{
    RS_updateDistanceFactor(seconds);
    PLAYERcamera::RS_update(seconds);
}

PLAYERcamManSpeederBike::PLAYERcamManSpeederBike()
{
}

PLAYERcamManSpeederBike::~PLAYERcamManSpeederBike()
{
}

void PLAYERcamManSpeederBike::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    RS_setZoomEffectOn(1);
}

float PLAYERcamManSpeederBike::RS_playerGetDistance()
{
    return distance;
}

PLAYERcamera *PLAYERcamManSpeederBike::RS_createFollowCamera()
{
    PLAYERcameraFollowSpeederBike *camera = new PLAYERcameraFollowSpeederBike;

    RS_cameraGiveId(camera);
    camera->RS_init();
    camera->player_handle = object_handle;
    RS_initFollowCamera(camera);
    return camera;
}

template <> LukeSpeederBikePlayer *LukeSpeederBikePlayer::RS_create(int object_type)
{
    return new LukeSpeederBikePlayer(object_type);
}

// Removes a player's speeder bike: the player's things, his rider, the bike's things, then the laser and the player himself.
template <> void LukeSpeederBikePlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    if (rider)
        RS_objectRemove(rider);
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

template <> FLAPsimple *LukeSpeederBikePlayer::RS_getFirstFlapConst()
{
    return &first_flap;
}

template <> FLAPsimple *LukeSpeederBikePlayer::RS_getFirstFlap()
{
    return &first_flap;
}

template <> FLAPsimple *LukeSpeederBikePlayer::RS_getSecondFlapConst()
{
    return &second_flap;
}

template <> FLAPsimple *LukeSpeederBikePlayer::RS_getSecondFlap()
{
    return &second_flap;
}

template <> PLAYERrider *LukeSpeederBikePlayer::RS_getRider()
{
    return rider;
}

template <> const PLAYERrider *LukeSpeederBikePlayer::RS_getRiderConst()
{
    return rider;
}

// The controls of a player's bike and of its flaps, for one frame, which then go to its model.
template <> void LukeSpeederBikePlayer::RS_updateSpeedFactors(float seconds)
{
    PLAYERcraftSpeederBike::RS_updateSpeedFactors(seconds);
    RS_simaUpdateModel(*this);
}

template <> void LukeSpeederBikePlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

template <> int LukeSpeederBikePlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeSpeederBikePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeSpeederBikePlayer::RS_userEvent(unsigned int is_over, int, float)
{
    PLAYERcraftBikeBase *player = this;

    switch (is_over) {
    case 0:
        RS_hintsShowMoveNow(&hints_switch, player->player);
        break;
    case 1:
        RS_hintsHideMove(&hints_switch, player->player);
        break;
    }
}

template <> void LukeSpeederBikePlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_isInCockpitView())
            RS_eventPlayAtPlace(sound_object, "player_speederbike_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_speederbike_laser_ext");
    }
}

extern "C" {

void RS_speederbikeSetPlayerEngineEffect(LukeSpeederBikePlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_speederbike_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_ext");
    }
}

void RS_speederbikePlayFlybySound(void)
{
    RS_eventPlay("player_speederbike_flyby");
}

void RS_speederbikeSetInsideView(LukeSpeederBikePlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_speederbike_engine_int");
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_speederbike_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_int");
    }
}

}

template <> void LukeSpeederBikePlayer::RS_startSpeedup()
{
    PLAYERcraftBikeBase::RS_startSpeedup();
    if (RS_isInCockpitView())
        RS_eventPlayAtObject(*this, "player_speederbike_speedup_int");
    else
        RS_eventPlayAtObject(*this, "player_speederbike_speedup_ext");
}

// A player's speeder bike is destroyed: starts the effects of that.
template <> int LukeSpeederBikePlayer::RS_destroyed(Message *message)
{
    R3Object &bike = *this;

    RS_eventPlayFromHitAtObject(&bike, message, "player_speederbike_xplo");
    RS_eventPlayFromHitAtObject(&bike, message, "VFX_playerCraftXplo");
    return 1;
}

extern "C" {

void RS_speederbikePlayCollisionSound(LukeSpeederBikePlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtPlace(&player->transform, "player_speederbike_collision_int");
    else
        RS_eventPlayAtPlace(&player->transform, "player_speederbike_collision_ext");
}

}

// Another object chases a player's speeder bike and may ram it: his collision handler gets to know which one it is.
template <> void LukeSpeederBikePlayer::RS_setChaser(int object_handle)
{
    if (RS_getClsnHandler()) {
        CLSNhandler *handler = RS_getClsnHandler();
        PLAYERclsnHandlerSpeeder *speeder_handler = dynamic_cast<PLAYERclsnHandlerSpeeder *>(handler);

        if (speeder_handler)
            speeder_handler->chaser_handle = object_handle;
    }
}

template <> LukeDantooineSpeederBikePlayer *LukeDantooineSpeederBikePlayer::RS_create(int object_type)
{
    return new LukeDantooineSpeederBikePlayer(object_type);
}

// Removes a player's speeder bike: the player's things, his rider, the bike's things, then the laser and the player himself.
template <> void LukeDantooineSpeederBikePlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    if (rider)
        RS_objectRemove(rider);
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

template <> FLAPsimple *LukeDantooineSpeederBikePlayer::RS_getFirstFlapConst()
{
    return &first_flap;
}

template <> FLAPsimple *LukeDantooineSpeederBikePlayer::RS_getFirstFlap()
{
    return &first_flap;
}

template <> FLAPsimple *LukeDantooineSpeederBikePlayer::RS_getSecondFlapConst()
{
    return &second_flap;
}

template <> FLAPsimple *LukeDantooineSpeederBikePlayer::RS_getSecondFlap()
{
    return &second_flap;
}

template <> PLAYERrider *LukeDantooineSpeederBikePlayer::RS_getRider()
{
    return rider;
}

template <> const PLAYERrider *LukeDantooineSpeederBikePlayer::RS_getRiderConst()
{
    return rider;
}

// The controls of a player's bike and of its flaps, for one frame, which then go to its model.
template <> void LukeDantooineSpeederBikePlayer::RS_updateSpeedFactors(float seconds)
{
    PLAYERcraftSpeederBike::RS_updateSpeedFactors(seconds);
    RS_simaUpdateModel(*this);
}

template <> void LukeDantooineSpeederBikePlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

template <> int LukeDantooineSpeederBikePlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeDantooineSpeederBikePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeDantooineSpeederBikePlayer::RS_userEvent(unsigned int is_over, int, float)
{
    PLAYERcraftBikeBase *player = this;

    switch (is_over) {
    case 0:
        RS_hintsShowMoveNow(&hints_switch, player->player);
        break;
    case 1:
        RS_hintsHideMove(&hints_switch, player->player);
        break;
    }
}

template <> void LukeDantooineSpeederBikePlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_isInCockpitView())
            RS_eventPlayAtPlace(sound_object, "player_speederbike_laser_int");
        else
            RS_eventPlayAtPlace(sound_object, "player_speederbike_laser_ext");
    }
}

extern "C" {

void RS_dantooineSpeederbikeSetPlayerEngineEffect(LukeDantooineSpeederBikePlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_speederbike_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_ext");
    }
}

void RS_dantooineSpeederbikePlayFlybySound(void)
{
    RS_eventPlay("player_speederbike_flyby");
}

void RS_dantooineSpeederbikeSetInsideView(LukeDantooineSpeederBikePlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_speederbike_engine_int");
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_speederbike_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_speederbike_engine_int");
    }
}

}

template <> void LukeDantooineSpeederBikePlayer::RS_startSpeedup()
{
    PLAYERcraftBikeBase::RS_startSpeedup();
    if (RS_isInCockpitView())
        RS_eventPlayAtObject(*this, "player_speederbike_speedup_int");
    else
        RS_eventPlayAtObject(*this, "player_speederbike_speedup_ext");
}

// A player's speeder bike is destroyed: starts the effects of that.
template <> int LukeDantooineSpeederBikePlayer::RS_destroyed(Message *message)
{
    R3Object &bike = *this;

    RS_eventPlayFromHitAtObject(&bike, message, "player_speederbike_xplo");
    RS_eventPlayFromHitAtObject(&bike, message, "VFX_playerCraftXplo");
    return 1;
}

extern "C" {

void RS_dantooineSpeederbikePlayCollisionSound(LukeDantooineSpeederBikePlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtPlace(&player->transform, "player_speederbike_collision_int");
    else
        RS_eventPlayAtPlace(&player->transform, "player_speederbike_collision_ext");
}

}

// Another object chases a player's speeder bike and may ram it: his collision handler gets to know which one it is.
template <> void LukeDantooineSpeederBikePlayer::RS_setChaser(int object_handle)
{
    if (RS_getClsnHandler()) {
        CLSNhandler *handler = RS_getClsnHandler();
        PLAYERclsnHandlerSpeeder *speeder_handler = dynamic_cast<PLAYERclsnHandlerSpeeder *>(handler);

        if (speeder_handler)
            speeder_handler->chaser_handle = object_handle;
    }
}

template <> LukeSwoopBikePlayer *LukeSwoopBikePlayer::RS_create(int type)
{
    return new LukeSwoopBikePlayer(type);
}

// Removes a player's swoop bike: the player's things, his rider, the bike's things, then the player himself.
template <> void LukeSwoopBikePlayer::RS_delete()
{
    PLAYERcraft *craft = this;

    craft->RS_free();
    if (rider)
        RS_objectRemove(rider);
    static_cast<OBJcraft &>(*this).RS_free();
    craft->RS_freeModel();
    delete this;
}

template <class CRAFT, class VEHICLE, class RIDER, PLAYER::PLAYER_TYPE TYPE>
int OBJswoopBikeBase<CRAFT, VEHICLE, RIDER, TYPE>::unk_ab8(int player)
{
    R3Object &bike = *this;

    rider = 0;
    RS_init();
    RS_setUpPlayer(player);
    bike.tree_item = RS_collideAddObject(&bike);
    RS_objectFindRooms(&bike);

    int rider_priority = bike.priority;

    rider = new RIDER(this, rider_priority);
    rider->RS_sitDown(0);
    return 1;
}

template <> PLAYERrider *LukeSwoopBikePlayer::RS_getRider()
{
    return rider;
}

template <> const PLAYERrider *LukeSwoopBikePlayer::RS_getRiderConst()
{
    return rider;
}

// Updates a player's swoop bike for one frame: the rider, the bike itself, then the player.
template <> void LukeSwoopBikePlayer::RS_update()
{
    if (rider)
        rider->RS_updatePlace(frame_seconds);
    OBJswoopBike::RS_update();
    RS_updatePlayer(frame_seconds);
}

// The controls of a player's bike and of its flaps, for one frame, which then go to its model.
template <> void LukeSwoopBikePlayer::RS_updateSpeedFactors(float seconds)
{
    PLAYERcraftBikeBase::RS_updateSpeedFactors(seconds);
    RS_simaUpdateModel(*this);
}

template <> void LukeSwoopBikePlayer::RS_draw(int unk_arg)
{
    if (RS_isVisible()) {
        R3Object &actor = *this;

        RS_objectDrawModel(actor, unk_arg, actor.model_handle);
    }
}

template <> int LukeSwoopBikePlayer::RS_handleMessage(Message *message)
{
    return RS_playerHandleMessage(message, 0, 0);
}

template <> void LukeSwoopBikePlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

template <> void LukeSwoopBikePlayer::RS_userEvent(unsigned int is_over, int, float)
{
    switch (is_over) {
    case 0:
        RS_hintsShowMoveNow(&hints_switch, this->player);
        break;
    case 1:
        RS_hintsHideMove(&hints_switch, this->player);
        break;
    }
}

extern "C" {

void RS_swoopbikePlayCollisionSound(LukeSwoopBikePlayer *player)
{
    if (player->RS_isInCockpitView())
        RS_eventPlayAtPlace(&player->transform, "player_swoopbike_collision_int");
    else
        RS_eventPlayAtPlace(&player->transform, "player_swoopbike_collision_ext");
}

void RS_swoopbikeSetPlayerEngineEffect(LukeSwoopBikePlayer *player, int is_on)
{
    if (is_on) {
        player->is_inside = 0;
        RS_eventTurnOnAtObject(*player, "player_swoopbike_engine_ext");
    } else if (player->is_inside) {
        RS_eventTurnOffAtObject(*player, "player_swoopbike_engine_int");
    } else {
        RS_eventTurnOffAtObject(*player, "player_swoopbike_engine_ext");
    }
}

void RS_swoopbikePlayFlybySound(void)
{
    RS_eventPlay("player_swoopbike_flyby");
}

void RS_swoopbikeSetInsideView(LukeSwoopBikePlayer *player, int is_inside)
{
    player->PLAYER::RS_setInsideView(is_inside);
    player->is_inside = is_inside;
    if (is_inside) {
        RS_eventTurnOnAtObject(*player, "player_swoopbike_engine_int");
        RS_eventTurnOffAtObject(*player, "player_swoopbike_engine_ext");
    } else {
        RS_eventTurnOnAtObject(*player, "player_swoopbike_engine_ext");
        RS_eventTurnOffAtObject(*player, "player_swoopbike_engine_int");
    }
}

}

template <> void LukeSwoopBikePlayer::RS_startSpeedup()
{
    PLAYERcraftBikeBase::RS_startSpeedup();
    if (RS_isInCockpitView())
        RS_eventPlayAtObject(*this, "player_swoopbike_speedup_int");
    else
        RS_eventPlayAtObject(*this, "player_swoopbike_speedup_ext");
}

// A player's swoop bike is destroyed: both effects for it start where it was hit. Always returns 1.
template <> int LukeSwoopBikePlayer::RS_destroyed(Message *message)
{
    R3Object &bike = *this;

    RS_eventPlayFromHitAtObject(&bike, message, "VFX_playerCraftXplo");
    RS_eventPlayFromHitAtObject(&bike, message, "player_swoopbike_xplo");
    return 1;
}

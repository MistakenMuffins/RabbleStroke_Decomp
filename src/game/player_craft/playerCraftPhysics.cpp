#include "ai/homing.h"
#include "animation/curve.h"
#include "collision/clsn.h"
#include "level_data/level_data.h"
#include "math/angle.h"
#include "math_asm.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player/player_force.h"
#include "player_craft/cockpit.h"

// Takes back what turns the craft too slowly to count, or turns it beyond the largest angles that its settings allow. Those for leaning only count
// while its nose is nearly level and the player does not roll it with BUTTON_SPIN.
void PLAYERcraft::RS_limitTurn(float seconds)
{
    if (RS_abs(RS_getTurn()->u.values[0]) < 0.01f)
        RS_getTurn()->u.values[0] = 0.0f;
    if (RS_abs(RS_getTurn()->u.values[1]) < 0.01f)
        RS_getTurn()->u.values[1] = 0.0f;
    if (RS_abs(RS_getTurn()->u.values[2]) < 0.01f)
        RS_getTurn()->u.values[2] = 0.0f;
    if (RS_getCraftConfig()->hovers ? player_flags & PLAYER_FLAG_LEVELS_ROLL : player_flags & (PLAYER_FLAG_LEVELS_PITCH | PLAYER_FLAG_LEVELS_ROLL))
        return;
    if (!(RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)
        && RS_abs(RS_getRelativeTransform()->rotation[2].u.values[1]) < sinf(RS_toRadians(RS_getCraftConfig()->no_yaw_angle))
        && RS_getRelativeTransform()->rotation[1].u.values[1] > -0.1f) {
        float roll = RS_getAngles()->u.values[2] + RS_getTurn()->u.values[2] * seconds;

        if ((roll >= RS_getMaxRoll() && RS_getTurn()->u.values[2] > 0.0f) || (roll <= RS_getMinRoll() && RS_getTurn()->u.values[2] < 0.0f))
            RS_getTurn()->u.values[2] = 0.0f;
    }
    if ((RS_getAngles()->u.values[0] >= RS_getMaxPitch() && RS_getTurn()->u.values[0] > 0.0f)
        || (RS_getAngles()->u.values[0] <= RS_getMinPitch() && RS_getTurn()->u.values[0] < 0.0f))
        RS_getTurn()->u.values[0] = 0.0f;
}

// Turns the craft towards where it flies, by at most max_angle degrees. If it flies to where its own up points, only by four fifths of the angle.
void PLAYERcraft::RS_turnToFlight(float max_angle, const Quaternion *)
{
    if (!RS_canTurnToFlight())
        return;

    Vec3 way = *RS_getVelocity();

    RS_vec3Normalize(&way);

    float cosine = RS_getTransform()->rotation[2].RS_dot(way);

    if (RS_isNear(cosine, 1.0f))
        return;

    float angle = RS_toDegrees(RS_acos(cosine));

    if (RS_isNear(RS_abs(way.RS_dot(RS_getTransform()->rotation[1])), 1.0f))
        angle *= 0.8f;
    if (RS_abs(angle) > max_angle) {
        if (angle > 0.0f)
            angle = max_angle;
        else
            angle = -max_angle;
    }

    Vec3 axis;

    RS_vec3Cross(&axis, &way, &RS_getTransform()->rotation[2]);
    RS_vec3Normalize(&axis);

    PLAYERforce force;

    RS_addTurnForce(&force, &axis, -angle);
}

// The craft has flown into something: tells that, and gets the damage. Returns whether it is still there.
int PLAYERcraft::RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal)
{
    float damage = RS_getCollisionDamage(direction, hit);

    if (hit->object_handle != -1 && RS_hitsContainObject(&RS_getClsnHandler()->hits, hit->object_handle))
        damage = 0.0f;
    if (is_fatal)
        damage = RS_playerGetHealthStep(this, 6);

    Message message;
    int is_there = 1;
    int is_hurt = 1;
    int health = 0;

    RS_messageInit(&message);
    message.hit = hit;
    if (hit->object_handle != -1) {
        R3Object *object = RS_handleToObject(hit->object_handle);

        if (object) {
            health = object->RS_getCrashDamage();
            if (!is_fatal && RS_hitsContainObject(&RS_getClsnHandler()->hits, hit->object_handle)) {
                R3Object *what_was_hit = RS_handleToObject(hit->object_handle);

                if (what_was_hit && !what_was_hit->health)
                    return 0;
                return 1;
            }
            message.sender_handle = RS_getObject()->handle;
            message.shot_handle = RS_getObject()->handle;
            message.side = RS_getObject()->affiliation;
            message.type = MESSAGE_CLOSE_HIT;
            message.damage = (int)RS_getRammingDamage(direction, hit);
            message.direction = 0;
            if (!RS_objectSendMessageByHandle(&message, hit->object_handle)) {
                if (RS_hitsContainObject(&RS_getClsnHandler()->hits, hit->object_handle))
                    is_hurt = 0;
                is_there = 0;
            }
        } else {
            is_there = 0;
        }
    }
    if (is_hurt) {
        R3Object *object = RS_handleToObject(hit->object_handle);

        if (object) {
            damage += object->RS_getCrashDamage();
            message.sender_handle = hit->object_handle;
            message.side = object->affiliation;
            message.damage = (int)damage;
            message.shot_handle = hit->object_handle;
            message.direction = 0;
            switch (hit->kind) {
            case 1:
            case 3:
            case 4:
            case 5:
                message.type = MESSAGE_FLAK;
                break;
            case 0:
            default:
                message.type = MESSAGE_CLOSE_HIT;
                break;
            }
            RS_objectSendMessage(&message, RS_getObject());
        } else if (health > 0 && hit->object_handle != -1) {
            damage += health;
            message.shot_handle = hit->object_handle;
            message.sender_handle = hit->object_handle;
            message.side = 0;
            message.damage = (int)damage;
            message.direction = 0;
            RS_objectSendMessage(&message, RS_getObject());
        }
    }
    if (RS_isInCockpitView() && cockpit)
        cockpit->RS_shakeFromHit(&hit->normal, damage, 0);
    return is_there;
}

// Turns the craft for one frame: as he steers, back to level, towards what it aligns to, and away from the ground, the floor and the ceiling.
void PLAYERcraft::RS_updateRotation(float seconds)
{
    if (RS_getAlignTarget() && can_auto_align) {
        Transform target;

        RS_l3dGetTransform(&target, RS_getAlignTarget());
        RS_autoAlign(seconds, &target, RS_recordObjectIterFirst(RS_getAlignTarget(), 0), RS_getCraftConfig()->auto_align_check_all_input,
                     RS_getCraftConfig()->auto_align_delay != 0.0f);
    } else {
        player_flags &= ~PLAYER_FLAG_ALIGNS;
    }
    if (RS_getCraftConfig()->hovers && RS_getGround()->is_found && RS_playerStateGet(&player_state) == PLAYER_PLAYS)
        RS_alignToGround(seconds, &RS_getGround()->smooth_normal, &aligned_rotation);
    else
        RS_getWantedTurn()->u.values[0] *= RS_getHeightLimitPitchScale();
    if (player_flags & PLAYER_FLAG_ALIGNS)
        *RS_getNextRotation() = aligned_rotation;
    RS_playerStateGet(&player_state);
    if (player_flags & PLAYER_FLAG_NO_TURN)
        RS_getWantedTurn()->RS_clear();
    if (player_flags & PLAYER_FLAG_NO_PITCH)
        RS_getWantedTurn()->u.values[0] = 0.0f;
    if (player_flags & PLAYER_FLAG_KEEPS_LEVEL)
        level_turn.RS_clear();
    RS_getTurn()->RS_setSum(*RS_getWantedTurn(), level_turn);
    RS_limitTurn(seconds);
    RS_getTurn()->RS_setScaled(*RS_getTurn(), seconds);

    Vec3 axis;
    Quaternion turn;
    Quaternion result;
    Vec3 pitch_axis;

    pitch_axis.RS_set(1.0f, 0.0f, 0.0f);
    if ((RS_isNearZero(RS_getInput()->RS_getAxisValue(AXIS_STICK_X)) && RS_isNearZero(RS_getInput()->RS_getAxisValue(AXIS_STICK_X))) || !RS_isNear(level_turn, zero_vector))
        turns_around_own_axes = 0;
    if (!turns_around_own_axes) {
        if (auto_level_and_roll && !(RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)
            && RS_getTransform()->rotation[1].u.values[1] >= 0.0f)
            RS_getPitchAxis(&pitch_axis);
        if (RS_getTurn()->u.values[2] != 0.0f) {
            axis.RS_set(0.0f, 0.0f, 1.0f);
            RS_quatFromAxisDeg(&turn, &axis, RS_getTurn()->u.values[2]);
            RS_quatMult(&result, RS_getNextRotation(), &turn);
            *RS_getNextRotation() = result;
        }
        if (RS_getTurn()->u.values[0] != 0.0f) {
            RS_quatFromAxisDeg(&turn, &pitch_axis, RS_getTurn()->u.values[0]);
            if (auto_level_and_roll && !(RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)
                && RS_getTransform()->rotation[1].u.values[1] >= 0.0f)
                RS_quatMult(&result, &turn, RS_getNextRotation());
            else
                RS_quatMult(&result, RS_getNextRotation(), &turn);
            *RS_getNextRotation() = result;
        }
        if (RS_getTurn()->u.values[1] != 0.0f) {
            axis = y_vector;

            if (yaws_around_own_axis)
                RS_getYawAxis(&axis);
            else if (RS_getTransform()->rotation[1].u.values[1] < 0.0f)
                axis.RS_scale(-1.0f);

            RS_quatFromAxisDeg(&turn, &axis, RS_getTurn()->u.values[1]);
            RS_quatMult(&result, &turn, RS_getNextRotation());
            *RS_getNextRotation() = result;
        }
    } else {
        if (RS_getTurn()->u.values[2] != 0.0f) {
            axis.RS_set(0.0f, 0.0f, 1.0f);
            RS_quatFromAxisDeg(&turn, &axis, RS_getTurn()->u.values[2]);
            RS_quatMult(&result, RS_getNextRotation(), &turn);
            *RS_getNextRotation() = result;
        }
        if (RS_getTurn()->u.values[0] != 0.0f) {
            RS_quatFromAxisDeg(&turn, &pitch_axis, RS_getTurn()->u.values[0]);
            RS_quatMult(&result, RS_getNextRotation(), &turn);
            *RS_getNextRotation() = result;
        }
        if (RS_getTurn()->u.values[1] != 0.0f) {
            axis = y_vector;

            RS_quatFromAxisDeg(&turn, &axis, RS_getTurn()->u.values[1]);
            RS_quatMult(&result, RS_getNextRotation(), &turn);
            *RS_getNextRotation() = result;
        }
    }
    if (RS_playerStateGet(&player_state) == PLAYER_PLAYS) {
        if (RS_getCraftConfig()->hovers && RS_getGround()->is_found) {
            if (RS_avoidsGround())
                RS_turnNoseFromGround(seconds, &RS_getGround()->smooth_normal, RS_getNextRotation());
        } else {
            RS_turnNoseFromHeightLimits(seconds, &RS_getCurrentUpTransform()->rotation[1], RS_getNextRotation());
        }
    }
    if (!(player_flags & PLAYER_FLAG_STAYS))
        RS_playerStateGet(&player_state);
}

// Lets the velocity of a craft that slides over the ground change to a new one, for one frame: from where it went to where it wants to go, by
// a part that depends on the controls. The height is taken over at once.
void PLAYERcraft::RS_applySliding(float seconds, const Vec3 *from, const Vec3 *to, Vec3 *result)
{
    *result = *to;
    if (!RS_getConfig()->slides || RS_isNearZero(seconds))
        return;

    float part;

    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) > 0.8f) {
        slide_brake_time += seconds;
        if (slide_brake_time > 10.0f) {
            slide_brake_time = 10.0f;
            part = 1.0f;
        } else {
            part = slide_brake_time / 10.0f;
        }
        part = RS_maxPlain(part, RS_getSlidingDamp());
        slide_straight_time = 0.0f;
    } else {
        if (RS_getTransform()->speed <= RS_getConfigIdleSpeed()) {
            part = 1.0f - RS_getTransform()->speed / RS_getConfigIdleSpeed();
            part = RS_maxPlain(RS_getSlidingDampAccel(), part);
        } else {
            part = RS_getCraftConfig()->sliding_damp_accel;
        }

        float stick = RS_minPlain(1.0f, RS_abs(RS_getInput()->RS_getAxisValue(AXIS_STICK_X)));

        float steering = (3.0f - 2.0f * stick) * stick * stick;

        if (steering < 0.3f) {
            slide_straight_time += seconds;
            if (slide_straight_time > RS_getCraftConfig()->sliding_accel_max_time)
                slide_straight_time = RS_getCraftConfig()->sliding_accel_max_time;
        } else {
            slide_straight_time = 0.0f;
        }
        steering *= 1.0f - slide_straight_time / RS_getCraftConfig()->sliding_accel_max_time;
        part = (part - 0.5f) * steering + 0.5f;
        slide_brake_time = 0.0f;
    }

    Vec3 change;
    float scale = seconds * 20.0f;

    change.RS_setDifference(*to, *from);
    change.RS_scaleBy(part);
    result->u.values[0] = change.u.values[0] * scale + from->u.values[0];
    result->u.values[1] = to->u.values[1];
    result->u.values[2] = change.u.values[2] * scale + from->u.values[2];
}

// The velocity of the craft for the next frame: its speed goes towards the one that he wants, at most as fast as its settings allow. If it follows the
// ground, what goes into the ground is taken away. Returns the speed.
float PLAYERcraft::RS_getNewVelocity(float seconds, const Transform *transform, Vec3 *velocity)
{
    float speed = transform->speed;

    if (!(player_flags & PLAYER_FLAG_KEEPS_SPEED)) {
        float speed_up = RS_getCraftConfig()->max_accel;
        float slow_down = RS_getCraftConfig()->max_brake_rate;
        float last_speed = transform->speed;

        if (RS_getWantedSpeed() - transform->speed > speed_up)
            speed = transform->speed + speed_up;
        else if (RS_getWantedSpeed() - transform->speed < slow_down)
            speed = transform->speed + slow_down;
        else
            speed = RS_getWantedSpeed();
        if (speed > RS_getMaxSpeed())
            speed = RS_getMaxSpeed();
        else if (speed < RS_getMinSpeed())
            speed = RS_getMinSpeed();
        if (RS_isNear(last_speed, speed, 0.0001f))
            speed = last_speed;
        if (!(player_flags & PLAYER_FLAG_FOLLOWS_GROUND) || !RS_getGround()->is_found) {
            velocity->RS_setScaled(*RS_getMoveDirection(), speed);
        } else {
            float slope = transform->rotation[2].RS_dot(RS_getGround()->smooth_normal);
            float up_share = 1.0f;

            if (slope < 0.0f)
                up_share = RS_responseCurve(0, RS_abs((RS_acos(slope) - 180.0f) * 57.29578f), 40.0f, 90.0f, 0); // BUG: mixes radians and degrees

            Vec3 wanted;
            Vec3 up_part;
            Vec3 flat;

            wanted.RS_setScaled(*RS_getMoveDirection(), speed);
            up_part.RS_setScaled(RS_getGround()->smooth_normal, RS_getGround()->smooth_normal.RS_dot(wanted));
            flat.RS_setBehind(wanted, up_part, up_share);

            float blend = RS_clamp(RS_getCraftConfig()->hover_speed_blend_scale * seconds, 0.0f, 1.0f);
            float push = 0.0f;
            if (RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) < -0.1f)
                push = -RS_responseCurve(0, RS_getInput()->RS_getAxisValue(AXIS_STICK_Y), 0.0f, 1.0f, 0);

            Vec3 slide;
            Vec3 part;

            slide.RS_setScaled(RS_getGround()->smooth_normal, RS_getGround()->smooth_normal.RS_dot(transform->velocity) * blend);
            part.RS_set(RS_lerp(slide.u.values[0], up_part.u.values[0], push), RS_lerp(slide.u.values[1], up_part.u.values[1], push),
                RS_lerp(slide.u.values[2], up_part.u.values[2], push));
            velocity->RS_setSum(flat, part);
        }
        *RS_getOwnVelocity() = *velocity;
        RS_applySliding(seconds, &RS_getTransform()->velocity, RS_getOwnVelocity(), velocity);
    } else {
        *velocity = transform->velocity;
        RS_getOwnVelocity()->RS_clear();
    }
    return speed;
}

// Moves the craft for one frame, with its own velocity and what else pushes it. The speed that is left after that is its new one.
void PLAYERcraft::RS_move(float seconds, const Vec3 *way)
{
    Transform transform = *RS_getTransform();
    Vec3 velocity;

    RS_getWantedDirection(RS_getMoveDirection());
    *RS_getLastOwnVelocity() = *RS_getOwnVelocity();
    transform.speed = RS_getNewVelocity(seconds, &transform, &transform.velocity);
    *RS_getVelocity() = transform.velocity;
    velocity = *RS_getVelocity();
    RS_getVelocity()->RS_setSum(*RS_getVelocity(), *way);
    if (RS_getConfig()->walks) {
        Vec3 ground_velocity;

        RS_getGroundVelocity(&ground_velocity);
        RS_getVelocity()->RS_setSum(*RS_getVelocity(), ground_velocity);
    }
    RS_slideAlongObstacle(seconds, RS_getVelocity(), RS_getVelocity());
    if (RS_playerStateGet(&player_state) == PLAYER_PLAYS)
        RS_keepInBounds(seconds);
    if (!(player_flags & PLAYER_FLAG_STAYS) && RS_moveWithCollision(seconds))
        RS_turnToFlight(45.0f, RS_getNextRotation());
    if (RS_isNear(*RS_getVelocity(), zero_vector)) {
        RS_getVelocity()->RS_clear();
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
    } else {
        transform.velocity = *RS_getVelocity();
        transform.speed = RS_vec3Length(RS_getVelocity());
    }
    RS_setVelocityAndSpeed(transform.velocity, transform.speed);
}

// The craft for one frame: his forces, how it turns and how it moves. While he changes to another craft or turns back something else moves it.
void PLAYERcraft::RS_updateMovement(float seconds)
{
    *RS_getLastTransform() = *RS_getTransform();
    if (RS_playerStateGet(&player_state) == PLAYER_CHANGES_CRAFT || RS_playerStateGet(&player_state) == PLAYER_TAKES_OFF) {
        RS_setRotation(craft_switch.rotation);
        RS_moveByVelocity(1, seconds);
    } else if (RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK) {
        RS_moveByVelocity(1, seconds);
    } else {
        if (RS_getClsnHandler())
            RS_getClsnHandler()->RS_prepareSearch();

        Vec3 way;

        way.RS_clear();
        *RS_getNextRotation() = *RS_getRotation();
        Quaternion &rotation = aligned_rotation;
        rotation = *RS_getNextRotation();
        RS_applyForces(seconds, &way, RS_getNextRotation());
        RS_updateRotation(seconds);
        RS_setRotation(*RS_getNextRotation());
        RS_move(seconds, &way);
        RS_moveByVelocity(0, seconds);
        RS_pushOutOfGround(seconds);
    }
}

// The craft stops turning, also what the autopilot does. Its speed stays as it is.
void PLAYERcraft::RS_stopTurning()
{
    PLAYER::RS_stopTurning();
    level_turn.RS_set(0.0f, 0.0f, 0.0f);
}

// A force turns the craft around an axis for a fifth of a second, by this angle. Not if one of the kind acts already.
int PLAYERcraft::RS_addTurnForce(PLAYERforce *force, const Vec3 *axis, float angle)
{
    if (RS_countForces(FORCE_KIND_TURN))
        return 0;
    force->RS_reset();
    force->kind = FORCE_KIND_TURN;
    force->RS_setTurn(*axis, angle * 5.0f, 0);
    force->RS_setDuration(0.2f);
    force->RS_setFlags(FORCE_KEEPS_SPEED | FORCE_NO_TURN);
    return RS_addForce(force);
}

// Whether a craft that does not hover near the ground still moves.
int PLAYERcraft::RS_canTurnToFlight()
{
    if (RS_playerStateGet(&player_state) == PLAYER_PLAYS && !fn_8003E6EC(RS_vec3Length(RS_getVelocityConst()), 0.0f, 0.000001f))
        return !RS_getCraftConfigConst()->hovers;
    return 0;
}

// The damage that the craft does to what it flies into: as much of maxRammingDamage as it gets of its own full damage, whatever
// the size of the other.
float PLAYERcraft::RS_getRammingDamage(const Vec3 &direction, const GroundHit *hit)
{
    float scale = RS_getCollisionDamageScale(hit);
    float damage = RS_getCollisionDamage(direction, hit);

    if (!RS_isNearZero(scale) && !fn_8003E6EC(scale, 1.0f, 0.000001f))
        damage /= scale;
    damage /= RS_playerGetHealthStep(this, 6);
    return damage * RS_getCraftConfig()->max_ramming_damage;
}

// How far the speed-up is ready again, from 0 to 1. 0 if the craft has none.
float PLAYERcraft::RS_getSpeedupCharge()
{
    if (!RS_getCraftConfigConst()->has_boost)
        return 0.0f;
    return RS_clamp(RS_getSpeedupTime() / RS_getSpeedupWait(), 0.0f, 1.0f);
}

// Makes the ship faster for a while, and shakes the controller.
void RS_playerCraftStartSpeedup(PLAYERcraft *player)
{
    player->RS_setSpeedupTime(0.0f);
    player->RS_setSpeedupProgress(0.0f);
    RS_rumbleStart(player->rumble, RUMBLE_SPECIAL);
}

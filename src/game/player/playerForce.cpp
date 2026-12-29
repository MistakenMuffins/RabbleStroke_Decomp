#include "ai/homing.h"
#include "math_asm.h"
#include "models/model.h"
#include "physics/physics.h"
#include "player/mml_misc.h"
#include "player/player.h"

// Gives a force its first values: it does nothing.
void PLAYERforce::RS_reset()
{
    kind = 0;
    flags = 0;
    duration = 0.0f;
    time = 0.0f;
    push.RS_clear();
    axis.RS_clear();
    push_strength = 0.0f;
    turn_speed = 0.0f;
    last_seconds = 0.0f;
    last_place.RS_clear();
    last_aim.RS_clear();
    wobble_size.RS_clear();
    wobble_speed.RS_clear();
    active_time = 0.0f;
    wobble_time = 0.0f;
    strength = 1.0f;
}

// The part of a force for FORCE_HOVERS: keeps a ship at its height (hover_height in its settings) above the ground. The ship always falls. While it is lower
// than that, and axis 0 is not far below 0, a spring pulls it up. The ground may rise or fall under it: the spring is damped by the difference to that, which
// counts only up to hover_gravity. Returns whether the spring did anything.
int PLAYERforce::RS_hover(PLAYERcraft *craft, float seconds, Vec3 *velocity)
{
    if (RS_isNearZero(seconds) || !craft || !craft->RS_getGround()->is_found)
        return 0;

    int has_acted = 0;
    Vec3 fall;

    fall.RS_setScaled(craft->RS_getCurrentUpTransform()->rotation[1], craft->RS_getCraftConfig()->hover_gravity * seconds);

    Vec3 place = craft->RS_getTransform()->position;
    Vec3 target = place;

    if (!craft->RS_getCraftConfig()->keeps_to_ground) {
        float part = craft->RS_getHoverStrength(craft->RS_getGround()->distance);

        target.u.values[1] = RS_lerp(craft->RS_getTransform()->position.u.values[1] - craft->RS_getCraftConfig()->hover_height,
            craft->RS_getGround()->smooth_height + craft->RS_getCraftConfig()->hover_height, part);
        fall.RS_scale(craft->RS_getHoverStrength(craft->RS_getGround()->smooth_distance));
    } else {
        target.u.values[1] = craft->RS_getGround()->smooth_height + craft->RS_getCraftConfig()->hover_height;

        PlayerGround *ground = craft->RS_getGround();
        float ceiling = craft->RS_getCraftConfig()->hover_ceiling;

        fall.RS_scale(RS_clamp(ground->smooth_distance / ceiling, 0.0f, 1.0f) * 4.0f + 1.0f);
    }

    Vec3 own_velocity;

    own_velocity.RS_setSum(craft->RS_getTransform()->velocity, fall);
    own_velocity.u.values[2] = 0.0f;
    own_velocity.u.values[0] = 0.0f;

    float rise = craft->RS_getGround()->smooth_height - craft->RS_getGround()->last_smooth_height;
    float lowest = craft->RS_getCraftConfig()->hover_gravity;

    rise = RS_clamp(rise, lowest, -craft->RS_getCraftConfig()->hover_gravity);
    Vec3 target_velocity;

    target_velocity.RS_setScaled(craft->RS_getGround()->smooth_normal, rise);
    target_velocity.u.values[2] = 0.0f;
    target_velocity.u.values[0] = 0.0f;
    target_velocity.RS_scale(1.0f / seconds);

    PlayerGround *ground = craft->RS_getGround();
    float hover_height = craft->RS_getCraftConfig()->hover_height;
    if (ground->smooth_distance < hover_height && craft->RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) > -0.1f) {
        RS_pull(*velocity, place, target, own_velocity, target_velocity, seconds);
        if (!craft->RS_getCraftConfig()->keeps_to_ground)
            velocity->RS_scale(craft->RS_getHoverStrength(craft->RS_getGround()->distance));
        has_acted = 1;
    }
    // The spring never pulls him down.
    if (velocity->u.values[1] < 0.0f)
        velocity->RS_clear();
    if (!craft->RS_getCraftConfig()->keeps_to_ground) {
        // He looks towards the ground: weaker the steeper it is, nothing from 50 degrees on.
        float cosine = craft->RS_getGround()->smooth_normal.RS_dot(craft->RS_getTransform()->rotation[2]);

        if (cosine < 0.0f)
            velocity->RS_scale(RS_responseCurve(RESPONSE_LINEAR, RS_abs(RS_toDegrees(RS_acos(cosine)) - 180.0f), 40.0f, 90.0f, 0));
    }
    velocity->RS_add(fall);
    // While axis 0 is negative he falls more slowly, the farther the stick is moved.
    if (craft->RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) < -0.1f && velocity->u.values[1] < 0.0f)
        velocity->RS_scale(1.0f - RS_abs(craft->RS_getInput()->RS_getAxisValue(AXIS_STICK_Y)));
    return has_acted;
}

// The part of a force for FORCE_WOBBLES: while a player doesn't steer, his ship swings around its place, as if something shook it. The place that it
// wants to be at goes along two sine curves, and a spring pulls the ship there. It begins gently. Returns whether it did anything.
int PLAYERforce::RS_wobble(PLAYERcraft *craft, float seconds, Vec3 *velocity)
{
    int has_acted = 0;

    if (RS_isNearZero(seconds))
        return 0;

    if (craft->RS_getInput()->RS_getAxisValue(AXIS_STICK_X) == 0.0f && craft->RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) == 0.0f) {
        Vec3 offset;
        Matrix34 matrix;

        offset.RS_clear();
        wobble_time += seconds;
        float change = (sinf(wobble_time * 0.6666667f) + 1.5f) * 0.5f;
        float x = sinf(wobble_time * wobble_speed.u.values[0]);
        float y = -sinf(wobble_time * wobble_speed.u.values[1]) * change;

        offset.u.values[0] = x * wobble_size.u.values[0];
        offset.u.values[1] = y * wobble_size.u.values[1];
        Mtx43ToMtxScaled(craft->RS_getTransform(), matrix);
        PSMTXMultVec(&offset, matrix, &offset);

        Vec3 place = craft->RS_getTransform()->position;
        Vec3 target = offset;
        Vec3 own_velocity = craft->RS_getTransform()->velocity;
        Vec3 target_velocity;

        target_velocity.RS_clear();
        target_velocity.RS_setDifference(target, last_aim);
        target_velocity.RS_scale(1.0f / seconds);

        // After a long frame he only goes as far as in one as long as the last.
        if (last_seconds != 0.0f && seconds > last_seconds) {
            Vec3 rest;

            rest.RS_setScaledDifference(target, last_aim, 1.0f - last_seconds / seconds);
            target.RS_subtract(rest);
            seconds = last_seconds;
        }

        RS_pull(*velocity, place, target, own_velocity, target_velocity, seconds);

        float part = active_time / craft->RS_getCraftConfig()->bob_ease_in_time;
        if (part < 1.0f)
            velocity->RS_scale(part);

        last_place = place;
        last_aim = target;
        has_acted = 1;
    }
    return has_acted;
}

// Brings a rotation 20% nearer to one that looks along a direction.
inline void RS_turnTowards(Quaternion &rotation, const Vec3 &way)
{
    Matrix34 matrix;
    Transform transform;

    PSMTXQuat(matrix, &rotation);
    RS_transformFromMtx(&transform, matrix);
    Vec3 direction = way;
    RS_vec3Normalize(&direction);
    RS_transformAimAxis(&transform, &direction, 2);
    Mtx43ToMtxScaled(&transform, matrix);
    Quaternion target;
    RS_quatFromMtx(&target, matrix);
    RS_quatSlerp(&rotation, &rotation, &target, 0.2f);
}

// Lets a force act on a player for one frame: it changes his velocity and his rotation, each of which can be 0. What it does depends on its
// flags. Returns whether it did anything; it doesn't once its time is over.
int PLAYERforce::RS_update(float seconds, PLAYER *player, float, Vec3 *velocity, Quaternion *rotation)
{
    if (RS_isNearZero(seconds))
        return 0;
    if (!RS_hasFlag(FORCE_IS_ENDLESS) && !RS_hasFlag(FORCE_ONCE)) {
        time += seconds;
        if (time >= duration)
            return 0;
    }

    int has_acted = 0;

    if (flags & FORCE_PUSHES && velocity) {
        velocity->RS_addScaled(push, push_strength * seconds);
        has_acted = 1;
    }
    if (flags & FORCE_TURNS && rotation) {
        Quaternion turn;
        Quaternion result;

        RS_quatFromAxisDeg(&turn, &axis, turn_speed * seconds);
        if (is_axis_local)
            RS_quatMult(&result, rotation, &turn);
        else
            RS_quatMult(&result, &turn, rotation);
        *rotation = result;
        has_acted = 1;
    }
    if (flags & FORCE_LOOKS_AHEAD && rotation) {
        const Vec3 &way = player->RS_getTransform()->velocity;

        if (!RS_isNear(way, zero_vector)) {
            RS_turnTowards(*rotation, way);
        }
        has_acted = 1;
    }
    if (flags & FORCE_SPEEDS_UP && velocity) {
        Vec3 more;

        more.RS_setScaled(player->RS_getTransform()->velocity, speed_up * seconds);
        velocity->RS_add(more);
        has_acted = 1;
    }
    if (flags & FORCE_TURNS_BACK && velocity) {
        velocity->RS_setScaled(player->RS_getTransform()->velocity, -1.0f);
        has_acted = 1;
    }
    if (flags & FORCE_HOVERS && velocity) {
        if (!RS_playerStateGet(&player->player_state)) {
            PLAYERcraft *craft = dynamic_cast<PLAYERcraft *>(player);
            if (craft && PLAYERforce::RS_hover(craft, seconds, velocity))
                has_acted = 1;
        }
    }
    if (flags & FORCE_WOBBLES && velocity) {
        if (!RS_playerStateGet(&player->player_state)) {
            PLAYERcraft *craft = dynamic_cast<PLAYERcraft *>(player);
            if (craft && PLAYERforce::RS_wobble(craft, seconds, velocity))
                has_acted = 1;
        }
    }
    // UNUSED: the result makes no difference.
    if (flags & FORCE_1000 && velocity)
        RS_playerStateGet(&player->player_state);

    if (has_acted)
        active_time += seconds;
    else
        active_time = 0.0f;
    last_seconds = seconds;

    if (has_acted) {
        if (flags & FORCE_KEEPS_SPEED)
            player->player_flags |= PLAYER_FLAG_KEEPS_SPEED;
        if (flags & FORCE_NO_TURN)
            player->player_flags |= PLAYER_FLAG_NO_TURN;
        if (flags & FORCE_KEEPS_LEVEL)
            player->player_flags |= PLAYER_FLAG_KEEPS_LEVEL;
        if (flags & FORCE_HOVERS)
            player->player_flags |= PLAYER_FLAG_FOLLOWS_GROUND;
    } else {
        if (flags & FORCE_HOVERS)
            player->player_flags &= ~PLAYER_FLAG_FOLLOWS_GROUND;
    }

    if (RS_hasFlag(FORCE_ONCE)) {
        // Its time is over now: 1 second of 0.
        RS_clearFlag(FORCE_ONCE);
        RS_setDuration(0.0f);
        time = 1.0f;
    }
    return has_acted;
}

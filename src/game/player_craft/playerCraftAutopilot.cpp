#include "ai/homing.h"
#include "hud/hud.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"

// Keeps a craft between the floor and the ceiling of the level, for one frame: beyond them, or nearly there for one that does not hover, it pushes
// its velocity back, more and more over hover_push_down_time seconds. The more its nose points back already, the less it pushes.
int PLAYERcraft::RS_keepInBounds(float seconds)
{
    player_flags &= ~PLAYER_FLAG_LEVELS_FAST;
    if (!RS_hasHeightLimits() || RS_isInSpace())
        return 0;

    float ceiling = RS_getCeilingHeight();
    float floor = RS_getFloorHeight();
    float height = RS_getTransform()->position.u.values[1];
    float margin = RS_getCeilingMargin();

    if (RS_getHoverRoom() >= 1.0f) {
        if (RS_getCraftConfig()->hovers)
            return 0;
    } else {
        margin = RS_getCraftConfig()->hover_ceiling_soft;
    }
    float full;

    if (height >= ceiling - margin) {
        full = 1.0f;

        if (height > ceiling) {
            float part = time_beyond_height_limits;

            part += seconds;
            time_beyond_height_limits = part;
            part /= RS_getCraftConfig()->hover_push_down_time;

            if (RS_getTransform()->rotation[2].u.values[1] <= -0.3f)
                return 0;

            float scale = full;

            if (RS_getTransform()->rotation[2].u.values[1] < 0.3f)
                scale = (RS_getTransform()->rotation[2].u.values[1] + 0.3f) / 0.6f;
            part *= scale;
            if (RS_getVelocity()->u.values[1] >= 0.0f) {
                RS_getVelocity()->u.values[1] += (ceiling - height) * part;
            } else {
                Vec3 *velocity = RS_getVelocity();
                float push = (ceiling - height) * part;

                if (RS_abs(velocity->u.values[1]) < RS_abs(push))
                    RS_getVelocity()->u.values[1] += push;
            }
        } else {
            time_beyond_height_limits = 0.0f;
        }
    } else if (height < floor + RS_getFloorMargin()) {
        // UNUSED: how far it is into the lowest layer
        float depth = 0.0f;

        if (height < floor + RS_getFloorMargin() && height > floor)
            depth = (floor + RS_getFloorMargin() - height) / RS_getFloorMargin();

        full = 1.0f;
        if (height < floor) {
            float part = time_beyond_height_limits;

            part += seconds;
            time_beyond_height_limits = part;
            part /= RS_getCraftConfig()->hover_push_down_time;

            if (RS_getTransform()->rotation[2].u.values[1] >= 0.3f)
                return 0;

            float scale = full;

            if (RS_getTransform()->rotation[2].u.values[1] > 0.0f)
                scale = 1.0f - RS_getTransform()->rotation[2].u.values[1] / 0.3f;
            part *= scale;
            if (RS_getVelocity()->u.values[1] >= 0.0f) {
                RS_getVelocity()->u.values[1] += (floor - height) * part;
            } else {
                Vec3 *velocity = RS_getVelocity();
                float push = (floor - height) * part;

                if (RS_abs(velocity->u.values[1]) < RS_abs(push))
                    RS_getVelocity()->u.values[1] += push;
            }
        } else {
            time_beyond_height_limits = 0.0f;
        }
    } else {
        time_beyond_height_limits = 0.0f;
    }
    return 0;
}

// The craft turns by itself towards a place, or towards the object that is there, as long as he does not steer. Not if he is there already, or
// has flown past it.
void PLAYERcraft::RS_autoAlign(float seconds, const Transform *target, int object_handle, int checks_all_input, int has_delay)
{
    int steers;

    if (checks_all_input)
        steers = RS_getInput()->RS_getAxisValue(AXIS_STICK_X) != 0.0f || RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) != 0.0f || RS_getInput()->RS_getSecondTrigger() != 0.0f
            || RS_getInput()->RS_getFirstTrigger() != 0.0f || RS_getInput()->RS_getButtonAndAxis(9,
                2) != 0.0f || RS_getInput()->RS_getButton(BUTTON_L) != 0.0f
            || RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) != 0.0f;
    else
        steers = RS_getInput()->RS_getAxisValue(AXIS_STICK_X) != 0.0f || RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) != 0.0f;
    if (steers || (!(player_flags & PLAYER_FLAG_ALIGNS) && RS_seesWatchedObject())) {
        player_flags &= ~PLAYER_FLAG_ALIGNS;
        level_delay = RS_getCraftConfig()->auto_align_delay;
        return;
    }
    if (has_delay) {
        level_delay -= seconds;
        if (RS_getCraftConfig()->auto_align_delay != 0.0f && level_delay > 0.0f)
            return;
        level_delay = 0.0f;
    }

    int is_there = 0;
    Vec3 way;
    Vec3 direction;

    way.RS_setDifference(target->position, RS_getTransform()->position);
    direction = way;

    float distance = RS_vec3Normalize(&direction);

    if (RS_getAlignRadius() == 0.0f) {
        if (object_handle != -1) {
            Sphere sphere;

            RS_handleResolve(object_handle)->RS_calcSphere(&sphere);
            is_there = distance <= sphere.radius * 1.5f;
        }
    } else {
        is_there = distance <= RS_getAlignRadius();
    }

    float cosine = direction.RS_dot(RS_getTransform()->rotation[2]);

    if ((way.RS_dot(RS_getTransform()->rotation[2]) >= 0.0f || is_there)
        && (!(player_flags & PLAYER_FLAG_ALIGNS) || RS_abs(RS_toDegrees(RS_acos(cosine))) < RS_getCraftConfig()->auto_align_min_angle)) {
        player_flags &= ~PLAYER_FLAG_ALIGNS;
    } else {
        Transform aim = *target;

        if (RS_isNear(RS_abs(aim.rotation[1].RS_dot(direction)), 1.0f, 0.001f))
            aim.rotation[1] = aim.rotation[2];
        aim.rotation[2] = direction;
        RS_transformStraighten(&aim);
        aim.position = RS_getTransform()->position;

        Transform turned = *RS_getTransform();
        Matrix34 matrix;

        RS_transformTurnLike(&turned, &aim, RS_toRadians(RS_getCraftConfig()->auto_align_angle_speed) * seconds);
        Mtx43ToMtxScaled(&turned, matrix);
        RS_quatFromMtx(&aligned_rotation, matrix);
        player_flags |= PLAYER_FLAG_ALIGNS | PLAYER_FLAG_KEEPS_LEVEL;
    }
}

// A craft that hovers turns so that it stands on the ground, more and more the lower it is, unless he steers. If it is too high its nose does not go
// up any more.
void PLAYERcraft::RS_alignToGround(float seconds, const Vec3 *normal, Quaternion *rotation)
{
    if (!RS_getGround()->is_found)
        return;
    if (RS_getHoverRoom() < 1.0f) {
        player_flags &= ~PLAYER_FLAG_ALIGNS;
        if (RS_getWantedTurn()->u.values[0] < 0.0f && RS_getTransform()->rotation[2].u.values[1] >= 0.0f) {
            if (RS_getHoverRoom() > 0.3f)
                RS_getWantedTurn()->u.values[0] *= RS_getHoverRoom();
            else
                player_flags |= PLAYER_FLAG_NO_PITCH;
        }
        return;
    }
    if (!RS_isZero(*RS_getWantedTurn())) {
        player_flags &= ~PLAYER_FLAG_ALIGNS;
        if (RS_getGround()->distance < RS_getHoverHeight() && RS_getWantedTurn()->u.values[0] > 0.0f)
            RS_getWantedTurn()->u.values[0] *= RS_getHoverStrength(RS_getGround()->smooth_distance);
        return;
    }

    float strength = RS_getHoverStrength(RS_getGround()->distance);

    if (!(strength > 0.0f)) {
        player_flags &= ~PLAYER_FLAG_ALIGNS;
        return;
    }

    Vec3 up = *normal;
    Vec3 from_up;
    Vec3 side;

    if (RS_getCraftConfig()->keeps_to_ground) {
        side = RS_getTransform()->rotation[0];
        side.u.values[1] = 0.0f;
        RS_vec3Normalize(&side);
        from_up.RS_setBehind(*normal, side, normal->RS_dot(side));
        if (!RS_isNear(from_up, zero_vector))
            RS_vec3Normalize(&from_up);
        else
            from_up = y_vector;
        up = from_up;
    }
    from_up = RS_getCurrentUpTransform()->rotation[1];

    Vec3 to_up = up;
    Quaternion from;
    Quaternion to;
    Quaternion between;

    RS_quatFromAxisRad(&from, &from_up, 0.0f);
    RS_quatFromAxisRad(&to, &to_up, 0.0f);
    RS_quatSlerp(&between, &from, &to, strength);
    RS_vec3RotateByQuat(&up, &up, &between);
    RS_vec3Normalize(&up);

    Transform aim = *RS_getTransform();

    if (RS_isNear(RS_abs(aim.rotation[2].RS_dot(up)), 1.0f, 0.001f)) {
        aim.rotation[2] = aim.rotation[1];
        if (aim.rotation[1].u.values[1] > 0.0f)
            aim.rotation[2].RS_scale(-1.0f);
    }
    aim.rotation[1] = up;
    RS_transformStraightenAround(&aim, 1);

    Transform turned = *RS_getTransform();
    float angle = RS_abs(RS_toDegrees(RS_acos(RS_getTransform()->rotation[1].RS_dot(up))));

    angle *= 5.0f;
    if (RS_isNear(angle, 0.0f, 0.005f)) {
        *rotation = *RS_getNextRotation();
        player_flags |= PLAYER_FLAG_KEEPS_LEVEL;
    } else {
        Matrix34 matrix;

        RS_transformTurnLike(&turned, &aim, RS_toRadians(angle) * seconds);
        Mtx43ToMtxScaled(&turned, matrix);
        RS_quatFromMtx(rotation, matrix);
        player_flags |= PLAYER_FLAG_ALIGNS | PLAYER_FLAG_KEEPS_LEVEL;
    }
}

// A craft that hovers turns its nose away from the ground if it is too low, and down if it is higher than it can hover.
void PLAYERcraft::RS_turnNoseFromGround(float seconds, const Vec3 *normal, Quaternion *rotation)
{
    if (!RS_getGround()->is_found)
        return;

    int is_high = 0;
    float strength; // UNUSED: never read

    if (RS_getHoverRoom() < 1.0f) {
        is_high = 1;
        strength = RS_getHoverRoom();
    } else {
        if (!(RS_getGround()->smooth_distance < RS_getHoverHeight()))
            return;
        strength = RS_getHoverStrength(RS_getGround()->smooth_distance);
    }

    Matrix34 matrix;
    Transform aim;

    PSMTXQuat(matrix, rotation);
    RS_transformReset(&aim);
    RS_transformFromMtxWithSpeed(&aim, matrix);
    if (is_high) {
        if (!(aim.rotation[2].RS_dot(*normal) > 0.0f))
            return;
    } else {
        if (!(aim.rotation[2].RS_dot(*normal) < 0.0f))
            return;
    }
    if (RS_isNear(RS_abs(aim.rotation[2].RS_dot(*normal)), 1.0f, 0.001f)) {
        aim.rotation[2] = aim.rotation[1];
        if (aim.rotation[1].u.values[1] > 0.0f)
            aim.rotation[2].RS_scale(-1.0f);
    }
    aim.rotation[1] = *normal;
    RS_transformStraightenAround(&aim, 0);

    Transform turned;

    RS_transformReset(&turned);
    RS_transformFromMtxWithSpeed(&turned, matrix);

    float angle = RS_abs(RS_toDegrees(RS_acos(turned.rotation[2].RS_dot(aim.rotation[2]))));

    if (!is_high)
        angle *= 4.0f;
    else
        angle *= 2.0f;
    if (!RS_isNear(angle, 0.0f, 0.005f)) {
        RS_transformTurnLike(&turned, &aim, RS_toRadians(angle) * seconds);
        Mtx43ToMtxScaled(&turned, matrix);
        RS_quatFromMtx(rotation, matrix);
    }
}

// Near the floor or the ceiling of the level the craft turns its nose away from it.
void PLAYERcraft::RS_turnNoseFromHeightLimits(float seconds, const Vec3 *up, Quaternion *rotation)
{
    if (!RS_hasHeightLimits() || RS_isInSpace())
        return;

    int is_high = 0;
    float ceiling = RS_getCeilingHeight();
    float floor = RS_getFloorHeight();
    float height = RS_getTransform()->position.u.values[1];
    float margin = RS_getCeilingMargin();

    if (!(height >= ceiling - margin) && height > floor + margin)
        return;
    if (height >= ceiling - margin)
        is_high = 1;

    Matrix34 matrix;
    Transform aim;

    PSMTXQuat(matrix, rotation);
    RS_transformReset(&aim);
    RS_transformFromMtxWithSpeed(&aim, matrix);
    if (is_high) {
        if (!(aim.rotation[2].RS_dot(*up) > 0.0f))
            return;
    } else {
        if (!(aim.rotation[2].RS_dot(*up) < 0.0f))
            return;
    }
    float angle = RS_abs(aim.rotation[2].RS_dot(*up));

    if (RS_isNear(angle, 1.0f, 0.001f)) {
        aim.rotation[2] = aim.rotation[1];
        if (aim.rotation[1].u.values[1] > 0.0f)
            aim.rotation[2].RS_scale(-1.0f);
    }
    if (aim.rotation[1].u.values[1] >= 0.0f)
        aim.rotation[1] = *up;
    else
        aim.rotation[1].RS_setScaled(*up, -1.0f);
    aim.rotation[2].RS_setBehind(aim.rotation[2], aim.rotation[1], aim.rotation[2].RS_dot(aim.rotation[1]));
    RS_transformStraightenAround(&aim, 2);

    Transform turned;

    RS_transformReset(&turned);
    RS_transformFromMtxWithSpeed(&turned, matrix);

    angle = RS_abs(RS_toDegrees(RS_acos(turned.rotation[2].RS_dot(aim.rotation[2]))));
    angle *= 2.0f;
    if (!RS_isNear(angle, 0.0f, 0.005f)) {
        RS_transformTurnLike(&turned, &aim, RS_toRadians(angle) * seconds);
        Mtx43ToMtxScaled(&turned, matrix);
        RS_quatFromMtx(rotation, matrix);
    }
}

// A factor for how fast the nose of the craft turns up near the ceiling of the level or down near its floor: less and less the
// nearer it is, 0 beyond them. In all other cases it is 1.
float PLAYERcraft::RS_getHeightLimitPitchScale()
{
    if (!RS_hasHeightLimits() || RS_getCraftConfigConst()->hovers || RS_isInSpace())
        return 1.0f;

    float ceiling = RS_getCeilingHeight();
    float floor = RS_getFloorHeight();
    float height = RS_getTransform()->position.u.values[1];
    float margin = RS_getCeilingMargin();
    float scale = 1.0f;
    float nose_down = RS_getWantedTurnConst()->u.values[0] * RS_getTransform()->rotation[1].u.values[1]; // how fast its nose turns down; below 0: up

    if (height >= ceiling - margin && nose_down < 0.0f) {
        if (height >= ceiling)
            scale = 0.0f;
        else
            scale = RS_abs(ceiling - height) / margin;
    } else if (height <= floor + margin && nose_down > 0.0f) {
        if (height <= floor)
            scale = 0.0f;
        else
            scale = RS_abs(floor - height) / margin;
    }
    return scale;
}

// Whether the autopilot turns the nose of the craft back to level: when the player lets go of the stick, or whatever he
// does while it turns back or while one of two flags is set.
int PLAYERcraft::RS_levelsPitch()
{
    if (RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK || (!RS_getCraftConfig()->hovers && player_flags & PLAYER_FLAG_LEVELS_FAST)
        || player_flags & PLAYER_FLAG_MUST_LEVEL) {
        player_flags |= PLAYER_FLAG_LEVELS_PITCH;
        return 1;
    }
    if (!auto_level) {
        player_flags &= ~PLAYER_FLAG_LEVELS_PITCH;
        return 0;
    }
    if (RS_getCraftConfig()->hovers && RS_getGround()->is_found && RS_getHoverStrength(RS_getGround()->distance) > 0.0f) {
        player_flags &= ~PLAYER_FLAG_LEVELS_PITCH;
        return 0;
    }
    if (RS_getInput()->RS_getAxisValue(AXIS_STICK_X) != 0.0f || RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) != 0.0f
        || (RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)) {
        player_flags &= ~PLAYER_FLAG_LEVELS_PITCH;
    } else if (RS_abs(RS_getAngles()->u.values[0]) > RS_getCraftConfig()->auto_pitch_threshold) {
        if (!RS_isNoseDown())
            player_flags |= PLAYER_FLAG_LEVELS_PITCH;
    } else if (RS_abs(RS_getAngles()->u.values[0]) < RS_getCraftConfig()->auto_pitch_min_threshold) {
        player_flags &= ~PLAYER_FLAG_LEVELS_PITCH;
    }
    if (player_flags & PLAYER_FLAG_LEVELS_PITCH)
        return 1;
    return 0;
}

// Whether the autopilot turns the craft upright again: when the player lets go of the stick or flies steeply and not towards the ground, or whatever
// he does while it turns back. Not while its nose is within 40 degrees of straight up or down.
int PLAYERcraft::RS_levelsRoll()
{
    if (RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK || player_flags & PLAYER_FLAG_MUST_LEVEL) {
        player_flags |= PLAYER_FLAG_LEVELS_ROLL;
        return 1;
    }
    if (!auto_roll) {
        player_flags &= ~PLAYER_FLAG_LEVELS_ROLL;
        return 0;
    }
    player_flags &= ~PLAYER_FLAG_LEVELS_ROLL;
    if (is_nose_vertical || RS_abs(RS_getAngleToVertical()) < 40.0f || turns_around_own_axes)
        return 0;

    int is_steep = !RS_isNoseDown() && RS_getTransform()->rotation[1].u.values[1] > 0.0f && RS_abs(RS_getTransform()->rotation[2].u.values[1]) > 0.45f;

    if ((RS_getInput()->RS_getAxisValue(AXIS_STICK_X) == 0.0f && RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) == 0.0f) || is_steep) {
        if (RS_abs(RS_getAngles()->u.values[2]) > RS_getCraftConfig()->auto_roll_min_threshold) {
            if (RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f)
                player_flags &= ~PLAYER_FLAG_LEVELS_ROLL;
            else
                player_flags |= PLAYER_FLAG_LEVELS_ROLL;
        }
    }

    int levels = 1;

    if (!(player_flags & PLAYER_FLAG_LEVELS_ROLL))
        levels = 0;
    return levels;
}

// The autopilot of a craft, for one frame: turns it back to level, and moves it back into the area of the level.
void PLAYERcraft::RS_updateAutopilot(float seconds)
{
    if (!RS_getConfig()->walks) {
        if (RS_levelsRoll())
            RS_getLevelTurn()->u.values[2] = RS_getLevelRollSpeed();
        if (RS_levelsPitch())
            RS_getLevelTurn()->u.values[0] = RS_getLevelPitchSpeed();
    }
    if (RS_checkTurnback(seconds))
        RS_moveTurnback(seconds);
}

// Watches whether the craft has left the outer area of the level: then the autopilot turns it back. Returns whether it does.
int PLAYERcraft::RS_checkTurnback(float seconds)
{
    int is_outside = 0;

    if (player_flags & PLAYER_FLAG_TURNS_BACK)
        turnback.time += seconds;
    if (player_manager->RS_isOutOfOuterArea(&RS_getTransform()->position))
        is_outside = 1;
    if (is_outside) {
        if (!(player_flags & PLAYER_FLAG_TURNS_BACK))
            RS_startTurnback();
    } else {
        if (RS_isTurnbackOver(0))
            RS_endTurnback();
        turnback.last_place = RS_getTransform()->position;
        turnback.has_last_place = 1;
    }
    if (player_flags & PLAYER_FLAG_TURNS_BACK)
        return 1;
    return 0;
}

// How far above the ground the craft stays, at least, if it turns back from this place.
float PLAYERcraft::RS_getTurnbackMinHeight(const Transform *transform)
{
    if (RS_isInSpace())
        return 0.0f;

    Transform start = *transform;
    Matrix34 matrix;
    Vec3 position;
    float lowest = 3.4028235e38f; // the largest that there is

    start.rotation[2].RS_setNegative(start.rotation[2]);
    start.rotation[0].RS_setNegative(start.rotation[0]);
    for (float time = 0.0f; time < TURNBACK_TIME; time += 0.2f) {
        player_manager->RS_getTurnback(RS_clamp(time / TURNBACK_TIME, 0.0f, 1.0f), matrix, &start, 0);
        RS_mtxGetPosition(&position, matrix);

        float height = position.u.values[1] - RS_playerGetGroundHeight(&position, 0, 0);

        if (height < lowest)
            lowest = height;
    }
    return lowest;
}

// Works out where a craft that has left the area starts to turn back: at its last place inside of the area, on its way to
// the center of it, upright and not below the ground.
void PLAYERcraft::RS_getTurnbackStart(Transform *place)
{
    Vec3 way;
    Vec3 center;
    Vec3 direction;
    Transform start;

    player_manager->RS_getOuterAreaCenter(&center);
    turnback.center = center;
    direction = way.RS_setDifference(center, turnback.last_place);
    start = *RS_getCurrentUpTransform();
    // BUG: this asks whether the way goes straight up or down, along the up axis, which only works with a direction of length 1, but this one is as
    // long as the way to the center. So the up axis is hardly ever changed, and on a way straight up RS_transformStraighten gets two axes that point
    // the same way.
    if (fn_8003E6EC(RS_abs(start.rotation[1].RS_dot(direction)), 1.0f, 0.001f))
        start.rotation[1] = start.rotation[2];
    start.rotation[2] = direction;
    RS_transformStraighten(&start);
    if (start.rotation[1].u.values[1] < 0.0f) {
        start.rotation[1].RS_setNegative(start.rotation[1]);
        start.rotation[0].RS_setNegative(start.rotation[0]);
    }
    start.position = turnback.last_place;
    if (!RS_isInSpace()) {
        float ground = RS_playerGetGroundHeight(&start.position, 0, 0);

        if (start.position.u.values[1] < ground + RS_getObject()->RS_getSphere()->radius)
            start.position.u.values[1] = ground + RS_getObject()->RS_getSphere()->radius;
    }
    *place = start;
}

// The craft has left the area of the level: from now on the autopilot turns it back, and a camera shows that.
void PLAYERcraft::RS_startTurnback()
{
    Transform start;

    player_flags |= PLAYER_FLAG_TURNS_BACK;
    turnback.time = 0.0f;
    RS_playerStateSet(&player_state, PLAYER_TURNS_BACK);
    turnback.had_view_on = is_view_on;
    RS_endTargetingComputer(1, 1);
    RS_resetValues(PLAYER_RESET_RUMBLE, 0);
    RS_getTurnbackStart(&start);
    if (!RS_isInSpace()) {
        float height = RS_getTurnbackMinHeight(&start);

        if (height < RS_getObject()->RS_getSphere()->radius + 5.0f)
            start.position.u.values[1] += RS_abs(RS_getObject()->RS_getSphere()->radius + 5.0f - height);
    }
    turnback.start = start;
    start.rotation[2].RS_setNegative(start.rotation[2]);
    start.rotation[0].RS_setNegative(start.rotation[0]);
    RS_getCameraManager()->RS_startTurnbackCamera(&start);
    RS_setRotationFromTransform(&start);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
}

// The craft has turned back: the player flies it again.
void PLAYERcraft::RS_endTurnback()
{
    RS_resetValues(PLAYER_RESET_RUMBLE, 0);
    player_flags &= ~PLAYER_FLAG_TURNS_BACK;
    RS_playerStateSet(&player_state, PLAYER_PLAYS);
    turnback.time = 0.0f;
    RS_getCameraManager()->RS_endTurnbackCamera();
    RS_setRotationFromTransform(&turnback.start);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_12, 0);
    RS_hudShow(&game_hud, 1, player);
    if (turnback.had_view_on)
        RS_startTargetingComputer(1);
}

// Moves a craft that turns back, with the animation of craftTurnback. Returns 0 once that is over.
int PLAYERcraft::RS_moveTurnback(float seconds)
{
    float part = turnback.time / TURNBACK_TIME;

    if (part >= 1.0f) {
        RS_setRotationFromTransform(&turnback.start);
        RS_setPositionFromTransform(turnback.start);
        return 0;
    }

    Transform start = turnback.start;
    Matrix34 matrix;
    Vec3 position;
    Vec3 way;

    start.rotation[2].RS_setNegative(start.rotation[2]);
    start.rotation[0].RS_setNegative(start.rotation[0]);
    player_manager->RS_getTurnback(part, matrix, &start, 0);
    RS_setRotationFromMatrix(matrix);
    RS_mtxGetPosition(&position, matrix);
    if (!RS_isInSpace()) {
        float ground = RS_playerGetGroundHeight(&position, 0, 0);

        if (position.u.values[1] < ground + RS_getObject()->RS_getSphere()->radius)
            position.u.values[1] = ground + RS_getObject()->RS_getSphere()->radius;
    }
    way.RS_setScaledDifference(position, RS_getTransform()->position, 1.0f / seconds);
    RS_setVelocity(way);
    return 1;
}

// How strongly the ground carries a craft that hovers at this height: 1 on the ground, 0 from hover_upper_height on.
float PLAYERcraft::RS_getHoverStrength(float height)
{
    if (height >= RS_getHoverUpperHeight())
        return 0.0f;
    if (height <= 0.0f)
        return 1.0f;
    return RS_clamp((RS_getHoverUpperHeight() - height) / RS_getHoverUpperHeight(), 0.0f, 1.0f);
}

// How fast the autopilot turns the nose of the craft back to level, in degrees per second.
float PLAYERcraft::RS_getLevelPitchSpeed()
{
    float pitch = RS_getAngles()->u.values[0];
    float speed = -pitch * RS_getAutoPitchSpeed();

    if (player_flags & PLAYER_FLAG_LEVELS_FAST)
        speed *= 4.0f;
    return speed;
}

// How fast the autopilot turns the craft upright again when it leans to the side, in degrees per second.
float PLAYERcraft::RS_getLevelRollSpeed()
{
    float roll = RS_getAngles()->u.values[2];

    return -roll * RS_getAutoRollSpeed();
}

// Whether the craft has been turning back for four seconds.
int PLAYERcraft::RS_isTurnbackOver(int)
{
    if (player_flags & PLAYER_FLAG_TURNS_BACK && turnback.time >= TURNBACK_TIME)
        return 1;
    return 0;
}

#include "characters/character.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"

inline float RS_atan2(float y, float x) { return atan2(y, x); }

// The angles of a transform, in radians: how far it leans to the side, how far it points up, and which way it points, as seen from above. The first and the
// last one go from 0 to 2 pi.
void RS_transformGetAngles(const Transform *transform, float *roll, float *pitch, float *heading)
{
    float new_heading;
    float x;
    float z;
    float new_roll;
    float new_pitch = fn_8003D55C(transform->rotation[2].u.values[1]);
    float cosine = cosf(new_pitch);
    if (cosine != 0.0f) {
        float scale = 1.0f / cosine;
        x = transform->rotation[2].u.values[0] * scale;
        z = transform->rotation[2].u.values[2] * scale;
        new_heading = RS_atan2(x, z);
        if (new_heading < 0.0f)
            new_heading += 6.28318531f;
        new_roll = RS_atan2(transform->rotation[0].u.values[1] * scale, transform->rotation[1].u.values[1] * scale);
    } else { // It points straight up or down: then only the heading says how it is turned.
        z = transform->rotation[0].u.values[0] + 2.0f * transform->rotation[1].u.values[2];
        x = transform->rotation[0].u.values[2] + 2.0f * transform->rotation[1].u.values[0];
        new_heading = RS_atan2(x, z);
        if (new_heading < 0.0f)
            new_heading += 6.28318531f;
        new_roll = 0.0f;
    }
    if (new_heading != 0.0f)
        new_heading = 6.28318531f - new_heading;
    new_roll = -new_roll;
    if (new_roll < 0.0f)
        new_roll += 6.28318531f;
    *heading = new_heading;
    *pitch = new_pitch;
    *roll = new_roll;
}

// The angles to turn by around the y axis and then up, from straight ahead to a place, in radians.
static inline void RS_getAngles(const Vec3 &place, float &yaw, float &pitch)
{
    Matrix34 turn;
    Vec3 direction;

    direction.RS_set(place.u.values[0], 0.0f, place.u.values[2]);
    RS_vec3Normalize(&direction);
    float angle = RS_acos(z_vector.RS_dot(direction));
    if (place.u.values[0] < 0.0f)
        angle = -angle;
    yaw = angle;

    RS_mtxFromRotYRad(turn, -yaw);
    fn_8003E8E0(&direction, turn, &place);
    RS_vec3Normalize(&direction);
    angle = RS_acos(z_vector.RS_dot(direction));
    if (place.u.values[1] < 0.0f)
        angle = -angle;
    pitch = angle;
}

// Keeps a value between -highest and highest.
static inline float RS_limit(float value, float highest)
{
    if (value > highest)
        value = highest;
    else if (value < -highest)
        value = -highest;
    return value;
}

// Turns a part of an object towards a place, with a limited speed and between limits: *yaw and *pitch are its angles now, in radians.
// It looks from 0.7 m behind the node. Returns 0 if the place is outside of the limits; with bit 0 of the flags the part does not turn then.
int RS_aimNodeAtPlace(int node, int model_handle, const Transform *transform, const Vec3 *place, float *yaw, float *pitch, float max_yaw, float min_yaw,
    float max_pitch, float min_pitch, float speed, float seconds, int flags)
{
    Matrix34 matrix;
    Transform node_transform;
    Vec3 local_place;

    RS_modelGetNodeTransform(&node_transform, model_handle, transform, node);
    node_transform.position.RS_addScaled(node_transform.rotation[2], -0.7f);

    Mtx43ToMtxScaled(&node_transform, matrix);
    RS_mtxInverseNoScale(matrix, matrix);
    PSMTXMultVec(&local_place, matrix, place);

    float yaw_step;
    float pitch_step;
    RS_getAngles(local_place, yaw_step, pitch_step);

    // The node is turned by the angles of the last frame already, so these come on top of them.
    int is_in_reach = 1;
    int is_yaw_in_reach = 1;
    if (yaw_step + *yaw > max_yaw) {
        is_yaw_in_reach = 0;
        is_in_reach = 0;
    } else if (yaw_step + *yaw < min_yaw) {
        is_yaw_in_reach = 0;
        is_in_reach = 0;
    } else if (pitch_step + *pitch > max_pitch)
        is_in_reach = 0;
    else if (pitch_step + *pitch < min_pitch)
        is_in_reach = 0;
    if (!is_in_reach && (flags & 1)) {
        yaw_step = 0.0f;
        pitch_step = 0.0f;
    }

    // To the side it goes as far as it can; up and down only if it can also turn there.
    float highest = speed * seconds;
    *yaw += RS_limit(yaw_step, highest);
    if (is_yaw_in_reach)
        *pitch += RS_limit(pitch_step, highest);

    if (*yaw > max_yaw)
        *yaw = max_yaw;
    else if (*yaw < min_yaw)
        *yaw = min_yaw;
    if (*pitch > max_pitch)
        *pitch = max_pitch;
    else if (*pitch < min_pitch)
        *pitch = min_pitch;
    return is_in_reach;
}

// Where to shoot to hit something that flies on straight ahead, if both start now: the place where the shot meets the target. If it can't, that is where
// the target is now.
void RS_getLeadPlace(const Transform *shooter, const Transform *target, Vec3 *place, float shot_speed)
{
    Vec3 way;
    way.RS_setDifference(target->position, shooter->position);

    // The time until both are at the same place comes from a quadratic equation; c is four times what it is there.
    float a = target->rotation[2].RS_lengthSquared() * (target->speed * target->speed) - shot_speed * shot_speed;
    // BUG: this should be the dot product of the way and the target's velocity, so the way that the target flies does not matter here.
    float b = 2.0f * (way.u.values[0] + way.u.values[1] + way.u.values[2]);
    float c = 4.0f * way.RS_lengthSquared();
    float time = b * b - a * c; // not a time yet: what the root is taken of
    if (time >= 0.0f) {
        time = RS_sqrt(time);
        if (a >= 0.0f)
            time = (time - b) / (2.0f * a);
        else
            time = (-b - time) / (2.0f * a);
        place->RS_setAlong(target->position, target->rotation[2], time * target->speed);
    } else
        *place = target->position;
}

// The angle after a step from one angle to another, the shorter way round, in radians from 0 to 2 pi.
float RS_angleStep(float from, float to, float step)
{
    float distance = RS_abs(from - to);
    if (distance > 3.14159265f)
        distance = 6.28318531f - distance;
    if (distance <= step) {
        from = to;
    } else if (from >= to) {
        if (from - to <= 3.14159265f)
            from -= step;
        else
            from += step;
    } else {
        if (to - from <= 3.14159265f)
            from += step;
        else
            from -= step;
    }
    if (from >= 6.28318531f)
        from -= 6.28318531f;
    else if (from < 0.0f)
        from += 6.28318531f;
    return from;
}

// The angle after a step from one angle to another, the shorter way round, in radians from -pi to pi. RS_angleStep is the same from 0 to 2 pi.
float RS_angleStepSigned(float from, float to, float step)
{
    float distance = RS_abs(from - to);
    if (distance > 3.14159265f)
        distance = 6.28318531f - distance;
    if (distance <= step) {
        from = to;
    } else if (from >= to) {
        if (from - to <= 3.14159265f)
            from -= step;
        else
            from += step;
    } else {
        if (to - from <= 3.14159265f)
            from += step;
        else
            from -= step;
    }
    if (from >= 3.14159265f)
        from -= 6.28318531f;
    else if (from < -3.14159265f)
        from += 6.28318531f;
    return from;
}

// Which way a transform points from above, as an angle in radians from 0 to 2 pi; it grows to the right. If it points straight up or down, that is the way
// that its underside points.
float RS_transformGetHeading(const Transform *transform)
{
    float angle;
    if (transform->rotation[2].u.values[0] != 0.0f || transform->rotation[2].u.values[2] != 0.0f)
        angle = atan2(-transform->rotation[2].u.values[0], transform->rotation[2].u.values[2]);
    else
        angle = atan2(transform->rotation[1].u.values[0], -transform->rotation[1].u.values[2]);
    if (angle < 0.0f)
        angle += 6.28318531f;
    return angle;
}

// Which way a direction points from above, as an angle in radians from 0 to 2 pi.
float RS_directionGetHeading(float x, float z)
{
    float angle;
    if (x != 0.0f || z != 0.0f)
        angle = atan2(-x, z);
    else
        angle = atan2(x, -z);
    if (angle < 0.0f)
        angle += 6.28318531f;
    return angle;
}

// How far a transform points up, in radians; below 0: down. Only straight down is 3/2 pi, and not below 0.
float RS_transformGetPitch(const Transform *transform)
{
    float angle;
    float length = RS_sqrt(transform->rotation[2].u.values[0] * transform->rotation[2].u.values[0]
        + transform->rotation[2].u.values[2] * transform->rotation[2].u.values[2]);
    if (length != 0.0f) {
        angle = atan2(transform->rotation[2].u.values[1], length);
        if (RS_floatIsInvalid(angle))
            RS_debugPrint("%f %f %f, %f\n", transform->rotation[2].u.values[0], transform->rotation[2].u.values[1],
                transform->rotation[2].u.values[2], length);
    } else if (transform->rotation[2].u.values[1] >= 0.0f)
        angle = 1.57079633f;
    else
        angle = 4.71238898f;
    return angle;
}

// How far a direction points up, in radians; below 0: down. Only straight down is 3/2 pi, and not below 0.
float RS_directionGetPitch(float x, float y, float z)
{
    float angle;
    float length = RS_sqrt(x * x + z * z);
    if (length != 0.0f) {
        angle = atan2(y, length);
        if (RS_floatIsInvalid(angle))
            RS_debugPrint("%f %f %f, %f\n", x, y, z, length);
    } else if (y >= 0.0f)
        angle = 1.57079633f;
    else
        angle = 4.71238898f;
    return angle;
}

// How far a transform leans to the side, in radians from 0 to 2 pi; 0 if it points straight up or down.
float RS_transformGetRoll(const Transform *transform)
{
    float angle;
    // How long its way forward is as seen from above.
    float length = RS_sqrt(1.0f - transform->rotation[2].u.values[1] * transform->rotation[2].u.values[1]);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        angle = atan2(transform->rotation[0].u.values[1] * scale, transform->rotation[1].u.values[1] * scale);
    } else
        angle = 0.0f;
    angle = -angle;
    if (angle < 0.0f)
        angle += 6.28318531f;
    return angle;
}

// How far it is from one angle to another, the shorter way round, in radians; below 0 if that is downwards.
float RS_angleDifference(float from, float to)
{
    if (from >= to) {
        float difference = from - to;
        if (difference <= 3.14159265f)
            return -difference;
        return 6.28318531f - difference;
    }
    float difference = to - from;
    if (difference <= 3.14159265f)
        return difference;
    return difference - 6.28318531f;
}

// How far it is from one angle to another, the shorter way round, in radians. Below 0 if that is downwards, but only if they are not more than half a turn
// apart: else it is always above 0.
float RS_angleDistance(float from, float to)
{
    if (from >= to) {
        float difference = from - to;
        if (difference <= 3.14159265f)
            return -difference;
        return 6.28318531f - difference;
    }
    float difference = to - from;
    if (difference <= 3.14159265f)
        return difference;
    return 6.28318531f - difference;
}

// Sets a transform upright: it still points where it did, but no longer leans to the side.
void RS_transformSetUpright(Transform *transform)
{
    Vec3 side;
    side.RS_set(transform->rotation[2].u.values[2], 0.0f, -transform->rotation[2].u.values[0]);
    if (side.u.values[0] * side.u.values[0] + side.u.values[2] * side.u.values[2] >= 0.000001f) {
        VecNormalize(&transform->rotation[0], &side);
        RS_vec3Cross(&transform->rotation[1], &transform->rotation[2], &transform->rotation[0]);
    }
}

// How far apart two places are on the map: their height does not matter.
float RS_vec3DistanceFlat(const Vec3 *a, const Vec3 *b)
{
    float x = a->u.values[0] - b->u.values[0];
    float z = a->u.values[2] - b->u.values[2];
    return RS_sqrt(x * x + z * z);
}

// Sets a transform upright and level: it only keeps its heading.
void RS_transformSetLevel(Transform *transform)
{
    transform->rotation[1].u.values[0] = transform->rotation[1].u.values[2] = 0.0f;
    transform->rotation[1].u.values[1] = 1.0f;
    RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
    RS_vec3CrossNormalized(&transform->rotation[2], &transform->rotation[0], &transform->rotation[1]);
    RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
}

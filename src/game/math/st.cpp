#include "ai/homing.h"
#include "math/quaternion.h"
#include "math/transform_axes.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"

// angle: from the axis start towards the axis side, around the axis around.
#define GET_ANGLE_AROUND(around, start, side) \
    { \
        value = direction->RS_dot(around); \
        if (RS_abs(value) < 0.999999f) { \
            Vec3 level; \
            level.RS_setBehind(*direction, around, value); \
            RS_vec3Normalize(&level); \
            value = RS_toDegrees(RS_acos(level.RS_dot(start))); \
            if (level.RS_dot(side) < 0.0f) \
                value = -value; \
            *angle = value; \
            return 1; \
        } \
    }

// Makes the axes of a transform stand at right angles again, with the length 1. Keeps forward, and up as far as it can. Numbers that are nearly 0 become exactly 0.
void RS_transformStraightenClean(Transform *transform)
{
    RS_straightenAxes(transform);
    RS_removeSmallNumbers(transform);
}

// Makes the axes of a transform stand at right angles again, with the length 1. fixed_axis: which one keeps its direction. Numbers that are nearly 0 become exactly 0.
void RS_transformStraightenAroundClean(Transform *transform, int fixed_axis)
{
    RS_straightenAxesExcept(transform, fixed_axis);
    RS_removeSmallNumbers(transform);
}

// Turns a transform around one of its own axes.
void RS_mtxRotateLocalAxisDeg(Transform *transform, int axis, float degrees)
{
    Quaternion turn;

    switch (axis) {
    case 0:
        RS_quatFromAxisDeg(&turn, &transform->rotation[0], degrees);
        RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], &turn);
        RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], &turn);
        RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
        break;
    case 1:
        RS_quatFromAxisDeg(&turn, &transform->rotation[1], degrees);
        RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], &turn);
        RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], &turn);
        RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
        break;
    default:
        RS_quatFromAxisDeg(&turn, &transform->rotation[2], degrees);
        RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], &turn);
        RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], &turn);
        RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
        break;
    }
}

// Turns a transform towards the axes of another one, at most by an angle in radians.
void RS_transformTurnLike(Transform *transform, const Transform *target, float angle)
{
    Matrix34 matrix;
    Quaternion to;
    Quaternion from;

    float x = transform->rotation[0].RS_dot(target->rotation[0]);
    float y = transform->rotation[1].RS_dot(target->rotation[1]);
    float z = transform->rotation[2].RS_dot(target->rotation[2]);
    // The axis that is farthest from where it should be.
    float cosine = y;

    if (!(cosine <= x))
        cosine = x;
    // The smallest of the three cosines.
    float number = z;
    if (!(number <= cosine))
        number = cosine;
    cosine = number;
    number = 1.0f;
    if (cosine < number) { // else it is there already
        Mtx43ToMtxScaled(target, matrix);
        RS_quatFromMtx(&to, matrix);
        Mtx43ToMtxScaled(transform, matrix);
        RS_quatFromMtx(&from, matrix);
        RS_quatSlerp(&from, &from, &to, angle / RS_acos(cosine));
        PSMTXQuat(matrix, &from);
        RS_setAxes(transform, matrix);
        RS_straightenAxes(transform);
    }
}

// Turns a transform the shortest way so that one of its axes points in a direction (of length 1).
void RS_transformAimAxis(Transform *transform, const Vec3 *direction, int axis)
{
    const Vec3 *old;

    switch (axis) {
    case 0:
        old = &transform->rotation[0];
        break;
    case 1:
        old = &transform->rotation[1];
        break;
    default:
        old = &transform->rotation[2];
        break;
    }

    float cosine = old->RS_dot(*direction);
    if (cosine > -0.999999f) {
        if (cosine < 0.999999f) {
            Quaternion turn;
            Vec3 turn_axis;

            RS_vec3Cross(&turn_axis, old, direction);
            RS_SET_TURN_BETWEEN(turn, turn_axis, cosine);
            RS_rotateAxes(transform, &turn);
        }
    } else {
        // It points exactly the other way: turn the other two as well.
        switch (axis) {
        case 0:
            transform->rotation[1].RS_setNegative(transform->rotation[1]);
            transform->rotation[2].RS_setNegative(transform->rotation[2]);
            break;
        case 1:
            transform->rotation[0].RS_setNegative(transform->rotation[0]);
            transform->rotation[2].RS_setNegative(transform->rotation[2]);
            break;
        default:
            transform->rotation[0].RS_setNegative(transform->rotation[0]);
            transform->rotation[1].RS_setNegative(transform->rotation[1]);
            break;
        }
    }

    switch (axis) {
    case 0:
        transform->rotation[0] = *direction;
        break;
    case 1:
        transform->rotation[1] = *direction;
        break;
    default:
        transform->rotation[2] = *direction;
        break;
    }
    RS_transformStraightenAroundClean(transform, axis);
}

// How far a direction is to the side of a transform, in degrees, measured around one of its axes. Returns 0 if that cannot be said.
int RS_transformGetAngleTo(const Transform *transform, float *angle, const Vec3 *direction, int axis)
{
    float value;

    if (direction->u.values[0] * direction->u.values[0] + direction->u.values[1] * direction->u.values[1]
        + direction->u.values[2] * direction->u.values[2] > 0.000001f) {
        switch (axis) {
        case 0:
            GET_ANGLE_AROUND(transform->rotation[2], transform->rotation[0], transform->rotation[1]);
            break;
        case 1:
            GET_ANGLE_AROUND(transform->rotation[0], transform->rotation[1], transform->rotation[2]);
            break;
        case 2:
        default:
            GET_ANGLE_AROUND(transform->rotation[1], transform->rotation[2], transform->rotation[0]);
            break;
        }
    }
    *angle = 0.0f;
    return 0;
}

// Resets a transform: no turn, no place, no speed and the normal size.
void RS_transformReset(Transform *transform)
{
    transform->position.u.values[0] = transform->position.u.values[1] = transform->position.u.values[2] = 0.0f;
    transform->rotation[2].u.values[0] = transform->rotation[2].u.values[1] = 0.0f;
    transform->rotation[2].u.values[2] = 1.0f;
    transform->rotation[1].u.values[0] = transform->rotation[1].u.values[2] = 0.0f;
    transform->rotation[1].u.values[1] = 1.0f;
    transform->rotation[0].u.values[0] = 1.0f;
    transform->rotation[0].u.values[1] = transform->rotation[0].u.values[2] = 0.0f;
    transform->velocity.u.values[0] = transform->velocity.u.values[1] = transform->velocity.u.values[2] = transform->speed = 0.0f;
    transform->scale = 1.0f;
}

// Sets a transform by three angles in degrees and a position, which may be 0: then it stays.
void RS_transformFromAngles(Transform *transform, float x, float y, float z, const Vec3 *position)
{
    Matrix34 matrix;

    RS_mtxFromRotX(matrix, x);
    RS_mtxRotY(matrix, y);
    RS_mtxRotZ(matrix, z);
    RS_SET_AXES(transform, matrix);
    if (position)
        transform->position = *position;
}

// The three angles of a transform in radians: around the x, the y and the z axis.
void RS_transformToAngles(const Transform *transform, Vec3 *angles)
{
    float x = transform->rotation[0].u.values[0];
    float y = transform->rotation[0].u.values[1];
    float length = RS_sqrt(x * x + y * y);

    if (length > 0.000001f) {
        angles->u.values[0] = atan2(transform->rotation[1].u.values[2], transform->rotation[2].u.values[2]);
        angles->u.values[1] = atan2(-transform->rotation[0].u.values[2], length);
        angles->u.values[2] = atan2(transform->rotation[0].u.values[1], transform->rotation[0].u.values[0]);
    } else {
        angles->u.values[0] = atan2(-transform->rotation[2].u.values[1], transform->rotation[1].u.values[1]);
        angles->u.values[1] = atan2(-transform->rotation[0].u.values[2], length);
        angles->u.values[2] = 0.0f;
    }
}

// Moves a transform along its own axes.
void RS_transformMoveLocal(Transform *transform, const Vec3 *offset)
{
    transform->position.u.values[0] += offset->u.values[0] * transform->rotation[0].u.values[0] + offset->u.values[1] * transform->rotation[1].u.values[0]
        + offset->u.values[2] * transform->rotation[2].u.values[0];
    transform->position.u.values[1] += offset->u.values[0] * transform->rotation[0].u.values[1] + offset->u.values[1] * transform->rotation[1].u.values[1]
        + offset->u.values[2] * transform->rotation[2].u.values[1];
    transform->position.u.values[2] += offset->u.values[0] * transform->rotation[0].u.values[2] + offset->u.values[1] * transform->rotation[1].u.values[2]
        + offset->u.values[2] * transform->rotation[2].u.values[2];
}

// Where a point is in the world that is given as a transform sees it. result and vector may be the same.
Vec3 *RS_transformPoint(const Transform *transform, Vec3 *result, const Vec3 *vector)
{
    Vec3 copy;
    if (result == vector) {
        copy = *result;
        vector = &copy;
    }
    result->u.values[0] = transform->position.u.values[0] + vector->u.values[0] * transform->rotation[0].u.values[0]
        + vector->u.values[1] * transform->rotation[1].u.values[0] + vector->u.values[2] * transform->rotation[2].u.values[0];
    result->u.values[1] = transform->position.u.values[1] + vector->u.values[0] * transform->rotation[0].u.values[1]
        + vector->u.values[1] * transform->rotation[1].u.values[1] + vector->u.values[2] * transform->rotation[2].u.values[1];
    result->u.values[2] = transform->position.u.values[2] + vector->u.values[0] * transform->rotation[0].u.values[2]
        + vector->u.values[1] * transform->rotation[1].u.values[2] + vector->u.values[2] * transform->rotation[2].u.values[2];
    return result;
}

// Turns a direction as a transform sees it into the one in the world. result and vector may be the same.
Vec3 *RS_transformDirection(const Transform *transform, Vec3 *result, const Vec3 *vector)
{
    Vec3 copy;
    if (result == vector) {
        copy = *result;
        vector = &copy;
    }
    result->u.values[0] = vector->u.values[0] * transform->rotation[0].u.values[0]
        + vector->u.values[1] * transform->rotation[1].u.values[0] + vector->u.values[2] * transform->rotation[2].u.values[0];
    result->u.values[1] = vector->u.values[0] * transform->rotation[0].u.values[1]
        + vector->u.values[1] * transform->rotation[1].u.values[1] + vector->u.values[2] * transform->rotation[2].u.values[1];
    result->u.values[2] = vector->u.values[0] * transform->rotation[0].u.values[2]
        + vector->u.values[1] * transform->rotation[1].u.values[2] + vector->u.values[2] * transform->rotation[2].u.values[2];
    return result;
}

// Transforms a transform by a matrix. keeps_velocity: its velocity stays as it was.
void RS_transformApplyMtx(Transform *transform, Matrix34 matrix, int keeps_velocity)
{
    Vec3 *rotation = transform->rotation;

    fn_8003EAA0(&transform->position, &rotation[0], &rotation[1], &rotation[2], matrix, &transform->position, &rotation[0], &rotation[1],
        &rotation[2]);
    if (!keeps_velocity)
        fn_8003E8E0(&transform->velocity, matrix, &transform->velocity);
}

// The matrix of a transform: of its three axes, times a scale, and its position.
Matrix34 *RS_mtxFromTransformScaled(const Vec3 axes[4], Matrix34 result, float scale)
{
    result[0][0] = axes[0].u.values[0] * scale;
    result[1][0] = axes[0].u.values[1] * scale;
    result[2][0] = axes[0].u.values[2] * scale;
    result[0][1] = axes[1].u.values[0] * scale;
    result[1][1] = axes[1].u.values[1] * scale;
    result[2][1] = axes[1].u.values[2] * scale;
    result[0][2] = axes[2].u.values[0] * scale;
    result[1][2] = axes[2].u.values[1] * scale;
    result[2][2] = axes[2].u.values[2] * scale;
    result[0][3] = axes[3].u.values[0];
    result[1][3] = axes[3].u.values[1];
    result[2][3] = axes[3].u.values[2];
    return (Matrix34 *)result;
}

// The matrix of a transform whose three axes get another length each.
Matrix34 *RS_mtxFromTransformScaledXyz(const Transform *transform, Matrix34 result, const Vec3 *scale)
{
    result[0][0] = transform->rotation[0].u.values[0] * scale->u.values[0];
    result[1][0] = transform->rotation[0].u.values[1] * scale->u.values[0];
    result[2][0] = transform->rotation[0].u.values[2] * scale->u.values[0];
    result[0][1] = transform->rotation[1].u.values[0] * scale->u.values[1];
    result[1][1] = transform->rotation[1].u.values[1] * scale->u.values[1];
    result[2][1] = transform->rotation[1].u.values[2] * scale->u.values[1];
    result[0][2] = transform->rotation[2].u.values[0] * scale->u.values[2];
    result[1][2] = transform->rotation[2].u.values[1] * scale->u.values[2];
    result[2][2] = transform->rotation[2].u.values[2] * scale->u.values[2];
    result[0][3] = transform->position.u.values[0];
    result[1][3] = transform->position.u.values[1];
    result[2][3] = transform->position.u.values[2];
    return (Matrix34 *)result;
}

// Takes the axes and the position of a transform from a matrix. The length of the third column becomes its speed.
void RS_transformFromMtxWithSpeed(Transform *result, Matrix34 matrix)
{
    Vec3 forward;

    result->rotation[0].u.values[0] = matrix[0][0];
    result->rotation[0].u.values[1] = matrix[1][0];
    result->rotation[0].u.values[2] = matrix[2][0];
    result->scale = 1.0f;
    RS_vec3Normalize(&result->rotation[0]);
    result->rotation[1].u.values[0] = matrix[0][1];
    result->rotation[1].u.values[1] = matrix[1][1];
    result->rotation[1].u.values[2] = matrix[2][1];
    RS_vec3Normalize(&result->rotation[1]);
    forward.u.values[0] = matrix[0][2];
    forward.u.values[1] = matrix[1][2];
    forward.u.values[2] = matrix[2][2];
    result->speed = VecNormalize(&result->rotation[2], &forward);
    result->velocity.RS_setScaled(result->rotation[2], result->speed);
    result->position.u.values[0] = matrix[0][3];
    result->position.u.values[1] = matrix[1][3];
    result->position.u.values[2] = matrix[2][3];
}

// Takes the axes and the position of a transform from a matrix.
void RS_transformFromMtx(Transform *result, Matrix34 matrix)
{
    result->rotation[0].u.values[0] = matrix[0][0];
    result->rotation[0].u.values[1] = matrix[1][0];
    result->rotation[0].u.values[2] = matrix[2][0];
    result->scale = 1.0f;
    RS_vec3Normalize(&result->rotation[0]);
    result->rotation[1].u.values[0] = matrix[0][1];
    result->rotation[1].u.values[1] = matrix[1][1];
    result->rotation[1].u.values[2] = matrix[2][1];
    RS_vec3Normalize(&result->rotation[1]);
    result->rotation[2].u.values[0] = matrix[0][2];
    result->rotation[2].u.values[1] = matrix[1][2];
    result->rotation[2].u.values[2] = matrix[2][2];
    RS_vec3Normalize(&result->rotation[2]);
    result->position.u.values[0] = matrix[0][3];
    result->position.u.values[1] = matrix[1][3];
    result->position.u.values[2] = matrix[2][3];
}

// Takes the axes of a transform from a matrix.
void RS_transformSetAxes(Transform *transform, Matrix34 matrix)
{
    RS_setAxes(transform, matrix);
}

// Makes a transform at a position whose y axis points in a direction.
void RS_transformFromUp(Transform *result, const Vec3 *position, const Vec3 *direction)
{
    result->rotation[1] = *direction;
    result->position = *position;
    result->rotation[0].RS_setPerpendicular(result->rotation[1]);
    RS_vec3Cross(&result->rotation[2], &result->rotation[0], &result->rotation[1]);
    result->scale = 1.0f;
    result->speed = 0.0f;
    result->velocity.RS_clear();
}

// Makes the axes of a transform stand at right angles again, with the length 1. Keeps forward, and up as far as it can.
void RS_transformStraighten(Transform *transform)
{
    RS_straightenAxes(transform);
}

// Makes the axes of a transform stand at right angles again, with the length 1. fixed_axis: which one keeps its direction.
void RS_transformStraightenAround(Transform *transform, int fixed_axis)
{
    RS_straightenAxesExcept(transform, fixed_axis);
}

// Turns a transform by a quaternion.
void RS_transformRotate(Transform *transform, const Quaternion *rotation)
{
    RS_rotateAxes(transform, rotation);
}

// Turns a transform around any axis.
void RS_transformRotateAxisDeg(Transform *transform, const Vec3 *axis, float degrees)
{
    Quaternion turn;

    RS_quatFromAxisDeg(&turn, axis, degrees);
    RS_rotateAxes(transform, &turn);
}

// Turns a transform towards a place, at most by an angle in radians.
void RS_transformTurnTowards(Transform *transform, const Vec3 *place, float angle)
{
    Quaternion rotation;
    Vec3 way;
    Vec3 axis;
    way.RS_setDifference(*place, transform->position);
    if (RS_vec3Normalize(&way) > 0.0f) {
        RS_vec3Cross(&axis, &transform->rotation[2], &way);
        RS_quatFromAxisRad(&rotation, &axis, RS_clamp(RS_acos(transform->rotation[2].RS_dot(way)), 0.0f, angle));
        RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], &rotation);
        RS_vec3RotateByQuat(&transform->rotation[0], &transform->rotation[0], &rotation);
        RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], &rotation);
    }
}

// Turns a transform towards a direction (of length 1), at most by an angle in radians.
void RS_transformTurnToDirection(Transform *transform, const Vec3 *direction, float angle)
{
    Quaternion turn;
    Vec3 axis;

    RS_vec3Cross(&axis, &transform->rotation[2], direction);
    float whole = RS_acos(transform->rotation[2].RS_dot(*direction));
    RS_quatFromAxisRad(&turn, &axis, RS_clamp(whole, 0.0f, angle));
    RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], &turn);
    RS_vec3RotateByQuat(&transform->rotation[0], &transform->rotation[0], &turn);
    RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], &turn);
}

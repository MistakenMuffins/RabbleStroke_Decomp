#ifndef TRANSFORM_AXES_H
#define TRANSFORM_AXES_H

// What the functions that keep the axes of a transform at right angles share.

#include "ai/homing.h"
#include "math_asm.h"

#define REMOVE_SMALL(value) \
    if (RS_abs(value) < 0.0000001f) \
        value = 0.0f;

// Numbers of the axes that are nearly 0 become exactly 0.
inline void RS_removeSmallNumbers(Transform *transform)
{
    REMOVE_SMALL(transform->rotation[2].u.values[0]);
    REMOVE_SMALL(transform->rotation[2].u.values[1]);
    REMOVE_SMALL(transform->rotation[2].u.values[2]);
    REMOVE_SMALL(transform->rotation[1].u.values[0]);
    REMOVE_SMALL(transform->rotation[1].u.values[1]);
    REMOVE_SMALL(transform->rotation[1].u.values[2]);
    REMOVE_SMALL(transform->rotation[0].u.values[0]);
    REMOVE_SMALL(transform->rotation[0].u.values[1]);
    REMOVE_SMALL(transform->rotation[0].u.values[2]);
}

// Makes the axes stand at right angles again, with the length 1. Keeps forward, and up as far as it can.
inline void RS_straightenAxes(Transform *transform)
{
    Vec3 side;

    RS_vec3Normalize(&transform->rotation[2]);
    RS_vec3Cross(&side, &transform->rotation[1], &transform->rotation[2]);
    RS_vec3CrossNormalized(&transform->rotation[1], &transform->rotation[2], &side);
    RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
}

// The same, but any of the axes can be the one that is kept.
inline void RS_straightenAxesExcept(Transform *transform, int fixed_axis)
{
    Vec3 side;

    switch (fixed_axis) {
    case 0:
        RS_vec3Normalize(&transform->rotation[0]);
        RS_vec3Cross(&side, &transform->rotation[0], &transform->rotation[1]);
        RS_vec3CrossNormalized(&transform->rotation[1], &side, &transform->rotation[0]);
        RS_vec3Cross(&transform->rotation[2], &transform->rotation[0], &transform->rotation[1]);
        break;
    case 1:
        RS_vec3Normalize(&transform->rotation[1]);
        RS_vec3Cross(&side, &transform->rotation[1], &transform->rotation[2]);
        RS_vec3CrossNormalized(&transform->rotation[2], &side, &transform->rotation[1]);
        RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
        break;
    default:
        RS_vec3Normalize(&transform->rotation[2]);
        RS_vec3Cross(&side, &transform->rotation[2], &transform->rotation[0]);
        RS_vec3CrossNormalized(&transform->rotation[0], &side, &transform->rotation[2]);
        RS_vec3Cross(&transform->rotation[1], &transform->rotation[2], &transform->rotation[0]);
        break;
    }
}

// Takes the axes from the columns of a matrix.
#define RS_SET_AXES(transform, matrix) \
    { \
        (transform)->rotation[0].u.values[0] = matrix[0][0]; \
        (transform)->rotation[0].u.values[1] = matrix[1][0]; \
        (transform)->rotation[0].u.values[2] = matrix[2][0]; \
        (transform)->rotation[1].u.values[0] = matrix[0][1]; \
        (transform)->rotation[1].u.values[1] = matrix[1][1]; \
        (transform)->rotation[1].u.values[2] = matrix[2][1]; \
        (transform)->rotation[2].u.values[0] = matrix[0][2]; \
        (transform)->rotation[2].u.values[1] = matrix[1][2]; \
        (transform)->rotation[2].u.values[2] = matrix[2][2]; \
    }

inline void RS_setAxes(Transform *transform, Matrix34 matrix)
{
    RS_SET_AXES(transform, matrix);
}

// Turns a transform by a quaternion.
inline void RS_rotateAxes(Transform *transform, const Quaternion *rotation)
{
    RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], rotation);
    RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], rotation);
    RS_vec3Cross(&transform->rotation[0], &transform->rotation[1], &transform->rotation[2]);
}

#endif

#ifndef QUATERNION_H
#define QUATERNION_H

#include "math/vector.h"

extern "C" {

Quaternion *fn_8003E244(Quaternion *result, const Quaternion *a, const Quaternion *b); // a * b
void fn_8003E33C(Quaternion *result, const Quaternion *from, const Quaternion *to, float t); // between the two, always the same speed

}

#define HALF_DEGREE 0.008726646f // from degrees to radians, and half of it

// What several functions with quaternions share.

// Turns a vector: rotation * vector * the opposite of rotation.
inline void RS_setTurned(Vec3 *result, const Vec3 *vector, const Quaternion *rotation)
{
    float w = -(rotation->x * vector->u.values[0] + rotation->y * vector->u.values[1] + rotation->z * vector->u.values[2]);
    float x = rotation->w * vector->u.values[0] + rotation->y * vector->u.values[2] - rotation->z * vector->u.values[1];
    float y = rotation->w * vector->u.values[1] + rotation->z * vector->u.values[0] - rotation->x * vector->u.values[2];
    float z = rotation->w * vector->u.values[2] + rotation->x * vector->u.values[1] - rotation->y * vector->u.values[0];

    result->u.values[0] = rotation->w * x - w * rotation->x + z * rotation->y - y * rotation->z;
    result->u.values[1] = rotation->w * y - w * rotation->y + x * rotation->z - z * rotation->x;
    result->u.values[2] = rotation->w * z - w * rotation->z + y * rotation->x - x * rotation->y;
}

// Turns by an angle around an axis of any length. Without an axis or an angle it does not turn.
inline void RS_setAxisDegrees(Quaternion *result, const Vec3 *axis, float angle)
{
    // The square of the axis's length first, then what its values are multiplied by.
    float factor = axis->u.values[0] * axis->u.values[0] + axis->u.values[1] * axis->u.values[1] + axis->u.values[2] * axis->u.values[2];

    if (angle != 0.0f && factor > 0.0f) {
        factor = fn_8003DD68(&result->w, angle * HALF_DEGREE) / RS_sqrt(factor);

        result->x = axis->u.values[0] * factor;
        result->y = axis->u.values[1] * factor;
        result->z = axis->u.values[2] * factor;
    } else {
        result->x = result->y = result->z = 0.0f;
        result->w = 1.0f;
    }
}

// The same for an axis with length 1.
inline void RS_setUnitAxisDegrees(Quaternion *result, const Vec3 *axis, float angle)
{
    float factor = axis->u.values[0] * axis->u.values[0] + axis->u.values[1] * axis->u.values[1] + axis->u.values[2] * axis->u.values[2];

    if (angle != 0.0f && factor > 0.0f) {
        factor = fn_8003DD68(&result->w, angle * HALF_DEGREE);

        result->x = axis->u.values[0] * factor;
        result->y = axis->u.values[1] * factor;
        result->z = axis->u.values[2] * factor;
    } else {
        result->x = result->y = result->z = 0.0f;
        result->w = 1.0f;
    }
}

// The turn from one direction to another, both of length 1. axis: a Vec3, their cross product. cosine: of the angle, not -1.
#define RS_SET_TURN_BETWEEN(result, axis, cosine) \
    { \
        float root = RS_sqrt((cosine + 1.0f) * 2.0f); \
        float factor = 1.0f / root; \
        (result).w = root * 0.5f; \
        (result).x = axis.u.values[0] * factor; \
        (result).y = axis.u.values[1] * factor; \
        (result).z = axis.u.values[2] * factor; \
    }

// What a quaternion has to be multiplied by to get the length 1.
inline float RS_getNormalFactor(const Quaternion *rotation)
{
    return 1.0f / RS_sqrt(rotation->x * rotation->x + rotation->y * rotation->y + rotation->z * rotation->z + rotation->w * rotation->w);
}

// Makes the length 1.
inline void RS_normalize(Quaternion *rotation)
{
    float factor = RS_getNormalFactor(rotation);
    rotation->x *= factor;
    rotation->y *= factor;
    rotation->z *= factor;
    rotation->w *= factor;
}

// a * b, with the length 1.
inline Quaternion *RS_setProduct(Quaternion *result, const Quaternion *a, const Quaternion *b)
{
    fn_8003E244(result, a, b);
    float factor = RS_getNormalFactor(result);
    result->w *= factor;
    result->x *= factor;
    result->y *= factor;
    result->z *= factor;
    return result;
}

#endif

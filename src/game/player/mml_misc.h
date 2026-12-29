#ifndef MML_MISC_H
#define MML_MISC_H

// Mathematics for the players: sticks, angles, and finding something to aim at.

#include "math/angle.h"
#include "camera/camera.h"
#include "animation/curve.h"
#include "math_asm.h"
#include "objects/object_search.h"
#include "physics/physics.h"

// How a value goes from the low end of its range to the high end, for RS_responseCurve.
enum {
    RESPONSE_LINEAR = 0,
    RESPONSE_SQUARE = 1,
    RESPONSE_SINE = 2, // times a sine from 0 to 1
    RESPONSE_SMOOTH = 3,
    RESPONSE_SQUARE_IN_OUT = 4, // slow at both ends
    RESPONSE_ROOT = 5,
    RESPONSE_SQUARE_IN_OUT_2 = 6, // the same as 4
    RESPONSE_SINE_OUT = 7, // slow at the end only
    RESPONSE_FIRST_FIFTH = 8 // nearly all in the first fifth
};

// The square of a number, but below 0 if the number is. Cosines are compared in this form.
inline float RS_signedSquare(float value)
{
    value = value < 0.0f ? -(value * value) : value * value;
    return value;
}

// The same for the product of a number with the square roots of two others.
inline float RS_signedSquare(float value, float squared_a, float squared_b)
{
    float square = value * value;
    value = (value < 0.0f ? square * -squared_a : square * squared_a) * squared_b;
    return value;
}

extern "C" {

extern float stick_octagon_corner; // of the octagon that is wanted: where its corner on the diagonal is
extern float stick_octagon_exponent;
void RS_stickCircleToSquare(float *x, float *y); // makes the two axes of a stick reach 1 in the corners too
float RS_transformFindTurnBetween(const Transform *from, const Transform *to, Vec3 *axis); // the one turn that makes a rotation of another; returns the angle in degrees
void RS_rotationBlendTurnTowards(RotationBlend *blend, Transform *from, const Transform *to, Transform *result, float max_angle); // turns by so many degrees at most
void RS_transformGetAnglesToPlace(const Transform *place, const Transform *from, Vec3 *angles); // where a place is, seen from another one; in degrees
void RS_transformGetAnglesToDirection(const Vec3 *direction, const Transform *from, Vec3 *angles); // the same for a direction
// Whether an object is in a cone; distance gets how far away it is, or -1.
int RS_objectIsInAimCone(int handle, const Vec3 *start, const Vec3 *direction, float min_squared, float length_squared, const Vec3 *line, float max_cosine,
    float *distance, float min_cosine, int is_flat);
// The same, but in the plane through start with this normal, instead of from above.
int RS_objectIsInAimConeOnPlane(int handle, const Vec3 *start, const Vec3 *direction, float min_squared, float length_squared, const Vec3 *line, float max_cosine,
    float *distance, float min_cosine, const Vec3 *plane_normal);
int RS_objectIsAimClear(const Vec3 *start, const Vec3 *line, int player_handle, int handle); // whether nothing is in the way to an object
int RS_objectFindNearestInConeOnPlane(int player_handle, int unk_r4, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle, const int *types,
    const Vec3 *plane_normal); // like RS_objectFindNearestInCone, but in a plane
int RS_objectGetAimPoint(int handle, const Vec3 *start, const Vec3 *line, Vec3 *result); // where to aim at an object; returns the number of the point, or 0

}

// The same angle from -180 to 180.
inline float RS_wrapDegrees(float angle)
{
    float result = RS_remainder(RS_abs(angle) + 180.0f, 360.0f);

    if (angle < 0.0f)
        result = -result;
    if (result < 0.0f)
        result += 180.0f;
    else
        result -= 180.0f;
    return result;
}

// The place to aim at on an object: one of its points for that, else the middle of the sphere around its model, else its position. Stays start if the
// object is gone. Returns the number of the point. BUG: RS_chooseAimPoint gives -1 for "none", and 0 is a good point; here 0 counts as none. The next
// function catches the -1.
inline int RS_findAimPoint(int handle, const Vec3 *start, const Vec3 *line, Vec3 *result)
{
    int point = 0;
    R3Object *object = RS_handleToObject(handle);

    *result = *start;
    if (object) {
        *result = object->transform.position;
        point = object->RS_chooseAimPoint(start, line);
        if (!point || !object->RS_getAimPoint(point, result)) {
            if (object->RS_getSphere())
                *result = object->RS_getSphere()->center;
            else
                *result = object->transform.position;
        }
    }
    return point;
}

// The turn from one rotation to another for a blend. axis: gets the axis; returns the angle. Once it has begun to turn around one side, it keeps to
// that side, also if the other way gets shorter.
inline float RS_getBlendTurn(RotationBlend *blend, const Transform *from, const Transform *to, Vec3 *axis)
{
    float angle = RS_transformFindTurnBetween(from, to, axis);

    if (RS_isNearZero(angle))
        return 0.0f;
    if (blend->is_new) {
        blend->is_new = 0;
        blend->is_long_way = 0;
    } else if (angle > 90.0f && axis->RS_dot(blend->axis) < 0.0f) {
        blend->is_long_way = 1;
    }
    blend->axis = *axis;
    if (blend->is_long_way) {
        angle = 360.0f - angle;
        axis->RS_setNegative(*axis);
    }
    return angle;
}

inline void RS_copyRotation(Transform *result, const Transform *from)
{
    result->rotation[2] = from->rotation[2];
    result->rotation[0] = from->rotation[0];
    result->rotation[1] = from->rotation[1];
}

inline float RS_length(const Vec3 &vector)
{
    if (RS_isNear(vector, zero_vector))
        return 0.0f;
    return RS_vec3Length(&vector);
}

#endif

#ifndef VECTOR_H
#define VECTOR_H

#include "common.h"
#include "animation/curve_type.h"

// Two floats in one register.
typedef float Pair __attribute__((mode(PS), aligned(4)));

union Vec2 {
    Pair pair;
    float values[2];

    void RS_set(float x, float y)
    {
        values[0] = x;
        values[1] = y;
    }
};

struct Vec2AndFloat {
    Vec2 xy;
    float z;
};

struct Vec3 {
    union {
        Vec2AndFloat parts;
        float values[3];
    } u;

    void RS_set(float x, float y, float z)
    {
        u.parts.xy.pair = __builtin_ps_merge00(x, y);
        u.parts.z = z;
    }

    // The same with a result, for using it at once.
    Vec3 &RS_assign(float x, float y, float z)
    {
        u.parts.xy.pair = __builtin_ps_merge00(x, y);
        u.parts.z = z;
        return *this;
    }

    // as RS_set, but it writes z first
    void RS_setZFirst(float x, float y, float z)
    {
        u.parts.z = z;
        u.parts.xy.pair = __builtin_ps_merge00(x, y);
    }

    void RS_clear()
    {
        u.values[0] = u.values[1] = u.values[2] = 0.0f;
    }

    void RS_setAll(float value)
    {
        u.values[0] = u.values[1] = u.values[2] = value;
    }

    // Becomes start + direction * scale.
    void RS_setAlong(const Vec3 &start, const Vec3 &direction, float scale)
    {
        u.parts.xy.pair = __builtin_ps_madds0(direction.u.parts.xy.pair, scale, start.u.parts.xy.pair);
        u.parts.z = direction.u.parts.z * scale + start.u.parts.z;
    }

    void RS_setAlongBy(const Vec3 &start, const Vec3 &direction, const float scale)
    {
        u.parts.xy.pair = __builtin_ps_madds0(direction.u.parts.xy.pair, scale, start.u.parts.xy.pair);
        u.parts.z = direction.u.parts.z * scale + start.u.parts.z;
    }

    // Becomes start - direction * scale.
    void RS_setBehind(const Vec3 &start, const Vec3 &direction, float scale)
    {
        u.parts.xy.pair = __builtin_ps_nmsub(direction.u.parts.xy.pair, __builtin_ps_merge00(scale, scale), start.u.parts.xy.pair);
        u.parts.z = -(direction.u.parts.z * scale - start.u.parts.z);
    }

    void RS_addScaled(const Vec3 &other, float scale)
    {
        u.parts.xy.pair = __builtin_ps_madds0(other.u.parts.xy.pair, scale, u.parts.xy.pair);
        u.parts.z += other.u.parts.z * scale;
    }

    // Becomes other * scale.
    Vec3 &RS_setScaled(const Vec3 &other, float scale)
    {
        u.parts.xy.pair = __builtin_ps_muls0(other.u.parts.xy.pair, scale);
        u.parts.z = other.u.parts.z * scale;
        return *this;
    }

    // Becomes a * b + c, each axis for itself.
    void RS_setProductSum(const Vec3 &a, const Vec3 &b, const Vec3 &c)
    {
        u.parts.xy.pair = __builtin_ps_madd(a.u.parts.xy.pair, b.u.parts.xy.pair, c.u.parts.xy.pair);
        u.parts.z = a.u.parts.z * b.u.parts.z + c.u.parts.z;
    }

    // Each number of a times the one of b.
    void RS_setProduct(const Vec3 &a, const Vec3 &b)
    {
        u.parts.xy.pair = a.u.parts.xy.pair * b.u.parts.xy.pair;
        u.parts.z = a.u.parts.z * b.u.parts.z;
    }

    // Each part times the same part of other.
    void RS_multiply(const Vec3 &other)
    {
        u.parts.xy.pair = u.parts.xy.pair * other.u.parts.xy.pair;
        u.parts.z *= other.u.parts.z;
    }

    // Becomes the opposite of other.
    void RS_setNegative(const Vec3 &other)
    {
        u.parts.xy.pair = -other.u.parts.xy.pair;
        u.parts.z = -other.u.parts.z;
    }

    void RS_scale(float scale)
    {
        u.parts.xy.pair = __builtin_ps_muls0(u.parts.xy.pair, scale);
        u.parts.z *= scale;
    }

    // Multiplies it by a number, like RS_scale.
    void RS_scaleBy(const float scale)
    {
        u.parts.xy.pair = __builtin_ps_muls0(u.parts.xy.pair, scale);
        u.parts.z *= scale;
    }

    void RS_setScaledBy(const Vec3 &other, const float scale)
    {
        u.parts.xy.pair = __builtin_ps_muls0(other.u.parts.xy.pair, scale);
        u.parts.z = other.u.parts.z * scale;
    }

    void RS_addScaledBy(const Vec3 &other, const float scale)
    {
        u.parts.xy.pair = __builtin_ps_madds0(other.u.parts.xy.pair, scale, u.parts.xy.pair);
        u.parts.z += other.u.parts.z * scale;
    }

    void RS_add(const Vec3 &other)
    {
        u.parts.xy.pair = u.parts.xy.pair + other.u.parts.xy.pair;
        u.parts.z += other.u.parts.z;
    }

    void RS_subtract(const Vec3 &other)
    {
        u.parts.xy.pair = u.parts.xy.pair - other.u.parts.xy.pair;
        u.parts.z -= other.u.parts.z;
    }

    void RS_subtractScaled(const Vec3 &other, float scale)
    {
        u.parts.xy.pair = __builtin_ps_nmsub(other.u.parts.xy.pair, __builtin_ps_merge00(scale, scale), u.parts.xy.pair);
        u.parts.z -= other.u.parts.z * scale;
    }

    // Becomes a + b.
    void RS_setSum(const Vec3 &a, const Vec3 &b)
    {
        u.parts.xy.pair = a.u.parts.xy.pair + b.u.parts.xy.pair;
        u.parts.z = a.u.parts.z + b.u.parts.z;
    }

    // Becomes a - b.
    Vec3 &RS_setDifference(const Vec3 &a, const Vec3 &b)
    {
        u.parts.xy.pair = a.u.parts.xy.pair - b.u.parts.xy.pair;
        u.parts.z = a.u.parts.z - b.u.parts.z;
        return *this;
    }

    // Becomes (a - b) * scale.
    void RS_setScaledDifference(const Vec3 &a, const Vec3 &b, float scale)
    {
        u.parts.xy.pair = __builtin_ps_muls0(a.u.parts.xy.pair - b.u.parts.xy.pair, scale);
        u.parts.z = (a.u.parts.z - b.u.parts.z) * scale;
    }

    // Becomes (a + b) * scale.
    void RS_setScaledSum(const Vec3 &a, const Vec3 &b, float scale)
    {
        u.parts.xy.pair = __builtin_ps_muls0(a.u.parts.xy.pair + b.u.parts.xy.pair, scale);
        u.parts.z = (a.u.parts.z + b.u.parts.z) * scale;
    }

    // Becomes some direction at right angles to other.
    Vec3 &RS_setPerpendicular(const Vec3 &other) NAMED(Vec3__RS_setPerpendicular);

    inline void RS_setLerp(const Vec3 &from, const Vec3 &to, float t); // between the two: in math_asm.h

    float RS_dot(const Vec3 &other) const
    {
        Pair products = u.parts.xy.pair * other.u.parts.xy.pair;
        products = __builtin_ps_sum0(products, products, products);
        return u.parts.z * other.u.parts.z + products;
    }

    // the square of its length
    float RS_lengthSquared() const
    {
        Pair products = u.parts.xy.pair * u.parts.xy.pair;
        products = __builtin_ps_sum0(products, products, products);
        return u.parts.z * u.parts.z + products;
    }
};

// Makes a box larger until a place is in it, too.
inline void RS_growBox(Vec3 &maximum, Vec3 &minimum, const Vec3 &place)
{
    if (place.u.values[0] > maximum.u.values[0])
        maximum.u.values[0] = place.u.values[0];
    if (place.u.values[1] > maximum.u.values[1])
        maximum.u.values[1] = place.u.values[1];
    if (place.u.values[2] > maximum.u.values[2])
        maximum.u.values[2] = place.u.values[2];
    if (place.u.values[0] < minimum.u.values[0])
        minimum.u.values[0] = place.u.values[0];
    if (place.u.values[1] < minimum.u.values[1])
        minimum.u.values[1] = place.u.values[1];
    if (place.u.values[2] < minimum.u.values[2])
        minimum.u.values[2] = place.u.values[2];
}

// The square of how far apart they are.
inline float RS_distanceSquared(const Vec3 &a, const Vec3 &b)
{
    Vec3 difference;
    return difference.RS_setDifference(a, b).RS_lengthSquared();
}

// What is left of a vector without its part along the axis (of length 1). RS_vec3RemoveAxis does the same.
inline void RS_removeAxis(Vec3 &result, const Vec3 &vector, const Vec3 &axis)
{
    result.RS_setScaled(axis, axis.RS_dot(vector));
    result.RS_setDifference(vector, result);
}

// Starting value of a static vector.
#define VEC3(x, y, z) {{{{*(Pair *)(float[2]){x, y}}, z}}}

typedef float Matrix34[3][4];

// A matrix that can be copied with =.
struct MatrixValue {
    Matrix34 matrix;
};

// Where a light comes from, in degrees.
struct LightAngles {
    float x;
    float y;
};

struct Sphere {
    Vec3 center;
    float radius;

    Vec3 &RS_getCenter() { return center; }
    float RS_getRadius() const { return radius; }
    void RS_setRadius(float new_radius) { radius = new_radius; }
};

extern "C" int RS_pointInSphere(const Vec3 *place, const Sphere *sphere); // whether a place is in a sphere

inline void RS_setPosition(Matrix34 matrix, const Vec3 &position)
{
    matrix[0][3] = position.u.values[0];
    matrix[1][3] = position.u.values[1];
    matrix[2][3] = position.u.values[2];
}

// The same, but goes from row to row. RS_setPosition reaches all three through it there.
inline void RS_setPositionByRows(Matrix34 matrix, const Vec3 &position)
{
    matrix[0][3] = position.u.values[0];
    matrix++;
    matrix[0][3] = position.u.values[1];
    matrix++;
    matrix[0][3] = position.u.values[2];
}

// The same with a pointer for each row.
inline void RS_setLastColumn(float *x_row, float *y_row, float *z_row, const Vec3 &position)
{
    x_row[3] = position.u.values[0];
    y_row[3] = position.u.values[1];
    z_row[3] = position.u.values[2];
}

inline void RS_setColumn(Matrix34 matrix, int column, const Vec3 &vector)
{
    matrix[0][column] = vector.u.values[0];
    matrix[1][column] = vector.u.values[1];
    matrix[2][column] = vector.u.values[2];
}

inline void RS_setColumn(MatrixValue &matrix, int column, const Vec3 &vector)
{
    matrix.matrix[0][column] = vector.u.values[0];
    matrix.matrix[1][column] = vector.u.values[1];
    matrix.matrix[2][column] = vector.u.values[2];
}

struct Transform {
    Vec3 rotation[3];
    Vec3 position;
    Vec3 velocity;
    float speed;
    float scale; // 1 is the normal size

    void RS_getWayTo(Vec3 &result, const Vec3 &place) const
    {
        result.u.parts.xy.pair = place.u.parts.xy.pair - position.u.parts.xy.pair;
        result.u.parts.z = place.u.parts.z - position.u.parts.z;
    }

    void RS_setVelocity(const Vec3 &direction, float new_speed)
    {
        velocity.u.parts.xy.pair = __builtin_ps_muls0(direction.u.parts.xy.pair, new_speed);
        velocity.u.parts.z = direction.u.parts.z * new_speed;
        speed = new_speed;
    }
};

// How a rotation goes over into another one, for RS_rotationBlendTurnPart (in camera.h).
struct RotationBlend {
    int is_new; // nothing has been turned yet: the axis is only taken over
    Vec3 axis; // the one it turns around
    int is_long_way; // it turns more than half around, because the axis has changed sides

    void RS_reset(); // in camera.h
};

// From a count of units to a distance.
inline float RS_units(float count)
{
    float scale = 7.3125f;
    return count * scale;
}

inline float RS_quarterUnits(float count)
{
    float scale = 7.3125f;
    float ratio = 0.25f;
    return count * scale * ratio;
}

// From radians.
inline float RS_toDegrees(float angle) { return angle * 57.29578f; }

// The larger of two numbers.
inline float RS_larger(float a, float b)
{
    return a < b ? b : a;
}

// From km/h.
inline float RS_metresPerSecond(float speed)
{
    return speed * 1000.0f / 60.0f / 60.0f;
}

extern "C" float RS_acos(float cosine); // acosf
extern "C" float fn_8003D55C(float sine); // asinf
extern "C" double atan2(double y, double x);
extern "C" double exp(double x);
extern "C" float sinf(float angle);
extern "C" void fn_8003D6A4(Vec3 *angles); // puts the sines of the three angles in their place
extern "C" float powf(float base, float exponent);
extern "C" float logf(float value); // the logarithm to the base e
extern "C" float expf(float value);
extern "C" float RS_sin(float angle); // sinf
extern "C" float RS_cos(float angle); // cosf
extern "C" float tanf(float angle);
extern "C" float atanf(float tangent);
// Of two angles in degrees; results can be the same variable.
extern "C" void RS_slopeLimitFromAngles(float *first_cosine, float *second_sine, float *second_cosine, float first, float second);
extern "C" float fn_8003E108(float angle); // the sine too, but quicker and less exact
extern "C" float RS_sinCos(float *cosine, float angle); // returns the sine
extern "C" float fn_8003DD68(float *cosine, float angle); // the same, but more exact
extern "C" float fn_8003E1B4(float angle); // the cosine; angle in radians
extern "C" float RS_remainder(float value, float divisor); // the remainder
extern "C" float RS_sqrt(float value); // the square root
extern "C" void RS_transformFromUp(Transform *result, const Vec3 *position, const Vec3 *direction); // a place that looks in a direction
extern "C" float RS_vec3Normalize(Vec3 *vector); // makes its length 1 and returns what it was
struct Vec4 {
    union {
        struct {
            float x;
            float y;
            float z;
        };
        Vec3 vector; // the three of them
    };
    float w;
};

struct Quaternion {
    union {
        struct {
            float x;
            float y;
            float z;
        };
        Vec3 vector; // the three of them
    };
    float w;

    float RS_dot(const Quaternion &other) const { return vector.RS_dot(other.vector) + w * other.w; } // the cosine of half the angle between them.
};

extern "C" void RS_mtx44MultVec3(Vec4 *result, const float matrix[4][4], const Vec3 *vector); // matrix * (vector, 1)
extern "C" void RS_mtx44MultVec4(Vec4 *result, const float matrix[4][4], const Vec4 *vector); // matrix * vector
extern "C" int RS_mtx44Inverse(float result[4][4], const float matrix[4][4]); // the inverse of a matrix; returns 0 if it has none
// Makes a projection without perspective.
extern "C" void RS_mtx44Ortho(float result[4][4], float top, float bottom, float left, float right, float near, float far);
// Makes a projection with perspective from the tangent of half the angle from top to bottom.
extern "C" void RS_mtx44Perspective(float result[4][4], float tangent, float aspect, float near, float far);
extern "C" Vec3 *RS_vec3Cross(Vec3 *result, const Vec3 *a, const Vec3 *b); // cross product a x b; returns result
// Makes a matrix from three axes, times scale, and a position.
extern "C" Matrix34 *RS_mtxFromAxesScaled(Matrix34 result, const Vec3 *x, const Vec3 *y, const Vec3 *z, const Vec3 *position, float scale);
extern "C" Quaternion *RS_quatSlerp(Quaternion *result, const Quaternion *from, const Quaternion *to, float t); // a quaternion between two others; returns result
extern "C" Quaternion *RS_quatTurnBetweenHalfVector(Quaternion *result, const Vec3 *from, const Vec3 *to); // the shortest turn from one direction to another; returns result
extern "C" int PSMTXQuat(Matrix34 result, const Quaternion *quaternion);
extern "C" void RS_transformToAngles(const Transform *transform, Vec3 *angles); // the angles around x, y and z that turn something like it, in radians
// Makes its axes perpendicular to each other again, each with a length of 1. axis: the one that keeps its direction, 0 to 2.
extern "C" void RS_transformStraightenAroundClean(Transform *transform, int axis);
extern "C" void RS_transformFromMtxWithSpeed(Transform *result, Matrix34 matrix); // takes its axes and its position from a matrix; like RS_transformFromMtx
extern "C" float RS_spheresGetOverlap(const Vec3 *a, const Vec3 *b, float radius_a, float radius_b); // how much two spheres overlap: from 0, apart, to 1, the smaller one is inside the other
extern "C" Vec3 *RS_vec3Lerp(Vec3 *result, const Vec3 *a, const Vec3 *b, float t); // t = 1 gives a, t = 0 gives b
extern "C" float fn_8003EEF8(Vec3 *vector); // makes its length 1
extern "C" float RS_vec3Length(const Vec3 *vector); // its length
inline float RS_getDistance(const Vec3 *a, const Vec3 *b)
{
    Vec3 way;
    way.RS_setDifference(*a, *b);
    return RS_vec3Length(&way);
}

extern "C" float RS_vec3Distance(const Vec3 *a, const Vec3 *b); // how far apart they are
// How far a place is from the line between two others. along: gets where on the line the nearest point is, from 0 to 1.
extern "C" float RS_vec3DistanceToSegment(const Vec3 *place, const Vec3 *from, const Vec3 *to, float *along);
extern "C" float RS_vec3DistanceFlat(const Vec3 *a, const Vec3 *b); // the same without the height
extern "C" float VecNormalize(Vec3 *result, const Vec3 *vector); // makes its length 1 in result and returns what it was
extern "C" void fn_8003E934(Vec3 *result, Matrix34 matrix, const Vec3 *vector); // like fn_8003E8E0 with rows and columns swapped: right for normals
extern "C" void fn_8003EF24(Vec3 *result, const Vec3 *vector); // the same, less exact; returns nothing
extern "C" Matrix34 *RS_mtxInverse(Matrix34 result, Matrix34 matrix); // the inverse of a matrix, returns result; result may be the same one
extern "C" Vec3 *RS_vec3Perpendicular(Vec3 *result, const Vec3 *vector); // some direction at right angles to vector; returns result
extern "C" void RS_mtxLightPerspective(Matrix34 result, float slope, float aspect, float scale_s, float scale_t, float middle_s, float middle_t); // from the camera's space to a texture
// The same for a camera or a light that sees the area between these four on its near plane. Without perspective: RS_mtxLightOrtho.
extern "C" void RS_mtxLightFrustum(Matrix34 result, float top, float bottom, float left, float right, float near, float scale_s, float scale_t,
    float middle_s, float middle_t);
extern "C" Matrix34 *RS_mtxInverseNoScale(Matrix34 result, Matrix34 matrix); // the inverse of a matrix that has no scale
extern "C" void RS_shineMakeTextureMatrix(Matrix34 result, const Vec3 *direction, float size); // the texture matrix for a bright spot, see there
extern "C" void RS_sphereMapMakeMatrix(Matrix34 result, int at_corner, float size); // the same for the round pictures of the light
extern "C" Vec3 *RS_randDirection(Vec3 *result); // a random direction
extern "C" Matrix34 *RS_mtxFromScaleXyz(Matrix34 result, const Vec3 *scale); // makes a matrix that only changes the size, and returns it
extern "C" Matrix34 *RS_mtxMultUnscaleFirst(Matrix34 result, Matrix34 a, Matrix34 b); // multiplies them without their positions, and takes the scale of a out
extern "C" void RS_transformStraightenClean(Transform *transform); // makes its axes stand at right angles again; keeps forward, and up as far as it can
extern "C" void RS_transformFromAngles(Transform *transform, float x, float y, float z, const Vec3 *position); // sets it by three angles in degrees, around x, y and z; position may be 0
extern "C" void RS_transformApplyMtx(Transform *transform, Matrix34 matrix, int keeps_velocity); // moves and turns it by a matrix; its velocity too if keeps_velocity is not set
extern "C" void RS_vec3GetPitchAndHeading(const Vec3 *direction, float *pitch, float *heading); // which way a direction points, in degrees: up (below 0: down) and to the side
extern "C" void RS_mtxLightOrtho(Matrix34 result, float top, float bottom, float left, float right, float scale_s, float scale_t, float offset_s,
                            float offset_t);
extern "C" float RS_sphereFromPoints(Vec3 *center, const Vec3 *points, int point_count); // the ball around some points: finds its center, returns its radius
extern "C" int PSMTXConcat(Matrix34 result, Matrix34 a, Matrix34 b);
// Makes a matrix that looks from one place at another, or away from it.
extern "C" Matrix34 *RS_mtxFromPosition(Matrix34 result, const Vec3 *place); // only moves things there
extern "C" void RS_mtxLookAt(Matrix34 result, const Vec3 *from, const Vec3 *up, const Vec3 *to, int looks_away);
extern "C" Matrix34 *RS_mtxFromTranslation(Matrix34 result, float x, float y, float z); // makes a matrix that moves
extern "C" Vec3 *RS_vec3CrossNormalized(Vec3 *result, const Vec3 *a, const Vec3 *b); // the cross product a x b with the length 1; returns result
extern "C" Vec3 *RS_vec3ProjectOnPlane(Vec3 *result, const Vec3 *place, const Vec3 *normal, const Vec3 *point); // the nearest place on a plane, given by its normal and a point of it; returns result
extern "C" Vec3 *RS_vec3RemoveAxis(Vec3 *result, const Vec3 *vector, const Vec3 *axis); // without the part along the axis (of length 1); returns result
// The direction at right angles to both, with length 1.
inline Vec3 *RS_setNormal(Vec3 *result, const Vec3 *a, const Vec3 *b)
{
    Vec3 cross;
    cross.u.values[0] = a->u.values[1] * b->u.values[2] - a->u.values[2] * b->u.values[1];
    cross.u.values[1] = a->u.values[2] * b->u.values[0] - a->u.values[0] * b->u.values[2];
    cross.u.values[2] = a->u.values[0] * b->u.values[1] - a->u.values[1] * b->u.values[0];
    VecNormalize(result, &cross);
    return result;
}

extern "C" Matrix34 *RS_mtxIdentity(Matrix34 result); // the identity; returns result
extern "C" Vec3 *RS_mtxGetColumn(Vec3 *result, int column, Matrix34 matrix); // a column of a matrix; returns result
extern "C" Vec3 *RS_mtxGetPosition(Vec3 *result, Matrix34 matrix); // the position of a matrix; returns result
// Makes a matrix without a position whose rows are these three axes: it turns directions of the world into those along the axes.
extern "C" Matrix34 *RS_mtxFromRows(Matrix34 result, const Vec3 *x, const Vec3 *y, const Vec3 *z);
extern "C" Matrix34 *RS_mtxFromColumns(Matrix34 result, const Vec3 *x, const Vec3 *y, const Vec3 *z, const Vec3 *position); // makes one from its columns
extern "C" Matrix34 *RS_mtxFromAxes(Matrix34 result, const Vec3 *x_axis, const Vec3 *y_axis, const Vec3 *z_axis); // makes a matrix from three axes, and returns it
extern "C" void RS_mtxGetAxes(Matrix34 matrix, Vec3 *x_axis, Vec3 *y_axis, Vec3 *z_axis); // the opposite: takes the three axes from a matrix
extern "C" float RS_vec3AngleBetween(const Vec3 *a, const Vec3 *b); // the angle between two vectors of any length, in radians
extern "C" Vec3 *RS_vec3Reflect(Vec3 *result, const Vec3 *normal, const Vec3 *vector); // lets a vector bounce off a surface
extern "C" int RS_vec3IsParallel(const Vec3 *a, const Vec3 *b); // whether both point the same way, or exactly the opposite
extern "C" void fn_8003EC74(Matrix34 matrix, const Vec3 *scale); // scales its result: multiplies the rows, with the position
extern "C" Matrix34 *fn_8003ED14(Matrix34 matrix, float scale); // the same with one scale for all three rows
extern "C" Matrix34 *RS_mtxFromScale(Matrix34 result, float scale); // the same scale for all three
extern "C" Matrix34 *RS_mtxTranslate(Matrix34 matrix, const Vec3 *distance); // moves its position
extern "C" Matrix34 *RS_mtxFromScaleFactors(Matrix34 result, float x, float y, float z); // makes a matrix that scales, and returns it
extern "C" Matrix34 *fn_8003ED90(Matrix34 matrix, float x, float y, float z); // moves it
extern "C" void RS_mtxScaleAxes(Matrix34 matrix, float x, float y, float z); // the same as fn_8003EC74 with three numbers
extern "C" Matrix34 *RS_mtxNormalizeAxes(Matrix34 result, Matrix34 matrix); // makes its axes 1 long; returns result
extern "C" Matrix34 *RS_mtxMultUnscaleSecond(Matrix34 result, Matrix34 a, Matrix34 b); // a * b without positions and without the scale of b; returns result
// Make a matrix that turns around the x, y or z axis, and return it.
extern "C" Matrix34 *RS_mtxFromRotX(Matrix34 result, float degrees);
extern "C" Matrix34 *RS_mtxFromRotY(Matrix34 result, float degrees);
extern "C" Matrix34 *RS_mtxFromRotZ(Matrix34 result, float degrees);
extern "C" Matrix34 *RS_mtxFromRotXRad(Matrix34 result, float angle); // RS_mtxFromRotX in radians
extern "C" Matrix34 *RS_mtxFromRotYRad(Matrix34 result, float angle); // RS_mtxFromRotY in radians
// Turn a matrix around the world's x, y or z axis: rotation * matrix. They return what PSMTXConcat does.
extern "C" int RS_mtxRotX(Matrix34 matrix, float degrees);
extern "C" int RS_mtxRotY(Matrix34 matrix, float degrees);
extern "C" int RS_mtxRotZ(Matrix34 matrix, float degrees);
extern "C" int RS_mtxRotYRad(Matrix34 matrix, float angle); // RS_mtxRotY in radians
extern "C" int RS_mtxRotZRad(Matrix34 matrix, float angle); // RS_mtxRotZ in radians
// The same around the matrix's own axes: matrix * rotation.
extern "C" int RS_mtxRotLocalX(Matrix34 matrix, float degrees);
extern "C" int RS_mtxRotLocalY(Matrix34 matrix, float degrees);
extern "C" int RS_mtxRotLocalZ(Matrix34 matrix, float degrees);
extern "C" void PSMTXMultVec(Vec3 *result, Matrix34 matrix, const Vec3 *vector);
extern "C" void fn_8003E7F4(Vec3 *results, Matrix34 matrix, const Vec3 *vectors, int count); // the same for several
extern "C" void fn_8003E8E0(Vec3 *result, Matrix34 matrix, const Vec3 *vector); // the same without the matrix's position
extern "C" void fn_8003E710(Vec3 *result, Matrix34 a, Matrix34 b, const Vec3 *vector); // a * (b * vector)
// A place as with PSMTXMultVec and two directions as with fn_8003E8E0 in one go.
extern "C" void fn_8003E9F8(Vec3 *place, Vec3 *direction, Vec3 *direction_2, Matrix34 matrix, const Vec3 *from_place, const Vec3 *from_direction,
    const Vec3 *from_direction_2);
// A place as with PSMTXMultVec and a direction as with fn_8003E8E0 in one go.
extern "C" void fn_8003E978(Vec3 *place, Vec3 *direction, Matrix34 matrix, const Vec3 *from_place, const Vec3 *from_direction);
// A place as with PSMTXMultVec and three directions as with fn_8003E8E0 in one go.
extern "C" void fn_8003EAA0(Vec3 *place, Vec3 *direction, Vec3 *direction_2, Vec3 *direction_3, Matrix34 matrix, const Vec3 *from_place,
    const Vec3 *from_direction, const Vec3 *from_direction_2, const Vec3 *from_direction_3);
extern "C" const Vec3 zero_vector; // (0, 0, 0)
extern "C" void RS_transformAimAxis(Transform *transform, const Vec3 *direction, int axis); // turns one of its axes to a direction
extern "C" void RS_mtxRotateLocalAxisDeg(Transform *transform, int axis, float degrees); // turns it around one of its own axes
extern "C" void RS_transformRotateAxisDeg(Transform *transform, const Vec3 *axis, float degrees); // turns it around any axis
extern "C" Vec3 *RS_transformPoint(const Transform *transform, Vec3 *result, const Vec3 *vector); // from the transform's own axes to those of the world
extern "C" Vec3 *RS_transformDirection(const Transform *transform, Vec3 *result, const Vec3 *vector); // the same without the transform's position
// How far a direction is to the side of the transform, in degrees, measured around one of its axes (2: from the one that it points along). Returns 0
// if that cannot be said.
extern "C" int RS_transformGetAngleTo(const Transform *transform, float *angle, const Vec3 *direction, int axis);
extern "C" void RS_mtxGetPitchAndRoll(Matrix34 matrix, Vec3 *angles); // how it is turned, as three angles in degrees
extern "C" void RS_transformSetAxes(Transform *transform, Matrix34 matrix); // takes its axes from a matrix
extern "C" void RS_transformMoveLocal(Transform *transform, const Vec3 *offset); // moves it, along its own axes
extern "C" void RS_transformReset(Transform *transform); // resets it
extern "C" void RS_transformTurnLike(Transform *transform, const Transform *target, float angle); // turns it like target, at most by this angle (radians)

// Moves it along its own axes. It works out all three distances first.
#define RS_MOVE_ALONG_AXES(transform, offset) \
    { \
        float move_x = (offset).u.values[0] * (transform).rotation[0].u.values[0] + (offset).u.values[1] * (transform).rotation[1].u.values[0] \
            + (offset).u.values[2] * (transform).rotation[2].u.values[0]; \
        float move_y = (offset).u.values[0] * (transform).rotation[0].u.values[1] + (offset).u.values[1] * (transform).rotation[1].u.values[1] \
            + (offset).u.values[2] * (transform).rotation[2].u.values[1]; \
        float move_z = (offset).u.values[0] * (transform).rotation[0].u.values[2] + (offset).u.values[1] * (transform).rotation[1].u.values[2] \
            + (offset).u.values[2] * (transform).rotation[2].u.values[2]; \
\
        (transform).position.u.values[0] += move_x; \
        (transform).position.u.values[1] += move_y; \
        (transform).position.u.values[2] += move_z; \
    }

extern "C" void RS_transformStraighten(Transform *transform); // makes its axes stand at right angles again
extern "C" void RS_transformStraightenAround(Transform *transform, int fixed_axis); // the same, but one of them stays as it is
extern "C" void RS_transformTurnToDirection(Transform *transform, const Vec3 *direction, float angle); // turns it towards a direction, at most by this angle (radians)
extern "C" void RS_transformTurnTowards(Transform *transform, const Vec3 *place, float angle); // turns it towards a place, at most by this angle (radians)
// Its angles, in radians from 0 to 2 pi (the pitch from -pi / 2 to pi / 2).
extern "C" void RS_transformGetAngles(const Transform *transform, float *roll, float *pitch, float *heading);
extern "C" float RS_directionGetHeading(float x, float z); // which way a direction points from above, as an angle from 0 to 2 pi
extern "C" float RS_transformGetHeading(const Transform *transform); // the same for the way that it points
extern "C" float RS_transformGetRoll(const Transform *transform); // how far it leans to the side, in radians from 0 to 2 pi
// Where a shot that starts at the shooter's place now meets a target that flies on straight ahead.
extern "C" void RS_getLeadPlace(const Transform *shooter, const Transform *target, Vec3 *place, float shot_speed);
extern "C" void RS_transformSetLevel(Transform *transform); // sets it upright and level: it only keeps its heading
extern "C" void RS_transformSetUpright(Transform *transform); // sets it upright: it points where it did, but no longer leans to the side
// The same as RS_angleDifference, but above 0 where that is below 0 and the other way round, if the angles are not more than half a turn apart.
extern "C" float RS_angleDistance(float from, float to);
// The angle one step (radians) further from one angle to another, the shorter way round, from -pi to pi.
extern "C" float RS_angleStepSigned(float from, float to, float step);
// How far it is from one angle to another, the shorter way round, in radians; below 0 if that is downwards.
extern "C" float RS_angleDifference(float from, float to);
extern "C" float RS_angleStep(float from, float to, float step); // the angle after a step from one to the other, the shorter way round
// Works a matrix out into its position and its angles in degrees: heading, pitch and roll.
extern "C" void RS_mtxGetPositionAndAngles(Matrix34 matrix, Vec3 *position, Vec3 *angles);
extern "C" void RS_mtxSetAngles(Matrix34 result, float heading, float pitch, float roll); // the other way round, without a position; in degrees
extern "C" int RS_floatIsInvalid(float value); // isinf, or not a number
extern "C" int RS_vec3IsValid(const Vec3 *vector); // whether all three are numbers, and none is infinite
extern "C" const Vec3 x_vector; // the x axis: (1, 0, 0)
extern "C" const Vec3 y_vector; // up: (0, 1, 0)
extern "C" const Vec3 minus_y_vector; // down: (0, -1, 0)
extern "C" const Vec3 z_vector; // forward: (0, 0, 1)
extern "C" const Vec3 minus_x_vector; // (-1, 0, 0)
extern "C" const Vec3 minus_z_vector; // back: (0, 0, -1)

// Turns a direction around an axis and returns the result.
extern "C" Vec3 &RS_rotateAroundAxisDeg(Vec3 &result, const Vec3 &direction, const Vec3 &axis, float degrees);

// A vector in 16 bits, as particles and the vertices of some models have them. RS_storeShortVector (math_asm.h) fills it.
struct PackedVec3 {
    short x;
    short y;
    short z;
};

struct PackedVec2 {
    short x;
    short y;
};

// A direction of length 1, or the position of a vertex (RS_modelBundleGetVertex), in 8 bits.
struct PackedDirection {
    signed char x;
    signed char y;
    signed char z;
};

// The sine and cosine of an angle, in 8 bits.
struct PackedTurn {
    signed char sine;
    signed char cosine;
};

// A number and how fast it changes per second.
struct PackedRate {
    short value;
    short speed;
};

// Turns a direction towards another one.
struct DirectionTurner {
    Vec3 start;
    Vec3 target;
    Vec3 direction; // what it is now
    Quaternion start_turn; // from start to these three: none at first
    Quaternion end_turn; // the one to target
    Quaternion turn; // and the one to direction
    Curve curve; // how far it has turned, from 0 to 1; without a speed
    int has_speed; // 1: in a second it turns by the angle that is left, but at least by min_speed; 0: along the curve
    float min_speed; // in radians per second; only with has_speed
    float reached_cosine; // the cosine of an angle that is too small to turn
};

extern "C" {

// Starts to turn, with has_speed. min_speed: how fast it turns at least, in degrees per second.
void RS_directionTurnerStart(DirectionTurner *turner, float min_speed, const Vec3 *start, const Vec3 *target);
void RS_directionTurnerSetTarget(DirectionTurner *turner, const Vec3 *target); // sets it
void RS_directionTurnerSetMinSpeed(DirectionTurner *turner, float min_speed); // sets it; in degrees per second
void RS_directionTurnerUpdate(DirectionTurner *turner, float seconds); // turns, for one frame

}

// It points there and stands still.
inline void RS_turnerStart(DirectionTurner &turner, const Vec3 &direction, float min_speed)
{
    RS_directionTurnerStart(&turner, min_speed, &direction, &direction);
}

#endif

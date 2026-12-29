#include "ai/homing.h"
#include "effects/fx.h"
#include "effects/impact.h"
#include "globals.h"
#include "math/matrix.h"
#include "math/number_bits.h"
#include "math/quaternion.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/scroller.h"
#include "physics/physics.h"
#include "portals/portal_box.h"
#include "weapons/laser.h"

#define SWAP_ROWS(a, b) \
    { \
        float *row = a; \
        a = b; \
        b = row; \
    }

// The zero vector and the six directions along the axes, which the whole game uses.
const Vec3 zero_vector = VEC3(0.0f, 0.0f, 0.0f);

const Vec3 x_vector = VEC3(1.0f, 0.0f, 0.0f);
const Vec3 y_vector = VEC3(0.0f, 1.0f, 0.0f);
const Vec3 z_vector = VEC3(0.0f, 0.0f, 1.0f);
const Vec3 minus_x_vector = VEC3(-1.0f, 0.0f, 0.0f);
const Vec3 minus_y_vector = VEC3(0.0f, -1.0f, 0.0f);
const Vec3 minus_z_vector = VEC3(0.0f, 0.0f, -1.0f);

// The shortest turn from one direction to another.
Quaternion *RS_quatTurnBetweenHalfVector(Quaternion *result, const Vec3 *from, const Vec3 *to)
{
    Vec3 start;
    Vec3 end;

    VecNormalize(&start, from);
    VecNormalize(&end, to);

    float cosine = start.RS_dot(end);

    if (fn_8003E6EC(RS_abs(cosine), 1.0f, 0.000001f)) {
        if (cosine > 0.0f) {
            result->w = 1.0f;
            result->x = result->y = result->z = 0.0f;
            return result;
        }
        result->vector.RS_setPerpendicular(*from);
        result->w = 0.0f;
        return result;
    }
    end.RS_setSum(start, end); // half the angle
    RS_vec3Normalize(&end);
    RS_vec3Cross(&result->vector, &start, &end);
    result->w = start.RS_dot(end);
    return result;
}

// The turn from one direction to another, the shortest way. They may have any length.
Quaternion *RS_quatTurnBetween(Quaternion *result, const Vec3 *from, const Vec3 *to)
{
    Vec3 a;
    Vec3 b;
    Vec3 axis;

    VecNormalize(&a, from);
    VecNormalize(&b, to);
    RS_vec3Cross(&axis, &a, &b);
    float cosine = a.RS_dot(b);
    if (cosine > -0.999999f)
        RS_SET_TURN_BETWEEN(*result, axis, cosine)
    else
        RS_setAxisDegrees(result, RS_vec3Perpendicular(&axis, to), 180.0f); // exactly the other way: around any axis
    return result;
}

// A random direction near another one: that is turned by random angles around two axes at right angles to it, each of them at most by this many degrees.
Vec3 *RS_randDirectionNear(Vec3 *result, const Vec3 *direction, float degrees)
{
    Vec3 side;
    Vec3 above;
    Quaternion turn;
    Quaternion second_turn;

    RS_vec3Perpendicular(&side, direction);
    RS_setNormal(&above, &side, direction);
    RS_setUnitAxisDegrees(&turn, &side, RS_randFloatAroundZero(degrees));
    RS_setUnitAxisDegrees(&second_turn, &above, RS_randFloatAroundZero(degrees));
    RS_setProduct(&turn, &turn, &second_turn);
    RS_setTurned(result, direction, &turn);
    return result;
}

// The inverse of a matrix. result may be the same one. The matrix has to have one: nothing checks that.
Matrix34 *RS_mtxInverse(Matrix34 result, Matrix34 matrix)
{
    Matrix34 copy; // for when both are the same matrix
    float (*inverse)[4];
    if (matrix != result)
        inverse = result;
    else
        inverse = copy;

    float x = matrix[1][1] * matrix[2][2] - matrix[2][1] * matrix[1][2];
    float y = matrix[2][0] * matrix[1][2] - matrix[1][0] * matrix[2][2];
    float z = matrix[1][0] * matrix[2][1] - matrix[2][0] * matrix[1][1];
    float factor = 1.0f / (matrix[0][0] * x + matrix[0][1] * y + matrix[0][2] * z);

    inverse[0][0] = factor * x;
    inverse[1][0] = factor * y;
    inverse[2][0] = factor * z;
    inverse[0][1] = -factor * (matrix[0][1] * matrix[2][2] - matrix[2][1] * matrix[0][2]);
    inverse[1][1] = factor * (matrix[0][0] * matrix[2][2] - matrix[2][0] * matrix[0][2]);
    inverse[2][1] = -factor * (matrix[0][0] * matrix[2][1] - matrix[2][0] * matrix[0][1]);
    inverse[0][2] = factor * (matrix[0][1] * matrix[1][2] - matrix[1][1] * matrix[0][2]);
    inverse[1][2] = -factor * (matrix[0][0] * matrix[1][2] - matrix[1][0] * matrix[0][2]);
    inverse[2][2] = factor * (matrix[0][0] * matrix[1][1] - matrix[1][0] * matrix[0][1]);
    inverse[0][3] = -matrix[0][3] * inverse[0][0] - matrix[1][3] * inverse[0][1] - matrix[2][3] * inverse[0][2];
    inverse[1][3] = -matrix[0][3] * inverse[1][0] - matrix[1][3] * inverse[1][1] - matrix[2][3] * inverse[1][2];
    inverse[2][3] = -matrix[0][3] * inverse[2][0] - matrix[1][3] * inverse[2][1] - matrix[2][3] * inverse[2][2];

    if (matrix == result)
        *(MatrixValue *)result = *(MatrixValue *)copy;
    return (Matrix34 *)result;
}

// Turns a matrix around: from the world's axes to its own instead of the other way. This is only the inverse if it does not change sizes. result may be the same matrix.
Matrix34 *RS_mtxInverseNoScale(Matrix34 result, Matrix34 matrix)
{
    if (matrix != result)
        *(MatrixValue *)result = *(MatrixValue *)matrix;

    float swapped = result[0][1];
    result[0][1] = result[1][0];
    result[1][0] = swapped;
    swapped = result[0][2];
    result[0][2] = result[2][0];
    result[2][0] = swapped;
    swapped = result[1][2];
    result[1][2] = result[2][1];
    result[2][1] = swapped;

    Vec3 position;
    position.RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
    result[0][3] = -((Vec3 *)result[0])->RS_dot(position);
    result[1][3] = -((Vec3 *)result[1])->RS_dot(position);
    result[2][3] = -((Vec3 *)result[2])->RS_dot(position);
    return (Matrix34 *)result;
}

// Makes some direction at right angles to a vector, with the length 1: the cross product with the vector's own numbers moved by one place, one of them turned
// around so that both can't point the same way.
Vec3 *RS_vec3Perpendicular(Vec3 *result, const Vec3 *vector)
{
    Vec3 other;
    other.u.values[0] = vector->u.values[1];
    other.u.values[1] = vector->u.values[2];
    other.u.values[2] = vector->u.values[0];

    if (other.u.values[0] != 0.0f) {
        other.u.values[0] = -other.u.values[0];
    } else if (other.u.values[1] != 0.0f) {
        other.u.values[1] = -other.u.values[1];
    } else if (other.u.values[2] == 0.0f) {
        // There is no vector.
        result->u.values[0] = 1.0f;
        result->u.values[1] = 0.0f;
        result->u.values[2] = 0.0f;
        return result;
    } else {
        other.u.values[2] = -other.u.values[2];
    }
    return RS_setNormal(result, vector, &other);
}

// Turns a direction by an angle in degrees around an axis of any length. result may be the same vector.
Vec3 &RS_rotateAroundAxisDeg(Vec3 &result, const Vec3 &direction, const Vec3 &axis, float degrees)
{
    Quaternion rotation;
    RS_setAxisDegrees(&rotation, &axis, degrees);
    RS_setTurned(&result, &direction, &rotation);
    return result;
}

// The inverse of any 4x4 matrix, by Gauss and Jordan's elimination: the rows of the matrix are written beside those of the identity, and what turns
// the first half into the identity turns the second half into the inverse. Returns 0 if there is none. Both the matrix and the result are read by
// columns. By Jacques Leroy, from the Mesa library; Mesa's license: licenses/mesa.txt
int RS_mtx44Inverse(float result[4][4], const float matrix[4][4])
{
    float rows[4][8];
    float m0, m1, m2, m3, s;
    float *r0, *r1, *r2, *r3;

    r0 = rows[0], r1 = rows[1], r2 = rows[2], r3 = rows[3];

    r0[0] = matrix[0][0], r0[1] = matrix[1][0], r0[2] = matrix[2][0], r0[3] = matrix[3][0];
    r0[4] = 1.0f, r0[5] = r0[6] = r0[7] = 0.0f;

    r1[0] = matrix[0][1], r1[1] = matrix[1][1], r1[2] = matrix[2][1], r1[3] = matrix[3][1];
    r1[5] = 1.0f, r1[4] = r1[6] = r1[7] = 0.0f;

    r2[0] = matrix[0][2], r2[1] = matrix[1][2], r2[2] = matrix[2][2], r2[3] = matrix[3][2];
    r2[6] = 1.0f, r2[4] = r2[5] = r2[7] = 0.0f;

    r3[0] = matrix[0][3], r3[1] = matrix[1][3], r3[2] = matrix[2][3], r3[3] = matrix[3][3];
    r3[7] = 1.0f, r3[4] = r3[5] = r3[6] = 0.0f;

    // The row with the largest first number goes first.
    if (RS_abs(r3[0]) > RS_abs(r2[0]))
        SWAP_ROWS(r3, r2);
    if (RS_abs(r2[0]) > RS_abs(r1[0]))
        SWAP_ROWS(r2, r1);
    if (RS_abs(r1[0]) > RS_abs(r0[0]))
        SWAP_ROWS(r1, r0);
    if (r0[0] == 0.0f)
        return 0;

    // Clears the first column of the others.
    m1 = r1[0] / r0[0];
    m2 = r2[0] / r0[0];
    m3 = r3[0] / r0[0];
    s = r0[1];
    r1[1] -= m1 * s;
    r2[1] -= m2 * s;
    r3[1] -= m3 * s;
    s = r0[2];
    r1[2] -= m1 * s;
    r2[2] -= m2 * s;
    r3[2] -= m3 * s;
    s = r0[3];
    r1[3] -= m1 * s;
    r2[3] -= m2 * s;
    r3[3] -= m3 * s;
    s = r0[4];
    if (s != 0.0f) {
        r1[4] -= m1 * s;
        r2[4] -= m2 * s;
        r3[4] -= m3 * s;
    }
    s = r0[5];
    if (s != 0.0f) {
        r1[5] -= m1 * s;
        r2[5] -= m2 * s;
        r3[5] -= m3 * s;
    }
    s = r0[6];
    if (s != 0.0f) {
        r1[6] -= m1 * s;
        r2[6] -= m2 * s;
        r3[6] -= m3 * s;
    }
    s = r0[7];
    if (s != 0.0f) {
        r1[7] -= m1 * s;
        r2[7] -= m2 * s;
        r3[7] -= m3 * s;
    }

    // The same for the second column of the two that are left.
    if (RS_abs(r3[1]) > RS_abs(r2[1]))
        SWAP_ROWS(r3, r2);
    if (RS_abs(r2[1]) > RS_abs(r1[1]))
        SWAP_ROWS(r2, r1);
    if (r1[1] == 0.0f)
        return 0;

    m2 = r2[1] / r1[1];
    m3 = r3[1] / r1[1];
    r2[2] -= m2 * r1[2];
    r3[2] -= m3 * r1[2];
    r2[3] -= m2 * r1[3];
    r3[3] -= m3 * r1[3];
    s = r1[4];
    if (s != 0.0f) {
        r2[4] -= m2 * s;
        r3[4] -= m3 * s;
    }
    s = r1[5];
    if (s != 0.0f) {
        r2[5] -= m2 * s;
        r3[5] -= m3 * s;
    }
    s = r1[6];
    if (s != 0.0f) {
        r2[6] -= m2 * s;
        r3[6] -= m3 * s;
    }
    s = r1[7];
    if (s != 0.0f) {
        r2[7] -= m2 * s;
        r3[7] -= m3 * s;
    }

    // And the third one.
    if (RS_abs(r3[2]) > RS_abs(r2[2]))
        SWAP_ROWS(r3, r2);
    if (r2[2] == 0.0f)
        return 0;

    m3 = r3[2] / r2[2];
    r3[3] -= m3 * r2[3];
    r3[4] -= m3 * r2[4];
    r3[5] -= m3 * r2[5];
    r3[6] -= m3 * r2[6];
    r3[7] -= m3 * r2[7];

    if (r3[3] == 0.0f)
        return 0;

    // Now back from the last row to the first one.
    s = 1.0f / r3[3];
    r3[4] *= s;
    r3[5] *= s;
    r3[6] *= s;
    r3[7] *= s;

    m2 = r2[3];
    s = 1.0f / r2[2];
    r2[4] = s * (r2[4] - r3[4] * m2);
    r2[5] = s * (r2[5] - r3[5] * m2);
    r2[6] = s * (r2[6] - r3[6] * m2);
    r2[7] = s * (r2[7] - r3[7] * m2);
    m1 = r1[3];
    r1[4] -= r3[4] * m1;
    r1[5] -= r3[5] * m1;
    r1[6] -= r3[6] * m1;
    r1[7] -= r3[7] * m1;
    m0 = r0[3];
    r0[4] -= r3[4] * m0;
    r0[5] -= r3[5] * m0;
    r0[6] -= r3[6] * m0;
    r0[7] -= r3[7] * m0;

    m1 = r1[2];
    s = 1.0f / r1[1];
    r1[4] = s * (r1[4] - r2[4] * m1);
    r1[5] = s * (r1[5] - r2[5] * m1);
    r1[6] = s * (r1[6] - r2[6] * m1);
    r1[7] = s * (r1[7] - r2[7] * m1);
    m0 = r0[2];
    r0[4] -= r2[4] * m0;
    r0[5] -= r2[5] * m0;
    r0[6] -= r2[6] * m0;
    r0[7] -= r2[7] * m0;

    m0 = r0[1];
    s = 1.0f / r0[0];
    r0[4] = s * (r0[4] - r1[4] * m0);
    r0[5] = s * (r0[5] - r1[5] * m0);
    r0[6] = s * (r0[6] - r1[6] * m0);
    r0[7] = s * (r0[7] - r1[7] * m0);

    result[0][0] = r0[4];
    result[1][0] = r0[5];
    result[2][0] = r0[6];
    result[3][0] = r0[7];
    result[0][1] = r1[4];
    result[1][1] = r1[5];
    result[2][1] = r1[6];
    result[3][1] = r1[7];
    result[0][2] = r2[4];
    result[1][2] = r2[5];
    result[2][2] = r2[6];
    result[3][2] = r2[7];
    result[0][3] = r3[4];
    result[1][3] = r3[5];
    result[2][3] = r3[6];
    result[3][3] = r3[7];
    return 1;
}

// Multiplies two matrices without their positions, and takes out the size of the first one, which has to be the same for all axes. result may be one of them.
Matrix34 *RS_mtxMultUnscaleFirst(Matrix34 result, Matrix34 a, Matrix34 b)
{
    MatrixValue first = *(MatrixValue *)a;
    MatrixValue second = *(MatrixValue *)b;
    MatrixValue *product = (MatrixValue *)result;
    float scale = 1.0f / RS_sqrt(a[0][0] * a[0][0] + a[1][0] * a[1][0] + a[2][0] * a[2][0]);

    for (int row = 0; row <= 2; row++) {
        for (int column = 0; column < 3; column++)
            product->matrix[row][column] = scale * (first.matrix[row][0] * second.matrix[0][column] + first.matrix[row][1] * second.matrix[1][column]
                + first.matrix[row][2] * second.matrix[2][column]);
    }
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Multiplies two matrices without their positions, and takes out the size of the second one, which has to be the same for all axes. result may be one of them.
Matrix34 *RS_mtxMultUnscaleSecond(Matrix34 result, Matrix34 a, Matrix34 b)
{
    MatrixValue first = *(MatrixValue *)a;
    MatrixValue second = *(MatrixValue *)b;
    MatrixValue *product = (MatrixValue *)result;
    float scale = 1.0f / RS_sqrt(b[0][0] * b[0][0] + b[1][0] * b[1][0] + b[2][0] * b[2][0]);

    for (int row = 0; row <= 2; row++) {
        for (int column = 0; column < 3; column++)
            product->matrix[row][column] = scale * (first.matrix[row][0] * second.matrix[0][column] + first.matrix[row][1] * second.matrix[1][column]
                + first.matrix[row][2] * second.matrix[2][column]);
    }
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Takes the size out of a matrix: each of its axes gets the length 1. RS_mtxRemoveScale is quicker, but needs the same size for all axes. Both may be
// the same matrix.
Matrix34 *RS_mtxNormalizeAxes(Matrix34 result, Matrix34 matrix)
{
    MatrixValue &to = *(MatrixValue *)result;
    const MatrixValue &from = *(const MatrixValue *)matrix;
    float scales[3];
    int row;
    int column;

    for (column = 0; column <= 2; column++)
        scales[column] = 1.0f / RS_sqrt(matrix[0][column] * matrix[0][column] + matrix[1][column] * matrix[1][column]
                                        + matrix[2][column] * matrix[2][column]);
    for (row = 0; row <= 2; row++) {
        for (column = 0; column < 3; column++)
            to.matrix[row][column] = from.matrix[row][column] * scales[column];
    }
    if (result != matrix) {
        result[0][3] = matrix[0][3];
        result[1][3] = matrix[1][3];
        result[2][3] = matrix[2][3];
    }
    return (Matrix34 *)result;
}

// Finds a sphere around all points, as small as can be had without much work, and returns its radius. This is Jack Ritter's "efficient bounding sphere" from the first
// Graphics Gems: it starts with a sphere around the two points that are farthest apart along one of the axes and then makes that larger for every point outside of it.
float RS_sphereFromPoints(Vec3 *center, const Vec3 *points, int count)
{
    Vec3 x_min, x_max, y_min, y_max, z_min, z_max;
    Vec3 first, second; // the two ends of the first sphere
    Vec3 way;
    Vec3 middle;
    int i;

    x_min.u.values[0] = y_min.u.values[1] = z_min.u.values[2] = 1e37f;
    x_max.u.values[0] = y_max.u.values[1] = z_max.u.values[2] = -1e37f;
    for (i = 0; i < count; i++) {
        if (points[i].u.values[0] < x_min.u.values[0])
            x_min = points[i];
        if (points[i].u.values[0] > x_max.u.values[0])
            x_max = points[i];
        if (points[i].u.values[1] < y_min.u.values[1])
            y_min = points[i];
        if (points[i].u.values[1] > y_max.u.values[1])
            y_max = points[i];
        if (points[i].u.values[2] < z_min.u.values[2])
            z_min = points[i];
        if (points[i].u.values[2] > z_max.u.values[2])
            z_max = points[i];
    }

    float x_span = way.RS_setDifference(x_max, x_min).RS_lengthSquared();
    float y_span = way.RS_setDifference(y_max, y_min).RS_lengthSquared();
    float z_span = way.RS_setDifference(z_max, z_min).RS_lengthSquared();

    first = x_min;
    second = x_max;
    float span = x_span;
    if (y_span > span) {
        span = y_span;
        first = y_min;
        second = y_max;
    }
    if (z_span > span) {
        first = z_min;
        second = z_max;
    }

    middle.RS_setScaledSum(first, second, 0.5f);
    float radius_squared = way.RS_setDifference(second, middle).RS_lengthSquared();
    float radius = RS_sqrt(radius_squared);

    for (i = 0; i < count; i++) {
        float distance_squared = way.RS_setDifference(points[i], middle).RS_lengthSquared();
        if (distance_squared > radius_squared) {
            float distance = RS_estimateSqrt(distance_squared);
            radius = (radius + distance) * 0.5f;
            radius_squared = radius * radius;
            float rest = distance - radius;
            middle.u.values[0] = (radius * middle.u.values[0] + rest * points[i].u.values[0]) / distance;
            middle.u.values[1] = (radius * middle.u.values[1] + rest * points[i].u.values[1]) / distance;
            middle.u.values[2] = (radius * middle.u.values[2] + rest * points[i].u.values[2]) / distance;
        }
    }
    *center = middle;
    return radius;
}

// How far a place is from the line between two others. along: gets where on the line the nearest point is, from 0 to 1.
float RS_vec3DistanceToSegment(const Vec3 *place, const Vec3 *from, const Vec3 *to, float *along)
{
    Vec3 way;
    Vec3 offset;
    Vec3 line;
    Vec3 nearest;

    offset.RS_setDifference(*place, *from);
    line.RS_setDifference(*to, *from);
    float t = offset.RS_dot(line);
    if (t <= 0.0f) {
        way.RS_setDifference(*place, *from);
        t = 0.0f;
    } else {
        float length_squared = line.RS_lengthSquared();
        if (t >= length_squared) {
            way.RS_setDifference(*place, *to);
            t = 1.0f;
        } else {
            t /= length_squared;
            nearest.RS_setAlong(*from, line, t);
            way.RS_setDifference(*place, nearest);
        }
    }
    *along = t;
    return RS_vec3Length(&way);
}

// A place on a curve through several points (a Catmull-Rom spline): between points[1], where t is 0, and points[2], where it is 1.
Vec3 *RS_vec3CatmullRom(Vec3 *result, const Vec3 *points, float t)
{
    float t2 = t * t;
    float t3 = t * t2;

    result->RS_setScaled(points[1], 2.0f);
    result->RS_addScaled(points[0], -t);
    result->RS_addScaled(points[2], t);
    result->RS_addScaled(points[0], 2.0f * t2);
    result->RS_addScaled(points[1], -5.0f * t2);
    result->RS_addScaled(points[2], 4.0f * t2);
    result->RS_addScaled(points[3], -t2);
    result->RS_addScaled(points[0], -t3);
    result->RS_addScaled(points[1], 3.0f * t3);
    result->RS_addScaled(points[2], -3.0f * t3);
    result->RS_addScaled(points[3], t3);
    result->RS_scale(0.5f);
    return result;
}

// Whether two boxes overlap, by the separating axis test: they don't if there is a direction in which their shadows lie apart, and only 15 directions
// have to be tried. After David Eberly: c holds the cosines between the axes of both boxes, d how far apart the centers are along each axis of a, r
// how far apart they are along the direction that is tried, and r0 and r1 how far each box reaches there.
int RS_boxesOverlap(const PortalBox *a, const PortalBox *b)
{
    const Vec3 *a_axes = a->axes;
    const Vec3 *b_axes = b->axes;
    const float *a_extents = a->half_size.u.values;
    const float *b_extents = b->half_size.u.values;
    const float cutoff = 0.999999f;
    int has_parallel_pair = 0;
    float c[3][3];
    float abs_c[3][3];
    float ad[3];
    float r, r0, r1, r01;
    int i;

    Vec3 d;
    d.RS_setDifference(b->center, a->center);

    // The axes of the first box, number 0.
    for (i = 0; i < 3; i++) {
        c[0][i] = a_axes[0].RS_dot(b_axes[i]);
        abs_c[0][i] = RS_abs(c[0][i]);
        if (abs_c[0][i] > cutoff)
            has_parallel_pair = 1;
    }
    ad[0] = a_axes[0].RS_dot(d);
    r = RS_abs(ad[0]);
    r1 = b_extents[0] * abs_c[0][0] + b_extents[1] * abs_c[0][1] + b_extents[2] * abs_c[0][2];
    r01 = a_extents[0] + r1;
    if (r > r01)
        return 0;

    // The axes of the first box, number 1.
    for (i = 0; i < 3; i++) {
        c[1][i] = a_axes[1].RS_dot(b_axes[i]);
        abs_c[1][i] = RS_abs(c[1][i]);
        if (abs_c[1][i] > cutoff)
            has_parallel_pair = 1;
    }
    ad[1] = a_axes[1].RS_dot(d);
    r = RS_abs(ad[1]);
    r1 = b_extents[0] * abs_c[1][0] + b_extents[1] * abs_c[1][1] + b_extents[2] * abs_c[1][2];
    r01 = a_extents[1] + r1;
    if (r > r01)
        return 0;

    // The axes of the first box, number 2.
    for (i = 0; i < 3; i++) {
        c[2][i] = a_axes[2].RS_dot(b_axes[i]);
        abs_c[2][i] = RS_abs(c[2][i]);
        if (abs_c[2][i] > cutoff)
            has_parallel_pair = 1;
    }
    ad[2] = a_axes[2].RS_dot(d);
    r = RS_abs(ad[2]);
    r1 = b_extents[0] * abs_c[2][0] + b_extents[1] * abs_c[2][1] + b_extents[2] * abs_c[2][2];
    r01 = a_extents[2] + r1;
    if (r > r01)
        return 0;

    // The axes of the second box, number 0.
    r = RS_abs(b_axes[0].RS_dot(d));
    r0 = a_extents[0] * abs_c[0][0] + a_extents[1] * abs_c[1][0] + a_extents[2] * abs_c[2][0];
    r01 = r0 + b_extents[0];
    if (r > r01)
        return 0;

    // The axes of the second box, number 1.
    r = RS_abs(b_axes[1].RS_dot(d));
    r0 = a_extents[0] * abs_c[0][1] + a_extents[1] * abs_c[1][1] + a_extents[2] * abs_c[2][1];
    r01 = r0 + b_extents[1];
    if (r > r01)
        return 0;

    // The axes of the second box, number 2.
    r = RS_abs(b_axes[2].RS_dot(d));
    r0 = a_extents[0] * abs_c[0][2] + a_extents[1] * abs_c[1][2] + a_extents[2] * abs_c[2][2];
    r01 = r0 + b_extents[2];
    if (r > r01)
        return 0;

    // With two axes the same way, those were all directions.
    if (has_parallel_pair)
        return 1;

    // The directions at right angles to one axis of each box.
    r = RS_abs(ad[2] * c[1][0] - ad[1] * c[2][0]);
    r0 = a_extents[1] * abs_c[2][0] + a_extents[2] * abs_c[1][0];
    r1 = b_extents[1] * abs_c[0][2] + b_extents[2] * abs_c[0][1];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[2] * c[1][1] - ad[1] * c[2][1]);
    r0 = a_extents[1] * abs_c[2][1] + a_extents[2] * abs_c[1][1];
    r1 = b_extents[0] * abs_c[0][2] + b_extents[2] * abs_c[0][0];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[2] * c[1][2] - ad[1] * c[2][2]);
    r0 = a_extents[1] * abs_c[2][2] + a_extents[2] * abs_c[1][2];
    r1 = b_extents[0] * abs_c[0][1] + b_extents[1] * abs_c[0][0];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[0] * c[2][0] - ad[2] * c[0][0]);
    r0 = a_extents[0] * abs_c[2][0] + a_extents[2] * abs_c[0][0];
    r1 = b_extents[1] * abs_c[1][2] + b_extents[2] * abs_c[1][1];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[0] * c[2][1] - ad[2] * c[0][1]);
    r0 = a_extents[0] * abs_c[2][1] + a_extents[2] * abs_c[0][1];
    r1 = b_extents[0] * abs_c[1][2] + b_extents[2] * abs_c[1][0];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[0] * c[2][2] - ad[2] * c[0][2]);
    r0 = a_extents[0] * abs_c[2][2] + a_extents[2] * abs_c[0][2];
    r1 = b_extents[0] * abs_c[1][1] + b_extents[1] * abs_c[1][0];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[1] * c[0][0] - ad[0] * c[1][0]);
    r0 = a_extents[0] * abs_c[1][0] + a_extents[1] * abs_c[0][0];
    r1 = b_extents[1] * abs_c[2][2] + b_extents[2] * abs_c[2][1];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[1] * c[0][1] - ad[0] * c[1][1]);
    r0 = a_extents[0] * abs_c[1][1] + a_extents[1] * abs_c[0][1];
    r1 = b_extents[0] * abs_c[2][2] + b_extents[2] * abs_c[2][0];
    r01 = r0 + r1;
    if (r > r01)
        return 0;

    r = RS_abs(ad[1] * c[0][2] - ad[0] * c[1][2]);
    r0 = a_extents[0] * abs_c[1][2] + a_extents[1] * abs_c[0][2];
    r1 = b_extents[0] * abs_c[2][1] + b_extents[1] * abs_c[2][0];
    r01 = r0 + r1;
    return r <= r01;
}

// What is behind the point of a number.
float RS_floatFraction(float value)
{
    return value - (float)(int)value;
}

// Turns a vector by a quaternion. result may be the same vector.
Vec3 *RS_vec3RotateByQuat(Vec3 *result, const Vec3 *vector, const Quaternion *rotation)
{
    RS_setTurned(result, vector, rotation);
    return result;
}

// Makes a quaternion that turns by an angle in degrees around an axis of any length. Without an axis or an angle it does not
// turn. RS_quatFromAxisRad does it for an angle in radians.
Quaternion *RS_quatFromAxisDeg(Quaternion *result, const Vec3 *axis, float angle)
{
    // The square of the axis's length first, then what its values are multiplied by.
    float factor = axis->u.values[0] * axis->u.values[0] + axis->u.values[1] * axis->u.values[1] + axis->u.values[2] * axis->u.values[2];

    if (angle != 0.0f && factor > 0.0f) {
        factor = fn_8003DD68(&result->w, angle * 0.008726646f) / RS_sqrt(factor);

        result->x = axis->u.values[0] * factor;
        result->y = axis->u.values[1] * factor;
        result->z = axis->u.values[2] * factor;
    } else {
        result->x = result->y = result->z = 0.0f;
        result->w = 1.0f;
    }
    return result;
}

// The same as RS_quatFromAxisDeg for an angle in radians.
Quaternion *RS_quatFromAxisRad(Quaternion *result, const Vec3 *axis, float angle)
{
    // The square of the axis's length first, then what its values are multiplied by.
    float factor = axis->u.values[0] * axis->u.values[0] + axis->u.values[1] * axis->u.values[1] + axis->u.values[2] * axis->u.values[2];

    if (angle != 0.0f && factor > 0.0f) {
        factor = fn_8003DD68(&result->w, angle * 0.5f) / RS_sqrt(factor);

        result->x = axis->u.values[0] * factor;
        result->y = axis->u.values[1] * factor;
        result->z = axis->u.values[2] * factor;
    } else {
        result->x = result->y = result->z = 0.0f;
        result->w = 1.0f;
    }
    return result;
}

// Makes a quaternion that turns by an angle in degrees around an axis with length 1. Without an axis or an angle it does not turn.
// RS_quatFromUnitAxisRad does it for an angle in radians.
Quaternion *RS_quatFromUnitAxisDeg(Quaternion *result, const Vec3 *axis, float angle)
{
    // The square of the axis's length first, then what its values are multiplied by.
    float factor = axis->u.values[0] * axis->u.values[0] + axis->u.values[1] * axis->u.values[1] + axis->u.values[2] * axis->u.values[2];

    if (angle != 0.0f && factor > 0.0f) {
        factor = fn_8003DD68(&result->w, angle * 0.008726646f);

        result->x = axis->u.values[0] * factor;
        result->y = axis->u.values[1] * factor;
        result->z = axis->u.values[2] * factor;
    } else {
        result->x = result->y = result->z = 0.0f;
        result->w = 1.0f;
    }
    return result;
}

// The same as RS_quatFromUnitAxisDeg for an angle in radians.
Quaternion *RS_quatFromUnitAxisRad(Quaternion *result, const Vec3 *axis, float angle)
{
    // The square of the axis's length first, then what its values are multiplied by.
    float factor = axis->u.values[0] * axis->u.values[0] + axis->u.values[1] * axis->u.values[1] + axis->u.values[2] * axis->u.values[2];

    if (angle != 0.0f && factor > 0.0f) {
        factor = fn_8003DD68(&result->w, angle * 0.5f);

        result->x = axis->u.values[0] * factor;
        result->y = axis->u.values[1] * factor;
        result->z = axis->u.values[2] * factor;
    } else {
        result->x = result->y = result->z = 0.0f;
        result->w = 1.0f;
    }
    return result;
}

// One turn after another: b first, then a. The result gets the length 1 again.
Quaternion *RS_quatMult(Quaternion *result, const Quaternion *a, const Quaternion *b)
{
    return RS_setProduct(result, a, b);
}

// A turn between two others, from the first (t = 0) to the second one (t = 1), with the length 1.
Quaternion *RS_quatSlerp(Quaternion *result, const Quaternion *from, const Quaternion *to, float t)
{
    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    fn_8003E33C(result, from, to, t);
    RS_normalize(result);
    return result;
}

// Works out around which axis and by which angle, in radians, a quaternion turns. Without a turn the axis is that of x.
float RS_quatToAxisRad(Vec3 *axis, const Quaternion *rotation)
{
    float angle;
    float length_squared = rotation->vector.RS_lengthSquared();

    if (length_squared > 0.0f) {
        angle = 2.0f * RS_acos(rotation->w);
        axis->RS_setScaled(rotation->vector, 1.0f / RS_sqrt(length_squared));
    } else {
        angle = 0.0f;
        axis->RS_set(1.0f, 0.0f, 0.0f);
    }
    return angle;
}

// Makes a vector that stands at right angles to another one, with length 1: the two larger parts of the other one change places, one of them negated.
Vec3 &Vec3::RS_setPerpendicular(const Vec3 &other)
{
    if (RS_abs(other.u.values[0]) > RS_abs(other.u.values[1])) {
        if (RS_abs(other.u.values[0]) > RS_abs(other.u.values[2])) {
            u.values[0] = -other.u.values[1];
            u.values[1] = other.u.values[0];
            u.values[2] = 0.0f;
        } else {
            u.values[0] = other.u.values[2];
            u.values[1] = 0.0f;
            u.values[2] = -other.u.values[0];
        }
    } else if (RS_abs(other.u.values[1]) > RS_abs(other.u.values[2])) {
        u.values[0] = 0.0f;
        u.values[1] = -other.u.values[2];
        u.values[2] = other.u.values[1];
    } else {
        u.values[0] = other.u.values[2];
        u.values[1] = 0.0f;
        u.values[2] = -other.u.values[0];
    }
    RS_vec3Normalize(this);
    return *this;
}

// Lets a vector bounce off a surface: turns around the part of it that is along the surface's normal.
Vec3 *RS_vec3Reflect(Vec3 *result, const Vec3 *normal, const Vec3 *vector)
{
    float factor = 2.0f * vector->RS_dot(*normal);

    result->u.values[0] = vector->u.values[0] - factor * normal->u.values[0];
    result->u.values[1] = vector->u.values[1] - factor * normal->u.values[1];
    result->u.values[2] = vector->u.values[2] - factor * normal->u.values[2];
    return result;
}

// The nearest place to another one on a plane, which goes through on_plane and has this normal. Numbers that are nearly 0 become exactly 0.
Vec3 *RS_vec3ProjectOnPlane(Vec3 *result, const Vec3 *place, const Vec3 *normal, const Vec3 *on_plane)
{
    float height = normal->u.values[0] * (place->u.values[0] - on_plane->u.values[0]) + normal->u.values[1] * (place->u.values[1]
        - on_plane->u.values[1])
        + normal->u.values[2] * (place->u.values[2] - on_plane->u.values[2]);

    result->u.values[0] = place->u.values[0] - normal->u.values[0] * height;
    result->u.values[1] = place->u.values[1] - normal->u.values[1] * height;
    result->u.values[2] = place->u.values[2] - normal->u.values[2] * height;
    if (RS_abs(result->u.values[0]) < 0.000001f)
        result->u.values[0] = 0.0f;
    if (RS_abs(result->u.values[1]) < 0.000001f)
        result->u.values[1] = 0.0f;
    if (RS_abs(result->u.values[2]) < 0.000001f)
        result->u.values[2] = 0.0f;
    return result;
}

// What is left of a vector without its part along an axis of length 1. Numbers that are nearly 0 become exactly 0.
Vec3 *RS_vec3RemoveAxis(Vec3 *result, const Vec3 *vector, const Vec3 *axis)
{
    float along = axis->u.values[0] * vector->u.values[0] + axis->u.values[1] * vector->u.values[1] + axis->u.values[2] * vector->u.values[2];

    result->u.values[0] = vector->u.values[0] - axis->u.values[0] * along;
    result->u.values[1] = vector->u.values[1] - axis->u.values[1] * along;
    result->u.values[2] = vector->u.values[2] - axis->u.values[2] * along;
    if (RS_abs(result->u.values[0]) < 0.000001f)
        result->u.values[0] = 0.0f;
    if (RS_abs(result->u.values[1]) < 0.000001f)
        result->u.values[1] = 0.0f;
    if (RS_abs(result->u.values[2]) < 0.000001f)
        result->u.values[2] = 0.0f;
    return result;
}

// The cross product a x b with the length 1.
Vec3 *RS_vec3CrossNormalized(Vec3 *result, const Vec3 *a, const Vec3 *b)
{
    return RS_setNormal(result, a, b);
}

// The angle between two vectors of any length, in radians.
float RS_vec3AngleBetween(const Vec3 *a, const Vec3 *b)
{
    Vec3 direction_a;
    Vec3 direction_b;
    VecNormalize(&direction_a, a);
    VecNormalize(&direction_b, b);
    return RS_acos(direction_a.RS_dot(direction_b));
}

// Whether two vectors of any length point the same way, or exactly the opposite.
int RS_vec3IsParallel(const Vec3 *a, const Vec3 *b)
{
    Vec3 direction_a;
    Vec3 direction_b;
    VecNormalize(&direction_a, a);
    VecNormalize(&direction_b, b);
    return fn_8003E6EC(RS_abs(direction_a.RS_dot(direction_b)), 1.0f, 0.000001f);
}

// Whether two vectors are nearly equal.
int RS_vec3IsNear(const Vec3 *a, const Vec3 *b)
{
    if (fn_8003E6EC(a->u.values[0], b->u.values[0], 0.000001f) && fn_8003E6EC(a->u.values[1], b->u.values[1], 0.000001f))
        return fn_8003E6EC(a->u.values[2], b->u.values[2], 0.000001f) ? 1 : 0;
    return 0;
}

// Whether a number is none: infinite, or not a number at all. All bits of its exponent are set then.
int RS_floatIsInvalid(float value)
{
    return RS_isInvalid(value);
}

// A random direction. Takes places in a cube until one is in the sphere inside it, so that no direction comes up more
// often than another.
Vec3 *RS_randDirection(Vec3 *result)
{
    float length_squared;

    do {
        result->u.values[0] = RS_randRange(-1.0f, 1.0f);
        result->u.values[1] = RS_randRange(-1.0f, 1.0f);
        result->u.values[2] = RS_randRange(-1.0f, 1.0f);
        length_squared = result->RS_lengthSquared();
    } while (length_squared == 0.0f || length_squared > 1.0f);
    RS_vec3Normalize(result);
    return result;
}

// Makes a matrix that changes nothing.
Matrix34 *RS_mtxIdentity(Matrix34 result)
{
    result[0][0] = result[1][1] = result[2][2] = 1.0f;
    result[0][1] = result[0][2] = result[1][0] = result[1][2] = result[2][0] = result[2][1] = 0.0f;
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Takes the three axes from a matrix.
void RS_mtxGetAxes(Matrix34 matrix, Vec3 *x_axis, Vec3 *y_axis, Vec3 *z_axis)
{
    x_axis->RS_set(matrix[0][0], matrix[1][0], matrix[2][0]);
    y_axis->RS_set(matrix[0][1], matrix[1][1], matrix[2][1]);
    z_axis->RS_set(matrix[0][2], matrix[1][2], matrix[2][2]);
}

// Makes a matrix without a position whose rows are these three axes.
Matrix34 *RS_mtxFromRows(Matrix34 result, const Vec3 *x, const Vec3 *y, const Vec3 *z)
{
    result[0][0] = x->u.values[0];
    result[0][1] = x->u.values[1];
    result[0][2] = x->u.values[2];
    result[1][0] = y->u.values[0];
    result[1][1] = y->u.values[1];
    result[1][2] = y->u.values[2];
    result[2][0] = z->u.values[0];
    result[2][1] = z->u.values[1];
    result[2][2] = z->u.values[2];
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix without a position whose columns are these three axes.
Matrix34 *RS_mtxFromAxes(Matrix34 result, const Vec3 *x_axis, const Vec3 *y_axis, const Vec3 *z_axis)
{
    RS_setColumn(result, 0, *x_axis);
    RS_setColumn(result, 1, *y_axis);
    RS_setColumn(result, 2, *z_axis);
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix from its four columns: three axes and a position.
Matrix34 *RS_mtxFromColumns(Matrix34 result, const Vec3 *x, const Vec3 *y, const Vec3 *z, const Vec3 *position)
{
    RS_setColumn(result, 0, *x);
    RS_setColumn(result, 1, *y);
    RS_setColumn(result, 2, *z);
    RS_setColumn(result, 3, *position);
    return (Matrix34 *)result;
}

// Makes a matrix from three axes, times a scale, and a position.
Matrix34 *RS_mtxFromAxesScaled(Matrix34 result, const Vec3 *x, const Vec3 *y, const Vec3 *z, const Vec3 *position, float scale)
{
    result[0][0] = x->u.values[0] * scale;
    result[1][0] = x->u.values[1] * scale;
    result[2][0] = x->u.values[2] * scale;
    result[0][1] = y->u.values[0] * scale;
    result[1][1] = y->u.values[1] * scale;
    result[2][1] = y->u.values[2] * scale;
    result[0][2] = z->u.values[0] * scale;
    result[1][2] = z->u.values[1] * scale;
    result[2][2] = z->u.values[2] * scale;
    RS_setColumn(result, 3, *position);
    return (Matrix34 *)result;
}

// Makes a matrix that only changes the size, by another factor for each axis.
Matrix34 *RS_mtxFromScaleXyz(Matrix34 result, const Vec3 *scale)
{
    result[0][0] = scale->u.values[0];
    result[1][1] = scale->u.values[1];
    result[2][2] = scale->u.values[2];
    result[0][1] = result[0][2] = result[0][3] = result[1][0] = result[1][2] = result[1][3] = result[2][0] = result[2][1] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that only changes the size, by another factor for each axis. RS_mtxFromScaleXyz takes them as a vector.
Matrix34 *RS_mtxFromScaleFactors(Matrix34 result, float x, float y, float z)
{
    result[0][0] = x;
    result[1][1] = y;
    result[2][2] = z;
    result[0][1] = result[0][2] = result[0][3] = result[1][0] = result[1][2] = result[1][3] = result[2][0] = result[2][1] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that only changes the size, by the same factor for all axes.
Matrix34 *RS_mtxFromScale(Matrix34 result, float scale)
{
    result[0][0] = result[1][1] = result[2][2] = scale;
    result[0][1] = result[0][2] = result[0][3] = result[1][0] = result[1][2] = result[1][3] = result[2][0] = result[2][1] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that only moves things. RS_mtxFromTranslation takes three numbers instead of a vector.
Matrix34 *RS_mtxFromPosition(Matrix34 result, const Vec3 *place)
{
    result[0][0] = result[1][1] = result[2][2] = 1.0f;
    result[0][1] = result[0][2] = result[1][0] = result[1][2] = result[2][0] = result[2][1] = 0.0f;
    RS_setPosition(result, *place);
    return (Matrix34 *)result;
}

// Makes a matrix that only moves things.
Matrix34 *RS_mtxFromTranslation(Matrix34 result, float x, float y, float z)
{
    result[0][0] = result[1][1] = result[2][2] = 1.0f;
    result[0][1] = result[0][2] = result[1][0] = result[1][2] = result[2][0] = result[2][1] = 0.0f;
    result[0][3] = x;
    result[1][3] = y;
    result[2][3] = z;
    return (Matrix34 *)result;
}

// Makes a matrix that turns by an angle in degrees around the x axis. The same exists for the other two axes and for radians.
Matrix34 *RS_mtxFromRotX(Matrix34 result, float degrees)
{
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);

    result[0][0] = 1.0f;
    result[1][1] = cosine;
    result[1][2] = -sine;
    result[2][1] = sine;
    result[2][2] = cosine;
    result[1][0] = result[2][0] = result[0][1] = result[0][2] = result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that turns by an angle in degrees around the y axis.
Matrix34 *RS_mtxFromRotY(Matrix34 result, float degrees)
{
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);

    result[0][0] = cosine;
    result[0][2] = sine;
    result[1][1] = 1.0f;
    result[2][0] = -sine;
    result[2][2] = cosine;
    result[1][0] = result[0][1] = result[2][1] = result[1][2] = result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that turns by an angle in degrees around the z axis.
Matrix34 *RS_mtxFromRotZ(Matrix34 result, float degrees)
{
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);

    result[0][0] = cosine;
    result[0][1] = -sine;
    result[1][0] = sine;
    result[1][1] = cosine;
    result[2][2] = 1.0f;
    result[2][0] = result[2][1] = result[0][2] = result[1][2] = result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that turns by an angle in radians around the x axis.
Matrix34 *RS_mtxFromRotXRad(Matrix34 result, float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);

    result[0][0] = 1.0f;
    result[1][1] = cosine;
    result[1][2] = -sine;
    result[2][1] = sine;
    result[2][2] = cosine;
    result[1][0] = result[2][0] = result[0][1] = result[0][2] = result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Makes a matrix that turns by an angle in radians around the y axis.
Matrix34 *RS_mtxFromRotYRad(Matrix34 result, float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);

    result[0][0] = cosine;
    result[0][2] = sine;
    result[1][1] = 1.0f;
    result[2][0] = -sine;
    result[2][2] = cosine;
    result[1][0] = result[0][1] = result[2][1] = result[1][2] = result[0][3] = result[1][3] = result[2][3] = 0.0f;
    return (Matrix34 *)result;
}

// Turns a matrix by an angle in degrees around the x axis of the world. The result is that of PSMTXConcat; nobody uses it.
int RS_mtxRotX(Matrix34 matrix, float degrees)
{
    Matrix34 rotation;
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_X(rotation, sine, cosine);
    return PSMTXConcat(matrix, rotation, matrix);
}

// Turns a matrix by an angle in degrees around the y axis of the world. The result is that of PSMTXConcat; nobody uses it.
int RS_mtxRotY(Matrix34 matrix, float degrees)
{
    Matrix34 rotation;
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_Y(rotation, sine, cosine);
    return PSMTXConcat(matrix, rotation, matrix);
}

// Turns a matrix by an angle in degrees around the z axis of the world. The result is that of PSMTXConcat; nobody uses it.
int RS_mtxRotZ(Matrix34 matrix, float degrees)
{
    Matrix34 rotation;
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_Z(rotation, sine, cosine);
    return PSMTXConcat(matrix, rotation, matrix);
}

// Turns a matrix by an angle in degrees around its own x axis.
int RS_mtxRotLocalX(Matrix34 matrix, float degrees)
{
    Matrix34 rotation;
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_X(rotation, sine, cosine);
    return PSMTXConcat(matrix, matrix, rotation);
}

// Turns a matrix by an angle in degrees around its own y axis.
int RS_mtxRotLocalY(Matrix34 matrix, float degrees)
{
    Matrix34 rotation;
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_Y(rotation, sine, cosine);
    return PSMTXConcat(matrix, matrix, rotation);
}

// Turns a matrix by an angle in degrees around its own z axis.
int RS_mtxRotLocalZ(Matrix34 matrix, float degrees)
{
    Matrix34 rotation;
    float angle = RS_toRadians(degrees);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_Z(rotation, sine, cosine);
    return PSMTXConcat(matrix, matrix, rotation);
}

// Turns a matrix by an angle in radians around the y axis of the world.
int RS_mtxRotYRad(Matrix34 matrix, float angle)
{
    Matrix34 rotation;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_Y(rotation, sine, cosine);
    return PSMTXConcat(matrix, rotation, matrix);
}

// Turns a matrix by an angle in radians around the z axis of the world.
int RS_mtxRotZRad(Matrix34 matrix, float angle)
{
    Matrix34 rotation;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    RS_SET_ROTATION_Z(rotation, sine, cosine);
    return PSMTXConcat(matrix, rotation, matrix);
}

// Whether all three numbers of a vector are valid: none of them is infinite or not a number.
int RS_vec3IsValid(const Vec3 *vector)
{
    if (RS_isInvalid(vector->u.values[0]) || RS_isInvalid(vector->u.values[1]))
        return 0;
    return !RS_isInvalid(vector->u.values[2]);
}

// How far apart two places are.
float RS_vec3Distance(const Vec3 *a, const Vec3 *b)
{
    Vec3 way;
    way.RS_setDifference(*a, *b);
    return RS_vec3Length(&way);
}

// The square of how far apart two places are.
float RS_vec3DistanceSquared(const Vec3 *a, const Vec3 *b)
{
    Vec3 way;
    way.RS_setDifference(*a, *b);
    return way.RS_lengthSquared();
}

// A place between two others: 1 gives a, 0 gives b.
Vec3 *RS_vec3Lerp(Vec3 *result, const Vec3 *a, const Vec3 *b, float t)
{
    float rest = 1.0f - t;
    result->u.values[0] = a->u.values[0] * t + b->u.values[0] * rest;
    result->u.values[1] = a->u.values[1] * t + b->u.values[1] * rest;
    result->u.values[2] = a->u.values[2] * t + b->u.values[2] * rest;
    return result;
}

// Takes a column from a matrix: one of its axes, or its position.
Vec3 *RS_mtxGetColumn(Vec3 *result, int column, Matrix34 matrix)
{
    const MatrixValue &from = *(const MatrixValue *)matrix;

    result->u.values[0] = from.matrix[0][column];
    result->u.values[1] = from.matrix[1][column];
    result->u.values[2] = from.matrix[2][column];
    return result;
}

// Takes the position from a matrix.
Vec3 *RS_mtxGetPosition(Vec3 *result, Matrix34 matrix)
{
    result->u.values[0] = matrix[0][3];
    result->u.values[1] = matrix[1][3];
    result->u.values[2] = matrix[2][3];
    return result;
}

// The cosine of the angle at a corner, between the ways to two other places.
float RS_vec3CornerCosine(const Vec3 *corner, const Vec3 *a, const Vec3 *b)
{
    Vec3 way_a;
    Vec3 way_b;
    way_a.RS_setDifference(*a, *corner);
    way_b.RS_setDifference(*b, *corner);
    fn_8003EEF8(&way_a);
    fn_8003EEF8(&way_b);
    return way_a.RS_dot(way_b);
}

// matrix * vector, with four numbers.
void RS_mtx44MultVec4(Vec4 *result, const float matrix[4][4], const Vec4 *vector)
{
    result->x = matrix[0][0] * vector->x + matrix[0][1] * vector->y + matrix[0][2] * vector->z + matrix[0][3] * vector->w;
    result->y = matrix[1][0] * vector->x + matrix[1][1] * vector->y + matrix[1][2] * vector->z + matrix[1][3] * vector->w;
    result->z = matrix[2][0] * vector->x + matrix[2][1] * vector->y + matrix[2][2] * vector->z + matrix[2][3] * vector->w;
    result->w = matrix[3][0] * vector->x + matrix[3][1] * vector->y + matrix[3][2] * vector->z + matrix[3][3] * vector->w;
}

// matrix * (vector, 1).
void RS_mtx44MultVec3(Vec4 *result, const float matrix[4][4], const Vec3 *vector)
{
    const float *place = vector->u.values;

    result->x = matrix[0][0] * place[0] + matrix[0][1] * place[1] + matrix[0][2] * place[2] + matrix[0][3];
    result->y = matrix[1][0] * place[0] + matrix[1][1] * place[1] + matrix[1][2] * place[2] + matrix[1][3];
    result->z = matrix[2][0] * place[0] + matrix[2][1] * place[1] + matrix[2][2] * place[2] + matrix[2][3];
    result->w = matrix[3][0] * place[0] + matrix[3][1] * place[1] + matrix[3][2] * place[2] + matrix[3][3];
}

// Takes the size out of a matrix, which has to be the same for all axes: they get the length 1. Both may be the same matrix.
Matrix34 *RS_mtxRemoveScale(Matrix34 result, Matrix34 matrix)
{
    MatrixValue &to = *(MatrixValue *)result;
    const MatrixValue &from = *(const MatrixValue *)matrix;
    float scale = 1.0f / RS_sqrt(matrix[0][0] * matrix[0][0] + matrix[1][0] * matrix[1][0] + matrix[2][0] * matrix[2][0]);

    for (int row = 0; row <= 2; row++) {
        for (int column = 0; column < 3; column++)
            to.matrix[row][column] = from.matrix[row][column] * scale;
    }
    if (result != matrix) {
        result[0][3] = matrix[0][3];
        result[1][3] = matrix[1][3];
        result[2][3] = matrix[2][3];
    }
    return (Matrix34 *)result;
}

// How much two spheres overlap: 0 if they don't touch, 1 if the smaller one is inside the other, and in between by how far the smaller one is inside.
float RS_spheresGetOverlap(const Vec3 *a, const Vec3 *b, float radius_a, float radius_b)
{
    float large;
    float small;
    if (radius_a > radius_b) {
        large = radius_a;
        small = radius_b;
    } else {
        large = radius_b;
        small = radius_a;
    }

    float distance = RS_getDistance(a, b);
    float overlap;
    if (distance > large + small)
        overlap = 0.0f;
    else if (distance < large - small)
        overlap = 1.0f;
    else
        overlap = (small - distance + large) * 0.5f / small;
    return overlap;
}

// From 0 to 1 as t goes from 0 to 1, but slowly at both ends.
float RS_smoothStep(float t)
{
    t = RS_clamp(t, 0.0f, 1.0f);
    return t <= 0.5f ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t);
}

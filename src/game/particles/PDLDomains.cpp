// The classes PDLDomainDisc, PDLDomainCylinder, PDLDomainSphere, PDLDomainDirVector and PDLDomainPlane.

class type_info;
#pragma implementation "PDLDomainDisc"
#pragma implementation "PDLDomainCylinder"
#pragma implementation "PDLDomainSphere"
#pragma implementation "PDLDomainDirVector"
#pragma implementation "PDLDomainPlane"
#pragma implementation "PDLDomain"

#include "ai/homing.h"
#include "effects/effect.h"
#include "math/quaternion.h"
#include "math_asm.h"

// Works out the two axes in the plane of a ring from its normal. Also makes the normal's length 1 and puts its two radii in order.
void PDLDomainDisc::RS_updateAxes()
{
    RS_vec3Normalize(&normal);
    if (radius_min > radius_max) {
        float radius = radius_max;
        radius_max = radius_min;
        radius_min = radius;
    }

    // Any vector but the normal itself: the first axis is what is left of it without its part along the normal.
    Vec3 vector;
    vector.RS_set(1.0f, 0.0f, 0.0f);
    if (RS_vec3IsParallel(&vector, &normal))
        vector.RS_set(0.0f, 1.0f, 0.0f);
    float distance = vector.RS_dot(normal);
    axis_a.RS_setBehind(vector, normal, distance);
    RS_vec3Normalize(&axis_a);
    RS_vec3Cross(&axis_b, &normal, &axis_a);
    needs_update = 0;
}

// Turns the y axis by a quaternion that is the product of a turn around the x axis and one around the z axis: the turn around z comes first.
inline void RS_turnUpVector(Vec3 *result, float sine_x, float cosine_x, float sine_z, float cosine_z)
{
    float w = cosine_x * cosine_z;
    float z = cosine_x * sine_z;
    float y = -sine_x * sine_z;
    float x = cosine_z * sine_x;

    result->u.values[0] = w * -z + y * x + y * x - w * z;
    result->u.values[1] = -z * z + (w * w + y * y) - x * x;
    result->u.values[2] = w * x + y * z + w * x + y * z;
}

// Gives a random direction, and returns a random speed. Without outward_from the direction is the y axis, turned around the z axis and then
// around the x axis by random angles. outward_from is a place as seen from the middle, usually where the particle starts: with it the y axis
// leans towards that side, so outwards, by a random angle between angle_x_min and angle_x_max. If that place is exactly above or below the
// middle, the direction is straight up.
float PDLDomainDirVector::RS_getRandomDirection(Vec3 *result, const Vec3 *outward_from)
{
    if (!outward_from) {
        float angle_x;
        float angle_z;
        if (both_ways) {
            angle_x = RS_randRange(angle_x_min, angle_x_max);
            if (RS_randInt() & 1)
                angle_x = -angle_x;
            angle_z = RS_randRange(angle_z_min, angle_z_max);
            if (RS_randInt() & 1)
                angle_z = -angle_z;
        } else {
            angle_x = RS_randRange(angle_x_min, angle_x_max);
            angle_z = RS_randRange(angle_z_min, angle_z_max);
        }

        float sine_x, cosine_x;
        if (angle_x != 0.0f) {
            sine_x = fn_8003DD68(&cosine_x, angle_x * HALF_DEGREE);
        } else {
            sine_x = 0.0f;
            cosine_x = 1.0f;
        }
        float sine_z, cosine_z;
        if (angle_z != 0.0f) {
            sine_z = fn_8003DD68(&cosine_z, angle_z * HALF_DEGREE);
        } else {
            sine_z = 0.0f;
            cosine_z = 1.0f;
        }
        RS_turnUpVector(result, sine_x, cosine_x, sine_z, cosine_z);
    } else {
        Vec3 axis;
        if (RS_vec3Cross(&axis, &y_vector, outward_from)->RS_lengthSquared() > 0.0f) {
            Quaternion rotation;
            RS_quatFromAxisDeg(&rotation, &axis, RS_randRange(angle_x_min, angle_x_max));
            RS_vec3RotateByQuat(result, &y_vector, &rotation);
        } else {
            *result = y_vector;
        }
    }

    float speed;
    if (has_speed_factor)
        speed = RS_randIntRange(speed_factor_min, speed_factor_max) * this->speed;
    else
        speed = this->speed + RS_randFloatMax(speed_range);
    return speed;
}

// Constructor of a ring, in which an effect starts its particles.
PDLDomainDisc::PDLDomainDisc()
{
    center.RS_clear();
    normal.RS_set(0.0f, 1.0f, 0.0f);
    radius_min = 0.0f;
    radius_max = 1.0f;
}

// Sets between which two distances from its middle a ring has its points.
void PDLDomainDisc::RS_setRadius(float radius_min, float radius_max)
{
    this->radius_min = radius_min;
    this->radius_max = radius_max;
}

// Gives a random point of a ring: a random angle and a random distance from its middle, so there are more points near the middle.
void PDLDomainDisc::RS_getRandomPoint(Vec3 *result)
{
    if (needs_update)
        RS_updateAxes();

    float angle = RS_randFloat() * 2.0f * 3.1415927f;
    float radius = RS_randFloat() * (radius_max - radius_min) + radius_min;
    result->RS_setAlong(center, axis_a, radius * RS_cos(angle));
    result->RS_addScaled(axis_b, radius * RS_sin(angle));
}

// Constructor of a cylinder, in which an effect starts its particles.
PDLDomainCylinder::PDLDomainCylinder()
{
    radius_max = 1.0f;
    radius_min = 0.0f;
    height_min = height_max = 0.0f;
}

// Sets between which two distances from its axis a cylinder has its points.
void PDLDomainCylinder::RS_setRadius(float radius_min, float radius_max)
{
    this->radius_min = radius_min;
    this->radius_max = radius_max;
}

// Sets between which two heights a cylinder has its points.
void PDLDomainCylinder::RS_setHeight(float height_min, float height_max)
{
    this->height_min = height_min;
    this->height_max = height_max;
}

// Gives a random point of a cylinder that stands around the y axis.
void PDLDomainCylinder::RS_getRandomPoint(Vec3 *result)
{
    float cosine;

    result->RS_setScaled(y_vector, RS_randRange(height_min, height_max));
    float sine = RS_sinCos(&cosine, RS_randRange(-3.1415927f, 3.1415927f));
    float radius = RS_randRange(radius_min, radius_max);
    result->RS_addScaled(x_vector, radius * sine);
    result->RS_addScaled(z_vector, radius * cosine);
}

// Constructor of random directions for the particles of an effect.
PDLDomainDirVector::PDLDomainDirVector()
{
    angle_x_max = angle_x_min = 0.0f;
    angle_z_max = angle_z_min = 0.0f;
    speed = 1.0f;
    speed_range = 0.0f;
    both_ways = 1;
}

// Sets how far random directions can lean away from the y axis, to both sides.
void PDLDomainDirVector::RS_setAngles(float angle_x_min, float angle_x_max, float angle_z_min, float angle_z_max)
{
    this->angle_x_min = angle_x_min;
    this->angle_x_max = angle_x_max;
    this->angle_z_min = angle_z_min;
    this->angle_z_max = angle_z_max;
    both_ways = 1;
}

// Sets the speed of new particles: speed and up to speed_range more.
void PDLDomainDirVector::RS_setSpeed(float speed, float speed_range)
{
    this->speed = speed;
    this->speed_range = speed_range;
    has_speed_factor = 0;
}

// Sets the speed of new particles: speed times a random whole number.
void PDLDomainDirVector::RS_setSpeedFactor(float speed, int factor_min, int factor_max)
{
    this->speed = speed;
    speed_factor_min = factor_min;
    speed_factor_max = factor_max;
    has_speed_factor = 1;
}

// Gives a new particle a random velocity.
void PDLDomainDirVector::RS_getRandomVelocity(Vec3 *result, const Vec3 *outward_from)
{
    result->RS_scale(RS_getRandomDirection(result, outward_from));
}

// Gives a random direction in 8 bits for each axis and a random speed in 16 bits: see PDLDomainDirVector::RS_getRandomDirection. matrix turns the direction; it may be 0.
// The effects keep numbers in other formats, so the ones that are in use now come back at the end.
float PDLDomainDirVector::RS_getPackedRandomDirection(signed char *x, signed char *y, signed char *z, short *speed, Matrix34 matrix,
                                                      const Vec3 *outward_from)
{
    int old_format_6;
    int old_format_7;
    Vec3 direction;

    RS_REPLACE_PACKED_FORMATS(old_format_6, old_format_7, PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_U16, 6));

    float value = RS_getRandomDirection(&direction, outward_from);

    if (matrix)
        fn_8003E8E0(&direction, matrix, &direction);
    *y = 0; // the next line writes y again, together with x
    RS_STORE_PACKED_PARTS(*x, *z, direction);
    RS_storeShortAt(speed, value);
    RS_RESTORE_PACKED_FORMATS(old_format_6, old_format_7);
    return value;
}

// Constructor of a rectangle, in which an effect starts its particles.
PDLDomainPlane::PDLDomainPlane()
{
    x_min = x_max = z_min = z_max = 0.0f;
}

// Gives a random point of a rectangle.
void PDLDomainPlane::RS_getRandomPoint(Vec3 *result)
{
    float x = RS_randRange(x_min, x_max);
    float z = RS_randRange(z_min, z_max);

    result->RS_set(x, 0.0f, z);
}

// Sets how large a rectangle is.
void PDLDomainPlane::RS_setSize(float x_min, float x_max, float z_min, float z_max)
{
    this->x_min = x_min;
    this->x_max = x_max;
    this->z_min = z_min;
    this->z_max = z_max;
}

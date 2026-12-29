// The class PHYSICScollisionPlane.

class type_info;
#pragma implementation "PHYSICScollisionPlane"

#include "ai/homing.h"
#include "physics/physics.h"

// Whether a box reaches behind the plane: it tries all eight corners.
int PHYSICScollisionPlane::RS_boxIntersects(const Vec3 &low, const Vec3 &high) const
{
    // How far outside a corner may be: always 0.
    float margin = 0.0f;
    if (!is_enabled)
        return 0;
    if (low.RS_dot(normal) + distance < margin)
        return 1;
    if (high.RS_dot(normal) + distance < margin)
        return 1;

    Vec3 corner;
    corner.u.values[0] = low.u.values[0];
    corner.u.values[1] = high.u.values[1];
    corner.u.values[2] = low.u.values[2];
    if (corner.RS_dot(normal) + distance < margin)
        return 1;
    corner.u.values[0] = high.u.values[0];
    if (corner.RS_dot(normal) + distance < margin)
        return 1;
    corner.u.values[1] = low.u.values[1];
    if (corner.RS_dot(normal) + distance < margin)
        return 1;
    corner.u.values[0] = low.u.values[0];
    corner.u.values[1] = low.u.values[1];
    corner.u.values[2] = high.u.values[2];
    if (corner.RS_dot(normal) + distance < margin)
        return 1;
    corner.u.values[0] = high.u.values[0];
    if (corner.RS_dot(normal) + distance < margin)
        return 1;
    corner.u.values[0] = low.u.values[0];
    corner.u.values[1] = high.u.values[1];
    return corner.RS_dot(normal) + distance < margin;
}

// Moves the plane.
void PHYSICScollisionPlane::RS_move(const Vec3 &way)
{
    RS_getPosition().RS_setSum(RS_getPosition(), way);
    RS_setPlane(normal, RS_getPosition());
}

PHYSICScollisionPlane::~PHYSICScollisionPlane()
{
}

// Whether a point is behind the plane, or at most this far in front of it.
int PHYSICScollisionPlane::RS_isPointNear(const Vec3 &point, float margin) const
{
    if (!is_enabled)
        return 0;
    return point.RS_dot(normal) + distance < margin;
}

// Turns the plane.
void PHYSICScollisionPlane::RS_rotate(const Quaternion &rotation)
{
    Vec3 new_normal;
    RS_vec3RotateByQuat(&new_normal, &normal, &rotation);
    RS_vec3Normalize(&new_normal);
    normal = new_normal;
}

void PHYSICScollisionPlane::RS_draw(float seconds)
{
}

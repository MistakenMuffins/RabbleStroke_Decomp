// The class GJKcylinder.

class type_info;
#pragma implementation "GJKcylinder"
#pragma implementation "GJKconvex"

#include "collision/gjk.h"

// The point of an upright cylinder that lies farthest in a direction: on the edge of its top or its bottom.
void GJKcylinder::RS_getSupport(Vec3 &result, const Vec3 &direction) const
{
    float flat_length = RS_sqrt(direction.u.values[0] * direction.u.values[0] + direction.u.values[2] * direction.u.values[2]);

    if (flat_length > GJK_EPSILON) {
        float scale = radius / flat_length;

        result.RS_set(scale * direction.u.values[0], RS_getSide(direction.u.values[1], half_height), scale * direction.u.values[2]);
    } else {
        result.RS_set(0.0f, RS_getSide(direction.u.values[1], half_height), 0.0f);
    }
}

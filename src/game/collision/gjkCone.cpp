// The class GJKcone.

class type_info;
#pragma implementation "GJKcone"
#pragma implementation "GJKconvex"

#include "collision/gjk.h"

// The point of a cone that lies farthest in a direction: its tip if the direction is steeper than its side, else a point on the edge of its bottom.
void GJKcone::RS_getSupport(Vec3 &result, const Vec3 &direction) const
{
    float length = RS_vec3Length(&direction);

    if (direction.u.values[1] > length * sine) {
        result.RS_set(0.0f, half_height, 0.0f);
    } else {
        float flat_length = RS_sqrt(direction.u.values[0] * direction.u.values[0] + direction.u.values[2] * direction.u.values[2]);

        if (flat_length > GJK_EPSILON) {
            float scale = bottom_radius / flat_length;

            result.RS_set(scale * direction.u.values[0], -half_height, scale * direction.u.values[2]);
        } else {
            result.RS_set(0.0f, -half_height, 0.0f);
        }
    }
}

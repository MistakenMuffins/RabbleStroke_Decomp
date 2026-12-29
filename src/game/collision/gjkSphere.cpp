// The class GJKsphere.

class type_info;
#pragma implementation "GJKsphere"
#pragma implementation "GJKconvex"

#include "collision/gjk.h"

// The point of a sphere that lies farthest in a direction. Without a direction it is the middle.
void GJKsphere::RS_getSupport(Vec3 &result, const Vec3 &direction) const
{
    float length = RS_vec3Length(&direction);

    if (length > GJK_EPSILON)
        result.RS_setScaledBy(direction, radius / length);
    else
        result.RS_clear();
}

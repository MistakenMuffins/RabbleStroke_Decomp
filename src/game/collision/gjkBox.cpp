// The class GJKbox.

class type_info;
#pragma implementation "GJKbox"
#pragma implementation "GJKconvex"

#include "collision/gjk.h"

// The corner of a box that lies farthest in a direction.
void GJKbox::RS_getSupport(Vec3 &result, const Vec3 &direction) const
{
    result.u.values[0] = RS_getSide(direction.u.values[0], extents[0]);
    result.u.values[1] = RS_getSide(direction.u.values[1], extents[1]);
    result.u.values[2] = RS_getSide(direction.u.values[2], extents[2]);
}

#ifndef GJK_H
#define GJK_H

#include "math/vector.h"

// Convex shapes that are given by one function only: the point of the shape that lies farthest in a direction. That is all that the distance algorithm of
// Gilbert, Johnson and Keerthi needs. All shapes have their middle at 0 and stand upright.
struct GJKconvex {
    virtual void RS_getSupport(Vec3 &result, const Vec3 &direction) const = 0;
};

// The farther side of two that are equally far from the middle.
inline float RS_getSide(float direction, float extent)
{
    return direction < 0.0f ? -extent : extent;
}

struct GJKbox : GJKconvex {
    float extents[3]; // from the middle to the sides

    virtual void RS_getSupport(Vec3 &result, const Vec3 &direction) const NAMED(GJKbox__RS_getSupport);
};

struct GJKcone : GJKconvex {
    float bottom_radius;
    float half_height;
    float sine; // of the angle between the axis and the side

    virtual void RS_getSupport(Vec3 &result, const Vec3 &direction) const NAMED(GJKcone__RS_getSupport);
};

struct GJKcylinder : GJKconvex {
    float radius;
    float half_height;

    virtual void RS_getSupport(Vec3 &result, const Vec3 &direction) const NAMED(GJKcylinder__RS_getSupport);
};

struct GJKsphere : GJKconvex {
    float radius;

    virtual void RS_getSupport(Vec3 &result, const Vec3 &direction) const NAMED(GJKsphere__RS_getSupport);
};

#define GJK_EPSILON 1e-06f // a length below this counts as 0

#endif

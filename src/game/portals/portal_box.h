#ifndef PORTAL_BOX_H
#define PORTAL_BOX_H

// What portals.h and the functions that work with it both need: a box, and a curve.

#include "math/vector.h"

// A box that can be turned.
struct PortalBox {
    Vec3 axes[3];
    Vec3 half_size;
    Vec3 center;
};

extern "C" {

Vec3 *RS_vec3CatmullRom(Vec3 *result, const Vec3 *points, float part); // a place on a curve through four points, between the second and the third
int RS_boxesOverlap(const PortalBox *a, const PortalBox *b); // whether two boxes touch

}

#endif

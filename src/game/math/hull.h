#ifndef HULL_H
#define HULL_H

// Shapes on the map: the outline around some points, and the planes of a box or a pyramid. The landscape finds out with them what the camera sees.

#include "math/vector.h"
#include "graphics/view.h"

#define MAX_HULL_POINTS 8

// What RS_hullFromPoints writes to ends: where the two sides of the outline start and end. Side B is walked backwards.
enum { SIDE_A_START = 0, SIDE_B_START = 1, SIDE_A_END = 2, SIDE_B_END = 3 };

// Two planes, each as height + slope_x * x + slope_z * z.
struct TwoPlanes {
    float height[2];
    float slope_x[2];
    float slope_z[2];
};

extern "C" {

int RS_hullTurnsToSide(const Vec3 *points); // whether the way through these three points turns to one side, seen from above
void RS_mapPlanesAdd(const Vec3 *side_a, const Vec3 *side_b, const Vec3 *corner, int count, int x, int z, int *down_count, int *up_count, float *heights,
    float *slopes_x, float *slopes_z); // one of the planes that RS_mapPlanesFromShape (see view.h) works out
void RS_mapPlanesFindTop(TwoPlanes *result, const Vec3 *normals, const float *distances); // the two of five planes that look up the most

}

#endif

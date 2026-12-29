#ifndef EDGE_RAY_H
#define EDGE_RAY_H

// For something with a radius that moves along a line and may hit the edges of a polygon (RS_sweepHitsPolygonEdges) or of a triangle of the ground (RS_sweepHitsTriangleEdges).

#include "math_asm.h"
#include "models/model.h"

// Whether a ball reaches an edge, once it is known that it reaches the line that the edge lies on. from_start: from the edge's start to the middle of the
// ball. along: how far along the edge the middle is; edge_length: how long the edge is.
inline int RS_reachesEdge(const Vec3 &place, const Vec3 &from_start, const Vec3 &end, float along, float edge_length, float radius, float radius_squared)
{
    int reaches = 1;

    if (along > edge_length || along < 0.0f) {
        if (along < -radius) {
            reaches = 0;
        } else if (along > edge_length + radius) {
            reaches = 0;
        } else {
            Vec3 from_end;

            from_end.RS_setDifference(place, end);
            if (from_start.RS_lengthSquared() > radius_squared && from_end.RS_lengthSquared() > radius_squared)
                reaches = 0;
        }
    }
    return reaches;
}

#endif

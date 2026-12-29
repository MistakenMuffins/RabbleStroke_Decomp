// The class PHYSICSforceATAT.

class type_info;
#pragma implementation "PHYSICSforceATAT"

#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"

enum { ATTACH_POINT_COUNT = 8 };

// Pulls the cable to the legs of the AT-AT: each particle goes towards the nearest of the lines from one point for the cable to the next.
void PHYSICSforceATAT::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                                const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
    if (object_handle == NO_HANDLE)
        return;
    WObject *object = RS_handleResolve(object_handle);
    if (!object)
        return;
    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
    if (!target)
        return;

    Vec3 points[ATTACH_POINT_COUNT];
    Vec3 ways[ATTACH_POINT_COUNT]; // from each point to the next
    for (int i = 0; i < target->RS_getTowPointCount(); i++) {
        target->RS_getTowPoint(i, &points[i]);
        if (i > 0)
            ways[i - 1].RS_setDifference(points[i], points[i - 1]);
    }
    // BUG: the way from the last point to the first is the wrong way round, so that line goes away from the first one
    ways[ATTACH_POINT_COUNT - 1].RS_setDifference(points[ATTACH_POINT_COUNT - 1], points[0]);

    int nearest = -1;
    float nearest_distance = 1e37f;
    float nearest_along = 0.0f;
    for (unsigned int i = 0; i < other_forces.count; i++) {
        if (masses[i].u.values[0] != 0.0f) {
            nearest_distance = 1e37f;
            nearest = -1;
            nearest_along = 0.0f;
            for (int j = 0; j < ATTACH_POINT_COUNT; j++) {
                float along;
                float distance = RS_physicsDistanceToSegment(positions[i], points[j], ways[j], &along);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = j;
                    nearest_along = along;
                }
            }
            if (nearest != -1) {
                if (object_handle == NO_HANDLE)
                    object = 0;

                Vec3 direction;
                direction.RS_setAlong(points[nearest], ways[nearest], nearest_along);
                direction.RS_subtract(positions[i]);
                RS_vec3Normalize(&direction);
                other_forces[i].u.values[0] += direction.u.values[0] * masses[i].u.values[0];
                other_forces[i].u.values[1] += direction.u.values[1] * masses[i].u.values[1];
                other_forces[i].u.values[2] += direction.u.values[2] * masses[i].u.values[2];
            }
        }
    }
}

PHYSICSforceATAT::~PHYSICSforceATAT()
{
}

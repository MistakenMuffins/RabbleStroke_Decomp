#ifndef EFFECT_VISIBILITY_H
#define EFFECT_VISIBILITY_H

// Whether an effect can be seen; for RS_fxBoundsAreSeen and RS_fxBoundsAreSeenAt.

#include "effects/effect.h"
#include "graphics/view.h"

// Whether any view sees a sphere and one of the rooms that it is in, and the nearest camera is not farther away than max_distance (0: that doesn't matter).
// A sphere without a size counts as seen at any distance.
// BUG: the nearest camera is looked for in all views, so it can be that of a view that does not see the sphere.
inline int RS_isSeen(const Sphere &sphere, float max_distance)
{
    int is_seen = 0;

    if (sphere.radius > 0.0f) {
        int view_count = RS_viewGetCount();

        for (int i = 0; i < view_count; i++) {
            if (RS_isSphereInView(sphere, RS_viewGet(i)->camera->planes)) {
                is_seen = 1;
                if (max_distance > 0.0f)
                    is_seen = RS_camerasGetNearestZoomedDistanceSquared(&sphere.center) <= max_distance * max_distance;
                break;
            }
        }
    } else {
        is_seen = 1;
    }

    if (is_seen)
        is_seen = RS_sphereIsInSeenRoom(&sphere);
    return is_seen;
}

#endif

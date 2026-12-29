#ifndef LAMP_H
#define LAMP_H

// The lamp of the AT-PT and of the gun on the front of an APC.

#include "characters/character.h"
#include "graphics/view.h"

// Lights up what is ahead of the object, if a view shows it or what is near it.
inline void RS_addLampLight(R3Object *object, const Color *color)
{
    Sphere sphere;
    unsigned int view;

    RS_modelInstanceGetWorldSphere(&object->transform, object->model_handle, &sphere);
    for (view = 0; view < RS_viewGetCount(); view++)
        if (RS_sphereInView(&sphere.center, 100.0f, &RS_viewGet(view)->camera->planes))
            break;
    if (view != RS_viewGetCount()) {
        Vec3 position;

        position.RS_setAlong(object->transform.position, object->transform.rotation[2], 6.5f);
        position.RS_addScaled(object->transform.rotation[1], 5.5f);
        RS_lightAddPoint(level_light_sets, 0, color, &position, 32.0f, 255);
    }
}

#endif

#include "graphics/view.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "shading/shadow.h"

// Gives a model instance a shadow (a ModelShade) in this frame, unless it is too far away or out of view. The scale is for the radius of its sphere.
// shadow_flags (SHADOW_...) say how.
void RS_modelInstanceCastShadow(int model_handle, Matrix34 matrix, float scale)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        int visible = RS_modelInstanceIsInView(model_handle, matrix);
        Sphere *sphere = RS_modelInstanceGetSphere(matrix, instance, 0);
        float radius = sphere->radius * scale;
        GroundHit ground;
        unsigned char ground_alpha;
        float size;
        float distance;

        if (instance->shadow_flags & SHADOW_NO_GROUND_SEARCH) {
            distance = 1.0f;
            ground_alpha = 0;
            size = radius;
        } else {
            distance = RS_shadowFindGround(sphere, radius, &ground, &size, &ground_alpha);
        }

        int has_ground = distance < 1.0f;

        if (visible || has_ground) {
            int flags = 0;
            const float (*view)[4] = current_view->camera->view_matrix[1];
            float depth = -(view[2][0] * sphere->center.u.values[0] + view[2][1] * sphere->center.u.values[1]
                + view[2][2] * sphere->center.u.values[2] + view[2][3]) - instance->model->sphere.radius;
            float limit = RS_clamp(radius * 0.125f, 1.0f, 15.0f) * 125.0f;

            if (depth < limit || has_ground) {
                if (depth >= limit * 0.5f && (distance > 0.4f || !has_ground))
                    flags = SHADE_IS_SMALL;
                if (instance->shadow_flags & SHADOW_SMALL_PICTURE)
                    flags |= SHADE_IS_SMALL;
                if (instance->shadow_flags & SHADOW_LARGE_PICTURE)
                    flags &= ~SHADE_IS_SMALL;

                int alpha;

                if (!(instance->shadow_flags & SHADOW_ONLY_ON_GROUND)) {
                    float part = RS_clamp(depth / limit, 0.0f, 1.0f);
                    float visibility;

                    if (part > 0.9f)
                        visibility = RS_clamp(1.0f - (part - 0.9f) * 10.0f, 0.0f, 1.0f);
                    else
                        visibility = 1.0f;
                    alpha = (unsigned char)(visibility * 255.0f);
                } else {
                    alpha = 0;
                }
                if (alpha + ground_alpha != 0) {
                    int has_back = instance->shadow_flags >> 6 & 1;
                    int is_blurred = instance->shadow_flags >> 11 & 1;

                    if (instance->shadow_flags & SHADOW_NEARER)
                        distance -= 0.25f;
                    if (instance->shadow_flags & SHADOW_LARGE_PICTURE)
                        distance = 0.0f;
                    RS_modelShadeUse(instance, matrix, flags, sphere, distance, radius, has_ground ? &ground.position : 0, size,
                        ground_alpha, alpha, has_back, is_blurred);
                    return;
                }
            }
        }
        instance->shade = 0;
    }
}

// Sets how the shadow of a model instance is drawn: see SHADOW_...
void RS_modelInstanceSetShadowFlags(int model_handle, int flags)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance)
        instance->shadow_flags = flags;
}

void RS_modelInstanceClearShadow(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        instance->shadow_flags = 0;
        instance->shade = 0;
    }
}

// Remembers which shadow is drawn on the objects from now on, and the ground that goes with it.
void RS_modelShadeSetCurrent(const Sphere *ground, ModelShade *shade)
{
    current_shade_ground = ground;
    current_shade = shade;
}

// Where on the ground, and how large there, the shadow is that is drawn on the objects now, see RS_modelShadeSetCurrent.
const Sphere *RS_modelShadeGetCurrentGround()
{
    return current_shade_ground;
}

// The shadow that is drawn on the objects now, or 0, see RS_modelShadeSetCurrent.
ModelShade *RS_modelShadeGetCurrent()
{
    return current_shade;
}

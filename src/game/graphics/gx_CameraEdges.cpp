#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "shading/light_set.h"

// The edges of what stands between the camera and the light glow: sets how much for the second light set. Seen from above, they glow most (64) when the
// two directions are opposite and not at all when they are the same; half as much if one of them is straight up or down.
void RS_renderingComputeDynamicRimLighting(const Vec3 *light_direction, const Vec3 *view_direction)
{
    Vec3 light = *light_direction;
    Vec3 view = *view_direction;
    LightSet *set = RS_lightSetGet(1);
    float squares = (light.u.values[0] * light.u.values[0] + light.u.values[2] * light.u.values[2])
        * (view.u.values[0] * view.u.values[0] + view.u.values[2] * view.u.values[2]);
    float glow; // first the cosine of the angle between the two, then 0 to 1

    if (squares > 0.0f) {
        float lengths = RS_estimateSqrt(squares);

        glow = (light.u.values[0] * view.u.values[0] + light.u.values[2] * view.u.values[2]) / lengths;
    } else {
        glow = 0.0f;
    }
    glow = glow * 0.5f + 0.5f;
    glow = 1.0f - RS_clamp(glow, 0.0f, 1.0f);
    set->maps->settings.rim_intensity = (unsigned char)(glow * 64.0f);
}

// A factor for a large thing that rises with its distance from the camera: 1 up to distance, then more and more, and 1 + increase from distance + range on.
float RS_boxDistanceFactor(Matrix34 matrix, float distance, float range, float increase, const BoundingBox *box)
{
    return RS_clamp(RS_boxDistanceToCamera(matrix, box) - distance, 0.0f, range) / range * increase + 1.0f;
}

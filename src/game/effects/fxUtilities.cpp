#include "effects/effect.h"
#include "effects/fx.h"
#include "effects/vfx_color.h"
#include "graphics/view.h"
#include "models/model.h"

// Blends two colors.
Color *RS_colourLerp(Color *result, const Color *a, const Color *b, float t)
{
    return RS_blendColors(result, a, b, t);
}

// Gives the color at a place of a row of colors.
Color *RS_fxColorRowGet(Color *result, const Color *colors, int count, int is_ring, float place)
{
    int index = (int)place;

    return RS_fxColorRowBlend(result, colors, count, is_ring, index, RS_remainder(place, 1.0f));
}

// Returns whether an effect is worth drawing: whether its sphere is seen in any view and is not too far away.
int RS_fxIsSphereVisible(const Vec3 *place, float radius, float max_distance)
{
    int is_visible = 0;
    int count = RS_viewGetCount();

    for (int i = 0; i < count; i++) {
        if (RS_sphereInView(place, radius, &RS_viewGet(i)->camera->planes)) {
            is_visible = 1;
            break;
        }
    }
    if (is_visible && RS_camerasGetNearestZoomedDistanceSquared(place) > max_distance * max_distance)
        is_visible = 0;
    return is_visible;
}

// Gives the bounding volumes of the part of a model with this name.
PlacedVolume *RS_fxModelNamedPartVolumes(int *box_count, int *sphere_count, float *total_volume, const Transform *place, int model_instance,
    const char *part_name, float min_volume)
{
    int index;

    if (part_name && *part_name && RS_modelInstanceFindNode(&index, model_instance, part_name, NODE_MATRIX_ARRAY))
        return RS_fxModelPartVolumes(box_count, sphere_count, total_volume, place, model_instance, index + 1, min_volume);
    *sphere_count = 0;
    *box_count = 0;
    *total_volume = 0.0f;
    return 0;
}

// Changes a color at random.
void RS_fxColorRandomize(Color *color, float hue, float saturation, float brightness)
{
    RS_fxColorRandomizeRange(color, hue, -saturation, saturation, -brightness, brightness);
}

// The height that effects use as the lowest one where the ground does not matter.
float RS_fxGetLowestHeight()
{
    return -10000.0f;
}

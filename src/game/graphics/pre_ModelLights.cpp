#include "graphics/impostors.h"
#include "graphics/view.h"
#include "levels/level.h"
#include "models/model.h"
#include "shading/light_set.h"

// Lights a model with one or two lights of its own, which shine from very far away, until RS_sidePicturesRestoreLights. materials: if they have bump maps, the pictures of
// the light are made for these lights, too; can be 0.
void RS_sidePicturesSetLights(MaterialList *materials, Matrix34 view_matrix, const LightColor *ambient_color, unsigned int light_count,
                              const Color *colors, const Vec3 *directions)
{
    Vec3 view_direction;
    LightObject lights[2];

    if (materials && materials->flags & MATERIALS_ANY_BUMPS) {
        LightSet *light_set = RS_lightSetGet(1);

        if (light_set->maps) {
            Matrix34 turned;
            Matrix34 light_matrix;

            RS_lightSetMapsSetLights(light_set->maps, 0, (Matrix34 *)view_matrix, &light_set->light_matrix, light_count, colors, directions);
            RS_mtxFromRotX(turned, 90.0f);
            RS_mtxFromZAxis(light_matrix, directions);
            PSMTXConcat(light_matrix, light_matrix, turned);
            RS_mtxInverse(light_set->light_matrix, light_matrix);
            RS_materialPrepareDraw(materials->flags);
        }
    }

    saved_ambient_color = current_light_set->ambient_color;
    saved_light_directions[0] = current_light_set->direction;
    saved_light_directions[1] = current_light_set->view_direction;
    RS_lightSetSetAmbientColor(1, ambient_color);
    for (unsigned int i = 0; i < light_count; i++) {
        fn_8003E8E0(&view_direction, view_matrix, &directions[i]);
        view_direction.RS_scale(-10000000000.0f);
        fn_7F639344(&lights[i], view_direction.u.values[0], view_direction.u.values[1], view_direction.u.values[2]);
        fn_7F6390E4(&lights[i], 0.0f, SPOT_OFF);
        fn_7F639274(&lights[i], 0.0f, 0.0f, DISTANCE_OFF);
        fn_7F639370(&lights[i], colors[i]);
    }
    RS_lightsUseOnly(&lights[0], light_count == 2 ? &lights[1] : 0);

    current_light_set->direction = directions[0];
    fn_8003E8E0(&view_direction, view_matrix, directions);
    current_light_set->view_direction = view_direction;
    are_side_picture_lights_set = 1;
}

// Gives the light set back what RS_sidePicturesSetLights changed.
void RS_sidePicturesRestoreLights()
{
    RS_lightSetSetAmbientColor(1, &saved_ambient_color);
    current_light_set->direction = saved_light_directions[0];
    current_light_set->view_direction = saved_light_directions[1];
    RS_lightSetsRedrawMaps();
    are_side_picture_lights_set = 0;
}

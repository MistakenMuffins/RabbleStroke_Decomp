#include "effects/marks.h"
#include "graphics/view.h"
#include "landscape/landscape.h"
#include "landscape/water.h"
#include "objects/object_table.h"
#include "shading/layered_fog.h"
#include "shading/model_picture.h"
#include "shading/tev.h"

// Draws the reflections of the models in the water, those that are for this view: for each one the water around the model once more, with the picture of the
// reflection on it.
void RS_landscapeDrawReflections()
{
    RS_landscapeSetupDraw(LANDSCAPE_DRAW_REFLECTIONS);

    int view = current_view_number;
    int fog_mask = RS_layeredFogObjectMask(0, RS_landscapeGetWaterHeight(), 1.0f);
    Material material;

    RS_memClear(&material, sizeof(material));
    material.kind = MATERIAL_KIND_WATER_REFLECTION;
    material.flags = MATERIAL_UNLIT | MATERIAL_BLENDED | MATERIAL_HAS_VERTEX_ALPHA;
    material.color.r = 255;
    material.color.g = 255;
    material.color.b = 255;
    material.color.a = 255;
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&material, &render_state->white, 1, 0, 0, 1, 0.0f, fog_mask);
    RS_gfxSetDepth(PASSES_IF_EQUAL, 0); // only where the depth is the same: the water has been drawn already

    LandscapePicture *entry = current_landscape->pictures;
    int has_matrices = 0; // only cells in view need them, and none of those is drawn here

    for (unsigned int i = 0; i < current_landscape->picture_count; i++, entry++) {
        if (entry->picture->view == view) {
            RS_modelReflectionSetupDraw(entry->picture);
            RS_landscapeDrawArea(&entry->area, &has_matrices, LANDSCAPE_UNK_20000 | LANDSCAPE_CELL_SHOWS_WATER);
        }
    }
}

// Keeps the reflection of a model for RS_landscapeDrawReflections, if there is room for it. place, radius: a circle around what it shows.
void RS_landscapeAddReflection(const Vec3 *place, float radius, ModelPicture *picture)
{
    if (current_landscape->picture_count < MAX_LANDSCAPE_PICTURES) {
        LandscapePicture *entry = &current_landscape->pictures[current_landscape->picture_count++];

        entry->picture = picture;
        RS_landscapeAreaSetFromCircle(&entry->area, place, radius);
    }
}

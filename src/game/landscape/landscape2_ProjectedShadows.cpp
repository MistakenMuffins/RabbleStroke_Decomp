#include "effects/marks.h"
#include "graphics/view.h"
#include "landscape/landscape.h"
#include "shading/layered_fog.h"
#include "shading/shadow.h"
#include "shading/tev.h"

// Draws the shadows of the models on the ground. It goes through them once for each mixture of the two layers of fog, so that those which need the same come
// one after the other.
void RS_landscapeDrawShadows()
{
    unsigned int mask_count = 4; // none of the layers of fog, the first, the second, or both

    RS_landscapeSetupDraw(LANDSCAPE_DRAW_MARKS);

    int has_matrices = 0;
    Material *material = &shadow_textures->material;

    RS_materialPrepareDraw(0);
    RS_shadowLightBegin();

    int view = current_view_number;

    if (!current_layered_fog->flags)
        mask_count = 1;
    for (unsigned char fog_mask = 0; fog_mask < mask_count; fog_mask++) {
        LandscapeShade *entry = current_landscape->shades;

        for (unsigned int i = 0; i < current_landscape->shade_count; i++, entry++) {
            if (entry->shade->ground_alpha[view]) {
                float middle_height;
                float half_height;

                RS_landscapeAreaGetHeights(&middle_height, &half_height, &entry->area);
                if (fog_mask == RS_layeredFogObjectMask(0, middle_height, half_height)) {
                    RS_materialSetupDraw(material, &material->color, 0, entry->shade, 0, 1, 0.0f, fog_mask);
                    RS_gfxSetDepth(PASSES_IF_EQUAL, 0); // only where the depth is the same: the ground has been drawn already
                    RS_landscapeDrawArea(&entry->area, &has_matrices, LANDSCAPE_TWO_INDICES | LANDSCAPE_CELL_IN_VIEW);
                }
            }
        }
    }
    RS_shadowLightEnd();
}

// Keeps the shadow of a model for RS_landscapeDrawShadows, if there is room for it. center, radius: a circle around where it falls.
void RS_landscapeAddShadow(const Vec3 *center, float radius, ModelShade *shade)
{
    if (current_landscape->shade_count < MAX_LANDSCAPE_SHADES) {
        LandscapeShade *entry = &current_landscape->shades[current_landscape->shade_count++];

        entry->shade = shade;
        RS_landscapeAreaSetFromCircle(&entry->area, center, radius);
    }
}

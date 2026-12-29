#include "ai/homing.h"
#include "common.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/ground_shading.h"
#include "landscape/landscape.h"
#include "math_asm.h"
#include "shading/tev.h"
#include "tiles/tile_map.h"
#include "graphics_numbers.h"

// Sets up drawing from the vertices of the ground: the matrices, and where the graphics chip finds each part of a vertex. mode: LANDSCAPE_DRAW_...
void RS_landscapeSetupDraw(int mode)
{
    ViewCamera *camera = current_view->camera;
    Matrix34 matrix;

    PSMTXConcat(matrix, camera->view_matrix[0], current_landscape->data->vertices_to_world);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);

    if (mode == LANDSCAPE_DRAW_GROUND) {
        float scale = RS_landscapeGetBumpScale(camera);
        MatrixValue normals = *(MatrixValue *)camera->view_matrix[0];

        RS_setPosition(normals.matrix, zero_vector);
        if (current_landscape->textures->RS_hasBumps())
            RS_groundTexturesMakeBumpMatrix(current_landscape->textures, scale, 0);
        if (current_landscape->textures->RS_hasEmboss())
            fn_8003ED14(normals.matrix, current_landscape->settings->details.emboss_depth * scale);
        GXLoadNrmMtxImm(normals.matrix, POSITION_MATRIX_0);
        if (current_landscape->textures->RS_hasEmboss())
            RS_gfxLoadBumpAxes(127);
    } else if (mode == LANDSCAPE_DRAW_MARKS || mode == LANDSCAPE_DRAW_REFLECTIONS) {
        MatrixValue normals = *(MatrixValue *)camera->view_matrix[0];

        RS_setPosition(normals.matrix, zero_vector);
        GXLoadNrmMtxImm(normals.matrix, POSITION_MATRIX_0);
    }

    RS_gfxSetCullMode(HIDE_FRONT_SIDES);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S16, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_S8, 6);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_1, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);

    LandscapeVertex *vertices = current_landscape->vertices;

    // The colors begin inside of the position: only their last part counts, the alpha. It is the blend for the first one, and the shade for the second one.
    fn_7F637410(ATTRIBUTE_POSITION, vertices->x, sizeof(LandscapeVertex));
    fn_7F637410(ATTRIBUTE_COLOR_0, vertices->z, sizeof(LandscapeVertex));
    fn_7F637410(ATTRIBUTE_COLOR_1, &vertices->y[1], sizeof(LandscapeVertex));
    fn_7F637410(ATTRIBUTE_NORMAL, vertices->normal, sizeof(LandscapeVertex));

    switch (mode) {
    case LANDSCAPE_DRAW_GROUND:
    case LANDSCAPE_DRAW_WATER:
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_COLOR_1, STORED_AS_INDEX_16);
        break;
    case LANDSCAPE_DRAW_MARKS:
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_AS_INDEX_16);
        break;
    case LANDSCAPE_DRAW_REFLECTIONS:
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_AS_INDEX_16);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_AS_INDEX_16);
        break;
    case LANDSCAPE_DRAW_COVER:
        fn_7F637410(ATTRIBUTE_COLOR_0, &vertices->y[1], sizeof(LandscapeVertex)); // the shade for both colors
    case LANDSCAPE_DRAW_COVER_AFTER_Z_PASS:
        fn_7F637410(ATTRIBUTE_COLOR_1, &vertices->y[1], sizeof(LandscapeVertex));
        break;
    }
}

// How strong the bumps of the ground are drawn: at least 0.8, and more the further away the ground is that lies ahead of the camera. Looks along nine
// lines: straight ahead, further down and even further down, each one also 20 degrees to the left and to the right.
float RS_landscapeGetBumpScale(const ViewCamera *camera)
{
    float nearest = 1e37f;

    for (int i = 0; i <= 2; i++) {
        for (int side = -1; side <= 1; side++) {
            Vec3 direction;
            Quaternion rotation;
            GroundHit hit;

            RS_quatFromAxisDeg(&rotation, &camera->up[0], side * 20.0f);
            RS_vec3RotateByQuat(&direction, &camera->forward[0], &rotation);

            float scale = 1.0f - i * 0.2f;

            direction.u.values[0] *= scale;
            direction.u.values[1] = scale * direction.u.values[1] + (scale - 1.0f);
            direction.u.values[2] *= scale;
            if (RS_rayHitsLandscape(&camera->draw_position, &direction, 60.0f, RAY_LANDSCAPE, &hit) && hit.distance < nearest)
                nearest = hit.distance;
        }
    }

    float part = RS_clamp(nearest - 17.5f, 0.0f, 40.0f) / 40.0f;

    return part * current_landscape->settings->details.emboss_distance_depth_scale + 0.8f;
}

// A light that is added to a frame: marks the cells of the ground that it may reach, in all views that are drawn now. RS_landscapeSetCellLights turns the
// lights on for them.
void RS_landscapeAddLight(const Vec3 *center, float radius)
{
    unsigned int view_count = RS_viewGetCount();

    for (unsigned char grid_index = 0; grid_index <= 1; grid_index++) {
        if (!current_landscape->views->grids[grid_index])
            continue;

        LandscapeGrid *grid = &current_landscape->data->grids[grid_index];
        Vec3 place;

        PSMTXMultVec(&place, grid->world_to_map, center);

        float reach = radius * grid->scale;
        int left = (short)(place.u.values[0] - reach);
        int top = (short)(place.u.values[2] - reach);
        int right = (short)(place.u.values[0] + reach);
        int bottom = (short)(place.u.values[2] + reach);

        for (unsigned int i = 0; i < view_count; i++) {
            if (current_landscape->visible_views >> i & 1) {
                LandscapeViewGrid *view_grid = current_landscape->views[i].grids[grid_index];
                int first_column = MAX(left, view_grid->left);
                int first_row = MAX(top, view_grid->top);
                int last_column = MIN(right, view_grid->right);
                int last_row = MIN(bottom, view_grid->bottom);

                for (int row = first_row; row <= last_row; row++) {
                    for (int column = first_column; column <= last_column; column++)
                        view_grid->RS_getCell(column, row)->flags |= LANDSCAPE_CELL_HAS_LIGHTS;
                }
            }
        }
    }
}

// Turns the lights on that reach a cell of the ground: a ball around the cell, from its lowest to its highest place. If none does, only those stay on that
// shine on everything.
void RS_landscapeSetCellLights(const LandscapeCellDraw *cell, int grid_index, int column, int row)
{
    if (cell->flags & LANDSCAPE_CELL_HAS_LIGHTS) {
        const LandscapeMap *map = current_landscape->data->map;
        LandscapeCellHeights *heights = map->RS_getHeights(map->width, grid_index, column, row);
        Vec3 place;
        Vec3 center;
        LandscapeGrid *grid = &current_landscape->data->grids[grid_index];

        center.u.values[0] = column + 0.5f;
        center.u.values[2] = row + 0.5f;
        center.u.values[1] = (heights->low + heights->high) * 0.5f;
        PSMTXMultVec(&place, grid->map_to_world, &center);

        float half_range = current_landscape->data->height_range * 0.5f;
        float half_height = (heights->high - heights->low) * half_range * (1.0f / 256.0f);
        float half_width = grid->cell_size * 0.5f;

        RS_lightsUseForSphere(&place, 1, RS_estimateSqrt(2.0f * half_width * half_width + half_height * half_height));
        current_landscape->has_lights_on = 1;
    } else if (current_landscape->has_lights_on) {
        RS_lightsUseGlobal();
        current_landscape->has_lights_on = 0;
    }
}

// Before the cells are drawn: the lights may still be set up for something else, so the first cell has to set them, even if none of them reaches it.
void RS_landscapeResetCellLights()
{
    current_landscape->has_lights_on = 1;
}

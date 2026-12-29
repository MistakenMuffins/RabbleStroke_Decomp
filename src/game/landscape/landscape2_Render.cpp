#include "arcade/arcade.h"
#include "collision/height_ray.h"
#include "common.h"
#include "effects/effect.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/ground_shading.h"
#include "landscape/landscape.h"
#include "landscape/water.h"
#include "landscape/water_shader.h"
#include "levels/level.h"
#include "math_asm.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// A mask lies on one cell, from the middle of its first pixel to the middle of its last one. It is 32 pixels wide.
#define MASK_PART (31.0f / 32.0f)
#define MASK_BORDER (0.5f / 32.0f)

// Numbers that no mask, row or grid has: for RS_landscapeDrawCells, which only sends what has changed.
#define NO_MASK 0x8000
#define NO_ROW -0x8000
#define NO_GRID 2

// What the graphics chip gets to load rows of a matrix into its memory: how many numbers less 1, then the place of the first one. Each row has four.
#define LOAD_MASK_MATRIX_ROWS(count) (((count) * 4 - 1) << 16 | TEXTURE_MATRIX_4 * 4)

// Once a frame: notes where the cameras are, lets the ground around them be read, and works out which cells each view sees. The shadows and reflections of the
// frame before are forgotten.
void RS_landscapeUpdateViews(int views)
{
    if (!current_landscape)
        return;

    RS_landscapeSetDrawnViews(views);
    current_landscape->shade_count = 0;
    current_landscape->picture_count = 0;

    unsigned int count = RS_viewGetCount();

    for (unsigned int i = 0; i < count; i++) {
        current_landscape->old_eyes[i] = current_landscape->eyes[i];
        current_landscape->eyes[i] = RS_viewGet(i)->camera->position;
        RS_landscapeCacheUpdate(i, &current_landscape->eyes[i]);
        fn_7F3534EC(i);
        if (current_landscape->visible_views >> i & 1)
            RS_landscapeViewFindCells(i, current_landscape->data->tile_count, 0, 1);
    }
}

// Tells the water how near the cameras are to it and how fast they move, for its waves. If the level has no ground, the water counts as near, and the cameras
// as standing still.
void RS_landscapeWaterUpdateWaves()
{
    if (!current_landscape) {
        if (water_shader)
            RS_waterShaderUpdateWaves(water_shader, 1, 0.0f, 0.0f);
    } else if (current_landscape->data->water_count == 1 && current_landscape->visible_views) {
        unsigned int count = RS_viewGetCount();
        int is_visible = 0;
        float distance = 1e37f;
        float speed = 1e37f;

        for (unsigned int i = 0; i < count; i++) {
            Vec3 way;

            // The way since the frame before, times the length of a frame. For a real speed it would have to be divided by that.
            way.RS_setScaledDifference(current_landscape->eyes[i], current_landscape->old_eyes[i], retrace_seconds);
            way.u.values[1] = 0.0f;
            // BUG: looks at the first view each time, instead of view i.
            is_visible = is_visible || current_landscape->views->is_water_visible || current_landscape->is_water_visible;
            distance = MIN(distance, current_landscape->views->water_distance);
            speed = MIN(speed, RS_vec3Length(&way));
        }

        float part = distance / current_landscape->settings->lod[LANDSCAPE_LOD_COUNT - 1]; // of the way to where the ground ends
        if (current_landscape->is_water_visible) {
            part = 0.0f;
            current_landscape->is_water_visible = 0;
        }
        RS_waterShaderUpdateWaves(current_landscape->water, is_visible, part, speed);
    }
}

// Works out which color the ground of the level has at a position, for the dust and smoke that comes from it: takes the first
// color of the texture of the tile's first material and lights it. Returns whether it found one; otherwise the color is the last one it found.
int RS_landscapeSampleColor(Color *color, const Vec3 *position)
{
    *color = last_landscape_color;

    if (!current_landscape)
        return 0;

    LandscapeData *data = current_landscape->data;
    LandscapeMap *map = data->map;
    Vec3 place;

    PSMTXMultVec(&place, data->grids[1].world_to_map, position);

    short x = (short)place.u.values[0];
    short y = (short)place.u.values[2];

    if (x < 0 || y < 0 || x >= map->width || y >= map->height)
        return 0;

    int tile_index = map->cells[x + y * map->width].tile;
    LandscapeMaterial *material = &data->materials[data->tiles[tile_index].material];
    LandscapeTexture *entry = &data->textures[material->texture];
    TextureObject *texture = &entry->object;

    if (GXGetTexObjFmt(texture) != GX_TF_CMPR)
        return 0;

    // Each block of a compressed texture starts with a color of 16 bits.
    unsigned short packed = *(unsigned short *)(GXGetTexObjData(texture) | CACHED_MEMORY);
    int red = (packed >> 8) & 0xf8;
    int green = (packed >> 3) & 0xfc;
    int blue = (packed << 3) & 0xf8;
    Color light = current_game->RS_getLightColor();
    Color ambient = current_game->RS_getAmbientColor();

    float light_red = ambient.r + light.r * 0.7f;
    float red_scale = red / 255.0f;
    last_landscape_color.r = (unsigned char)RS_min(light_red * red_scale, 255.0f);

    float light_green = ambient.g + light.g * 0.7f;
    float green_scale = green / 255.0f;
    last_landscape_color.g = (unsigned char)RS_min(light_green * green_scale, 255.0f);

    float light_blue = ambient.b + light.b * 0.7f;
    float blue_scale = blue / 255.0f;
    last_landscape_color.b = (unsigned char)RS_min(light_blue * blue_scale, 255.0f);

    *color = last_landscape_color;
    return 1;
}

// Sends a row of a matrix to the graphics chip.
static inline void RS_writeMatrixRow(const float &x, const float &y, const float &z, const float &offset)
{
    GXWGFifo[0].as_f32 = x;
    GXWGFifo[0].as_f32 = y;
    GXWGFifo[0].as_f32 = z;
    GXWGFifo[0].as_f32 = offset;
}

// Draws the ground of a view: the cells of one tile after the other, so that its materials are set up only once. There are five rounds, one for each of
// LandscapeView::tile_lists: the first four have the cells by their level of detail (LANDSCAPE_LEVEL_LIST), the last one those with LANDSCAPE_CELL_BORDER,
// which are mixed with the smaller cells at the same place, and so are drawn a little nearer to the camera.
void RS_landscapeDrawCells(const LandscapeView *view)
{
    float mask_scales[2]; // for each grid
    float mask_scale = 0.0f;
    const LandscapeViewGrid *grid = 0;
    int tile_count;
    unsigned char grid_index;
    int last_grid = NO_GRID;
    LandscapeMap *map = current_landscape->data->map;
    int last_row = NO_ROW;
    int map_width = map->width;
    const LandscapeCell *map_cells = map->cells;
    const LandscapeCell *block_cells = map->block_cells;

    RS_landscapeResetCellLights();

    tile_count = current_landscape->data->tile_count;
    const LandscapeTileList *list = view->tile_lists[0];

    for (grid_index = 0; grid_index <= 1; grid_index++)
        mask_scales[grid_index] = MASK_PART / (1 << current_landscape->data->grids[grid_index].cell_shift);

    for (unsigned char round = 0; round <= 4; round++) {
        if (round == 4)
            fn_7F63C7DC(1.0f, -4e-7f);

        for (short i = 0; i < tile_count; i++, list++) {
            unsigned int number = list->first;

            if (number == NO_LANDSCAPE_CELL)
                continue;

            unsigned int last = list->last;
            unsigned int tile = current_landscape->data->tiles[i].value;
            int has_mask = LANDSCAPE_TILE_COUNT(tile) > 1;
            grid_index = LANDSCAPE_NUMBER_GRID(number);

            if (grid_index != last_grid) {
                last_grid = grid_index;
                grid = view->grids[grid_index];
                mask_scale = mask_scales[grid_index];
            }

            const LandscapeCellDraw *cell;
            unsigned int flags = grid->cells[LANDSCAPE_NUMBER_COLUMN(number) + LANDSCAPE_NUMBER_ROW(number) * grid->width].flags;
            int is_near = (flags & LANDSCAPE_CELL_LEVEL) == 0;

            // Only the finest level of the smallest cells that there are.
            if (current_landscape->data->finest_grid == 0 && grid_index == 1)
                is_near = 0;
            RS_groundShaderSetupDraw(current_landscape->shader, tile, current_landscape->draw_flags[round], is_near);

            int last_mask = NO_MASK;

            for (;; number = cell->next) {
                grid_index = LANDSCAPE_NUMBER_GRID(number);
                if (grid_index != last_grid) {
                    last_grid = grid_index;
                    grid = view->grids[grid_index];
                    mask_scale = mask_scales[grid_index];
                }

                int column = (short)(grid->left + LANDSCAPE_NUMBER_COLUMN(number));
                int row = (short)(grid->top + LANDSCAPE_NUMBER_ROW(number));

                cell = &grid->cells[LANDSCAPE_NUMBER_COLUMN(number) + LANDSCAPE_NUMBER_ROW(number) * grid->width];
                flags = cell->flags;
                if (flags & LANDSCAPE_CELL_IN_VIEW) {
                    LandscapeCell map_cell;

                    if (grid_index == 1) {
                        map_cell = map_cells[column + row * map_width];
                    } else {
                        int block_column = column >> 4;
                        int block_row = row >> 4;

                        map_cell = map_cells[block_column + block_row * map_width];

                        int block = map_cell.block;

                        if (block == NO_LANDSCAPE_BLOCK) {
                            // The cell of the map has no smaller ones: its mask lies on all of it.
                            column = block_column;
                            row = block_row;
                            mask_scale = mask_scales[1];
                            last_grid = NO_GRID; // sets mask_scale again for the next cell
                        } else {
                            map_cell = block_cells[block * 256 + (column & 15) + (row & 15) * 16];
                        }
                    }

                    if (has_mask) {
                        // The matrix that lays the mask on the cell. Its second row only changes with the row of cells.
                        float offset;
                        if (last_row == row) {
                            GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_XF;
                            GXWGFifo[0].as_u32 = LOAD_MASK_MATRIX_ROWS(1);
                            offset = (short)column * -MASK_PART + MASK_BORDER;
                            RS_writeMatrixRow(mask_scale, 0.0f, 0.0f, offset);
                        } else {
                            GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_XF;
                            GXWGFifo[0].as_u32 = LOAD_MASK_MATRIX_ROWS(2);
                            offset = (short)column * -MASK_PART + MASK_BORDER;
                            RS_writeMatrixRow(mask_scale, 0.0f, 0.0f, offset);
                            offset = (short)row * -MASK_PART + MASK_BORDER;
                            RS_writeMatrixRow(0.0f, 0.0f, mask_scale, offset);
                            last_row = row;
                        }

                        int mask = map_cell.mask;

                        if (last_mask != mask) {
                            GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                            GXWGFifo[0].as_u32 = current_landscape->data->masks[mask].command;
                            last_mask = mask;
                        }
                    }

                    if (flags & LANDSCAPE_CELL_HAS_LIGHTS) {
                        RS_landscapeSetCellLights(cell, grid_index, column, row);
                    } else if (current_landscape->has_lights_on) {
                        RS_lightsUseGlobal();
                        current_landscape->has_lights_on = 0;
                    }
                    if (gx_state->dirty_state)
                        fn_7F638140();
                    landscape_cell_drawers[flags & LANDSCAPE_CELL_LEVEL](cell->first_vertex, cell->row_vertices);
                }
                if (number == last)
                    break;
            }
        }
    }

    fn_7F63C7DC(1.0f, 0.0f);
}

// Makes the ground of a level with its water, if the level has any. only_water: makes just the water, for a level without ground.
void RS_landscapeLoad(LandscapeSettings *settings, WaterSettings *water, int only_water)
{
    current_landscape = 0;
    if (only_water) {
        new WaterShader(water);
    } else if (RS_packagesFindFile("h16/streamInfo", 0)) {
        RS_landscapeGroundLoad(settings);
        RS_landscapeWaterInit(water);
        RS_landscapeCacheInit();
        RS_landscapeUnusedCreate();
        RS_landscapeCollideInit();
        RS_landscapeViewsInit(RS_viewGetCount(), RS_landscapeGetMaxCells(), current_landscape->data->tile_count, current_game->far_distance);
    }
}

// Takes the ground of a level away again, or its water if it has no ground.
void RS_landscapeFree()
{
    if (!current_landscape) {
        delete water_shader;
        return;
    }
    RS_landscapeCollideEnd();
    RS_landscapeViewsFree();
    RS_landscapeUnusedFree();
    RS_landscapeCacheFree();
    RS_landscapeWaterFree();
    RS_landscapeGroundFree();
    current_landscape = 0;
}

extern "C" {

// Once a frame: moves what the ground has on it, the waves of its water and the shadows of the clouds.
void RS_landscapeUpdate(float seconds)
{
    if (!current_landscape) {
        if (water_shader)
            RS_waterShaderUpdate(water_shader, seconds);
    } else {
        RS_landscapeWaterUpdate(seconds);
        RS_groundShaderMoveClouds(current_landscape->shader, seconds);
    }
}

}

// Makes the vertices of the ground for each view that it is visible in.
void RS_landscapeMakeVertices()
{
    if (current_landscape && current_landscape->visible_views) {
        int quantization[5];
        double registers[11];
        Vec2 register_pairs[11];

        RS_frameMemorySetMark(frame_memory, &landscape_memory_mark);
        RS_landscapeVerticesBegin(quantization, registers, register_pairs);

        unsigned int view_count = RS_viewGetCount();

        for (unsigned int i = 0; i < view_count; i++) {
            if (current_landscape->visible_views >> i & 1)
                RS_landscapeMakeViewVertices(&current_landscape->views[i], i);
        }
        RS_landscapeVerticesEnd(quantization, registers, register_pairs);
    }
}

// Draws the ground of the view that is drawn now, and first the bottom of its water, if the settings of the level say so.
void RS_landscapeDraw()
{
    if (!current_landscape)
        return;

    int view = current_view_number;

    if (current_landscape->visible_views >> view & 1) {
        if (current_landscape->settings->draw_water_bottom)
            RS_landscapeWaterDrawBottom();
        RS_groundShaderBegin(current_landscape->shader, RS_landscapeViewHasBumps(view), -100000.0f, 100000.0f);
        RS_landscapeSetupDraw(LANDSCAPE_DRAW_GROUND);
        RS_landscapeDrawCells(&current_landscape->views[view]);
        RS_groundShaderEnd(current_landscape->shader);
    }
}

// Draws what lies on the ground of a view after the ground itself: the pebbles, the shadows of the models, the water with their reflections, and the grass.
// After the last view the memory of the vertices may be used again.
void RS_landscapeDrawShadowsAndWater()
{
    if (!current_landscape)
        return;

    if (current_landscape->visible_views >> current_view_number & 1) {
        RS_groundCoverDraw(0); // the pebbles
        if (current_landscape->shade_count)
            RS_landscapeDrawShadows();
        if (current_landscape->data->water_count == 1) {
            RS_landscapeWaterDraw();
            if (current_landscape->picture_count)
                RS_landscapeDrawReflections();
        }
        RS_groundCoverDraw(1); // the grass
    }
    if (current_landscape->visible_views && main_renderer->RS_isLastView())
        RS_frameMemoryRemoveMark(frame_memory, &landscape_memory_mark);
}

// Hides the ground in a view, or shows it again. It is only shown if it was not hidden more often than shown.
void RS_landscapeSetViewportVisible(unsigned char view, int is_visible)
{
    if (current_landscape) {
        if (is_visible) {
            if (--current_landscape->hide_counts[view] == 0)
                current_landscape->shown_views |= 1 << view;
        } else {
            if (++current_landscape->hide_counts[view] == 1)
                current_landscape->shown_views &= ~(1 << view);
        }
        RS_landscapeSetDrawnViews(current_landscape->shown_views);
    }
}

// The lowest height that the ground can have, or 0 if the level has no ground.
float RS_landscapeGetLowestHeight()
{
    return current_landscape ? current_landscape->data->corner.u.values[1] - current_landscape->data->height_range * 0.5f : 0.0f;
}

// The height of the water of the ground in the world. If the level has no ground: far below everything.
float RS_landscapeGetWaterHeight()
{
    return current_landscape ? current_landscape->water_height : -1e37f;
}

// The matrix from the units of the vertices of the ground to the world, or 0 if the level has no ground.
Matrix34 *RS_landscapeGetVerticesToWorld()
{
    return current_landscape ? &current_landscape->data->vertices_to_world : 0;
}

// Where the camera of a view is for one of the grids of the ground, or 0 if the level has no ground.
const Vec3 *RS_landscapeGetGridEye(int view, int grid)
{
    return current_landscape ? &current_landscape->views[view].grid_eyes[grid] : 0;
}

// Sets up drawing the water at the height of the water of the ground, or at a fixed place if the level has no ground.
void RS_landscapeWaterSetupDraw()
{
    WaterShader *water = water_shader;
    Matrix34 to_world;
    const Vec3 *corner;
    float height;

    if (current_landscape) {
        const LandscapeData *data = current_landscape->data;

        RS_mtxIdentity(to_world);
        height = current_landscape->water_height;
        current_landscape->is_water_visible = 1;
        corner = &data->corner;
    } else {
        Vec3 place;

        place.RS_set(530.0f, -400.0f, 170.0f);
        corner = &place;
        height = place.u.values[1];
        RS_mtxFromPosition(to_world, corner);
    }
    RS_waterShaderSetupDraw(water, corner, to_world, 0, height);
    RS_gfxSetCullMode(HIDE_BACK_SIDES);
}

// How many cells there is room for in each grid of a view. If there are small cells: as many as a square around the camera has, out to the end of their last
// level of detail; else a fixed number.
unsigned short RS_landscapeGetMaxCells()
{
    if (current_landscape->data->finest_grid == 0) {
        unsigned short width = (unsigned short)(current_landscape->settings->lod[MAX_LANDSCAPE_LEVELS - 1] * 2.0f / current_landscape->data->grids[0].cell_size);

        return width * width;
    }
    return 140 * 140;
}

// Says in which views the ground is drawn: a bit for each view, of which only those count where it is not hidden. While it is drawn in one of them, the
// functions for lights, shadows and reflections on the ground are registered.
void RS_landscapeSetDrawnViews(int views)
{
    int visible_views = current_landscape->shown_views & views;

    if (visible_views != current_landscape->registered_views) {
        if (current_landscape->registered_views == 0) {
            RS_shadingRegisterLightCallback(shading_state, RS_landscapeAddLight);
            RS_shadingRegisterShadowCallback(shading_state, RS_landscapeAddShadow);
            RS_shadingRegisterReflectionCallback(shading_state, RS_landscapeAddReflection);
        } else if (visible_views == 0) {
            RS_shadingUnRegisterLightCallback(shading_state, RS_landscapeAddLight);
            RS_shadingUnRegisterShadowCallback(shading_state, RS_landscapeAddShadow);
            RS_shadingUnRegisterReflectionCallback(shading_state, RS_landscapeAddReflection);
        }
        current_landscape->registered_views = visible_views;
    }
    current_landscape->visible_views = visible_views;
}

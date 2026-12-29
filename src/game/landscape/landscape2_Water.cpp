#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "landscape/water.h"
#include "landscape/water_shader.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "system/random.h"
#include "graphics_numbers.h"

#define NO_GRID 2 // no grid has this number
#define WAVE_BYTES (4 * 512) // both tables; the places behind them start at a multiple of 512

// Moves the waves of the water of the ground: they repeat every two seconds. Also works out how high the water is, and how much one sees of it by its depth.
void RS_landscapeWaterUpdate(float seconds)
{
    const LandscapeData *data = current_landscape->data;

    if (data->water_count) {
        landscape_wave_time.time += seconds * 0.5f;
        if (landscape_wave_time.time >= 1.0f)
            landscape_wave_time.time -= 1.0f;

        Landscape *landscape = current_landscape;
        int time = (int)(landscape_wave_time.time * 256.0f);

        landscape->wave_time = time;
        landscape->water_height = data->water->height * data->height_range * (1.0f / 256.0f) + data->corner.u.values[1];
        landscape->water_opacity_per_depth = 1.0f / landscape_wave_time.settings->clearness;
        landscape->water_opacity = (int)(landscape->water_opacity_per_depth * 65536.0f);
        landscape->opaque_water_depth = (int)(landscape_wave_time.settings->clearness * 255.0f);
        landscape_waves.scale = landscape->water_opacity_per_depth * 128.0f;
        landscape_waves.heights = data->water->waves + time;
        landscape_waves.slopes = data->water->waves + time + 512;
        landscape_waves.places = data->water->wave_places;
        landscape_waves.blocks = data->water->wave_blocks;
        RS_waterShaderUpdate(landscape->water, seconds);
    }
}

// Draws the bottom of the water of the level: one rectangle under all of the ground, in one color. How deep it lies changes with the height of the camera: the
// settings of the level say it for two heights. Without these nothing is drawn.
void RS_landscapeWaterDrawBottom()
{
    ViewCamera *camera = current_view->camera;
    const LandscapeData *data = current_landscape->data;
    const LandscapeSettings *settings = current_landscape->settings;
    float low = settings->water_bottom_bias_height[0];
    float high = settings->water_bottom_bias_height[1];
    float height = camera->position.u.values[1] - data->corner.u.values[1]; // these three: from the middle of the heights of the map

    if (high > low) {
        // In steps of the height map.
        float bias = ((high - height) * settings->water_bottom_bias[0] + (height - low) * settings->water_bottom_bias[1]) / (high - low);
        Vec3 corner;
        Material material;

        RS_memClear(&material, sizeof(material));
        material.kind = MATERIAL_KIND_PLAIN;
        material.color = current_landscape->settings->water_bottom_color;
        RS_materialPrepareDraw(0);
        RS_lightsUseGlobal();
        RS_materialSetupDraw(&material, &render_state->white, 0, 0, DRAW_WITHOUT_FOG_LAYERS | DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_S8, 0);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        GXLoadPosMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
        GXLoadNrmMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_DIRECTLY);

        corner = data->corner;
        corner.u.values[1] += bias * data->height_range * (1.0f / 256.0f);

        float width = data->grids[1].cell_size * data->map->width;
        float length = data->grids[1].cell_size * data->map->height;

        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(corner.u.values[0], corner.u.values[1], corner.u.values[2]);
        RS_writeNormal(0, 1, 0);
        RS_writePosition(corner.u.values[0] + width, corner.u.values[1], corner.u.values[2]);
        RS_writeNormal(0, 1, 0);
        RS_writePosition(corner.u.values[0] + width, corner.u.values[1], corner.u.values[2] + length);
        RS_writeNormal(0, 1, 0);
        RS_writePosition(corner.u.values[0], corner.u.values[1], corner.u.values[2] + length);
        RS_writeNormal(0, 1, 0);
    }
}

// Makes the matrix that turns the normals of the water, as its vertices have them, into the space of the camera.
void RS_landscapeWaterGetNormalMatrix(Matrix34 normal_matrix, const LandscapeData *data)
{
    Vec3 scale;
    Matrix34 to_world;

    float step = data->corner_distance * (1.0f / 256.0f);

    float side = data->height_range * step * 0.25f;

    scale.u.values[0] = side;
    scale.u.values[1] = data->corner_distance * -32.0f;
    scale.u.values[2] = side;
    RS_mtxFromScaleFactors(to_world, scale.u.values[0], scale.u.values[1] * landscape_wave_time.settings->normal_scale, scale.u.values[2]);

    {
        Matrix34 matrix;

        // The normals have their height first.
        RS_memClear(matrix, sizeof(matrix));
        matrix[0][1] = matrix[1][0] = matrix[2][2] = 1.0f;
        PSMTXConcat(to_world, to_world, matrix);

        *(MatrixValue *)matrix = *(const MatrixValue *)current_view->camera->view_matrix[0];
        matrix[0][3] = matrix[1][3] = matrix[2][3] = 0.0f;
        PSMTXConcat(normal_matrix, matrix, to_world);
    }
    normal_matrix[0][1] = -normal_matrix[0][1];
    normal_matrix[1][1] = -normal_matrix[1][1];
    normal_matrix[2][1] = -normal_matrix[2][1];
}

// So that a cast to a whole number, which cuts off what is behind the point, gives the nearest one.
static inline float RS_nearest(float value)
{
    return value >= 0.0f ? value + 0.5f : value + -0.5f;
}

// Makes the tables for a wave of the water: 256 heights and 256 slopes, and each table once more behind itself, so that a time from 0 to 256 can be added.
void RS_landscapeWaterMakeWaveTables(short *waves, float height, float wave_height)
{
    for (int i = 0; i < 256; i++) {
        float sine = sinf(i * (6.2831855f / 256.0f));
        float wave = sine * 64.0f;
        float value = RS_nearest(wave_height * wave + height * 128.0f);
        waves[i] = (short)value;
        waves[i + 256] = (short)value;
        float slope = sine * 8192.0f;
        slope = RS_nearest(wave_height * slope);
        waves[i + 512] = (short)slope;
        waves[i + 768] = (short)slope;
    }
}

// Draws the water in the cells that a view sees. It goes through the same lists of cells as RS_landscapeDrawCells does for the ground, but all of them are
// drawn alike.
void RS_landscapeWaterDrawCells(LandscapeView *view)
{
    const LandscapeViewGrid *grid = 0;
    int last_grid = NO_GRID;

    RS_landscapeResetCellLights();

    int tile_count = current_landscape->data->tile_count;
    const LandscapeTileList *list = view->tile_lists[0];

    for (unsigned char round = 0; round <= 4; round++) {
        for (short i = 0; i < tile_count; i++, list++) {
            unsigned int number = list->first;

            if (number == NO_LANDSCAPE_CELL)
                continue;

            unsigned int last = list->last;
            const LandscapeCellDraw *cell;

            for (;; number = cell->next) {
                int grid_index = LANDSCAPE_NUMBER_GRID(number);

                if (grid_index != last_grid) {
                    grid = view->grids[grid_index];
                    last_grid = grid_index;
                }

                int column = (short)(grid->left + LANDSCAPE_NUMBER_COLUMN(number));
                int row = (short)(grid->top + LANDSCAPE_NUMBER_ROW(number));
                int index = LANDSCAPE_NUMBER_COLUMN(number) + LANDSCAPE_NUMBER_ROW(number) * grid->width;
                const LandscapeWaterDraw *water = &grid->water[index];

                cell = &grid->cells[index];

                unsigned int flags = cell->flags;

                if (flags & LANDSCAPE_CELL_SHOWS_WATER) {
                    if (flags & LANDSCAPE_CELL_HAS_LIGHTS) {
                        RS_landscapeSetCellLights(cell, grid_index, column, row);
                    } else if (current_landscape->has_lights_on) {
                        RS_lightsUseGlobal();
                        current_landscape->has_lights_on = 0;
                    }
                    if (gx_state->dirty_state)
                        fn_7F638140();
                    landscape_cell_drawers[flags & LANDSCAPE_CELL_LEVEL](water->first_vertex, water->row_vertices);
                }
                if (number == last)
                    break;
            }
        }
    }
}

// Sets up the water of the ground: its height in the world, its waves and what draws it. Without water the height is far below everything.
void RS_landscapeWaterInit(WaterSettings *settings)
{
    LandscapeData *data = current_landscape->data;

    current_landscape->wave_time = 0;
    current_landscape->water_height = -1e37f;
    if (data->water_count) {
        current_landscape->water_height = data->water->height * data->height_range * (1.0f / 256.0f) + data->corner.u.values[1];
        RS_memClear(&landscape_wave_time, sizeof(landscape_wave_time));
        landscape_wave_time.settings = settings;
        current_landscape->water = new WaterShader(settings);
        RS_landscapeWaterMakeWaves(data->water);
    }
}

// Frees the waves and the rest of the water of the ground.
void RS_landscapeWaterFree()
{
    if (current_landscape->data->water_count) {
        RS_memFree(current_landscape->data->water->waves);
        delete current_landscape->water;
        current_landscape->water = 0;
    }
}

// Whether the level has ground with water.
int RS_landscapeHasWater()
{
    return current_landscape && current_landscape->data->water_count;
}

// Draws the water of the ground.
void RS_landscapeWaterDraw()
{
    LandscapeData *data = current_landscape->data;
    Matrix34 normal_matrix;

    RS_landscapeWaterGetNormalMatrix(normal_matrix, data);
    RS_waterShaderSetupDraw(current_landscape->water, &data->corner, data->vertices_to_world, 1, current_landscape->water_height);
    RS_landscapeSetupDraw(LANDSCAPE_DRAW_WATER);
    GXLoadNrmMtxImm(normal_matrix, POSITION_MATRIX_0);
    RS_landscapeWaterDrawCells(&current_landscape->views[current_view_number]);
    RS_waterShaderEndDraw(current_landscape->water);
}

// Makes the waves of the water: the tables of their heights and slopes, and where in them each place starts, at random.
void RS_landscapeWaterMakeWaves(LandscapeWater *water)
{
    // Behind the waves: two tables of 512 bytes, and up to 511 bytes in front of them.
    unsigned char *memory = (unsigned char *)RS_memAlloc(WAVE_BYTES + 3 * 512, 0);
    unsigned short *places = (unsigned short *)((unsigned int)&memory[WAVE_BYTES + 511] & ~511);

    water->waves = (short *)memory;
    water->wave_places = places;
    water->wave_blocks = places + 256;
    RS_landscapeWaterMakeWaveTables(water->waves, water->height, water->wave_height * 0.5f);
    RS_landscapeWaterMakeRandomPlaces(water->wave_places, 296826);
    RS_landscapeWaterMakeRandomPlaces(water->wave_blocks, 708645);
}

// Fills a table of 16 * 16 random numbers, always the same ones for a seed: where the waves of the water start in each place.
void RS_landscapeWaterMakeRandomPlaces(unsigned short *places, int seed)
{
    for (int row = 0; row < 16; row++) {
        for (int column = 0; column < 16; column++) {
            unsigned int seed_a = column ^ seed;
            unsigned int seed_b = row ^ seed;

            RS_randMixSeeds(&seed_a, &seed_b);
            places[column + row * 16] = (seed_a & 255) << 1;
        }
    }
}

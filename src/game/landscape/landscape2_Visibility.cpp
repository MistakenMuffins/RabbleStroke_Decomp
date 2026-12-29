#include "common.h"
#include "graphics/view.h"
#include "landscape/landscape.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "player/player.h"

#define CELL_SQUARES 8 // how many squares a cell has from side to side, for LandscapeArea
#define EMPTY_SPAN 0x7fff8000 // LandscapeSpan::first is the largest number, last the smallest one

enum { MAX_VIEW_CELLS = 128 }; // columns or rows: LANDSCAPE_NUMBER_COLUMN has room for no more

// Makes Landscape::views. The views, their grids with the cells, the lists of tiles and the spans for the levels of detail all lie in one block of memory,
// which RS_landscapeViewsFree frees; the rows for landscape_spans come last. cell_count: how many cells each grid has room for.
void RS_landscapeViewsInit(unsigned char view_count, unsigned short cell_count, unsigned short tile_count, float far_distance)
{
    LandscapeData *data = current_landscape->data;
    unsigned int grid_count = 2;

    landscape_span_capacity = RS_viewCountSteps(data->grids[data->finest_grid].cell_size, far_distance);
    cell_count += cell_count & 1;
    if (data->map_count == 1)
        grid_count = 1;

    unsigned int span_count;
    unsigned int lists_size = tile_count * (5 * sizeof(LandscapeTileList));
    unsigned int level;

    for (level = 0, span_count = 0; level < LANDSCAPE_LOD_COUNT; level++) {
        if (current_landscape->settings->lod[level] > 0.0f) {
            int rows = (unsigned short)(current_landscape->settings->lod[level] / data->grids[level >= MAX_LANDSCAPE_LEVELS ? 1 : 0].cell_size) + 2;

            span_count += rows * 2 + 1;
        }
    }

    unsigned int water_size = data->water_count * cell_count * sizeof(LandscapeWaterDraw);
    unsigned int grid_size = sizeof(LandscapeViewGrid) + cell_count * sizeof(LandscapeCellDraw);

    unsigned int view_size = sizeof(LandscapeView) + grid_count * (grid_size + water_size);

    view_size += lists_size;
    view_size += span_count * sizeof(LandscapeSpan);
    char *memory = (char *)RS_memAlloc(view_count * view_size + landscape_span_capacity * sizeof(LandscapeSpan), 256);

    current_landscape->views = (LandscapeView *)memory;
    memory += view_count * sizeof(LandscapeView);

    for (unsigned int i = 0; i < view_count; i++) {
        current_landscape->views[i].lod_bias = -1.0f; // RS_landscapeViewBegin should find another one the first time
        if (grid_count == 2) {
            current_landscape->views[i].grids[0] = (LandscapeViewGrid *)memory;
            memory += grid_size;
            current_landscape->views[i].grids[0]->max_cells = cell_count;
            if (water_size) {
                current_landscape->views[i].grids[0]->water = (LandscapeWaterDraw *)memory;
                memory += water_size;
            }
        }
        if (grid_count <= 2) { // always true, but the game tests it
            current_landscape->views[i].grids[1] = (LandscapeViewGrid *)memory;
            memory += grid_size;
            current_landscape->views[i].grids[1]->max_cells = cell_count;
            if (water_size) {
                current_landscape->views[i].grids[1]->water = (LandscapeWaterDraw *)memory;
                memory += water_size;
            }
        }
        for (unsigned int list = 0; list < LANDSCAPE_TILE_LIST_COUNT; list++) {
            current_landscape->views[i].tile_lists[list] = (LandscapeTileList *)memory;
            memory += lists_size / 5;
        }
        for (level = 0; level < LANDSCAPE_LOD_COUNT; level++) {
            if (current_landscape->settings->lod[level] > 0.0f) {
                unsigned int grid_index = level >= MAX_LANDSCAPE_LEVELS ? 1 : 0;
                unsigned int grid_level = level >= MAX_LANDSCAPE_LEVELS ? level - MAX_LANDSCAPE_LEVELS : level;
                LandscapeViewGrid *grid = current_landscape->views[i].grids[grid_index];
                LandscapeSpan *spans = (LandscapeSpan *)memory;

                grid->level_rows[grid_level] = (unsigned short)(current_landscape->settings->lod[level] / data->grids[grid_index].cell_size) + 2;
                grid->level_spans[grid_level] = &spans[grid->level_rows[grid_level]];
                grid->span_count += grid->level_rows[grid_level] * 2 + 1;
                memory += (grid->level_rows[grid_level] * 2 + 1) * sizeof(LandscapeSpan);
            }
        }
    }
    landscape_spans = (LandscapeSpan *)memory;
}

// Which cells of the ground four corners cover, for both of its grids, and which squares of the cells at the edge. Returns whether any of it is on the map.
int RS_landscapeAreaSetFromCorners(LandscapeArea *area, const Vec3 *corners)
{
    int is_found = 0;

    for (unsigned char i = current_landscape->data->finest_grid; i <= current_landscape->data->last_grid; i++) {
        LandscapeGrid *grid = &current_landscape->data->grids[i];
        const LandscapeMap *map = &current_landscape->data->map[1 - i];
        Vec3 places[4];

        fn_8003E7F4(places, grid->world_to_map, corners, 4);

        float min_x = MIN(places[0].u.values[0], places[1].u.values[0]);
        min_x = MIN(min_x, places[2].u.values[0]);
        min_x = MIN(min_x, places[3].u.values[0]);
        float max_x = MAX(places[0].u.values[0], places[1].u.values[0]);
        max_x = MAX(max_x, places[2].u.values[0]);
        max_x = MAX(max_x, places[3].u.values[0]);
        float min_z = MIN(places[0].u.values[2], places[1].u.values[2]);
        min_z = MIN(min_z, places[2].u.values[2]);
        min_z = MIN(min_z, places[3].u.values[2]);
        float max_z = MAX(places[0].u.values[2], places[1].u.values[2]);
        max_z = MAX(max_z, places[2].u.values[2]);
        max_z = MAX(max_z, places[3].u.values[2]);

        short left = (short)(min_x * CELL_SQUARES);
        short top = (short)(min_z * CELL_SQUARES);
        short right = (short)(max_x * CELL_SQUARES);
        short bottom = (short)(max_z * CELL_SQUARES);

        left = MAX(left, map->left * CELL_SQUARES);
        top = MAX(top, map->top * CELL_SQUARES);
        right = MIN(right, map->right * CELL_SQUARES + CELL_SQUARES - 1);
        bottom = MIN(bottom, map->bottom * CELL_SQUARES + CELL_SQUARES - 1);
        if (left <= right && top <= bottom) {
            area->cells[i].left = left >> 3;
            area->cells[i].top = top >> 3;
            area->cells[i].right = right >> 3;
            area->cells[i].bottom = bottom >> 3;
            area->squares[i].left = left & 7;
            area->squares[i].top = top & 7;
            area->squares[i].right = right & 7;
            area->squares[i].bottom = bottom & 7;
            if (!is_found)
                area->first_map = i;
            area->last_map = i;
            is_found = 1;
        }
    }

    if (!is_found) {
        area->last_map = 0; // nothing: it ends before it begins
        area->first_map = 1;
    }
    return is_found;
}

// Which cells of the ground a circle covers, for both of its grids, and which squares of the cells at the edge. Returns whether any of it is on the map.
int RS_landscapeAreaSetFromCircle(LandscapeArea *area, const Vec3 *center, float radius)
{
    int is_found = 0;

    for (unsigned char i = current_landscape->data->finest_grid; i <= current_landscape->data->last_grid; i++) {
        LandscapeGrid *grid = &current_landscape->data->grids[i];
        const LandscapeMap *map = &current_landscape->data->map[1 - i];
        Vec3 place;

        PSMTXMultVec(&place, grid->world_to_map, center);

        float reach = radius * grid->scale;
        short left = (short)((place.u.values[0] - reach) * CELL_SQUARES);
        short top = (short)((place.u.values[2] - reach) * CELL_SQUARES);
        short right = (short)((place.u.values[0] + reach) * CELL_SQUARES);
        short bottom = (short)((place.u.values[2] + reach) * CELL_SQUARES);

        left = MAX(left, map->left * CELL_SQUARES);
        top = MAX(top, map->top * CELL_SQUARES);
        right = MIN(right, map->right * CELL_SQUARES + CELL_SQUARES - 1);
        bottom = MIN(bottom, map->bottom * CELL_SQUARES + CELL_SQUARES - 1);
        if (left <= right && top <= bottom) {
            area->cells[i].left = left >> 3;
            area->cells[i].top = top >> 3;
            area->cells[i].right = right >> 3;
            area->cells[i].bottom = bottom >> 3;
            area->squares[i].left = left & 7;
            area->squares[i].top = top & 7;
            area->squares[i].right = right & 7;
            area->squares[i].bottom = bottom & 7;
            if (!is_found)
                area->first_map = i;
            area->last_map = i;
            is_found = 1;
        }
    }

    if (!is_found) {
        area->last_map = 0; // nothing: it ends before it begins
        area->first_map = 1;
    }
    return is_found;
}

// How high the ground in an area is, for the layered fog: the middle between its lowest and its highest place, and how far it is from there to both. The bugs
// below make both numbers wrong.
void RS_landscapeAreaGetHeights(float *middle_height, float *half_height, const LandscapeArea *area)
{
    float low = 1e37f;
    float high = -1e37f;
    const LandscapeMap *map = current_landscape->data->map;
    int width = map->width;

    for (unsigned char i = area->first_map; i <= area->last_map; i++) {
        int left = area->cells[i].left;
        int top = area->cells[i].top;
        int right = area->cells[i].right;
        int bottom = area->cells[i].bottom;

        for (int row = top; row <= bottom; row++) {
            for (int column = left; column <= right; column++) {
                float height = map->RS_getHeights(width, i, column, row)->low;

                low = MIN(low, height);
                // BUG: compares with low instead of high, so this ends up as the height of the last cell. And that is its lowest place, not
                // LandscapeCellHeights::high.
                high = MAX(low, height);
            }
        }
    }

    if (low == 1e37f) {
        *middle_height = 0.0f;
        *half_height = 0.0f;
    } else {
        // BUG (probably): the height of the map should be added after low and high were multiplied, not to the length of a step.
        float step = current_landscape->data->height_range * (1.0f / 256.0f) + current_landscape->data->corner.u.values[1];

        low *= step;
        high *= step;
        *middle_height = (low + high) * 0.5f;
        *half_height = (high - low) * 0.5f;
    }
}

static inline float RS_square(const float &value) { return value * value; }

// How far the levels of detail of a grid overlap.
static inline float RS_overlap(const LandscapeGrid *grid) { return grid->level_overlap; }

// Works out where the levels of detail of a grid begin and end for a view. Each one begins level_overlap further out than the one before ends, and its corners
// change into those of the next one from another level_overlap further out up to its end. border: where the last level of the first grid ends instead
// (RS_landscapeSetGridBorder).
void RS_landscapeGridSetLevels(LandscapeLevels *levels, const LandscapeGrid *grid, const float *distances, float lod_scale, float lod_bias,
                               unsigned char grid_index, float border)
{
    float scale = 1.0f / current_landscape->data->corner_distance; // from the world to the units of the vertices
    float ends[LANDSCAPE_LEVEL_COUNT];
    float begins[LANDSCAPE_LEVEL_COUNT];
    int i;

    for (i = 0; i < grid->level_count; i++)
        ends[i] = distances[i] * lod_scale - lod_bias;
    for (i = 0; i < grid->level_count; i++) {
        float begin;

        if (i == 0)
            begin = -lod_bias - RS_overlap(grid);
        else
            begin = ends[i - 1] + RS_overlap(grid);
        begins[i] = begin;
    }

    for (i = 0; i < grid->level_count; i++) {
        float begin = begins[i] * scale;

        levels->begins[i] = begin > 0.0f ? begin * begin : 0.0f;

        float start = (begins[i] + RS_overlap(grid)) * scale;
        float end = ends[i] * scale;
        float overlap = RS_overlap(grid);
        float start_squared;
        float end_squared;

        if (i == grid->level_count - 1 && grid_index == 0)
            end = border;
        if (i == 0 && grid_index == 1 && distances[-1] > 0.0f)
            start = (distances[-1] * lod_scale - lod_bias + overlap * 2.0f) * scale;
        if (start < 0.0f) {
            // The change begins before a distance of 0, so it has gone on for some way there: this part of it. The square of the start is chosen so that it is
            // the same part when it is counted with the squares of the distances.
            float part = -start / (end - start);

            if (end > 0.0f)
                start_squared = -end * end * part / (1.0f - part);
            else
                start_squared = -1e37f; // the change is over before it could begin
            end_squared = RS_square(end);
        } else {
            start_squared = RS_square(start);
            end_squared = RS_square(end);
        }
        levels->morph_starts[i] = start_squared;
        levels->morph_scales[i] = 1.0f / (end_squared - start_squared);
    }
    levels->begins[grid->level_count] = 1e37f;

    float distance = (grid_index == 0 ? ends[grid->level_count - 1] : distances[grid->level_count - 1]) - RS_overlap(grid);

    levels->distance = distance * grid->scale;
}

// Sets a LandscapeWalk up for one grid: the distances of its levels of detail, and where the camera is in its units.
void RS_landscapeWalkInit(LandscapeWalk *walk, LandscapeView *view, const ViewCamera *camera, unsigned char grid_index)
{
    LandscapeGrid *grid = &current_landscape->data->grids[grid_index];

    walk->shift = grid->cell_shift;
    walk->last_level = grid->level_count - 1;
    walk->first_level = grid_index ? MAX_LANDSCAPE_LEVELS : 0;
    walk->level_begins = view->levels[grid_index].begins;
    for (unsigned int i = 0; i < grid->level_count; i++)
        walk->level_lists[i] = view->tile_lists[grid->level_flags[i] & LANDSCAPE_LEVEL_LIST];

    walk->level_distance = view->levels[grid_index].distance;
    walk->level_distance_squared = walk->level_distance * walk->level_distance;
    walk->border_start = grid_index ? view->border.inner : 0.0f;
    walk->border_end = grid_index ? view->border.outer : 0.0f;

    float cell_units = 1 << grid->cell_shift;

    PSMTXMultVec(&view->eye, grid->world_to_map, &camera->position);
    view->eye.u.values[0] *= 1 << grid->cell_shift;
    view->eye.u.values[2] *= 1 << grid->cell_shift;
    walk->middle_x = view->eye.u.values[0] - cell_units * 0.5f;
    walk->middle_z = view->eye.u.values[2] - cell_units * 0.5f;
    view->grid_eyes[grid_index].RS_setScaled(view->eye, current_landscape->data->corner_distance * grid->scale);
    walk->cell_units_twice = cell_units * 2.0f;
    walk->cell_units_squared = cell_units * cell_units;
    walk->cell_units_squared_twice = walk->cell_units_twice * cell_units;
}

// Finds out what the camera sees on the map: the corners of it, their outline from above, and its sides as planes.
void RS_landscapeWalkSetCorners(LandscapeWalk *walk, LandscapeViewGrid *view_grid, const ViewCamera *camera, unsigned char grid_index)
{
    int corner_count = camera->corner_count;
    Vec3 eye;

    if (corner_count == 5) // the camera and four corners far away
        walk->plane_count = 5;
    else
        walk->plane_count = 6;

    fn_8003E7F4(walk->corners, current_landscape->data->grids[grid_index].world_to_map, camera->corners, corner_count);
    PSMTXMultVec(&eye, current_landscape->data->grids[grid_index].world_to_map, &camera->position);
    if (grid_index == 1)
        walk->map = current_landscape->data->map;
    else
        walk->map = current_landscape->data->map + 1;
    RS_landscapeWalkSetBounds(walk, view_grid, &eye, corner_count);
    RS_hullFromPoints(walk->corners, walk->outline, walk->outline_start, corner_count);
    RS_mapPlanesFromShape(walk->corners, view_grid->column, view_grid->row, &walk->floor_count, &walk->ceiling_count, walk->plane_offsets,
                          walk->plane_column_steps, walk->plane_row_steps, walk->plane_count);

    // Those above the view are turned around, so that for all of them a cell below 0 is outside.
    int last = walk->plane_count - 1;
    int end = last - walk->ceiling_count;

    for (int i = last; i > end; i--) {
        walk->plane_offsets[i] = -walk->plane_offsets[i];
        walk->plane_column_steps[i] = -walk->plane_column_steps[i];
        walk->plane_row_steps[i] = -walk->plane_row_steps[i];
    }
}

// Works out the rectangle of cells that a view can see: around the corners of what it sees, but not further than the last level of detail, and not
// outside the map. Then clears its cells and its spans.
void RS_landscapeWalkSetBounds(LandscapeWalk *walk, LandscapeViewGrid *view_grid, const Vec3 *eye, int corner_count)
{
    Vec3 minimum;
    Vec3 maximum;

    view_grid->column = fn_8003E69C(eye->u.values[0]);
    view_grid->row = fn_8003E69C(eye->u.values[2]);

    minimum = maximum = walk->corners[0];
    for (unsigned int i = 1; i < corner_count; i++) {
        const Vec3 &corner = walk->corners[i];

        minimum.u.values[0] = RS_minPlain(minimum.u.values[0], corner.u.values[0]);
        minimum.u.values[2] = RS_minPlain(minimum.u.values[2], corner.u.values[2]);
        maximum.u.values[0] = RS_maxPlain(maximum.u.values[0], corner.u.values[0]);
        maximum.u.values[2] = RS_maxPlain(maximum.u.values[2], corner.u.values[2]);
    }
    walk->first_row = fn_8003E69C(minimum.u.values[2]);

    minimum.u.values[0] = RS_maxPlain(minimum.u.values[0], eye->u.values[0] - walk->level_distance);
    minimum.u.values[2] = RS_maxPlain(minimum.u.values[2], eye->u.values[2] - walk->level_distance);
    maximum.u.values[0] = RS_minPlain(maximum.u.values[0], eye->u.values[0] + walk->level_distance);
    maximum.u.values[2] = RS_minPlain(maximum.u.values[2], eye->u.values[2] + walk->level_distance);

    view_grid->left = MAX(fn_8003E69C(minimum.u.values[0]), walk->map->left);
    view_grid->top = MAX(fn_8003E69C(minimum.u.values[2]), walk->map->top);
    view_grid->right = MIN(fn_8003E69C(maximum.u.values[0]), walk->map->right);
    view_grid->bottom = MIN(fn_8003E69C(maximum.u.values[2]), walk->map->bottom);

    if (view_grid->right - view_grid->left + 1 > MAX_VIEW_CELLS)
        view_grid->right = view_grid->left + MAX_VIEW_CELLS - 1;
    if (view_grid->bottom - view_grid->top + 1 > MAX_VIEW_CELLS)
        view_grid->bottom = view_grid->top + MAX_VIEW_CELLS - 1;
    view_grid->width = MAX(view_grid->right - view_grid->left + 1, 1);
    view_grid->height = MAX(view_grid->bottom - view_grid->top + 1, 1);

    RS_memClear(view_grid->cells, view_grid->width * view_grid->height * sizeof(LandscapeCellDraw));
    RS_memSetWords(view_grid->level_spans[0] - view_grid->level_rows[0], EMPTY_SPAN, view_grid->span_count * sizeof(LandscapeSpan));
}

// Finds for each row of the map the first and the last cell that a view can see. It walks down along both sides of the outline of what the camera sees,
// and leaves out what is too far away or outside the map.
void RS_landscapeWalkFindSpans(LandscapeWalk *walk, LandscapeViewGrid *view_grid)
{
    // For each side of the outline, as a part of the line that it is on now: where that leaves the current row and the current column.
    float next_row[2];
    float next_column[2];
    short columns[2];
    short corners[2]; // of the outline: where the line ends
    LandscapeSpan limits;
    LandscapeSpan circle; // what is near enough
    LandscapeEnds offsets;
    float row_offset;
    LandscapeEnds distances;
    short previous_columns[2];
    float column_steps[2];
    short directions[2]; // 1: to the right, 0: to the left
    float row_steps[2];
    short line_row[1];
    LandscapeSpan span;

    next_column[0] = next_row[0] = next_column[1] = next_row[1] = 1.0f;
    columns[0] = columns[1] = 0;
    corners[0] = corners[1] = -1;
    limits.RS_set(view_grid->left, view_grid->right);
    RS_landscapeWalkStartCircle(&circle, &offsets, &row_offset, &distances, view_grid, walk);
    walk->eye_span = 0;

    short count = 0;

    for (short row = walk->first_row; row <= view_grid->bottom; row++) {
        previous_columns[0] = columns[0];
        previous_columns[1] = columns[1];
        for (short side = 0; side <= 1; side++) {
            while (next_column[side] < next_row[side]) {
                next_column[side] += column_steps[side];
                columns[side] += directions[side] * 2 - 1;
            }
            if (next_column[side] >= 1.0f && next_row[side] >= 1.0f)
                RS_landscapeWalkNextEdge(walk, side--, next_column, next_row, column_steps, row_steps, columns, previous_columns, line_row,
                                         directions, corners);
        }

        if (row >= view_grid->top) {
            RS_landscapeWalkNextCircleRow(&circle, &offsets, &row_offset, &distances, &view_grid->column, walk);
            span.RS_set(MIN(previous_columns[0], columns[0]), MAX(previous_columns[1], columns[1]));
            span.RS_clip(circle);
            span.RS_clip(limits);
            if (span.first <= span.last) {
                if (count == 0)
                    walk->eye_span = view_grid->row - row;
                landscape_spans[count++] = span;
            } else if (count != 0) {
                break;
            }
        }

        next_row[0] = MIN(next_row[0] + row_steps[0], 1.0f);
        next_row[1] = MIN(next_row[1] + row_steps[1], 1.0f);
        line_row[0]++;
    }
    walk->last_span = count - 1;
}

// The next edge on one side (0: left, 1: right) of the outline of what a view sees: the parts of the edge where it leaves the current column and the
// current row, and how much further that is from one to the next.
void RS_landscapeWalkNextEdge(LandscapeWalk *walk, int side, float *next_column, float *next_row, float *column_steps, float *row_steps,
                              short *columns, short *previous_columns, short *row, short *directions, short *corners)
{
    if (corners[side] == -1) {
        corners[side] = walk->outline_start[1 - side];
        columns[side] = fn_8003E69C(walk->outline[corners[side]].u.values[0]);
        *row = fn_8003E69C(walk->outline[corners[side]].u.values[2]);
        previous_columns[side] = columns[side];
    }

    int from = corners[side];
    int to;

    if (side == 0)
        to = --corners[0];
    else
        to = ++corners[side];

    if (from == walk->outline_end[0]) {
        row_steps[side] = 0.0f;
        next_row[side] = 0.0f;
        next_column[side] = 0.0f;
        return;
    }

    Vec3 start;
    Vec3 edge;

    start.u.values[0] = walk->outline[from].u.values[0];
    start.u.values[2] = walk->outline[from].u.values[2];
    edge.u.values[0] = walk->outline[to].u.values[0] - start.u.values[0];
    edge.u.values[2] = walk->outline[to].u.values[2] - start.u.values[2];

    int goes_right = edge.u.values[0] > 0.0f;

    if (goes_right != directions[side]) {
        previous_columns[side] = columns[side];
        directions[side] = goes_right;
    }

    if (edge.u.values[0] == 0.0f) {
        column_steps[side] = 0.0f;
        next_column[side] = 1.0f;
    } else {
        column_steps[side] = 1.0f / edge.u.values[0];
        next_column[side] = (columns[side] + goes_right - start.u.values[0]) * column_steps[side];
    }
    if (edge.u.values[2] == 0.0f) {
        row_steps[side] = 0.0f;
        next_row[side] = 1.0f;
    } else {
        row_steps[side] = 1.0f / edge.u.values[2];
        next_row[side] = RS_minPlain((*row + 1 - start.u.values[2]) * row_steps[side], 1.0f);
    }
    column_steps[side] = RS_abs(column_steps[side]);
    row_steps[side] = RS_abs(row_steps[side]);
}

// Moves the two ends of a row of cells to where the ground is a certain distance away, and goes on to the next row. The squares of the distances are kept
// up to date by adding differences: (x + 1) * (x + 1) = x * x + 2 * x + 1. Everything is counted in cells.
void RS_landscapeWalkNextCircleRow(LandscapeSpan *span, LandscapeEnds *offsets, float *row_offset, LandscapeEnds *distances, const int *middle,
                                   const LandscapeWalk *walk)
{
    while (distances->first < walk->level_distance_squared) {
        distances->first -= offsets->first * 2.0f - 1.0f;
        offsets->first -= 1.0f;
        span->first--;
    }
    while (span->first < *middle) {
        float distance = distances->first + offsets->first * 2.0f + 1.0f;

        if (distance < walk->level_distance_squared)
            break;
        distances->first = distance;
        offsets->first += 1.0f;
        span->first++;
    }
    while (distances->last < walk->level_distance_squared) {
        distances->last += offsets->last * 2.0f + 1.0f;
        offsets->last += 1.0f;
        span->last++;
    }
    while (span->last >= *middle) {
        float distance = offsets->last * 2.0f - 1.0f;

        distance = distances->last - distance;

        if (distance < walk->level_distance_squared)
            break;
        distances->last = distance;
        offsets->last -= 1.0f;
        span->last--;
    }

    distances->first += *row_offset * 2.0f + 1.0f;
    distances->last += *row_offset * 2.0f + 1.0f;
    *row_offset += 1.0f;
}

// Goes through all cells that a view sees, row after row: from the camera up, then from it down, and in each row away from its column on both sides.
void RS_landscapeWalkCells(LandscapeWalk *walk, LandscapeView *view, LandscapeViewGrid *view_grid, unsigned char grid_index)
{
    short column;
    short row;
    unsigned char level;
    float distance;
    float distance_step;
    float level_end;
    LandscapeTileList *tile_list;
    const LandscapeCell *map_cell;
    const LandscapeCellHeights *heights;
    LandscapeCellDraw *cell;
    float floor_height;
    float ceiling_height;
    unsigned int water_bits;
    int has_water;
    int unk_r8; // UNUSED: never read here
    float negated_lowest;
    float highest;

    if (!RS_landscapeWalkFirstCell(walk, view_grid, &column, &row))
        return;
    RS_landscapeWalkStartRow(walk, view_grid, column, row, &distance, &distance_step, &level_end, &tile_list, &level);
    RS_landscapeWalkFindMapCell(walk, column, row, &map_cell, &heights, grid_index);
    RS_landscapeWalkGetHeightLimits(walk, view_grid, column, row, &cell, &floor_height, &ceiling_height);
    RS_landscapeWalkFindWater(walk, column, row, &water_bits, &has_water, &unk_r8, &negated_lowest, &highest);
    for (;;) {
        RS_landscapeWalkRow(walk, view, view_grid, grid_index, level, column, row, has_water, water_bits, view->grids, tile_list, cell, map_cell, heights,
                    floor_height, ceiling_height, distance, distance_step, level_end, walk->cell_units_squared_twice, walk->border_end, negated_lowest, highest);
        *walk->span_end = walk->end_column - walk->column_step;
        if (!RS_landscapeWalkNextRow(walk, view_grid, &column, &row))
            return;
        // The same as before the loop: the calls stand twice in the game, too.
        RS_landscapeWalkStartRow(walk, view_grid, column, row, &distance, &distance_step, &level_end, &tile_list, &level);
        RS_landscapeWalkFindMapCell(walk, column, row, &map_cell, &heights, grid_index);
        RS_landscapeWalkGetHeightLimits(walk, view_grid, column, row, &cell, &floor_height, &ceiling_height);
        RS_landscapeWalkFindWater(walk, column, row, &water_bits, &has_water, &unk_r8, &negated_lowest, &highest);
    }
}

// Finds the cell where the walk through the cells of a view starts: the one of the camera, or the nearest one to it that is in view.
int RS_landscapeWalkFirstCell(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, short *column, short *row)
{
    short row_offset;

    if (walk->last_span == -1)
        return 0;

    if (walk->eye_span < 0) {
        walk->current_span = 0;
        walk->row_step = 1;
        walk->final_span = walk->last_span + 1;
        row_offset = -walk->eye_span;
    } else if (walk->eye_span > walk->last_span) {
        walk->current_span = walk->last_span;
        walk->row_step = -1;
        walk->final_span = -1;
        row_offset = walk->last_span - walk->eye_span;
    } else {
        walk->current_span = walk->eye_span;
        walk->row_step = -1;
        walk->final_span = -1;
        row_offset = 0;
    }

    int first = landscape_spans[walk->current_span].first;
    int last = landscape_spans[walk->current_span].last;

    *column = MIN(MAX(view_grid->column, first), last);
    *row = view_grid->row + row_offset;

    walk->column_step = view_grid->column <= *column ? 1 : -1;
    walk->end_column = walk->column_step > 0 ? last + 1 : first - 1;
    walk->plane_step = 1;
    return 1;
}

// Which way the row is walked through, and the first column behind it.
static inline void RS_startRow(LandscapeWalk *walk, int step, short end_column)
{
    walk->column_step = step;
    walk->end_column = end_column;
}

// Finds the cell where the walk through the cells of a view goes on after the end of a row: first to the left of the camera in the same row, then in the
// next row. After the last row above the camera come those below it. Returns 0 at the end.
int RS_landscapeWalkNextRow(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, short *column, short *row)
{
    if (walk->column_step > 0 && landscape_spans[walk->current_span].first < view_grid->column) {
        *column = MIN(landscape_spans[walk->current_span].last, view_grid->column - 1);
        RS_startRow(walk, -1, landscape_spans[walk->current_span].first - 1);
        return 1;
    }

    *row += walk->row_step;
    walk->current_span += walk->row_step;
    if (walk->current_span == walk->final_span) {
        if (walk->row_step > 0 || walk->row_step < 0 && walk->last_span <= walk->eye_span)
            return 0;
        walk->row_step = 1;
        walk->final_span = walk->last_span + 1;
        walk->current_span = walk->eye_span + 1;
        *row = view_grid->row + 1;
    }

    if (landscape_spans[walk->current_span].last >= view_grid->column) {
        *column = MAX(landscape_spans[walk->current_span].first, view_grid->column);
        RS_startRow(walk, 1, landscape_spans[walk->current_span].last + 1);
    } else {
        *column = MIN(landscape_spans[walk->current_span].last, view_grid->column - 1);
        RS_startRow(walk, -1, landscape_spans[walk->current_span].first - 1);
    }
    return 1;
}

// Works out how high the sides of what the camera sees are at a cell: the highest one of those below the view, and the same for those above it (their
// heights have the other sign).
void RS_landscapeWalkGetHeightLimits(LandscapeWalk *walk, LandscapeViewGrid *view_grid, int column, int row, LandscapeCellDraw **cell,
                                     float *floor_height, float *ceiling_height)
{
    *cell = &view_grid->cells[(short)(column - view_grid->left) + (short)(row - view_grid->top) * view_grid->width];

    int last = walk->plane_count - 1;
    int i;

    if (walk->column_step != walk->plane_step) {
        for (i = 0; i <= last; i++)
            walk->plane_column_steps[i] = -walk->plane_column_steps[i];
        walk->plane_step = walk->column_step;
    }

    float columns;
    float rows;

    if (walk->column_step > 0)
        columns = column - view_grid->column;
    else
        columns = view_grid->column - column;
    rows = row - view_grid->row;
    for (i = 0; i <= last; i++)
        walk->plane_heights[i] = walk->plane_offsets[i] + columns * walk->plane_column_steps[i] + rows * walk->plane_row_steps[i];

    float highest_floor = walk->plane_heights[0];
    int end = last - walk->ceiling_count;

    for (i = 1; i < walk->floor_count; i++)
        highest_floor = MAX(highest_floor, walk->plane_heights[i]);

    float highest_ceiling = walk->plane_heights[last];

    for (i = last - 1; i > end; i--)
        highest_ceiling = MAX(highest_ceiling, walk->plane_heights[i]);
    *floor_height = highest_floor;
    *ceiling_height = highest_ceiling;
}

// Frees what RS_landscapeViewsInit made for the views of the ground.
void RS_landscapeViewsFree()
{
    RS_memFree(current_landscape->views);
    current_landscape->views = 0;
}

// Works out which cells of the ground a view sees, for some of its grids, and puts them into the lists of their tiles.
void RS_landscapeViewFindCells(unsigned char view_index, unsigned short tile_count, unsigned char first_grid, unsigned char last_grid)
{
    LandscapeView *view = &current_landscape->views[view_index];
    const ViewCamera *camera = RS_viewGet(view_index)->camera;

    LandscapeWalk *walk = &view->walk;

    RS_landscapeViewBegin(view, camera, tile_count);
    for (unsigned char i = first_grid; i <= last_grid; i++) {
        LandscapeViewGrid *grid = view->grids[i];

        if (grid) {
            RS_landscapeWalkInit(walk, view, camera, i);
            RS_landscapeWalkSetCorners(walk, grid, camera, i);
            RS_landscapeWalkFindSpans(walk, grid);
            RS_landscapeWalkCells(walk, view, grid, i);
        }
    }
    RS_landscapeViewEnd(view, camera);
}

// The cell of the ground at a place, if a view sees it, else 0.
LandscapeCellDraw *RS_landscapeGetVisibleCell(int view, int grid, int column, int row)
{
    LandscapeViewGrid *view_grid = current_landscape->views[view].grids[grid];

    if (!view_grid || column < view_grid->left || row < view_grid->top || column > view_grid->right || row > view_grid->bottom)
        return 0;

    LandscapeCellDraw *cell = &view_grid->cells[column - view_grid->left + (row - view_grid->top) * view_grid->width];

    return cell->flags & LANDSCAPE_CELL_IN_VIEW ? cell : 0;
}

// Which cells of a grid a circle on the ground covers, without those that the view does not see. Nothing: left and top are 1, right and bottom are 0.
void RS_landscapeGetCellsInCircle(int *left, int *top, int *right, int *bottom, int view, unsigned char grid_index, const Vec3 *center, float radius)
{
    LandscapeGrid *grid = &current_landscape->data->grids[grid_index];
    Vec3 place;

    PSMTXMultVec(&place, grid->world_to_map, center);
    radius *= grid->scale;
    *left = (short)(place.u.values[0] - radius);
    *top = (short)(place.u.values[2] - radius);
    *right = (short)(place.u.values[0] + radius);
    *bottom = (short)(place.u.values[2] + radius);

    const LandscapeViewGrid *view_grid = current_landscape->views[view].grids[grid_index];

    if (view_grid) {
        *left = MAX(*left, view_grid->left);
        *top = MAX(*top, view_grid->top);
        *right = MIN(*right, view_grid->right);
        *bottom = MIN(*bottom, view_grid->bottom);
    } else {
        *left = 1;
        *top = 1;
        *right = 0;
        *bottom = 0;
    }
}

// Whether the ground that a view sees nearby has bump maps: only the cells in the first list of tiles are looked at, as RS_landscapeDrawCells draws the relief
// for no others.
int RS_landscapeViewHasBumps(unsigned char view)
{
    const LandscapeData *data = current_landscape->data;
    const LandscapeTileList *list = current_landscape->views[view].tile_lists[0];
    unsigned short tile_count = data->tile_count;
    int all_have_bumps = data->flags & LANDSCAPE_HAS_BUMPS;

    for (unsigned short i = 0; i < tile_count; i++, list++) {
        if (list->first == NO_LANDSCAPE_CELL)
            continue;
        if (all_have_bumps)
            return 1;

        unsigned int tile = data->tiles[i].value;
        unsigned int count = LANDSCAPE_TILE_COUNT(tile);

        for (unsigned short j = 0; j < count; j++) {
            const LandscapeMaterial *material = &data->materials[LANDSCAPE_TILE_MATERIAL(tile)];
            if (material->flags & LANDSCAPE_MATERIAL_BUMPS)
                return 1;
            tile >>= LANDSCAPE_TILE_BITS;
        }
    }
    return 0;
}

// Starts a view for this frame: no tile has cells to draw yet. Works out the levels of detail again if the height of the camera changes them.
void RS_landscapeViewBegin(LandscapeView *view, const ViewCamera *camera, unsigned short tile_count)
{
    RS_memSetWords(view->tile_lists[0], -1, tile_count * LANDSCAPE_TILE_LIST_COUNT * sizeof(LandscapeTileList));
    view->is_water_visible = 0;
    view->water_distance = 1e37f;

    float lod_bias = RS_landscapeGetLodBias(camera);
    float lod_scale = RS_landscapeGetLodScale();

    if (lod_bias != view->lod_bias || lod_scale != view->lod_scale)
        RS_landscapeViewSetLevels(view, lod_bias, lod_scale);

    for (unsigned char i = 0; i < 2; i++) {
        LandscapeViewGrid *grid = view->grids[i];

        if (grid) {
            grid->left = grid->top = 1; // nothing: its right side is left of its left one
            grid->right = grid->bottom = 0;
        }
    }
}

// Finishes a view for this frame: if it sees water, turns the smallest distance to a cell with some, which is a square and in units of the vertices, into one
// in the world from the camera to the water.
void RS_landscapeViewEnd(LandscapeView *view, const ViewCamera *camera)
{
    if (view->water_distance < 1e37f) {
        view->is_water_visible = 1;

        const LandscapeGrid *grid = &current_landscape->data->grids[1];
        float distance = RS_sqrt(view->water_distance) * (grid->cell_size / (grid->cell_squares * grid->cell_blocks));
        float height = camera->position.u.values[1] - current_landscape->water_height;

        view->water_distance = RS_sqrt(distance * distance + height * height);
    }
}

// A length that all distances of the levels of detail get shorter by, for the height of the camera: between the two of LandscapeSettings::lod_bias, or 0 if the
// level has none.
float RS_landscapeGetLodBias(const ViewCamera *camera)
{
    const LandscapeSettings *settings = current_landscape->settings;
    float low = settings->lod_bias_height[0];
    float high = settings->lod_bias_height[1];

    float bias;

    if (high > low) {
        float height = camera->position.u.values[1] - current_landscape->data->corner.u.values[1];

        bias = RS_clamp(((high - height) * settings->lod_bias[0] + (height - low) * settings->lod_bias[1]) / (high - low), settings->lod_bias[0],
            settings->lod_bias[1]);
    } else {
        bias = 0.0f;
    }
    return bias;
}

// What the distances of the levels of detail are multiplied with: the setting of the level is only for a split screen, one view alone gets 1.
float RS_landscapeGetLodScale()
{
    return RS_viewGetCount() != 1 ? current_landscape->settings->lod_scale : 1.0f;
}

// Works out for a view where the levels of detail begin and end, for both grids of the ground.
void RS_landscapeViewSetLevels(LandscapeView *view, float lod_bias, float lod_scale)
{
    const float *distances = current_landscape->settings->lod;
    const LandscapeGrid *grids = current_landscape->data->grids;
    const LandscapeGrid *last_grid = &grids[1];
    float border = RS_landscapeSetGridBorder(&view->border, last_grid, &distances[grids->level_count], lod_scale, lod_bias);

    RS_landscapeSetHorizon(&view->sink, last_grid, &distances[grids->level_count], lod_bias);
    for (unsigned char i = 0; i < 2; i++) {
        if (distances[grids->level_count - 1] > 0.0f)
            RS_landscapeGridSetLevels(&view->levels[i], &grids[i], distances, lod_scale, lod_bias, i, border);
        distances += grids[i].level_count;
    }
    view->lod_bias = lod_bias;
    view->lod_scale = lod_scale;
}

static inline float RS_square_2(float value) { return value * value; }

// Works out where the two grids of the ground meet in a view: the last level of the first one changes into the first one of the second from start on.
// Returns where that is, or 0 if there is no room for it.
float RS_landscapeSetGridBorder(LandscapeBorder *border, const LandscapeGrid *grid, const float *distances, float lod_scale, float lod_bias)
{
    float scale = 1.0f / current_landscape->data->corner_distance;
    float distance = distances[-1] * lod_scale - lod_bias;
    float end = (distance - grid[-1].level_overlap * 3.0f) * scale;
    float start = (distances[-2] * lod_scale - lod_bias + grid[-1].level_overlap * 2.0f) * scale;

    start += (end - start) * (1.0f - current_landscape->settings->transition_length);
    if (end <= 0.0f || start >= end) {
        border->outer = border->inner = border->scale = border->start = 0.0f;
        return 0.0f;
    }

    float result = start;

    border->start = RS_square_2(result);
    border->scale = 1.0f / (end * end - border->start);
    // BUG (probably): result has been multiplied by scale already.
    start = (result - grid->level_overlap) * scale;
    end = (distance - grid[-1].level_overlap * 2.0f + grid->level_overlap) * scale;
    border->inner = RS_square_2(start);
    border->outer = RS_square_2(end);
    return result;
}

// Works out from where on the ground sinks to the horizon in a view: over the last level of detail. Without LandscapeSettings::horizon_morph it does not.
void RS_landscapeSetHorizon(LandscapeSink *sink, const LandscapeGrid *grid, const float *distances, float lod_bias)
{
    float scale = 1.0f / current_landscape->data->corner_distance;

    if (current_landscape->settings->horizon_morph) {
        float start = (distances[grid->level_count - 2] - lod_bias + grid->level_overlap * 2.0f) * scale;
        float end = distances[grid->level_count - 1] * scale;

        sink->start = start * start;
        sink->scale = 1.0f / (end * end - sink->start);
    } else {
        sink->scale = sink->start = 0.0f;
    }
}

// Where RS_landscapeWalkNextCircleRow starts: an empty span at the column of the camera, in the first row of the view, and how far its two ends are from the
// camera, which is the first one of the corners.
void RS_landscapeWalkStartCircle(LandscapeSpan *span, LandscapeEnds *offsets, float *row_offset, LandscapeEnds *distances,
                                 const LandscapeViewGrid *view_grid, const LandscapeWalk *walk)
{
    float column = view_grid->column;
    float row = view_grid->top;
    float left = column - 0.5f - walk->corners[0].u.values[0];
    float right = column + 0.5f - walk->corners[0].u.values[0];
    float down = row + 0.5f - walk->corners[0].u.values[2];

    offsets->first = left;
    offsets->last = right;
    *row_offset = down;
    distances->first = left * left + down * down;
    distances->last = right * right + down * down;
    span->RS_set(view_grid->column, view_grid->column - 1);
}

// Starts the walk through a row of cells: how far the first cell is from the camera, which level of detail it has, and how the distance grows from one
// cell to the next.
void RS_landscapeWalkStartRow(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, short column, int row, float *distance, float *distance_step,
                              float *level_end, LandscapeTileList **tile_list, unsigned char *level)
{
    float x = (float)(short)(column << walk->shift) - walk->middle_x;
    float z = (float)(short)(row << walk->shift) - walk->middle_z;

    *distance = x * x + z * z;
    *distance_step = walk->cell_units_twice * (walk->column_step > 0 ? x : -x) + walk->cell_units_squared;

    unsigned int i = walk->last_level;

    while (*distance < walk->level_begins[i])
        i--;
    *level_end = walk->level_begins[i + 1];
    *tile_list = walk->level_lists[i];
    *level = i;

    LandscapeSpan *span = &view_grid->level_spans[i][row - view_grid->row];

    if (walk->column_step > 0) {
        span->first = MIN(span->first, column);
        walk->span_end = &span->last;
    } else {
        span->last = MAX(span->last, column);
        walk->span_end = &span->first;
    }
}

// Goes over to the next level of detail in a row of cells: ends the span of the old level and begins the one of the new level.
void RS_landscapeWalkNextLevel(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, int column, int row, float *level_end,
                               LandscapeTileList **tile_list, unsigned char *level)
{
    int new_level = ++*level;

    *level_end = walk->level_begins[new_level + 1];
    *tile_list = walk->level_lists[new_level];
    *walk->span_end = column;

    LandscapeSpan *span = &view_grid->level_spans[new_level][row - view_grid->row];

    if (walk->column_step > 0) {
        span->first = MIN(span->first, column + 1);
        walk->span_end = &span->last;
    } else {
        span->last = MAX(span->last, column - 1);
        walk->span_end = &span->first;
    }
}

// Finds a cell in the map with its heights: in the map itself, or for the first grid in the block that the cell of the map has. Without a block both
// pointers stay as they are.
void RS_landscapeWalkFindMapCell(LandscapeWalk *walk, int column, int row, const LandscapeCell **cell, const LandscapeCellHeights **heights,
                                 int grid_index)
{
    const LandscapeMap *map = current_landscape->data->map;

    if (grid_index == 1) {
        walk->cell_end = walk->end_column + walk->column_step;
        *cell = &map->cells[column + row * map->width];
        *heights = &map->heights[column + row * map->width];
        return;
    }
    if (column == walk->end_column)
        return;

    walk->cell_end = walk->column_step > 0 ? (column + 16) & ~15 : (column & ~15) - 1;

    int block = map->cells[(column >> 4) + (row >> 4) * map->width].block;

    if (block == NO_LANDSCAPE_BLOCK)
        return;

    int index = block * 256 + (column & 15) + (row & 15) * 16;

    *cell = &map->block_cells[index];
    *heights = &map->block_heights[index];
}

// Finds the water from a cell on, if the ground has any: a bit for each cell of this part of the row, and between which heights it is (negated_lowest has the
// other sign, like the planes above the view).
void RS_landscapeWalkFindWater(LandscapeWalk *walk, int column, int row, unsigned int *water_bits, int *has_water, int *unk_r8, float *negated_lowest,
                               float *highest)
{
    *has_water = 0;
    *unk_r8 = 0; // UNUSED: RS_landscapeWalkCells does not look at it
    if (current_landscape->data->water_count == 1) {
        const LandscapeWater *water = current_landscape->data->water;

        *has_water = 1;
        *negated_lowest = water->lowest_start; // set again below: the game does it twice, too
        *highest = water->highest_place;
        *negated_lowest = -water->lowest_start;
        walk->water_bits = &water->cells[(column >> 5) + row * water->row_words];
        walk->water_end = walk->column_step == 1 ? column | 31 : column & ~31;
        *water_bits = *walk->water_bits;
    }
}

// Whether a cell of the map is drawn although there are smaller cells, too: outside their part of the view, or where they end. There it goes into the last list
// of tiles, whose cells are mixed with them.
int RS_landscapeWalkIsMapCellDrawn(const LandscapeWalk *walk, const LandscapeView *view, unsigned short *flags, int column, int row,
                                   LandscapeTileList **tile_list, float distance)
{
    const LandscapeViewGrid *grid = view->grids[0];

    if (!grid || column < grid->left >> 4 || column > grid->right >> 4 || row < grid->top >> 4 || row > grid->bottom >> 4)
        return 1;
    if (distance <= walk->border_start)
        return 0;
    *flags |= LANDSCAPE_CELL_BORDER;
    *tile_list = view->tile_lists[4];
    return 1;
}

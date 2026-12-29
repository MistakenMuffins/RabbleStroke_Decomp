#include "arcade/arcade.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "math_asm.h"
#include "shading/tev.h"

// The normal of a corner while it is mixed with others.
struct CornerNormal {
    int x;
    int y;
    int z;
};

// These work with a group of locals that begin with the same word: own_height, own_shade, own_normal and so on. A height is halved: that is what the vertices
// have.
#define READ_CORNER(values, corner) \
    values##_shade = (corner)->shade; \
    values##_height = (corner)->height >> 1; \
    values##_normal.x = (corner)->normal[0]; \
    values##_normal.y = (corner)->normal[1]; \
    values##_normal.z = (corner)->normal[2]

#define COPY_CORNER(values, other) \
    values##_height = other##_height; \
    values##_shade = other##_shade; \
    values##_normal.x = other##_normal.x; \
    values##_normal.y = other##_normal.y; \
    values##_normal.z = other##_normal.z

#define COPY_CORNER_WITH_WATER(values, other) \
    values##_height = other##_height; \
    values##_water = other##_water; \
    values##_shade = other##_shade; \
    values##_normal[0] = other##_normal[0]; \
    values##_normal[1] = other##_normal[1]; \
    values##_normal[2] = other##_normal[2]

// The flags of a cell that say whether it gets its vertices in RS_landscapeMakeRowVertices and RS_landscapeWaterMakeRowVertices.
#define LEVEL_OR_VIEW (LANDSCAPE_CELL_BORDER | LANDSCAPE_CELL_IN_VIEW | LANDSCAPE_CELL_LEVEL)
#define WATER_OR_LEVEL (LANDSCAPE_CELL_SHOWS_WATER | LANDSCAPE_CELL_LEVEL)

// Makes the vertices of a view for this frame: for both grids and each of their levels of detail, one row of cells after the other, first the ground and then
// the water. The ends of each row come from LandscapeViewGrid::level_spans. The cells of the map at the finest level are gone through twice if there are
// smaller cells, too: the second time for those with LANDSCAPE_CELL_BORDER.
void RS_landscapeMakeViewVertices(LandscapeView *view, unsigned char index)
{
    unsigned char level;
    unsigned char total_level = 0; // counts the levels of both grids: the number of the square of corners
    unsigned char corner_shift;
    unsigned char step;
    unsigned char squares;
    unsigned char shift;
    short start; // the first and the last cell of a row that is in the grid
    short end;
    const LandscapeSpan *span;
    short row;

    RS_landscapeSetTransTweak(current_landscape->settings->trans_tweak_threshold, current_landscape->settings->trans_tweak_height);

    float eye_x = view->eye.u.values[0];
    float eye_z = view->eye.u.values[2];

    for (unsigned char grid_index = 0; grid_index <= 1; grid_index++) {
        LandscapeViewGrid *view_grid = view->grids[grid_index];
        const LandscapeGrid *grid = &current_landscape->data->grids[grid_index];
        shift = grid->cell_shift;
        corner_shift = shift - 3; // at the finest level a cell has 8 corners from side to side
        step = grid->cell_blocks; // from one corner to the next at the finest level, in units of the vertices
        squares = grid->cell_squares;

        for (level = 0; level < grid->level_count; level++, total_level++, corner_shift++, step <<= 1, squares >>= 1) {
            if (view_grid && view_grid->right >= view_grid->left && view_grid->bottom >= view_grid->top) {
                short first_row = view_grid->row - view_grid->top - view_grid->level_rows[level];
                short last_row = view_grid->row - view_grid->top + view_grid->level_rows[level];
                int top = -view_grid->level_rows[level];
                const LandscapeSpan *first_span = &view_grid->level_spans[level][first_row < 0 ? top - first_row : top];

                first_row = first_row < 0 ? 0 : first_row;
                last_row = last_row > view_grid->height - 1 ? view_grid->height - 1 : last_row;

                LandscapeCornerWriter write_corner;
                LandscapeRowWriter write_row;
                LandscapeRowWriter write_middle_row;
                float morph_start;
                float morph_scale;

                if (grid->level_flags[level] & LANDSCAPE_LEVEL_IS_FLAT) {
                    write_corner = RS_landscapeWriteHorizonVertex;
                    write_middle_row = RS_landscapeWriteHorizonRow;
                    write_row = RS_landscapeWriteHorizonRow;
                    morph_start = view->sink.start;
                    morph_scale = view->sink.scale;
                } else {
                    write_corner = RS_landscapeWriteMorphVertex;
                    write_row = RS_landscapeWriteMorphRow;
                    write_middle_row = RS_landscapeWriteMorphMiddleRow;
                    morph_start = view->levels[grid_index].morph_starts[level];
                    morph_scale = view->levels[grid_index].morph_scales[level];
                    landscape_odd_mask = grid_index == 0 && level == grid->level_count - 1 ? 1 : 0;
                }

                short rounds = 1;

                if (grid_index == 1 && level == 0 && view->grids[0])
                    rounds = 2;

                for (short round = 0; round < rounds; round++) {
                    if (round == 1) {
                        write_middle_row = RS_landscapeWriteBorderRow;
                        write_row = RS_landscapeWriteBorderRow;
                        morph_start = view->border.start;
                        morph_scale = view->border.scale;
                        write_corner = RS_landscapeWriteBorderVertex;
                    }

                    span = first_span;

                    for (row = first_row; row <= last_row; row++) {
                        int first = span->first;
                        short last = span->last;

                        span++;
                        if (first <= last) {
                            start = first - view_grid->left < 0 ? 0 : first - view_grid->left;
                            end = last - view_grid->left > view_grid->width - 1 ? view_grid->width - 1 : last - view_grid->left;

                            if (start <= end) {
                                short count = end - start + 1;
                                unsigned short column = first;

                                RS_landscapeMakeRowVertices(&view_grid->cells[start + row * view_grid->width], count, column, row + view_grid->top,
                                                            index, level, total_level, grid_index, round != 0, step, squares, shift, corner_shift, write_corner, write_row, write_middle_row, morph_start, morph_scale, eye_x, eye_z);
                            }
                        }
                    }
                }

                if (current_landscape->data->water_count == 1) {
                    if (grid->level_flags[level] & LANDSCAPE_LEVEL_IS_FLAT) {
                        write_corner = RS_landscapeWaterWriteHorizonVertex;
                        write_middle_row = RS_landscapeWaterWriteHorizonRow;
                        write_row = RS_landscapeWaterWriteHorizonRow;
                    } else {
                        write_corner = RS_landscapeWaterWriteMorphVertex;
                        write_row = RS_landscapeWaterWriteMorphRow;
                        write_middle_row = RS_landscapeWaterWriteMorphMiddleRow;
                    }

                    span = first_span;

                    for (row = first_row; row <= last_row; row++) {
                        int first = span->first;
                        short last = span->last;

                        span++;
                        if (first <= last) {
                            start = first - view_grid->left < 0 ? 0 : first - view_grid->left;
                            end = last - view_grid->left > view_grid->width - 1 ? view_grid->width - 1 : last - view_grid->left;

                            if (start <= end) {
                                short count = end - start + 1;
                                unsigned short column = first;

                                RS_landscapeWaterMakeRowVertices(&view_grid->cells[start + row * view_grid->width],
                                                                 &view_grid->water[start
                                                                     + row * view_grid->width], count, column, row + view_grid->top, index, level, total_level, step, squares, shift, corner_shift, write_corner, write_row, write_middle_row, morph_start, morph_scale, eye_x, eye_z);
                            }
                        }
                    }
                }
            }
        }
    }
}

// Draws one cell of the ground with indexes, as strips of triangles, for a plane of the grass: for each vertex the number of a texture matrix, its position,
// normal and shade, then the numbers of its tint and of its place on the mask, in tables with 8 * 8 and 9 * 9 entries for the whole cell.
void RS_landscapeDrawCellGrass(const LandscapeCellDraw *cell, int grid_index, unsigned char matrix_index)
{
    int level = cell->flags & LANDSCAPE_CELL_LEVEL;
    unsigned short squares = current_landscape->data->grids[grid_index].cell_squares >> level;
    int step = 1 << level;
    unsigned short vertex = cell->first_vertex;
    unsigned short row_vertices = cell->row_vertices;
    unsigned char matrix = matrix_index * 2 + TEXTURE_MATRIX_1; // each one has two rows
    unsigned short count = (squares + 1) * 2;
    int row = 0;

    for (int i = 0; i < squares; i++) {
        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, count);

        unsigned short upper = vertex;
        unsigned short lower = vertex + row_vertices;
        int next_row = row + step;
        int column = 0;

        for (int j = 0; j <= squares; j++) {
            RS_writeByteIndex(matrix);
            RS_writeIndex(upper);
            RS_writeIndex(upper);
            RS_writeIndex(upper);
            RS_writeTexCoord((column & 7) + row * 8, column + row * 9);
            RS_writeByteIndex(matrix);
            RS_writeIndex(lower);
            RS_writeIndex(lower);
            RS_writeIndex(lower);
            RS_writeTexCoord((column & 7) | (next_row & 7) << 3, column + next_row * 9);
            upper++;
            lower++;
            column += step;
        }
        vertex += row_vertices;
        row = next_row;
    }
}

// The same as RS_landscapeDrawCellGrass for a plane of the pebbles: without the number of the matrix and without a tint.
void RS_landscapeDrawCellPebbles(const LandscapeCellDraw *cell, int grid_index)
{
    int level = cell->flags & LANDSCAPE_CELL_LEVEL;
    unsigned short squares = current_landscape->data->grids[grid_index].cell_squares >> level;
    int step = 1 << level;
    unsigned short vertex = cell->first_vertex;
    unsigned short row_vertices = cell->row_vertices;
    unsigned short count = (squares + 1) * 2;
    int row = 0;

    for (int i = 0; i < squares; i++) {
        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, count);

        unsigned short upper = vertex;
        unsigned short lower = vertex + row_vertices;
        int next_row = row + step;
        int column = 0;

        for (int j = 0; j <= squares; j++) {
            RS_writeIndex(upper);
            RS_writeIndex(upper);
            RS_writeIndex(upper);
            RS_writeByteIndex(column + row * 9);
            RS_writeIndex(lower);
            RS_writeIndex(lower);
            RS_writeIndex(lower);
            RS_writeByteIndex(column + next_row * 9);
            upper++;
            lower++;
            column += step;
        }
        vertex += row_vertices;
        row = next_row;
    }
}

// The same as RS_landscapeDrawCellPebbles for the pass that only draws the depth: the vertices have no normal and no shade.
void RS_landscapeDrawCellPebblesDepth(const LandscapeCellDraw *cell, int grid_index)
{
    int level = cell->flags & LANDSCAPE_CELL_LEVEL;
    unsigned short squares = current_landscape->data->grids[grid_index].cell_squares >> level;
    int step = 1 << level;
    unsigned short vertex = cell->first_vertex;
    unsigned short row_vertices = cell->row_vertices;
    unsigned short count = (squares + 1) * 2;
    int row = 0;

    for (int i = 0; i < squares; i++) {
        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, count);

        unsigned short upper = vertex;
        unsigned short lower = vertex + row_vertices;
        int next_row = row + step;
        int column = 0;

        for (int j = 0; j <= squares; j++) {
            RS_writeIndex(upper);
            RS_writeByteIndex(column + row * 9);
            RS_writeIndex(lower);
            RS_writeByteIndex(column + next_row * 9);
            upper++;
            lower++;
            column += step;
        }
        vertex += row_vertices;
        row = next_row;
    }
}

// The same for the pass that draws the colors after the depth: each vertex has its position, its normal and two colors, but no place on the mask.
void RS_landscapeDrawCellPebblesColor(const LandscapeCellDraw *cell, int grid)
{
    unsigned short squares = current_landscape->data->grids[grid].cell_squares >> (cell->flags & LANDSCAPE_CELL_LEVEL);
    unsigned short row_vertices = cell->row_vertices;
    unsigned short first = cell->first_vertex;
    unsigned short count = (squares + 1) * 2;

    for (int row = 0; row < squares; row++) {
        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, count);

        unsigned short upper = first;
        unsigned short lower = first + row_vertices;

        for (int i = 0; i <= squares; i++) {
            GXWGFifo[0].as_u16 = upper; // the same number for each of the four
            GXWGFifo[0].as_u16 = upper;
            GXWGFifo[0].as_u16 = upper;
            GXWGFifo[0].as_u16 = upper;
            GXWGFifo[0].as_u16 = lower;
            GXWGFifo[0].as_u16 = lower;
            GXWGFifo[0].as_u16 = lower;
            GXWGFifo[0].as_u16 = lower;
            upper++;
            lower++;
        }
        first += row_vertices;
    }
}

// Writes the vertices for some ranges of cells in one row, a row of corners after the other. Of the four corners held for each place, the last belongs to this level of
// detail; the other three come from the next, coarser level, whose squares are double the size, so they change every other row.
void RS_landscapeWriteRowVertices(const LandscapeSpan *ranges, int row, unsigned char range_count, int view, unsigned char level, unsigned char step,
                                  unsigned char shift, unsigned char corner_shift, LandscapeCornerWriter write_corner, LandscapeRowWriter write_row, LandscapeRowWriter write_middle_row, float morph_start, float morph_scale, float eye_x, float eye_z)
{
    int columns_left[4];
    int row_columns_left[4];
    int rows_left[4];
    int sizes[4];
    LandscapeCorner *corners[4];
    LandscapeCorner *row_corners[4];
    unsigned char j;
    int skipped;
    unsigned char odd = (row & landscape_odd_mask) << 1; // 1: the corner lies between two columns of the next level, 2: between two rows
    short edge_mask = landscape_odd_mask == 0 ? -1 : 0;
    short first_z = row << shift;
    short last_z = (row + 1) << shift;
    short z = first_z >> corner_shift; // first the row of the corner, below the place of each row of vertices
    int corner_column = (short)(ranges[0].first << shift >> corner_shift);

    RS_landscapeCacheFindCorner(&row_corners[3], &row_columns_left[3], &rows_left[3], &sizes[3], view, level, corner_column, z);
    if (level < LANDSCAPE_LEVEL_COUNT - 1) {
        unsigned char next_level = level + 1;

        corner_column >>= 1;
        z >>= 1;
        RS_landscapeCacheFindCorner(&row_corners[0], &row_columns_left[0], &rows_left[0], &sizes[0], view, next_level, corner_column, z);
        RS_landscapeCacheFindCorner(&row_corners[1], &row_columns_left[1], &rows_left[1], &sizes[1], view, next_level, corner_column + 1, z);
        RS_landscapeCacheFindCorner(&row_corners[2], &row_columns_left[2], &rows_left[2], &sizes[2], view, next_level, corner_column, z + 1);
    }

    for (z = first_z; z <= last_z; z += step) {
        for (j = 0; j <= 3; j++) {
            corners[j] = row_corners[j];
            columns_left[j] = row_columns_left[j];
        }

        for (unsigned char i = 0; i < range_count; i++) {
            odd = (odd & 2) | (ranges[i].first & landscape_odd_mask);
            short first_x = ranges[i].first << shift;
            short last_x = ranges[i].last << shift;
            int morph;
            int morph_step;
            int morph_step_2;

            // The square of the distance goes on from corner to corner by adding two differences.
            float way_x = (first_x + landscape_distance_offset) - eye_x;
            float way_z = (z + landscape_distance_offset) - eye_z;
            float part = (way_x * way_x + way_z * way_z - morph_start) * morph_scale;
            if (part < 8.0f) { // more than that is all the way, and would not fit into morph
                float square = step * step * morph_scale;
                float way_step = 2.0f * way_x * step * morph_scale + square;
                morph = (int)(part * MAX_LANDSCAPE_MORPH);
                morph_step = (int)(way_step * MAX_LANDSCAPE_MORPH);
                morph_step_2 = (int)(square * (2 * MAX_LANDSCAPE_MORPH));
            } else {
                morph = MAX_LANDSCAPE_MORPH;
                morph_step = 0;
                morph_step_2 = 0;
            }

            short count = ((last_x - first_x) >> level) + 1;

            int edge; // how far a corner at the seam to the next level moves to lie on one of that

            if (odd & 2) {
                edge = step & edge_mask;
                write_middle_row(first_x, z, count, step, edge, morph, morph_step, morph_step_2, corners, sizes, columns_left, odd & 1);
            } else {
                if (z == first_z)
                    edge = -step & edge_mask;
                else if (z == last_z)
                    edge = step & edge_mask;
                else
                    edge = 0;
                write_row(first_x, z, count, step, edge, morph, morph_step, morph_step_2, corners, sizes, columns_left, odd & 1);
            }

            if (i < range_count - 1) {
                int gap = ranges[i + 1].first - ranges[i].last;
                int next_step = (gap - (ranges[i].last & landscape_odd_mask)) << shift >> corner_shift >> 1;
                int own_step = (gap << shift >> corner_shift) - 1;

                for (j = 0; j <= 3; j++) {
                    if (columns_left[j] <= 0)
                        columns_left[j] += sizes[j];

                    if (j == 3)
                        skipped = own_step;
                    else
                        skipped = next_step;

                    columns_left[j] -= skipped;
                    if (columns_left[j] <= 0)
                        skipped -= sizes[j];
                    corners[j] += skipped;
                }
            }
        }

        for (j = odd & 2 ? 0 : 3; j <= 3; j++) {
            if (--rows_left[j] == 0)
                skipped = (1 - sizes[j]) * sizes[j];
            else
                skipped = sizes[j];
            row_corners[j] += skipped;
        }
        odd ^= 2;
    }
}

// Writes a vertex of the ground at any level of detail but the last one. With the distance it goes to where the next level has the ground: to one of its
// corners, or to the middle of two of them. Once it is there, the corners at the edge of a cell move on to one of the two, so that no hole is left to
// the coarser cell beside it.
void RS_landscapeWriteMorphVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph)
{
    CornerNormal first_normal;
    CornerNormal second_normal;
    CornerNormal own_normal;
    CornerNormal next_normal;
    int own_height = 0;
    int second_height = 0;
    int first_height = 0;
    int own_shade = 0;
    int second_shade = 0;
    int first_shade = 0;
    int next_height;
    int next_shade;
    const LandscapeCorner *corner;

    if (morph < MAX_LANDSCAPE_MORPH) {
        corner = corners[3];
        READ_CORNER(own, corner);
        if (morph <= 0) {
            morph = 0;
            goto write;
        }
    }

    if (odd == 0) {
        corner = corners[0];
        READ_CORNER(next, corner);
    } else {
        int half = odd >> 1;

        corner = corners[half & odd];
        half++;
        READ_CORNER(first, corner);
        corner = corners[half];
        READ_CORNER(second, corner);
        next_height = (first_height + second_height) >> 1;
        next_normal.x = (second_normal.x + first_normal.x) >> 1;
        next_normal.y = (second_normal.y + first_normal.y) >> 1;
        next_normal.z = (second_normal.z + first_normal.z) >> 1;
        next_shade = (first_shade + second_shade) >> 1;
    }

    if (morph >= MAX_LANDSCAPE_MORPH) {
        morph = 0xff00; // nothing is left of this level of detail
        if (((x - left | 0x8000) & cell_mask) == 0 && odd == 2) {
            if (x == left) {
                COPY_CORNER(own, first);
                z -= step;
            } else {
                COPY_CORNER(own, second);
                z += step;
            }
        } else if (((z - top | 0x8000) & cell_mask) == 0 && odd == 1) {
            if (z == top) {
                COPY_CORNER(own, first);
                x -= step;
            } else {
                COPY_CORNER(own, second);
                x += step;
            }
        } else {
            COPY_CORNER(own, next);
        }
    } else {
        morph >>= 11; // now 1 << 16 is all the way
        own_height += (next_height - own_height) * morph >> 16;
        own_normal.x += (next_normal.x - own_normal.x) * morph >> 16;
        own_normal.y += (next_normal.y - own_normal.y) * morph >> 16;
        own_normal.z += (next_normal.z - own_normal.z) * morph >> 16;
        own_shade += (next_shade - own_shade) * morph >> 16;
    }

write:
    WRITE_LANDSCAPE_VERTEX(x, own_height, z, own_shade, ~(morph >> 8), own_normal.x, own_normal.y, own_normal.z);
}

// Writes a vertex of the water at any level of detail but the last one: RS_landscapeWriteMorphVertex for the water. The waves are worked out for the place of the vertex,
// and for the corners of the next level that it goes to with the distance; the ground below it goes there, too, because the water is easier to see where it is deep.
void RS_landscapeWaterWriteMorphVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph)
{
    int first_normal[3];
    int second_normal[3];
    int own_normal[3];
    int next_normal[3];
    int own_height = 0;
    int second_height = 0;
    int first_height = 0;
    int own_water = 0;
    int second_water = 0;
    int first_water = 0;
    int own_shade = 0;
    int second_shade = 0;
    int first_shade = 0;
    int next_height;
    int next_water;
    int next_shade;
    const LandscapeCorner *corner;
    const LandscapeWater *water = current_landscape->data->water;
    int wave = water->waves[current_landscape->wave_time + RS_landscapeWaterGetWavePlace(water, x, z)];

    if (morph < MAX_LANDSCAPE_MORPH) {
        corner = corners[3];
        own_height = corner->height >> 1;
        own_shade = corner->shade;
        own_water = wave;
        RS_landscapeWaterGetNormal(water, own_normal, x, z, step);
        if (morph <= 0)
            goto write;
    }

    if (odd == 0) {
        corner = corners[0];
        next_height = corner->height >> 1;
        next_shade = corner->shade;
        next_water = wave;
        RS_landscapeWaterGetNormal(water, next_normal, x, z, step << 1);
    } else {
        // The two corners of the next level that this one lies between: to the left and right of it, or above and below.
        int half = odd >> 1;
        int first = half & odd; // these two: in corners
        int second = half + 1;
        int way = step * (odd - 2);
        int first_wave = RS_landscapeWaterGetWavePlace(water, x + way, odd > 1 ? z - step : z);
        int second_wave = RS_landscapeWaterGetWavePlace(water, x - way, odd > 1 ? z + step : z);

        first_wave = water->waves[current_landscape->wave_time + first_wave];
        second_wave = water->waves[current_landscape->wave_time + second_wave];
        corner = corners[first];
        first_height = corner->height >> 1;
        first_shade = corner->shade;
        first_water = first_wave;
        RS_landscapeWaterGetNormal(water, first_normal, x + way, odd > 1 ? z - step : z, step << 1);
        corner = corners[second];
        second_height = corner->height >> 1;
        second_shade = corner->shade;
        second_water = second_wave;
        RS_landscapeWaterGetNormal(water, second_normal, x - way, odd > 1 ? z + step : z, step << 1);
        next_height = (first_height + second_height) >> 1;
        next_water = (first_water + second_water) >> 1;
        next_normal[0] = (second_normal[0] + first_normal[0]) >> 1;
        next_normal[1] = (second_normal[1] + first_normal[1]) >> 1;
        next_normal[2] = (second_normal[2] + first_normal[2]) >> 1;
        next_shade = (first_shade + second_shade) >> 1;
    }

    if (morph >= MAX_LANDSCAPE_MORPH) {
        // Here a cell is always taken to be 128 wide, whatever cell_mask says.
        if ((x - left & 127) == 0 && odd == 2) {
            if (x == left) {
                COPY_CORNER_WITH_WATER(own, first);
                z -= step;
            } else {
                COPY_CORNER_WITH_WATER(own, second);
                z += step;
            }
        } else if ((z - top & 127) == 0 && odd == 1) {
            if (z == top) {
                COPY_CORNER_WITH_WATER(own, first);
                x -= step;
            } else {
                COPY_CORNER_WITH_WATER(own, second);
                x += step;
            }
        } else {
            COPY_CORNER_WITH_WATER(own, next);
        }
    } else {
        int part = morph >> 11; // 1 << 16 is all the way

        own_height += (next_height - own_height) * part >> 16;
        own_water += (next_water - own_water) * part >> 16;
        own_shade += (next_shade - own_shade) * part >> 16;
        own_normal[0] += (next_normal[0] - own_normal[0]) * part >> 16;
        own_normal[1] += (next_normal[1] - own_normal[1]) * part >> 16;
        own_normal[2] += (next_normal[2] - own_normal[2]) * part >> 16;
    }

write:
    int opacity = RS_landscapeWaterGetOpacity(own_water, own_height);

    WRITE_WATER_VERTEX(x, own_water, z, own_shade, opacity, own_normal);
}

// Which way the water leans at a place, from the heights of its waves one step to each side. The first number is minus the length of a step: the longer
// that is beside the other two, the flatter the water.
// The numbers of the waves are worked out here as in LandscapeWater::RS_getWave, but for both sides at the same time.
void RS_landscapeWaterGetNormal(const LandscapeWater *water, int *normal, int x, int z, int step)
{
    int place_index_before = (x - step) >> 4 & 15 | z & 0xf0;
    int place_index_after = (x + step) >> 4 & 15 | z & 0xf0;
    int block_index_before = (x - step) >> 8 & 15 | z >> 4 & 0xf0;
    int block_index_after = (x + step) >> 8 & 15 | z >> 4 & 0xf0;
    unsigned int place_before = water->wave_places[place_index_before];
    unsigned int place_after = water->wave_places[place_index_after];
    unsigned int block_before = water->wave_blocks[block_index_before];
    unsigned int block_after = water->wave_blocks[block_index_after];
    int height_before = water->waves[current_landscape->wave_time + ((place_before ^ block_before) >> 1)];
    int height_after = water->waves[current_landscape->wave_time + ((place_after ^ block_after) >> 1)];

    normal[0] = -step;
    normal[1] = (height_before - height_after) >> 1;

    place_index_before = x >> 4 & 15 | (z - step) & 0xf0;
    place_index_after = x >> 4 & 15 | (z + step) & 0xf0;
    block_index_before = x >> 8 & 15 | (z - step) >> 4 & 0xf0;
    block_index_after = x >> 8 & 15 | (z + step) >> 4 & 0xf0;
    place_before = water->wave_places[place_index_before];
    place_after = water->wave_places[place_index_after];
    block_before = water->wave_blocks[block_index_before];
    block_after = water->wave_blocks[block_index_after];
    height_before = water->waves[current_landscape->wave_time + ((place_before ^ block_before) >> 1)];
    height_after = water->waves[current_landscape->wave_time + ((place_after ^ block_after) >> 1)];
    normal[2] = (height_before - height_after) >> 1;
}

// Changes for how many vertices RS_landscapeVerticesBegin gets memory, and returns the number from before, or 0 if the level has no ground.
int RS_landscapeSetMaxVertices(int max_vertices)
{
    if (!current_landscape)
        return 0;

    int old_max_vertices = current_landscape->max_vertices;

    current_landscape->max_vertices = max_vertices;
    return old_max_vertices;
}

// Before the vertices of the ground are made: gets the memory for them, lets all that is written to the graphics chip go there, keeps five of the graphics
// quantization registers and f21 to f31, and sets the first ones and two more up for the functions that write the vertices.
void RS_landscapeVerticesBegin(int *quantization, double *registers, Vec2 *register_pairs)
{
    unsigned int frame; // never read
    unsigned int size = (current_landscape->max_vertices * sizeof(LandscapeVertex) + 31) & ~31;
    unsigned int free_size = RS_frameMemoryGetFreeSize(frame_memory);
    unsigned int biggest_size = RS_frameMemoryGetLargestFree(frame_memory);

    // If nearly enough is free at once, that has to do. Else it takes what it needs, or the largest piece that there can be: for that it may have to wait until
    // the graphics chip is done with a frame.
    if ((float)free_size >= (float)size * 0.9f && free_size < size) {
        do {
            size = free_size;
        } while (0);
    } else if (size > biggest_size) {
        size = biggest_size;
    }

    current_landscape->vertices = (LandscapeVertex *)RS_frameMemoryAlloc(frame_memory, size, &frame);
    landscape_vertex_capacity = size / sizeof(LandscapeVertex);
    fn_7F6360B0(current_landscape->vertices);
    landscape_vertex_count = 0;
    landscape_vertex_limit = landscape_vertex_capacity;

    unsigned int formats;

    RS_GET_QUANTIZATION(1, formats);
    quantization[0] = formats;
    RS_GET_QUANTIZATION(2, formats);
    quantization[1] = formats;
    RS_GET_QUANTIZATION(3, formats);
    quantization[2] = formats;
    RS_GET_QUANTIZATION(4, formats);
    quantization[3] = formats;
    RS_GET_QUANTIZATION(5, formats);
    quantization[4] = formats;

    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 8), PACKED_FORMAT(PACKED_U8, 8));
    RS_PUT_QUANTIZATION(1, formats);
    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 7), PACKED_FORMAT(PACKED_S16, 8));
    RS_PUT_QUANTIZATION(2, formats);
    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_U8, 1), PACKED_FORMAT(PACKED_U8, 1));
    RS_PUT_QUANTIZATION(3, formats);
    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 1), PACKED_FORMAT(PACKED_S8, 1));
    RS_PUT_QUANTIZATION(4, formats);
    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_U8, 0), PACKED_FORMAT(PACKED_U8, 0));
    RS_PUT_QUANTIZATION(5, formats);
    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_U16, 16), PACKED_FORMAT(PACKED_S16, 7));
    RS_PUT_QUANTIZATION(6, formats);
    formats = PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 0), PACKED_FORMAT(PACKED_S8, 0));
    RS_PUT_QUANTIZATION(7, formats);

    RS_SAVE_FLOAT_REGISTER(21, registers[0]);
    RS_SAVE_PAIR_REGISTER(21, register_pairs[0].pair);
    RS_SAVE_FLOAT_REGISTER(22, registers[1]);
    RS_SAVE_PAIR_REGISTER(22, register_pairs[1].pair);
    RS_SAVE_FLOAT_REGISTER(23, registers[2]);
    RS_SAVE_PAIR_REGISTER(23, register_pairs[2].pair);
    RS_SAVE_FLOAT_REGISTER(24, registers[3]);
    RS_SAVE_PAIR_REGISTER(24, register_pairs[3].pair);
    RS_SAVE_FLOAT_REGISTER(25, registers[4]);
    RS_SAVE_PAIR_REGISTER(25, register_pairs[4].pair);
    RS_SAVE_FLOAT_REGISTER(26, registers[5]);
    RS_SAVE_PAIR_REGISTER(26, register_pairs[5].pair);
    RS_SAVE_FLOAT_REGISTER(27, registers[6]);
    RS_SAVE_PAIR_REGISTER(27, register_pairs[6].pair);
    RS_SAVE_FLOAT_REGISTER(28, registers[7]);
    RS_SAVE_PAIR_REGISTER(28, register_pairs[7].pair);
    RS_SAVE_FLOAT_REGISTER(29, registers[8]);
    RS_SAVE_PAIR_REGISTER(29, register_pairs[8].pair);
    RS_SAVE_FLOAT_REGISTER(30, registers[9]);
    RS_SAVE_PAIR_REGISTER(30, register_pairs[9].pair);
    RS_SAVE_FLOAT_REGISTER(31, registers[10]);
    RS_SAVE_PAIR_REGISTER(31, register_pairs[10].pair);
}

// After the vertices of the ground were made: gives back the memory that they did not need, lets the graphics chip get what is written to it again, and puts back
// the registers that RS_landscapeVerticesBegin has kept.
void RS_landscapeVerticesEnd(const int *quantization, const double *registers, const Vec2 *register_pairs)
{
    unsigned int formats;
    LandscapeVertex *vertices = current_landscape->vertices;

    RS_frameMemoryShrinkLast(frame_memory, vertices, (void *)(((unsigned int)&vertices[landscape_vertex_count] + 31) & ~31));
    fn_7F6361B8();

    formats = quantization[0];
    RS_PUT_QUANTIZATION(1, formats);
    formats = quantization[1];
    RS_PUT_QUANTIZATION(2, formats);
    formats = quantization[2];
    RS_PUT_QUANTIZATION(3, formats);
    formats = quantization[3];
    RS_PUT_QUANTIZATION(4, formats);
    formats = quantization[4];
    RS_PUT_QUANTIZATION(5, formats);

    RS_RESTORE_PAIR_REGISTER(21, register_pairs[0].pair);
    RS_RESTORE_FLOAT_REGISTER(21, registers[0]);
    RS_RESTORE_PAIR_REGISTER(22, register_pairs[1].pair);
    RS_RESTORE_FLOAT_REGISTER(22, registers[1]);
    RS_RESTORE_PAIR_REGISTER(23, register_pairs[2].pair);
    RS_RESTORE_FLOAT_REGISTER(23, registers[2]);
    RS_RESTORE_PAIR_REGISTER(24, register_pairs[3].pair);
    RS_RESTORE_FLOAT_REGISTER(24, registers[3]);
    RS_RESTORE_PAIR_REGISTER(25, register_pairs[4].pair);
    RS_RESTORE_FLOAT_REGISTER(25, registers[4]);
    RS_RESTORE_PAIR_REGISTER(26, register_pairs[5].pair);
    RS_RESTORE_FLOAT_REGISTER(26, registers[5]);
    RS_RESTORE_PAIR_REGISTER(27, register_pairs[6].pair);
    RS_RESTORE_FLOAT_REGISTER(27, registers[6]);
    RS_RESTORE_PAIR_REGISTER(28, register_pairs[7].pair);
    RS_RESTORE_FLOAT_REGISTER(28, registers[7]);
    RS_RESTORE_PAIR_REGISTER(29, register_pairs[8].pair);
    RS_RESTORE_FLOAT_REGISTER(29, registers[8]);
    RS_RESTORE_PAIR_REGISTER(30, register_pairs[9].pair);
    RS_RESTORE_FLOAT_REGISTER(30, registers[9]);
    RS_RESTORE_PAIR_REGISTER(31, register_pairs[10].pair);
    RS_RESTORE_FLOAT_REGISTER(31, registers[10]);
}

// Makes the vertices for the ground of one row of cells, all of the same level of detail, and notes for each cell where they are. If there is no room for
// them, those cells are not drawn. The same for the water: RS_landscapeWaterMakeRowVertices.
void RS_landscapeMakeRowVertices(LandscapeCellDraw *cells, short count, short column, short row, int view, int cell_level, unsigned char level,
                                 unsigned char, int is_border, unsigned char step, unsigned char squares, unsigned char shift, unsigned char corner_shift, LandscapeCornerWriter write_corner, LandscapeRowWriter write_row, LandscapeRowWriter write_middle_row, float morph_start, float morph_scale, float eye_x, float eye_z)
{
    LandscapeSpan ranges[64]; // a row has at most 128 cells
    unsigned short flags = is_border << 4 | LANDSCAPE_CELL_IN_VIEW | cell_level; // is_border becomes LANDSCAPE_CELL_BORDER
    int is_in_range = 0;
    unsigned char range_count = 0;
    unsigned int first_vertex = landscape_vertex_count;
    short i;

    for (i = 0; i < count; i++, column++, cells++) {
        if ((cells->flags & LEVEL_OR_VIEW) == flags) {
            cells->first_vertex = landscape_vertex_count;
            landscape_vertex_count += squares;
            if (!is_in_range) {
                is_in_range = 1;
                ranges[range_count].first = column;
            }
        } else if (is_in_range) {
            ranges[range_count++].last = column;
            landscape_vertex_count++;
            is_in_range = 0;
        }
    }
    if (is_in_range) {
        ranges[range_count++].last = column;
        landscape_vertex_count++;
    }
    if (range_count == 0)
        return;

    for (i--, cells--; i >= 0; i--, cells--) {
        if ((cells->flags & LEVEL_OR_VIEW) == flags)
            cells->row_vertices = landscape_vertex_count - first_vertex;
    }

    landscape_vertex_count += (landscape_vertex_count - first_vertex) * squares;
    if (landscape_vertex_count > landscape_vertex_limit) {
        while (true) {
            i++;
            cells++;
            if (i >= count)
                break;
            if ((cells->flags & LEVEL_OR_VIEW) == flags)
                cells->flags &= ~LANDSCAPE_CELL_IN_VIEW;
        }
        landscape_vertex_count = first_vertex;
    } else {
        RS_landscapeWriteRowVertices(ranges, row, range_count, view, level, step, shift, corner_shift, write_corner, write_row, write_middle_row,
                                     morph_start, morph_scale, eye_x, eye_z);
    }
}

// Makes the vertices for the water of one row of cells, all of the same level of detail, and notes for each cell where they are. If there is no room for them,
// the row is drawn without water.
void RS_landscapeWaterMakeRowVertices(LandscapeCellDraw *cells, LandscapeWaterDraw *water, short count, short column, short row, int view,
                                      int cell_level, unsigned char level, unsigned char step, unsigned char squares, unsigned char shift, unsigned char corner_shift, LandscapeCornerWriter write_corner, LandscapeRowWriter write_row, LandscapeRowWriter write_middle_row, float morph_start, float morph_scale, float eye_x, float eye_z)
{
    LandscapeSpan ranges[64]; // as in RS_landscapeMakeRowVertices
    int flags = cell_level | LANDSCAPE_CELL_SHOWS_WATER;
    int is_in_range = 0;
    unsigned char range_count = 0;
    unsigned short first_vertex = landscape_vertex_count;
    short i;

    for (i = 0; i < count; i++, column++, cells++, water++) {
        if ((cells->flags & WATER_OR_LEVEL) == flags) {
            water->first_vertex = landscape_vertex_count;
            landscape_vertex_count += squares;
            if (!is_in_range) {
                is_in_range = 1;
                ranges[range_count].first = column;
            }
        } else if (is_in_range) {
            ranges[range_count++].last = column;
            landscape_vertex_count++;
            is_in_range = 0;
        }
    }
    if (is_in_range) {
        ranges[range_count++].last = column;
        landscape_vertex_count++;
    }
    if (range_count == 0)
        return;

    for (i--, cells--, water--; i >= 0; i--, cells--, water--) {
        if ((cells->flags & WATER_OR_LEVEL) == flags)
            water->row_vertices = landscape_vertex_count - first_vertex;
    }

    landscape_vertex_count += (landscape_vertex_count - first_vertex) * squares;
    if (landscape_vertex_count > landscape_vertex_limit) {
        while (true) {
            i++;
            cells++;
            if (i >= count)
                break;
            if ((cells->flags & WATER_OR_LEVEL) == flags)
                cells->flags &= ~LANDSCAPE_CELL_SHOWS_WATER;
        }
        landscape_vertex_count = first_vertex;
    } else {
        RS_landscapeWriteRowVertices(ranges, row, range_count, view, level, step, shift, corner_shift, write_corner, write_row, write_middle_row,
                                     morph_start, morph_scale, eye_x, eye_z);
    }
}

// Writes a vertex of the ground for a cell with LANDSCAPE_CELL_BORDER, which is mixed with the smaller cells at the same place: the further away, the more one
// sees of it. Nearer to the camera than where that begins it is not seen at all; if it is so much nearer that morph is below trans_tweak_threshold, its height
// is also changed by trans_tweak_height.
void RS_landscapeWriteBorderVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph)
{
    const LandscapeCorner *corner = corners[3];
    int height = corner->height >> 1;
    unsigned char shade = corner->shade;
    int blend;

    if (morph <= 0) {
        morph >>= 19; // trans_tweak_threshold counts in 256ths of the way
        blend = 0;
        if (morph < current_landscape->settings->trans_tweak_threshold)
            height += current_landscape->settings->trans_tweak_height;
    } else {
        blend = morph >> 11; // only its upper 8 bits are written: 0 to 255
        if (morph >= MAX_LANDSCAPE_MORPH)
            blend = 0xff00;
    }
    WRITE_LANDSCAPE_VERTEX(x, height, z, shade, blend >> 8, corner->normal[0], corner->normal[1], corner->normal[2]);
}

// Writes a vertex of the ground at the last level of detail. With the distance it sinks to the horizon. morph: how far, up to 1 << 27; its parts are
// taken with the square of it.
void RS_landscapeWriteHorizonVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph)
{
    const LandscapeCorner *corner = corners[3];
    int height = corner->height >> 1;
    unsigned char shade = corner->shade;

    if (morph > 0) {
        if (morph < MAX_LANDSCAPE_MORPH) {
            morph >>= 11; // now 1 << 16 is all the way
            morph = (unsigned int)(morph * morph) >> 16;
            height += (landscape_horizon_height - height) * morph >> 16;
        } else {
            height = landscape_horizon_height;
        }
    }
    WRITE_LANDSCAPE_VERTEX(x, height, z, shade, 255, corner->normal[0], corner->normal[1], corner->normal[2]);
}

// Writes a vertex of the water at the last level of detail. With the distance it and the ground below it go over to the horizon. morph: how far, up to 1 << 27;
// its parts are taken with the square of it.
void RS_landscapeWaterWriteHorizonVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph)
{
    const LandscapeWater *water = current_landscape->data->water;
    int normal[3];
    short wave = water->waves[current_landscape->wave_time + RS_landscapeWaterGetWavePlace(water, x, z)];

    RS_landscapeWaterGetNormal(water, normal, x, z, step);

    int height = wave;
    const LandscapeCorner *corner = corners[3];
    int ground_height = corner->height >> 1;
    unsigned char shade = corner->shade;

    if (morph > 0) {
        if (morph < MAX_LANDSCAPE_MORPH) {
            morph >>= 11;
            morph = (unsigned int)(morph * morph) >> 16;
            ground_height += (landscape_horizon_height - ground_height) * morph >> 16;
            height += (landscape_horizon_height - height) * morph >> 16;
        } else {
            height = landscape_horizon_height;
            ground_height = height;
        }
    }

    int opacity = RS_landscapeWaterGetOpacity(height, ground_height);

    WRITE_WATER_VERTEX(x, height, z, shade, opacity, normal);
}

// How much one sees of the water, from 0 to 255: the more, the deeper it is above the ground.
int RS_landscapeWaterGetOpacity(int water_height, int ground_height)
{
    int depth = water_height - ground_height;

    if (depth <= 0)
        depth = 0;
    else if (depth >= current_landscape->opaque_water_depth)
        depth = 255;
    else
        depth = depth * current_landscape->water_opacity >> 16;
    return depth;
}

// LandscapeWater::RS_getWave as a function of its own.
int RS_landscapeWaterGetWavePlace(const LandscapeWater *water, int x, int z)
{
    return water->RS_getWave(x, z);
}

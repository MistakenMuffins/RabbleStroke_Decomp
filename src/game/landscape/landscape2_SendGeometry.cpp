#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/landscape.h"

#define PLANE_MATRIX_0 3 // the position matrix of the first plane of pebbles, behind the one of the ground; each one has 3 rows

// Draws the ground in an area once more, for shadows, reflections and marks on it. flags: LANDSCAPE_CELL_IN_VIEW for the ground of the cells that are in view,
// LANDSCAPE_CELL_SHOWS_WATER for the water of those that show some. Where pebbles lie on the ground, it is also drawn once for each of their planes, so that
// these get it, too. has_matrices: whether the matrices of the planes are loaded.
void RS_landscapeDrawArea(const LandscapeArea *area, int *has_matrices, unsigned int flags)
{
    int view = lbl_800A0D4F; // the current one
    unsigned int left;
    unsigned int top;
    unsigned int right;
    unsigned int bottom;
    unsigned int left_square;
    unsigned int top_square;
    unsigned int right_square;
    unsigned int bottom_square;
    LandscapeSquaresDraw draw = flags & LANDSCAPE_TWO_INDICES ? RS_landscapeDrawSquares : RS_landscapeDrawSquaresWithColor;

    for (unsigned char i = area->first_map; i <= area->last_map; i++) {
        left = area->cells[i].left;
        top = area->cells[i].top;
        right = area->cells[i].right;
        bottom = area->cells[i].bottom;
        left_square = area->squares[i].left;
        top_square = area->squares[i].top;
        right_square = area->squares[i].right;
        bottom_square = area->squares[i].bottom;
        LandscapeViewGrid *grid = current_landscape->views[view].grids[i];
        unsigned char last_square = current_landscape->data->grids[i].cell_squares - 1;

        if ((int)left < grid->left) {
            left = (unsigned short)grid->left;
            left_square = 0;
        }
        if ((int)top < grid->top) {
            top = (unsigned short)grid->top;
            top_square = 0;
        }
        if ((int)right > grid->right) {
            right = (unsigned short)grid->right;
            right_square = last_square;
        }
        if ((int)bottom > grid->bottom) {
            bottom = (unsigned short)grid->bottom;
            bottom_square = last_square;
        }
        if (left > right || (left == right && left_square > right_square))
            continue;
        if (top > bottom || (top == bottom && top_square > bottom_square))
            continue;

        unsigned int first_row = top_square;

        for (int row = top; row <= (int)bottom; row++) {
            unsigned int last_row = row < (int)bottom ? last_square : bottom_square;
            unsigned int first_column = left_square;

            for (int column = left; column <= (int)right; column++) {
                unsigned int last_column = column < (int)right ? last_square : right_square;
                LandscapeCellDraw *cell = &grid->cells[column - grid->left + (row - grid->top) * grid->width];

                if (cell->flags & flags & LANDSCAPE_CELL_IN_VIEW) {
                    unsigned int count;

                    if (RS_pebblesGetPlaneCount(column, row, &count)) {
                        if (!*has_matrices) {
                            RS_pebblesLoadMatrices(PLANE_MATRIX_0);
                            *has_matrices = 1;
                        }
                        for (unsigned int j = 0; j < count; j++) {
                            GXSetCurrentMtx(j * 3 + PLANE_MATRIX_0);
                            draw(cell, first_column, first_row, last_column, last_row);
                        }
                        GXSetCurrentMtx(POSITION_MATRIX_0);
                    }
                    draw(cell, first_column, first_row, last_column, last_row);
                }
                if (cell->flags & flags & LANDSCAPE_CELL_SHOWS_WATER && grid->water) {
                    LandscapeCellDraw water; // the vertices of its water in the place of those of its ground
                    LandscapeWaterDraw *entry = &grid->water[column - grid->left + (row - grid->top) * grid->width];

                    water.flags = cell->flags;
                    water.first_vertex = entry->first_vertex;
                    water.row_vertices = entry->row_vertices;
                    draw(&water, first_column, first_row, last_column, last_row);
                }
                first_column = 0;
            }
            first_row = 0;
        }
    }
}

// Draws some squares of one cell of the ground, a row at a time, from the vertices that are already there. left to bottom: the first and the last squares,
// counted at the finest level of detail.
void RS_landscapeDrawSquares(const LandscapeCellDraw *cell, unsigned int left, unsigned int top, unsigned int right, unsigned int bottom)
{
    int level = cell->flags & LANDSCAPE_CELL_LEVEL;
    unsigned int row_vertices = cell->row_vertices;
    u32 dirty_state = gx_state->dirty_state;

    left >>= level;
    top >>= level;
    right >>= level;
    bottom >>= level;

    unsigned int vertex = cell->first_vertex;

    vertex += left + top * row_vertices;

    unsigned int columns = right - left + 1;
    unsigned int count = (columns + 1) * 2;

    if (dirty_state)
        fn_7F638140();

    // The position and the normal get the same number, both in one word.
    unsigned int one = 1 | 1 << 16;

    vertex |= vertex << 16;
    row_vertices |= row_vertices << 16;
    for (unsigned int row = top; row <= bottom; row++) {
        unsigned int upper = vertex;
        unsigned int lower = upper + row_vertices;
        GXWGFifo[0].as_u8 = PRIMITIVE_TRIANGLE_STRIP; // as GXBegin does it
        GXWGFifo[0].as_u16 = count;
        unsigned int next = lower;

        for (unsigned int i = 0; i <= columns; i++) {
            GXWGFifo[0].as_u32 = upper;
            GXWGFifo[0].as_u32 = lower;
            upper += one;
            lower += one;
        }
        vertex = next;
    }
}

// The same as RS_landscapeDrawSquares, but with one index more for each vertex: that of its color.
void RS_landscapeDrawSquaresWithColor(const LandscapeCellDraw *cell, unsigned int left, unsigned int top, unsigned int right, unsigned int bottom)
{
    int level = cell->flags & LANDSCAPE_CELL_LEVEL;
    unsigned int row_vertices = cell->row_vertices;
    u32 dirty_state = gx_state->dirty_state;

    left >>= level;
    top >>= level;
    right >>= level;
    bottom >>= level;

    unsigned int vertex = cell->first_vertex;

    vertex += left + top * row_vertices;

    unsigned int columns = right - left + 1;
    unsigned int count = (columns + 1) * 2;

    if (dirty_state)
        fn_7F638140();

    // All three indexes of a vertex are the same number, the first two in one word.
    unsigned int one = 1 | 1 << 16;

    vertex |= vertex << 16;
    row_vertices |= row_vertices << 16;
    for (unsigned int row = top; row <= bottom; row++) {
        unsigned int upper = vertex;
        unsigned int lower = upper + row_vertices;
        GXWGFifo[0].as_u8 = PRIMITIVE_TRIANGLE_STRIP; // as GXBegin does it
        GXWGFifo[0].as_u16 = count;
        unsigned int next = lower;

        for (unsigned int i = 0; i <= columns; i++) {
            GXWGFifo[0].as_u32 = upper;
            GXWGFifo[0].as_u16 = upper;
            GXWGFifo[0].as_u32 = lower;
            GXWGFifo[0].as_u16 = lower;
            upper += one;
            lower += one;
        }
        vertex = next;
    }
}

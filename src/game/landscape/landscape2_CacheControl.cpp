// The corners of the ground around the camera of each view: they are read from the disc in strips of blocks while the camera moves, unpacked, and kept in a
// square for each level of detail (LandscapeCorners). Also finds the ones that the search for the height of the ground needs (height_ray.h).

#include "audio/audio.h"
#include "collision/height_ray.h"
#include "common.h"
#include "graphics/view.h"
#include "landscape/landscape.h"
#include "levels/level.h"
#include "main/game_state.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "system/disc_thread.h"

// The block that a place on the line is in. If it lies a little before the end of a block on the line's way, it counts for the next one.
#define GO_AHEAD(block, way, place) \
    if ((way) >= 0.0f) { \
        if ((float)(short)(block + 1) < place + tolerance) \
            block++; \
    } else { \
        if ((float)block > place - tolerance) \
            block--; \
    }

// Four pieces that a level of detail and the whole map share.
#define SET_WALK_END \
    if (goes_right) \
        walk->end_column = column >= finer_first_column ? last_column + 1 : finer_first_column; \
    else \
        walk->end_column = column <= finer_last_column ? first_column - 1 : finer_last_column; \
    if (goes_down) \
        walk->end_row = row >= finer_first_row ? last_row + 1 : finer_first_row; \
    else \
        walk->end_row = row <= finer_last_row ? first_row - 1 : finer_last_row;

#define SET_WALK_LEVEL \
    walk->level_x = walk->x / (1 << level); \
    walk->level_z = walk->z / (1 << level); \
    walk->level_way_x = walk->way_x / (1 << level); \
    walk->level_way_z = walk->way_z / (1 << level); \
    walk->level_step_x = walk->step_x * (1 << level); \
    walk->level_step_z = walk->step_z * (1 << level); \
    walk->level_step_x_height = walk->step_x_height * (1 << level); \
    walk->level_step_z_height = walk->step_z_height * (1 << level);

#define SET_WALK_NEXT \
    if (has_radius) { \
        walk->next_x = (walk->column + goes_right - walk->level_x) * (goes_right * 2 - 1) * walk->level_step_x; \
        walk->next_z = (walk->row + goes_down - walk->level_z) * (goes_down * 2 - 1) * walk->level_step_z; \
    } else { \
        walk->next_x = RS_abs(walk->column + goes_right - walk->level_x) * walk->level_step_x; \
        walk->next_z = RS_abs(walk->row + goes_down - walk->level_z) * walk->level_step_z; \
    } \
    walk->next_x_height = walk->way_y * walk->next_x + walk->y; \
    walk->next_z_height = walk->way_y * walk->next_z + walk->y;

#define SET_WALK_STEPS \
    walk->next_column = step; \
    walk->next_row = step * size; \
    walk->column_way = (goes_right * 2 - 1) * step; \
    walk->row_way = (goes_down * 2 - 1) * step * size; \
    walk->column_step = walk->column_way * block_size; \
    walk->row_step = walk->row_way * block_size; \
    walk->next_column_wrap = -step * size; \
    walk->next_row_wrap = -step * size * size; \
    walk->column_step_wrap = -step * (goes_right * 2 - 1) * size; \
    walk->row_step_wrap = -step * (goes_down * 2 - 1) * size * size;

#define NO_PRIORITY 0x40000000 // above all others

// Takes the next bits out of 16-bit numbers, the highest one first. bits: what was read and not used yet, from the top; count: how many that are.
#define RS_NEED_BITS(number)                 \
    if (count < (number)) {                  \
        bits |= *data++ << (16 - count);     \
        count += 16;                         \
    }

#define RS_SKIP_BITS(number) \
    count -= (number);       \
    bits <<= (number);

// Makes the squares of corners around the camera of each view: works out how large each one has to be for its level of detail, and gets the memory for them and
// for the strips that are read.
void RS_landscapeCacheInit()
{
    unsigned int i;
    unsigned char level;
    int corner_bytes = 0; // of all squares
    unsigned int strip_bits = 0; // of the longest strip

    RS_memClear(landscape_view_caches, sizeof(landscape_view_caches));
    landscape_cache = (LandscapeReader *)RS_memAlloc(sizeof(LandscapeReader)
                                                     + (current_landscape->view_count - 1) * sizeof(LandscapeViewCorners), 256);

    unsigned int block_size = current_landscape->file->block_size;

    for (i = 0; i < current_landscape->view_count; i++) {
        landscape_view_caches[i] = &landscape_cache->views[i];

        float corner_size = current_landscape->data->corner_distance;

        for (level = 0; level < LANDSCAPE_LEVEL_COUNT; level++) {
            LandscapeCorners *square = &landscape_view_caches[i]->levels[level];
            float distance = current_landscape->settings->lod[level];

            square->is_used = distance > 0.0f;
            if (square->is_used) {
                square->reach = fn_8003E69C(distance / corner_size) + 2;

                int extra_blocks = current_landscape->settings->extra_lod_lines[level] + 3;

                square->size = (square->reach * 2 / block_size + extra_blocks) * block_size;
                square->max_behind = square->size - square->reach;
                square->max_ahead = square->max_behind - block_size * (current_landscape->settings->extra_jump_lines[level] + 1);
                square->corner_offset = corner_bytes;
                corner_bytes += square->size * square->size * sizeof(LandscapeCorner);

                unsigned int bits = square->size * block_size * current_landscape->file->corner_bits;

                if (strip_bits < bits)
                    strip_bits = bits;
            }
            corner_size *= 2.0f;
        }
    }

    // Reads begin and end at multiples of 32 bytes: a strip can start up to 255 bits behind the first one that is read (LandscapeStrip::first_bit).
    unsigned int strip_bytes = ((strip_bits + 7 + 255) / 8 + 31) & ~31;
    unsigned char *memory = (unsigned char *)RS_memAlloc(current_landscape->view_count * strip_bytes + corner_bytes, 0);

    for (i = 0; i < current_landscape->view_count; i++) {
        landscape_view_caches[i]->data = memory;
        memory += strip_bytes;
    }
    for (i = 0; i < current_landscape->view_count; i++) {
        for (level = 0; level < LANDSCAPE_LEVEL_COUNT; level++)
            landscape_view_caches[i]->levels[level].corners = (LandscapeCorner *)&memory[landscape_view_caches[i]->levels[level].corner_offset];
    }

    RS_landscapeCacheForget(-1);
    RS_landscapeCacheInitSlopeLimits();
    for (i = 0; i < current_landscape->view_count; i++)
        landscape_view_caches[i]->file = RS_gsysFOpen(current_landscape->file->name, "rb");
    landscape_cache->ready_views = (1 << current_landscape->view_count) - 1;
    RS_streamPrioritiesAdd(RS_landscapeCacheSetDiscPriority);
    if (current_landscape->view_count > 1)
        RS_renderAddDisplayModeListener(main_renderer, RS_landscapeCacheDisplayModeChanged);
}

// The end of reading the corners of the ground: waits for all reads, closes the files and frees the memory.
void RS_landscapeCacheFree()
{
    unsigned int i;

    for (i = 0; i < current_landscape->view_count; i++) {
        RS_loadingWait(0, &landscape_view_caches[i]->is_reading, 0);
        if (!(landscape_cache->ready_views >> i & 1))
            RS_viewHide(i, 1);
    }
    for (i = 0; i < current_landscape->view_count; i++)
        RS_gsysFClose(landscape_view_caches[i]->file);

    RS_memFree(landscape_view_caches[0]->data);
    RS_memFree(landscape_cache);
    RS_streamPrioritiesRemove(RS_landscapeCacheSetDiscPriority);
    if (current_landscape->view_count > 1)
        RS_renderRemoveDisplayModeListener(main_renderer, RS_landscapeCacheDisplayModeChanged);
    RS_memClear(landscape_view_caches, sizeof(landscape_view_caches));
    landscape_cache = 0;
}

// Forgets the corners of a view, or of all views (-1): the camera seems to be far away from here, so all of them have to be read again.
void RS_landscapeCacheForget(int view)
{
    int block_size = current_landscape->file->block_size;
    int far = -block_size << 16;
    int first_view = view < 0 ? 0 : view;
    int last_view;

    if (view < 0)
        last_view = current_landscape->view_count - 1;
    else
        last_view = view;

    for (unsigned int i = first_view; i <= last_view; i++) {
        landscape_view_caches[i]->eye.RS_set(far, 0.0f, far);

        for (unsigned char level = 0; level < LANDSCAPE_LEVEL_COUNT; level++) {
            LandscapeCorners *square = &landscape_view_caches[i]->levels[level];
            int place = far >> level;

            square->ahead[0] = far - 1;
            square->ahead[1] = far - 1;
            square->changed[0] = 0;
            square->changed[1] = 0;
            square->column = place;
            square->row = place;
            square->top = square->left = (place - far * block_size) % block_size;
        }
    }
}

// Once a frame for each view: unpacks what was read of its ground and starts to read what the camera needs next.
void RS_landscapeCacheUpdate(int view, const Vec3 *eye)
{
    if (!current_landscape)
        return;

    LandscapeViewCorners *corners = landscape_view_caches[view];

    if (corners->jumped && corners->wait_frames) {
        corners->wait_frames--;
        return;
    }
    if (corners->is_waiting || corners->jumped && corners->is_reading)
        return;

    LandscapeGrid *grid = &current_landscape->data->grids[0];
    Vec3 place; // of the camera, in cells

    PSMTXMultVec(&place, grid->world_to_map, eye);

    int moves_right = place.u.values[0] >= corners->eye.u.values[0];
    int moves_down = place.u.values[2] >= corners->eye.u.values[2];
    int column = fn_8003E69C(place.u.values[0] * grid->cell_squares);
    int row = fn_8003E69C(place.u.values[2] * grid->cell_squares);

    RS_landscapeStripUnpack(corners);
    RS_landscapeCacheMoveView(corners, view, moves_right, moves_down, column, row, &place);
    RS_landscapeCacheUpdateNormals(corners);
    if (!corners->jumped)
        corners->eye = place;
}

// Finds the block of squares in which the search along a line goes on, at its start and when it leaves the part of the ground that is kept at one level of
// detail: walk->t is how far the line has come. As in RS_heightWalkFindSquare, which finds a square, it takes the finest level with corners around that place, in any of
// the views, and in the end the heights of the whole map. It also works out everything else that the walk from block to block needs at this level.
void RS_heightWalkFindBlock(HeightWalk *walk, int goes_right, int goes_down, int has_radius)
{
    unsigned char ready_views;
    unsigned char level_count = current_landscape->data->grids[0].level_count;
    unsigned char block_size = current_landscape->file->block_size;
    unsigned char view_count = current_landscape->view_count;
    int left, top, right, bottom; // the part of the map that has finer ground, in blocks of the level
    int first_column, first_row, last_column, last_row; // the blocks that are there as a whole, and the same of the level before
    int finer_first_column, finer_first_row, finer_last_column, finer_last_row;
    float x, z;

    first_column = first_row = -32768;
    last_column = last_row = 32767;
    x = walk->way_x * walk->t + walk->x;
    z = walk->way_z * walk->t + walk->z;
    ready_views = landscape_cache->ready_views;
    left = top = right = bottom = 0;
    finer_first_column = finer_first_row = finer_last_column = finer_last_row = 0;
    unsigned char first_level;
    unsigned char level;
    int size;
    int step;
    short column;
    short row;
    const LandscapeMap *map;

    if (current_landscape->data->map_count > 1) {
        int squares = current_landscape->data->grids[0].cell_squares;
        map = &current_landscape->data->map[1];

        left = map->left * squares >> 3;
        top = map->top * squares >> 3;
        right = (map->right * squares + squares - block_size) >> 3;
        bottom = (map->bottom * squares + squares - block_size) >> 3;
        first_level = 0;
    } else {
        // There are only the levels of the second grid: the first one of them is the fifth of all, whose blocks are 16 times as wide.
        first_level = level_count;
        x *= 1.0f / 16.0f;
        z *= 1.0f / 16.0f;
    }

    float tolerance = (unsigned short)(1 << (LANDSCAPE_LEVEL_COUNT - 1 - first_level)) * 0.00001f;

    for (level = first_level; level < LANDSCAPE_LEVEL_COUNT; level++, x *= 0.5f, z *= 0.5f, tolerance *= 0.5f) {
        column = (short)x;
        row = (short)z;
        GO_AHEAD(column, walk->way_x, x)
        GO_AHEAD(row, walk->way_z, z)

        finer_first_column = first_column >> 1;
        finer_first_row = first_row >> 1;
        finer_last_column = last_column >> 1;
        finer_last_row = last_row >> 1;

        for (unsigned char view = 0; view < view_count; view++) {
            if (!(ready_views >> view & 1) && ready_views)
                continue;

            LandscapeCorners *square = &landscape_view_caches[view]->levels[level];
            size = square->size;

            int below_count = square->ahead[0];
            int right_count = square->ahead[1];

            first_column = (square->column - (size - right_count) + 1) >> 3;
            first_row = (square->row - (size - below_count) + 1) >> 3;
            last_column = (square->column + right_count) >> 3;
            last_row = (square->row + below_count) >> 3;

            first_column = first_column + 1 & ~1;
            first_row = first_row + 1 & ~1;
            last_column = last_column - 2 | 1;
            last_row = last_row - 2 | 1;

            if (level < level_count) {
                left = left + 1 & ~1;
                top = top + 1 & ~1;
                right = right - 1 | 1;
                bottom = bottom - 1 | 1;
                first_column = first_column < left ? left : first_column;
                first_row = first_row < top ? top : first_row;
                last_column = last_column > right ? right : last_column;
                last_row = last_row > bottom ? bottom : last_row;
                if (view == view_count - 1) {
                    left >>= 1;
                    top >>= 1;
                    right >>= 1;
                    bottom >>= 1;
                }
            }
            if (column >= first_column && column <= last_column && row >= first_row && row <= last_row) {
                // The line is past the finer part in one direction: that part does not limit it in the other direction any more.
                if (goes_right ? column > finer_last_column : column < finer_first_column)
                    finer_first_row = finer_last_row = row;
                else if (goes_down ? row > finer_last_row : row < finer_first_row)
                    finer_first_column = finer_last_column = column;

                SET_WALK_END

                walk->column = column;
                walk->row = row;
                SET_WALK_LEVEL
                if (has_radius) {
                    walk->level_radius_x = walk->radius_x / (1 << level);
                    walk->level_radius_z = walk->radius_z / (1 << level);
                    if (walk->is_along_x ? walk->side == HEIGHT_SIDE_BOTTOM - goes_down * 2 : walk->side == HEIGHT_SIDE_RIGHT - goes_right * 2)
                        walk->side = HEIGHT_NO_SIDE;
                }
                SET_WALK_NEXT

                step = sizeof(LandscapeCorner) / sizeof(short);

                // Where the first corner of the block is kept. The large number is there as in LandscapeCorners::RS_columnAt.
                short square_column = (square->left - (square->column - column * block_size) + (size << 16)) % size;
                short square_row = (square->top - (square->row - row * block_size) + (size << 16)) % size;
                walk->level = level;
                walk->corner = &square->corners[square_column + square_row * size].height;
                SET_WALK_STEPS

                // The last corner before the kept heights start again at their other side.
                int wrap_column = (goes_right ? column * block_size + (size - square_column)
                    : square_column == size - block_size ? column * block_size + block_size : column * block_size - square_column) - 1;
                walk->wrap_column = wrap_column;
                int wrap_row = (goes_down ? row * block_size + (size - square_row)
                    : square_row == size - block_size ? row * block_size + block_size : row * block_size - square_row) - 1;
                walk->wrap_row = wrap_row;
                walk->wrap_cell_column = walk->wrap_column / block_size + goes_right;
                walk->wrap_cell_row = walk->wrap_row / block_size + goes_down;
                return;
            }
        }
    }

    level = LANDSCAPE_LEVEL_COUNT - 1;
    tolerance *= 2.0f;
    SET_WALK_LEVEL
    if (has_radius) {
        walk->level_radius_x = walk->radius_x / (1 << level);
        walk->level_radius_z = walk->radius_z / (1 << level);
    }
    x = walk->level_way_x * walk->t + walk->level_x;
    z = walk->level_way_z * walk->t + walk->level_z;
    column = (short)x;
    row = (short)z;
    GO_AHEAD(column, walk->way_x, x)
    GO_AHEAD(row, walk->way_z, z)
    walk->column = column;
    walk->row = row;
    SET_WALK_NEXT

    map = current_landscape->data->map;
    size = map->width;
    walk->level = level;
    step = 1;
    walk->corner = (const short *)&map->heights[walk->column * block_size + walk->row * block_size * size]; // LandscapeCellHeights as one number
    SET_WALK_STEPS
    walk->wrap_column = -1;
    walk->wrap_row = -1;
    walk->wrap_cell_column = -1;
    walk->wrap_cell_row = -1;
    SET_WALK_END
}

// Finds the heights that a place on the ground lies in: the finest level of detail with corners around it, in any of the views. If no view has them, those of
// the whole map have to do, one height for each cell.
void RS_heightWalkFindSquare(HeightWalk *walk)
{
    unsigned char level_count = current_landscape->data->grids[0].level_count;
    unsigned char block_size = current_landscape->file->block_size;
    unsigned char view_count = current_landscape->view_count;
    int left, top, right, bottom; // the part of the map that has finer ground, in blocks of the level

    left = top = right = bottom = 0;

    unsigned char ready_views = landscape_cache->ready_views;
    float x = walk->x;
    float z = walk->z;
    unsigned char first_level;
    unsigned char level;
    int size;
    int step;
    LandscapeCorners *square;
    const LandscapeMap *map;
    short column;
    short row;

    if (current_landscape->data->map_count > 1) {
        int squares = current_landscape->data->grids[0].cell_squares;
        map = &current_landscape->data->map[1];

        left = map->left * squares >> 3;
        top = map->top * squares >> 3;
        right = (map->right * squares + squares - block_size) >> 3;
        bottom = (map->bottom * squares + squares - block_size) >> 3;
        first_level = 0;
    } else {
        // There are only the levels of the second grid: the first one of them is the fifth of all, whose blocks are 16 times as wide.
        first_level = level_count;
        x *= 1.0f / 16.0f;
        z *= 1.0f / 16.0f;
    }

    for (level = first_level; level < LANDSCAPE_LEVEL_COUNT; level++, x *= 0.5f, z *= 0.5f) {
        column = (short)x;
        row = (short)z;

        for (unsigned char view = 0; view < view_count; view++) {
            if (!(ready_views >> view & 1) && ready_views)
                continue;

            square = &landscape_view_caches[view]->levels[level];
            size = square->size;

            int below_count = square->ahead[0];
            int right_count = square->ahead[1];

            // The blocks that are there as a whole, without the ones at the edge.
            int first_column = (square->column - (size - right_count) + 1) >> 3;
            int first_row = (square->row - (size - below_count) + 1) >> 3;
            int last_column = (square->column + right_count) >> 3;
            int last_row = (square->row + below_count) >> 3;

            first_column = first_column + 1 & ~1;
            first_row = first_row + 1 & ~1;
            last_column = last_column - 2 | 1;
            last_row = last_row - 2 | 1;

            if (level < level_count) {
                left = left + 1 & ~1;
                top = top + 1 & ~1;
                right = right - 1 | 1;
                bottom = bottom - 1 | 1;
                first_column = first_column < left ? left : first_column;
                first_row = first_row < top ? top : first_row;
                last_column = last_column > right ? right : last_column;
                last_row = last_row > bottom ? bottom : last_row;
                if (view == view_count - 1) {
                    left >>= 1;
                    top >>= 1;
                    right >>= 1;
                    bottom >>= 1;
                }
            }
            if (column >= first_column && column <= last_column && row >= first_row && row <= last_row) {
                step = sizeof(LandscapeCorner) / sizeof(short);
                walk->level_x = walk->x / (1 << level) * block_size;
                walk->level_z = walk->z / (1 << level) * block_size;
                column = walk->column = (short)walk->level_x;
                row = walk->row = (short)walk->level_z;

                short square_column = (square->left - (square->column - column) + (size << 16)) % size;
                short square_row = (square->top - (square->row - row) + (size << 16)) % size;

                walk->level = level;
                walk->corner = &square->corners[square_column + square_row * size].height;
                walk->next_column = step;
                walk->next_row = step * size;
                walk->next_column_wrap = -step * size;
                walk->next_row_wrap = -step * size * size;
                walk->wrap_column = column + size - square_column - 1;
                walk->wrap_row = row + size - square_row - 1;
                return;
            }
        }
    }

    level = LANDSCAPE_LEVEL_COUNT - 1;
    step = 1;
    walk->level_x = walk->x / (1 << level) * block_size;
    walk->level_z = walk->z / (1 << level) * block_size;
    walk->column = (short)walk->level_x;
    walk->row = (short)walk->level_z;

    map = current_landscape->data->map;

    size = map->width;
    walk->column = MIN(MAX(walk->column, 0), map->width - 1);
    walk->row = MIN(MAX(walk->row, 0), map->height - 1);
    walk->level = level;
    walk->corner = (const short *)&map->heights[walk->column + walk->row * size]; // LandscapeCellHeights as one number
    walk->next_column = step;
    walk->next_row = step * size;
    walk->next_column_wrap = -step * size;
    walk->next_row_wrap = -step * size * size;
    walk->wrap_column = -1;
    walk->wrap_row = -1;
}

// Moves the corners of a view along with its camera and finds out which strip has to be read next: the one where the fewest corners are left. If the camera
// jumped too far, RS_landscapeCacheCatchUp gets what is needed first.
void RS_landscapeCacheMoveView(LandscapeViewCorners *corners, unsigned char view, int moves_right, int moves_down, int column, int row,
                               const Vec3 *eye)
{
    LandscapeStrip strip;
    int is_reading = corners->is_reading;

    strip.priority = NO_PRIORITY;

    for (int i = LANDSCAPE_LEVEL_COUNT - 1; i >= 0; i--) {
        LandscapeCorners *square = &corners->levels[i];

        if (!square->is_used)
            continue;

        int level_row = row >> i;
        int level_column = column >> i;
        int rows = level_row - square->row;
        int columns = level_column - square->column;

        square->ahead[0] -= rows;
        square->ahead[1] -= columns;
        square->left = RS_landscapeCornersGetColumn(square, columns);
        square->top = RS_landscapeCornersGetRow(square, level_row - square->row);
        square->column = level_column;
        square->row = level_row;

        if (RS_landscapeCacheCatchUp(corners, square, view, i, moves_right, moves_down, eye)) {
            corners->is_waiting = 1;
            RS_landscapeStripStartRead(corners, &corners->strip);
            return;
        }
        if (!is_reading) {
            RS_landscapeStripNoteIfSooner(&strip, square, view, i, 0, moves_down);
            RS_landscapeStripNoteIfSooner(&strip, square, view, i, 1, moves_right);
        }
    }

    if (corners->jumped) {
        corners->jumped(view);
        corners->jumped = 0;
        RS_viewHide(view, 1);
        landscape_cache->later_view ^= 1;
        landscape_cache->ready_views |= 1 << view;
    }

    if (strip.priority < NO_PRIORITY) {
        LandscapeStrip *next = &corners->strip;

        RS_memCopy(next, &strip, sizeof(strip));
        RS_landscapeStripStartRead(corners, next);
    }
}

// Checks whether the camera is still far enough from the edges of a square of corners. If not, it reads all strips that are missing, first the rows and then
// the columns, and waits for them. After a jump (LandscapeViewCorners::jumped) it only notes what is missing and returns 1: the game goes on meanwhile. The
// strips are always read from the top down and from left to right.
int RS_landscapeCacheCatchUp(LandscapeViewCorners *corners, LandscapeCorners *square, int view, unsigned char level, int moves_right, int moves_down,
                             const Vec3 *)
{
    int size = square->size;
    int rows = square->ahead[0];
    int columns = square->ahead[1];
    int old_ahead;
    int i;

    if (rows >= square->reach && rows <= square->max_behind && columns >= square->reach && columns <= square->max_behind)
        return 0;

    if (!corners->jumped) {
        RS_streamPrioritiesTellOthers(RS_landscapeCacheSetDiscPriority, LANDSCAPE_READ_AT_ONCE);
        RS_loadingWait(0, &corners->is_reading, 0);
        RS_landscapeStripUnpack(corners);
    }
    RS_landscapeCornersAlignToBlock(square, 0, moves_down);
    RS_landscapeCornersAlignToBlock(square, 1, moves_right);

    if (moves_down)
        rows = square->ahead[0];
    else
        rows = size - square->ahead[0];
    if (moves_right) {
        old_ahead = square->ahead[1];
        columns = old_ahead;
    } else {
        columns = size - square->ahead[1];
        old_ahead = square->ahead[1];
    }

    int block_size = current_landscape->file->block_size;
    int new_rows = rows + (square->max_ahead - rows + block_size - 1) / block_size * block_size;
    int new_columns = columns + (square->max_ahead - columns + block_size - 1) / block_size * block_size;

    if (moves_right)
        square->ahead[1] = new_columns;
    else
        square->ahead[1] = size - new_columns;

    LandscapeStrip *strip = &corners->strip;

    strip->view = view;
    strip->level = level;
    strip->is_column = 0;
    strip->is_ahead = moves_down;
    strip->priority = -1;
    strip->is_catching_up = 1;
    strip->notes_limits = 1;
    strip->limits[0] = -0x8000;
    strip->limits[1] = 0x7fff;

    int row_strips = (square->max_ahead - rows + block_size - 1) / block_size;
    int column_strips = (square->max_ahead - columns + block_size - 1) / block_size;

    if (!moves_down)
        square->ahead[0] = size - (new_rows - block_size);

    if (corners->jumped) {
        corners->reads_rows = row_strips > 0 ? 1 : 0;
        corners->is_column_ahead = moves_right;
        corners->strips_left[0] = row_strips;
        corners->strips_left[1] = column_strips;
        if (moves_down)
            corners->jump_ahead[0] = new_rows;
        else
            corners->jump_ahead[0] = size - new_rows;
        if (moves_right)
            corners->jump_ahead[1] = new_columns;
        else
            corners->jump_ahead[1] = size - new_columns;
        if (moves_right)
            corners->column_ahead = old_ahead;
        else
            corners->column_ahead = size - (new_columns - block_size);
        if (corners->reads_rows)
            return 1;
    }

    for (i = 0; i < row_strips; i++)
        RS_landscapeStripReadNow(corners);

    if (moves_down)
        square->ahead[0] = new_rows;
    else
        square->ahead[0] = size - new_rows;
    square->ahead[1] = old_ahead;
    strip->is_column = 1;
    strip->is_ahead = moves_right;
    if (!moves_right)
        square->ahead[1] = size - (new_columns - block_size);
    if (corners->jumped)
        return 1;

    for (i = 0; i < column_strips; i++)
        RS_landscapeStripReadNow(corners);

    if (moves_right)
        square->ahead[1] = new_columns;
    else
        square->ahead[1] = size - new_columns;
    RS_streamPrioritiesClearOthers(RS_landscapeCacheSetDiscPriority);
    return 0;
}

// The first row or column of a strip, counted from the corner in the middle. ahead: LandscapeCorners::ahead for its direction.
static inline int RS_getStripStart(int ahead, int size, int block_size, int is_ahead)
{
    if (is_ahead)
        return ahead + 1;

    int others = block_size - 1;

    return ahead - size - others;
}

// Where the strip begins, counted from the corner in the middle.
static inline void RS_getStripPlace(const LandscapeStrip *strip, const LandscapeCorners *square, int block_size, short *column, short *row)
{
    int size = square->size;
    int below = square->ahead[0];
    int right = square->ahead[1];

    if (strip->is_column == 0) {
        *column = right - size + 1;
        *row = RS_getStripStart(below, size, block_size, strip->is_ahead);
    } else {
        *column = RS_getStripStart(right, size, block_size, strip->is_ahead);
        *row = below - size + 1;
    }
}

// Begins to read a strip of corners from the file of the ground: works out which column or row of blocks it is, where that is in the file, and starts the
// request. Returns 0 if nothing could be read.
int RS_landscapeStripStartRead(LandscapeViewCorners *corners, LandscapeStrip *strip)
{
    const LandscapeCorners *square = &corners->levels[strip->level];
    int block_size = current_landscape->file->block_size;
    short column;
    short row;

    RS_getStripPlace(strip, square, block_size, &column, &row);
    RS_landscapeStripPrepareRead(corners, strip, square, block_size, column, row);
    corners->is_reading = 1;

    if (RS_gsysstreamStart(&corners->read, &corners->request, RS_landscapeStripWasRead, READ_DIRECT) == READ_OK) {
        if (corners->read == 0) {
            corners->is_reading = 0;
            return 0;
        }
    } else {
        corners->is_reading = 0;
        return 0;
    }
    return 1;
}

// Works out which blocks a strip has, where they are kept, and where the file has them. Returns the lines of the file that they belong to, or 0 if it has none.
const LandscapeLines *RS_landscapeStripFindLines(LandscapeStrip *strip, const LandscapeCorners *square, int block_size, short column, short row)
{
    short first;
    short last;
    int line;
    int low;
    int high;
    short block_column = (square->column + column) / block_size;
    short block_row = (square->row + row) / block_size;
    int block_count = square->size / block_size;

    if (strip->is_column == 0) {
        first = block_column;
        last = block_column + block_count - 1;
        line = block_row;
        low = current_landscape->file->first_rows[strip->level];
        high = current_landscape->file->first_rows[strip->level + 1] - 1;
        // The columns that come later leave these rows out.
        if (strip->is_catching_up && strip->notes_limits) {
            strip->notes_limits = strip->is_ahead == 0;
            strip->limits[strip->is_ahead] = line - strip->is_ahead * 2 + 1;
        }
    } else {
        first = block_row;
        last = block_row + block_count - 1;
        line = block_column;
        low = current_landscape->file->first_columns[strip->level];
        high = current_landscape->file->first_columns[strip->level + 1] - 1;
        if (strip->is_catching_up) {
            if (first < strip->limits[0])
                row += (strip->limits[0] - first) * block_size;
            first = first < strip->limits[0] ? strip->limits[0] : first;
            last = last > strip->limits[1] ? strip->limits[1] : last;
        }
    }

    strip->left = square->RS_columnAt(column);
    strip->top = square->RS_rowAt(row);
    strip->first = first;
    strip->last = last;
    strip->span_count = 0;
    strip->line = line;
    if (landscape_cache->limits)
        RS_landscapeStripClip(&first, &last, line, strip->is_column, strip->level, landscape_cache->limits);
    strip->read_first = first;
    strip->read_last = last;

    if (strip->level < LANDSCAPE_LEVEL_COUNT - 1) {
        const LandscapeCorners *next = square + 1;

        strip->next_left = next->RS_columnAt((column + (square->left & 1)) >> 1);
        strip->next_top = next->RS_rowAt((row + (square->top & 1)) >> 1);
    }

    if (high < low || last < first)
        return 0;

    // The lines are in order: halves the part where it can be until it is found. side: rounds up every second time, so that it always goes on.
    int side = 0;

    while (true) {
        int middle = low + ((high - low + side) >> 1);
        const LandscapeLines *lines = &current_landscape->file->lines[middle];

        if (line >= lines->first && line <= lines->last) {
            const LandscapeSpan *spans = &current_landscape->file->spans[lines->first_span];
            int span_count = lines->span_count;

            if (last < spans->first || first > spans[span_count - 1].last)
                return 0;
            strip->span_count = span_count;
            strip->spans = spans;
            return lines;
        }
        if (low == high)
            return 0;
        if (line > lines->last)
            low = middle;
        else
            high = middle;
        side ^= 1;
    }
}

// Works out which part of the file has the blocks of a strip: offset and size, in units of 32 bytes. Before that it skips the spans to the left of the strip.
void RS_landscapeStripGetFilePart(unsigned int *offset, unsigned int *size, const LandscapeLines *lines, LandscapeStrip *strip, int block_size)
{
    if (!lines) {
        strip->first_bit = 0;
        *offset = 0;
        *size = 0;
        return;
    }

    int block_bits = block_size * block_size * current_landscape->file->corner_bits;
    unsigned int position = lines->offset + (strip->line - lines->first) * lines->size;
    const LandscapeSpan *span = strip->spans;
    short first = strip->read_first;
    short last = strip->read_last;
    unsigned short span_count = strip->span_count;

    while (first > span->last) {
        position += (span->last - span->first + 1) * block_bits;
        span++;
        span_count--;
    }
    strip->span_count = span_count;
    strip->spans = span;

    if (first > span->first)
        position += (first - span->first) * block_bits;

    unsigned int i = 0;
    unsigned int bits = 0;
    unsigned int start = position >> 3;

    for (; i < span_count; span++, i++) {
        short span_last = last > span->last ? span->last : last;
        short span_first = first < span->first ? span->first : first;

        bits += (span_last - span_first + 1) * block_bits;
        if (span->last >= last)
            break;
    }

    unsigned int first_byte = start & ~31; // the disc only reads from such places

    strip->first_bit = position;
    *offset = first_byte;
    *size = ((position - first_byte * 8 + bits) / 8 + 31) & ~31;
}

// Unpacks the strip of corners that was read. Its blocks lie one after the other in the data as bits: for each corner its height, the normal if the file
// has normals, and its shade. Blocks that the file does not have come from the next level of detail, or are empty at the last one.
void RS_landscapeStripUnpack(LandscapeViewCorners *corners)
{
    if (!corners->has_data)
        return;

    corners->has_data = 0;

    LandscapeStrip *strip = &corners->strip;
    unsigned char block_size = current_landscape->file->block_size;
    LandscapeCorners *square = &corners->levels[strip->level];
    int size = square->size;
    int ahead = square->ahead[strip->is_column];
    int new_ahead = strip->is_catching_up || strip->is_ahead ? ahead + block_size : ahead - block_size;

    // A column or a row that would replace one which is still needed is left out.
    if (!strip->is_catching_up) {
        int max_behind = square->max_behind;

        if (!strip->is_ahead ? size - new_ahead > max_behind : new_ahead > max_behind)
            return;
    }

    square->changed[strip->is_column] += strip->is_ahead ? block_size : -block_size;
    int step_left = 0; // from one block to the next
    int read_first, read_last;

    square->ahead[strip->is_column] = new_ahead;

    const unsigned short *data = (const unsigned short *)corners->data;
    short left = strip->left;
    short top = strip->top;

    if (!strip->is_column)
        step_left = block_size;

    int step_top = block_size - step_left;

    data += strip->first_bit >> 4;

    unsigned int count = 16 - (strip->first_bit & 15);
    unsigned int bits = *data++ << (32 - count);
    int height_bits = current_landscape->file->height_bits;
    int shade_bits = current_landscape->file->shade_bits;
    int has_normals = current_landscape->file->has_normals != 0;
    short first = strip->first;
    short last = strip->last;
    short span_count = strip->span_count;
    const LandscapeSpan *spans = strip->spans;
    read_first = strip->read_first;
    read_last = strip->read_last;

    for (short block = first; block <= last; block++, left += step_left, top += step_top) {
        if (left >= size)
            left -= size;
        if (top >= size)
            top -= size;

        LandscapeCorner *corner = &square->corners[left + top * size];

        if (span_count > 0 && block >= read_first && block <= read_last && block >= spans->first && block <= spans->last) {
            if (block == spans->last) {
                spans++;
                span_count--;
            }
            for (int row = 0; row < block_size; row++) {
                for (int column = 0; column < block_size; column++) {
                    RS_NEED_BITS(height_bits)
                    corner->height = (short)(bits >> (32 - height_bits)) << (16 - height_bits);
                    RS_SKIP_BITS(height_bits)
                    if (has_normals) {
                        RS_NEED_BITS(8)
                        corner->normal[0] = bits >> 24;
                        RS_SKIP_BITS(8)
                        RS_NEED_BITS(8)
                        corner->normal[1] = bits >> 24;
                        RS_SKIP_BITS(8)
                        RS_NEED_BITS(8)
                        corner->normal[2] = bits >> 24;
                        RS_SKIP_BITS(8)
                    }
                    RS_NEED_BITS(shade_bits)
                    corner->shade = bits >> (32 - shade_bits);
                    RS_SKIP_BITS(shade_bits)
                    // To 8 bits, so that the largest number becomes 255.
                    if (shade_bits == 1) {
                        // stays 0 or 1
                    } else if (shade_bits == 2) {
                        corner->shade |= corner->shade << 2;
                        corner->shade |= corner->shade << 4;
                    } else if (shade_bits == 3) {
                        corner->shade <<= 5;
                        corner->shade |= corner->shade >> 3;
                        corner->shade |= corner->shade >> 6;
                    } else if (shade_bits == 4) {
                        corner->shade |= corner->shade << 4;
                    }
                    corner++;
                }
                corner += size - block_size;
            }
        } else if (strip->level < LANDSCAPE_LEVEL_COUNT - 1) {
            RS_landscapeBlockFillFromNextLevel(corner, size, block_size, (square + 1)->corners, (square + 1)->size, strip->next_left, strip->next_top,
                                               (short)(block - first), step_left, step_top);
        } else {
            RS_landscapeBlockFillEmpty(corner, size, block_size);
        }
    }
}

// Fills a block of corners from the next level of detail, whose corners are twice as far apart: every second one is there, the others are in the middle
// between two of them.
void RS_landscapeBlockFillFromNextLevel(LandscapeCorner *corners, int size, int block_size, const LandscapeCorner *next, int next_size,
                                        short next_left, short next_top, int block, short column, short row)
{
    unsigned int odd = 0; // 1: between two columns, 2: between two rows

    next_left += block * (column >> 1);
    next_top += block * (row >> 1);

    for (int i = 0; i < block_size; i++, corners += size, odd ^= 2) {
        LandscapeCorner *corner = corners;

        for (int j = 0; j < block_size; j++, odd ^= 1, corner++) {
            short x = next_left + (j >> 1);
            short z = next_top + (i >> 1);
            short normal[3];
            int height;
            unsigned int shade;
            const LandscapeCorner *found;

            if (x >= next_size)
                x -= next_size;
            if (z >= next_size)
                z -= next_size;

            if (odd == 0) {
                found = &next[x + z * next_size];
                height = found->height;
                normal[0] = found->normal[0];
                normal[1] = found->normal[1];
                normal[2] = found->normal[2];
                shade = found->shade;
            } else {
                // In the middle of four corners it takes those at the upper right and the lower left.
                short other_x = x;
                short other_z = (odd & odd >> 1) + z;

                if (other_z >= next_size)
                    other_z -= next_size;

                found = &next[other_x + other_z * next_size];

                unsigned short is_row = 1 << odd >> 2 & 1;

                other_x -= is_row - 1;
                other_z = z + (short)is_row;
                if (other_x >= next_size)
                    other_x -= next_size;
                if (other_z >= next_size)
                    other_z -= next_size;

                const LandscapeCorner *second = &next[other_x + other_z * next_size];

                height = (found->height + second->height) >> 1;
                normal[0] = (found->normal[0] + second->normal[0]) >> 1;
                normal[1] = (found->normal[1] + second->normal[1]) >> 1;
                normal[2] = (found->normal[2] + second->normal[2]) >> 1;
                shade = (found->shade + second->shade) / 2u;
            }

            corner->height = height;
            corner->normal[0] = normal[0];
            corner->normal[1] = normal[1];
            corner->normal[2] = normal[2];
            corner->shade = shade;
        }
    }
}

// For the corners that were read since the last time: makes their normals if the file has none, and smooth shades if it has only one bit for each. Corners
// that are new both as a part of a row and of a column are done only once.
void RS_landscapeCacheUpdateNormals(LandscapeViewCorners *corners)
{
    int makes_normals = current_landscape->file->has_normals == 0;
    int makes_shades = current_landscape->file->shade_bits == 1;

    if (!makes_normals && !makes_shades)
        return;

    for (int level = LANDSCAPE_LEVEL_COUNT - 1; level >= 0; level--) {
        LandscapeCorners *square = &corners->levels[level];

        if (!square->is_used || square->changed[0] == 0 && square->changed[1] == 0)
            continue;

        int rows = square->changed[0];
        int below = square->ahead[0];
        int right = square->ahead[1];
        int columns = square->changed[1];
        int size = square->size;
        int first_row = size;
        int last_row = -1;

        if (rows != 0) {
            if (rows > 0)
                first_row = square->RS_rowAt(below - rows);
            else
                first_row = square->RS_rowAt(below - size + 2);
            last_row = (first_row + abs(rows) - 1) % size;
            RS_landscapeCornersMakeNormals(square, level, first_row, last_row, 0, size - 1, makes_normals, makes_shades);
        }
        if (columns != 0 && last_row != (first_row + size - 1) % size) {
            int first_column;

            if (columns > 0)
                first_column = square->RS_columnAt(right - columns);
            else
                first_column = square->RS_columnAt(right - size + 2);
            int last_column = (first_column + abs(columns) - 1) % size;

            RS_landscapeCornersMakeNormals(square, level, (last_row + 1) % size, (first_row + size - 1) % size, first_column, last_column,
                makes_normals, makes_shades);
        }
        square->changed[0] = 0;
        square->changed[1] = 0;
    }
}

// Makes the normals and the shades of a part of the corners of one level of detail, from the heights and shades of the corners around each one. The square
// goes round: beside its last column comes the first one, and the same for the rows. With LandscapeSettings::has_slope_limit, slopes that are too steep above a
// certain height get the light of a nearly flat place (RS_landscapeCacheInitSlopeLimits), and corners above it the brightest shade, too.
void RS_landscapeCornersMakeNormals(LandscapeCorners *square, unsigned char level, int first_row, int last_row, int first_column, int last_column,
                                    int makes_normals, int makes_shades)
{
    const LandscapeSettings *settings = current_landscape->settings;
    const LandscapeData *data = current_landscape->data;
    float offset = 0.0f; // these four: for the slope limit
    float lowest = 0.0f;
    float steepest = 0.0f;
    float factor = 0.0f;
    float step = (unsigned short)(1 << level) * 6.0f; // the differences below add up to 6 times that between two corners side by side
    float scale = data->height_range * (1.0f / 65536.0f);
    float height = data->corner_distance * step;
    int is_steepened = settings->has_slope_limit;

    if (is_steepened) {
        steepest = landscape_cache->steepest_cosines[level];
        lowest = settings->slope_limit_height;
        factor = landscape_cache->steep_slope_sine;
        offset = landscape_cache->steep_slope_cosine;
    }

    int size = square->size;
    int row = first_row;

    while (1) {
        int column = first_column;
        LandscapeCorner *corner = &square->corners[column + row * size];
        // These three go along the columns, one column before the corner at first and one behind it later.
        LandscapeCorner *middle = corner + (column == 0 ? size - 1 : -1);
        LandscapeCorner *above = row == 0 ? middle + (size - 1) * size : middle + -size;
        LandscapeCorner *below = row == size - 1 ? middle + (1 - size) * size : middle + size;

        float left_height = middle->height;
        float below_left_height = below->height;
        unsigned int left_shade = (below->shade & 1) + ((above->shade & 1) + (middle->shade & 1) * 2);

        above++;
        middle++;
        below++;
        if (column == 0) {
            above -= size;
            middle -= size;
            below -= size;
        }

        corner = middle;
        float above_height = above->height;
        float corner_height = middle->height;
        unsigned int shade = (below->shade & 1) + ((above->shade & 1) + (middle->shade & 1) * 2);
        LandscapeCorner *below_corner = below;
        above++;
        middle++;
        below++;
        if (column == size - 1) {
            above -= size;
            middle -= size;
            below -= size;
        }

        while (1) {
            // A shade of 0 or 1 for each corner becomes the weighted sum of nine. The lowest bit stays for the corners beside it.
            if (makes_shades) {
                unsigned int right_shade = (below->shade & 1) + ((above->shade & 1) + (middle->shade & 1) * 2);
                unsigned short sum = right_shade + (left_shade + (shade << 1));

                corner->shade = (sum * 255u >> 4 & 0xfe) | (corner->shade & 1);
                left_shade = shade;
                shade = right_shade;
            }
            if (makes_normals) {
                float above_right_height = above->height;
                float right_height = middle->height;
                float below_height = below_corner->height;
                Vec3 normal;

                normal.RS_set(((left_height - right_height) * 2.0f + (below_left_height - below_height)
                               - (above_right_height - above_height)) * scale, height, ((above_height - below_height) * 2.0f
                                   + (above_right_height - right_height) - (below_left_height - left_height)) * scale);
                fn_8003EEF8(&normal);

                if (is_steepened && normal.u.values[1] < steepest
                    && (above_height > lowest || above_right_height > lowest || left_height > lowest || corner_height > lowest
                        || right_height > lowest
                        || below_left_height > lowest || below_height > lowest)) {
                    normal.u.values[1] = 0.0f;
                    fn_8003EEF8(&normal);
                    normal.RS_scaleBy(factor);
                    normal.u.values[1] += offset;
                    if (corner_height > lowest)
                        corner->shade = 255;
                }
                corner->normal[0] = (signed char)(normal.u.values[0] * 127.0f);
                corner->normal[1] = (signed char)(normal.u.values[1] * 127.0f);
                corner->normal[2] = (signed char)(normal.u.values[2] * 127.0f);
                left_height = corner_height;
                above_height = above_right_height;
                corner_height = right_height;
                below_left_height = below_height;
            }
            if (column == last_column)
                break;
            corner = middle;
            below_corner = below;
            column++;
            above++;
            middle++;
            below++;
            if (column == size) {
                column = 0;
            } else if (column == size - 1) {
                above -= size;
                middle -= size;
                below -= size;
            }
        }
        if (row == last_row)
            break;
        row = row == size - 1 ? 0 : row + 1;
    }
}

// Is called when a strip of corners was read. After a jump this unpacks it and goes on with the next strip: first all rows that are missing at this level of
// detail, then the columns. When none is left, RS_landscapeCacheUpdate goes on with the next level.
void RS_landscapeStripWasRead(int result, int read)
{
    ReadState state;

    RS_gsysstreamGetState(read, &state);

    LandscapeViewCorners *corners = (LandscapeViewCorners *)state.user;

    if (result == READ_OK)
        corners->has_data = 1;
    corners->is_reading = 0;
    if (!corners->jumped || !corners->strip.is_catching_up)
        return;

    if (corners->has_data && corners->delay == 0) {
        RS_landscapeStripUnpack(corners);

        int direction = !corners->reads_rows; // 0: rows, 1: columns
        short strips_left = --corners->strips_left[direction];

        if (strips_left == 0) {
            LandscapeCorners *square = &corners->levels[corners->strip.level];

            if (direction == 1 || corners->strips_left[1] == 0) {
                square->ahead[0] = corners->jump_ahead[0];
                square->ahead[1] = corners->jump_ahead[1];
                corners->is_waiting = 0;
                return;
            }
            corners->reads_rows = 0;
            square->ahead[0] = corners->jump_ahead[0];
            square->ahead[1] = corners->column_ahead;
            corners->strip.is_column = 1;
            corners->strip.is_ahead = corners->is_column_ahead;
        }
        corners->delay = 0;
    }
    corners->has_data = 0;
    if (corners->delay)
        corners->delay--;
    RS_landscapeStripStartRead(corners, &corners->strip);
}

extern "C" {

// Lets the ground of a view be read at a new place without stopping the game. The view is hidden until then; jumped is called when it is there. Returns 0 if
// there is only one view or no ground.
int RS_landscapeCacheStartJump(unsigned char view, void (*jumped)(int view))
{
    if (!current_landscape || current_landscape->view_count == 1)
        return 0;

    LandscapeViewCorners *corners = landscape_view_caches[view];

    corners->wait_frames = 5;
    corners->jumped = jumped;
    landscape_cache->ready_views &= ~(1 << view);
    RS_viewHide(view, 0);
    corners->delay = 0;
    return 1;
}

}

// Breaks off a jump of the first view (RS_landscapeCacheStartJump): waits for its reads, forgets its corners and shows it again.
void RS_landscapeCacheBreakOffJump()
{
    if (!current_landscape || current_landscape->view_count == 1)
        return;

    LandscapeViewCorners *corners = landscape_view_caches[0];

    if (!corners->jumped)
        return;

    RS_loadingWait(0, &corners->is_waiting, 0);
    RS_landscapeCacheForget(0);
    corners->jumped(0);
    corners->jumped = 0;
    RS_viewHide(0, 1);
    landscape_cache->later_view ^= 1;
    landscape_cache->ready_views |= 1;
}

// With LandscapeSettings::has_slope_limit: works out for each level of detail the cosine of its steepest slope, which is steepest_angle + 20 degrees at the
// finest level and 5 degrees less at each one after that, and the sine and the cosine of the slope that steeper places get.
void RS_landscapeCacheInitSlopeLimits()
{
    if (!current_landscape->settings->has_slope_limit)
        return;

    for (unsigned int i = 0; i < LANDSCAPE_LEVEL_COUNT; i++)
        RS_slopeLimitFromAngles(&landscape_cache->steepest_cosines[i], &landscape_cache->steep_slope_sine, &landscape_cache->steep_slope_cosine,
                                current_landscape->settings->steepest_angle + 20.0f - i * 5.0f, current_landscape->settings->steep_slope_angle);
}

// Finds a corner of the ground in memory. The square is a ring in both directions, so that nothing has to be copied when the camera moves: behind the last column
// comes the first one again, and the same for the rows. Also gives how many columns and rows there are until then.
void RS_landscapeCacheFindCorner(LandscapeCorner **corner, int *columns_left, int *rows_left, int *size, int view, int level, int column, int row)
{
    const LandscapeCorners *square = &landscape_view_caches[view]->levels[level];
    short square_size = square->size;
    // The large number only keeps the values above 0 before the remainder.
    short left = (square->left - (square->column - column) + (square_size << 16)) % square_size;
    short top = (square->top - (square->row - row) + (square_size << 16)) % square_size;

    *corner = &square->corners[left + top * square_size];
    *columns_left = square_size - left;
    *rows_left = square_size - top;
    *size = square_size;
}

// Reads the strip that LandscapeViewCorners::strip describes and waits until it is there, then unpacks it. It tries again as long as the
// read could not be started.
void RS_landscapeStripReadNow(LandscapeViewCorners *corners)
{
    int is_started;

    do {
        is_started = RS_landscapeStripStartRead(corners, &corners->strip);
        RS_loadingWait(0, &corners->is_reading, 0);
    } while (!is_started);
    RS_landscapeStripUnpack(corners);
}

// For one direction, before the missing strips are read: if the camera went so far that none of the corners there can stay, sets LandscapeCorners::ahead anew, so
// that the first strip begins where a block begins. The camera can be anywhere in a block.
void RS_landscapeCornersAlignToBlock(LandscapeCorners *square, int is_column, int is_ahead)
{
    int size = square->size;
    int place = is_column == 0 ? square->top : square->left;
    int block_size = current_landscape->file->block_size;
    int behind = square->max_ahead - size;
    int ahead = square->ahead[is_column];

    if (is_ahead) {
        if (ahead <= behind) {
            int last = behind - 1;

            ahead = last + block_size - (place + behind + size) % block_size;
        }
    } else {
        if (size - ahead <= behind) {
            int last = behind - 1;

            ahead = size - (behind + (place - last) % block_size);
        }
    }
    square->ahead[is_column] = ahead;
}

// Notes a strip as the next one to read if fewer corners are left on its side than for the one that was found before.
void RS_landscapeStripNoteIfSooner(LandscapeStrip *strip, const LandscapeCorners *square, unsigned char view, unsigned char level, int is_column,
                                   int is_ahead)
{
    int left = square->ahead[is_column];

    if (is_ahead) {
        if (left >= square->max_ahead)
            return;
    } else {
        left = square->size - left;
        if (left >= square->max_ahead)
            return;
    }

    int priority = left - square->reach;

    priority <<= level; // in corners of the finest level

    if (priority < strip->priority) {
        strip->is_catching_up = 0;
        strip->level = level;
        strip->is_column = is_column;
        strip->is_ahead = is_ahead;
        strip->priority = priority;
        strip->view = view;
    }
}

// Where a column of corners is kept that is this many columns to the right of the one in the middle.
int RS_landscapeCornersGetColumn(const LandscapeCorners *square, int columns)
{
    return square->RS_columnAt(columns);
}

// Where a row of corners is kept that is this many rows below the one in the middle.
int RS_landscapeCornersGetRow(const LandscapeCorners *square, int rows)
{
    return square->RS_rowAt(rows);
}

// Fills in the request for a strip of corners. The highest priority is for strips that the game waits for. After a jump it is a little lower than for a strip that
// is read ahead, and if both views have jumped, those of LandscapeReader::later_view come after the others.
void RS_landscapeStripPrepareRead(LandscapeViewCorners *corners, LandscapeStrip *strip, const LandscapeCorners *square,
                                  int block_size, short column, short row)
{
    unsigned int offset;
    unsigned int size;
    int priority;
    const LandscapeLines *lines = RS_landscapeStripFindLines(strip, square, block_size, column, row);

    RS_landscapeStripGetFilePart(&offset, &size, lines, strip, block_size);
    if (corners->jumped) {
        priority = (strip->view ^ landscape_cache->later_view) + LANDSCAPE_READ_JUMP;
    } else {
        priority = LANDSCAPE_READ_AT_ONCE;
        if (strip->priority >= 0)
            priority = READ_PRIORITY;
    }
    RS_readRequestFromFile(&corners->request, corners->file, offset, size, corners->data);
    RS_readRequestSetPriority(&corners->request, priority);
    RS_readRequestSetUser(&corners->request, corners);
}

// Makes the blocks of a strip fewer: only those stay that LandscapeReader::limits has for its line. If it has none, last ends up before first.
void RS_landscapeStripClip(short *first, short *last, int line, int is_column, int level, const LandscapeLimits *limits)
{
    const LandscapeSpan *spans;

    if (is_column == 0) {
        int first_line = limits->rows[level].first;
        int last_line = limits->rows[level].last;

        if (line < first_line || line > last_line) {
            *last = *first - 1;
            return;
        }
        *first = *first < limits->row_spans[level][line - first_line].first ? limits->row_spans[level][line - first_line].first : *first;
        *last = *last > limits->row_spans[level][line - first_line].last ? limits->row_spans[level][line - first_line].last : *last;
    } else {
        int first_line = limits->columns[level].first;
        int last_line = limits->columns[level].last;

        if (line < first_line || line > last_line) {
            *last = *first - 1;
            return;
        }
        *first = *first < limits->column_spans[level][line - first_line].first ? limits->column_spans[level][line - first_line].first : *first;
        *last = *last > limits->column_spans[level][line - first_line].last ? limits->column_spans[level][line - first_line].last : *last;
    }
}

// Fills a block of corners for which the file has nothing: as low as possible, flat and bright.
void RS_landscapeBlockFillEmpty(LandscapeCorner *corners, int size, unsigned char block_size)
{
    for (int row = 0; row < block_size; row++) {
        LandscapeCorner *corner = corners;

        for (int column = 0; column < block_size; column++) {
            corner->height = -0x8000;
            corner->normal[0] = 0;
            corner->normal[1] = 127;
            corner->normal[2] = 0;
            corner->shade = 255;
            corner++;
        }
        corners += size;
    }
}

// Is called when the priority of the disc's reads changes: notes it, but nothing reads that.
void RS_landscapeCacheSetDiscPriority(int priority)
{
    landscape_cache->disc_priority = priority;
}

// Is called before and after the picture is divided for another number of views. A view whose ground is still being read is shown before a change to one view,
// and hidden again after a change to two.
void RS_landscapeCacheDisplayModeChanged(const char *, int view_count, int is_before)
{
    for (unsigned int i = 0; i < current_landscape->view_count; i++) {
        if (landscape_view_caches[i]->jumped && !(landscape_cache->ready_views >> i & 1)) {
            if (view_count == 1 && is_before)
                RS_viewHide(i, 1);
            else if (view_count == 2 && !is_before)
                RS_viewHide(i, 0);
        }
    }
}

// UNUSED: gets the memory of a small object for the ground of a level, but nothing reads it.
void RS_landscapeUnusedCreate()
{
    landscape_unused = (LandscapeUnused *)RS_memAlloc(sizeof(LandscapeUnused), 256);
    landscape_unused->unk_0 = 0;
}

// Frees what RS_landscapeUnusedCreate has made.
void RS_landscapeUnusedFree()
{
    RS_memFree(landscape_unused);
    landscape_unused = 0;
}

// Does nothing. RS_landscapeUpdateViews calls it for each view of the landscape.
void fn_7F3534EC(unsigned char view)
{
}

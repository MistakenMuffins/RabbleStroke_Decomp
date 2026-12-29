#ifndef LANDSCAPE_H
#define LANDSCAPE_H

// The ground of a level: a height map that is put together from square tiles.

#include "shading/texture_priority.h"
#include "math/vector.h"
#include "movie/video.h"

enum { LANDSCAPE_LOD_COUNT = 8 };

// How the textures that lie on all of the ground are drawn, also from the registry.
struct LandscapeDetailSettings {
    float emboss_repeats;
    float emboss_depth;
    float emboss_distance_depth_scale;
    float far_detail_repeats;
    float cloud_repeats; // how often the picture of the clouds' shadows repeats over the ground
    float cloud_aspect;
};

// The settings of a level for its ground, "Landscape2" in the registry (RS_registryLoadEnvironment reads them).
struct LandscapeSettings {
    int horizon_morph;
    int elevation_morph;
    int replace_far_detail_map;
    int draw_water_bottom;
    int has_slope_limit; // 1 on Yavin
    unsigned int max_vertices;
    float transition_length;
    float lod_scale;
    float lod_bias[2];
    float lod_bias_height[2];
    float lod[LANDSCAPE_LOD_COUNT]; // up to which distance each level of detail is used
    short elevation[LANDSCAPE_LOD_COUNT + 1];
    unsigned char extra_lod_lines[LANDSCAPE_LOD_COUNT];
    unsigned char extra_jump_lines[LANDSCAPE_LOD_COUNT];
    short trans_tweak_threshold;
    short trans_tweak_height;
    short slope_limit_height; // these three: not in the registry, only Yavin sets them. Slopes are only limited above it (LandscapeCorner::height)
    float steepest_angle; // in degrees; how steep a slope can really be: see RS_landscapeCacheInitSlopeLimits
    float steep_slope_angle; // what steeper ones get
    Color water_bottom_color;
    float water_bottom_bias[2];
    float water_bottom_bias_height[2];
    LandscapeDetailSettings details;
    union {
        struct {
            float cloud_speed_x; // the wind: the layers of clouds in the sky move with it, too
            float cloud_speed_z;
        };
        Vec2 cloud_speed;
    };
    float texture_weight;
};

enum { NO_LANDSCAPE_BLOCK = 0x3ff };

struct LandscapeCell {
    unsigned int block : 10; // of LandscapeMap::block_cells: it has 16 * 16 smaller cells. Or NO_LANDSCAPE_BLOCK
    unsigned int mask : 11; // of LandscapeData::masks: how the materials of its tile mix
    unsigned int tile : 9;
    unsigned int unk_30 : 2;
};

// How low and how high the ground of a cell is, from the middle of all heights, in steps of LandscapeData::height_range / 256.
struct LandscapeCellHeights {
    signed char low;
    signed char high;
};

struct LandscapeMap {
    unsigned short left; // these four: the part that has ground
    unsigned short top;
    unsigned short right;
    unsigned short bottom;
    unsigned short width; // in cells
    unsigned short height;
    LandscapeCell *cells; // row after row
    LandscapeCellHeights *heights; // the same
    LandscapeCell *block_cells; // 256 for each block
    LandscapeCellHeights *block_heights; // the same

    // How low and how high a cell of the map (grid 1) or one of the smaller cells of its blocks (grid 0) is. row_size: width.
    LandscapeCellHeights *RS_getHeights(int row_size, int grid, int column, int row) const
    {
        if (grid == 1)
            return &heights[column + row * row_size];

        int block = cells[(column >> 4) + (row >> 4) * row_size].block;

        return &block_heights[block * 256 + (column & 15) + (row & 15) * 16];
    }
};

union LandscapeTile {
    unsigned int value; // all of it: the key for RS_groundShaderSetupDraw, see GROUND_KEY_... in ground_shading.h
    struct {
        unsigned int unk_0 : 9; // the other bits of GROUND_KEY_...
        unsigned int third_material : 7;
        unsigned int second_material : 7;
        unsigned int material : 7;
        unsigned int material_count : 2;
    };
};

// The same numbers out of LandscapeTile::value.
#define LANDSCAPE_TILE_COUNT(value) ((value) & 3)
#define LANDSCAPE_TILE_MATERIAL(value) ((value) >> 2 & 127) // the first one; for the next one shift the value by LANDSCAPE_TILE_BITS
#define LANDSCAPE_TILE_BITS 7

enum { LANDSCAPE_HAS_BUMPS = 1 }; // in LandscapeData::flags: all of the ground has a bump map

enum { MAX_LANDSCAPE_MORPH = 1 << 27 }; // how far a corner is on its way to the next level of detail, or to the horizon

enum { // LandscapeMaterial::flags, as far as they are known
    LANDSCAPE_MATERIAL_BUMPS = 1, // these two: how its relief_texture is used, see RS_groundShaderAddBumps and RS_groundShaderAddEmboss
    LANDSCAPE_MATERIAL_EMBOSS = 2,
    LANDSCAPE_MATERIAL_PEBBLES = 4, // these two: small stones or grass cover it (ground_cover.h)
    LANDSCAPE_MATERIAL_GRASS = 8,
    LANDSCAPE_MATERIAL_SMALL_PLANTS = 16, // LandscapeMaterial::plants grow on it
    LANDSCAPE_MATERIAL_TREES = 32, // the trees that are spread at random may stand on it (RS_vegetationCanPlaceTree)
    LANDSCAPE_MATERIAL_HOLES = 64 // there is nothing where the alpha of its texture is low
};

enum { ANY_LANDSCAPE_PLANTS = 0xffff }; // for RS_landscapeLookupGetShare

struct LandscapeMaterial {
    unsigned short flags;
    unsigned short texture;
    unsigned short relief_texture; // with LANDSCAPE_MATERIAL_EMBOSS or LANDSCAPE_MATERIAL_BUMPS: what makes it look uneven
    unsigned short height_texture; // how high the pebbles on it are, in 4 bits for each pixel
    unsigned char unk_8[0xa - 0x8];
    unsigned short plants; // which kind of small plants grows on it: RS_vegTypeInit looks for its name and numbers the kinds
    unsigned short texture_matrix_number; // materials with the same number have the same texture_matrix
    unsigned char unk_e[0x10 - 0xe];
    void *unk_10;
    const char *plants_name; // of those plants: VEGTypeInfo::name
    float texture_matrix[2][4]; // from a place on the ground to one in the texture
};

struct LandscapeTexture {
    unsigned short width;
    unsigned short height;
    unsigned char mipmap_count; // how many sizes of the picture there are
    unsigned char format; // GX_TF_...
    unsigned char kind; // 0, 1 or 5
    unsigned char unk_7;
    union {
        TextureObject object;
        TextureChecksum checksum; // of the picture: that is what the file has here (RS_landscapeTexturesInit)
    };
};

enum { NO_LANDSCAPE_TEXTURE = 0xffff };

// Where the pixels of a mask are, as the graphics chip gets it.
union LandscapeMask {
    unsigned int command;
    struct {
        unsigned int unk_0 : 8;
        unsigned int address : 24; // in units of 32 bytes
    };
};

// A grid can be drawn at up to four levels of detail; each one has squares twice as wide as the one before.
enum { MAX_LANDSCAPE_LEVELS = 4 };
enum { // LandscapeGrid::level_flags
    LANDSCAPE_LEVEL_LIST = 7, // which one of LandscapeView::tile_lists its cells are in
    LANDSCAPE_LEVEL_IS_FLAT = 8 // its corners only go down to the horizon, they do not change into the next level
};

struct LandscapeGrid {
    Matrix34 world_to_map; // x and z become a column and a row of the map
    Matrix34 map_to_world; // the other way round; only its axes are used so far
    float scale; // 1 / cell_size
    float cell_size; // how wide a cell is in the world
    float level_overlap; // a length, too: the levels of detail overlap by it
    unsigned char first_level; // 0 for the first grid, 4 for the second
    unsigned char level_count;
    unsigned char cell_squares; // how many squares a cell has from side to side at the finest level
    unsigned char cell_blocks; // how wide a square is at the finest level, in units of the vertices (RS_landscapeMakeViewVertices). For the cells of the map that is
                               // also how many smaller cells it has from side to side (RS_landscapeCollideInit)
    unsigned char cell_shift; // a cell is 1 << this wide, in units of the vertices
    unsigned char unk_71[0x74 - 0x71];
    unsigned char level_flags[MAX_LANDSCAPE_LEVELS];
    unsigned char unk_78[0x88 - 0x78];
};

struct LandscapeWater {
    float height; // in steps
    float lowest_start; // what starts below this never hits the water (RS_rayHitsWater)
    float highest_place; // how high the water reaches: a cell only shows it if that is above the lower sides of what the camera sees (RS_landscapeWalkRow)
    float wave_height; // how high its waves are
    unsigned char unk_10[0x16 - 0x10];
    unsigned short row_words; // the length of a row in cells
    const unsigned int *cells; // a bit for each cell of the map: whether it has water
    short *waves; // two tables of 512 numbers: the heights, then the slopes
    unsigned short *wave_places; // where in the waves each of 16 * 16 places starts
    unsigned short *wave_blocks; // the same for each of 16 * 16 blocks of those

    // Whether a cell of the map has water.
    int RS_isInCell(int column, int row) const { return cells[(column >> 5) + row * row_words] & 1 << (column & 31); }

    // Which number of the waves belongs to a place, before their time is added.
    int RS_getWave(int x, int z) const
    {
        unsigned short place = wave_places[x >> 4 & 15 | z & 0xf0];
        unsigned short block = wave_blocks[x >> 8 & 15 | z >> 4 & 0xf0];

        return (place ^ block) >> 1;
    }
};

enum { // which part of a mask says how much there is of some of a tile's materials: the numbers in ground_cover_mask_weights.
    LANDSCAPE_WEIGHT_NONE = 0,
    LANDSCAPE_WEIGHT_SECOND = 1, // the second of three: the upper half of a byte
    LANDSCAPE_WEIGHT_NOT_SECOND = 2, // the first one and the third
    LANDSCAPE_WEIGHT_FIRST = 3, // the first one: the lower half, or all there is if there are only two
    LANDSCAPE_WEIGHT_NOT_FIRST = 4, // what the first one leaves
    LANDSCAPE_WEIGHT_NOT_THIRD = 5, // the first two
    LANDSCAPE_WEIGHT_THIRD = 6, // what the first two leave
    LANDSCAPE_WEIGHT_ALL = 7
};

struct LandscapeData {
    unsigned short flags; // LANDSCAPE_HAS_BUMPS, and GROUND_HAS_... (ground_shading.h)
    unsigned char finest_grid; // of grids: 1, or 0 if the map has blocks
    unsigned char last_grid;
    LandscapeGrid grids[2]; // the small cells of the blocks, and the cells of the map
    Vec3 corner; // where the map starts; its y is in the middle of all heights
    float corner_distance; // below 1: other sizes for the trees (RS_vegetationInit)
    float height_range; // what 256 steps of the height map are in the world
    Matrix34 vertices_to_world;
    unsigned char unk_158[0x188 - 0x158];
    unsigned short water_count; // 0 or 1. A cutscene can set it to 0 for a while: then there is no water
    unsigned char unk_18a[0x18c - 0x18a];
    LandscapeWater *water;
    unsigned char map_count;
    unsigned char unk_191[0x194 - 0x191];
    LandscapeMap *map;
    unsigned short tile_count;
    unsigned char unk_19a[0x19c - 0x19a];
    LandscapeTile *tiles;
    TextureObject mask_textures[2]; // how the masks are made: for two and for three materials
    unsigned short texture_count;
    unsigned short material_count;
    unsigned short bump_texture; // these four: numbers of textures for all of the ground, or NO_LANDSCAPE_TEXTURE
    unsigned short emboss_texture;
    unsigned short far_detail_texture;
    unsigned short cloud_texture;
    LandscapeTexture *textures;
    LandscapeMaterial *materials;
    unsigned int mask_count;
    unsigned char unk_1f8[0x1fc - 0x1f8];
    LandscapeMask *masks;
};

enum { // LandscapeCellDraw::flags
    LANDSCAPE_CELL_LEVEL = 3, // its level of detail
    LANDSCAPE_CELL_IN_VIEW = 4,
    LANDSCAPE_CELL_HAS_LIGHTS = 8, // lights reach it
    LANDSCAPE_CELL_BORDER = 16, // a cell of the map beside smaller cells: its corners are written by RS_landscapeWriteBorderVertex
    LANDSCAPE_CELL_SHOWS_WATER = 0x40
};
enum { NO_LANDSCAPE_CELL = 0xffff };

// A cell of the ground that a view sees.
struct LandscapeCellDraw {
    unsigned short flags;
    unsigned short next; // the number of the next cell with the same tile (LANDSCAPE_NUMBER_GRID and so on), or NO_LANDSCAPE_CELL
    unsigned short first_vertex;
    unsigned short row_vertices; // how far it is from one row of vertices to the next
};

// Where a LandscapeCellDraw is, in 16 bits: 2 for the grid, 7 for the column and 7 for the row, both counted from the first ones of its LandscapeViewGrid.
#define LANDSCAPE_NUMBER_GRID(number) ((number) >> 14)
#define LANDSCAPE_NUMBER_COLUMN(number) ((number) >> 7 & 127)
#define LANDSCAPE_NUMBER_ROW(number) ((number) & 127)

struct LandscapeWaterDraw {
    unsigned short first_vertex;
    unsigned short row_vertices;
};

// Some cells of a row of the ground, one after the other.
union LandscapeSpan {
    struct {
        short first;
        short last; // in RS_landscapeWriteRowVertices the first one that does not belong to it any more
    };
    short ends[2]; // both

    void RS_set(short new_first, short new_last)
    {
        first = new_first;
        last = new_last;
    }

    // Leaves only the cells that the other one has, too.
    void RS_clip(const LandscapeSpan &other)
    {
        first = MAX(first, other.first);
        last = MIN(last, other.last);
    }
};

// Two numbers for the two ends of a LandscapeSpan.
union LandscapeEnds {
    struct {
        float first;
        float last;
    };
    float ends[2]; // both
};

// The cells of one grid that a view can see: a rectangle around the camera.
struct LandscapeViewGrid {
    int column; // the cell of the camera
    int row;
    int left;
    int top;
    int right;
    int bottom;
    short width;
    short height;
    unsigned short max_cells; // how many cells there is room for
    unsigned short span_count; // the spans of all levels together
    unsigned short level_rows[MAX_LANDSCAPE_LEVELS];
    LandscapeSpan *level_spans[MAX_LANDSCAPE_LEVELS]; // in the middle: the row of the camera
    LandscapeWaterDraw *water; // 0 if there is none
    LandscapeCellDraw cells[0]; // width * height

    LandscapeCellDraw *RS_getCell(int column, int row) { return &cells[column - left + (row - top) * width]; }
};

// The cells with the same tile, as a list. NO_LANDSCAPE_CELL: none.
struct LandscapeTileList {
    unsigned short first;
    unsigned short last;
};

// What is worked out for one grid of a view while RS_landscapeViewFindCells looks for the cells that it sees.
struct LandscapeWalk {
    int plane_count; // the sides of what the camera sees, as planes (RS_mapPlanesFromShape). The first ones are below the view, the last ones above it
    int floor_count;
    int ceiling_count;
    float plane_offsets[6]; // how high each one is at the cell of the camera
    float plane_heights[6]; // and at the current cell
    float plane_column_steps[6]; // how much higher from one cell to the next; for walking to the left the signs are turned around
    float plane_row_steps[6];
    short column_step; // 1: goes through a row to the right, -1: to the left
    short end_column; // the first one behind the row
    short cell_end; // from this column on another map cell has to be looked up (RS_landscapeWalkFindMapCell)
    short water_end; // the last column whose bit is in the current number of LandscapeWater::cells
    const unsigned int *water_bits; // that number
    Vec3 corners[8]; // the corners of what the camera sees, on the map
    Vec3 outline[9]; // the outline of those from above, all the way round
    int outline_start[2]; // where in outline its two sides start ...
    int outline_end[2]; // ... and end
    short first_row; // these: the rows of cells in view, one LandscapeSpan for each in landscape_spans. This is the row where the outline starts
    short eye_span; // the one with the row of the camera; it can be outside
    short last_span;
    short current_span;
    short final_span; // behind the last one for row_step
    short row_step; // -1: goes up from the camera, 1: down from it
    short plane_step; // the column_step for which plane_column_steps are right now
    short *span_end; // where the last column with the current level of detail is kept: one end of a span of LandscapeViewGrid::level_spans
    float level_distance; // LandscapeLevels::distance of the grid
    float level_distance_squared;
    float border_start; // these two: LandscapeBorder::inner and outer, or 0 for the first grid
    float border_end;
    const LandscapeMap *map;
    const float *level_begins; // LandscapeLevels::begins of the grid
    unsigned char last_level;
    unsigned char first_level; // the number of its finest level: 0 for the first grid, 4 for the second
    unsigned char unk_182[0x184 - 0x182];
    LandscapeTileList *level_lists[MAX_LANDSCAPE_LEVELS]; // the one of LandscapeView::tile_lists for each level
    unsigned char shift; // LandscapeGrid::cell_shift
    unsigned char unk_195[0x198 - 0x195];
    float middle_x; // LandscapeView::eye, half a cell further back
    float middle_z;
    float cell_units_twice; // how wide a cell is in units of the vertices, times 2
    float cell_units_squared;
    float cell_units_squared_twice;
    unsigned char unk_1ac[0x358 - 0x1ac];
};

// Where the levels of detail of a grid begin and end for a view, in units of the finest corners.
struct LandscapeLevels {
    float distance; // how far away the last one ends, in cells
    float begins[MAX_LANDSCAPE_LEVELS + 1]; // the square of where each one begins; one more that is never reached
    unsigned char unk_18[0x28 - 0x18];
    // How far from the camera the corners begin to change into those of the next level of detail.
    float morph_starts[MAX_LANDSCAPE_LEVELS]; // squares of distances
    unsigned char unk_38[0x48 - 0x38];
    float morph_scales[MAX_LANDSCAPE_LEVELS]; // 1 / (the square of the distance where it ends - morph_starts)
    unsigned char unk_58[0x68 - 0x58];
};

// Where the ground sinks, so that it ends in a horizon.
struct LandscapeSink {
    float start; // the square of the distance from which on it does
    float scale; // 1 / (the square of the distance where it is all the way down - start)
};

// Where the two grids meet: from there on the finest level of the second one changes into the last one of the first.
struct LandscapeBorder {
    float inner; // these two: squares of distances, between which cells of both grids are drawn
    float outer;
    float start; // as in LandscapeSink, for cells with LANDSCAPE_CELL_BORDER
    float scale;
};

enum { LANDSCAPE_TILE_LIST_COUNT = 5 };

// What a view needs for drawing it.
struct LandscapeView {
    int is_water_visible; // these two: see RS_landscapeViewEnd. Some of the water is seen: only then do the waves go on (RS_waterShaderUpdateWaves)
    float water_distance; // from the camera to the nearest water that it sees; RS_landscapeViewBegin sets it to a large number first
    float lod_bias; // RS_landscapeGetLodBias; the levels of detail are worked out again when it changes
    float lod_scale; // the same: RS_landscapeGetLodScale
    LandscapeLevels levels[2]; // for each grid
    LandscapeSink sink;
    LandscapeBorder border;
    Vec3 eye; // the camera, in units of the vertices
    Vec3 grid_eyes[2]; // the camera, for each grid in units of its cells
    LandscapeWalk walk;
    LandscapeViewGrid *grids[2];
    LandscapeTileList *tile_lists[LANDSCAPE_TILE_LIST_COUNT]; // each one has a list for each tile
};

// What the graphics chip gets for each vertex of the ground. That is 11 bytes, so its numbers are not at even addresses.
struct LandscapeVertex {
    unsigned char x[2];
    unsigned char y[2];
    unsigned char z[2];
    unsigned char shade;
    unsigned char blend; // how much of it is left of its level of detail
    signed char normal[3];
};

enum { // for RS_landscapeSetupDraw: what is drawn
    LANDSCAPE_DRAW_GROUND = 0,
    LANDSCAPE_DRAW_COVER = 3, // the grass or the pebbles, which say themselves what their vertices have
    LANDSCAPE_DRAW_COVER_AFTER_Z_PASS = 4, // the same, if their depth is drawn first
    LANDSCAPE_DRAW_WATER = 1,
    LANDSCAPE_DRAW_MARKS = 2, // RS_marksDrawKind: marks that lie on the ground; also the shadows of the models
    LANDSCAPE_DRAW_REFLECTIONS = 5 // the reflections of the models in the water
};

enum { // for RS_landscapeDrawArea
    LANDSCAPE_TWO_INDICES = 1 << 16, // the vertices have a position and a normal only, no color
    LANDSCAPE_UNK_20000 = 1 << 17 // RS_landscapeDrawReflections sets it, but nothing tests it there
};

// One corner of the ground. Each level of detail keeps a square grid of these, always the part of the map near the camera.
struct LandscapeCorner {
    short height; // in 256ths of a step
    signed char normal[3];
    unsigned char shade;
};

// The square of corners for one level of detail. The arrays with two numbers: 0 for the direction of the rows, 1 for that of the columns.
struct LandscapeCorners {
    int is_used;
    short size; // corners from side to side
    short reach; // how many corners from the middle have to be there; the others are read ahead
    short max_behind; // ahead can't be larger than this, or too few corners would be left on the other side
    short max_ahead; // so many corners from the middle are read ahead
    int ahead[2]; // how many corners there are from the middle to the lower and to the right edge
    int changed[2]; // how many rows and columns are new, below 0 for the upper and left ones: their normals and shades are not made yet (RS_landscapeCacheUpdateNormals)
    int column; // the corner in the middle
    int row;
    short left; // where that one is in corners
    short top;
    union {
        LandscapeCorner *corners;
        int corner_offset; // before RS_landscapeCacheInit has the memory for all squares: where in it the corners are, in bytes
    };

    // Where a column or row is kept that is this far from the one in the middle. The large number only keeps the values above 0 before the remainder.
    int RS_columnAt(int columns) const { return (left + (size << 16) + columns) % size; }
    int RS_rowAt(int rows) const { return (top + (size << 16) + rows) % size; }
};

// A strip of corners that has to be read from the file of the ground: some columns or rows at one side of a square of corners.
struct LandscapeStrip {
    unsigned char view;
    unsigned char level;
    unsigned char is_column; // columns, else rows
    unsigned char is_ahead; // on the right or lower side
    int priority; // the less corners are left, the lower; below 0: it is needed at once
    unsigned char is_catching_up; // one of those that RS_landscapeCacheCatchUp needs, first rows and then columns. The next two are only used then
    unsigned char notes_limits; // the next strip of rows still changes limits
    short limits[2]; // the first and the last row of blocks that the columns need: the others have come with the strips of rows
    short left; // where the strip is kept in LandscapeCorners::corners
    short top;
    short next_left; // the same place at the next level of detail
    short next_top;
    short first; // its blocks, from the first one
    short last;
    short read_first; // the same without those where there is no ground
    short read_last;
    short line; // the column or row of blocks that it is
    short span_count; // how many spans there are from spans on
    unsigned char unk_22[0x24 - 0x22];
    const LandscapeSpan *spans; // the blocks of the line that are in the file
    unsigned char first_bit; // the first block starts there in what was read
    unsigned char unk_29[0x2c - 0x29];
};

// The corners around the camera of a view, which are read from the file while it moves.
struct LandscapeViewCorners {
    int is_reading;
    int has_data; // a strip was read, but not unpacked
    int is_waiting; // RS_landscapeCacheUpdate does not look for the next strip meanwhile
    LandscapeStrip strip; // that is read now
    DiscFile *file;
    ReadRequest request;
    int read; // the handle of the request
    void *data; // what was read
    Vec3 eye; // where the camera was the last time, in cells of the first grid
    int delay; // so many times a strip is read again after a jump before it is unpacked; always 0
    unsigned char wait_frames; // before RS_landscapeCacheUpdate looks for a strip after a jump
    unsigned char reads_rows; // after a jump: strips of rows are read now, else of columns, which come after them
    unsigned char is_column_ahead; // LandscapeStrip::is_ahead for the columns
    unsigned char unk_9b;
    short strips_left[2]; // of a jump: rows, columns
    short jump_ahead[2]; // LandscapeCorners::ahead after a jump
    short column_ahead; // the same for the columns before the first one of them is read
    unsigned char unk_a6[0xa8 - 0xa6];
    void (*jumped)(int view); // is called when the ground at the new place is there; 0: the view did not jump
    LandscapeCorners levels[MAX_LANDSCAPE_LEVELS * 2]; // for both grids
};

// Some rows or columns of blocks in the file, one after the other, which have blocks at the same places.
struct LandscapeLines {
    short first;
    short last;
    unsigned short span_count;
    unsigned short first_span;
    int size; // of each line, in bits
    int offset; // where the first one starts, in bits
};

enum { LANDSCAPE_LEVEL_COUNT = 8 };

// How the search along a line sees the ground.
struct LandscapeRaySpace {
    unsigned char unk_0[0x18];
    Matrix34 world_to_blocks; // the height becomes one in steps
    Matrix34 blocks_to_world;
    Vec3 block_scale; // how large a block is in the world, and how high a step
    float radius_scale; // what a radius becomes in blocks, and in steps
    float radius_height_scale;
    unsigned char unk_8c[0x90 - 0x8c];
    Matrix34 squares_to_world_matrix; // from places in the size of the world, but along the squares and from the corner of the map, to the world
};

// The file with the ground of a level. Its pointers are offsets from its start until RS_landscapeDataInit changes them.
struct LandscapeFile {
    char name[0x28]; // of the file with the corners
    unsigned char block_size; // corners from side to side; some of the code only works with 8. The search along a line (height_ray.h) goes through blocks of this many squares
    unsigned char height_bits; // of a packed corner
    unsigned char has_normals; // 3 numbers with 8 bits
    unsigned char shade_bits;
    unsigned char corner_bits; // all of a corner
    unsigned char unk_2d[0x30 - 0x2d];
    unsigned short first_rows[LANDSCAPE_LEVEL_COUNT + 1]; // of LandscapeLines, for each level
    unsigned short first_columns[LANDSCAPE_LEVEL_COUNT + 1];
    LandscapeSpan *spans;
    LandscapeLines *lines;
    void *unk_5c;
    void *unk_60;
    void *unk_64;
    void *unk_68;
    void *unk_6c;
    void *unk_70;
    LandscapeData data;
    LandscapeRaySpace ray_space;

    // The place of something of which the file only gives the distance from its own start.
    void *RS_getAddress(int distance)
    {
        int address = distance + (int)this;

        return (void *)address;
    }

    // The same for a pointer that is still such a distance.
    template <class T> T *RS_getPart(T *part) { return (T *)RS_getAddress((int)part); }
};

// Which blocks are read at all, for each level.
struct LandscapeLimits {
    unsigned char unk_0[0x10];
    LandscapeSpan rows[LANDSCAPE_LEVEL_COUNT]; // the first and the last row of blocks
    LandscapeSpan columns[LANDSCAPE_LEVEL_COUNT];
    LandscapeSpan *row_spans[LANDSCAPE_LEVEL_COUNT]; // for each row its first and its last block
    LandscapeSpan *column_spans[LANDSCAPE_LEVEL_COUNT];
};

// Which cells of the landscape something covers, for each of its maps.
struct LandscapeArea {
    unsigned char first_map;
    unsigned char last_map;
    struct {
        unsigned short left;
        unsigned short top;
        unsigned short right;
        unsigned short bottom;
    } cells[2];
    struct {
        unsigned char left;
        unsigned char top;
        unsigned char right;
        unsigned char bottom;
    } squares[2]; // in the cells at the edge: which of their 8 * 8 squares are the first and the last ones
};

enum { // the priorities of the reads for the ground. What is read ahead has READ_PRIORITY
    LANDSCAPE_READ_JUMP = 30, // after a jump; for one of the two views it is 1 higher
    LANDSCAPE_READ_AT_ONCE = 90 // the game waits for it
};

// What the views share for reading the corners.
struct LandscapeReader {
    unsigned char ready_views; // a bit for each view whose corners are there
    unsigned char unk_1[0x4 - 0x1];
    float steepest_cosines[LANDSCAPE_LEVEL_COUNT]; // see RS_landscapeCacheInitSlopeLimits. A slope is too steep if the y of its normal is below this
    float steep_slope_sine;
    float steep_slope_cosine;
    LandscapeLimits *limits; // 0: none. Nothing sets it
    int disc_priority; // see RS_landscapeCacheSetDiscPriority; never read
    int later_view; // the view whose strips come after those of the other one if both have jumped; changes with each jump that ends
    LandscapeViewCorners views[1]; // as many as there are views
};

// Its shader: ground_shading.h.
struct GroundTextures;
struct GroundShader;
struct ProjectedLight;
struct ModelShade;
struct ModelPicture;

struct WaterSettings;

struct LandscapeWaveTime {
    float time; // of the waves, from 0 to 1
    WaterSettings *settings;
};

// The shadow of a model that falls on the ground, and the reflection of one in its water, with the cells where they can be seen.
struct LandscapeShade {
    LandscapeArea area;
    ModelShade *shade;
};
struct LandscapePicture {
    LandscapeArea area;
    ModelPicture *picture;
};
enum { MAX_LANDSCAPE_SHADES = 160, MAX_LANDSCAPE_PICTURES = 32 };

// UNUSED: made with the ground and freed with it, but nothing reads it.
struct LandscapeUnused {
    int unk_0;
    unsigned char unk_4[0x14 - 0x4];
};

struct WaterShader;
struct ViewCamera;

struct Landscape {
    LandscapeSettings *settings;
    int max_vertices;
    LandscapeVertex *vertices; // for this frame
    LandscapeFile *file;
    LandscapeData *data;
    LandscapeRaySpace *ray_space; // LandscapeFile::ray_space
    Vec3 old_eyes[2]; // where the camera of each view was in the frame before
    Vec3 eyes[2]; // and where it is now
    LandscapeView *views; // one for each view
    unsigned char view_count;
    unsigned char visible_views; // a bit for each of them that is drawn now
    unsigned char registered_views; // the same as it was the last time: whether the view functions of the ground are registered
    unsigned char shown_views; // the views where the ground is not hidden
    unsigned char hide_counts[2]; // how often the ground was hidden in each view (RS_landscapeSetViewportVisible)
    unsigned short draw_flags[LANDSCAPE_TILE_LIST_COUNT]; // GROUND_DRAW_... (ground_shading.h) for each round of RS_landscapeDrawCells
    unsigned char has_lights_on; // the lights are set up for one cell
    unsigned char unk_5d[0x70 - 0x5d];
    float water_height; // in the world
    int wave_time; // from 0 to 256
    float water_opacity_per_depth;
    int water_opacity; // for each unit of its depth, in 65536ths
    int opaque_water_depth;
    ProjectedLight *cloud_light; // its picture is the shadows of the clouds if the ground has no texture for them, or 0
    unsigned short shade_count; // these two: in this frame
    unsigned short picture_count;
    LandscapeShade *shades;
    LandscapePicture *pictures;
    GroundTextures *textures;
    GroundShader *shader;
    WaterShader *water; // what draws the water (water_shader.h), or 0
    unsigned char is_water_visible; // RS_landscapeWaterSetupDraw set up drawing the water in this frame: it counts as visible and as near for the waves (RS_landscapeWaterUpdateWaves)
    unsigned char unk_a1[0xa4 - 0xa1];
};

// The waves as they are now, for the functions that write whole rows of them.
struct LandscapeWaves {
    float scale;
    const short *heights;
    const short *slopes;
    const unsigned short *places;
    const unsigned short *blocks;
};

extern "C" {

extern LandscapeViewCorners *landscape_view_caches[2]; // one for each view
extern LandscapeReader *landscape_cache;

int RS_landscapeStripStartRead(LandscapeViewCorners *corners, LandscapeStrip *strip); // begins to read a strip; returns 0 if it could not
void RS_landscapeCacheMoveView(LandscapeViewCorners *corners, unsigned char view, int moves_right, int moves_down, int column, int row, const Vec3 *eye); // finds the next strip
int RS_landscapeCacheCatchUp(LandscapeViewCorners *corners, LandscapeCorners *square, int view, unsigned char level, int moves_right, int moves_down, const Vec3 *eye);
const LandscapeLines *RS_landscapeStripFindLines(LandscapeStrip *strip, const LandscapeCorners *square, int block_size, short column, short row);
void RS_landscapeStripGetFilePart(unsigned int *offset, unsigned int *size, const LandscapeLines *lines, LandscapeStrip *strip, int block_size); // where a strip is in the file
void RS_landscapeStripUnpack(LandscapeViewCorners *corners); // unpacks the strip that was read
// Fills a block for which the file has nothing, from the next level of detail.
void RS_landscapeBlockFillFromNextLevel(LandscapeCorner *corners, int size, int block_size, const LandscapeCorner *next, int next_size, short next_left, short next_top, int block,
    short column, short row);
void RS_landscapeCacheUpdateNormals(LandscapeViewCorners *corners); // makes the normals of the corners that are new
void RS_landscapeCornersMakeNormals(LandscapeCorners *square, unsigned char level, int first_row, int last_row, int first_column, int last_column, int makes_normals, int makes_shades);
void RS_landscapeStripReadNow(LandscapeViewCorners *corners); // reads the strip and waits for it
void RS_landscapeCornersAlignToBlock(LandscapeCorners *square, int is_column, int is_ahead); // so that the first strip begins with a block
void RS_landscapeStripNoteIfSooner(LandscapeStrip *strip, const LandscapeCorners *square, unsigned char view, unsigned char level, int is_column, int is_ahead);
int RS_landscapeCornersGetColumn(const LandscapeCorners *square, int columns); // where a column is kept that is this far from the middle
int RS_landscapeCornersGetRow(const LandscapeCorners *square, int rows); // the same for a row
void RS_landscapeStripPrepareRead(LandscapeViewCorners *corners, LandscapeStrip *strip, const LandscapeCorners *square, int block_size, short column, short row);
void RS_landscapeStripClip(short *first, short *last, int line, int is_column, int level, const LandscapeLimits *limits);
void RS_landscapeCacheBreakOffJump(); // breaks off a jump of the first view
Matrix34 *RS_landscapeGetVerticesToWorld(); // LandscapeData::vertices_to_world, or 0 if the level has no ground
void RS_landscapeSetDrawnViews(int views); // says which views are drawn, a bit for each
void RS_landscapeAddLight(const Vec3 *center, float radius); // these three: ShadingState calls them for lights, shadows and reflections on the ground
void RS_landscapeAddShadow(const Vec3 *center, float radius, ModelShade *shade);
void RS_landscapeAddReflection(const Vec3 *place, float radius, ModelPicture *picture);
void RS_landscapeCacheDisplayModeChanged(const char *name, int view_count, int is_before); // a DisplayModeListener
void RS_landscapeDataInit(); // finds the file about the ground of the level and sets up Landscape::file and data
void RS_landscapeCreateShader(); // makes Landscape::textures and shader
void RS_landscapeTexturesInit(LandscapeData *data); // makes the TextureObjects of LandscapeData::textures
void RS_landscapeCreate(LandscapeSettings *settings);
int RS_landscapeFindCloudLight(const LandscapeData *data);
void RS_landscapeChooseDrawFlags(const LandscapeData *data, int has_cloud_light); // works out Landscape::draw_flags
void RS_landscapeTexturesFree(LandscapeData *data);
void RS_landscapeBlockFillEmpty(LandscapeCorner *corners, int size, unsigned char block_size); // fills a block that is not in the file: flat and deep down
void RS_landscapeCacheSetDiscPriority(int priority); // LandscapeReader::disc_priority
void RS_landscapeStripWasRead(int result, int read); // is called when a strip was read
void RS_landscapeCacheForget(int view); // starts anew: no corners are there. view -1: for all views
void RS_landscapeCacheInitSlopeLimits(); // works out LandscapeReader::steepest_cosines and steep_slope_...
void RS_landscapeCacheInit(); // makes the squares of corners for all views
void RS_landscapeCacheFree(); // and frees them
extern Landscape *current_landscape; // 0 if the level has none

void RS_landscapeDrawArea(const LandscapeArea *area, int *has_matrices, unsigned int flags); // draws an area once more, cells with one of these LANDSCAPE_CELL_... flags
int RS_landscapeAreaSetFromCorners(LandscapeArea *area, const Vec3 *corners); // the cells that four corners lie in
typedef void (*LandscapeSquaresDraw)(const LandscapeCellDraw *cell, unsigned int left, unsigned int top, unsigned int right, unsigned int bottom);
void RS_landscapeDrawSquares(const LandscapeCellDraw *cell, unsigned int left, unsigned int top, unsigned int right, unsigned int bottom); // draws squares of a cell
void RS_landscapeDrawSquaresWithColor(const LandscapeCellDraw *cell, unsigned int left, unsigned int top, unsigned int right, unsigned int bottom);
// Draw one cell with the triangle strips of its level. grid_index: LandscapeData::finest_grid.
void RS_landscapeDrawCellGrass(const LandscapeCellDraw *cell, int grid_index, unsigned char matrix_index);
void RS_landscapeDrawCellPebbles(const LandscapeCellDraw *cell, int grid_index);
void RS_landscapeDrawCellPebblesDepth(const LandscapeCellDraw *cell, int grid_index);
typedef void (*LandscapeCellDrawer)(unsigned int first_vertex, unsigned int row_vertices); // draws a whole cell
extern const LandscapeCellDrawer landscape_cell_drawers[4]; // for each level of detail
// Where the corner at a place is kept. columns_left, rows_left: how many corners there are from it until the square starts again at its other side.
void RS_landscapeCacheFindCorner(LandscapeCorner **corner, int *columns_left, int *rows_left, int *size, int view, int level, int column, int row);
extern LandscapeWaves landscape_waves;
extern short landscape_span_capacity; // how many spans there is room for in landscape_spans
extern LandscapeSpan *landscape_spans; // the rows of cells that a view sees, while RS_landscapeViewFindCells works
extern LandscapeWaveTime landscape_wave_time;
extern short landscape_horizon_height; // the height of the ground at the horizon
// Writes a corner as a vertex: LandscapeVertex.
#define WRITE_LANDSCAPE_VERTEX(x, y, z, shade, blend, normal_x, normal_y, normal_z) \
    GXWGFifo[0].as_s16 = x; \
    GXWGFifo[0].as_s16 = y; \
    GXWGFifo[0].as_s16 = z; \
    GXWGFifo[0].as_u8 = shade; \
    GXWGFifo[0].as_u8 = blend; \
    GXWGFifo[0].as_s8 = normal_x; \
    GXWGFifo[0].as_s8 = normal_y; \
    GXWGFifo[0].as_s8 = normal_z

// The same for a vertex of the water, as three larger numbers: they are all put together before the first one is written. normal: 3 numbers.
#define WRITE_WATER_VERTEX(x, y, z, shade, opacity, normal) \
    unsigned int x_y = (x) << 16 | (unsigned short)(y); \
    unsigned int z_colors = (z) << 16 | (shade) << 8 | (opacity); \
    unsigned int normal_x_y = (unsigned short)(normal)[0] << 8 | (unsigned char)(normal)[1]; \
    GXWGFifo[0].as_u32 = x_y; \
    GXWGFifo[0].as_u32 = z_colors; \
    GXWGFifo[0].as_u16 = normal_x_y; \
    GXWGFifo[0].as_u8 = (normal)[2]

// These write a corner. corners: the three around it at the next level of detail, then its own. odd: 1: it lies between two columns of the next level,
// 2: between two rows. cell_mask: 0 for the bits of x and z that are 0 at the edge of a cell.
typedef void (*LandscapeCornerWriter)(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph);
// The same for a whole row of corners. corners: as above; sizes, columns_left: as RS_landscapeCacheFindCorner gives them for each of the four. morph goes on by morph_step
// after each corner, and that by morph_step_2.
typedef void (*LandscapeRowWriter)(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);

// All the functions of these two types. For the ground:
void RS_landscapeWriteMorphVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph); // goes over to the next level of detail
void RS_landscapeWriteHorizonVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph); // sinks to the horizon
void RS_landscapeWriteBorderVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph); // for LANDSCAPE_CELL_BORDER
// For the water:
void RS_landscapeWaterWriteMorphVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph);
void RS_landscapeWaterWriteHorizonVertex(LandscapeCorner **corners, int left, int top, int x, int z, int step, int cell_mask, int odd, int morph);
// For the ground: down to the horizon, at a border, and two that go over to the next level.
void RS_landscapeWriteHorizonRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
void RS_landscapeWriteBorderRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
void RS_landscapeWriteMorphRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
void RS_landscapeWriteMorphMiddleRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
// The same for the water, which has none for a border.
void RS_landscapeWaterWriteHorizonRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
void RS_landscapeWaterWriteMorphRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
void RS_landscapeWaterWriteMorphMiddleRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
    int *sizes, int *columns_left, int is_odd);
void RS_landscapeSetTransTweak(short threshold, short height); // LandscapeSettings::trans_tweak_threshold and trans_tweak_height for them

// Writes the vertices for some ranges of cells in one row. level: which square of corners; shift: a cell has 1 << this units, corner_shift: from one
// corner to the next there are 1 << this. eye_x, eye_z: the camera, in units.
void RS_landscapeWriteRowVertices(const LandscapeSpan *ranges, int row, unsigned char range_count, int view, unsigned char level, unsigned char step, unsigned char shift,
    unsigned char corner_shift, LandscapeCornerWriter write_corner, LandscapeRowWriter write_row, LandscapeRowWriter write_middle_row, float morph_start,
    float morph_scale, float eye_x, float eye_z);
// Makes the vertices for the ground of a row of cells: those with this level, and with LANDSCAPE_CELL_BORDER or without it. The parameter without a name
// gets the number of the grid.
void RS_landscapeMakeRowVertices(LandscapeCellDraw *cells, short count, short column, short row, int view, int cell_level, unsigned char level, unsigned char, int is_border,
    unsigned char step, unsigned char squares, unsigned char shift, unsigned char corner_shift, LandscapeCornerWriter write_corner, LandscapeRowWriter write_row,
    LandscapeRowWriter write_middle_row, float morph_start, float morph_scale, float eye_x, float eye_z);
// Makes the vertices for the water of a row of cells.
void RS_landscapeWaterMakeRowVertices(LandscapeCellDraw *cells, LandscapeWaterDraw *water, short count, short column, short row, int view, int cell_level, unsigned char level, unsigned char step,
    unsigned char squares, unsigned char shift, unsigned char corner_shift, LandscapeCornerWriter write_corner, LandscapeRowWriter write_row,
    LandscapeRowWriter write_middle_row, float morph_start, float morph_scale, float eye_x, float eye_z);
extern unsigned int landscape_vertex_count; // how many vertices there are in this frame
extern unsigned int landscape_vertex_limit; // how many there is room for
extern unsigned int landscape_vertex_capacity; // the same: landscape_vertex_limit gets it at the start of each frame
extern unsigned short landscape_odd_mask; // the lowest bit: a level's cells only have half a square of the next one, so that rows and columns can begin with an odd corner
extern int landscape_distance_offset; // is added to places before their distance to the camera is worked out
int RS_pebblesGetPlaneCount(int column, int row, unsigned int *count); // how often a cell is drawn once more, with other matrices; returns whether it is
void RS_pebblesLoadMatrices(int matrix);
extern Color last_landscape_color; // what RS_landscapeSampleColor found the last time
void RS_gfxLoadBumpAxes(int size);

float RS_landscapeGetBumpScale(const ViewCamera *camera); // how strong the bumps of the ground are: less near the ground
void RS_landscapeSetupDraw(int mode); // sets up drawing from the vertices of the ground
int RS_landscapeAreaSetFromCircle(LandscapeArea *area, const Vec3 *center, float radius); // the cells that a circle lies in
void RS_landscapeDrawShadows(); // draws the shadows of the models on the ground
void RS_landscapeDrawReflections(); // draws the reflections of the models in the water
void RS_landscapeWaterDraw(); // draws the water
void RS_landscapeWaterGetNormalMatrix(Matrix34 normal_matrix, const LandscapeData *data); // for the normals of the water
void RS_landscapeWaterDrawCells(LandscapeView *view); // draws the water of a view
void RS_landscapeWaterInit(WaterSettings *settings); // sets up the water, if the ground has some
void RS_landscapeWaterFree(); // and frees that
void RS_landscapeWaterMakeWaves(LandscapeWater *water); // makes its waves
void RS_landscapeWaterMakeWaveTables(short *waves, float height, float wave_height); // makes the tables of LandscapeWater::waves
void RS_landscapeWaterMakeRandomPlaces(unsigned short *places, int seed); // fills 16 * 16 random numbers: even ones from 0 to 510
unsigned short RS_landscapeGetMaxCells(); // how many cells of the finest grid a view can have at most
void RS_landscapeViewsInit(unsigned char view_count, unsigned short cell_count, unsigned short tile_count, float far_distance); // makes Landscape::views
void *RS_memSetWords(void *memory, int value, unsigned int size); // fills memory with a word; size is in bytes
float RS_landscapeGetLodScale(); // LandscapeSettings::lod_scale, or 1 with one view
void RS_groundCoverDraw(int is_grass); // draws all the grass on the ground, or all the pebbles (ground_cover.h)
const Vec3 *RS_landscapeGetGridEye(int view, int grid); // LandscapeView::grid_eyes, or 0
void RS_landscapeWaterSetupDraw(); // sets up drawing the water at one height
LandscapeCellDraw *RS_landscapeGetVisibleCell(int view, int grid, int column, int row); // a cell that is in view, or 0
void RS_landscapeGroundLoad(LandscapeSettings *settings); // makes the ground, and the trees and plants on it
void RS_landscapeGroundFree();
void RS_landscapeViewsFree(); // and frees them
extern LandscapeUnused *landscape_unused;
void RS_landscapeUnusedCreate(); // these two make and free 20 bytes that nothing in the code of the ground reads
void RS_landscapeUnusedFree();
void fn_7F3534EC(unsigned char view); // empty
void RS_landscapeViewFindCells(unsigned char view, unsigned short tile_count, unsigned char first_grid, unsigned char last_grid); // which cells the view sees
void RS_landscapeViewBegin(LandscapeView *view, const ViewCamera *camera, unsigned short tile_count); // starts a view for this frame
void RS_landscapeViewEnd(LandscapeView *view, const ViewCamera *camera); // finishes it
// These four: the parts of RS_landscapeViewFindCells for one grid.
void RS_landscapeWalkInit(LandscapeWalk *walk, LandscapeView *view, const ViewCamera *camera, unsigned char grid_index); // the distances, and where the camera is
void RS_landscapeWalkSetCorners(LandscapeWalk *walk, LandscapeViewGrid *view_grid, const ViewCamera *camera, unsigned char grid_index); // what the camera sees on the map
void RS_landscapeWalkSetBounds(LandscapeWalk *walk, LandscapeViewGrid *view_grid, const Vec3 *eye, int corner_count); // the rectangle of cells around the view
void RS_landscapeWalkFindSpans(LandscapeWalk *walk, LandscapeViewGrid *view_grid); // finds the first and the last cell of each row
// The next edge on one side of the outline of what the view sees, exactly as RS_tileViewNextEdge (tile_map.h) does it for the other kind of ground.
void RS_landscapeWalkNextEdge(LandscapeWalk *walk, int side, float *next_column, float *next_row, float *column_steps, float *row_steps, short *columns,
    short *previous_columns, short *row, short *directions, short *corners);
void RS_landscapeWalkStartCircle(LandscapeSpan *span, LandscapeEnds *offsets, float *row_offset, LandscapeEnds *distances, const LandscapeViewGrid *view_grid,
    const LandscapeWalk *walk); // where RS_landscapeWalkNextCircleRow starts
int RS_landscapeWalkFirstCell(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, short *column, short *row); // the first cell; returns 0 if there is none
int RS_landscapeWalkNextRow(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, short *column, short *row); // where to go on after the end of a row; 0: nowhere
void RS_landscapeWalkGetHeightLimits(LandscapeWalk *walk, LandscapeViewGrid *view_grid, int column, int row, LandscapeCellDraw **cell, float *floor_height, float *ceiling_height); // the planes at a cell
// How far a cell is away, and its level of detail: distance, how much larger that is at the next one, and where the next level begins. All of them squares.
void RS_landscapeWalkStartRow(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, short column, int row, float *distance, float *distance_step, float *level_end,
    LandscapeTileList **tile_list, unsigned char *level);
void RS_landscapeWalkNextLevel(LandscapeWalk *walk, const LandscapeViewGrid *view_grid, int column, int row, float *level_end, LandscapeTileList **tile_list,
    unsigned char *level); // goes over to the next level of detail
void RS_landscapeWalkFindMapCell(LandscapeWalk *walk, int column, int row, const LandscapeCell **cell, const LandscapeCellHeights **heights, int grid_index); // looks a cell up in the map
void RS_landscapeWalkFindWater(LandscapeWalk *walk, int column, int row, unsigned int *water_bits, int *has_water, int *unk_r8, float *negated_lowest, float *highest); // the water at a cell
// Whether a cell of the second grid is drawn although it lies in the first one: near the end of that.
int RS_landscapeWalkIsMapCellDrawn(const LandscapeWalk *walk, const LandscapeView *view, unsigned short *flags, int column, int row, LandscapeTileList **tile_list, float distance);
// Goes through a row of cells and puts those that can be seen into the lists.
void RS_landscapeWalkRow(LandscapeWalk *walk, LandscapeView *view, LandscapeViewGrid *view_grid, unsigned char grid_index, unsigned char level, int column, int row, int has_water,
    unsigned int water_bits, LandscapeViewGrid **grids, LandscapeTileList *tile_list, LandscapeCellDraw *cell, const LandscapeCell *map_cell,
    const LandscapeCellHeights *heights, float floor_height, float ceiling_height, float distance, float distance_step, float level_end,
    float distance_step_2, float border_end, float negated_lowest_water, float highest_water);
void RS_landscapeWalkCells(LandscapeWalk *walk, LandscapeView *view, LandscapeViewGrid *view_grid, unsigned char grid_index); // goes through the rows of cells
// These three: where the levels of detail of a grid begin and end; the border between both grids, returns where the first one ends; the horizon. grid: the
// second one for the last two; distances: LandscapeSettings::lod from its first level on; lod_bias makes all distances shorter.
void RS_landscapeGridSetLevels(LandscapeLevels *levels, const LandscapeGrid *grid, const float *distances, float lod_scale, float lod_bias, unsigned char grid_index,
    float border);
float RS_landscapeSetGridBorder(LandscapeBorder *border, const LandscapeGrid *grid, const float *distances, float lod_scale, float lod_bias);
void RS_landscapeSetHorizon(LandscapeSink *sink, const LandscapeGrid *grid, const float *distances, float lod_bias);
// Which cells of a grid a circle on the ground covers, of those in the rectangle that a view sees
void RS_landscapeGetCellsInCircle(int *left, int *top, int *right, int *bottom, int view, unsigned char grid_index, const Vec3 *center, float radius);
float RS_landscapeGetLodBias(const ViewCamera *camera); // LandscapeSettings::lod_bias for how high the camera is
void RS_landscapeViewSetLevels(LandscapeView *view, float lod_bias, float lod_scale); // works out where the levels of detail begin
void RS_landscapeResetCellLights(); // forgets that no lights are on
void RS_landscapeSetCellLights(const LandscapeCellDraw *cell, int grid, int column, int row); // turns the lights on that reach a cell
void RS_landscapeDrawCells(const LandscapeView *view); // draws the ground
void RS_landscapeWaterDrawBottom(); // draws the bottom of the water
void RS_landscapeDrawCellPebblesColor(const LandscapeCellDraw *cell, int grid); // draws a whole cell
extern const unsigned char ground_cover_mask_weights[3][8]; // LANDSCAPE_WEIGHT_...: for one to three materials, and a bit for each one that is asked for
int RS_landscapeViewHasBumps(unsigned char view); // whether a view sees ground with a bump map
void RS_landscapeMakeViewVertices(LandscapeView *view, unsigned char index); // makes the vertices of a view
// Before and after the vertices are made. The first keeps the graphics quantization registers and f21 to f31, sets the registers up for the functions that
// write the vertices and gets the memory for them; the second puts the registers back.
void RS_landscapeVerticesBegin(int *quantization, double *registers, Vec2 *register_pairs);
void RS_landscapeVerticesEnd(const int *quantization, const double *registers, const Vec2 *register_pairs);
void RS_landscapeWaterUpdate(float seconds); // moves the waves
void RS_waterShaderUpdate(WaterShader *water, float seconds);
// Moves the two ends of a row to where the ground is level_distance away, and then goes on to the next row. offsets: how far the ends are from the camera sideways;
// row_offset: how far the row is; distances: the squares of the distance. All in cells.
void RS_landscapeWalkNextCircleRow(LandscapeSpan *span, LandscapeEnds *offsets, float *row_offset, LandscapeEnds *distances, const int *middle, const LandscapeWalk *walk);
int RS_landscapeWaterGetWavePlace(const LandscapeWater *water, int x, int z); // LandscapeWater::RS_getWave
void RS_landscapeWaterGetNormal(const LandscapeWater *water, int *normal, int x, int z, int step); // which way the water leans at a place
int RS_landscapeWaterGetOpacity(int water_height, int ground_height); // how much one sees of the water: more where it is deep
int RS_landscapeSetMaxVertices(int max_vertices); // sets Landscape::max_vertices, and returns what it was
void RS_landscapeAreaGetHeights(float *middle_height, float *half_height, const LandscapeArea *area);

}

#endif

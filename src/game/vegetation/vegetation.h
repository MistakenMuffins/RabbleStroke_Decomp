#ifndef VEGETATION_H
#define VEGETATION_H

// Plants on the ground, which are put down at random around the camera, a square cell at a time.

#include "arcade/arcade.h"
#include "math_asm.h"
#include "graphics/cache_stream.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "models/model.h"
#include "system/random.h"
#include "graphics/side_pictures.h"
#include "shading/tev.h"
#include "vegetation/vegetation_occluder.h"
#include "vegetation/vegetation_settings.h"

// Asks the landscape about the materials at a place. It remembers the cell that the last one was in.
struct LandscapeLookup;
extern "C" void RS_landscapeLookupInit(LandscapeLookup *lookup); // gets it ready, with no cell yet

struct LandscapeLookup {
    int is_ready;
    int mix; // which of the materials count, see RS_landscapeLookupGetShare
    unsigned int material_count; // of the cell
    int column; // these two: the cell
    int row;
    short plants; // what was asked for
    unsigned char unk_16[2];
    const unsigned char *mask; // how the materials mix, read past the cache; only if there is more than one
    unsigned short mask_width; // in pixels
    unsigned short mask_height;

    LandscapeLookup() NAMED(LandscapeLookup__ctor);

    // One byte of the mask, which has to be read in whole words.
    unsigned char RS_getMaskByte(int offset) const
    {
        union {
            unsigned int word;
            unsigned char bytes[4];
        } part;

        part.word = *(const unsigned int *)&mask[offset & ~3];
        return part.bytes[offset & 3];
    }

    // The masks for two materials: 4 bits for each pixel, in tiles of 8 * 8 (GX_TF_I4). Returns 0 to 1.
    float RS_getMask2(int x, int y) const
    {
        unsigned char value = RS_getMaskByte(((x & 7) + ((y & 7) << 3) >> 1) + ((x >> 3) + (mask_width >> 3) * (y >> 3) << 5));

        if (x & 1)
            return (value & 0xf) * (1.0f / 15.0f);
        return (value >> 4) * (1.0f / 15.0f);
    }

    // The masks for three materials: 4 bits for each of two of them, in tiles of 8 * 4 (GX_TF_IA4).
    unsigned char RS_getMask3(int x, int y) const
    {
        int offset = (x & 7) + ((y & 3) << 3) + ((x >> 3) + (mask_width >> 3) * (y >> 2) << 5);

        return RS_getMaskByte(offset);
    }

    float RS_getMask3Low(int x, int y) const { return (RS_getMask3(x, y) & 0xf) * (1.0f / 15.0f); }
    float RS_getMask3High(int x, int y) const { return (RS_getMask3(x, y) >> 4) * (1.0f / 15.0f); }
};

// Two of the numbers are in 16 bits, in format 7 (see RS_storeShort).
struct Plant {
    short x; // from the corner of the cell
    short z;
    float y;
    signed char normal[3]; // VEGPosManagerHMap: the ground's, in format 6
    unsigned char variation; // how far it is turned. Of a small plant: in steps of 1/256 of a full turn; of a fern: where its cosine is in Vegetation::random_turns
    unsigned char type; // which kind of small plant or fern it is
    unsigned char unk_d[3];

    Plant() {}

    void RS_setPlace(const Vec3 &place)
    {
        RS_storeShortAt(&x, place.u.values[0]);
        y = place.u.values[1];
        RS_storeShortAt(&z, place.u.values[2]);
    }
    void RS_getPlace(Vec3 &place) const
    {
        place.u.values[0] = RS_loadShortAt(&x);
        place.u.values[1] = y;
        place.u.values[2] = RS_loadShortAt(&z);
    }
    void RS_setNormal(const Vec3 &value)
    {
        RS_storeByteAt(&normal[0], value.u.values[0]);
        RS_storeByteAt(&normal[1], value.u.values[1]);
        RS_storeByteAt(&normal[2], value.u.values[2]);
    }
    void RS_getNormal(Vec3 &result) const
    {
        result.u.values[0] = RS_loadByteAt(&normal[0]);
        result.u.values[1] = RS_loadByteAt(&normal[1]);
        result.u.values[2] = RS_loadByteAt(&normal[2]);
    }
};

// A square of the ground with its plants. 0xffff as next or previous: none.
struct PlantCell {
    u16 next; // in the list of the cells in use the one that was used before it, or the next free one
    u16 previous;
    Plant *plants;
    u16 plant_count;
    int x; // which square it is, counted from the origin of the level
    int z;
    Vec3 center; // of the sphere around its plants
    float radius;
};

// Finds a cell by its x and z: one entry of a hash table.
struct PlantCellEntry {
    int x;
    int z;
    u16 next; // in the same bucket
    u16 previous;
    u16 cell;
};

struct VEGPosManager {
    u16 oldest_cell; // the last one in the list of the cells in use, 0xffff: none
    u16 newest_cell;
    u16 free_cell; // the first one that has not been used yet
    PlantCell *cells;
    u16 plants_per_cell; // at most
    u16 cell_count;
    u16 *buckets; // the first entry for each hash value, 0xffff: none
    u16 bucket_count;
    PlantCellEntry *entries; // as many as cells
    PlaceList *free_entries;
    float cell_size; // the length of a side
    int left; // the squares that are looked at now
    int top;
    int right;
    int bottom;
    int next_x; // which of them is next
    int next_z;

    VEGPosManager(u16 cell_count, u16 bucket_count, float cell_size, u16 plants_per_cell) NAMED(VEGPosManager__ctor);
    virtual void RS_fillCell(PlantCell *cell) = 0; // puts plants on it
    virtual ~VEGPosManager();
};

// Puts the ferns on the landscape.
struct VEGPosManagerFerns : VEGPosManager {
    u16 plant_count; // in a cell
    float cell_length; // the same as cell_size
    float plant_radius; // of the largest plant
    const unsigned char *kinds; // Vegetation::random_ferns
    const Vec3 *corner; // of the landscape

    VEGPosManagerFerns(u16 cell_count, u16 bucket_count, u16 plants_per_cell, float cell_size, float plant_radius, const unsigned char *kinds,
        const Vec3 *corner);
    virtual void RS_fillCell(PlantCell *cell) NAMED(VEGPosManagerFerns__RS_fillCell);
};

struct VEGTypeModels;

// Puts the small plants (VEGType) on the landscape, where its materials have them.
struct VEGPosManagerHMap : VEGPosManager {
    LandscapeLookup lookup;
    bool uses_rnd_rotations;
    bool needs_normal; // each plant gets the ground's normal
    u16 locations_per_tile;
    float tile_size; // the same as cell_size
    unsigned short plants; // LandscapeMaterial::plants
    VEGTypeModels *models;

    VEGPosManagerHMap(u16 cell_count, u16 bucket_count, u16 locations_per_tile, float tile_size, bool uses_rnd_rotations, bool needs_normal,
        unsigned short plants, VEGTypeModels *models);
    virtual void RS_fillCell(PlantCell *cell) NAMED(VEGPosManagerHMap__RS_fillCell);
};

// The bucket where the search for a square starts.
inline unsigned int RS_plantHash(const VEGPosManager *manager, int x, int z)
{
    return (((unsigned long long)x << 32) | z) % manager->bucket_count;
}

// Makes a cell the first one in the list of those in use.
inline void RS_setNewest(VEGPosManager *plants, int cell)
{
    if ((plants->cells[cell].next = plants->newest_cell) != 0xffff)
        plants->cells[plants->newest_cell].previous = cell;
    plants->cells[cell].previous = 0xffff;
    plants->newest_cell = cell;
}

// The squares of two distances between which something changes.
struct VegetationFadeSquares {
    float start;
    float end;
    float scale; // 1 / (end - start), or 511 / (end - start) for the trees
};

enum { VEGETATION_COLUMN_COUNT = 16 }; // pictures around a plant (SidePictures)

// A plant's pictures, ready for drawing it as a flat rectangle.
struct VegetationSprite {
    // For each side: what makes the graphics chip use the picture of that side as its first texture and the next one as its second
    unsigned int texture_commands[2][VEGETATION_COLUMN_COUNT];
    Matrix34 corner_matrix; // from 0 and 1 to the corners
};

// A kind of tree.
struct VegetationTree {
    MiniInstance *model;
    Sphere sphere;
    float trunk_radius; // these two and size are from RS_treeMeasure
    float leaves_radius; // that of the trunk if there is no material for leaves
    int is_small; // size is less than half of that of the largest kind
    float size; // the height of the highest point of the trunk
    VegetationSprite sprite;
    float cone_height; // for the search for hits the tree is a cone that stands on the ground (RS_treeSearchFindFirst): from there to its tip
    float cone_cosine_squared; // of the angle at the tip, between the vertical axis and the side
    float cone_inverse_sine; // of the same angle; times the radius of what flies: how much higher the tip has to be for it
};

// A kind of fern.
struct VegetationFern {
    MiniInstance *model;
    unsigned char shader;
    unsigned char unk_5[3];
    Sphere sphere;
    float view_margin; // is added to the radius
    float shadow_reach; // 0, or what RS_vegetationUpdateFernMargins makes view_margin from
    VegetationSprite sprite;
};

struct VegetationPart {
    unsigned char shader;
    unsigned short first_position; // its first one in VegetationBundle::positions, if they are not shared
    ModelMeshBatch *batch;
    Sphere sphere;
    // What the batch had before its vertices were put together with those of the others: for giving it back (RS_modelBundleFree).
    void *commands;
    void *positions;
    void *normals;
    void *texture_coordinates;
};

// The sizes of all kinds of trees, one after another, and the vertices of all of them, already put together: a file. Until it is_ready its addresses
// are counted from its start.
struct VegetationMeasures {
    unsigned short size; // of what belongs to one kind in measures, in bytes
    unsigned short frame_size;
    unsigned char is_ready;
    void *positions;
    void *normals;
    void *texture_coordinates;
    unsigned char *measures;
    unsigned char *commands; // of all parts, one after another
    int *command_sizes; // in bytes, for each part

    // Those of one kind. In bytes, as only the file says how many a kind has.
    const float *RS_getMeasures(unsigned int kind) const { return (const float *)&measures[kind * size]; }
};

enum { MAX_BUNDLE_SHADERS = 3, MAX_BUNDLE_PARTS = 1920 };
enum { SWAY_FRAME_COUNT = 64 }; // so often are the positions of what sways in memory, each time moved a little

// All trees or all ferns put together, so that they are drawn at once. RS_modelBundleCreate makes one.
struct VegetationBundle {
    unsigned short part_count;
    unsigned char shader_count;
    unsigned short material_flags; // all that any of its shaders has, for RS_materialPrepareDraw
    Material *shaders[MAX_BUNDLE_SHADERS]; // shader_count of them
    unsigned short attributes[MAX_BUNDLE_SHADERS]; // what the vertices with each shader have: ModelMeshBatch::attributes
    unsigned short first_parts[21]; // of each kind of plant
    unsigned short part_word_count; // the highest number of parts of a kind, divided by 32: how many words with a bit for each part
    unsigned short first_shader_parts[20][MAX_BUNDLE_SHADERS + 1]; // the same for each of its shaders
    VegetationPart parts[MAX_BUNDLE_PARTS]; // part_count of them
    unsigned char vertex_format_count;
    int vertex_formats[8]; // how the graphics chip reads the vertices, like ModelMesh::formats
    // The vertices of all parts, each different one only once.
    void *positions;
    void *normals;
    void *texture_coordinates; // or 0
    unsigned short frame_size; // of all positions, in bytes; for what sways, SWAY_FRAME_COUNT times this is in memory
    unsigned short vertex_count; // of the positions
    unsigned short normal_count;
    unsigned short texture_coordinate_count;
    unsigned char texture_coordinate_size; // these three: of one of them, in bytes
    unsigned char normal_size;
    unsigned char position_size;
    unsigned short position_capacity; // these three: how many there is room for
    unsigned short normal_capacity;
    unsigned short texture_coordinate_capacity;
    VegetationMeasures *measures; // 0 if there are none and the kinds have to be measured
    unsigned char unk_12d30[0x12d38 - 0x12d30];
};

// The models that are to be put together: RS_modelBundleAddModel adds one.
struct BundleModels {
    unsigned int count;
    int sways[20]; // whether it moves in the wind; the lowest bit
    MiniInstance *models[20];
};

// The list of models in the level data (LevelDataTable::vegetation_models) that the plants are made from.
struct VegetationModels {
    unsigned int tree_count;
    unsigned int fern_count;
    unsigned char unk_8[0xc - 0x8];
    void *unk_c; // UNUSED: only made into an address when the level data is loaded
    float *shares; // how much of all trees each kind is; then the same for the ferns
    const char *names[1]; // of the trees, then of the ferns
};

// The file "veg/streamInfo".
struct VegetationStreamInfo {
    unsigned char unk_0[0x2c];
    unsigned short cell_size; // these four become the members of Vegetation with the same names
    unsigned short column_count;
    unsigned short row_count;
    union {
        int offset; // in the file
        void *data;
    } first_trees;
};

// Which one of Vegetation::materials (RS_vegetationInitMaterials). The pictures have two each: one picture alone, or two that are mixed.
enum {
    VEGETATION_MATERIAL_TREES = 0,
    VEGETATION_MATERIAL_TREES_MIXED = 1,
    VEGETATION_MATERIAL_FERNS = 2,
    VEGETATION_MATERIAL_FERNS_MIXED = 3,
    VEGETATION_MATERIAL_LEAVES = 4, // before the leaves themselves are drawn
    VEGETATION_MATERIAL_FERN_LAYER = 5,
    VEGETATION_MATERIAL_CANOPY = 6,
    VEGETATION_MATERIAL_SHADOWS = 7 // the pictures of the ferns again, lying on the ground as their shadows
};

enum { VEGETATION_MATERIAL_COUNT = 8, VISIBLE_TILE_COUNT = 8192, RANDOM_TURN_COUNT = 32, RANDOM_KIND_COUNT = 64, BLEND_COUNT = 512, BLEND_AXIS_COUNT = 4 };

// Which squares of a row of them a view sees.
struct VegetationSpan {
    short first; // columns
    short last;

    void RS_set(short new_first, short new_last)
    {
        first = new_first;
        last = new_last;
    }
};

// A square of the ground in view.
struct VegetationVisibleTile {
    short column;
    short row;
    float distance; // from the eye, squared
};

// Finds the squares at the start of a list that lie next to each other in one row, and returns the first square behind them. They can go to the right or to the
// left.
inline const VegetationVisibleTile *RS_getRun(short &run_first, short &run_last, short &run_row, const VegetationVisibleTile *tile,
                                              const VegetationVisibleTile *end)
{
    short column = tile->column;
    short row = tile->row;

    tile++;

    short last = column;
    short first = last;

    while (tile < end && tile->row == row && tile->column > last) {
        last = tile->column;
        tile++;
    }
    while (tile < end && tile->row == row && tile->column < first) {
        first = tile->column;
        tile++;
    }
    run_first = first;
    run_last = last;
    run_row = row;
    return tile;
}

// These two: the trees near a view, in this frame and in the last one (RS_nearTreesAdd, RS_nearTreesHadTree, RS_nearTreesStartFrame).
struct VegetationViewLists {
    unsigned short count;
    unsigned short last_count;
};

enum { MAX_NEAR_TREES = 32, NEAR_TREE_PLACES_SIZE = MAX_NEAR_TREES * 2 * sizeof(float) };

struct VegetationViewMemory {
    float *places; // x and z of each one, MAX_NEAR_TREES of them
    float *last_places;
};

// A plant that always stands at the same place. Those of a cell are one after another; the last one has NO_PLANT in kind.
struct PlacedPlant {
    union {
        struct {
            signed char rotation[9]; // the three axes, 89 to 255 long
            unsigned char kind; // PLACED_PLANT_..., or NO_PLANT
        };
        // One of the level data that has no rotation. RS_placedPlantUpdateShadow works these out from the light.
        struct {
            unsigned short light_change_count; // Vegetation::light_change_count at that time; 0: never yet
            // How much higher than the plant the ground is at the end of its shadow, in 1/256
            short old_shadow_rise; // for the previous direction of the light, and
            short shadow_rise; // for the current one
            union {
                unsigned int shadow_lengths; // how long the shadow is, in 1/32: 12 bits for the previous direction, 12 for the current one; and then kind
                unsigned char shadow_length_bytes[4]; // the same, one by one
            } __attribute__((packed));
        } __attribute__((packed));
    };
    unsigned short x; // these three: 0 to 65535 through the cell
    unsigned short y; // or 0 if it stands on the ground
    unsigned short z;
};

enum { NO_PLANT = 255 };

enum { // PlacedPlant::kind
    PLACED_PLANT_KIND = 7, // which one of Vegetation::ferns it is
    PLACED_PLANT_HAS_SHADOW_SHIFT = 3, // one bit
    PLACED_PLANT_SCALE_SHIFT = 4 // above this: which one of Vegetation::random_scales it has
};

// What is written about a fern or tree that a view sees as a model, in Vegetation::geometry_ferns and geometry_trees. For a tree there follows a word for every 32
// parts of its model, with a bit for each part that is in view.
struct VegetationGeometryItem {
    unsigned char kind; // of a tree: in the lowest 7 bits
    unsigned char alpha;
    unsigned short matrix; // which one of render_stream's main list
};

enum { GEOMETRY_ITEM_NEAR_SHIFT = 7 }; // the highest bit of kind: nearer than VegetationSettings::clip_dist, and what sticks out of the picture is cut off

// The same for one that is seen as a picture.
struct VegetationSpriteItem {
    union {
        unsigned short picture; // the kind in the highest 4 bits, then from which side it is seen, and how far to blend to the next one (Vegetation::blend_table)
        struct {
            unsigned char kind_and_side; // SPRITE_ITEM_...
            unsigned char blend;
        };
    };
    unsigned char visible_strips; // of a tree: a bit for each eighth of its width that nearer trees do not hide
    unsigned char alpha;
    unsigned short matrix;
};

// In kind_and_side.
enum {
    SPRITE_ITEM_SIDE = 15,
    SPRITE_ITEM_KIND_SHIFT = 4, // above this, 3 bits: which kind
    SPRITE_ITEM_KIND = 7,
    SPRITE_ITEM_BLENDS_SHIFT = 7 // the highest bit: it is drawn in the second pass, which mixes two pictures
};

// In Vegetation::fern_shadows: for the plants of the level data that depend on the light.
struct VegetationLightItem {
    unsigned char kind;
    float shadow_rise; // how much higher than the plant the ground is at the end of its shadow (RS_placedPlantUpdateShadow)
    float shadow_length; // how long that is
    Vec3 place;
};

// A tree of the level.
struct PlacedTree {
    Vec3 position; // from LandscapeData::corner
    unsigned short flags; // PLACED_TREE_...
    unsigned char unk_e[0x10 - 0xe];
};

enum {
    PLACED_TREE_KIND = 3, // which one of Vegetation::trees it is
    PLACED_TREE_GONE = 4, // it has fallen: a line can't hit it
    PLACED_TREE_OUTCOME = 0xf8, // what a hit does to it, for OBJtreeAI::RS_onHit. 0: nothing, it can't fall or explode
    PLACED_TREE_OUTCOME_SHIFT = 3, // to them. Then the lowest 2 bits say: 0: it explodes, else it falls
    PLACED_TREE_RANDOM_OUTCOME = 8, // this one of them: a random number is taken instead
    PLACED_TREE_SCALE_SHIFT = 8, // above this: which one of Vegetation::random_scales it has
    PLACED_TREE_SCALE = 31
};

// A square of the ground that the search for a tree along a line looks at.
struct TreeSearchCell {
    float distance; // from the start of the line
    int column;
    int row;
};

enum { MAX_TREE_SEARCH_CELLS = 384 };

// Finds the tree that a line hits first (RS_treeSearchFindFirst).
struct TreeSearch {
    float distance; // to the nearest one so far
    Vec3 tip; // of its cone, from LandscapeData::corner
    int cell_count;
    int next_cell; // the one that RS_treeSearchNextCell returns next
    TreeSearchCell cells[MAX_TREE_SEARCH_CELLS]; // the nearest one first
    unsigned char hit_part; // becomes GroundHit::hit_part: 1, or 129 if the line starts inside of the tree
    unsigned short tree; // which one of Vegetation::placed_trees
};

enum { MAX_FADING_TREES = 16 };

// Everything about the forest of a level.
struct Vegetation {
    Matrix34 world_to_cells; // x and z become a column and a row of the squares that are planted together
    unsigned char view_count;
    unsigned char drawn_views; // these three have a bit for each view, like TileInfo's
    unsigned char active_views;
    unsigned char visible_views;
    unsigned char disable_counts[2]; // for each view: how often it was hidden, like TileInfo::disable_counts
    unsigned char is_new_frame; // no view has written its trees and ferns to the lists of render_stream yet
    unsigned char unk_37;
    // What the view that is drawn sees of the squares: its camera, then the four corners of what it sees far away, counted in squares
    Vec3 view_corners[5];
    Vec3 view_outline[9]; // these two are from RS_hullFromPoints: what is around those five.
    float view_width; // seen from above: to each side at a distance of 1, from RS_hullGetCornerTangent
    int eye_column; // the square that the camera is over
    int eye_row;
    int view_outline_ends[4];
    int eye_span; // these three count in visible_cells: the row that the camera is in, and the first and last ones
    int first_span;
    int last_span;
    int visible_cell_limit;
    VegetationSpan *visible_cells; // for each row that the view that is drawn sees. All arrays up to blend_axes are in one piece of memory; 0 if the level has no vegetation
    // Where RS_vegetationNextCellRun is on its way through them, from the camera outwards
    int next_span;
    int end_span;
    int span_step; // 1 or -1
    int column_step; // the same
    int end_column;
    unsigned char unk_124[0x128 - 0x124];
    Vec3 eye; // of the view that is drawn, from the corner of the landscape
    unsigned int visible_tile_count;
    VegetationVisibleTile *visible_tiles; // VISIBLE_TILE_COUNT of them; for the plants of the level data
    // Tables that make each plant a bit different. The first two are chosen from by a number that comes from the plant's place.
    float *random_turns; // RANDOM_TURN_COUNT cosines and sines, one after the other
    float *random_scales; // the heights of the trees, VegetationSettings::random_scale_count of them
    unsigned char *random_trees; // kinds of plants, RANDOM_KIND_COUNT each: as often as VegetationModels::shares says
    unsigned char *random_ferns;
    // From the distance between two pictures of a plant (SidePictures) how far to blend from one to the next one, BLEND_COUNT + 2 of them
    unsigned short *blend_table;
    Vec2 *blend_axes; // BLEND_AXIS_COUNT of them
    unsigned char light_set; // these two are from GAME: that of the vegetation, and
    unsigned char decoration_light_set; // that of the last shader of the ferns with uses_sprites
    unsigned char unk_156[0x158 - 0x156];
    CacheStreams *render_stream;
    // The lists of it, for what is drawn in a frame.
    CacheStream *geometry_trees;
    CacheStream *sprite_trees;
    CacheStream *geometry_ferns;
    CacheStream *sprite_ferns;
    CacheStream *fern_shadows;
    Material *materials; // VEGETATION_MATERIAL_COUNT of them; the memory for the trees and ferns comes after them
    unsigned short cell_size; // of the squares of ground that are planted together
    unsigned short column_count; // of those squares. This and what follows up to placed_trees comes from the file "veg/streamInfo"
    unsigned short row_count;
    unsigned char unk_17a[0x17c - 0x17a];
    unsigned short *first_trees; // for each square, row after row: where its trees start in placed_trees. The next one's is where they end
    PlacedTree *placed_trees; // the file "veg/streamImage"
    unsigned int tree_count;
    unsigned short max_trees_in_a_meta_tile;
    unsigned short last_max_trees_in_a_meta_tile; // before a cutscene changed it (RS_vegetationSetTreeDensity)
    unsigned char trunk_shader; // which one of tree_bundle's
    unsigned char leaves_shader; // the other one, 255: none
    unsigned char unk_18e[0x190 - 0x18e];
    float largest_cone_radius; // of all kinds of trees, on the ground
    VegetationBundle *tree_bundle;
    VegetationTree *trees;
    SidePictureList *tree_pictures;
    // The trees that fade out, because something has hit them, are drawn after all others
    unsigned short fading_tree_count;
    unsigned char fading_tree_kinds[MAX_FADING_TREES];
    unsigned char fading_tree_alphas[MAX_FADING_TREES];
    MatrixValue fading_tree_matrices[MAX_FADING_TREES]; // to the camera
    VEGPosManager *fern_managers[2]; // for each view
    unsigned int fern_count;
    unsigned int fern_picture_count; // the last fern has none with uses_sprites
    float fern_time; // which one of the SWAY_FRAME_COUNT positions the vertices of the ferns have now, if they move (VegetationSettings::fern_sway)
    VegetationBundle *fern_bundle;
    VegetationFern *ferns;
    SidePictureList *fern_pictures;
    float fern_to_sprite_start[2]; // the squares of these distances, for each shader of the ferns
    float fern_to_sprite_end[2];
    float fern_to_sprite_scale[2]; // 1 / (end - start)
    VegetationFadeSquares fern_from_nothing;
    float fern_to_nothing_start[2];
    float fern_to_nothing_end[2];
    float fern_to_nothing_scale[2];
    float fern_limit[2]; // no ferns further away than this, squared as well
    VegetationFadeSquares tree_to_sprite;
    float near_tree_hide_square; // these two: the squares of what RS_vegetationSetNearTreeDistances gets. A tree nearer than this is only drawn if it was in near_trees in the last frame
    float near_tree_remember_square; // one nearer than this is put into near_trees
    VegetationViewLists near_tree_counts[2]; // for each view
    VegetationViewMemory near_trees[2]; // the same
    VegetationOccluder *occluder; // what the near trees hide in the view that is drawn
    unsigned char has_small_trees; // whether the trees are of another size
    unsigned short *first_placed_plants; // for each cell of the landscape its first one in placed_plants
    PlacedPlant *placed_plants; // where the plants stand on a level with VegetationSettings::uses_sprites
    Vec3 light_directions[2]; // the previous one and the current one. RS_vegetationUpdateLight moves them on when the light has turned by a degree or more
    unsigned short light_change_count; // how often it did that; starts at 2
    float light_turn; // by how much the light has turned since then, in degrees
    float slope_limit[3]; // cosine, sine and cosine of an angle in the settings
    VegetationSettings *settings;

    // The next item to write.
    VegetationGeometryItem *RS_getGeometryFern() const { return (VegetationGeometryItem *)geometry_ferns->item; }
    VegetationGeometryItem *RS_getGeometryTree() const { return (VegetationGeometryItem *)geometry_trees->item; }
    VegetationSpriteItem *RS_getSpriteTree() const { return (VegetationSpriteItem *)sprite_trees->item; }
    VegetationSpriteItem *RS_getSpriteFern() const { return (VegetationSpriteItem *)sprite_ferns->item; }
    VegetationLightItem *RS_getLightItem() const { return (VegetationLightItem *)fern_shadows->item; }
};

// How far a plant has faded at a distance: 0 at start, then more by scale. Both distances are squared.
inline unsigned short RS_getFade(float distance, float start, float scale)
{
    return (unsigned short)((distance - start) * scale);
}

// The direction straight out of the side of an upright cone. from_tip: from its tip to a place on the side. The length is not 1.
inline void RS_setConeNormal(Vec3 &normal, const Vec3 &from_tip)
{
    normal.RS_set(-from_tip.u.values[0] * from_tip.u.values[1],
        from_tip.u.values[2] * from_tip.u.values[2] + from_tip.u.values[0] * from_tip.u.values[0], -from_tip.u.values[2] * from_tip.u.values[1]);
}

enum { HIT_TREE = 0x1000000 }; // in GroundHit::hit_id, with the number in Vegetation::placed_trees

// The matrices of the main list become the array that loadPositionMatrix and loadNormalMatrixRow (tev.h) load from.
inline void RS_setMatrixArrays(CacheStreams *streams)
{
    u8 *matrices;
    u8 matrix_size;

    RS_cacheStreamsGetMainArray(streams, &matrices, &matrix_size);
    fn_7F637410(ARRAY_POSITION_MATRICES, matrices, matrix_size);
    fn_7F637410(ARRAY_NORMAL_MATRICES, matrices, sizeof(float[4]));
}

// Some random places in a fern: the result of RS_vegetationFindTouchedFern.
struct FernPlaces {
    int unk_0; // always 0; RS_worldHitsUpdateFernLeaves only uses the places if it is
    Vec3 places[24]; // as many as the caller asks for; its only caller, RS_worldHitsUpdateFernLeaves, has room for 24 and asks for 16
};

struct GAME;
struct ViewCamera;
struct GroundHit;
struct Message;
struct LevelDataTable;

extern "C" {

extern Vegetation current_vegetation;
extern LandscapeLookup vegetation_lookup;
extern BundleModels bundle_models;
extern TreeSearch tree_search;
extern void *vegetation_unused_memory; // 28 bytes that a level with vegetation allocates (RS_vegetationStreamInit). UNUSED: nothing uses them
extern ProjectedLight *vegetation_projected_light; // the first light with a picture, while the vegetation is drawn with it; else 0
extern int draws_vegetation; // 0: no vegetation is drawn. Its value from the start is not 0
extern FrameMemoryMark vegetation_memory_mark; // before the lists of render_stream
extern VegetationModels *placed_plant_models; // the plants of a level with uses_sprites; RS_placedPlantsListModels makes it from the level data. All are ferns
extern VegetationStreamInfo *vegetation_stream_info; // 0 if the level has none

void RS_vegetationListFerns(ViewCamera *camera); // writes down which ferns the current view sees
void RS_vegetationListPlacedPlants(ViewCamera *camera); // the same on a level with VegetationSettings::uses_sprites
void RS_placedPlantSetRotation(PlacedPlant *plant, const Vec3 *normal); // gives a plant on the ground a random rotation that follows it
void RS_placedPlantUpdateShadow(PlacedPlant *plant, VegetationFern *fern, float scale, float x, float y, float z); // the light has changed

// The radius of the trunk, that of the leaves and the height of a kind of tree, from the measures of a bundle.
const float *RS_modelBundleGetMeasures(VegetationBundle *bundle, unsigned int tree);
void RS_modelBundleSaveMeasures(VegetationBundle *bundle, unsigned int tree, const float *measures, int size); // does nothing
unsigned int RS_modelBundleGetVertexCount(VegetationBundle *bundle, unsigned int part); // how many vertices it has
void RS_modelBundleGetVertex(Vec3 *result, VegetationBundle *bundle, unsigned int part, unsigned int vertex); // the place of one of them
float RS_treeGetTrunkRadius(const Vec3 *points, float count, float highest); // how wide the trunk is: how far from the middle the highest point up to this height is
float RS_treeGetHeight(const Vec3 *points, float count); // the height of the highest one

// Puts several models together: start, add each one, then finish.
void RS_modelBundleStart();
unsigned char RS_modelBundleAddModel(MiniInstance *model, int sways); // returns its number
// has_index16: the drawing commands of the models have 16 bits for each index, not 8; all do. name: of a file with the finished vertices, or 0; without it
// they are put together now. sway: how far those that sway do it.
VegetationBundle *RS_modelBundleCreate(int has_index16, const char *name, float sway);
// What RS_modelBundleCreate needs. The first puts the vertices of a part to the others, the second makes the frames of all that sways, the third those of one part of
// the positions, and the fourth uses the file with the finished vertices.
void RS_modelBundleAddPart(VegetationBundle *bundle, VegetationPart *part, ModelMeshBatch *batch, int has_index16, bool sways);
void RS_modelBundleMakeSwayFrames(VegetationBundle *bundle, float sway);
void RS_modelBundleSwayVertices(VegetationBundle *bundle, float sway, unsigned int frame_count, unsigned char *positions, unsigned int position_count, unsigned int type,
    float scale, float inverse_scale);
void RS_modelBundleUseFile(VegetationBundle *bundle);
// Changes the indices of a drawing command, which counted the vertices of the batch, to those of the bundle; returns the end of the command.
void *RS_modelBundleChangeByteIndices(void *vertices, VegetationBundle *bundle, ModelMeshBatch *batch); // for indices with 8 bits
void *RS_modelBundleChangeShortIndices(void *vertices, VegetationBundle *bundle, ModelMeshBatch *batch); // for 16 bits
// Adds something to an array: all of it, or with only_new only what it does not have yet. Returns how many there are then.
int RS_modelBundleAddItems(void **array, unsigned short count, unsigned short *capacity, const void *added, unsigned short added_count, unsigned int size, int only_new);
void RS_vertexUnpackPosition(Vec3 *result, const void *position, unsigned int type, float scale); // unpacks a position; type: FORMAT_...
void RS_vertexPackPosition(const Vec3 *position, void *result, unsigned int type, float scale); // packs it
void RS_modelBundleSetupDraw(VegetationBundle *bundle); // sets up the graphics chip for its models
// Sets up one of its materials. color: 0 = the usual one; fog_mask: from RS_layeredFogObjectMask, or 0.
// render_flags: are added to those of the material for this time. keeps_material: only the layout of the vertices is set, and the material that was set up before stays.
void RS_modelBundleSetupMaterial(VegetationBundle *bundle, int material, const Color *color, int render_flags, int keeps_material, int fog_mask);

void RS_vegetationSetNearTreeDistances(float hide_distance, float remember_distance); // see Vegetation::near_tree_hide_square; the AT-PT and the AT-ST give 10 and 16, or 0 for both
void RS_vegetationSetFades(); // works out the squares of the fade distances
void RS_vegetationLoadModels(LevelDataTable *table); // loads the models
void RS_vegetationMakeBundles();
void RS_vegetationFindTreeShaders();
void RS_vegetationInitDrawLists();
void RS_vegetationMakePictures(LevelDataTable *table, GAME *level);
void RS_vegetationInitSprites();
void RS_treeMeasure(float *trunk_radius, float *leaves_radius, float *height, unsigned int tree); // measures a kind of tree
void RS_vegetationMeasureTrees();
void RS_vegetationInitTreeCones();
void RS_vegetationInitTables(LevelDataTable *table, GAME *level);
void RS_vegetationSetPictureRim(int column, const Vec3 *view_direction, const Vec3 *light_directions, float angle);
void RS_vegetationFillRandomTables(LevelDataTable *table); // these two fill the tables of Vegetation
void RS_vegetationFillBlendTable();
void RS_vegetationInitFernManagers();
void RS_placedPlantsListModels(LevelDataTable *table);
void RS_placedPlantsAddAll();
int RS_placedPlantsCountFromLevel(unsigned short *counts, int width, int height, float cell_size, const Vec3 *corner);
bool RS_vegetationCanPlaceTree(const Vec3 *place);
int RS_placedPlantsCountRandom(unsigned short *counts, int width, int height, float cell_size, const Vec3 *corner, const LandscapeCellHeights *heights);
// These two put the plants down: those of the level data, and those at random places.
void RS_placedPlantsAddFromLevel(PlacedPlant *plants, const unsigned short *first_plants, int width, int height, float cell_size, const Vec3 *corner, float height_step,
    const LandscapeCellHeights *heights);
void RS_placedPlantsAddRandom(PlacedPlant *plants, const unsigned short *first_plants, int width, int height, float cell_size, const Vec3 *corner, float height_step,
    const LandscapeCellHeights *heights);
void RS_vegetationInitLookup(); // is called when the ground of a level was made
// The next edge on one side of the outline: the parts of the edge where it leaves the current column and row, and from one to the next.
void RS_vegetationNextEdge(int side, float *next_column, float *next_row, float *column_steps, float *row_steps, short *columns, short *previous_columns, short *row,
    short *directions, int *corners);
void RS_vegetationLoadStreamInfo();

// Whether a line hits a tree, and the same for all within a radius of it; for the search for hits (RS_collideAddTest).
int RS_rayHitsTrees(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
int RS_sweepHitsTrees(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);

// The parts of that search. start is from LandscapeData::corner here.
int RS_treeSearchFindFirst(const Vec3 *start, const Vec3 *direction, float length, float radius, int is_from_outside); // whether it hits one, for TreeSearch
void RS_treeSearchListCells(const Vec3 *start, const Vec3 *direction, float length, float radius); // makes the list of the squares
int RS_treeSearchNextCell(int *column, int *row); // the next square; returns 0 if there is none that is nearer than the hit

// How much of the ground at a place, 0 to 1, is made of materials with one of these flags (LANDSCAPE_MATERIAL_...) and this number in
// LandscapeMaterial::plants, which can be ANY_LANDSCAPE_PLANTS.
float RS_landscapeLookupGetShare(LandscapeLookup *lookup, float x, float z, int plants, int flags);

void RS_placedPlantsInit(LevelDataTable *table, GAME *level); // the vegetation of a level with VegetationSettings::uses_sprites
void RS_vegetationDataInit(LevelDataTable *table, GAME *level); // all others
void RS_vegetationAddHitHandler(); // wants to know when something hits the landscape
void RS_vegetationRemoveHitHandler(); // no longer
void RS_vegetationStreamInit(); // gets the file about the vegetation that is loaded while flying; RS_vegetationStreamFree forgets it
void RS_vegetationStreamFree();
void fn_7F360508(int unk_r3); // does nothing
void RS_vegetationInitMaterials(GAME *level);
VegetationOccluder *RS_vegetationOccluderCreate(); // makes Vegetation::occluder
void RS_vegetationOccluderFree(VegetationOccluder *occluder);
void fn_7F3645D0(); // does nothing
void RS_vegetationDataFree(); // releases the models and all memory

int RS_plantCellFind(VEGPosManager *manager, int x, int z); // finds the cell of a square; 0xffff: none has it
int RS_plantCellAddToTable(VEGPosManager *manager, int x, int z, u16 cell); // puts a square in the hash table; returns cell, or 0xffff if it is there already
int RS_plantCellRemoveFromTable(VEGPosManager *manager, int x, int z); // takes one out; returns its cell, or 0xffff
PlantCell *RS_plantCellTake(VEGPosManager *plants, u16 *reused); // gives a cell for new plants
// The plants of the squares within a distance of a place, a square at a time; those that are not there yet are made. corner: of the square,
// sphere: around its plants. The first one, then the next one until 0.
Plant *RS_plantCellFindFirstNear(VEGPosManager *manager, const Vec3 *place, float distance, Vec3 *corner, unsigned int *plant_count, Sphere *sphere);
Plant *RS_plantCellFindNextNear(VEGPosManager *manager, Vec3 *corner, unsigned int *plant_count, Sphere *sphere);

void RS_vegetationSetCellMatrix(); // works out Vegetation::world_to_cells

extern unsigned short falling_tree_damage; // the damage that a falling tree does to a player: "Vegetation/Falling damage" in the registry of the level

void RS_vegetationUpdateCellSize(int view, ViewCamera *camera);
void RS_vegetationProjectedLightBegin(); // these two: before and after it is drawn
void RS_vegetationProjectedLightEnd();
void RS_vegetationEndTrees(); // the light set for all other things again
// What RS_vegetationDrawTreeModels and RS_vegetationDrawTreeSprites remember about GXSetClipMode besides VegetationGeometryItem's bit for near trees: they have
// not changed it.
enum { CLIP_STATE_USUAL = 128 };

// The passes in which the trees are drawn as models.
enum {
    TREE_PASS_LEAVES_DEPTH = 0, // draws the leaves with VEGETATION_MATERIAL_LEAVES before the rest, for their depth
    TREE_PASS_TRUNKS = 1,
    TREE_PASS_LEAVES = 2,
    TREE_PASS_LEAVES_BACK = 3 // from behind: with the normals turned around
};
void RS_vegetationGetTreePasses(int *first, int *last, int is_solid, const VegetationBundle *bundle); // which passes it takes to draw the trees
void RS_vegetationSetViewCorners(ViewCamera *camera); // these four: which squares of the ground the current view sees
void RS_vegetationFindSpans();
void RS_vegetationListVisibleCells();
void RS_vegetationUpdateFadeDistances(ViewCamera *camera); // works out the squares of the fade distances for the current view
void RS_vegetationStartCellRuns(int *column, int *row); // the first square, where the camera is; then the ones to the right of it are looked at
int RS_vegetationNextCellRun(int *column, int *row); // the first square to the left of the camera, or of the next row; returns 0 after the last one
void RS_vegetationDrawFadingTrees(); // draws the trees that fade out
void RS_vegetationDrawFernLayer();
void RS_vegetationDrawCanopy();
// These draw what is in the lists of render_stream, is_solid: what is solid, else what shines through.
void RS_vegetationDrawFernModels(int is_solid); // ferns as models
void RS_vegetationDrawFernSprites(int is_solid); // as pictures
void RS_vegetationDrawTreeModels(int is_solid); // trees as models
void RS_vegetationDrawTreeSprites(int is_solid); // as pictures
void RS_vegetationDrawFernShadows(); // the shadows of the ferns, which are in fern_shadows
void RS_vegetationUpdateFernMargins(); // works out VegetationFern::view_margin

void RS_vegetationListTrees(ViewCamera *camera); // writes down which trees the current view sees
// These two write one down. place: its foot; matrix: from the model to the world; the first returns 0 if the tree can't be seen at all.
int RS_vegetationAddTreeModel(ViewCamera *camera, unsigned int kind, VegetationTree *tree, const Vec3 *place, float scale, Matrix34 matrix, float distance,
    unsigned char alpha, float near_distance);
void RS_vegetationAddTreeSprite(ViewCamera *camera, unsigned int kind, VegetationTree *tree, const Vec3 *place, Matrix34 matrix, float width_scale,
    unsigned char alpha);
void RS_treeGetFadeAlphas(unsigned char *alpha, unsigned char *picture_alpha, float distance); // how far a tree at this distance (squared) has changed into its picture
void RS_nearTreesAdd(const Vec3 *place); // remembers a tree that is near the current view
int RS_nearTreesHadTree(const Vec3 *place); // whether it was near in the last frame, too
void RS_nearTreesStartFrame(); // before the first view of a frame: what is remembered becomes that of the last frame
float RS_placedTreeGetHeight(unsigned int number); // how high a placed tree is

void RS_vegetationSetupTrees(int is_solid, int is_first, CacheStreams *streams, VegetationBundle *bundle, int pass, int shader); // before a pass draws trees as models
// These get the graphics chip ready: for ferns as models with one of the shaders, for pictures with one of the first four of Vegetation::materials (0 or 2 has to
// come first), for fern_shadows, for the canopy.
void RS_vegetationSetupFerns(int is_solid, CacheStreams *streams, VegetationBundle *bundle, int shader);
void RS_vegetationSetupSprites(int is_solid, CacheStreams *streams, SidePictures *pictures, int material);
int RS_vegetationSetupShadows(); // returns the texture map
void RS_vegetationSetupFernLayer(); // for the layer of ferns that covers the ground
void RS_vegetationSetupCanopy(const Vec3 *corner); // corner: of the landscape, at the height of the canopy
void RS_vegetationEndCanopy(); // after the canopy
void RS_vegetationSetTreeTextureMap(); // these two: VegetationSprite::texture_commands work for two texture maps; now these are the next free ones. For the trees
void RS_vegetationSetFernTextureMap(); // for the ferns
// Sets one of Vegetation::materials up. flags: Material::flags.
void RS_vegetationInitMaterial(unsigned int material, int kind, int flags, TextureObject *texture, unsigned char texture_count, unsigned char lowest_alpha);
void RS_vegetationDrawFernLayerStrips(); // the layer of ferns
void RS_vegetationDrawCanopyStrips(); // the canopy: a flat roof over the squares that the view sees
float RS_vegetationGetFernDistanceFactor(ViewCamera *camera); // how much further away the ferns are drawn when the camera is high above the ground, as a factor
extern Color vegetation_color; // white: what all plants are drawn with
extern int canopy_light; // the light of the graphics chip that shines through the canopy
// For RS_vegetationGetFernDistanceFactor: the largest factor, and the heights where it starts to grow and has grown to that
extern float fern_high_camera_factor;
extern float fern_low_camera_height;
extern float fern_high_camera_height;

// For something round in the ferns, on a level with uses_sprites; RS_worldHitsUpdateFernLeaves uses it. The first one looks whether a ball touches this fern, the second
// one gives places that are in both, and the third one finds the fern and calls these two. Nothing uses the parameters with unk_ in their names.
int RS_fernTouchesBall(Vec3 *centers, float *radii, const Vec3 *place, float radius, int is_on_ground, const VegetationFern *fern, const Vec3 *fern_center,
    float scale); // returns 2 if it touches it, else 0
void RS_fernFindPlaces(FernPlaces *result, const Vec3 *place, float radius, unsigned int count, int unk_r6, int unk_r7, const Vec3 *centers, const float *radii);
int RS_vegetationFindTouchedFern(const Vec3 *place, float radius, unsigned int place_count, int unk_r5, FernPlaces *result);
int RS_vegetationOnHit(const Message *message); // something hits the landscape: it may be a tree

void RS_vegetationSetViewportVisible(unsigned char view, int is_visible); // counts how often the vegetation was hidden in a view, like RS_tilesSetViewportVisible for the tiles

void RS_vegetationSetDrawnViews(int views); // says which views are drawn, one bit for each

}

#endif

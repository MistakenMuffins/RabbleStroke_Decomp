#ifndef TILE_MAP_H
#define TILE_MAP_H

// The ground of the levels that are put together from square tiles with buildings ("tmap" and "bmap" in their files).

#include "models/model.h"
#include "shading/shadow.h"
#include "tiles/tile_settings.h"
#include "graphics/view.h"

enum {
    NO_TILE = 31, // in the lowest five bits of TileMap::cells: nothing is there
    TILE_KIND_MASK = 31,
    TILE_LIGHTS_OFF = 32, // the lights in its buildings and on it are out
    TILE_DIRECTION_SHIFT = 6, // above this: its direction
    MAX_TILE_BUILDINGS = 8,
    MAX_TILE_DETAILS = 2,
    MAX_TILE_SHADOWS = 64,
    TILE_DIRECTIONS = 4, // a tile can be turned by 0, 90, 180 and 270 degrees
    TILE_VIEW_CORNERS = 5, // what a view sees of the ground: the camera and four corners far away
    TILE_VIEW_PLANES = 5 // the sides of that
};

// For RS_tileCreateModel: what a model is of. The names of the models start with b and t.
enum { TILE_MODEL_GROUND = 0, TILE_MODEL_BUILDING = 1 };

// A kind of tile. The same one can be in many places of the map.
struct Tile {
    float bottom; // the lowest and the highest place of the ground
    float top;
    float lowest; // the same with its buildings
    float highest;
    float volume; // of the box around the ground
    Sphere sphere; // around the ground
    int far_detail_is_quad; // the simple model is only a flat square, and all of those are drawn together
    short first_quad; // the ones to be drawn in this frame, -1: none
    short last_quad;
    short quad_count;
    unsigned char unk_2e[0x30 - 0x2e];
    int detail_count;
    int first_locator; // in TileInfo::locators
    MiniInstance *models[MAX_TILE_DETAILS];
    MiniInstanceKinds kinds[MAX_TILE_DETAILS];
};

// A kind of building.
struct TileBuilding {
    int is_used; // whether any tile has it
    unsigned char fade_set; // which one of TileInfo::building_fades it uses
    short detail_count;
    float bottom;
    float top;
    Vec3 center; // of the box around it
    Vec3 half_size;
    float volume;
    Sphere sphere;
    MiniInstance *models[MAX_BUILDING_DETAILS];
    MiniInstanceKinds kinds[MAX_BUILDING_DETAILS];
};

// Where a building stands on its tile.
struct TileLocator {
    union {
        Vec3 position;
        unsigned char position_bytes[12]; // the game takes one of them as a random number
    };
    int direction; // to which side it is turned, 0 to 3
};

// Which buildings a kind of tile has: an entry of the file "bmap".
struct TileBuildings {
    int count;
    int buildings[MAX_TILE_BUILDINGS]; // which kinds of buildings
};

// A map of tiles in the file "tmap".
struct TileMap {
    Vec3 corner; // where it starts
    Vec3 side; // the direction of its rows
    Vec3 forward; // and that of its columns
    Vec3 scale; // how large a tile is
    int width; // in tiles
    int height;
    unsigned char *cells; // row after row: the kind of tile, TILE_LIGHTS_OFF and its direction. In the file it is an offset
    Matrix34 world_to_map; // x and z become a column and a row
    MatrixValue rotations[TILE_DIRECTIONS]; // of the tiles with each direction
    float lowest;
    float highest;
    // The box around the whole map, in tiles, for the search along a line (RS_tileMapClipLine): its middle, and how far it goes from there to its sides. x and z
    // are a tiny bit smaller than the map, y is at least 1.
    Vec3 middle;
    Vec3 half_size;
    unsigned char unk_14c[0x154 - 0x14c];
};

struct TileMapFile {
    unsigned short unk_0;
    unsigned short map_count;
    unsigned short unk_4;
    unsigned short tile_count;
    TileMap maps[1]; // map_count of them
};

// A tile that is drawn as a flat square in this frame.
struct TileQuad {
    short next; // of the same kind of tile
    short column;
    short row;
    unsigned short direction;
};

// The shadow of an object on the tiles.
struct TileShadow {
    short left; // the tiles that it may fall on
    short top;
    short right;
    short bottom;
    ModelShade *shade;
    Sphere sphere; // around the object
};

// In shape of HitShape.
enum {
    HIT_SHAPE_NONE = 0, // for RS_roamAvoidObstaclesWithBall a box along the axes of the level
    HIT_SHAPE_BOX = 1,
    HIT_SHAPE_SPHERE = 2,
    HIT_SHAPE_POLYGON = 3 // a triangle of the force field of an OBJShieldCore (RS_rayHitsShieldCores)
};

enum { MAX_HIT_CORNERS = 32 };

// The thing that a search along a line has hit last, as a simple shape in the level.
struct HitShape {
    int shape; // see HIT_SHAPE_...
    union {
        Transform box; // velocity goes from its middle to a corner
        struct {
            Vec3 axes[3]; // of a box, as in a Transform
            Vec3 center; // of the box
            Vec3 half_size; // of the box
        };
    };
    union {
        Sphere sphere;
        struct {
            unsigned char corner_count;
            Vec3 corners[MAX_HIT_CORNERS];
        };
    };
};

// Tests that other code adds to the search, such as those of the landscape.
typedef int (*RayLineTest)(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
typedef int (*RayRadiusTest)(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);

// What the search along a line has at hand for its hits.
struct HitSource {
    int landscape_handle; // or -1: goes to GroundHit::object_handle for the ground, tiles, trees and rooms
    HitShape object_shape; // the sphere or the box around the object that the search has looked at last (RS_sweepHitsObjectVolume)
};

// The squares of the distances between which a building's detail changes.
struct TileFade {
    float start;
    float end;
    float scale; // 511.99 / (end - start)
};

struct TileInfo {
    short tile_count; // how many kinds of tiles there are
    short building_count;
    Tile *tiles;
    TileBuilding *buildings;
    TileLocator *locators; // of all kinds of tiles, one after another
    TileBuildings *building_map; // for each kind of tile
    unsigned short map_count;
    TileMap *maps;
    TileFade building_fades[2][MAX_BUILDING_DETAILS]; // the second one for those in TileSettings::far_buildings
    int quad_count; // in this frame
    TileQuad *quads;
    Vec3 *quad_normal_buffers; // three buffers that are used in turn: the graphics chip still reads the last one
    Vec3 *quad_normals; // the one of this frame
    signed char (*quad_corners)[2]; // the corners of a texture: four in a row from any direction on
    int shadow_count;
    TileShadow *shadows;
    int light_mask_width; // how many words of light_mask belong to a row
    unsigned int *light_mask; // a bit for each tile: whether a light shines on it
    float emboss_scale; // of the view that is drawn now
    unsigned char view_count;
    unsigned char drawn_views; // these three have a bit for each view
    unsigned char active_views; // the ones that the lights and shadows are worked out for
    unsigned char visible_views;
    unsigned char disable_counts[2]; // for each view: how often it was hidden
    unsigned short placed_building_count; // on the whole map
    unsigned short extra_size; // of a ModelExtra
    unsigned char *extras; // a ModelExtra for each building on the map
    unsigned short *first_buildings; // for each tile of the map: how many buildings come before its own
    TileSettings *settings;
};

// The columns of a row of the map that a view sees.
struct TileSpan {
    short first;
    short last;

    void RS_setEmpty()
    {
        first = 1;
        last = 0;
    }

    void RS_set(short new_first, short new_last)
    {
        first = new_first;
        last = new_last;
    }

    // Leaves out what is not in limits.
    void RS_limit(const TileSpan &limits)
    {
        first = MAX(first, limits.first);
        last = MIN(last, limits.last);
    }
};

// What a view sees of a map.
struct TileView {
    Vec3 corners[TILE_VIEW_CORNERS]; // the camera and the corners of what it sees, in tiles
    Vec3 outline[9]; // the outline of those from above, all the way round
    int eye_column;
    int eye_row;
    int outline_start[2]; // where in outline its two sides start ...
    int outline_end[2]; // ... and end
    int eye_span; // these three count in spans: the row that the camera is in, and the first and the last one
    int first_span;
    int last_span;
    int max_spans;
    TileSpan *spans; // for each row that the view sees
    // Where RS_tileCellNext is on its way through them, from the camera outwards
    int current_span;
    int final_span; // the one behind the last one in this direction
    int row_step; // 1 or -1
    int column_step; // the same
    int last_column; // the one behind the last one of the row
    Vec3 step; // to the next tile of the row, in the axes of the camera. UNUSED: nothing reads it
    Vec3 eye; // the place of the map right below or above the camera, in the axes of the camera
    MatrixValue tile_matrices[TILE_DIRECTIONS]; // from a tile with each direction to the camera; the position is set before each use
    Matrix34 map_to_view; // from a column and a row to the middle of that tile, in the axes of the camera
    // The sides of what the view sees, as planes: how high each one is above a tile. The first ones are below the view, the last ones above it.
    int floor_count;
    int ceiling_count;
    float plane_offsets[TILE_VIEW_PLANES]; // at the camera's tile
    float plane_heights[TILE_VIEW_PLANES]; // at the current one
    float plane_column_steps[TILE_VIEW_PLANES]; // how much higher from one tile to the next
    float plane_row_steps[TILE_VIEW_PLANES];
    unsigned int word_count; // of the next two, which have a bit for each building on the map
    unsigned int *hidden_buildings; // buildings that are in view, but whose model isn't drawn
    unsigned int *ever_hidden_buildings; // the same, but never cleared
};

// Where the lights of the buildings flicker and then go out.
struct TileBlackout {
    TileMap *map; // 0: free
    Vec3 center;
    float radius;
    float time; // since it started; after 5 they stay out
    int is_on; // whether they are on at the moment
};

enum { MAX_TILE_BLACKOUTS = 8 };

// A tile that a search has found near its line: RS_sweepHitsTileMap looks at them one after another, the nearest one first.
struct TileHit {
    float fraction; // how far along the line it starts
    int column;
    int row;
};

enum { MAX_TILE_HITS = 64 };

// What the searches along a line in the maps need for a moment.
struct TileSearch {
    int tile_count;
    TileHit tiles[MAX_TILE_HITS];
    MatrixValue *hit_rotation; // turns the normal of what was hit from its tile or building to the world
};

struct GAME;

extern "C" {

extern TileSearch tile_search;

extern TileBlackout tile_blackouts[MAX_TILE_BLACKOUTS];

extern HitShape last_hit_shape;
extern HitSource hit_source;
void RS_collideSetLandscapeObject(int handle); // sets its landscape_handle: the handle of the object of the world
extern TileInfo *current_tiles; // 0 if the level has none
extern TileView *tile_views; // for each view all maps, one after another

// Looks for the first thing on a line, and returns whether there is one. types: a list of the types of objects that count. hidden_handles: a list of objects that
// do not count, may be 0.
int RS_collideLine(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit, const int *types, int type_count, const int *hidden_handles, int hidden_count);
// The same for a ball with this radius that moves along the line: whether it flies into something. flags: what it looks at, RAY_...
int RS_collideSweep(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit, const int *types, int type_count,
    const int *hidden_handles, int hidden_count);
int RS_hitIsPlacedTree(const GroundHit *hit, int *result); // whether it is a tree of the landscape; result: whether it has one of the flags
                                                           // PLACED_TREE_OUTCOME
void RS_vegetationDrawTreeObject(int mode, int number, Matrix34 matrix, unsigned int alpha); // draws one of these kinds
// Finds the first thing on a line, or within a radius of it. types and hidden_handles: as for RS_collideRay.
int RS_collideSweepRef(const Vec3 &start, const Vec3 &direction, float length, float radius, int flags, GroundHit *hit, const int *types,
    int type_count, const int *hidden_handles, int hidden_count);
int RS_rayHitsLandscape(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit); // whether a line hits the ground of the landscape (RAY_LANDSCAPE) or its water (RAY_WATER)
int RS_sweepHitsTiles(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);
// These three look whether a line runs through a box, and set how much of it is in there, or where it comes in. direction * length: from start to its end.
int RS_tileMapClipLine(Vec3 *start, Vec3 *line, TileMap *map); // the box of a map; cuts off what is outside
int RS_tileMapClipSweep(Vec3 *start, Vec3 *line, float radius, TileMap *map); // the same for something with a radius
int RS_rayHitsAlignedBox(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *center, const Vec3 *half_size);
int RS_sweepHitsBuildingBox(const TileBuilding *building, const Vec3 *start, const Vec3 *direction, float length, float radius); // the one of a building
// Go through the tiles of a map along a line. start and line: in tiles; the two behind them: in the size of the world, with the whole direction.
int RS_rayHitsTileMap(GroundHit *hit, const Vec3 *start, const Vec3 *line, const Vec3 *full_start, const Vec3 *full_direction, float length, int flags,
    TileMap *map);
int RS_sweepHitsTileMap(GroundHit *hit, const Vec3 *start, const Vec3 *line, const Vec3 *full_start, const Vec3 *full_direction, float length, float radius,
    int flags, TileMap *map);
// Look whether a line hits a tile or one of its buildings. The first one only looks at what is between these two heights.
int RS_rayHitsTile(GroundHit *hit, const Tile *tile, int kind, unsigned int direction, int column, int row, float low, float high,
    const Vec3 *full_start, const Vec3 *full_direction, float length, int flags, TileMap *map);
int RS_sweepHitsTile(GroundHit *hit, const Tile *tile, int kind, unsigned int direction, int column, int row, const Vec3 *full_start, const Vec3 *full_direction,
    float length, float radius, int flags, TileMap *map);
extern int tiles_are_queued; // whether there are tiles in the queue of mini instances that still have to be drawn
float RS_tilesGetEmbossScale(ViewCamera *camera);
int RS_groundRaycast(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit); // returns whether there is a hit

void RS_tileBlackoutsClear(); // no lights flicker any more
void RS_tileInfoFree(); // frees the ground
void RS_tilesLoadBuildingMap(); // loads "bmap" and makes the list of buildings
void RS_tilesLoadLocators(); // finds where the buildings stand on their tiles
void RS_tilesLoadBuildingModels(); // loads the buildings' models
int RS_tileDirectionFromMatrix(const MatrixValue &matrix); // to which side a matrix is turned, 0 to 3
void RS_tilesSetHeights(); // works out how high the tiles and the maps are
void RS_tileMapsSetMatrices(); // works out the matrices of the maps
void RS_tileBuildingsInitImpostors(); // makes the ModelExtras of all buildings on the map
void RS_tilesInitDrawing(GAME *level); // allocates what is needed for drawing
void RS_tileBuildingsSetFades(TileSettings *settings); // works out building_fades
void RS_tileInfoLoad(GAME *level); // loads all of it
void RS_tilesLoadMap(); // loads "tmap"
void RS_tilesLoadModels(); // loads the tiles' models
MiniInstance *RS_tileCreateModel(int is_building, int number, int detail); // loads the model of a tile or a building
void RS_tileModelGetHeights(MiniInstance *model, float *bottom, float *top, float *volume); // of the box around a model
void RS_tileModelGetBox(MiniInstance *model, Vec3 *center, Vec3 *half_size); // the same box
void RS_tilesAddModelKinds(); // tells the queue of mini instances about all models
int RS_tilesCountBuildings(); // how many buildings are on the whole map
int RS_tilesGetLightMaskSize(); // sets light_mask_width and returns the size of light_mask in bytes
void RS_tilesAddLight(const Vec3 *center, float radius); // a light: notes the tiles that it shines on
void RS_tilesUpdateViews(int views); // starts a frame: works out what each of these views sees
void RS_tileViewFindSpans(TileView *view, TileMap *map); // works out which columns of each row a view sees
// The next edge on one side of the outline of what a view sees: the parts of the edge where it leaves the current column and row, and from one to the next.
void RS_tileViewNextEdge(TileView *view, int side, float *next_column, float *next_row, float *column_steps, float *row_steps, short *columns,
    short *previous_columns, short *row, short *directions, int *corners);
void RS_tileMapDraw(TileView *view, TileMap *map); // draws the tiles of a map
// Draws the buildings of a tile. number: which place of the map it is. place: in the axes of the camera; way: from TileView::eye to it.
// normal_scale: how strong the relief is, 0 to 1.
void RS_tileDrawBuildings(int kind, int number, int direction, bool is_lit, Matrix34 matrix, const Vec3 *place, const Vec3 *way, float lowest, float highest,
    int second, bool lights_off, TileView *view, float normal_scale);
// Draws the simple model of a tile that is far away, or notes it for RS_tilesDrawQuads. distance: from the camera, squared.
void RS_tileDrawFar(int column, int row, Tile *tile, int direction, const Sphere *sphere, Matrix34 matrix, const Vec3 *light, const Vec3 *normal,
    const Vec3 *way, int second, bool lights_off, TileView *view, float distance);
void RS_tilesDrawQuads(Matrix34 rotation, TileMap *map); // draws the tiles that are flat squares
void RS_tileMapBeginDraw(Vec3 *light, MatrixValue *rotation, Vec3 *normal, float *emboss_off, float *fade_start, float *fade_scale, float *building_end,
    TileView *view, TileMap *map); // prepares the drawing of a map
void fn_7F35FBE0(TileView *view); // does nothing that can be seen
// Go to a tile; lowest and highest get between which heights something on it is in view, place where it is in the axes of the camera. column_step: 1 or -1.
void RS_tileCellSet(float *lowest, float *highest, Vec3 *place, int column, int row, int column_step, TileView *view);
void RS_tileCellFirst(int *column, int *row, float *lowest, float *highest, Vec3 *place, TileView *view); // to the first one that the view sees
void RS_tileCellNextInRow(float *lowest, float *highest, TileView *view); // to the next one of the row
int RS_tileCellNext(int *column, int *row, float *lowest, float *highest, Vec3 *place, TileView *view); // to the next one that the view sees; 0: that was the last
void RS_tilesLoad(GAME *level); // loads the ground, if the level has a file "tmap"
void RS_tilesFree();
void RS_tilesUpdate(float seconds);
void RS_tilesDraw();
void RS_tilesDrawFadedAndShadows(); // draws the rest of it: what fades, and the shadows
void RS_tilesSetViewportVisible(unsigned char view, int is_visible); // counts how often the ground was hidden in a view, like RS_landscapeSetViewportVisible
void RS_tilesSetDrawnViews(int views); // the views that are drawn now, a bit for each
void RS_tileViewSetCorners(TileView *view, TileMap *map, const Vec3 *corners); // starts the search for the tiles that a view sees; corners: ViewCamera::corners
void RS_tileMapGetDrawLimits(TileSpan *columns, int *first_row, int *last_row, const Vec3 *eye, const TileMap *map); // the part of the map that is drawn at most
void RS_tilesAddShadow(const Vec3 *center, float radius, ModelShade *shade); // a shadow: notes the tiles that it may fall on
void RS_tilesDrawShadows(TileView *view, TileMap *map); // draws the shadows
void RS_tileBlackoutsUpdate(TileMap *map, float seconds); // lets the lights flicker
void RS_tilesSwitchLights(TileMap *map, const Vec3 *center, int is_on, float radius); // turns the lights of the tiles in a square on or off
int RS_tileViewSeesTile(int column, int row, const TileView *view); // whether a view sees a tile

}

// How high the ground of the landscape is at a place, and the water, which is as high as the ground where there is none. Both normals may be 0. Returns 0 if
// the level has no landscape: then none of them is set.
extern "C" int RS_landscapeGetHeights(float x, float z, float *ground_height, float *water_height, Vec3 *ground_normal, Vec3 *water_normal);
extern "C" float RS_pebblesGetHeight(const Vec3 *place); // how high the pebbles lie on the ground there
// The height of the ground at a place, with the objects that count as ground. hit: gets where that is, may be 0. Returns whether there is any.
extern "C" int RS_groundFindHeight(const Vec3 *place, float *height, GroundHit *hit, int ignores_water);
extern "C" float RS_groundFindHeightNear(const Vec3 *place, GroundHit *hit, int ignores_water); // the height of the ground; that of the place itself if there is none
// The same, but it starts a little above the place, and finds nothing in levels without ground (PLAYERS_WITHOUT_GROUND).
extern "C" int RS_playerFindGroundHeight(const Vec3 *place, float *height, GroundHit *hit, int ignores_water);

#endif

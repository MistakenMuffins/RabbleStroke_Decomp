#include "levels/level.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "stdlib.h"
#include "system/memory_heap.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

#define FADE_STEPS 511.99f // the whole numbers from start to end: 0 to 511
#define FAR_FACTOR 3.5f // for the squares of the distances
#define QUAD_CORNERS_SIZE 16 // of TileInfo::quad_corners, rounded up to whole words

// Frees the ground: hides it in all views, then frees the models of the buildings and tiles and the memory.
void RS_tileInfoFree()
{
    for (unsigned int view = 0; view < current_tiles->view_count; view++)
        if (!current_tiles->disable_counts[view])
            RS_tilesSetViewportVisible(view, 0);

    int i;
    int j;

    for (i = current_tiles->building_count - 1; i >= 0; i--) {
        if (current_tiles->buildings[i].is_used)
            for (j = current_tiles->buildings[i].detail_count - 1; j >= 0; j--)
                RS_modelInstanceRemove((int)current_tiles->buildings[i].models[j]);
    }
    for (i = current_tiles->tile_count - 1; i >= 0; i--) {
        for (j = current_tiles->tiles[i].detail_count - 1; j >= 0; j--)
            RS_modelInstanceRemove((int)current_tiles->tiles[i].models[j]);
    }
    RS_memFree(tile_views);
    RS_memFree(current_tiles->locators);
    RS_memFree(current_tiles->buildings);
    RS_memFree(current_tiles->tiles);
    RS_memFree(current_tiles);
    current_tiles = 0;
}

// Loads "bmap", which says which buildings each kind of tile has, and marks the buildings that are used.
void RS_tilesLoadBuildingMap()
{
    int i;
    int j;

    current_tiles->building_map = (TileBuildings *)RS_packagesFindFile("bmap", 0);
    for (i = 0, current_tiles->building_count = 0; i < current_tiles->tile_count; i++) {
        for (j = 0; j < current_tiles->building_map[i].count; j++)
            if (current_tiles->building_map[i].buildings[j] >= current_tiles->building_count)
                current_tiles->building_count = current_tiles->building_map[i].buildings[j] + 1;
    }
    current_tiles->buildings = (TileBuilding *)RS_memAlloc(current_tiles->building_count * sizeof(TileBuilding), MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    for (i = 0; i < current_tiles->tile_count; i++) {
        for (j = 0; j < current_tiles->building_map[i].count; j++)
            current_tiles->buildings[current_tiles->building_map[i].buildings[j]].is_used = 1;
    }
}

// Finds out where the buildings stand on their tiles: a file for each kind of tile ("t003_0_lm") has a matrix for each building on it.
void RS_tilesLoadLocators()
{
    int count = 0;
    int i;

    for (i = 0; i < current_tiles->tile_count; i++)
        count += current_tiles->building_map[i].count;
    current_tiles->locators = (TileLocator *)RS_memAlloc(count * sizeof(TileLocator), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);

    int first = 0;

    for (i = 0; i < current_tiles->tile_count; i++) {
        Tile *tile = &current_tiles->tiles[i];

        if (current_tiles->building_map[i].count) {
            char name[64];

            sprintf(name, "t%03ld_0_lm", i);

            MatrixValue *matrices = (MatrixValue *)RS_packagesFindFile(name, 0);

            for (int j = 0; j < current_tiles->building_map[i].count; j++) {
                RS_mtxGetPosition(&current_tiles->locators[first + j].position, matrices[j].matrix);
                current_tiles->locators[first + j].direction = RS_tileDirectionFromMatrix(matrices[j]);
            }
        }
        tile->first_locator = first;
        first += current_tiles->building_map[i].count;
    }
}

// How many models a building can have: five, unless the settings give a number.
// BUG: there is only room for MAX_BUILDING_DETAILS (4). The fifth would be written over kinds[0], but only if there is a file for it.
static inline int RS_mostDetails(int given)
{
    if (given == 0)
        return 5;
    else if (given > 0)
        return given;
    return given;
}

// UNUSED: its result is not used.
static inline bool RS_isBadDetail(int a, int b, int c)
{
    if (a < 0)
        return true;
    if (b < 0)
        return true;
    if (c < 0)
        return false;
    return false;
}

// Loads the models of all buildings that a tile has: "b012_0" for close by, and simpler ones for further away as long as there are more
// ("b012_1_su" is a part of the next one). TileSettings::building_details limits how many. The boxes come from the best one.
void RS_tilesLoadBuildingModels()
{
    int max_details = RS_mostDetails(current_tiles->settings->building_details);

    for (int i = 0; i < current_tiles->building_count; i++) {
        TileBuilding *building = &current_tiles->buildings[i];

        if (building->is_used) {
            char name[64];
            int detail;

            for (detail = 0; detail < max_details; detail++) {
                building->models[detail] = RS_tileCreateModel(TILE_MODEL_BUILDING, i, detail);
                sprintf(name, "b%03ld_%1ld_su", i, detail + 1);

                int next = (int)RS_packagesFindFile(name, 0); // is there a file for the next one?

                if (next == 0) {
                    building->detail_count = detail + 1;
                    break;
                }
                next = RS_isBadDetail((i & 1) * 4, (i + detail) & 1, (detail & 1) + 1);
            }
            if (detail >= max_details)
                building->detail_count = max_details;

            RS_tileModelGetHeights(building->models[0], &building->bottom, &building->top, &building->volume);
            RS_tileModelGetBox(building->models[0], &building->center, &building->half_size);
            RS_modelInstanceGetLocalSphere((int)building->models[0], &building->sphere);
        }
    }
}

// Finds out to which side a matrix is turned: 0 to 3 for 0, 90, 180 or 270 degrees around the y axis, or 4 if it is none of them.
int RS_tileDirectionFromMatrix(const MatrixValue &matrix)
{
    Vec3 x;
    Vec3 z;
    MatrixValue rotation;

    RS_mtxIdentity(rotation.matrix);

    int direction = 0;

    do {
        float largest = 0.0f; // how far the two are apart

        for (int row = 0; row < 3; row++) {
            for (int column = 0; column < 3; column++) {
                largest = MAX(largest, RS_abs(rotation.matrix[row][column] - matrix.matrix[row][column]));
            }
        }
        if (largest < 0.0001f)
            break;
        direction++;
        RS_mtxGetColumn(&x, 0, rotation.matrix);
        RS_mtxGetColumn(&z, 2, rotation.matrix);
        z.RS_setNegative(z);
        RS_setColumn(rotation, 0, z);
        RS_setColumn(rotation, 2, x);
    } while (direction < TILE_DIRECTIONS);
    return direction;
}

// Works out how low and how high each kind of tile goes together with its buildings, and then the same for all of the maps.
void RS_tilesSetHeights()
{
    int i; // for the tiles in both parts

    for (i = 0; i < current_tiles->tile_count; i++) {
        float lowest = current_tiles->tiles[i].bottom;
        float highest = current_tiles->tiles[i].top;

        for (int j = 0; j < current_tiles->building_map[i].count; j++) {
            int number = current_tiles->building_map[i].buildings[j];
            float height = current_tiles->locators[current_tiles->tiles[i].first_locator + j].position.u.values[1];

            lowest = MIN(lowest, current_tiles->buildings[number].bottom + height);
            highest = MAX(highest, current_tiles->buildings[number].top + height);
        }
        current_tiles->tiles[i].lowest = lowest;
        current_tiles->tiles[i].highest = highest;
    }
    for (int map_number = 0; map_number < current_tiles->map_count; map_number++) {
        TileMap *map = &current_tiles->maps[map_number];
        float lowest = current_tiles->tiles[0].lowest;
        float highest = current_tiles->tiles[0].highest;

        for (i = 1; i < current_tiles->tile_count; i++) {
            lowest = MIN(lowest, current_tiles->tiles[i].lowest);
            highest = MAX(highest, current_tiles->tiles[i].highest);
        }
        map->lowest = lowest;
        map->highest = highest;
    }
}

// Works out the matrices of the maps, one from the world to the map and one for each direction that a tile can have, and the size of their box.
void RS_tileMapsSetMatrices()
{
    for (int i = 0; i < current_tiles->map_count; i++) {
        TileMap *map = &current_tiles->maps[i];
        MatrixValue matrix;
        Matrix34 translation;
        Vec3 up;
        Vec3 x;
        Vec3 z;

        RS_vec3Cross(&up, &map->forward, &map->side);
        RS_mtxFromRows(matrix.matrix, &map->side, &up, &map->forward);
        RS_mtxScaleAxes(matrix.matrix, 1.0f / map->scale.u.values[0], 1.0f / map->scale.u.values[1], 1.0f / map->scale.u.values[2]);
        RS_mtxFromTranslation(translation, -map->corner.u.values[0], -map->corner.u.values[1], -map->corner.u.values[2]);
        PSMTXConcat(map->world_to_map, matrix.matrix, translation);
        RS_mtxFromColumns(matrix.matrix, &map->side, &up, &map->forward, &map->corner);
        // the axes of the next direction: turned by 90 degrees around y
        for (int direction = 0; direction < TILE_DIRECTIONS; direction++) {
            map->rotations[direction] = matrix;
            RS_mtxGetColumn(&x, 0, matrix.matrix);
            RS_mtxGetColumn(&z, 2, matrix.matrix);
            z.RS_setNegative(z);
            RS_setColumn(matrix, 0, z);
            RS_setColumn(matrix, 2, x);
        }

        map->middle.u.values[0] = map->width * 0.5f;
        map->middle.u.values[1] = (map->lowest + map->highest) * 0.5f;
        map->middle.u.values[2] = map->height * 0.5f;
        map->half_size.u.values[0] = map->middle.u.values[0] - map->width * 1.25e-6f;

        float half_height = (map->highest - map->lowest) * 0.5f;

        map->half_size.u.values[1] = MAX(half_height, 1.0f);
        map->half_size.u.values[2] = map->middle.u.values[2] - map->height * 1.25e-6f;
    }
}

// Makes a ModelExtra for each building on the map, tile by tile, and notes for each tile how many buildings come before its own.
void RS_tileBuildingsInitImpostors()
{
    TileMap *map = current_tiles->maps;
    int extra_size = current_tiles->extra_size;
    unsigned char *extra = current_tiles->extras;
    unsigned short *first_building = current_tiles->first_buildings;
    unsigned short count = 0;

    for (int row = 0; row < map->height; row++) {
        for (int column = 0; column < map->width; column++) {
            int tile = map->cells[column + row * map->width] & TILE_KIND_MASK;

            *first_building++ = count;
            if (tile != NO_TILE) {
                for (unsigned short i = 0; i < current_tiles->building_map[tile].count; i++) {
                    unsigned short number = current_tiles->building_map[tile].buildings[i];
                    TileBuilding *building = &current_tiles->buildings[number];

                    RS_impostorInitMini((ModelExtra *)extra, building->models[building->detail_count - 1], "TileBuilding");
                    extra += extra_size;
                }
                count += current_tiles->building_map[tile].count;
            }
        }
    }
    *first_building = count;
}

// Allocates one block of memory with everything that is needed to draw the maps: what each view sees, the flat tiles, the shadows, the lights, and a
// ModelExtra for each building.
void RS_tilesInitDrawing(GAME *level)
{
    signed char quad_corners[7][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}, {0, 1}, {1, 1}, {1, 0}};

    current_tiles->settings = &level->tiles;
    current_tiles->view_count = RS_viewGetCount();

    int map_count = current_tiles->map_count;
    unsigned int view_count = current_tiles->view_count * map_count;
    float smallest_tile = 1e37f;

    for (int i = 0; i < map_count; i++) {
        TileMap *map = &current_tiles->maps[i];

        smallest_tile = MIN(smallest_tile, MIN(map->scale.u.values[0], map->scale.u.values[2]));
    }

    int span_count = RS_viewCountSteps(smallest_tile, level->far_distance);
    TileMap *map = current_tiles->maps;

    current_tiles->placed_building_count = RS_tilesCountBuildings();

    int quads_size = current_tiles->settings->max_quad_tiles * sizeof(TileQuad);
    int normals_size = current_tiles->settings->max_quad_tiles * 3 * sizeof(Vec3);
    int light_mask_size = RS_tilesGetLightMaskSize();
    int extras_size = current_tiles->placed_building_count * RS_impostorGetSize();
    int spans_size = span_count * sizeof(TileSpan);
    int cells_size = (map->width * map->height + 1) * sizeof(unsigned short);
    unsigned int mask_size = (current_tiles->placed_building_count + 31) / 32 * sizeof(unsigned int);
    int view_size = sizeof(TileView) + spans_size;

    view_size += 2 * mask_size;

    int size = view_count * view_size;

    size += quads_size;
    size += normals_size;
    size += QUAD_CORNERS_SIZE + MAX_TILE_SHADOWS * sizeof(TileShadow);
    size += light_mask_size;
    size += extras_size;
    size += cells_size;

    unsigned char *memory = (unsigned char *)RS_memAlloc(size, MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);

    tile_views = (TileView *)memory;
    memory += view_count * sizeof(TileView);
    for (unsigned int j = 0; j < view_count; j++) {
        TileView *view = &tile_views[j];

        view->spans = (TileSpan *)memory;
        memory += spans_size;
        view->max_spans = span_count;
        view->hidden_buildings = (unsigned int *)memory;
        memory += mask_size;
        view->word_count = mask_size / sizeof(unsigned int);
        view->ever_hidden_buildings = (unsigned int *)memory;
        memory += mask_size;
    }
    current_tiles->quads = (TileQuad *)memory;
    memory += quads_size;
    current_tiles->quad_normals = current_tiles->quad_normal_buffers = (Vec3 *)memory;
    memory += normals_size;
    RS_memCopy(memory, quad_corners, sizeof(quad_corners));
    current_tiles->quad_corners = (signed char (*)[2])memory;
    memory += QUAD_CORNERS_SIZE;
    current_tiles->shadows = (TileShadow *)memory;
    memory += MAX_TILE_SHADOWS * sizeof(TileShadow);
    current_tiles->light_mask = (unsigned int *)memory;
    memory += light_mask_size;
    current_tiles->extras = memory;
    current_tiles->extra_size = RS_impostorGetSize();
    memory += extras_size;
    current_tiles->first_buildings = (unsigned short *)memory;
    RS_tileBuildingsSetFades(current_tiles->settings);
}

// Works out at which distances the detail of the buildings changes: those in the settings, and 3.5 times the square of them for the few buildings
// that keep their detail for longer.
void RS_tileBuildingsSetFades(TileSettings *settings)
{
    unsigned int i;

    for (i = 0; i < settings->far_building_count; i++)
        current_tiles->buildings[settings->far_buildings[i]].fade_set = 1;
    for (int detail = 0; detail < MAX_BUILDING_DETAILS; detail++) {
        TileFade *fade = &current_tiles->building_fades[0][detail];
        TileFade *far_fade = &current_tiles->building_fades[1][detail];
        float start = settings->building_fades[detail].start * settings->building_fades[detail].start;
        float end = settings->building_fades[detail].end * settings->building_fades[detail].end;

        fade->start = start;
        fade->end = end;
        fade->scale = FADE_STEPS / (end - start);

        float far_start = start * FAR_FACTOR;
        float far_end = end * FAR_FACTOR;

        far_fade->start = far_start;
        far_fade->end = far_end;
        far_fade->scale = FADE_STEPS / (far_end - far_start);
    }
}

// Loads the ground of a level with its buildings, and shows it in all views.
void RS_tileInfoLoad(GAME *level)
{
    RS_tilesLoadMap();
    RS_tilesLoadBuildingMap();
    RS_tilesLoadLocators();
    RS_tilesInitDrawing(level);
    RS_tilesLoadModels();
    RS_tilesLoadBuildingModels();
    RS_tilesSetHeights();
    RS_tileMapsSetMatrices();
    RS_tilesAddModelKinds();
    RS_tileBuildingsInitImpostors();
    for (unsigned int i = 0; i < current_tiles->view_count; i++) {
        current_tiles->disable_counts[i] = 1;
        RS_tilesSetViewportVisible(i, 1);
    }
}

// Loads "tmap", the map of the ground.
void RS_tilesLoadMap()
{
    current_tiles = (TileInfo *)RS_memAlloc(sizeof(TileInfo), MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);

    TileMapFile *file = (TileMapFile *)RS_packagesFindFile("tmap", 0);

    current_tiles->map_count = file->map_count;
    current_tiles->tile_count = file->tile_count;
    current_tiles->maps = file->maps;
    for (int i = 0; i < current_tiles->map_count; i++) {
        TileMap *map = &current_tiles->maps[i];

        map->scale.u.values[1] = 1.0f;
        if (map->cells) {
            int address = (int)map->cells + (int)map;

            map->cells = (unsigned char *)address;
        }
    }
    current_tiles->tiles = (Tile *)RS_memAlloc(current_tiles->tile_count * sizeof(Tile), MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
}

// Loads the models of all tiles: "t003_0" for the ground close by, "t003_1" for far away, and more if the level has them.
// BUG: there is only room for MAX_TILE_DETAILS (2). A third one would be written over kinds[0].
void RS_tilesLoadModels()
{
    for (int i = 0; i < current_tiles->tile_count; i++) {
        Tile *tile = &current_tiles->tiles[i];
        int detail = 0;

        for (;;) {
            char name[64];

            tile->models[detail] = RS_tileCreateModel(TILE_MODEL_GROUND, i, detail);
            sprintf(name, "t%03ld_%1ld_su", i, detail + 1);
            if (!RS_packagesFindFile(name, 0)) {
                tile->detail_count = detail + 1;
                break;
            }
            detail++;
        }
        tile->far_detail_is_quad = RS_miniInstanceIsOneBatch(tile->models[1]);
        RS_tileModelGetHeights(tile->models[0], &tile->bottom, &tile->top, &tile->volume);
        RS_modelInstanceGetLocalSphere((int)tile->models[0], &tile->sphere);
    }
}

// Loads the model of a tile ("t003_0") or of a building ("b012_1"). detail: 0 is the best one.
MiniInstance *RS_tileCreateModel(int is_building, int number, int detail)
{
    char name[64];

    sprintf(name, "%c%03ld_%1ld", is_building ? 'b' : 't', number, detail);
    return RS_miniInstanceCreate(name, 0);
}

// Gets how low and how high a model goes, and the volume of the box around it.
void RS_tileModelGetHeights(MiniInstance *model, float *bottom, float *top, float *volume)
{
    BoundingBox box;

    RS_modelInstanceGetBox((int)model, &box);
    *bottom = box.minimum.u.values[1];
    *top = box.maximum.u.values[1];
    *volume = (box.maximum.u.values[0] - box.minimum.u.values[0]) * (box.maximum.u.values[1] - box.minimum.u.values[1])
        * (box.maximum.u.values[2] - box.minimum.u.values[2]);
}

// Gets the middle of the box around a model, and how far it goes from there to each side.
void RS_tileModelGetBox(MiniInstance *model, Vec3 *center, Vec3 *half_size)
{
    BoundingBox box;

    RS_modelInstanceGetBox((int)model, &box);
    center->u.values[0] = (box.minimum.u.values[0] + box.maximum.u.values[0]) * 0.5f;
    center->u.values[1] = (box.minimum.u.values[1] + box.maximum.u.values[1]) * 0.5f;
    center->u.values[2] = (box.minimum.u.values[2] + box.maximum.u.values[2]) * 0.5f;
    half_size->u.values[0] = (box.maximum.u.values[0] - box.minimum.u.values[0]) * 0.5f;
    half_size->u.values[1] = (box.maximum.u.values[1] - box.minimum.u.values[1]) * 0.5f;
    half_size->u.values[2] = (box.maximum.u.values[2] - box.minimum.u.values[2]) * 0.5f;
}

// Tells the queue of mini instances about the models of all buildings and tiles, so that it knows all kinds of their parts before the level
// starts. A tile's simple model is left out if it is only a square, because RS_tilesDrawQuads draws those.
void RS_tilesAddModelKinds()
{
    int i;

    for (i = 0; i < current_tiles->building_count; i++) {
        TileBuilding *building = &current_tiles->buildings[i];

        if (building->is_used)
            for (int detail = 0; detail < building->detail_count; detail++)
                RS_miniQueueFindKinds(&building->kinds[detail], building->models[detail]);
    }
    for (i = 0; i < current_tiles->tile_count; i++) {
        Tile *tile = &current_tiles->tiles[i];

        RS_miniQueueFindKinds(&tile->kinds[0], tile->models[0]);
        if (!tile->far_detail_is_quad)
            RS_miniQueueFindKinds(&tile->kinds[1], tile->models[1]);
    }
}

// Counts the buildings on the whole map.
int RS_tilesCountBuildings()
{
    TileMap *map = current_tiles->maps;
    int count = 0;

    for (int row = 0; row < map->height; row++) {
        for (int column = 0; column < map->width; column++) {
            int tile = map->cells[row * map->width + column] & TILE_KIND_MASK;

            if (tile != NO_TILE)
                count += current_tiles->building_map[tile].count;
        }
    }
    return count;
}

// Works out how many words each row of TileInfo::light_mask needs, with one bit for each tile, and returns the size of all of it in bytes.
int RS_tilesGetLightMaskSize()
{
    TileMap *map = current_tiles->maps;

    current_tiles->light_mask_width = (map->width + 31) / 32;
    return current_tiles->light_mask_width * map->height * sizeof(unsigned int);
}

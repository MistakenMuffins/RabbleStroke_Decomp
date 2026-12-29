// The classes VEGPosManager, VEGPosManagerHMap and VEGPosManagerFerns.

class type_info;
#pragma implementation "VEGPosManager"
#pragma implementation "VEGPosManagerHMap"
#pragma implementation "VEGPosManagerFerns"

#include "audio/atmosphere.h"
#include "globals.h"
#include "landscape/landscape.h"
#include "math/vector.h"
#include "math_asm.h"
#include "console.h"
#include "system/random.h"
#include "vegetation/veg_type.h"
#include "vegetation/vegetation.h"

// The cell before one in the list that it is in.
inline u16 RS_getPrevious(const VEGPosManager *plants, int cell) { return plants->cells[cell].previous; }

// Gives a cell for new plants: a free one, or else the one that has not been used for the longest time. reused: gets which one that
// was, so that the caller can take it out of the hash table, or 0xffff if it was free.
PlantCell *RS_plantCellTake(VEGPosManager *plants, u16 *reused)
{
    int cell = plants->free_cell;
    if (cell != 0xffff) {
        plants->free_cell = plants->cells[cell].next;
        if (plants->free_cell != 0xffff)
            plants->cells[plants->free_cell].previous = 0xffff;
        RS_setNewest(plants, cell);
        if (plants->cells[cell].next == 0xffff)
            plants->oldest_cell = cell;
        *reused = 0xffff;
        return &plants->cells[cell];
    }

    int oldest = plants->oldest_cell;
    *reused = plants->oldest_cell;
    u16 previous = RS_getPrevious(plants, oldest);
    if (previous != 0xffff) {
        plants->oldest_cell = previous;
        plants->cells[previous].next = 0xffff;
        RS_setNewest(plants, oldest);
    }
    return &plants->cells[oldest];
}

// The next bucket to look into when i of them have been looked at. Every second time it is the first one, hash, again; in between it is 0, 1, 4, 9 ... behind it.
inline unsigned int RS_nextBucket(const VEGPosManager *manager, u16 hash, unsigned int i)
{
    return ((i & 1) * ((i >> 1) * (i >> 1)) + hash) % manager->bucket_count;
}

// Constructor of the plants on the ground. No cell is in use at first; all are in the list of the free ones.
VEGPosManager::VEGPosManager(u16 cell_count, u16 bucket_count, float cell_size, u16 plants_per_cell)
{
    cells = new PlantCell[cell_count];
    oldest_cell = newest_cell = 0xffff;
    free_cell = 0;
    for (u16 i = 0; i < cell_count; i++) {
        cells[i].next = i != cell_count - 1 ? i + 1 : 0xffff;
        cells[i].previous = i != 0 ? i - 1 : 0xffff;
        cells[i].plants = new Plant[plants_per_cell];
    }

    this->plants_per_cell = plants_per_cell;
    this->cell_size = cell_size;
    this->cell_count = cell_count;
    this->bucket_count = bucket_count;
    buckets = new u16[bucket_count];
    for (unsigned int i = 0; i < this->bucket_count; i++)
        buckets[i] = 0xffff;
    entries = new PlantCellEntry[cell_count];
    free_entries = RS_placeListCreate(cell_count);
}

// Puts a square of the ground in the hash table that finds its cell. If the first bucket is in use by other squares, it goes on with others; if none of them is
// free, it comes to the front of the first one. Returns cell, or 0xffff if there is no room or the square is there already.
int RS_plantCellAddToTable(VEGPosManager *manager, int x, int z, u16 cell)
{
    int place = RS_placeListTake(manager->free_entries);

    if (place != 0xffff) {
        manager->entries[place].cell = cell;
        manager->entries[place].x = x;
        manager->entries[place].z = z;

        u16 hash = RS_plantHash(manager, x, z);
        unsigned int bucket = hash;

        for (unsigned int i = 1; i < manager->bucket_count; i++) {
            if (manager->buckets[bucket] == 0xffff) {
                manager->entries[place].next = 0xffff;
                manager->entries[place].previous = 0xffff;
                manager->buckets[bucket] = place;
                return cell;
            }

            int entry = manager->buckets[bucket];

            while (entry != 0xffff) {
                if (manager->entries[entry].x == x && manager->entries[entry].z == z) {
                    RS_placeListGiveBack(manager->free_entries, place);
                    return 0xffff;
                }
                entry = manager->entries[entry].next;
            }
            bucket = RS_nextBucket(manager, hash, i);
        }

        manager->entries[place].next = manager->buckets[hash];
        manager->entries[manager->buckets[hash]].previous = place;
        manager->entries[place].previous = 0xffff;
        manager->buckets[hash] = place;
        return cell;
    }
    return 0xffff;
}

// Takes a square of the ground out of the hash table that finds its cell. Returns that cell, or 0xffff if the square is not there.
int RS_plantCellRemoveFromTable(VEGPosManager *manager, int x, int z)
{
    u16 hash = RS_plantHash(manager, x, z);
    unsigned int bucket = hash;

    for (unsigned int i = 1; i < manager->bucket_count; i++) {
        int entry = manager->buckets[bucket];

        while (entry != 0xffff) {
            if (manager->entries[entry].x == x && manager->entries[entry].z == z) {
                if (manager->entries[entry].previous == 0xffff)
                    manager->buckets[bucket] = manager->entries[entry].next;
                else
                    manager->entries[manager->entries[entry].previous].next = manager->entries[entry].next;
                if (manager->entries[entry].next != 0xffff)
                    manager->entries[manager->entries[entry].next].previous = manager->entries[entry].previous;

                int cell = manager->entries[entry].cell;

                RS_placeListGiveBack(manager->free_entries, entry);
                return cell;
            }
            entry = manager->entries[entry].next;
        }
        bucket = RS_nextBucket(manager, hash, i);
    }
    return 0xffff;
}

// Finds the cell of a square of the ground: its number, or 0xffff if no cell has it. The table is one of hash values: if the first
// bucket does not have the square, it goes on with others.
int RS_plantCellFind(VEGPosManager *manager, int x, int z)
{
    u16 hash = RS_plantHash(manager, x, z);
    unsigned int bucket = hash;
    for (unsigned int i = 1; i < manager->bucket_count; i++) {
        int entry = manager->buckets[bucket];
        while (entry != 0xffff) {
            if (manager->entries[entry].x == x && manager->entries[entry].z == z)
                return manager->entries[entry].cell;
            entry = manager->entries[entry].next;
        }
        bucket = RS_nextBucket(manager, hash, i);
    }
    return 0xffff;
}

// Rounds down a number below 0 (one above 0 that is not whole comes out 1 too low). RS_floatFraction: what is behind the point.
inline int RS_getSquareBelow(float value)
{
    float rest = RS_floatFraction(value);

    return (int)value - (rest != 0.0f);
}

// Rounds down.
inline void RS_setSquare(int &square, float value)
{
    if (value >= 0.0f)
        square = (int)value;
    else
        square = RS_getSquareBelow(value);
}

// Starts to go over the squares of ground that are within a distance of a place, and gives the plants of the first one; RS_plantCellFindNextNear gives those of
// the next one.
Plant *RS_plantCellFindFirstNear(VEGPosManager *manager, const Vec3 *place, float distance, Vec3 *corner, unsigned int *plant_count, Sphere *sphere)
{
    // The formats for the numbers of the plants, for this and for the caller, who reads them (struct Plant): 8 or 16 bits, 7 of them behind the point
    RS_SET_PACKED_REGISTER_6(PACKED_BOTH(PACKED_FORMAT(PACKED_S8, 7)));
    RS_SET_PACKED_REGISTER_7(PACKED_BOTH(PACKED_FORMAT(PACKED_S16, 7)));

    float left = (place->u.values[0] - distance) / manager->cell_size;

    // BUG: set twice. The first value is only right below 0, but the next line replaces it, so nothing happens
    manager->left = RS_getSquareBelow(left);
    RS_setSquare(manager->left, left);
    RS_setSquare(manager->right, (place->u.values[0] + distance) / manager->cell_size);
    RS_setSquare(manager->top, (place->u.values[2] - distance) / manager->cell_size);
    RS_setSquare(manager->bottom, (place->u.values[2] + distance) / manager->cell_size);
    manager->next_x = manager->left;
    manager->next_z = manager->top;
    return RS_plantCellFindNextNear(manager, corner, plant_count, sphere);
}

// The plants of the next square of the ground that is within the distance RS_plantCellFindFirstNear was called with. If no cell has the square, one gets its
// plants now.
Plant *RS_plantCellFindNextNear(VEGPosManager *manager, Vec3 *corner, unsigned int *plant_count, Sphere *sphere)
{
    if (manager->next_z > manager->bottom)
        return 0;

    int number = RS_plantCellFind(manager, manager->next_x, manager->next_z);

    if (number == 0xffff) {
        // It gets a cell, if need be the one that was not used for the longest time
        u16 reused;
        PlantCell *cell = RS_plantCellTake(manager, &reused);

        if (reused != 0xffff)
            RS_plantCellRemoveFromTable(manager, cell->x, cell->z);
        cell->x = manager->next_x;
        cell->z = manager->next_z;
        number = (u16)(cell - manager->cells);
        RS_plantCellAddToTable(manager, manager->next_x, manager->next_z, number);
        manager->RS_fillCell(cell);
    }

    if (++manager->next_x > manager->right) {
        manager->next_x = manager->left;
        manager->next_z++;
    }

    if (number != manager->newest_cell) { // it moves to the front of the list
        manager->cells[manager->cells[number].previous].next = manager->cells[number].next;
        if (manager->cells[number].next != 0xffff)
            manager->cells[manager->cells[number].next].previous = manager->cells[number].previous;
        else
            manager->oldest_cell = manager->cells[number].previous;
        RS_setNewest(manager, number);
    }

    const PlantCell *found = &manager->cells[number];

    corner->u.values[0] = found->x * manager->cell_size;
    corner->u.values[1] = 0.0f;
    corner->u.values[2] = found->z * manager->cell_size;
    sphere->center = found->center;
    sphere->radius = found->radius;
    *plant_count = found->plant_count;
    return found->plants;
}

// Puts small plants on a square of the landscape, at random places where the ground is mostly of the materials that have them. The same square always gets the
// same ones.
void VEGPosManagerHMap::RS_fillCell(PlantCell *cell)
{
    int seed = RS_randGetSeed();

    RS_randSetSeed(cell->x ^ cell->z ^ 123459876);

    // The box around the plants
    Vec3 minimum;
    Vec3 maximum;

    cell->plant_count = 0;
    minimum.RS_set(9.9999999e36f, 9.9999999e36f, 9.9999999e36f);
    maximum.RS_set(-9.9999999e36f, -9.9999999e36f, -9.9999999e36f);
    for (unsigned int i = 0; i < locations_per_tile; i++) {
        float x = RS_randFloatMax(tile_size);
        float z = RS_randFloatMax(tile_size);
        float world_x = cell->x * tile_size + x;
        float world_z = cell->z * tile_size + z;

        if (RS_landscapeLookupGetShare(&lookup, world_x, world_z, plants, LANDSCAPE_MATERIAL_SMALL_PLANTS) > 0.5f) {
            float height;
            Vec3 normal;

            if (RS_landscapeSampleHeight(world_x, world_z, &height, needs_normal ? &normal : 0)) {
                Vec3 place;
                Plant *plant = &cell->plants[cell->plant_count++];

                plant->RS_setPlace(place.RS_assign(x, height, z));
                if (needs_normal)
                    plant->RS_setNormal(normal);
                plant->variation = uses_rnd_rotations ? RS_randInt() : 0;
                plant->type = RS_randInt() % models->count;

                const VEGTypeModel *model = &models->models[plant->type];
                Vec3 low;
                Vec3 high;

                // BUG: world_x and world_z have place in them already, so the box lies too far away.
                low.u.values[0] = high.u.values[0] = place.u.values[0] + world_x + model->sphere.center.u.values[0];
                low.u.values[1] = high.u.values[1] = place.u.values[1] + model->sphere.center.u.values[1];
                low.u.values[2] = high.u.values[2] = place.u.values[2] + world_z + model->sphere.center.u.values[2];
                low.u.values[0] -= model->sphere.radius;
                low.u.values[1] -= model->sphere.radius;
                low.u.values[2] -= model->sphere.radius;
                high.u.values[0] += model->sphere.radius;
                high.u.values[1] += model->sphere.radius;
                high.u.values[2] += model->sphere.radius;
                if (minimum.u.values[0] > low.u.values[0])
                    minimum.u.values[0] = low.u.values[0];
                if (maximum.u.values[0] < high.u.values[0])
                    maximum.u.values[0] = high.u.values[0];
                if (minimum.u.values[1] > low.u.values[1])
                    minimum.u.values[1] = low.u.values[1];
                if (maximum.u.values[1] < high.u.values[1])
                    maximum.u.values[1] = high.u.values[1];
                if (minimum.u.values[2] > low.u.values[2])
                    minimum.u.values[2] = low.u.values[2];
                if (maximum.u.values[2] < high.u.values[2])
                    maximum.u.values[2] = high.u.values[2];
            }
        }
    }
    cell->center.RS_setScaledSum(minimum, maximum, 0.5f);
    cell->radius = RS_vec3Distance(&minimum, &cell->center);
    RS_randSetSeed(seed);
}

// The lower one of two numbers.
inline float RS_lower(const float &a, const float &b)
{
    float result = a;

    if (result > b)
        result = b;
    return result;
}

// The higher one.
inline float RS_higher(const float &a, const float &b)
{
    float result = a;

    if (result < b)
        result = b;
    return result;
}

// Puts ferns on a square of the landscape, at random places. The same square always gets the same ones. If the level has height limits, no fern stands lower or
// higher than they allow.
void VEGPosManagerFerns::RS_fillCell(PlantCell *cell)
{
    Vec3 place; // of a plant, from the corner of the square
    Vec3 world;
    // The box around the plants
    Vec3 minimum;
    Vec3 maximum;

    int x = cell->x;
    int z = cell->z;

    cell->plant_count = 0;
    minimum.RS_set(9.9999999e36f, 9.9999999e36f, 9.9999999e36f);
    maximum.RS_set(-9.9999999e36f, -9.9999999e36f, -9.9999999e36f);

    unsigned int seed = x;
    float corner_x = corner->u.values[0];
    float corner_z = corner->u.values[2];
    float scale = cell_length * (1.0f / 32768.0f);
    unsigned int second_seed = z << 16 | 43690;

    RS_randMixSeeds(&seed, &second_seed);

    int has_limits;
    float highest;
    float lowest;

    if (current_game->height_limits && current_game->height_limits->is_on) {
        has_limits = 1;
        lowest = current_game->height_limits->lowest;
        highest = current_game->height_limits->highest;
    } else {
        has_limits = 0;
        highest = lowest = 0.0f;
    }

    for (unsigned int i = 0; i < plant_count; i++) {
        seed = seed * 1664525 + 1013904223;
        second_seed = second_seed * 1664525 + 1013904223;

        unsigned int random = seed >> (second_seed & 15);
        unsigned char variation = random >> 8 & 0x3e; // where the cosine of its turn is in Vegetation::random_turns: always an even number

        place.u.values[0] = (float)(short)(seed & 0x7fff) * scale;
        place.u.values[2] = (float)(short)(second_seed & 0x7fff) * scale;
        world.u.values[0] = (x << 15) * scale + place.u.values[0] + corner_x;
        world.u.values[2] = (z << 15) * scale + place.u.values[2] + corner_z;

        unsigned char kind = kinds[random & (RANDOM_KIND_COUNT - 1)];

        RS_landscapeSampleHeight(world.u.values[0], world.u.values[2], &world.u.values[1], 0);
        if (has_limits) {
            world.u.values[1] = RS_lower(highest, world.u.values[1]);
            world.u.values[1] = RS_higher(lowest, world.u.values[1]);
        }
        place.u.values[1] = world.u.values[1];

        Plant *plant = &cell->plants[cell->plant_count++];

        plant->RS_setPlace(place);
        plant->type = kind;
        plant->variation = variation;
        minimum.u.values[0] = RS_lower(world.u.values[0], minimum.u.values[0]);
        minimum.u.values[1] = RS_lower(world.u.values[1], minimum.u.values[1]);
        minimum.u.values[2] = RS_lower(world.u.values[2], minimum.u.values[2]);
        maximum.u.values[0] = RS_higher(world.u.values[0], maximum.u.values[0]);
        maximum.u.values[1] = RS_higher(world.u.values[1], maximum.u.values[1]);
        maximum.u.values[2] = RS_higher(world.u.values[2], maximum.u.values[2]);
    }
    minimum.u.values[0] -= plant_radius;
    minimum.u.values[1] -= plant_radius;
    minimum.u.values[2] -= plant_radius;
    maximum.u.values[0] += plant_radius;
    maximum.u.values[1] += plant_radius;
    maximum.u.values[2] += plant_radius;
    cell->center.RS_setScaledSum(minimum, maximum, 0.5f);
    cell->radius = RS_vec3Distance(&minimum, &cell->center);
}

// Which of a cell's three materials count: what LandscapeLookup::mix can be. A cell with two materials only has the numbers from SHARE_FIRST to
// SHARE_ALL_BUT_FIRST, and SHARE_NONE and SHARE_ALL.
enum {
    SHARE_NONE = 0,
    SHARE_SECOND = 1,
    SHARE_ALL_BUT_SECOND = 2,
    SHARE_FIRST = 3,
    SHARE_ALL_BUT_FIRST = 4,
    SHARE_FIRST_AND_SECOND = 5,
    SHARE_THIRD = 6,
    SHARE_ALL = 7
};

// How much of the ground at a place, 0 to 1, is made of the materials that are asked for. A cell has up to three materials, and a mask says how they mix: with two
// materials how much there is of the first one, with three how much there is of the first and of the second one.
//
// What it finds out about a cell is kept until a place in another cell is asked for, so one lookup has to be asked for the same plants and flags each time.
float RS_landscapeLookupGetShare(LandscapeLookup *lookup, float x, float z, int plants, int flags)
{
    // For cells with one, two and three materials: SHARE_... for each set of them that is asked for, where the lowest bit stands for the first material
    static const unsigned char mixes[3][8] = {
        { SHARE_NONE, SHARE_ALL },
        { SHARE_NONE, SHARE_FIRST, SHARE_ALL_BUT_FIRST, SHARE_ALL },
        { SHARE_NONE, SHARE_FIRST, SHARE_SECOND, SHARE_FIRST_AND_SECOND, SHARE_THIRD, SHARE_ALL_BUT_SECOND, SHARE_ALL_BUT_FIRST, SHARE_ALL }
    };

    if (!lookup->is_ready)
        return 0.0f;

    Vec3 place;

    place.RS_set(x, 0.0f, z);
    PSMTXMultVec(&place, current_landscape->data->grids[current_landscape->data->finest_grid].world_to_map, &place);

    int column = (int)place.u.values[0];
    int row = (int)place.u.values[2];
    LandscapeMap *ground = current_landscape->data->map;

    if (column < ground->left || row < ground->top || column > ground->right || row > ground->bottom)
        return 0.0f;

    float part_x = RS_floatFraction(place.u.values[0]);
    float part_z = RS_floatFraction(place.u.values[2]);

    if (lookup->column != column || lookup->row != row) {
        LandscapeMap *map = current_landscape->data->map;
        int width = map->width;
        LandscapeCell *cells = map->cells;
        LandscapeCell cell;

        if (current_landscape->data->finest_grid == 1) {
            cell = cells[column + row * width];
        } else {
            // Each cell of the map is one large cell or a block of 16 * 16 small ones, and column and row count the small ones
            cell = cells[(column >> 4) + (row >> 4) * width];

            int block = cell.block;

            if (block != NO_LANDSCAPE_BLOCK)
                cell = map->block_cells[((row & 15) << 4) + ((block << 8) + (column & 15))];
        }

        LandscapeTile tile = current_landscape->data->tiles[cell.tile];

        lookup->material_count = tile.material_count;

        int materials[3] = { tile.material, tile.second_material, tile.third_material };
        int found = 0;

        for (unsigned int i = 0; i < tile.material_count; i++) {
            if ((current_landscape->data->materials[materials[i]].flags & flags)
                && (plants == ANY_LANDSCAPE_PLANTS || current_landscape->data->materials[materials[i]].plants == plants))
                found |= 1 << i;
        }
        lookup->mix = mixes[lookup->material_count - 1][found];
        if (lookup->material_count > 1) {
            // The address in the file is in units of 32 bytes
            lookup->mask = (const unsigned char *)OSPhysicalToUncached(current_landscape->data->masks[cell.mask].address << 5);

            TextureObject *texture = &current_landscape->data->mask_textures[lookup->material_count - 2];

            lookup->mask_width = fn_7F639E64(texture);
            lookup->mask_height = fn_7F639E74(texture);
        }
        lookup->column = column;
        lookup->row = row;
        lookup->plants = plants;
    }

    int mask_x = (int)(part_x * (lookup->mask_width - 1));
    int mask_y = (int)(part_z * (lookup->mask_height - 1));
    float share = 0.0f;

    switch (lookup->mix) {
    case SHARE_NONE:
        break;
    case SHARE_ALL:
        share = 1.0f;
        break;
    case SHARE_SECOND:
        share = lookup->RS_getMask3High(mask_x, mask_y);
        break;
    case SHARE_ALL_BUT_SECOND:
        share = 1.0f - lookup->RS_getMask3High(mask_x, mask_y);
        break;
    case SHARE_FIRST:
        if (lookup->material_count == 2)
            share = lookup->RS_getMask2(mask_x, mask_y);
        else
            share = lookup->RS_getMask3Low(mask_x, mask_y);
        break;
    case SHARE_ALL_BUT_FIRST:
        if (lookup->material_count == 2)
            share = 1.0f - lookup->RS_getMask2(mask_x, mask_y);
        else
            share = 1.0f - lookup->RS_getMask3Low(mask_x, mask_y);
        break;
    case SHARE_FIRST_AND_SECOND:
        share = lookup->RS_getMask3Low(mask_x, mask_y) + lookup->RS_getMask3High(mask_x, mask_y);
        break;
    case SHARE_THIRD:
        share = 1.0f - (lookup->RS_getMask3Low(mask_x, mask_y) + lookup->RS_getMask3High(mask_x, mask_y));
        break;
    }
    return share;
}

// Destructor of the plants on the ground: frees all cells and the hash table.
VEGPosManager::~VEGPosManager()
{
    delete[] buckets;
    delete[] entries;
    RS_placeListDestroy(free_entries);
    for (u16 i = 0; i < cell_count; i++)
        delete[] cells[i].plants;
    delete[] cells;
}

// Constructor of what finds the material of the landscape at a place: it is only ready if there is a landscape already.
LandscapeLookup::LandscapeLookup()
{
    is_ready = 0;
    RS_landscapeLookupInit(this);
}

// Gets a lookup ready to be asked about places, if there is a landscape: it has no cell yet.
void RS_landscapeLookupInit(LandscapeLookup *lookup)
{
    if (!current_landscape)
        return;
    lookup->is_ready = 1;
    lookup->plants = -1;
    lookup->column = lookup->row = -1;
    lookup->is_ready = 1;
}

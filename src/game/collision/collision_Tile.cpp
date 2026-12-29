#include "collision/tile_ray.h"
#include "player/player.h"

// Looks whether a line hits the tiles or the buildings of the level, and where it hits first. Works in the space of each map, where a tile is 1 long and wide.
int RS_groundRaycast(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    if (flags & (RAY_TILES | RAY_BOXES)) {
        TileMap *map;

        hit->fraction = 1.0f;
        RS_hitListPush(hit, 0);
        for (int i = 0; i < current_tiles->map_count; i++) {
            map = &current_tiles->maps[i];
            Vec3 map_start;
            Vec3 map_line;
            Vec3 full_start;
            Vec3 full_direction;

            fn_8003E978(&map_start, &map_line, map->world_to_map, start, direction);
            full_start.RS_set(map_start.u.values[0] * map->scale.u.values[0], map_start.u.values[1], map_start.u.values[2] * map->scale.u.values[2]);
            full_direction.RS_set(map_line.u.values[0] * map->scale.u.values[0], map_line.u.values[1], map_line.u.values[2] * map->scale.u.values[2]);
            map_line.RS_scale(length);
            if (RS_tileMapClipLine(&map_start, &map_line, map))
                RS_rayHitsTileMap(hit, &map_start, &map_line, &full_start, &full_direction, length, flags, map);
        }

        if (hit->fraction < 1.0f) {
            if (flags & RAY_BOXES) {
                hit->hit_part = 4;
                last_hit_shape.shape = HIT_SHAPE_BOX;
                map = current_tiles->maps;
                last_hit_shape.center.RS_add(map->corner);
                last_hit_shape.axes[0] = map->side;
                last_hit_shape.axes[2] = map->forward;
                RS_vec3Cross(&last_hit_shape.axes[1], &last_hit_shape.axes[2], &last_hit_shape.axes[0]);
            }
            hit->object_handle = hit_source.landscape_handle;
            hit->hit_id = 0;
            hit->room_model = 0;
            hit->distance = length * hit->fraction;
            hit->position.RS_setAlong(*start, *direction, hit->distance);
            fn_8003E8E0(&hit->normal, tile_search.hit_rotation->matrix, &hit->normal);
            hit->part_volume = hit->object_volume;
            hit->position_2 = hit->position;
            hit->normal_2 = hit->normal;
            RS_hitListPop(hit);
            RS_hitListAdd(hit, hit);
            return 1;
        }
        RS_hitListPop(hit);
    }
    return 0;
}

// Looks whether something with a radius that moves along a line hits the tiles or the buildings of the level, and where it does first: RS_groundRaycast
// for a ball.
int RS_sweepHitsTiles(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    int result;

    if (!(flags & RAY_TILES)) {
        result = 0;
    } else {
        hit->fraction = 1.0f;
        RS_hitListPush(hit, 0);
        for (int i = 0; i < current_tiles->map_count; i++) {
            TileMap *map = &current_tiles->maps[i];
            Vec3 map_start;
            Vec3 map_line;
            Vec3 full_start;
            Vec3 full_direction;

            fn_8003E978(&map_start, &map_line, map->world_to_map, start, direction);
            full_start.RS_set(map_start.u.values[0] * map->scale.u.values[0], map_start.u.values[1], map_start.u.values[2] * map->scale.u.values[2]);
            full_direction.RS_set(map_line.u.values[0] * map->scale.u.values[0], map_line.u.values[1], map_line.u.values[2] * map->scale.u.values[2]);
            map_line.RS_scale(length);
            if (RS_tileMapClipSweep(&map_start, &map_line, radius, map))
                RS_sweepHitsTileMap(hit, &map_start, &map_line, &full_start, &full_direction, length, radius, flags, map);
        }

        if (hit->fraction >= 1.0f) {
            RS_hitListPop(hit);
            result = 0;
        } else {
            hit->object_handle = hit_source.landscape_handle;
            hit->hit_id = 0;
            hit->room_model = 0;
            hit->distance = length * hit->fraction;
            hit->position_2.RS_setAlong(*start, *direction, hit->distance);
            fn_8003E9F8(&hit->position, &hit->normal, &hit->normal_2, tile_search.hit_rotation->matrix, &hit->position, &hit->normal, &hit->normal_2);
            hit->part_volume = hit->object_volume;
            RS_hitListPop(hit);
            RS_hitListAdd(hit, hit);
            result = 1;
        }
    }
    return result;
}

// Cuts off what is outside of the box around a tile map from a line. Returns whether something is left.
int RS_tileMapClipLine(Vec3 *start, Vec3 *line, TileMap *map)
{
    float first = 0.0f;
    float last = 1.0f;

    for (int i = 0; i < 3; i++) {
        if (!RS_clipLine(first, last, start->u.values[i] - map->middle.u.values[i], line->u.values[i], map->half_size.u.values[i]))
            return 0;
    }
    if (first > 0.0f)
        start->RS_addScaled(*line, first);
    if (first > 0.0f || last < 1.0f)
        line->RS_scale(last - first);
    return 1;
}

// Cuts off what is outside of the box around a tile map from the line that something with a radius moves along. Returns whether something is left.
int RS_tileMapClipSweep(Vec3 *start, Vec3 *line, float radius, TileMap *map)
{
    float first = 0.0f;
    float last = 1.0f;
    Vec3 half_size;

    half_size.u.values[0] = map->half_size.u.values[0] + radius / map->scale.u.values[0];
    half_size.u.values[1] = map->half_size.u.values[1] + radius / map->scale.u.values[1];
    half_size.u.values[2] = map->half_size.u.values[2] + radius / map->scale.u.values[2];
    for (int i = 0; i < 3; i++) {
        if (!RS_clipLine(first, last, start->u.values[i] - map->middle.u.values[i], line->u.values[i], half_size.u.values[i]))
            return 0;
    }
    if (first > 0.0f)
        start->RS_addScaled(*line, first);
    if (first > 0.0f || last < 1.0f)
        line->RS_scale(last - first);
    return 1;
}

// Goes along a line from tile to tile of a map, and returns whether it hits one of them or its buildings.
int RS_rayHitsTileMap(GroundHit *hit, const Vec3 *start, const Vec3 *line, const Vec3 *full_start, const Vec3 *full_direction, float length,
                      int flags, TileMap *map)
{
    int goes_right = line->u.values[0] >= 0.0f;
    int goes_forward = line->u.values[2] >= 0.0f;
    float column_step; // the part of the line from one column to the next, and the same for the rows
    float row_step;

    if (RS_abs(line->u.values[0]) > 1e-12f)
        column_step = 1.0f / line->u.values[0];
    else
        column_step = goes_right ? 1e12f : -1e12f;
    if (RS_abs(line->u.values[2]) > 1e-12f)
        row_step = 1.0f / line->u.values[2];
    else
        row_step = goes_forward ? 1e12f : -1e12f;

    float column_rise = line->u.values[1] * column_step;
    float row_rise = line->u.values[1] * row_step;
    int column = fn_8003E69C(start->u.values[0]);
    int row = fn_8003E69C(start->u.values[2]);
    float next_column = (column + goes_right - start->u.values[0]) * column_step; // where it comes to the next one
    float next_row = (row + goes_forward - start->u.values[2]) * row_step;
    float column_height = line->u.values[1] * next_column + start->u.values[1];
    float row_height = line->u.values[1] * next_row + start->u.values[1];
    float height = start->u.values[1];
    float low;
    float high;

    while (1) {
        while (next_column <= next_row) {
            unsigned int cell = map->cells[column + row * map->width];
            int kind = cell & TILE_KIND_MASK;
            if (kind != NO_TILE) {
                const Tile *tile = &current_tiles->tiles[kind];
                low = column_height;
                if (low > height)
                    low = height;
                high = column_height;
                if (high < height)
                    high = height;

                float lowest = low;
                if (lowest < tile->lowest)
                    lowest = tile->lowest;
                float highest = high;
                if (highest > tile->highest)
                    highest = tile->highest;
                if (lowest <= highest) {
                    if (RS_rayHitsTile(hit, tile, kind, cell >> TILE_DIRECTION_SHIFT, column, row, low, high, full_start, full_direction, length, flags, map))
                        return 1;
                }
            }
            if (next_column > 1.0f)
                return 0;
            height = column_height;
            if (goes_right) {
                next_column += column_step;
                column++;
                column_height += column_rise;
            } else {
                next_column -= column_step;
                column--;
                column_height -= column_rise;
            }
        }
        while (next_row <= next_column) {
            unsigned int cell = map->cells[column + row * map->width];
            int kind = cell & TILE_KIND_MASK;
            if (kind != NO_TILE) {
                const Tile *tile = &current_tiles->tiles[kind];
                low = row_height;
                if (low > height)
                    low = height;
                high = row_height;
                if (high < height)
                    high = height;

                float lowest = low;
                if (lowest < tile->lowest)
                    lowest = tile->lowest;
                float highest = high;
                if (highest > tile->highest)
                    highest = tile->highest;
                if (lowest <= highest) {
                    if (RS_rayHitsTile(hit, tile, kind, cell >> TILE_DIRECTION_SHIFT, column, row, low, high, full_start, full_direction, length, flags, map))
                        return 1;
                }
            }
            if (next_row > 1.0f)
                return 0;
            height = row_height;
            if (goes_forward) {
                next_row += row_step;
                row++;
                row_height += row_rise;
            } else {
                next_row -= row_step;
                row--;
                row_height -= row_rise;
            }
        }
    }
}

// Looks whether a line hits a tile of a map: its ground, and the buildings on it. Keeps the hit if it is nearer than the last one. The line is turned
// into the space of the tile and of each building, as their models are.
int RS_rayHitsTile(GroundHit *hit, const Tile *tile, int kind, unsigned int direction, int column, int row, float low, float high,
    const Vec3 *full_start, const Vec3 *full_direction, float length, int flags, TileMap *map)
{
    Vec3 tile_position;
    Vec3 start;
    Vec3 building_start;
    Vec3 way;
    Vec3 building_way;
    Vec3 center;
    Vec3 half_size;
    GroundHit found;

    tile_position.RS_set((column + 0.5f) * map->scale.u.values[0], 0.0f, (row + 0.5f) * map->scale.u.values[2]);
    switch (direction) {
    case 0:
        start.RS_set(full_start->u.values[0] - tile_position.u.values[0], full_start->u.values[1],
                     full_start->u.values[2] - tile_position.u.values[2]);
        way.RS_set(full_direction->u.values[0], full_direction->u.values[1], full_direction->u.values[2]);
        break;
    case 1:
        start.RS_set(-(full_start->u.values[2] - tile_position.u.values[2]), full_start->u.values[1],
                     full_start->u.values[0] - tile_position.u.values[0]);
        way.RS_set(-full_direction->u.values[2], full_direction->u.values[1], full_direction->u.values[0]);
        break;
    case 2:
        start.RS_set(-(full_start->u.values[0] - tile_position.u.values[0]), full_start->u.values[1],
                     -(full_start->u.values[2] - tile_position.u.values[2]));
        way.RS_set(-full_direction->u.values[0], full_direction->u.values[1], -full_direction->u.values[2]);
        break;
    case 3:
        start.RS_set(full_start->u.values[2] - tile_position.u.values[2], full_start->u.values[1],
                     -(full_start->u.values[0] - tile_position.u.values[0]));
        way.RS_set(full_direction->u.values[2], full_direction->u.values[1], -full_direction->u.values[0]);
        break;
    }

    int result = 0;

    if (RS_maxPlain(low, tile->bottom) <= RS_minPlain(high, tile->top)) {
        if (flags & RAY_BOXES) {
            center.RS_set(0.0f, (tile->bottom + tile->top) * 0.5f, 0.0f);
            half_size.RS_set(map->scale.u.values[0] * 0.5f, (tile->top - tile->bottom) * 0.5f, map->scale.u.values[2] * 0.5f);
            result = RS_rayHitsAlignedBox(hit, &start, &way, length, &center, &half_size);
            center.RS_add(tile_position);
            last_hit_shape.center = center;
            last_hit_shape.half_size = half_size;
            hit->normal.RS_set(0.0f, 1.0f, 0.0f);
        } else {
            result = RS_rayHitsMiniInstance(hit, &start, &way, length, tile->models[0], flags);
        }
        if (result) {
            hit->kind = HIT_KIND_TILE;
            hit->object_volume = tile->volume;
            tile_search.hit_rotation = &map->rotations[direction];
        }
    }

    const TileLocator *locator = &current_tiles->locators[tile->first_locator];
    for (int i = 0; i < current_tiles->building_map[kind].count; i++, locator++) {
        const TileBuilding *building = &current_tiles->buildings[current_tiles->building_map[kind].buildings[i]];
        int building_direction = locator->direction;

        if (RS_maxPlain(low, building->bottom + locator->position.u.values[1]) <= RS_minPlain(high, building->top + locator->position.u.values[1])) {
            building_start.RS_setDifference(start, locator->position);
            switch (building_direction) {
            case 0:
                building_way = way;
                break;
            case 1:
                building_start.RS_set(-building_start.u.values[2], building_start.u.values[1], building_start.u.values[0]);
                building_way.RS_set(-way.u.values[2], way.u.values[1], way.u.values[0]);
                break;
            case 2:
                building_start.RS_set(-building_start.u.values[0], building_start.u.values[1], -building_start.u.values[2]);
                building_way.RS_set(-way.u.values[0], way.u.values[1], -way.u.values[2]);
                break;
            case 3:
                building_start.RS_set(building_start.u.values[2], building_start.u.values[1], -building_start.u.values[0]);
                building_way.RS_set(way.u.values[2], way.u.values[1], -way.u.values[0]);
                break;
            }

            if (flags & RAY_BOXES) {
                center.RS_set(building->center.u.values[0], building->center.u.values[1], building->center.u.values[2]);
                half_size.RS_set(building->half_size.u.values[0], building->half_size.u.values[1], building->half_size.u.values[2]);
                if (RS_rayHitsAlignedBox(&found, &building_start, &building_way, length, &center, &half_size) && found.fraction < hit->fraction) {
                    switch (building_direction) {
                    case 1:
                        half_size.RS_set(half_size.u.values[2], half_size.u.values[1], half_size.u.values[0]);
                        center.RS_set(center.u.values[2], center.u.values[1], -center.u.values[0]);
                        break;
                    case 2:
                        center.RS_set(-center.u.values[0], center.u.values[1], -center.u.values[2]);
                        break;
                    case 3:
                        half_size.RS_set(half_size.u.values[2], half_size.u.values[1], half_size.u.values[0]);
                        center.RS_set(-center.u.values[2], center.u.values[1], center.u.values[0]);
                        break;
                    }
                    center.RS_add(locator->position);
                    switch (direction) {
                    case 1:
                        half_size.RS_set(half_size.u.values[2], half_size.u.values[1], half_size.u.values[0]);
                        center.RS_set(center.u.values[2], center.u.values[1], -center.u.values[0]);
                        break;
                    case 2:
                        center.RS_set(-center.u.values[0], center.u.values[1], -center.u.values[2]);
                        break;
                    case 3:
                        half_size.RS_set(half_size.u.values[2], half_size.u.values[1], half_size.u.values[0]);
                        center.RS_set(-center.u.values[2], center.u.values[1], center.u.values[0]);
                        break;
                    }
                    center.RS_add(tile_position);
                    last_hit_shape.center = center;
                    last_hit_shape.half_size = half_size;
                    hit->fraction = found.fraction;
                    hit->normal = found.normal;
                    hit->kind = HIT_KIND_BUILDING;
                    hit->object_volume = building->volume;
                    tile_search.hit_rotation = &map->rotations[(direction + building_direction) & 3];
                    result = 1;
                }
            } else if (RS_sweepHitsBuildingBox(building, &building_start, &building_way, length, 0.0f)
                && RS_rayHitsMiniInstance(&found, &building_start, &building_way, length, building->models[0],
                                          flags) && found.fraction < hit->fraction) {
                *hit = found;
                hit->kind = HIT_KIND_BUILDING;
                hit->object_volume = building->volume;
                tile_search.hit_rotation = &map->rotations[(direction + building_direction) & 3];
                result = 1;
            }
        }
    }
    return result;
}

// RS_clipLine (tile_ray.h) again, but it also keeps the side where the line comes in: 1 to 3 for the axis, below 0 for the side at its lower end.
static inline int RS_clipLineSide(float &first, float &last, int &side, float place, float way, float half_size, int axis)
{
    if (way == 0.0f)
        return place <= half_size && place >= -half_size;

    float scale = 1.0f / way;
    float fraction = (half_size - place) * scale;
    if (way < 0.0f) {
        if (fraction >= last)
            return 0;
        if (fraction > first) {
            first = fraction;
            side = axis + 1;
        }
        fraction = (-half_size - place) * scale;
        if (fraction <= first)
            return 0;
        if (fraction < last)
            last = fraction;
    } else {
        if (fraction <= first)
            return 0;
        if (fraction < last)
            last = fraction;
        fraction = (-half_size - place) * scale;
        if (fraction >= last)
            return 0;
        if (fraction > first) {
            first = fraction;
            side = -(axis + 1);
        }
    }
    return 1;
}

// Looks where a line comes into a box along the axes: how far along the line, and the direction of the side.
int RS_rayHitsAlignedBox(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *center, const Vec3 *half_size)
{
    float first = 0.0f;
    float last = 1.0f;
    int side = 0;
    int i; // an axis

    for (i = 0; i < 3; i++) {
        if (!RS_clipLineSide(first, last, side, start->u.values[i] - center->u.values[i], direction->u.values[i] * length, half_size->u.values[i], i))
            return 0;
    }
    hit->fraction = first;
    hit->normal.RS_clear();
    if (side == 0)
        side = 2; // the line starts inside: as if it came from above
    if (side > 0) {
        i = side - 1;
        *(hit->normal.u.values + i) = 1.0f;
    } else {
        i = -side - 1;
        *(hit->normal.u.values + i) = -1.0f;
    }
    return 1;
}

// Whether something with a radius that moves along a line comes through the box around a building.
int RS_sweepHitsBuildingBox(const TileBuilding *building, const Vec3 *start, const Vec3 *direction, float length, float radius)
{
    float first = 0.0f;
    float last = 1.0f;

    for (int i = 0; i < 3; i++) {
        if (!RS_clipLine(first, last, start->u.values[i] - building->center.u.values[i], direction->u.values[i] * length,
                building->half_size.u.values[i] + radius))
            return 0;
    }
    return 1;
}

// Looks which tiles of a map something with a radius comes near to that moves along a line, and returns after the nearest one that it hits: first makes
// a list of the tiles whose boxes it hits, sorted by the distance, then looks at them one after another.
int RS_sweepHitsTileMap(GroundHit *hit, const Vec3 *start, const Vec3 *line, const Vec3 *full_start, const Vec3 *full_direction, float length,
                        float radius, int flags, TileMap *map)
{
    Vec3 low;
    Vec3 high;
    GroundHit found;
    int i;
    int column;
    int row;
    unsigned int cell;
    int kind;
    int first_column = fn_8003E69C(
        (line->u.values[0] >= 0.0f ? start->u.values[0] : start->u.values[0] + line->u.values[0]) - radius / map->scale.u.values[0]);
    int last_column = fn_8003E69C(
        (line->u.values[0] < 0.0f ? start->u.values[0] : start->u.values[0] + line->u.values[0]) + radius / map->scale.u.values[0]);
    int first_row = fn_8003E69C(
        (line->u.values[2] >= 0.0f ? start->u.values[2] : start->u.values[2] + line->u.values[2]) - radius / map->scale.u.values[2]);
    int last_row = fn_8003E69C(
        (line->u.values[2] < 0.0f ? start->u.values[2] : start->u.values[2] + line->u.values[2]) + radius / map->scale.u.values[2]);

    if (first_column < 0)
        first_column = 0;
    if (last_column > map->width - 1)
        last_column = map->width - 1;
    if (first_row < 0)
        first_row = 0;
    if (last_row > map->height - 1)
        last_row = map->height - 1;

    tile_search.tile_count = 0;
    for (row = first_row; row <= last_row; row++) {
        for (column = first_column; column <= last_column; column++) {
            cell = map->cells[column + row * map->width];
            kind = cell & TILE_KIND_MASK;
            if (kind != NO_TILE) {
                const Tile *tile = &current_tiles->tiles[kind];
                low.RS_set(column * map->scale.u.values[0], tile->lowest, row * map->scale.u.values[2]);
                high.RS_set(low.u.values[0] + map->scale.u.values[0], tile->highest, low.u.values[2] + map->scale.u.values[2]);
                if (RS_hitsBox(found, full_start, full_direction, length, radius, low, high)) {
                    int place = tile_search.tile_count;

                    for (i = 0; i < tile_search.tile_count; i++) {
                        if (found.fraction <= tile_search.tiles[i].fraction) {
                            place = i;
                            break;
                        }
                    }
                    for (i = tile_search.tile_count - 1; i >= place; i--)
                        tile_search.tiles[i + 1] = tile_search.tiles[i];
                    tile_search.tiles[place].fraction = found.fraction;
                    tile_search.tiles[place].column = column;
                    tile_search.tiles[place].row = row;
                    tile_search.tile_count++;
                    if (tile_search.tile_count == MAX_TILE_HITS)
                        goto full; // no room for more
                }
            }
        }
    }

full:
    found.fraction = 1.0f;
    for (i = 0; i < tile_search.tile_count; i++) {
        if (hit->fraction <= tile_search.tiles[i].fraction)
            return 1; // what it has hit is nearer than all that is left

        column = tile_search.tiles[i].column;
        row = tile_search.tiles[i].row;
        cell = map->cells[column + row * map->width];
        kind = cell;
        kind &= TILE_KIND_MASK;
        if (kind != NO_TILE) {
            const Tile *tile = &current_tiles->tiles[kind];

            if (RS_sweepHitsTile(&found, tile, kind, cell >> TILE_DIRECTION_SHIFT, column, row, full_start, full_direction, length, radius, flags, map)
                && found.fraction < hit->fraction)
                *hit = found;
        }
    }
    return 0; // also if the last one was hit
}

// Looks whether something with a radius that moves along a line hits a tile of a map: its ground, and the buildings on it. Keeps the hit if it is nearer
// than the last one. RS_rayHitsTile for a ball; here the matrix of the tile or building that was hit also gets its position.
int RS_sweepHitsTile(GroundHit *hit, const Tile *tile, int kind, unsigned int direction, int column, int row, const Vec3 *full_start,
                     const Vec3 *full_direction, float length, float radius, int flags, TileMap *map)
{
    Vec3 tile_position;
    Vec3 start;
    Vec3 building_start;
    Vec3 way;
    Vec3 building_way;
    Vec3 position;
    GroundHit found;

    tile_position.RS_set((column + 0.5f) * map->scale.u.values[0], 0.0f, (row + 0.5f) * map->scale.u.values[2]);
    switch (direction) {
    case 0:
        start.RS_set(full_start->u.values[0] - tile_position.u.values[0], full_start->u.values[1],
                     full_start->u.values[2] - tile_position.u.values[2]);
        way.RS_set(full_direction->u.values[0], full_direction->u.values[1], full_direction->u.values[2]);
        break;
    case 1:
        start.RS_set(-(full_start->u.values[2] - tile_position.u.values[2]), full_start->u.values[1],
                     full_start->u.values[0] - tile_position.u.values[0]);
        way.RS_set(-full_direction->u.values[2], full_direction->u.values[1], full_direction->u.values[0]);
        break;
    case 2:
        start.RS_set(-(full_start->u.values[0] - tile_position.u.values[0]), full_start->u.values[1],
                     -(full_start->u.values[2] - tile_position.u.values[2]));
        way.RS_set(-full_direction->u.values[0], full_direction->u.values[1], -full_direction->u.values[2]);
        break;
    case 3:
        start.RS_set(full_start->u.values[2] - tile_position.u.values[2], full_start->u.values[1],
                     -(full_start->u.values[0] - tile_position.u.values[0]));
        way.RS_set(full_direction->u.values[2], full_direction->u.values[1], -full_direction->u.values[0]);
        break;
    }

    int result = 0;

    if (RS_sweepHitsMiniInstance(hit, &start, &way, length, radius, tile->models[0], flags)) {
        hit->kind = HIT_KIND_TILE;
        hit->object_volume = tile->volume;
        result = 1;
    }

    tile_search.hit_rotation = &map->rotations[direction];
    tile_position.RS_add(map->corner);
    RS_setPosition(tile_search.hit_rotation->matrix, tile_position);

    const TileLocator *locator = &current_tiles->locators[tile->first_locator];
    for (int i = 0; i < current_tiles->building_map[kind].count; i++, locator++) {
        const TileBuilding *building = &current_tiles->buildings[current_tiles->building_map[kind].buildings[i]];
        position = locator->position;
        int building_direction = locator->direction;
        building_start.RS_setDifference(start, position);
        switch (building_direction) {
        case 0:
            building_way = way;
            break;
        case 1:
            building_start.RS_set(-building_start.u.values[2], building_start.u.values[1], building_start.u.values[0]);
            building_way.RS_set(-way.u.values[2], way.u.values[1], way.u.values[0]);
            break;
        case 2:
            building_start.RS_set(-building_start.u.values[0], building_start.u.values[1], -building_start.u.values[2]);
            building_way.RS_set(-way.u.values[0], way.u.values[1], -way.u.values[2]);
            break;
        case 3:
            building_start.RS_set(building_start.u.values[2], building_start.u.values[1], -building_start.u.values[0]);
            building_way.RS_set(way.u.values[2], way.u.values[1], -way.u.values[0]);
            break;
        }

        if (RS_sweepHitsBuildingBox(building, &building_start, &building_way, length, radius)
            && RS_sweepHitsMiniInstance(&found, &building_start, &building_way, length, radius, building->models[0],
                                        flags) && found.fraction < hit->fraction) {
            *hit = found;
            hit->kind = HIT_KIND_BUILDING;
            hit->object_volume = building->volume;
            switch (direction) {
            case 1:
                position.RS_set(position.u.values[2], position.u.values[1], -position.u.values[0]);
                break;
            case 2:
                position.RS_set(-position.u.values[0], position.u.values[1], -position.u.values[2]);
                break;
            case 3:
                position.RS_set(-position.u.values[2], position.u.values[1], position.u.values[0]);
                break;
            }
            position.RS_add(tile_position);
            tile_search.hit_rotation = &map->rotations[(direction + building_direction) & 3];
            RS_setPosition(tile_search.hit_rotation->matrix, position);
            result = 1;
        }
    }
    return result;
}

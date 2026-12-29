#include "asteroids/asteroid_field.h"
#include "audio/atmosphere.h"
#include "collision/edge_ray.h"
#include "collision/height_ray.h"
#include "collision/model_ray.h"
#include "collision/tile_ray.h"
#include "graphics/view.h"
#include "physics/physics.h"
#include "tiles/tile_map.h"

// Finds out when something that moves touches a ball: way is how far it goes in the time from 0 to 1. Returns 0 if it doesn't get there in that time. time:
// 0 if it is in the ball already.
int RS_sphereGetHitTime(float &time, const Vec3 &start, const Vec3 &way, const Vec3 &center, float radius)
{
    Vec3 to_center;

    radius *= radius;
    to_center.RS_setDifference(center, start);
    float distance = to_center.RS_lengthSquared(); // squared, as radius is now
    if (distance <= radius) {
        time = 0.0f;
        return 1;
    }

    float speed = way.RS_dot(to_center);
    if (speed >= 0.0f) {
        float way_length = way.RS_lengthSquared();

        distance -= radius;
        float discriminant = speed * speed - distance * way_length; // below 0: it goes past the ball
        if (discriminant >= 0.0f) {
            float excess = distance - speed; // larger than the root of discriminant: it gets there after 1

            if (excess <= 0.0f || excess * excess <= discriminant) {
                time = distance / (speed + RS_sqrt(discriminant));
                return 1;
            }
        }
    }
    return 0;
}

// Looks whether a line hits a ball, and where. If the line starts inside, that only counts if it doesn't lead away from the center, or with RAY_STARTS_INSIDE.
int RS_rayHitsSphere(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *center, const float ball_radius, int flags)
{
    Vec3 to_center;
    float radius_squared = ball_radius * ball_radius;

    to_center.RS_setDifference(*center, *start);
    float distance = to_center.RS_lengthSquared(); // squared
    if (distance <= radius_squared) {
        Vec3 normal;

        if (distance == 0.0f)
            normal.RS_setNegative(*direction);
        else
            normal.RS_setScaled(to_center, -1.0f / RS_sqrt(distance));
        if ((flags & RAY_STARTS_INSIDE) || normal.RS_dot(*direction) <= 0.0f) {
            hit->fraction = 0.0f;
            hit->distance = 0.0f;
            hit->normal_2 = normal;
            hit->normal = hit->normal_2;
            hit->position.RS_setAlong(*center, hit->normal, ball_radius);
            hit->hit_part = HIT_PART_VOLUME | HIT_PART_INSIDE;
            return 1;
        }
        return 0;
    }

    float speed = direction->RS_dot(to_center);
    if (speed >= 0.0f) {
        distance -= radius_squared;
        speed *= length;
        float discriminant = speed * speed - distance * length * length; // below 0: it goes past the ball
        if (discriminant >= 0.0f) {
            float excess = distance - speed; // larger than the root of discriminant: the line ends before the ball

            if (excess <= 0.0f || excess * excess <= discriminant) {
                float fraction = distance / (speed + RS_sqrt(discriminant));
                hit->fraction = fraction;
                hit->distance = fraction * length;
                hit->position.RS_setAlong(*start, *direction, hit->distance);
                hit->normal.RS_setDifference(hit->position, *center);
                RS_vec3Normalize(&hit->normal);
                hit->normal_2 = hit->normal;
                hit->hit_part = HIT_PART_VOLUME;
                return 1;
            }
        }
    }
    return 0;
}

// Looks whether something with a radius that moves along a line hits a ball, and where on the ball. The same as RS_rayHitsSphere with a ball that is larger by
// the radius.
int RS_sweepHitsSphere(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const float radius, const Vec3 *center,
                       float ball_radius, int flags)
{
    Vec3 to_center;
    float reach = radius + ball_radius;
    float reach_squared = reach * reach;

    to_center.RS_setDifference(*center, *start);
    float distance = to_center.RS_lengthSquared(); // squared
    if (distance <= reach_squared) {
        Vec3 normal;

        if (distance == 0.0f)
            normal.RS_setNegative(*direction);
        else
            normal.RS_setScaled(to_center, -1.0f / RS_sqrt(distance));
        if ((flags & RAY_STARTS_INSIDE) || normal.RS_dot(*direction) <= 0.0f) {
            hit->fraction = 0.0f;
            hit->distance = 0.0f;
            hit->normal_2 = normal;
            hit->normal = hit->normal_2;
            hit->position.RS_setAlong(*center, hit->normal, reach - radius);
            hit->hit_part = HIT_PART_VOLUME | HIT_PART_INSIDE;
            return 1;
        }
        return 0;
    }

    distance -= reach_squared;
    float speed = length * direction->RS_dot(to_center);
    if (speed >= 0.0f) {
        float discriminant = speed * speed - distance * length * length; // below 0: it goes past the ball
        if (discriminant >= 0.0f) {
            float excess = distance - speed; // larger than the root of discriminant: the line ends before the ball

            if (excess <= 0.0f || excess * excess <= discriminant) {
                float fraction = distance / (speed + RS_sqrt(discriminant));
                hit->fraction = fraction;
                hit->distance = fraction * length;
                hit->position.RS_setAlong(*start, *direction, hit->distance);
                hit->normal.RS_setDifference(hit->position, *center);
                RS_vec3Normalize(&hit->normal);
                hit->position.RS_setBehind(hit->position, hit->normal, radius); // from its middle to where it touches the ball
                hit->normal_2 = hit->normal;
                hit->hit_part = HIT_PART_VOLUME;
                return 1;
            }
        }
    }
    return 0;
}

// Gets ready for the search along lines on the ground of a level: works out the box around the ground, and lets the search for hits know that there is one.
void RS_landscapeCollideInit()
{
    RS_collideAddTest(RS_rayHitsLandscape, RS_sweepHitsLandscape);

    const LandscapeData *data = current_landscape->data;
    const LandscapeMap *map = data->map;
    float half_cell = (float)(int)(data->grids[0].cell_squares / current_landscape->file->block_size) * (float)(int)data->grids[1].cell_blocks * 0.5f; // in blocks

    // The heights are in steps, from -128 to 127. The box is a little narrower than the map and a little higher than the ground.
    height_search.middle.u.values[0] = map->width * half_cell;
    height_search.middle.u.values[1] = -0.5f;
    height_search.middle.u.values[2] = map->height * half_cell;
    height_search.half_size.u.values[0] = height_search.middle.u.values[0] - height_search.middle.u.values[0] * 0.00001f;
    height_search.half_size.u.values[1] = 127.501274f;
    height_search.half_size.u.values[2] = height_search.middle.u.values[2] - height_search.middle.u.values[2] * 0.00001f;
}

// Whether a line hits the landscape: its ground (RAY_LANDSCAPE), or its water (RAY_WATER). For the search for hits.
int RS_rayHitsLandscape(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    if (!(flags & (RAY_LANDSCAPE | RAY_WATER)))
        return 0;
    if (!(flags & RAY_LANDSCAPE) && current_landscape->data->water_count != 1)
        return 0;

    LandscapeRaySpace *space = current_landscape->ray_space;
    Vec3 block_start;
    Vec3 line;

    fn_8003E978(&block_start, &line, space->world_to_blocks, start, direction);
    line.RS_scale(length);
    if (!RS_landscapeClipLine(&block_start, &line, 0.0f, 0.0f))
        return 0;

    height_search.kind = HIT_KIND_LANDSCAPE;
    height_search.fraction = 1.0f;
    RS_hitListPush(hit, 0);

    int is_hit;
    if ((flags & RAY_WATER) && current_landscape->data->water_count == 1) {
        if (flags & RAY_LANDSCAPE)
            RS_rayHitsGround(&block_start, &line);
        is_hit = RS_rayHitsWater(&block_start, &line, 0.0f);
    } else {
        is_hit = RS_rayHitsGround(&block_start, &line);
    }
    if (is_hit == 0) {
        RS_hitListPop(hit);
        return 0;
    }

    hit->fraction = height_search.first + (height_search.last - height_search.first) * height_search.fraction;
    hit->fraction = hit->fraction >= 0.0f ? hit->fraction : 0.0f;
    height_search.normal.u.values[1] *= 0.125f; // its slopes are for one square, and a block is 8 squares wide
    fn_8003E934(&hit->normal, space->world_to_blocks, &height_search.normal);
    RS_vec3Normalize(&hit->normal);
    hit->distance = hit->fraction * length;
    hit->position.RS_setAlong(*start, *direction, hit->distance);
    hit->position_2 = hit->position;
    hit->normal_2 = hit->normal;
    hit->object_volume = 0.0f;
    hit->part_volume = 0.0f;
    hit->kind = height_search.kind;
    hit->hit_part = HIT_PART_POLYGON;
    hit->room_model = 0;
    hit->object_handle = hit_source.landscape_handle;
    hit->hit_id = 0;
    RS_hitListPop(hit);
    RS_hitListAdd(hit, hit);
    return 1;
}

// Whether something with a radius that moves along a line hits the landscape: RS_rayHitsLandscape for that.
int RS_sweepHitsLandscape(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    if (!(flags & (RAY_LANDSCAPE | RAY_WATER)))
        return 0;
    if (!(flags & RAY_LANDSCAPE) && current_landscape->data->water_count != 1)
        return 0;

    LandscapeRaySpace *space = current_landscape->ray_space;
    Vec3 block_start;
    Vec3 line;

    fn_8003E978(&block_start, &line, space->world_to_blocks, start, direction);
    line.RS_scale(length);

    float block_radius = radius * space->radius_scale;
    float height_radius = radius * space->radius_height_scale;

    if (!RS_landscapeClipLine(&block_start, &line, block_radius, height_radius))
        return 0;

    // The same line in the size of the world, but still along the squares.
    float full_length = length * (height_search.last - height_search.first);
    Vec3 full_start;
    Vec3 full_direction;

    full_start.RS_setProduct(block_start, space->block_scale);
    full_direction.RS_setProduct(line, space->block_scale);
    full_direction.RS_scale(1.0f / full_length);
    height_search.fraction = 1.0f;
    height_search.kind = HIT_KIND_LANDSCAPE;
    RS_hitListPush(hit, 0);

    int is_hit;
    if ((flags & RAY_WATER) && current_landscape->data->water_count == 1) {
        if (flags & RAY_LANDSCAPE)
            RS_sweepHitsGround(&block_start, &line, block_radius, height_radius, &full_start, &full_direction, full_length, radius);
        is_hit = RS_rayHitsWater(&block_start, &line, height_radius);
    } else {
        is_hit = RS_sweepHitsGround(&block_start, &line, block_radius, height_radius, &full_start, &full_direction, full_length, radius);
    }
    if (is_hit) {
        hit->fraction = height_search.first + (height_search.last - height_search.first) * height_search.fraction;
        hit->distance = hit->fraction * length;
        fn_8003E9F8(&hit->position, &hit->normal, &hit->normal_2, space->squares_to_world_matrix, &height_search.position, &height_search.normal,
                    &height_search.up);
        hit->position_2.RS_setAlong(hit->position, hit->normal_2, radius);
        hit->object_volume = 0.0f;
        hit->part_volume = 0.0f;
        hit->kind = height_search.kind;
        hit->hit_part = height_search.part;
        hit->room_model = 0;
        hit->object_handle = hit_source.landscape_handle;
        hit->hit_id = 0;
        RS_hitListPop(hit);
        RS_hitListAdd(hit, hit);
        return 1;
    }
    RS_hitListPop(hit);
    return 0;
}

// How high the ground of the landscape is at a place, and its normal there; normal may be 0. Returns 0 if the level has no landscape.
int RS_landscapeSampleHeight(float x, float z, float *height, Vec3 *normal)
{
    if (!current_landscape)
        return 0;

    LandscapeRaySpace *space = current_landscape->ray_space;
    Vec3 place;
    HeightWalk walk;

    place.RS_set(x, 0.0f, z);
    PSMTXMultVec(&place, space->world_to_blocks, &place);
    walk.x = place.u.values[0];
    walk.z = place.u.values[2];
    RS_heightWalkFindSquare(&walk);

    float first_height;
    float right_height;
    float below_height;
    float last_height;

    RS_groundSquareGetHeights(&walk, walk.corner, walk.column, walk.row, &first_height, &right_height, &below_height, &last_height);

    // The square is two triangles. The slopes: how much lower the ground is one square to the right, and one below.
    float part_x = walk.level_x - (float)walk.column;
    float part_z = walk.level_z - (float)(short)(walk.row + 1);
    float ground;
    float slope_x;
    float slope_z;
    float base;

    if (part_x + part_z < 0.0f) {
        slope_z = first_height - below_height;
        slope_x = first_height - right_height;
        base = below_height;
    } else {
        slope_x = below_height - last_height;
        slope_z = right_height - last_height;
        base = below_height;
    }
    ground = base - (slope_x * part_x + slope_z * part_z);

    float size = (float)(short)(1 << walk.level);

    // In squares, not in blocks: the map is probably never tilted, so that only the height counts for the height in the world.
    place.RS_set(walk.level_x * size, ground, walk.level_z * size);

    const Vec3 *axis = (const Vec3 *)space->blocks_to_world[1];
    *height = axis->RS_dot(place) + space->blocks_to_world[1][3];
    if (normal) {
        normal->RS_set(slope_x, size * 0.125f, slope_z);
        fn_8003E934(normal, space->world_to_blocks, normal);
        RS_vec3Normalize(normal);
    }
    return 1;
}

// How high the ground of the landscape is at a place, and its water there; where there is no water both heights are the same. The normals may be 0.
// Returns 0 if the level has no landscape.
int RS_landscapeGetHeights(float x, float z, float *ground_height, float *water_height, Vec3 *ground_normal, Vec3 *water_normal)
{
    if (!current_landscape)
        return 0;

    LandscapeData *data = current_landscape->data;
    Vec3 place;
    HeightWalk walk;

    place.RS_set(x, 0.0f, z);
    PSMTXMultVec(&place, data->grids[0].world_to_map, &place);

    float blocks = (float)(int)(data->grids[0].cell_squares / current_landscape->file->block_size);
    walk.x = place.u.values[0] *= blocks;
    walk.z = place.u.values[2] *= blocks;
    RS_heightWalkFindSquare(&walk);

    float height;
    float right_height;
    float below_height;
    float last_height;

    RS_groundSquareGetHeights(&walk, walk.corner, walk.column, walk.row, &height, &right_height, &below_height, &last_height);

    // The square is two triangles. The slopes: how much lower the ground is one square to the right, and one below.
    float base;
    float slope_x;
    float slope_z;
    float part_x = walk.level_x - (float)walk.column;
    float part_z = walk.level_z - (float)(short)(walk.row + 1);

    if (part_x + part_z < 0.0f) {
        slope_x = height - right_height;
        slope_z = height - below_height;
        base = below_height;
    } else {
        slope_x = below_height - last_height;
        slope_z = right_height - last_height;
        base = below_height;
    }
    float ground = base - (slope_x * part_x + slope_z * part_z);

    *ground_height = ground * data->height_range * (1.0f / 256.0f) + data->corner.u.values[1];
    if (ground_normal) {
        ground_normal->u.values[0] = slope_x * data->height_range * (1.0f / 256.0f);
        ground_normal->u.values[1] = (float)(short)(1 << walk.level) * data->corner_distance;
        ground_normal->u.values[2] = slope_z * data->height_range * (1.0f / 256.0f);
        RS_vec3Normalize(ground_normal);
    }

    *water_height = *ground_height;
    if (water_normal)
        *water_normal = y_vector;
    if (data->water_count) {
        unsigned char shift = 7 - walk.level; // to the cells of the map
        int column = walk.column >> shift;
        int row = walk.row >> shift;
        const LandscapeMap *map = data->map;

        // BUG: the ground is not compared with the height of the water, but with the fraction that the last search along a line has left in height_search.
        if (column >= 0 && row >= 0 && column < map->width && row < map->height && data->water->RS_isInCell(column, row)
            && ground < height_search.fraction)
            *water_height = data->water->height * data->height_range * (1.0f / 256.0f) + data->corner.u.values[1];
    }
    return 1;
}

// Cuts off the parts of a line that are outside of the box around the ground: start and line become what is left. Returns 0 if that is nothing. For
// something with a radius the box is that much narrower, and higher by height_radius.
int RS_landscapeClipLine(Vec3 *start, Vec3 *line, float radius, float height_radius)
{
    float half_size[3];

    half_size[0] = height_search.half_size.u.values[0] - radius;
    half_size[1] = height_search.half_size.u.values[1] + height_radius;
    half_size[2] = height_search.half_size.u.values[2] - radius;
    height_search.first = 0.0f;
    height_search.last = 1.0f;

    for (int i = 0; i < 3; i++)
        if (!RS_clipLine(height_search.first, height_search.last, start->u.values[i] - height_search.middle.u.values[i], line->u.values[i], half_size[i]))
            return 0;

    if (height_search.first > 0.0f)
        start->RS_setAlong(*start, *line, height_search.first);
    if (height_search.first > 0.0f || height_search.last < 1.0f)
        line->RS_scaleBy(height_search.last - height_search.first);
    return 1;
}

// Whether a line that goes down hits the water of the landscape before it hits the ground. Returns whether it hits one of them.
int RS_rayHitsWater(const Vec3 *start, const Vec3 *line, float radius)
{
    LandscapeData *data = current_landscape->data;
    const LandscapeWater *water = data->water;

    if (line->u.values[1] < 0.0f && start->u.values[1] >= water->lowest_start) {
        float way = water->height + radius - start->u.values[1];
        float t = way < 0.0f ? way / line->u.values[1] : 0.0f;

        if (t < 1.0f) {
            float scale = data->grids[0].cell_size * data->grids[1].scale;
            float x = scale * (t * line->u.values[0] + start->u.values[0]);
            float z = scale * (t * line->u.values[2] + start->u.values[2]);

            if (water->RS_isInCell((short)x, (short)z) && t < height_search.fraction) {
                height_search.fraction = t;
                height_search.normal = y_vector;
                height_search.up = y_vector;
                height_search.kind = HIT_KIND_WATER;
                if (radius > 0.0f) {
                    if (t == 0.0f)
                        height_search.part = HIT_PART_POLYGON | HIT_PART_INSIDE;
                    else
                        height_search.part = HIT_PART_POLYGON;

                    Vec3 place;
                    place.RS_set(x, water->height, z);
                    PSMTXMultVec(&height_search.position, data->grids[1].map_to_world, &place);
                    height_search.position.RS_subtract(data->corner);
                }
                return 1;
            }
        }
    }
    return height_search.fraction < 1.0f;
}

// Whether a line hits the ground of the landscape. It goes from block to block, and looks into those that it might hit (RS_rayHitsGroundBlock).
int RS_rayHitsGround(const Vec3 *start, const Vec3 *line)
{
    HeightWalk walk;

    height_search.goes_right = line->u.values[0] >= 0.0f;
    height_search.goes_down = line->u.values[2] >= 0.0f;
    height_search.side_x = HEIGHT_SIDE_RIGHT - height_search.goes_right * 2;
    height_search.side_z = HEIGHT_SIDE_BOTTOM - height_search.goes_down * 2;
    walk.x = start->u.values[0];
    walk.z = start->u.values[2];
    walk.y = start->u.values[1];
    walk.way_x = line->u.values[0];
    walk.way_z = line->u.values[2];
    walk.way_y = line->u.values[1];
    walk.step_x = RS_getHeightStep(walk.way_x);
    walk.step_z = RS_getHeightStep(walk.way_z);
    walk.step_x_height = walk.way_y * walk.step_x;
    walk.step_z_height = walk.way_y * walk.step_z;
    walk.t = 0.0f;
    walk.height = walk.y;
    walk.side = HEIGHT_NO_SIDE;
    walk.level = 255; // none yet
    RS_heightWalkFindBlock(&walk, height_search.goes_right ? 1 : 0, height_search.goes_down ? 1 : 0, 0);

    for (;;) {
        while (walk.next_x <= walk.next_z) {
            walk.low = walk.next_x_height <= walk.height ? walk.next_x_height : walk.height;
            walk.high = walk.next_x_height >= walk.height ? walk.next_x_height : walk.height;
            if (RS_rayHitsGroundBlock(&walk))
                return 1;
            if (!RS_rayNextGroundBlock(&walk, &walk.next_x, &walk.next_x_height, &walk.column, walk.level_step_x, walk.level_step_x_height,
                    walk.end_column, height_search.goes_right * 2 - 1, walk.column_step, walk.wrap_cell_column, walk.column_step_wrap, height_search.side_x))
                return 0;
        }
        while (walk.next_z <= walk.next_x) {
            walk.low = walk.next_z_height <= walk.height ? walk.next_z_height : walk.height;
            walk.high = walk.next_z_height >= walk.height ? walk.next_z_height : walk.height;
            if (RS_rayHitsGroundBlock(&walk))
                return 1;
            if (!RS_rayNextGroundBlock(&walk, &walk.next_z, &walk.next_z_height, &walk.row, walk.level_step_z, walk.level_step_z_height,
                    walk.end_row, height_search.goes_down * 2 - 1, walk.row_step, walk.wrap_cell_row, walk.row_step_wrap, height_search.side_z))
                return 0;
        }
    }
}

// Whether a line hits the ground in the block that it is in. It goes from square to square, and looks at those that lie in a cell of the map which is neither
// too low nor too high.
int RS_rayHitsGroundBlock(HeightWalk *blocks)
{
    HeightWalk squares;
    unsigned char shift = 7 - blocks->level; // to the cells of the map
    int count = current_landscape->file->block_size;
    const LandscapeMap *map = current_landscape->data->map;
    float size = (float)count;

    squares.t = blocks->t;
    squares.height = blocks->height;
    squares.level_x = blocks->level_x * size;
    squares.level_z = blocks->level_z * size;
    squares.level_way_x = blocks->level_way_x * size;
    squares.level_way_z = blocks->level_way_z * size;
    squares.level_step_x = blocks->level_step_x / size;
    squares.level_step_z = blocks->level_step_z / size;
    squares.level_step_x_height = blocks->level_step_x_height / size;
    squares.level_step_z_height = blocks->level_step_z_height / size;
    int first_column = blocks->column * count;
    int first_row = blocks->row * count;
    squares.side = blocks->side;
    squares.column = (short)(squares.level_way_x * squares.t + squares.level_x);
    squares.row = (short)(squares.level_way_z * squares.t + squares.level_z);

    // The first square: in this block, even if the numbers are not exact.
    short column = first_column; // these two are the cell of the map later on
    short row = first_row;
    int right = column + count;

    squares.column = RS_clampSquare(squares.column, column, right - 1);

    int bottom = row + count;
    squares.row = RS_clampSquare(squares.row, row, bottom - 1);

    int goes_right = height_search.goes_right;
    int end_column = column - 1;

    if (goes_right)
        end_column = right;
    squares.end_column = end_column;

    int goes_down = height_search.goes_down;
    int end_row = row - 1;

    if (goes_down)
        end_row = bottom;
    squares.end_row = end_row;
    squares.level = blocks->level;
    squares.corner = blocks->corner + (squares.column - first_column) * blocks->next_column + (squares.row - first_row) * blocks->next_row;
    squares.next_x = RS_abs((float)(squares.column + goes_right) - squares.level_x) * squares.level_step_x;
    squares.next_z = RS_abs((float)(squares.row + goes_down) - squares.level_z) * squares.level_step_z;
    squares.next_x_height = blocks->way_y * squares.next_x + blocks->y;
    squares.next_z_height = blocks->way_y * squares.next_z + blocks->y;

    const LandscapeCellHeights *cell;

    for (;;) {
        while (squares.next_x <= squares.next_z) {
            column = squares.column >> shift;
            row = squares.row >> shift;

            squares.low = squares.next_x_height <= squares.height ? squares.next_x_height : squares.height;
            squares.high = squares.next_x_height >= squares.height ? squares.next_x_height : squares.height;

            cell = map->RS_getHeights(map->width, 1, column, row);

            if (RS_maxPlain(squares.low, (float)cell->low) <= RS_minPlain(squares.high, (float)cell->high)
                && RS_rayHitsGroundSquare(&squares, blocks, squares.next_x, squares.next_x_height, height_search.side_x))
                return 1;
            if (!RS_rayNextGroundSquare(&squares, &squares.next_x, &squares.next_x_height, &squares.column, squares.level_step_x,
                                        squares.level_step_x_height, squares.end_column, height_search.goes_right * 2 - 1, blocks->column_way, height_search.side_x))
                return 0;
        }
        while (squares.next_z <= squares.next_x) {
            column = squares.column >> shift;
            row = squares.row >> shift;

            squares.low = squares.next_z_height <= squares.height ? squares.next_z_height : squares.height;
            squares.high = squares.next_z_height >= squares.height ? squares.next_z_height : squares.height;

            cell = map->RS_getHeights(map->width, 1, column, row);

            if (RS_maxPlain(squares.low, (float)cell->low) <= RS_minPlain(squares.high, (float)cell->high)
                && RS_rayHitsGroundSquare(&squares, blocks, squares.next_z, squares.next_z_height, height_search.side_z))
                return 1;
            if (!RS_rayNextGroundSquare(&squares, &squares.next_z, &squares.next_z_height, &squares.row, squares.level_step_z,
                                        squares.level_step_z_height, squares.end_row, height_search.goes_down * 2 - 1, blocks->row_way, height_search.side_z))
                return 0;
        }
    }
}

// Whether a line hits one square of the ground: two triangles, which meet in the diagonal from the right corner to the one below. It depends on where the
// line comes in and where it leaves which of them it can hit: it hits one if it is under the ground where it crosses the diagonal, or where it leaves.
// normal gets the slopes of that one. side: where it gets into the next square, so that is the opposite of the side that it leaves by; t and height: how
// far it is there, and how high.
int RS_rayHitsGroundSquare(HeightWalk *squares, HeightWalk *blocks, float t, float height, unsigned short side)
{
    float first_height;
    float right_height;
    float below_height;
    float last_height;

    RS_groundSquareGetHeights(blocks, squares->corner, squares->column, squares->row, &first_height, &right_height, &below_height, &last_height);

    float highest_below = below_height >= last_height ? below_height : last_height;
    float highest = first_height >= right_height ? first_height : right_height;

    highest = highest >= highest_below ? highest : highest_below;
    if (squares->low >= highest)
        return 0;

    float column = (float)squares->column;
    float row = (float)squares->row;
    float fraction = 0.0f;
    Vec3 normal;

    // It starts in the square: then it counts as coming in by a side of the triangle that it starts in, one that it doesn't leave by. That is the left or
    // the top one in the first triangle, and the right or the bottom one in the second.
    if (squares->side == HEIGHT_NO_SIDE) {
        if (squares->level_x + squares->level_z < column + 1.0f + row) {
            squares->side = squares->next_x <= squares->next_z ? 1 - height_search.goes_right : height_search.goes_down;
        } else {
            squares->side = squares->next_x <= squares->next_z ? height_search.goes_right + 2 : 3 - height_search.goes_down;
        }
    }

    switch (squares->side) {
    case HEIGHT_SIDE_LEFT:
        if (side == HEIGHT_SIDE_BOTTOM) {
            if (RS_rayIsUnderSquareSide(first_height, right_height, column, squares->level_x, squares->level_way_x, t, height)) {
                normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else if (RS_rayIsUnderSquareDiagonal(squares, blocks, right_height, below_height, column, row)) {
            normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
            fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
        } else if (side == HEIGHT_SIDE_LEFT) {
            if (RS_rayIsUnderSquareSide(right_height, last_height, row, squares->level_z, squares->level_way_z, t, height)) {
                normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else {
            if (RS_rayIsUnderSquareSide(below_height, last_height, column, squares->level_x, squares->level_way_x, t, height)) {
                normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        }
        break;
    case HEIGHT_SIDE_TOP:
        if (side == HEIGHT_SIDE_RIGHT) {
            if (RS_rayIsUnderSquareSide(first_height, below_height, row, squares->level_z, squares->level_way_z, t, height)) {
                normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else if (RS_rayIsUnderSquareDiagonal(squares, blocks, right_height, below_height, column, row)) {
            normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
            fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
        } else if (side == HEIGHT_SIDE_TOP) {
            if (RS_rayIsUnderSquareSide(below_height, last_height, column, squares->level_x, squares->level_way_x, t, height)) {
                normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else {
            if (RS_rayIsUnderSquareSide(right_height, last_height, row, squares->level_z, squares->level_way_z, t, height)) {
                normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        }
        break;
    case HEIGHT_SIDE_RIGHT:
        if (side == HEIGHT_SIDE_TOP) {
            if (RS_rayIsUnderSquareSide(below_height, last_height, column, squares->level_x, squares->level_way_x, t, height)) {
                normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else if (RS_rayIsUnderSquareDiagonal(squares, blocks, right_height, below_height, column, row)) {
            normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
            fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
        } else if (side == HEIGHT_SIDE_RIGHT) {
            if (RS_rayIsUnderSquareSide(first_height, below_height, row, squares->level_z, squares->level_way_z, t, height)) {
                normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else {
            if (RS_rayIsUnderSquareSide(first_height, right_height, column, squares->level_x, squares->level_way_x, t, height)) {
                normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        }
        break;
    case HEIGHT_SIDE_BOTTOM:
        if (side == HEIGHT_SIDE_LEFT) {
            if (RS_rayIsUnderSquareSide(right_height, last_height, row, squares->level_z, squares->level_way_z, t, height)) {
                normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else if (RS_rayIsUnderSquareDiagonal(squares, blocks, right_height, below_height, column, row)) {
            normal.RS_set(below_height - last_height, 1.0f, right_height - last_height);
            fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
        } else if (side == HEIGHT_SIDE_BOTTOM) {
            if (RS_rayIsUnderSquareSide(first_height, right_height, column, squares->level_x, squares->level_way_x, t, height)) {
                normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        } else {
            if (RS_rayIsUnderSquareSide(first_height, below_height, row, squares->level_z, squares->level_way_z, t, height)) {
                normal.RS_set(first_height - right_height, 1.0f, first_height - below_height);
                fraction = RS_rayMeetsTrianglePlane(squares, blocks, below_height, normal.u.values[0], normal.u.values[2], column, row);
            } else {
                return 0;
            }
        }
        break;
    }
    if (fraction >= 1.0f)
        return 0;
    normal.u.values[1] = (float)(1 << blocks->level);
    height_search.fraction = fraction;
    height_search.normal = normal;
    return 1;
}

// Whether something with a radius that moves along a line hits the ground of the landscape: RS_rayHitsGround for that. As it can hit something before the line gets
// there, and behind the end of the line, the search begins earlier and goes on for longer. full_start and full_line: the same line in the size of the world.
int RS_sweepHitsGround(const Vec3 *start, const Vec3 *line, float radius, float height_radius, const Vec3 *full_start, const Vec3 *full_line,
                       float length, float full_radius)
{
    HeightWalk walk;

    height_search.goes_right = line->u.values[0] >= 0.0f;
    height_search.goes_down = line->u.values[2] >= 0.0f;
    height_search.side_x = HEIGHT_SIDE_RIGHT - height_search.goes_right * 2;
    height_search.side_z = HEIGHT_SIDE_BOTTOM - height_search.goes_down * 2;
    walk.start = full_start;
    walk.line = full_line;
    walk.length = length;
    walk.radius = full_radius;
    walk.radius_x = radius;
    walk.x = start->u.values[0];
    walk.z = start->u.values[2];
    walk.y = start->u.values[1];
    walk.way_x = line->u.values[0];
    walk.way_z = line->u.values[2];
    walk.way_y = line->u.values[1];
    walk.radius_y = height_radius;
    if (RS_abs(walk.way_x) < 1e-16f)
        walk.way_x = 1e-16f;
    if (RS_abs(walk.way_z) < 1e-16f)
        walk.way_z = 1e-16f;
    walk.step_x = 1.0f / RS_abs(walk.way_x);
    walk.step_z = 1.0f / RS_abs(walk.way_z);
    walk.is_along_x = walk.step_x <= walk.step_z;
    walk.step_x_height = walk.way_y * walk.step_x;
    walk.step_z_height = walk.way_y * walk.step_z;
    walk.reach_x = walk.radius_x * walk.step_x;
    walk.reach_z = walk.radius_x * walk.step_z;

    float reach = walk.is_along_x ? walk.reach_x : walk.reach_z;

    walk.last_x = walk.reach_x + 1.0f;
    walk.last_z = walk.reach_z + 1.0f;

    float size = RS_sqrt(walk.way_x * walk.way_x + walk.way_z * walk.way_z);

    walk.radius_y = RS_sqrt(full_line->u.values[0] * full_line->u.values[0] + full_line->u.values[2] * full_line->u.values[2]) >= 1e-20f
        ? height_radius / RS_sqrt(full_line->u.values[0] * full_line->u.values[0] + full_line->u.values[2] * full_line->u.values[2])
        : height_radius * 1e20f; // larger, the steeper the line is
    walk.radius_z = reach * size;
    if (walk.is_along_x)
        walk.z -= (float)(height_search.goes_down * 2 - 1) * walk.radius_z;
    else
        walk.x -= (float)(height_search.goes_right * 2 - 1) * walk.radius_z;
    walk.t = -reach;
    walk.height = walk.y - reach * walk.way_y;
    walk.side = HEIGHT_NO_SIDE;
    walk.level = 255; // none yet
    RS_heightWalkFindBlock(&walk, height_search.goes_right ? 1 : 0, height_search.goes_down ? 1 : 0, 1);

    for (;;) {
        while (walk.next_x <= walk.next_z) {
            walk.low = (walk.next_x_height <= walk.height ? walk.next_x_height : walk.height) - walk.radius_y;
            walk.high = (walk.next_x_height >= walk.height ? walk.next_x_height : walk.height) + walk.radius_y;
            RS_sweepHitsGroundBlock(&walk);
            if (!RS_sweepNextGroundBlock(&walk, &walk.next_x, &walk.next_x_height, &walk.column, walk.level_step_x, walk.level_step_x_height,
                                         walk.last_x, walk.end_column, height_search.goes_right * 2 - 1, walk.column_step, walk.wrap_cell_column,
                                             walk.column_step_wrap, height_search.side_x))
                return height_search.fraction < 1.0f;
        }
        while (walk.next_z <= walk.next_x) {
            walk.low = (walk.next_z_height <= walk.height ? walk.next_z_height : walk.height) - walk.radius_y;
            walk.high = (walk.next_z_height >= walk.height ? walk.next_z_height : walk.height) + walk.radius_y;
            RS_sweepHitsGroundBlock(&walk);
            if (!RS_sweepNextGroundBlock(&walk, &walk.next_z, &walk.next_z_height, &walk.row, walk.level_step_z, walk.level_step_z_height,
                                         walk.last_z, walk.end_row, height_search.goes_down * 2 - 1, walk.row_step, walk.wrap_cell_row, walk.row_step_wrap,
                                             height_search.side_z))
                return height_search.fraction < 1.0f;
        }
    }
}

// Looks for what something with a radius hits in the block that the line is in: RS_rayHitsGroundBlock for that. Whenever the line gets to the next side of a square, it
// goes along that side as far as the radius reaches (RS_sweepHitsGroundRow).
void RS_sweepHitsGroundBlock(HeightWalk *blocks)
{
    HeightWalk squares;
    unsigned char count = current_landscape->file->block_size;
    const LandscapeMap *map = current_landscape->data->map;
    float size = (float)(int)count;
    unsigned char shift = 7 - blocks->level; // to the cells of the map

    squares.t = blocks->t;
    squares.height = blocks->height;
    squares.level_step_x = blocks->level_step_x / size;
    squares.level_step_z = blocks->level_step_z / size;
    squares.level_step_x_height = blocks->level_step_x_height / size;
    squares.level_step_z_height = blocks->level_step_z_height / size;
    squares.level_x = blocks->level_x * size;
    squares.level_z = blocks->level_z * size;
    squares.level_way_x = blocks->level_way_x * size;
    squares.level_way_z = blocks->level_way_z * size;
    squares.level_radius_x = blocks->level_radius_x * size;
    squares.level_radius_z = blocks->level_radius_z * size;
    squares.side = blocks->side != HEIGHT_NO_SIDE ? blocks->side : blocks->is_along_x ? height_search.side_x : height_search.side_z;

    int first_column = blocks->column * count;
    int first_row = blocks->row * count;
    short column = first_column; // these two are the cell of the map later on
    short row = first_row;
    int right = column + count;

    squares.column = (short)(squares.level_way_x * squares.t + squares.level_x);
    squares.row = (short)(squares.level_way_z * squares.t + squares.level_z);
    squares.column = RS_clampSquare(squares.column, column, right - 1);

    int bottom = row + count;
    squares.row = RS_clampSquare(squares.row, row, bottom - 1);

    int goes_right = height_search.goes_right;
    int end_column = column - 1;

    if (goes_right)
        end_column = right;
    squares.end_column = end_column;

    int goes_down = height_search.goes_down;
    int end_row = row - 1;

    if (goes_down)
        end_row = bottom;
    squares.end_row = end_row;
    squares.level = blocks->level;
    squares.corner = blocks->corner + (squares.column - first_column) * blocks->next_column + (squares.row - first_row) * blocks->next_row;
    squares.next_x = ((float)(squares.column + goes_right) - squares.level_x) * (float)(goes_right * 2 - 1) * squares.level_step_x;
    squares.next_z = ((float)(squares.row + goes_down) - squares.level_z) * (float)(goes_down * 2 - 1) * squares.level_step_z;
    squares.next_x_height = blocks->way_y * squares.next_x + blocks->y;
    squares.next_z_height = blocks->way_y * squares.next_z + blocks->y;

    const LandscapeCellHeights *cell;

    for (;;) {
        column = squares.column >> shift;
        row = squares.row >> shift;

        if (column >= 0 && row >= 0 && column < map->width && row < map->height) {
            cell = &map->heights[column + row * map->width];

            if (blocks->is_along_x && squares.side == height_search.side_x) {
                squares.low = (squares.next_x_height <= squares.height ? squares.next_x_height : squares.height) - blocks->radius_y;
                squares.high = (squares.next_x_height >= squares.height ? squares.next_x_height : squares.height) + blocks->radius_y;
                if (RS_maxPlain(squares.low, (float)cell->low) <= RS_minPlain(squares.high, (float)cell->high))
                    RS_sweepHitsGroundRow(&squares, blocks, squares.next_x, squares.level_z, squares.level_way_z, squares.row,
                                          height_search.goes_down * 2 - 1, blocks->row, blocks->end_row, blocks->row_way, blocks->wrap_cell_row,
                                              blocks->row_step_wrap, count);
            }
            if (!blocks->is_along_x && squares.side == height_search.side_z) {
                squares.low = (squares.next_z_height <= squares.height ? squares.next_z_height : squares.height) - blocks->radius_y;
                squares.high = (squares.next_z_height >= squares.height ? squares.next_z_height : squares.height) + blocks->radius_y;
                if (RS_maxPlain(squares.low, (float)cell->low) <= RS_minPlain(squares.high, (float)cell->high))
                    RS_sweepHitsGroundRow(&squares, blocks, squares.next_z, squares.level_x, squares.level_way_x, squares.column,
                                          height_search.goes_right * 2 - 1, blocks->column, blocks->end_column, blocks->column_way, blocks->wrap_cell_column,
                                              blocks->column_step_wrap, count);
            }
        }
        if (squares.next_x <= squares.next_z) {
            if (!RS_sweepNextGroundSquare(&squares, &squares.next_x, &squares.next_x_height, &squares.column, squares.level_step_x,
                                          squares.level_step_x_height, blocks->last_x, squares.end_column, height_search.goes_right * 2 - 1, blocks->column_way,
                                              height_search.side_x))
                return;
        } else {
            if (!RS_sweepNextGroundSquare(&squares, &squares.next_z, &squares.next_z_height, &squares.row, squares.level_step_z,
                                          squares.level_step_z_height, blocks->last_z, squares.end_row, height_search.goes_down * 2 - 1, blocks->row_way,
                                              height_search.side_z))
                return;
        }
    }
}

static inline const GroundHit *RS_getHitPointer(const GroundHit &hit) { return &hit; }

// Keeps a hit if it is nearer than the one that was found so far: then the search can end earlier.
static inline void RS_keepNearer(HeightWalk *blocks, const GroundHit *hit)
{
    if (hit->fraction < height_search.fraction) {
        height_search.fraction = hit->fraction;
        height_search.part = hit->hit_part;
        height_search.normal = hit->normal;
        height_search.up = hit->normal_2;
        height_search.position = hit->position;
        blocks->last_x = height_search.fraction + blocks->reach_x;
        blocks->last_z = height_search.fraction + blocks->reach_z;
    }
}

// Whether it hits one square. low: the lowest place that it gets to there. corner: the height at the first corner.
static inline void RS_testSquare(HeightWalk *blocks, const short *corner, int column, int row, float low)
{
    int next_column = blocks->next_column;
    int next_row;

    if (column == blocks->wrap_column)
        next_column += blocks->next_column_wrap;
    next_row = blocks->next_row;
    if (row == blocks->wrap_row)
        next_row += blocks->next_row_wrap;

    float height = corner[0] * (1.0f / 256.0f); // these four: in steps
    float right_height = corner[next_column] * (1.0f / 256.0f);
    float below_height = corner[next_row] * (1.0f / 256.0f);
    float last_height = corner[next_column + next_row] * (1.0f / 256.0f);

    if (low < RS_getHighest(height, right_height, below_height, last_height)) {
        const LandscapeData *data = current_landscape->data;
        float size = (float)(short)(1 << blocks->level) * data->corner_distance;
        GroundHit hit;

        // Once more: height_range is what 256 steps are in the world.
        float height_part = height * (1.0f / 256.0f);
        float right_height_part = right_height * (1.0f / 256.0f);
        float below_height_part = below_height * (1.0f / 256.0f);
        last_height *= 1.0f / 256.0f;
        if (RS_sweepHitsGroundSquare(&hit, blocks->start, blocks->line, blocks->length, blocks->radius, (float)(short)column * size,
                                     (float)(short)row * size, size, height_part * data->height_range, right_height_part * data->height_range,
                                     below_height_part * data->height_range, last_height * data->height_range))
            RS_keepNearer(blocks, RS_getHitPointer(hit));
    }
}

// Looks at the squares next to each other in one column or row that something with a radius can hit when the line gets to the next one. They can be in more
// than one block. place: the number of the first one, way: 1 or -1, block: which block it is in. t, start and line: where the line is in the direction of the
// column. step and wrap: how far it is from square to square, and what is added at the block wrap_block, in heights. count: how many squares wide a block is.
void RS_sweepHitsGroundRow(HeightWalk *squares, HeightWalk *blocks, float t, float start, float line, short place, short way, short block,
                           int end_block, short step, int wrap_block, int wrap, unsigned char count)
{
    float low = squares->low;
    short last = way + (short)((float)way * 2.0f * squares->level_radius_z + (t * line + start));
    short stop = way > 0 ? (block * count + count <= last ? block * count + count : last)
                         : (block * count - 1 >= last ? block * count - 1 : last);
    const short *corner = squares->corner;

    for (;;) {
        short column = blocks->is_along_x ? squares->column : place;

        RS_testSquare(blocks, corner, column, blocks->is_along_x ? place : squares->row, low);
        place += way;
        corner += step;
        if (place != stop)
            continue;

        if (stop == last)
            return;
        stop = way > 0 ? (stop + count <= last ? stop + count : last) : (stop - count >= last ? stop - count : last);
        block += way;
        if (block == wrap_block)
            corner += wrap;
        if (block == end_block)
            return;
    }
}

// Whether something with a radius that moves along a line hits a square of the ground, and where: the two triangles of the square, which meet in the diagonal
// from the right corner to the one below, and their edges and corners. Of two hits the nearer one counts. All of it is in the size of the world, but along the
// squares: x and z are where the first corner is, and size is how wide the square is.
int RS_sweepHitsGroundSquare(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, float x, float z, float size,
                             float height, float right_height, float below_height, float last_height)
{
    GroundHit hits[2]; // for each triangle
    Vec3 points[3];
    Vec3 normal;
    Vec3 side;
    Vec3 other_side;
    unsigned char parts[2]; // HIT_PART_...
    unsigned int edges;
    int is_hit[2];

    side.RS_set(size, right_height - height, 0.0f);
    other_side.RS_set(0.0f, below_height - height, size);
    RS_vec3CrossNormalized(&normal, &other_side, &side);
    float cosine = direction->RS_dot(normal);
    points[0].RS_set(x, height, z);
    is_hit[0] = 0;
    parts[0] = RS_sweepHitsPlane(&hits[0], start, direction, length, radius, cosine, &points[0], &normal);
    if (parts[0]) {
        points[1].RS_set(x + size, right_height, z);
        points[2].RS_set(x, below_height, z + size);

        edges = RS_triangleGetOutsideEdges(&hits[0].position, points, &normal);
        if (!edges) {
            hits[0].normal = normal;
            hits[0].normal_2 = normal;
            hits[0].hit_part = parts[0];
            is_hit[0] = 1;
        } else {
            parts[0] = RS_sweepHitsTriangleEdges(&hits[0], start, direction, length, radius, edges, points, &normal);
            switch (parts[0]) {
            case 0:
                break;
            case HIT_PART_EDGE:
            case HIT_PART_CORNER:
            case HIT_PART_EDGE | HIT_PART_INSIDE:
            case HIT_PART_CORNER | HIT_PART_INSIDE:
                hits[0].hit_part = parts[0];
                hits[0].fraction = hits[0].distance / length;
                hits[0].normal = normal;
                hits[0].normal_2 = normal;
                hits[0].position_2.RS_setAlong(*start, *direction, hits[0].distance);
                is_hit[0] = 1;
                if (parts[0] == HIT_PART_EDGE || parts[0] == HIT_PART_CORNER) {
                    hits[0].normal_2.RS_setDifference(hits[0].position_2, hits[0].position);
                    RS_vec3Normalize(&hits[0].normal_2);
                } else if (parts[0] == (HIT_PART_EDGE | HIT_PART_INSIDE) || parts[0] == (HIT_PART_CORNER | HIT_PART_INSIDE)) {
                    hits[0].normal_2.RS_setDifference(*start, hits[0].position);
                    RS_vec3Normalize(&hits[0].normal_2);
                    hits[0].distance = 0.0f;
                    hits[0].fraction = 0.0f;
                }
                break;
            }
        }
    }

    const float whole = length;

    is_hit[1] = 0;
    if (is_hit[0])
        length = whole * hits[0].fraction;
    if (length > 0.0f) {
        side.RS_set(0.0f, last_height - right_height, size);
        other_side.RS_set(-size, below_height - last_height, 0.0f);
        RS_vec3CrossNormalized(&normal, &other_side, &side);
        cosine = direction->RS_dot(normal);
        points[0].RS_set(x + size, right_height, z);
        parts[1] = RS_sweepHitsPlane(&hits[1], start, direction, length, radius, cosine, &points[0], &normal);
        if (parts[1]) {
            points[1].RS_set(x + size, last_height, z + size);
            points[2].RS_set(x, below_height, z + size);
            edges = RS_triangleGetOutsideEdges(&hits[1].position, points, &normal);
            if (!edges) {
                hits[1].fraction = hits[1].distance / whole;
                hits[1].normal = normal;
                hits[1].normal_2 = normal;
                hits[1].hit_part = parts[1];
                is_hit[1] = 1;
            } else {
                parts[1] = RS_sweepHitsTriangleEdges(&hits[1], start, direction, length, radius, edges, points, &normal);
                switch (parts[1]) {
                case 0:
                    break;
                case HIT_PART_EDGE:
                case HIT_PART_CORNER:
                case HIT_PART_EDGE | HIT_PART_INSIDE:
                case HIT_PART_CORNER | HIT_PART_INSIDE:
                    hits[1].hit_part = parts[1];
                    hits[1].fraction = hits[1].distance / whole;
                    hits[1].normal = normal;
                    hits[1].normal_2 = normal;
                    hits[1].position_2.RS_setAlong(*start, *direction, hits[1].distance);
                    is_hit[1] = 1;
                    if (parts[1] == HIT_PART_EDGE || parts[1] == HIT_PART_CORNER) {
                        hits[1].normal_2.RS_setDifference(hits[1].position_2, hits[1].position);
                        RS_vec3Normalize(&hits[1].normal_2);
                    } else if (parts[1] == (HIT_PART_EDGE | HIT_PART_INSIDE) || parts[1] == (HIT_PART_CORNER | HIT_PART_INSIDE)) {
                        hits[1].normal_2.RS_setDifference(*start, hits[1].position);
                        RS_vec3Normalize(&hits[1].normal_2);
                        hits[1].distance = 0.0f;
                        hits[1].fraction = 0.0f;
                    }
                    break;
                }
            }
        }
    }

    if (!is_hit[0] && !is_hit[1])
        return 0;
    if (is_hit[0] && !is_hit[1]) {
        *hit = hits[0];
        return 1;
    }
    if (!is_hit[0] && is_hit[1]) {
        *hit = hits[1];
        return 1;
    }
    if (hits[0].fraction < hits[1].fraction)
        *hit = hits[0];
    else
        *hit = hits[1];
    return 1;
}

// Looks which edge or corner of a triangle of the ground something with a radius hits first when it moves along a line. Works like RS_sweepHitsPolygonEdges,
// but it gives up and returns 0 if the line runs so nearly along one of the edges that speed becomes 0.
unsigned char RS_sweepHitsTriangleEdges(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, unsigned int edges,
    const Vec3 *points, const Vec3 *normal)
{
    static const int corners[4] = {0, 1, 2, 0}; // edge i goes from corners[i] to corners[i + 1]
    int result = 0;
    float nearest = 1e37f;

    for (int i = 0; edges; i++, edges >>= 1) {
        if (!(edges & 1))
            continue;

        const Vec3 &from = points[corners[i]];
        const Vec3 &to = points[corners[i + 1]];
        float distance;
        float hit_distance;
        Vec3 across; // at right angles to the edge and to the line
        Vec3 way; // from the first corner of the edge to the start of the line
        Vec3 place;
        Vec3 middle; // of what moves, when it touches the line that the edge lies on
        Vec3 edge;
        Vec3 from_edge;

        edge.RS_setDifference(to, from);
        RS_vec3Cross(&across, &edge, direction);
        if (RS_vec3Normalize(&across) == 0.0f)
            continue;
        way.RS_setDifference(*start, from);

        distance = RS_abs(across.RS_dot(way));
        if (distance >= radius)
            continue;

        float distance_squared = distance * distance;
        float edge_length = RS_vec3Normalize(&edge);
        float radius_squared = radius * radius;

        RS_vec3Cross(&place, &edge, &across);

        float speed = -place.RS_dot(*direction);
        if (speed == 0.0f)
            return 0;

        hit_distance = place.RS_dot(way) / speed;
        hit_distance -= RS_sqrt(radius_squared - distance_squared) / speed;
        if (hit_distance > length)
            continue;
        if (hit_distance < 0.0f) {
            distance = edge.RS_dot(way); // along the edge
            place.RS_setAlong(from, edge, distance);
            from_edge.RS_setDifference(*start, place);
            if (from_edge.RS_lengthSquared() > radius_squared)
                continue;
            if (RS_reachesEdge(*start, way, to, distance, edge_length, radius, radius_squared)) {
                hit->fraction = hit->distance = 0.0f;
                if (distance > edge_length) {
                    hit->position = to;
                    return HIT_PART_CORNER | HIT_PART_INSIDE;
                }
                if (distance < 0.0f) {
                    hit->position = from;
                    return HIT_PART_CORNER | HIT_PART_INSIDE;
                }
                hit->position = place;
                return HIT_PART_EDGE | HIT_PART_INSIDE;
            }
            middle = *start;
        } else {
            middle.RS_setAlong(*start, *direction, hit_distance);
        }

        place.RS_setDifference(middle, from);

        float along = edge.RS_dot(place);
        const Vec3 *corner = 0;

        if (along < 0.0f)
            corner = &from;
        else if (along > edge_length)
            corner = &to;

        if (corner) {
            place.RS_setDifference(*corner, *start);

            float corner_distance = direction->RS_dot(place);
            if (corner_distance < 0.0f || corner_distance > length)
                continue;
            place.RS_setAlong(*start, *direction, corner_distance);
            from_edge.RS_setDifference(place, *corner);

            distance = from_edge.RS_lengthSquared();
            if (distance >= radius_squared)
                continue;
            hit_distance = corner_distance - RS_sqrt(radius_squared - distance);
            if (hit_distance < 0.0f || (result && hit_distance >= nearest))
                continue;
            nearest = hit_distance;
            result = HIT_PART_CORNER;
            hit->fraction = hit_distance / length;
            hit->distance = hit_distance;
            length *= hit->fraction;
            hit->position = *corner;
        } else {
            if (result && hit_distance >= nearest)
                continue;
            nearest = hit_distance;
            result = HIT_PART_EDGE;
            hit->fraction = hit_distance / length;
            hit->distance = hit_distance;
            length *= hit->fraction;
            hit->position.RS_setAlong(from, edge, along);
        }
    }
    return result;
}

// The search for hits no longer looks at the landscape.
void RS_landscapeCollideEnd()
{
    RS_collideRemoveTest(RS_rayHitsLandscape, RS_sweepHitsLandscape);
}

// What a view adds to the height of the ground at a place when it draws it, 0 or less: far away the ground sinks down to the horizon.
float RS_landscapeGetSink(unsigned char view, float x, float z)
{
    if (!current_landscape || view >= RS_viewGetCount())
        return 0.0f;

    const ViewCamera *camera = RS_viewGet(view)->camera;
    const LandscapeView *drawn = &current_landscape->views[view];
    float way_x = x - camera->corners[0].u.values[0];
    float way_z = z - camera->corners[0].u.values[2];
    float sunk = ((way_x * way_x + way_z * way_z) * (1.0f / (current_landscape->data->corner_distance * current_landscape->data->corner_distance))
                  - drawn->sink.start) * drawn->sink.scale;

    if (sunk <= 0.0f)
        return 0.0f;

    float height;
    RS_landscapeSampleHeight(x, z, &height, 0);
    sunk *= sunk;

    const LandscapeData *data = current_landscape->data;
    return (-data->height_range + data->corner.u.values[1] - height) * sunk;
}

// Goes on to the next column or row of blocks, like RS_rayNextGroundSquare. Behind the last one with this level of detail (end) it goes on with another
// level. step and wrap: how far it is to the next corner in the heights, and what is added at the block wrap_cell.
int RS_rayNextGroundBlock(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, int end, short way,
                          int step, int wrap_cell, int wrap, unsigned short side)
{
    if (*next >= 1.0f)
        return 0;

    walk->t = *next;
    walk->height = *next_height;
    walk->side = side;
    *next += t_step;
    *next_height += height_step;
    *cell += way;
    walk->corner += *cell == wrap_cell ? step + wrap : step;
    if (*cell == end)
        RS_heightWalkFindBlock(walk, height_search.goes_right ? 1 : 0, height_search.goes_down ? 1 : 0, 0);
    return 1;
}

// Goes on to the next column or row of squares. next and next_height: where the line gets there; they move on to the one after that. Returns 0 if the line
// ends before that, or if it leaves the block (end).
int RS_rayNextGroundSquare(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, int end, short way,
                           int step, unsigned short side)
{
    if (*next >= 1.0f)
        return 0;

    walk->t = *next;
    walk->height = *next_height;
    walk->side = side;
    *next += t_step;
    *next_height += height_step;
    *cell += way;
    walk->corner += step;
    return *cell != end;
}

// The heights at the four corners of a square of the ground, in steps.
void RS_groundSquareGetHeights(const HeightWalk *walk, const short *corner, int column, int row, float *height, float *right_height,
                               float *below_height, float *last_height)
{
    int next_column = walk->next_column;
    int next_row;

    if (column == walk->wrap_column)
        next_column += walk->next_column_wrap;
    next_row = walk->next_row;
    if (row == walk->wrap_row)
        next_row += walk->next_row_wrap;

    *height = corner[0] * (1.0f / 256.0f);
    *right_height = corner[next_column] * (1.0f / 256.0f);
    *below_height = corner[next_row] * (1.0f / 256.0f);
    *last_height = corner[next_column + next_row] * (1.0f / 256.0f);
}

// Whether the ground is above a line, or at it, where the line crosses the side of a square. from and to: the heights at the ends of the side. corner: the
// column or row where it begins; start and way: the line in the direction of the side. t: how far along the line, height: that of the line there.
int RS_rayIsUnderSquareSide(float from, float to, float corner, float start, float way, float t, float height)
{
    return (to - from) * (way * t + (start - corner)) + from >= height;
}

// Whether a line passes the diagonal of a square, from the right corner to the one below, under the ground there or at it. A line that goes straight down does.
int RS_rayIsUnderSquareDiagonal(const HeightWalk *squares, const HeightWalk *blocks, float right_height, float below_height, float column, float row)
{
    float way = squares->level_way_x + squares->level_way_z;

    if (way == 0.0f)
        return squares->level_way_x == 0.0f;

    float x = column - squares->level_x;
    float z = row - squares->level_z;
    float slope = right_height - below_height;
    float side;

    if (RS_abs(squares->level_way_z) > RS_abs(squares->level_way_x))
        side = way * (slope * z + (right_height - blocks->y)) - (slope * squares->level_way_z + blocks->way_y) * (x + z + 1.0f);
    else
        side = way * (below_height - blocks->y - slope * x) - (blocks->way_y - slope * squares->level_way_x) * (x + z + 1.0f);
    if (way <= 0.0f)
        return side <= 0.0f;
    return side >= 0.0f;
}

// Where a line goes through the plane of a triangle of the ground, from 0 to 1. height: at the corner below the first one of the square. The slopes: how much
// lower the ground is one square to the right, and one below.
float RS_rayMeetsTrianglePlane(const HeightWalk *squares, const HeightWalk *blocks, float height, float slope_x,
                               float slope_z, float column, float row)
{
    float x = column - squares->level_x;
    float z = row + 1.0f - squares->level_z;

    return (height - blocks->y + slope_x * x + slope_z * z) / (blocks->way_y + slope_x * squares->level_way_x + slope_z * squares->level_way_z);
}

// RS_rayNextGroundBlock for something with a radius, which has not come to its end before last.
int RS_sweepNextGroundBlock(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, float last, int end,
                            short way, short step, int wrap_cell, int wrap, unsigned short side)
{
    if (*next >= last)
        return 0;

    walk->t = *next;
    walk->height = *next_height;
    walk->side = side;
    *next += t_step;
    *next_height += height_step;
    *cell += way;
    walk->corner += *cell == wrap_cell ? step + wrap : step;
    if (*cell == end)
        RS_heightWalkFindBlock(walk, height_search.goes_right ? 1 : 0, height_search.goes_down ? 1 : 0, 1);
    return 1;
}

// RS_rayNextGroundSquare for something with a radius: the line only ends at last, as it may still hit something behind its end.
int RS_sweepNextGroundSquare(HeightWalk *walk, float *next, float *next_height, short *cell, float t_step, float height_step, float last, int end,
                             short way, short step, unsigned short side)
{
    if (*next >= last)
        return 0;

    walk->t = *next;
    walk->height = *next_height;
    walk->side = side;
    *next += t_step;
    *next_height += height_step;
    *cell += way;
    walk->corner += step;
    return *cell != end;
}

// Which edges of a triangle a place on its plane is outside of: a bit for each.
unsigned int RS_triangleGetOutsideEdges(const Vec3 *place, const Vec3 *points, const Vec3 *normal)
{
    static const int corners[4] = {0, 1, 2, 0};
    unsigned int edges = 0;

    for (int i = 0; i < 3; i++) {
        Vec3 across;
        Vec3 way;

        across.RS_setDifference(points[corners[i]], points[corners[i + 1]]);
        RS_vec3Cross(&across, &across, normal);
        way.RS_setDifference(points[corners[i]], *place);
        if (way.RS_dot(across) < 0.0f)
            edges |= 1 << i;
    }
    return edges;
}

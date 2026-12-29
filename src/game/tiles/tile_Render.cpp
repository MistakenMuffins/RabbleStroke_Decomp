#include "asteroids/asteroid_field.h"
#include "effects/blinking_lights.h"
#include "globals.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "math_asm.h"
#include "models/model.h"
#include "player/player.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"
#include "graphics_numbers.h"

#define FLAT_SQUARES_HEIGHT -0.2f // of the flat squares, from the height of the map, if they do not sink
#define SQUARE_SIZE 128 // of a tile, in the world
#define HEIGHT_STEPS 256.0f // the landscape has its heights in so many steps
#define SUNK -HEIGHT_STEPS // how deep the ground is at the horizon
#define STEP_PARTS 128.0f // the graphics chip gets the heights of the flat squares in so many parts of a step
#define NO_LIMIT 1e12f // without TileSettings::building_details: further than anything is away
#define TRENCH_REACH 6000.0f // how far from the edges of the map the first tiles are that can be seen from inside

// Starts a frame: forgets the lights, shadows and flat tiles of the last one, and works out what each of the views sees.
void RS_tilesUpdateViews(int views)
{
    if (current_tiles) {
        RS_tilesSetDrawnViews(views);

        TileMap *map = current_tiles->maps;

        RS_memClear(current_tiles->light_mask, current_tiles->light_mask_width * map->height * sizeof(unsigned int));
        current_tiles->quad_count = 0;
        current_tiles->shadow_count = 0;
        current_tiles->quad_normals += current_tiles->settings->max_quad_tiles;
        if (current_tiles->quad_normals == current_tiles->quad_normal_buffers + current_tiles->settings->max_quad_tiles * 3)
            current_tiles->quad_normals = current_tiles->quad_normal_buffers;

        unsigned int view_count = RS_viewGetCount();
        TileView *view = tile_views;

        for (unsigned int i = 0; i < view_count; i++, view++) {
            if (current_tiles->drawn_views >> i & 1) {
                View *screen = RS_viewGet(i);
                TileMap *map = current_tiles->maps; // the same as the outer one, but the game reads it again for each view

                RS_tileViewSetCorners(view, map, screen->camera->corners);
                RS_tileViewFindSpans(view, map);
            }
        }
    }
}

// Works out which columns of each row of a map a view sees. It follows both sides of the outline of what the view sees, like a renderer that fills a
// triangle: from the outline's first corner down to its last one, row after row.
void RS_tileViewFindSpans(TileView *view, TileMap *map)
{
    // For each side of the outline, as a part of the edge that it is on now: where the edge leaves the current row and the current column.
    float next_row[2];
    float next_column[2];
    int corners[2]; // of the outline: where the edge ends
    TileSpan limits;
    int first_drawn_row;
    int last_drawn_row;
    short columns[2];
    short previous_columns[2];
    float column_steps[2];
    short directions[2];
    float row_steps[2];
    short edge_row[1];
    next_column[0] = next_row[0] = next_column[1] = next_row[1] = 1.0f;
    corners[0] = corners[1] = -1;

    int first_row = fn_8003E69C(view->outline[view->outline_start[1]].u.values[2]);
    int count = fn_8003E69C(view->outline[view->outline_end[0]].u.values[2]) - first_row + 1;

    view->eye_span = view->eye_row - first_row;
    view->first_span = 0;
    view->last_span = count - 1;
    view->eye_span = MIN(MAX(view->eye_span, 0), view->last_span);
    RS_tileMapGetDrawLimits(&limits, &first_drawn_row, &last_drawn_row, view->corners, map);
    for (int i = 0, row = first_row; i < count; i++, row++) {
        previous_columns[0] = columns[0];
        previous_columns[1] = columns[1];
        for (int side = 0; side <= 1; side++) {
            while (next_column[side] < next_row[side]) {
                next_column[side] += column_steps[side];
                columns[side] += directions[side] * 2 - 1;
            }
            if (next_column[side] >= 1.0f && next_row[side] >= 1.0f) {
                RS_tileViewNextEdge(view, side--, next_column, next_row, column_steps, row_steps, columns,
                                    previous_columns, edge_row, directions, corners);
            }
        }
        if (row < first_drawn_row || row > last_drawn_row) {
            view->spans[i].RS_setEmpty();
        } else {
            view->spans[i].RS_set(MIN(previous_columns[0], columns[0]), MAX(previous_columns[1], columns[1]));
            view->spans[i].RS_limit(limits);
        }
        next_row[0] = MIN(next_row[0] + row_steps[0], 1.0f);
        next_row[1] = MIN(next_row[1] + row_steps[1], 1.0f);
        edge_row[0]++;
    }
}

// The next edge on one side (0: left, 1: right) of the outline of what a view sees: the parts of the edge where it leaves the current column and the
// current row, and how much further that is from one to the next.
void RS_tileViewNextEdge(TileView *view, int side, float *next_column, float *next_row, float *column_steps, float *row_steps, short *columns,
    short *previous_columns, short *row, short *directions, int *corners)
{
    if (corners[side] == -1) {
        corners[side] = view->outline_start[1 - side];
        columns[side] = previous_columns[side] = fn_8003E69C(view->outline[corners[side]].u.values[0]);
        *row = fn_8003E69C(view->outline[corners[side]].u.values[2]);
    }

    int from = corners[side];
    int to;

    if (side == 0)
        to = --corners[0];
    else
        to = ++corners[side];

    if (from == view->outline_end[0]) {
        row_steps[side] = 0.0f;
        next_row[side] = 0.0f;
        next_column[side] = 0.0f;
        return;
    }

    Vec3 start;
    Vec3 edge;

    start.u.values[0] = view->outline[from].u.values[0];
    start.u.values[2] = view->outline[from].u.values[2];
    edge.u.values[0] = view->outline[to].u.values[0] - start.u.values[0];
    edge.u.values[2] = view->outline[to].u.values[2] - start.u.values[2];

    int goes_right = edge.u.values[0] > 0.0f;

    if (goes_right != directions[side]) {
        previous_columns[side] = columns[side];
        directions[side] = goes_right;
    }

    if (edge.u.values[0] == 0.0f) {
        column_steps[side] = 0.0f;
        next_column[side] = 1.0f;
    } else {
        column_steps[side] = 1.0f / edge.u.values[0];
        next_column[side] = (columns[side] + goes_right - start.u.values[0]) * column_steps[side];
    }
    if (edge.u.values[2] == 0.0f) {
        row_steps[side] = 0.0f;
        next_row[side] = 1.0f;
    } else {
        row_steps[side] = 1.0f / edge.u.values[2];
        next_row[side] = RS_minPlain((*row + 1 - start.u.values[2]) * row_steps[side], 1.0f);
    }
    column_steps[side] = RS_abs(column_steps[side]);
    row_steps[side] = RS_abs(row_steps[side]);
}

// Draws the tiles of a map that a view sees, with their buildings. Far away a tile fades into its simple model.
void RS_tileMapDraw(TileView *view, TileMap *map)
{
    Vec3 place;
    Vec3 normal;
    Vec3 way; // from the camera to the tile
    Vec3 light;
    MatrixValue rotation;
    float emboss_off;
    float fade_start;
    float fade_scale;
    float building_end;
    int column;
    int row;
    float lowest;
    float highest;

    RS_tileMapBeginDraw(&light, &rotation, &normal, &emboss_off, &fade_start, &fade_scale, &building_end, view, map);
    RS_tileCellFirst(&column, &row, &lowest, &highest, &place, view);
    while (RS_tileCellNext(&column, &row, &lowest, &highest, &place, view)) {
        unsigned short number = column + row * map->width;
        unsigned char cell = map->cells[number];

        if (cell != NO_TILE) {
            int direction = cell >> TILE_DIRECTION_SHIFT;
            Matrix34 &matrix = view->tile_matrices[direction].matrix;

            way.RS_setDifference(place, view->eye);

            float distance = way.RS_lengthSquared(); // squared

            RS_setPosition(matrix, place);

            int kind = cell & TILE_KIND_MASK;
            bool lights_off = (cell & TILE_LIGHTS_OFF) != 0;
            short alpha = 255 - (short)((distance - fade_start) * fade_scale);
            Tile *tile = &current_tiles->tiles[kind];
            float normal_scale = 1.0f; // the relief fades out before emboss_off, and from there on the second meshes are drawn
            int second = 0;

            if (distance >= emboss_off) {
                second = 1;
            } else if (distance >= emboss_off * 0.9f) {
                normal_scale = distance / emboss_off;
                normal_scale = (normal_scale - 0.9f) * 10.0f;
                normal_scale = MIN(normal_scale, 0.99f);
                normal_scale = 1.0f - normal_scale;
            }

            bool is_lit = (current_tiles->light_mask[(column >> 5) + row * current_tiles->light_mask_width] & 1 << (column & 31)) != 0;
            Sphere sphere;

            if (alpha > 0 || !tile->far_detail_is_quad) {
                if (is_lit) {
                    PSMTXMultVec(&sphere.center, matrix, &tile->sphere.center);
                    sphere.radius = tile->sphere.radius;
                } else {
                    sphere.radius = -1.0f;
                }
            }
            if (distance < building_end && current_tiles->building_map[kind].count)
                RS_tileDrawBuildings(kind, number, direction, is_lit, matrix, &place, &way, lowest, highest, 0, lights_off, view, 1.0f);
            if (lowest <= tile->top && highest >= tile->bottom) {
                if (alpha >= 255) {
                    RS_miniQueueAdd(&tile->kinds[0], tile->models[0], matrix, second, 1, lights_off ? 0 : 255, &sphere, normal_scale);
                } else {
                    RS_tileDrawFar(column, row, tile, direction, &sphere, matrix, &light, &normal, &way, second, lights_off, view, distance);
                    if (alpha > 0)
                        RS_miniQueueAddFaded(&tile->kinds[0], tile->models[0], matrix, second, alpha, PASSES_IF_LESS_OR_EQUAL, lights_off ? 0 : 255, &sphere, normal_scale);
                }
            }
        }
    }
    RS_miniQueueDraw(current_tiles->emboss_scale);
    if (current_tiles->quad_count > 0)
        RS_tilesDrawQuads(rotation.matrix, map);
    if (current_tiles->placed_building_count)
        fn_7F35FBE0(view);
}

// Draws the buildings of a tile, each with the model for its distance. Between two of them the simpler one fades in first, and then the other one out.
void RS_tileDrawBuildings(int kind, int number, int direction, bool is_lit, Matrix34 matrix, const Vec3 *place, const Vec3 *way, float lowest,
                          float highest, int second, bool lights_off, TileView *view, float normal_scale)
{
    unsigned int bit = current_tiles->first_buildings[number]; // the number of its first building on the map; from below on the bit of the current one
    int first_locator = current_tiles->tiles[kind].first_locator;
    int i;
    TileLocator *locator = current_tiles->locators + first_locator;
    unsigned char *extra = &current_tiles->extras[current_tiles->extra_size * bit];
    int word = bit >> 5;
    unsigned int *ever_hidden_buildings = &view->ever_hidden_buildings[word];
    unsigned int *hidden_buildings = &view->hidden_buildings[word];
    int count = current_tiles->building_map[kind].count;
    int *buildings = current_tiles->building_map[kind].buildings;

    bit = 1 << (bit & 31);

    int has_details = current_tiles->settings->building_details != 0;

    for (i = 0; i < count; i++, locator++, bit <<= 1, extra += current_tiles->extra_size) {
        if (bit == 0) {
            bit = 1;
            ever_hidden_buildings++;
            hidden_buildings++;
        }

        TileBuilding *building = &current_tiles->buildings[buildings[i]];
        TileFade *fades = current_tiles->building_fades[building->fade_set];

        float top = building->top + locator->position.u.values[1];
        float bottom = building->bottom + locator->position.u.values[1];

        if (lowest <= top && highest >= bottom) {
            Vec3 offset;
            Sphere seen; // around the building, in the world. Its radius is not set, and RS_impostorAdd does not read it
            MatrixValue in_view = view->tile_matrices[(direction + locator->direction) & 3];
            Matrix34 in_world;

            offset.RS_set(locator->position.u.values[0], 0.0f, locator->position.u.parts.z);
            fn_8003E8E0(&offset, matrix, &offset);
            offset.RS_add(*way);

            float distance = offset.RS_lengthSquared(); // squared

            fn_8003E8E0(&offset, matrix, &locator->position);
            offset.RS_add(*place);
            RS_setPosition(in_view.matrix, offset);
            PSMTXConcat(in_world, current_view->camera->facing_matrix[0], in_view.matrix);
            PSMTXMultVec(&seen.center, in_world, &building->sphere.center);
            RS_volumetricShadowsAddMini(building->models[0], in_world, current_game->tiles.building_shadow_length);
            if (RS_sphereInView(&seen.center, building->sphere.radius, &current_view->camera->planes)) {
                RS_blinkingLightsAddMiniInstance(building->models[0], in_world);
                if (!has_details && !RS_impostorAdd((ModelExtra *)extra, 0, in_world, &seen, building->sphere.radius, 0.0f, 255)) {
                    *ever_hidden_buildings |= bit;
                    *hidden_buildings |= bit;
                    continue;
                }

                Sphere sphere;

                if (is_lit) {
                    PSMTXMultVec(&sphere.center, in_view.matrix, &building->sphere.center);
                    sphere.radius = building->sphere.radius;
                } else {
                    sphere.radius = -1.0f;
                }

                int brightness = lights_off ? 0 : locator->position_bytes[3] | 192;
                int detail = 0;
                int fade = 0;

                while (distance >= fades[detail].end)
                    detail++;
                if ((has_details || detail < building->detail_count - 1) && distance > fades[detail].start) {
                    fade = (int)((distance - fades[detail].start) * fades[detail].scale);
                    if (fade <= 255) {
                        if (detail + 1 < building->detail_count)
                            RS_miniQueueAddFaded(&building->kinds[detail + 1], building->models[detail + 1], in_view.matrix, second, fade, PASSES_IF_LESS_OR_EQUAL,
                                                 brightness, &sphere, normal_scale);
                    } else {
                        RS_miniQueueAddFaded(&building->kinds[detail], building->models[detail], in_view.matrix, second, ~fade, PASSES_IF_LESS, brightness,
                                             &sphere, normal_scale);
                    }
                }

                int solid_detail = detail + (fade > 255);

                if (!has_details || solid_detail < building->detail_count) {
                    solid_detail = MIN(solid_detail, building->detail_count - 1);
                    RS_miniQueueAdd(&building->kinds[solid_detail], building->models[solid_detail], in_view.matrix, second, solid_detail == 0,
                        brightness, &sphere, normal_scale);
                }
            }
        }
    }
}

// Draws a tile that is far away: its simple model, or if that is only a flat square, it is noted in TileInfo::quads for RS_tilesDrawQuads, which draws
// all of those at once. The normal of the square is bent towards the light or away from it, depending on where it is, so that it looks less flat.
void RS_tileDrawFar(int column, int row, Tile *tile, int direction, const Sphere *sphere, Matrix34 matrix, const Vec3 *light, const Vec3 *normal,
    const Vec3 *way, int second, bool lights_off, TileView *view, float distance)
{
    if (!tile->far_detail_is_quad) {
        RS_miniQueueAdd(&tile->kinds[1], tile->models[1], matrix, second, 0, lights_off ? 0 : 255, sphere, 0.0f);
        return;
    }

    Vec3 bent_normal;

    if (current_tiles->settings->normal_general_bend != 0.0f) {
        float bend = light->RS_dot(*way) * RS_estimateInverseSqrt(distance);
        float scale = view->corners[0].u.values[1];
        scale = MAX(scale, 0.0f);
        scale = current_tiles->settings->normal_general_bend / (current_tiles->settings->normal_height_bend * scale + 1.0f);

        bend = bend * scale + current_tiles->settings->normal_bend_bias;
        bent_normal.RS_setScaled(*normal, 1.0f - RS_abs(bend));
        bent_normal.RS_addScaled(*light, -bend);
    } else {
        bent_normal = *normal;
    }
    if (current_tiles->quad_count < current_tiles->settings->max_quad_tiles) {
        int quad = current_tiles->quad_count;

        if (tile->first_quad < 0)
            tile->first_quad = quad;
        else
            current_tiles->quads[tile->last_quad].next = quad;
        tile->last_quad = quad;
        tile->quad_count++;

        TileQuad *entry = &current_tiles->quads[quad];

        entry->column = column;
        entry->row = row;
        entry->direction = direction;
        current_tiles->quad_normals[quad] = bent_normal;
        current_tiles->quad_count++;
    }
}

// Draws the tiles of a map that are far away and flat, all squares of the same kind at once. If the level has a landscape around the tiles, they sink
// with it towards the horizon.
void RS_tilesDrawQuads(Matrix34 rotation, TileMap *map)
{
    float height = 0.0f; // of the map, in steps of the landscape
    float eye_x; // seen from the corner of the map
    float eye_z;
    int follows_landscape = current_tiles->settings->quads_follow_landscape;

    eye_x = eye_z = 0.0f;
    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();
    DCStoreRange(current_tiles->quad_normals, current_tiles->quad_count * sizeof(Vec3));

    int view = current_view_number;
    Matrix34 identity;
    Matrix34 matrix;

    RS_mtxIdentity(identity);
    if (follows_landscape) {
        LandscapeData *landscape = current_landscape->data;
        ViewCamera *camera = current_view->camera;

        height = (map->corner.u.values[1] - landscape->corner.u.values[1]) / (landscape->height_range * (1.0f / HEIGHT_STEPS));
        eye_x = camera->corners[0].u.values[0] - map->corner.u.values[0];
        eye_z = camera->corners[0].u.values[2] - map->corner.u.values[2];
        RS_mtxIdentity(matrix);
        matrix[1][1] = current_landscape->data->height_range * (1.0f / (HEIGHT_STEPS * STEP_PARTS));
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S16, 0);
    } else {
        RS_memClear(matrix, sizeof(matrix));
        matrix[2][1] = 1.0f;
        matrix[1][2] = 1.0f;
        matrix[0][0] = 1.0f;
        matrix[1][3] = FLAT_SQUARES_HEIGHT;
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, 0);
    }
    fn_8003EC74(matrix, &map->scale);
    PSMTXConcat(matrix, rotation, matrix);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXLoadNrmMtxImm(identity, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadTexMtxImm(identity, TEXTURE_MATRIX_0, MATRIX_IS_3X4);
    GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_AS_INDEX_16);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_AS_INDEX_8);
    fn_7F637410(ATTRIBUTE_NORMAL, current_tiles->quad_normals, sizeof(Vec3));
    fn_7F637410(ATTRIBUTE_TEXTURE_0, current_tiles->quad_corners, sizeof(*current_tiles->quad_corners));
    for (int i = 0; i < current_tiles->tile_count; i++) {
        Tile *tile = &current_tiles->tiles[i];
        int number = tile->first_quad;

        if (number >= 0) {
            TileQuad *quad;
            int column;
            int row;
            int direction;

            RS_miniInstanceSetupMaterial(tile->models[1], 0);
            GXBegin(PRIMITIVE_QUADS, 0, (unsigned short)(tile->quad_count * 4));
            if (follows_landscape) {
                while (true) {
                    quad = &current_tiles->quads[number];
                    column = quad->column;
                    row = quad->row;
                    direction = quad->direction;

                    for (int corner = 0; corner < 4; corner++) {
                        int z = row + (corner >> 1);
                        int x = column + (corner >> 1 ^ corner & 1);
                        float way_x = x * SQUARE_SIZE - eye_x;
                        float way_z = z * SQUARE_SIZE - eye_z;
                        float sinking = way_x * way_x + way_z * way_z;
                        sinking = (sinking - current_landscape->views[view].sink.start) * current_landscape->views[view].sink.scale;
                        int y;

                        if (sinking <= 0.0f) {
                            y = 0;
                        } else {
                            float sunk_height = sinking < 1.0f ? (SUNK - height) * sinking * sinking + height : SUNK;

                            y = (int)((sunk_height - height) * STEP_PARTS);
                        }
                        RS_writePosition((short)x, (short)y, (short)z);
                        RS_writeIndex(number);
                        RS_writeByteIndex(direction + corner);
                    }
                    if (number == tile->last_quad)
                        break;
                    number = quad->next;
                }
            } else {
                while (true) {
                    quad = &current_tiles->quads[number];
                    column = quad->column;
                    row = quad->row;
                    direction = quad->direction;

                    RS_writePosition(column, row);
                    RS_writeIndex(number);
                    RS_writeByteIndex(direction);
                    RS_writePosition(column + 1, row);
                    RS_writeIndex(number);
                    RS_writeByteIndex(direction + 1);
                    RS_writePosition(column + 1, row + 1);
                    RS_writeIndex(number);
                    RS_writeByteIndex(direction + 2);
                    RS_writePosition(column, row + 1);
                    RS_writeIndex(number);
                    RS_writeByteIndex(direction + 3);
                    if (number == tile->last_quad)
                        break;
                    number = quad->next;
                }
            }
        }
    }
}

// Prepares the drawing of a map in a view: turns the matrices of the tiles into those of the view, forgets the tiles of the last map, and works out the
// distances at which things change.
void RS_tileMapBeginDraw(Vec3 *light, MatrixValue *rotation, Vec3 *normal, float *emboss_off, float *fade_start, float *fade_scale,
                         float *building_end, TileView *view, TileMap *map)
{
    ViewCamera *camera = current_view->camera;
    Matrix34 &view_matrix = camera->view_matrix[0];
    Vec3 &direction = current_light_set->direction;
    int i;

    current_tiles->emboss_scale = RS_tilesGetEmbossScale(camera);
    light->RS_set(direction.u.values[0], 0.0f, direction.u.parts.z);
    RS_vec3Normalize(light);
    fn_8003E8E0(light, view_matrix, light);
    RS_memClear(view->hidden_buildings, view->word_count * sizeof(unsigned int));
    for (i = 0; i < current_tiles->tile_count; i++) {
        current_tiles->tiles[i].first_quad = -1;
        current_tiles->tiles[i].quad_count = 0;
    }
    for (i = 0; i < TILE_DIRECTIONS; i++) {
        MatrixValue matrix = map->rotations[i];

        RS_setColumn(matrix, 3, map->corner);
        PSMTXConcat(view->tile_matrices[i].matrix, view_matrix, matrix.matrix);
    }
    *rotation = view->tile_matrices[0];
    RS_mtxFromScaleFactors(view->map_to_view, map->scale.u.values[0], 0.0f, map->scale.u.values[2]);
    fn_8003ED90(view->map_to_view, map->scale.u.values[0] * 0.5f, 0.0f, map->scale.u.values[2] * 0.5f);
    PSMTXConcat(view->map_to_view, view->tile_matrices[0].matrix, view->map_to_view);
    view->eye.RS_set(view->corners[0].u.values[0] * map->scale.u.values[0], 0.0f, view->corners[0].u.values[2] * map->scale.u.values[2]);
    PSMTXMultVec(&view->eye, view->tile_matrices[0].matrix, &view->eye);
    RS_vec3Cross(normal, &map->forward, &map->side);
    fn_8003E8E0(normal, view_matrix, normal);
    *emboss_off = current_tiles->settings->emboss_off_distance * current_tiles->settings->emboss_off_distance;
    *fade_start = current_tiles->settings->fade_start * current_tiles->settings->fade_start;
    *fade_scale = 255.0f / (current_tiles->settings->fade_end * current_tiles->settings->fade_end - *fade_start);

    int building_details = current_tiles->settings->building_details;
    float end;

    if (building_details)
        end = map->scale.u.values[0] * 0.70710677f + current_tiles->settings->building_fades[building_details - 1].end; // half of a tile's diagonal
    else
        end = NO_LIMIT;
    *building_end = end * end;
}

// Goes on to the next tile that a view sees: in each row from the camera's column to the higher columns and then to the lower ones. The rows go from the camera's
// down to the first one, and then from the one behind the camera's up to the last one. Returns whether there is one.
int RS_tileCellNext(int *column, int *row, float *lowest, float *highest, Vec3 *place, TileView *view)
{
    RS_tileCellNextInRow(lowest, highest, view);
    *column += view->column_step;
    place->RS_set(*column, 0.0f, *row);
    PSMTXMultVec(place, view->map_to_view, place);
    if (*column == view->last_column) {
        int column_step;

        if (view->column_step > 0 && view->spans[view->current_span].first < view->eye_column) {
            *column = MIN(view->spans[view->current_span].last, view->eye_column - 1);
            column_step = -1;
            view->last_column = view->spans[view->current_span].first - 1;
        } else {
            do {
                *row += view->row_step;
                view->current_span += view->row_step;
                if (view->current_span == view->final_span) {
                    if (view->row_step > 0 || (view->row_step < 0 && view->last_span == view->eye_span))
                        return 0;
                    view->row_step = 1;
                    view->final_span = view->last_span + 1;
                    view->current_span = view->eye_span + 1;
                    *row = view->eye_row + 1;
                }
            } while (view->spans[view->current_span].first > view->spans[view->current_span].last);
            if (view->spans[view->current_span].last >= view->eye_column) {
                *column = MAX(view->spans[view->current_span].first, view->eye_column);
                column_step = 1;
                view->last_column = view->spans[view->current_span].last + 1;
            } else {
                *column = MIN(view->spans[view->current_span].last, view->eye_column - 1);
                column_step = -1;
                view->last_column = view->spans[view->current_span].first - 1;
            }
        }
        RS_tileCellSet(lowest, highest, place, *column, *row, column_step, view);
    }
    return 1;
}

// Goes to a tile of the map: works out its place in the axes of the camera, and between which heights something on it is in view.
void RS_tileCellSet(float *lowest, float *highest, Vec3 *place, int column, int row, int column_step, TileView *view)
{
    float columns = view->column_step > 0 ? column - view->eye_column : view->eye_column - column;
    float rows = row - view->eye_row;

    for (int i = 0; i < TILE_VIEW_PLANES; i++)
        view->plane_heights[i] = columns * view->plane_column_steps[i] + view->plane_offsets[i] + rows * view->plane_row_steps[i];
    *lowest = view->plane_heights[0];
    *highest = view->plane_heights[TILE_VIEW_PLANES - 1];
    for (int i = 1; i < view->floor_count; i++)
        *lowest = MAX(*lowest, view->plane_heights[i]);
    for (int i = TILE_VIEW_PLANES - 2; i > TILE_VIEW_PLANES - 1 - view->ceiling_count; i--)
        *highest = MIN(*highest, view->plane_heights[i]);
    place->RS_set(column, 0.0f, row);
    PSMTXMultVec(place, view->map_to_view, place);
    if (view->column_step != column_step) {
        view->column_step = column_step;
        view->step.RS_setNegative(view->step);
        for (int i = 0; i < TILE_VIEW_PLANES; i++)
            view->plane_column_steps[i] = -view->plane_column_steps[i];
    }
}

// Loads the ground that is put together from tiles, if the level has one, and tells the search for hits about it.
void RS_tilesLoad(GAME *level)
{
    current_tiles = 0;
    if (RS_packagesFindFile("tmap", 0)) {
        RS_tileInfoLoad(level);
        RS_collideAddTest(RS_groundRaycast, RS_sweepHitsTiles);
        RS_tileBlackoutsClear();
    }
}

// Frees the ground at the end of a level.
void RS_tilesFree()
{
    if (current_tiles) {
        RS_collideRemoveTest(RS_groundRaycast, RS_sweepHitsTiles);
        RS_tileInfoFree();
    }
}

// Moves what moves on the ground: only lights that flicker.
void RS_tilesUpdate(float seconds)
{
    if (current_tiles)
        RS_tileBlackoutsUpdate(current_tiles->maps, seconds);
}

// Draws the ground in the view that is drawn now.
void RS_tilesDraw()
{
    if (current_tiles) {
        RS_miniQueueClear();

        TileView *view = &tile_views[current_view_number * current_tiles->map_count];

        tiles_are_queued = 0;
        if (current_tiles->drawn_views >> current_view_number & 1) {
            RS_tileMapDraw(view, current_tiles->maps);
            tiles_are_queued = 1;
        }
    }
}

// Draws what has to come after everything else on the ground: the models that fade into simpler ones, then the shadows.
void RS_tilesDrawFadedAndShadows()
{
    if (current_tiles) {
        int view = current_view_number;

        if (tiles_are_queued) {
            RS_depthStateSetBlendedWritesDepth(1);
            RS_miniQueueDrawFaded(current_tiles->emboss_scale);
            RS_depthStateSetBlendedWritesDepth(0);
        }
        if (current_tiles->drawn_views >> view & 1 && current_tiles->shadow_count)
            RS_tilesDrawShadows(&tile_views[view * current_tiles->map_count], current_tiles->maps);
    }
}

// Hides the ground in a view, or shows it again. It is only shown if it was not hidden more often than shown.
void RS_tilesSetViewportVisible(unsigned char view, int is_visible)
{
    if (current_tiles) {
        if (is_visible) {
            if (--current_tiles->disable_counts[view] == 0)
                current_tiles->visible_views |= 1 << view;
        } else {
            if (++current_tiles->disable_counts[view] == 1)
                current_tiles->visible_views &= ~(1 << view);
        }
        RS_tilesSetDrawnViews(current_tiles->visible_views);
    }
}

// Says which views are drawn, one bit for each. While there is none in which the ground is visible, the lights and shadows are not told to it.
void RS_tilesSetDrawnViews(int views)
{
    int active_views = current_tiles->visible_views & views;

    if (active_views != current_tiles->active_views) {
        if (!current_tiles->active_views) {
            RS_shadingRegisterLightCallback(shading_state, RS_tilesAddLight);
            RS_shadingRegisterShadowCallback(shading_state, RS_tilesAddShadow);
        } else if (!active_views) {
            RS_shadingUnRegisterLightCallback(shading_state, RS_tilesAddLight);
            RS_shadingUnRegisterShadowCallback(shading_state, RS_tilesAddShadow);
        }
        current_tiles->active_views = active_views;
    }
    current_tiles->drawn_views = active_views;
}

// Starts the search for the tiles that a view sees: turns the corners of what it sees into places on the map, and works out their outline from above
// and the planes between them.
void RS_tileViewSetCorners(TileView *view, TileMap *map, const Vec3 *corners)
{
    fn_8003E7F4(view->corners, map->world_to_map, corners, TILE_VIEW_CORNERS);
    view->eye_column = fn_8003E69C(view->corners[0].u.values[0]);
    view->eye_row = fn_8003E69C(view->corners[0].u.values[2]);
    RS_hullFromPoints(view->corners, view->outline, view->outline_start, TILE_VIEW_CORNERS);
    RS_mapPlanesFromShape(view->corners, view->eye_column, view->eye_row, &view->floor_count, &view->ceiling_count, view->plane_offsets,
        view->plane_column_steps, view->plane_row_steps, TILE_VIEW_CORNERS);
}

// The columns and rows of a map that are looked at when it is drawn: all of them, or only those around the trench if the camera is down in it.
void RS_tileMapGetDrawLimits(TileSpan *columns, int *first_row, int *last_row, const Vec3 *eye, const TileMap *map)
{
    int first = 0;
    short last_column = map->width - 1;

    columns->first = first;
    columns->last = last_column;
    *first_row = first;
    *last_row = map->height - 1;
    if (current_tiles->settings->culls_trench) {
        // Variables, not numbers in the comparisons: the game loads all three before the first one.
        float edge = -4.0f;
        float layer_1 = -8.0f; // below each of these, one row less is seen on both sides
        float layer_2 = -12.0f;

        if (eye->u.values[1] < edge) {
            *first_row = (int)(TRENCH_REACH / map->scale.u.values[2]) - 1;
            *last_row = map->height - (int)(TRENCH_REACH / map->scale.u.values[2]);
            if (eye->u.values[1] < layer_1) {
                ++*first_row;
                --*last_row;
                if (eye->u.values[1] < layer_2) {
                    ++*first_row;
                    --*last_row;
                }
            }
        }
    }
}

// UNUSED: goes through the bits in TileView::ever_hidden_buildings, but changes nothing.
void fn_7F35FBE0(TileView *view)
{
    unsigned int next;

    for (unsigned int i = 0; i < view->word_count; i = next) {
        unsigned int bits = view->ever_hidden_buildings[i];

        if (!bits) {
            next = i + 1;
        } else {
            for (unsigned int bit = 1; bit; bit <<= 1)
                ; // UNUSED: nothing is done with the building
            view->ever_hidden_buildings[i] = bits;
            next = i + 1;
        }
    }
}

// Starts with the first tile that a view sees: goes through the rows from the camera on, and through each row from the camera's column on.
void RS_tileCellFirst(int *column, int *row, float *lowest, float *highest, Vec3 *place, TileView *view)
{
    int column_step = 1;

    view->current_span = view->eye_span;
    view->row_step = -1;
    view->column_step = column_step;
    view->step.RS_set(1.0f, 0.0f, 0.0f);
    fn_8003E8E0(&view->step, view->map_to_view, &view->step);
    *column = MAX(view->eye_column, view->spans[view->current_span].first);
    *row = view->eye_row;
    view->final_span = view->first_span - 1;
    view->last_column = MAX(*column, view->spans[view->current_span].last + 1);
    if (view->spans[view->current_span].first > view->spans[view->current_span].last) {
        view->last_column = *column;
        column_step = -1;
    }
    *column -= column_step;
    RS_tileCellSet(lowest, highest, place, *column, *row, column_step, view);
}

// Goes on to the next tile of a row: moves the planes around what the view sees, and gives between which heights something on the tile is in view.
void RS_tileCellNextInRow(float *lowest, float *highest, TileView *view)
{
    int i;
    int floor_count = view->floor_count;
    int last_ceiling = TILE_VIEW_PLANES - 1 - view->ceiling_count;

    for (i = 0; i < TILE_VIEW_PLANES; i++)
        view->plane_heights[i] += view->plane_column_steps[i];
    *lowest = view->plane_heights[0];
    *highest = view->plane_heights[TILE_VIEW_PLANES - 1];
    for (i = 1; i < floor_count; i++)
        *lowest = MAX(*lowest, view->plane_heights[i]);
    for (i = TILE_VIEW_PLANES - 2; i > last_ceiling; i--)
        *highest = MIN(*highest, view->plane_heights[i]);
}

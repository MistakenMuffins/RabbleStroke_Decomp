#include "audio/atmosphere.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/cache_stream.h"
#include "graphics/display_list.h"
#include "graphics/rendering.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "main/main_loop.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/mesh_draw.h"
#include "console.h"
#include "player/player.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"
#include "vegetation/vegetation_occluder.h"

#define TO_DEGREES 57.29578f

enum { MAX_TREES_IN_CELL = 16 };
enum { MAX_SHADOW_FERNS = 4 }; // kinds of them

// Whether all of these bits are set.
inline int RS_hasBits(unsigned int word, unsigned int bits)
{
    return (word & bits) == bits;
}

// Whether all columns from first to last are hidden.
int RS_vegetationOccluderAreColumnsHidden(const unsigned int *words, int first, int last)
{
    int first_word = first >> 5;
    int last_word = last >> 5;
    const unsigned int *word = &words[first_word];
    int bits; // how many there are in a word, then which ones

    first &= OCCLUDER_WORD_BITS - 1;
    last &= OCCLUDER_WORD_BITS - 1;
    if (first_word == last_word) {
        int before = first - 1;

        bits = last - before;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        return RS_hasBits(*word, bits);
    }

    if (first_word == last_word - 1) {
        bits = OCCLUDER_WORD_BITS - first;
        bits = ~(-1 << bits);
        if (!RS_hasBits(word[0], bits))
            return 0;
        bits = last + 1;
        bits = ~(-1 << bits);
        bits <<= OCCLUDER_WORD_BITS - 1 - last;
        return RS_hasBits(word[1], bits);
    }

    bits = OCCLUDER_WORD_BITS - first;
    bits = ~(-1 << bits);
    if (!RS_hasBits(word[0], bits))
        return 0;

    int i;

    for (i = 1; i < last_word - first_word; i++) {
        if (word[i] != ~0)
            return 0;
    }
    bits = last + 1;
    bits = ~(-1 << bits);
    bits <<= OCCLUDER_WORD_BITS - 1 - last;
    return RS_hasBits(word[i], bits);
}

// Before the views are drawn: when the light has turned by a degree or more, takes over its direction and counts the change. After 65535 changes it stays as it is.
void RS_vegetationUpdateLight()
{
    if (current_vegetation.fern_shadows && current_vegetation.drawn_views) {
        const Vec3 *direction = RS_shadowsGetLightDirection();
        Vec3 cross;

        RS_vec3Cross(&cross, &current_vegetation.light_directions[1], direction);
        current_vegetation.light_turn = fn_8003D55C(RS_vec3Length(&cross)) * TO_DEGREES;
        if (current_vegetation.light_turn >= 1.0f && current_vegetation.light_change_count <= 65534) {
            current_vegetation.light_turn = 0.0f;
            current_vegetation.light_directions[0] = current_vegetation.light_directions[1];
            current_vegetation.light_directions[1] = *direction;
            current_vegetation.light_change_count++;
        }
    }
}

// While a view is drawn: finds out which trees and ferns it sees and writes them to the lists of render_stream, then draws what is solid.
// RS_vegetationDrawTransparent draws the rest.
void RS_vegetationDrawSolid()
{
    int view = current_view_number;

    if (!current_vegetation.visible_cells)
        return;
    if (!(current_vegetation.drawn_views >> view & 1))
        return;
    if (!draws_vegetation)
        return;

    ViewCamera *camera = current_view->camera;
    int is_last_view = main_renderer->RS_isLastView();

    RS_vegetationProjectedLightBegin();
    RS_vegetationUpdateCellSize(current_view_number, current_view->camera);
    RS_vegetationUpdateFadeDistances(camera);
    RS_vegetationSetViewCorners(camera);
    RS_vegetationFindSpans();
    RS_vegetationListVisibleCells();
    RS_vegetationOccluderBegin(current_vegetation.occluder, camera, current_vegetation.view_width);
    if (current_vegetation.is_new_frame)
        RS_frameMemorySetMark(frame_memory, &vegetation_memory_mark);
    RS_cacheStreamsBeginWrite(current_vegetation.render_stream, current_vegetation.is_new_frame != 0);
    RS_vegetationListTrees(camera);
    RS_vegetationListFerns(camera);
    RS_cacheStreamsEndWrite(current_vegetation.render_stream, is_last_view);
    RS_vegetationDrawTreeModels(1);
    RS_vegetationDrawTreeSprites(1);
    RS_vegetationDrawFernLayer();
    RS_vegetationDrawFernModels(1);
    RS_vegetationDrawFernSprites(1);
    RS_vegetationProjectedLightEnd();
}

// Draws a tree that is an object of its own now, or, if it is fading out, remembers it: those are drawn after all others (RS_vegetationDrawFadingTrees).
void RS_vegetationDrawTreeObject(int mode, int number, Matrix34 matrix, unsigned int alpha)
{
    if (mode != DRAW_NORMAL)
        return;

    unsigned short flags = current_vegetation.placed_trees[number].flags;
    unsigned int kind = flags & PLACED_TREE_KIND;
    float scale = current_vegetation.random_scales[flags >> PLACED_TREE_SCALE_SHIFT & PLACED_TREE_SCALE];
    const Sphere *sphere = &current_vegetation.trees[kind].sphere;
    MatrixValue to_view = *(MatrixValue *)matrix;
    MatrixValue normals;
    Vec3 center;

    to_view.matrix[0][1] *= scale;
    to_view.matrix[1][1] *= scale;
    to_view.matrix[2][1] *= scale;
    PSMTXMultVec(&center, to_view.matrix, &sphere->center);

    ViewCamera *camera = current_view->camera;

    if (!RS_viewSeesSphere(camera, center, sphere->radius * scale))
        return;
    PSMTXConcat(to_view.matrix, camera->view_matrix[0], to_view.matrix);

    if (alpha < 255) {
        if (current_vegetation.fading_tree_count < MAX_FADING_TREES) {
            current_vegetation.fading_tree_kinds[current_vegetation.fading_tree_count] = kind;
            current_vegetation.fading_tree_alphas[current_vegetation.fading_tree_count] = alpha;
            current_vegetation.fading_tree_matrices[current_vegetation.fading_tree_count] = to_view;
            current_vegetation.fading_tree_count++;
        }
        return;
    }

    // The matrix for the normals does not have the tree's own height
    float inverse_scale = RS_estimateInverse(scale);
    int first_pass;
    int last_pass;

    normals = to_view;
    normals.matrix[0][1] *= inverse_scale;
    normals.matrix[1][1] *= inverse_scale;
    normals.matrix[2][1] *= inverse_scale;

    int is_first = 1;

    RS_vegetationProjectedLightBegin();

    VegetationBundle *bundle = current_vegetation.tree_bundle;

    RS_vegetationGetTreePasses(&first_pass, &last_pass, 1, bundle);
    for (int pass = first_pass; pass <= last_pass; pass++) {
        int shader = pass == TREE_PASS_TRUNKS ? current_vegetation.trunk_shader : current_vegetation.leaves_shader;

        if (shader == 255)
            continue;
        RS_vegetationSetupTrees(1, is_first, 0, bundle, pass, shader);
        if (is_first) {
            GXLoadPosMtxImm(to_view.matrix, POSITION_MATRIX_0);
            is_first = 0;
            GXLoadNrmMtxImm(normals.matrix, POSITION_MATRIX_0);
            RS_setColumn(to_view, 3, zero_vector);
            GXLoadTexMtxImm(to_view.matrix, TEXTURE_MATRIX_0, MATRIX_IS_3X4);
        }
        if (pass == TREE_PASS_LEAVES_BACK) { // its normals point the other way
            fn_8003ED14(normals.matrix, -1.0f);
            GXLoadNrmMtxImm(normals.matrix, POSITION_MATRIX_0);
        }

        unsigned short part = bundle->first_shader_parts[kind][shader];
        unsigned short end_part = bundle->first_shader_parts[kind][shader + 1];

        for (; part < end_part; part++)
            RS_callDisplayList(bundle->parts[part].batch->display_list.commands, bundle->parts[part].batch->display_list.size);
        RS_vegetationEndTrees();
    }
    RS_vegetationProjectedLightEnd();
}

// Whether a part comes before the end of those that are drawn.
inline bool RS_isPartBefore(unsigned short part, unsigned short end_part)
{
    return part < end_part;
}

// Draws the trees that fade out, which RS_vegetationDrawTreeObject has remembered.
void RS_vegetationDrawFadingTrees()
{
    if (current_vegetation.settings->uses_sprites)
        return;
    if (!current_vegetation.tree_count)
        return;

    VegetationBundle *bundle = current_vegetation.tree_bundle;
    MatrixValue normals;
    int first_pass;
    int last_pass;

    RS_mtxIdentity(normals.matrix);
    RS_vegetationGetTreePasses(&first_pass, &last_pass, 0, bundle);
    for (unsigned int i = 0; i < current_vegetation.fading_tree_count; i++) {
        unsigned int kind = current_vegetation.fading_tree_kinds[i];
        int is_first = 1;

        for (int pass = first_pass; pass <= last_pass; pass++) {
            int shader = pass == TREE_PASS_TRUNKS ? current_vegetation.trunk_shader : current_vegetation.leaves_shader;

            if (shader == 255)
                continue;
            RS_vegetationSetupTrees(0, is_first, 0, bundle, pass, shader);
            if (is_first) {
                MatrixValue &to_view = current_vegetation.fading_tree_matrices[i];

                GXLoadPosMtxImm(to_view.matrix, POSITION_MATRIX_0);
                normals = to_view;

                float x = normals.matrix[0][1];
                float y = normals.matrix[1][1];
                float z = normals.matrix[2][1];
                float inverse = RS_estimateInverseSqrt(x * x + y * y + z * z);

                normals.matrix[0][1] = x * inverse;
                normals.matrix[1][1] = y * inverse;
                normals.matrix[2][1] = z * inverse;
                is_first = 0;
                GXLoadNrmMtxImm(normals.matrix, POSITION_MATRIX_0);
                RS_setPosition(to_view.matrix, zero_vector);
                GXLoadTexMtxImm(to_view.matrix, TEXTURE_MATRIX_0, MATRIX_IS_3X4);
            }
            if (pass == TREE_PASS_LEAVES_BACK) { // its normals point the other way
                fn_8003ED14(normals.matrix, -1.0f);
                GXLoadNrmMtxImm(normals.matrix, POSITION_MATRIX_0);
            }
            RS_constantColorSetAlpha(0, current_vegetation.fading_tree_alphas[i]);

            unsigned short part = bundle->first_shader_parts[kind][shader];
            unsigned short end_part = bundle->first_shader_parts[kind][shader + 1];

            for (; RS_isPartBefore(part, end_part); part++) {
                RS_callDisplayList(bundle->parts[part].batch->display_list.commands, bundle->parts[part].batch->display_list.size);
            }
            RS_vegetationEndTrees();
        }
    }
    current_vegetation.fading_tree_count = 0;
}

// Finds out where the camera is and how far it sees along the ground, counted in squares.
void RS_vegetationSetViewCorners(ViewCamera *camera)
{
    fn_8003E7F4(current_vegetation.view_corners, current_vegetation.world_to_cells, camera->corners, 5);
    current_vegetation.eye_column = fn_8003E69C(current_vegetation.view_corners[0].u.values[0]);
    current_vegetation.eye_row = fn_8003E69C(current_vegetation.view_corners[0].u.values[2]);
    RS_hullFromPoints(current_vegetation.view_corners, current_vegetation.view_outline, current_vegetation.view_outline_ends, 5);
    current_vegetation.view_width = RS_hullGetCornerTangent(current_vegetation.view_corners, current_vegetation.view_outline,
                                                            current_vegetation.view_outline_ends);
    current_vegetation.eye.RS_setDifference(camera->corners[0], current_landscape->data->corner);
    current_vegetation.eye.u.values[1] = 0.0f;
}

// Works out which columns of each row of squares the view sees. It follows both sides of the outline of what the view sees, like a renderer that fills a triangle:
// from the outline's first corner down to its last one, row after row. RS_tileViewFindSpans does the same for the tiles.
void RS_vegetationFindSpans()
{
    // For each side of the outline, as a part of the edge that it is on now: where the edge leaves the current row and the current column.
    float next_row[2];
    float next_column[2];
    int corners[2]; // of the outline: where the edge ends
    short columns[2];
    short previous_columns[2];
    float column_steps[2];
    short directions[2];
    float row_steps[2];
    short edge_row[1];
    next_column[0] = next_row[0] = next_column[1] = next_row[1] = 1.0f;
    corners[0] = corners[1] = -1;

    int first_row = fn_8003E69C(current_vegetation.view_outline[current_vegetation.view_outline_ends[SIDE_B_START]].u.values[2]);
    int count = fn_8003E69C(current_vegetation.view_outline[current_vegetation.view_outline_ends[SIDE_A_END]].u.values[2]) - first_row + 1;

    current_vegetation.eye_span = current_vegetation.eye_row - first_row;
    current_vegetation.first_span = 0;
    current_vegetation.last_span = count - 1;
    current_vegetation.eye_span = MIN(MAX(current_vegetation.eye_span, 0), current_vegetation.last_span);
    for (int i = 0; i < count; i++) {
        previous_columns[0] = columns[0];
        previous_columns[1] = columns[1];
        for (int side = 0; side <= 1; side++) {
            while (next_column[side] < next_row[side]) {
                next_column[side] += column_steps[side];
                columns[side] += directions[side] * 2 - 1;
            }
            if (next_column[side] >= 1.0f && next_row[side] >= 1.0f) {
                RS_vegetationNextEdge(side--, next_column, next_row, column_steps, row_steps, columns,
                                      previous_columns, edge_row, directions, corners);
            }
        }
        current_vegetation.visible_cells[i].RS_set(MIN(previous_columns[0], columns[0]), MAX(previous_columns[1], columns[1]));
        next_row[0] = MIN(next_row[0] + row_steps[0], 1.0f);
        next_row[1] = MIN(next_row[1] + row_steps[1], 1.0f);
        edge_row[0]++;
    }
}

// The next edge on one side (0: left, 1: right) of the outline of what the view sees: the parts of the edge where it leaves the current column and the current
// row, and how much further that is from one to the next. RS_tileViewNextEdge does the same for the tiles.
void RS_vegetationNextEdge(int side, float *next_column, float *next_row, float *column_steps, float *row_steps, short *columns,
    short *previous_columns, short *row, short *directions, int *corners)
{
    if (corners[side] == -1) {
        corners[side] = current_vegetation.view_outline_ends[1 - side];
        columns[side] = previous_columns[side] = fn_8003E69C(current_vegetation.view_outline[corners[side]].u.values[0]);
        *row = fn_8003E69C(current_vegetation.view_outline[corners[side]].u.values[2]);
    }

    int from = corners[side];
    int to;

    if (side == 0)
        to = --corners[0];
    else
        to = ++corners[side];

    // The outline ends here: the side stays at this column, as neither number changes any more
    if (from == current_vegetation.view_outline_ends[SIDE_A_END]) {
        row_steps[side] = 0.0f;
        next_row[side] = 0.0f;
        next_column[side] = 0.0f;
        return;
    }

    Vec3 start;
    Vec3 edge;

    start.u.values[0] = current_vegetation.view_outline[from].u.values[0];
    start.u.values[2] = current_vegetation.view_outline[from].u.values[2];
    edge.u.values[0] = current_vegetation.view_outline[to].u.values[0] - start.u.values[0];
    edge.u.values[2] = current_vegetation.view_outline[to].u.values[2] - start.u.values[2];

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

// Makes the list of the squares that the view sees, from the camera outwards, with the distance from the camera to the middle of each one.
void RS_vegetationListVisibleCells()
{
    Vec3 center;
    int column;
    int row;
    unsigned int count = 0;
    float eye_x = current_vegetation.eye.u.values[0];
    float eye_z = current_vegetation.eye.u.values[2];
    float scale = current_vegetation.cell_size * (1.0f / 128.0f);
    VegetationVisibleTile *tiles = current_vegetation.visible_tiles;

    RS_vegetationStartCellRuns(&column, &row);
    do {
        center.RS_set(((column << 7) + 64) * scale, 0.0f, ((row << 7) + 64) * scale);

        float x = center.u.values[0] - eye_x;
        float z = center.u.values[2] - eye_z;
        tiles[count].column = column;
        tiles[count].row = row;
        tiles[count].distance = x * x + z * z;
        if (count++ == VISIBLE_TILE_COUNT - 1)
            break;
        column += current_vegetation.column_step;
    } while (column != current_vegetation.end_column || RS_vegetationNextCellRun(&column, &row));
    current_vegetation.visible_tile_count = count;
}

// Writes down which trees the current view sees: near ones as models, those further away as pictures. The trees of a square are gone through from the nearest
// one on, so that each one can hide those behind it.
void RS_vegetationListTrees(ViewCamera *camera)
{
    if (current_vegetation.settings->uses_sprites)
        return;
    RS_nearTreesStartFrame();

    MatrixValue matrix;
    MatrixValue identity;
    Vec3 place;
    Vec3 corner;
    float distances[MAX_TREES_IN_CELL];
    unsigned char alpha;
    unsigned char picture_alpha;
    unsigned int nearest = 0;
    float eye_x = camera->position.u.values[0];
    float eye_z = camera->position.u.values[2];

    corner = current_landscape->data->corner;

    float near_distance = current_vegetation.settings->clip_dist * current_vegetation.settings->clip_dist;

    RS_mtxIdentity(identity.matrix);
    for (unsigned int i = 0; i < current_vegetation.visible_tile_count; i++) {
        int column = current_vegetation.visible_tiles[i].column;
        int row = current_vegetation.visible_tiles[i].row;

        if (column < 0 || column >= current_vegetation.column_count || row < 0 || row >= current_vegetation.row_count)
            continue;

        const unsigned short *first_trees = &current_vegetation.first_trees[column + row * current_vegetation.column_count];
        const PlacedTree *trees = &current_vegetation.placed_trees[first_trees[0]];
        unsigned int count = first_trees[1] - first_trees[0];
        unsigned int j;

        for (j = 0; j < count; j++) {
            // BUG: the trees count from the corner of the landscape and the camera does not, so this is only right where that corner is 0
            float x = trees[j].position.u.values[0] - eye_x;
            float z = trees[j].position.u.values[2] - eye_z;

            distances[j] = x * x + z * z;
        }

        for (j = 0; j < count; j++) {
            float distance = 1e37f;

            for (unsigned int k = 0; k < count; k++) {
                if (distances[k] < distance) {
                    distance = distances[k];
                    nearest = k;
                }
            }
            distances[nearest] = 1e37f;

            unsigned char kind = trees[nearest].flags & PLACED_TREE_KIND;
            VegetationTree *tree = &current_vegetation.trees[kind];

            if (trees[nearest].flags & PLACED_TREE_GONE)
                continue;

            matrix = identity;

            float scale = current_vegetation.random_scales[trees[nearest].flags >> PLACED_TREE_SCALE_SHIFT & PLACED_TREE_SCALE];

            matrix.matrix[1][1] = scale;
            place = trees[nearest].position;
            place.RS_add(corner);
            RS_mtxTranslate(matrix.matrix, &place);
            if (!RS_vegetationOccluderCanSee(current_vegetation.occluder, &place, 0, tree->leaves_radius))
                continue;

            RS_treeGetFadeAlphas(&alpha, &picture_alpha, distance);
            if (alpha && !RS_vegetationAddTreeModel(camera, kind, tree, &place, scale, matrix.matrix, distance, alpha, near_distance))
                continue;
            if (picture_alpha)
                RS_vegetationAddTreeSprite(camera, kind, tree, &place, matrix.matrix, current_vegetation.tree_pictures->pictures[kind]->width_scale,
                                           picture_alpha);

            place.u.values[1] += tree->size * scale;
            RS_vegetationOccluderAddCylinder(current_vegetation.occluder, &place, tree->trunk_radius, tree->is_small);
        }
    }
}

// Writes down a tree that a view sees as a model, and which parts of it are in view. Returns 0 if it is too near and is not drawn at all.
int RS_vegetationAddTreeModel(ViewCamera *camera, unsigned int kind, VegetationTree *tree, const Vec3 *place, float scale, Matrix34 matrix,
                              float distance, unsigned char alpha, float near_distance)
{
    Vec3 center;
    Vec3 way;

    if (distance < current_vegetation.near_tree_hide_square && !RS_nearTreesHadTree(place))
        return 0;

    const VegetationBundle *bundle = current_vegetation.tree_bundle;
    unsigned int end_part = bundle->first_parts[kind + 1];
    unsigned int word_count = bundle->part_word_count;
    unsigned short number = bundle->first_parts[kind];
    const VegetationPart *part = &bundle->parts[number];
    unsigned short offset = sizeof(VegetationGeometryItem);
    int hides_branches = current_vegetation.settings->branch_occlusion;
    int is_trunk_visible = RS_vegetationOccluderCanSee(current_vegetation.occluder, place, 0, tree->trunk_radius);
    unsigned int is_visible = is_trunk_visible;

    int is_near = distance < near_distance;

    current_vegetation.RS_getGeometryTree()->kind = kind | is_near << GEOMETRY_ITEM_NEAR_SHIFT;
    current_vegetation.RS_getGeometryTree()->alpha = alpha;

    unsigned short matrix_id = current_vegetation.render_stream->main_count;

    current_vegetation.RS_getGeometryTree()->matrix = matrix_id;

    way.RS_setDifference(*place, camera->draw_position);
    way.u.values[1] = 0.0f;
    RS_vec3Normalize(&way);

    for (unsigned short word = 0; word < word_count; word++) {
        unsigned int visible_parts = 0;
        int parts_left = end_part - number;

        if (parts_left > 32)
            parts_left = 32;

        unsigned short count = parts_left;
        unsigned int bit = 1;

        for (unsigned short i = 0; i < count; i++, number++, part++, bit <<= 1) {
            if (part->shader == current_vegetation.trunk_shader) {
                if (is_trunk_visible) {
                    center.RS_setAlong(*place, part->sphere.center, scale);
                    if (RS_viewSeesSphere(camera, center, part->sphere.radius * scale))
                        visible_parts |= bit;
                }
            } else if (part->shader == current_vegetation.leaves_shader) {
                center.u.values[0] = place->u.values[0] + part->sphere.center.u.values[0];
                center.u.values[1] = place->u.values[1] + part->sphere.center.u.values[1] * scale;
                center.u.values[2] = place->u.values[2] + part->sphere.center.u.values[2];
                if (RS_viewSeesSphere(camera, center, part->sphere.radius)) {
                    visible_parts |= bit;

                    // The more a branch points at the camera or away from it, the narrower it looks
                    float along = way.RS_dot(part->sphere.center);
                    float inverse = RS_estimateInverseSqrt(part->sphere.center.u.values[0] * part->sphere.center.u.values[0]
                                                           + part->sphere.center.u.values[2] * part->sphere.center.u.values[2]);
                    along = RS_abs(along * inverse);
                    along = (1.0f - along + along * 0.45f) * part->sphere.radius;

                    if (hides_branches && !RS_vegetationOccluderCanSee(current_vegetation.occluder, &center, 0, along))
                        visible_parts &= ~bit;
                }
            }
        }
        is_visible |= visible_parts;
        current_vegetation.geometry_trees->RS_getWord(offset) = visible_parts;
        offset += sizeof(visible_parts);
    }

    if (is_visible) {
        current_vegetation.geometry_trees->RS_next();
        current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], matrix);
        if (distance < current_vegetation.near_tree_remember_square)
            RS_nearTreesAdd(place);
    }
    return 1;
}

// Writes down a tree that a view sees as a picture: which one of its pictures, how far to blend to the next one, and which strips of it nearer trees do not hide.
void RS_vegetationAddTreeSprite(ViewCamera *camera, unsigned int kind, VegetationTree *tree, const Vec3 *place, Matrix34 matrix, float width_scale,
    unsigned char alpha)
{
    unsigned int visible_strips;

    RS_vegetationOccluderGetVisibleStrips(current_vegetation.occluder, place, &visible_strips, 8, width_scale * tree->sphere.radius);

    float x = current_view->camera->position.u.values[0] - place->u.values[0];
    float z = current_view->camera->position.u.values[2] - place->u.values[2];
    float squared = x * x + z * z;
    float inverse = 1.0f;

    if (squared != 0.0f)
        inverse = 1.0f / RS_sqrt(squared);
    x *= inverse;
    z *= inverse;

    // From which side it is seen: which of the 16 pictures, 22.5 degrees apart, and how far to blend to the next one. a and b are the sine and the cosine of
    // the angle to the first picture. First the half, then the quarter, so that both are positive; then which of the four pictures in it, from the sines of
    // 22.5, 45 and 67.5 degrees. The mask makes the first picture of the one behind the last picture
    float a = -x;
    float b = z;
    int side = 0;

    if (a < 0.0f) {
        b = -b;
        side = 8;
        a = -a;
    }
    if (b < 0.0f) {
        float new_a = -b;

        side |= 4;
        b = a;
        a = new_a;
    }

    int step = (a >= 0.38268f) + (a >= 0.707106f) + (a >= 0.923879f);
    unsigned short blend = (unsigned short)(a * current_vegetation.blend_axes[step].values[0] + b * current_vegetation.blend_axes[step].values[1]);

    side |= step;
    side = current_vegetation.blend_table[blend] + (side << 8) & 0x8fff;

    unsigned short kind_bits = kind << 12;

    current_vegetation.RS_getSpriteTree()->picture = kind_bits | side;
    current_vegetation.RS_getSpriteTree()->visible_strips = visible_strips;
    current_vegetation.RS_getSpriteTree()->alpha = alpha;

    unsigned short matrix_id = current_vegetation.render_stream->main_count;

    current_vegetation.RS_getSpriteTree()->matrix = matrix_id;
    current_vegetation.sprite_trees->RS_next();

    matrix[2][0] = -x;
    matrix[0][2] = x;
    matrix[0][0] = z;
    matrix[2][2] = z;
    PSMTXConcat(matrix, matrix, tree->sprite.corner_matrix);
    current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], matrix);
}

// Writes down which ferns the current view sees: near ones as models, those further away as pictures. Between the two, at the end and (if the level wants it)
// right in front of the camera they fade.
void RS_vegetationListFerns(ViewCamera *camera)
{
    if (current_vegetation.settings->uses_sprites) {
        RS_vegetationListPlacedPlants(camera);
        return;
    }
    if (current_vegetation.fern_count == 0)
        return;

    const Vec3 *corner = &current_landscape->data->corner;
    float corner_x = corner->u.values[0];
    float corner_z = corner->u.values[2];
    float eye_x = current_vegetation.eye.u.values[0] + corner_x;
    float eye_z = current_vegetation.eye.u.values[2] + corner_z;
    int fades_close_ones = current_vegetation.settings->fade_out_close_ferns;
    Matrix34 matrix;
    Matrix34 picture_matrix;
    Vec3 place;
    Vec3 cell_corner;
    Vec3 eye;
    Sphere sphere;
    unsigned int count;

    RS_mtxIdentity(matrix);

    VEGPosManager *manager = current_vegetation.fern_managers[current_view_number];

    eye.RS_setDifference(camera->position, *corner);
    for (Plant *plant = RS_plantCellFindFirstNear(manager, &eye, current_vegetation.settings->fern_to_nothing[0].end, &cell_corner, &count,
                                                  &sphere); plant; plant = RS_plantCellFindNextNear(manager, &cell_corner, &count, &sphere)) {
        if (count == 0 || !RS_viewSeesSphere(camera, sphere))
            continue;
        cell_corner.u.values[0] += corner_x;
        cell_corner.u.values[2] += corner_z;
        for (unsigned int i = 0; i < count; i++, plant++) {
            plant->RS_getPlace(place);
            place.RS_add(cell_corner);

            float x = place.u.values[0];
            float z = place.u.values[2];
            float distance = (x - eye_x) * (x - eye_x) + (z - eye_z) * (z - eye_z);

            if (distance >= current_vegetation.fern_to_nothing_end[0])
                continue;

            const float *turn = &current_vegetation.random_turns[plant->variation]; // cosine and sine
            unsigned char kind = plant->type;
            VegetationFern *fern = &current_vegetation.ferns[kind];

            matrix[0][0] = turn[0];
            matrix[2][0] = turn[1];
            matrix[0][2] = -turn[1];
            matrix[2][2] = turn[0];
            matrix[0][3] = place.u.values[0];
            matrix[1][3] = place.u.values[1];
            matrix[2][3] = place.u.values[2];
            place.RS_add(fern->sphere.center);
            if (!RS_sphereInView(&place, fern->sphere.radius, &camera->planes))
                continue;

            unsigned char picture_alpha;

            if (distance < current_vegetation.fern_to_sprite_end[0]) {
                unsigned char alpha;

                if (distance <= current_vegetation.fern_to_sprite_start[0]) {
                    if (fades_close_ones && distance <= current_vegetation.fern_from_nothing.end) {
                        if (distance <= current_vegetation.fern_from_nothing.start)
                            continue;
                        picture_alpha = 0;
                        alpha = RS_getFade(distance, current_vegetation.fern_from_nothing.start, current_vegetation.fern_from_nothing.scale * 255.0f);
                    } else {
                        alpha = 255;
                        picture_alpha = 0;
                    }
                } else {
                    // The picture appears first, then the model disappears.
                    unsigned short part = RS_getFade(distance, current_vegetation.fern_to_sprite_start[0],
                                                     current_vegetation.fern_to_sprite_scale[0] * 511.0f);

                    if (part <= 255) {
                        picture_alpha = part;
                        alpha = 255;
                    } else {
                        alpha = 511 - part;
                        picture_alpha = 255;
                    }
                }

                current_vegetation.RS_getGeometryFern()->kind = kind;
                current_vegetation.RS_getGeometryFern()->alpha = alpha;

                unsigned short model_matrix = current_vegetation.render_stream->main_count;

                current_vegetation.RS_getGeometryFern()->matrix = model_matrix;
                current_vegetation.geometry_ferns->RS_next();
                current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], matrix);
            } else if (distance < current_vegetation.fern_to_nothing_start[0])
                picture_alpha = 255;
            else
                picture_alpha = ~RS_getFade(distance, current_vegetation.fern_to_nothing_start[0],
                                            current_vegetation.fern_to_nothing_scale[0] * 255.99f);

            if (picture_alpha == 0)
                continue;

            // From which side it is seen, as in RS_vegetationAddTreeSprite, but the fern is turned
            float inverse = RS_estimateInverseSqrt(distance);
            float eye_way_x = (eye_x - x) * inverse;
            float eye_way_z = (eye_z - z) * inverse;
            float a = -eye_way_x * turn[0] - eye_way_z * turn[1];
            float b = eye_way_z * turn[0] - eye_way_x * turn[1];
            int side = 0;

            if (a < 0.0f) {
                b = -b;
                side = 8;
                a = -a;
            }
            if (b < 0.0f) {
                float new_a = -b;

                side |= 4;
                b = a;
                a = new_a;
            }

            int part = (a >= 0.38268f) + (a >= 0.707106f) + (a >= 0.923879f);

            unsigned short blend = (unsigned short)(a * current_vegetation.blend_axes[part].values[0]
                                                    + b * current_vegetation.blend_axes[part].values[1]);

            side |= part;
            side = current_vegetation.blend_table[blend] + (side << 8) & 0x8fff;
            matrix[2][0] = -eye_way_x;
            matrix[0][2] = eye_way_x;
            matrix[0][0] = eye_way_z;
            matrix[2][2] = eye_way_z;
            PSMTXConcat(picture_matrix, matrix, fern->sprite.corner_matrix);

            unsigned short kind_bits = kind << 12;

            current_vegetation.RS_getSpriteFern()->picture = kind_bits | side;
            current_vegetation.RS_getSpriteFern()->alpha = picture_alpha;

            unsigned short picture_matrix_id = current_vegetation.render_stream->main_count;

            current_vegetation.RS_getSpriteFern()->matrix = picture_matrix_id;
            current_vegetation.sprite_ferns->RS_next();
            current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], picture_matrix);
        }
    }
}

// Writes down which of the placed plants, those of the level data and the random ones, the current view sees, on a level with uses_sprites. Those
// of the last shader lie on the ground; the others stand, near ones as models, those further away as pictures.
void RS_vegetationListPlacedPlants(ViewCamera *camera)
{
    Matrix34 matrix;
    Matrix34 plant_matrix; // of its picture, or of a plant that lies on the ground
    Vec3 center;
    Vec3 normal;
    float x;
    float y;
    float z;
    float scale;
    int width;
    int height;
    const LandscapeCellHeights *heights;
    const LandscapeData *landscape = current_landscape->data;
    heights = landscape->map->heights;
    int last_shader = current_vegetation.fern_bundle->shader_count - 1;
    width = landscape->map->width;
    height = landscape->map->height;
    float height_step = landscape->height_range * (1.0f / 256.0f);
    const Vec3 *corner = &landscape->corner;
    float corner_x = corner->u.values[0];
    float corner_z = corner->u.values[2];
    float eye_x = current_vegetation.eye.u.values[0] + corner_x;
    float eye_z = current_vegetation.eye.u.values[2] + corner_z;
    float cell_scale = current_vegetation.cell_size * (1.0f / 65536.0f);

    RS_mtxIdentity(matrix);

    unsigned char model_alpha = current_vegetation.settings->tree_geom_alpha;
    unsigned char sprite_alpha = current_vegetation.settings->tree_sprite_alpha;

    for (unsigned int i = 0; i < current_vegetation.visible_tile_count; i++) {
        if (current_vegetation.visible_tiles[i].distance >= current_vegetation.fern_limit[0])
            continue;

        int column = current_vegetation.visible_tiles[i].column;
        int row = current_vegetation.visible_tiles[i].row;

        if (column < 0 || column >= width || row < 0 || row >= height)
            continue;

        int cell = column + row * width;
        const unsigned short *first_plants = &current_vegetation.first_placed_plants[cell];
        unsigned int first = first_plants[0];
        unsigned int count = first_plants[1] - first;
        const LandscapeCellHeights *cell_heights = &heights[cell];
        PlacedPlant *plant = &current_vegetation.placed_plants[first];
        float low = (float)cell_heights->low * height_step - 30.0f;
        float high = (float)cell_heights->high * height_step;

        unsigned char kind = plant->kind & PLACED_PLANT_KIND;

        // The first plant decides for the whole square: if it lies on the ground, the square is left out where such plants end
        if (current_vegetation.ferns[kind].shader == last_shader) {
            if (current_vegetation.visible_tiles[i].distance >= current_vegetation.fern_limit[last_shader ? 1 : 0])
                continue;
        }

        float left = (float)(short)column;
        float front = (float)(short)row;
        float cell_x = left * 65536.0f;
        float cell_z = front * 65536.0f;

        for (unsigned int j = 0; j < count; j++, plant++) {
            x = (float)plant->x;
            z = (float)plant->z;
            x = (cell_x + x) * cell_scale + corner_x;
            z = (cell_z + z) * cell_scale + corner_z;

            float distance = (x - eye_x) * (x - eye_x) + (z - eye_z) * (z - eye_z);

            kind = plant->kind & PLACED_PLANT_KIND;

            VegetationFern *fern = &current_vegetation.ferns[kind];
            unsigned int shader = fern->shader;
            unsigned char alpha;
            unsigned short part;
            int set = shader ? 1 : 0;

            if (distance >= current_vegetation.fern_to_nothing_end[set])
                continue;

            scale = 1.0f;

            if (shader != last_shader)
                scale = current_vegetation.random_scales[plant->kind >> PLACED_PLANT_SCALE_SHIFT];

            float range = high - low;

            // The height of a random plant is found out when it is near enough for the first time, and its rotation if it lies on the ground
            if (plant->y == 0) {
                RS_landscapeSampleHeight(x, z, &y, &normal);
                y -= corner->u.values[1];
                plant->y = (unsigned short)((y - low) * 65535.8f / range);
                if (shader == last_shader)
                    RS_placedPlantSetRotation(plant, &normal);
            }

            float y_scale = range * (1.0f / 65536.0f);

            y = (float)plant->y;
            y = y * y_scale + low + corner->u.values[1];

            center.RS_set(x, y, z);
            center.RS_addScaled(fern->sphere.center, scale);
            if (!RS_viewSeesSphere(camera, center, fern->sphere.radius * scale + fern->view_margin))
                continue;

            if (shader == last_shader) {
                if (distance >= current_vegetation.fern_to_sprite_end[set])
                    continue;

                plant_matrix[0][0] = (float)plant->rotation[0] * (1.0f / 127.0f);
                plant_matrix[1][0] = (float)plant->rotation[1] * (1.0f / 127.0f);
                plant_matrix[2][0] = (float)plant->rotation[2] * (1.0f / 127.0f);
                plant_matrix[0][1] = (float)plant->rotation[3] * (1.0f / 127.0f);
                plant_matrix[1][1] = (float)plant->rotation[4] * (1.0f / 127.0f);
                plant_matrix[2][1] = (float)plant->rotation[5] * (1.0f / 127.0f);
                plant_matrix[0][2] = (float)plant->rotation[6] * (1.0f / 127.0f);
                plant_matrix[1][2] = (float)plant->rotation[7] * (1.0f / 127.0f);
                plant_matrix[2][2] = (float)plant->rotation[8] * (1.0f / 127.0f);
                plant_matrix[0][3] = x;
                plant_matrix[1][3] = y;
                plant_matrix[2][3] = z;

                if (distance <= current_vegetation.fern_to_sprite_start[set])
                    alpha = 180;
                else {
                    part = RS_getFade(distance, current_vegetation.fern_to_sprite_start[set], current_vegetation.fern_to_sprite_scale[set] * 179.99f);

                    alpha = 179 - part;
                }

                current_vegetation.RS_getGeometryFern()->kind = kind;
                current_vegetation.RS_getGeometryFern()->alpha = alpha;

                unsigned short model_matrix = current_vegetation.render_stream->main_count;

                current_vegetation.RS_getGeometryFern()->matrix = model_matrix;
                current_vegetation.geometry_ferns->RS_next();
                current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], plant_matrix);
                continue;
            }

            if (plant->kind & 1 << PLACED_PLANT_HAS_SHADOW_SHIFT) { // it has a shadow: somewhere between the one for the old direction of the light and the one for the new direction
                if (plant->light_change_count != current_vegetation.light_change_count)
                    RS_placedPlantUpdateShadow(plant, fern, scale, x, y, z);

                float light_part = current_vegetation.light_turn;
                float old_rise = (float)plant->old_shadow_rise * (1.0f / 256.0f);
                float new_rise = (float)plant->shadow_rise * (1.0f / 256.0f);
                float old_length = (plant->shadow_lengths >> 20) * (1.0f / 32.0f);
                float new_length = (plant->shadow_lengths >> 8 & 0xfff) * (1.0f / 32.0f);

                current_vegetation.RS_getLightItem()->kind = kind;
                current_vegetation.RS_getLightItem()->shadow_rise = old_rise + light_part * (new_rise - old_rise);
                current_vegetation.RS_getLightItem()->shadow_length = old_length + light_part * (new_length - old_length);
                current_vegetation.RS_getLightItem()->place.u.values[0] = x;
                current_vegetation.RS_getLightItem()->place.u.values[1] = y;
                current_vegetation.RS_getLightItem()->place.u.values[2] = z;
                current_vegetation.fern_shadows->RS_next();
            }
            if (!RS_viewSeesSphere(camera, center, fern->sphere.radius * scale))
                continue;

            matrix[1][1] = scale;
            matrix[0][0] = matrix[2][2] = 1.0f;
            matrix[2][0] = matrix[0][2] = 0.0f;
            matrix[0][3] = x;
            matrix[1][3] = y;
            matrix[2][3] = z;

            unsigned char picture_alpha;

            if (distance < current_vegetation.fern_to_sprite_end[set]) {
                if (distance <= current_vegetation.fern_to_sprite_start[set]) {
                    alpha = model_alpha;
                    picture_alpha = 0;
                } else {
                    // The picture appears first, then the model disappears.
                    part = RS_getFade(distance, current_vegetation.fern_to_sprite_start[set], current_vegetation.fern_to_sprite_scale[set] * 511.0f);

                    if (part <= 255) {
                        alpha = model_alpha;
                        picture_alpha = MIN(part, sprite_alpha);
                    } else {
                        alpha = MIN(511 - part, model_alpha);
                        picture_alpha = sprite_alpha;
                    }
                }

                current_vegetation.RS_getGeometryFern()->kind = kind;
                current_vegetation.RS_getGeometryFern()->alpha = alpha;

                unsigned short model_matrix = current_vegetation.render_stream->main_count;

                current_vegetation.RS_getGeometryFern()->matrix = model_matrix;
                current_vegetation.geometry_ferns->RS_next();
                current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], matrix);
            } else if (distance < current_vegetation.fern_to_nothing_start[set])
                picture_alpha = sprite_alpha;
            else {
                part = RS_getFade(distance, current_vegetation.fern_to_nothing_start[set], current_vegetation.fern_to_nothing_scale[set] * 255.99f);

                picture_alpha = MIN(sprite_alpha, 255 - part);
            }

            if (picture_alpha == 0)
                continue;

            // From which side it is seen, as in RS_vegetationAddTreeSprite
            float inverse = RS_estimateInverseSqrt(distance);
            float eye_way_x = (eye_x - x) * inverse;
            float eye_way_z = (eye_z - z) * inverse;
            float a = -eye_way_x;
            float b = eye_way_z;
            int side = 0;

            if (a < 0.0f) {
                b = -b;
                side = 8;
                a = -a;
            }
            if (b < 0.0f) {
                float new_a = -b;

                side |= 4;
                b = a;
                a = new_a;
            }

            int step = (a >= 0.38268f) + (a >= 0.707106f) + (a >= 0.923879f);
            unsigned short blend = (unsigned short)(a * current_vegetation.blend_axes[step].values[0]
                                                    + b * current_vegetation.blend_axes[step].values[1]);

            side |= step;
            side = current_vegetation.blend_table[blend] + (side << 8) & 0x8fff;
            matrix[2][0] = -eye_way_x;
            matrix[0][2] = eye_way_x;
            matrix[0][0] = eye_way_z;
            matrix[2][2] = eye_way_z;

            PSMTXConcat(plant_matrix, matrix, fern->sprite.corner_matrix);
            current_vegetation.RS_getSpriteFern()->picture = side | kind << 12;
            current_vegetation.RS_getSpriteFern()->alpha = picture_alpha;

            unsigned short picture_matrix_id = current_vegetation.render_stream->main_count;

            current_vegetation.RS_getSpriteFern()->matrix = picture_matrix_id;
            current_vegetation.sprite_ferns->RS_next();
            current_vegetation.render_stream->RS_addMatrix(camera->view_matrix[0], plant_matrix);
        }
    }
}

// Gives a plant that lies on the ground a random rotation and a random size: its y axis points straight out of the ground, but where the ground is too steep,
// it is tilted only as far as the settings allow. The numbers are kept in units of 1/127; what is above that becomes 127.
void RS_placedPlantSetRotation(PlacedPlant *plant, const Vec3 *normal)
{
    Vec3 random;
    Vec3 x_axis;
    Vec3 y_axis;
    Vec3 z_axis;
    float size = (float)RS_randIntRange(89, 255);

    y_axis = *normal;

    if (y_axis.u.values[1] < current_vegetation.slope_limit[0]) {
        const float sine = current_vegetation.slope_limit[1];
        const float cosine = current_vegetation.slope_limit[2];

        random.RS_set(y_axis.u.values[0], 0.0f, y_axis.u.values[2]);
        RS_vec3Normalize(&random);
        y_axis.RS_set(random.u.values[0] * sine, random.u.values[1] * sine + cosine, random.u.values[2] * sine);
    }

    // A random direction at right angles to it
    for (;;) {
        RS_randDirection(&random);
        x_axis.RS_setAlong(random, y_axis, -y_axis.RS_dot(random));
        if (x_axis.u.values[0] != 0.0f || x_axis.u.values[1] != 0.0f || x_axis.u.values[2] != 0.0f)
            break;
    }
    RS_vec3Normalize(&x_axis);
    RS_vec3Cross(&z_axis, &x_axis, &y_axis);

    plant->rotation[0] = (signed char)(size * x_axis.u.values[0]);
    plant->rotation[1] = (signed char)(size * x_axis.u.values[1]);
    plant->rotation[2] = (signed char)(size * x_axis.u.values[2]);
    plant->rotation[3] = (signed char)(size * y_axis.u.values[0]);
    plant->rotation[4] = (signed char)(size * y_axis.u.values[1]);
    plant->rotation[5] = (signed char)(size * y_axis.u.values[2]);
    plant->rotation[6] = (signed char)(size * z_axis.u.values[0]);
    plant->rotation[7] = (signed char)(size * z_axis.u.values[1]);
    plant->rotation[8] = (signed char)(size * z_axis.u.values[2]);
}

// The light has turned: works out how long the shadow of a plant of the level data is now and how high the ground is at its end. What it was for the previous
// direction of the light is kept if the plant has that.
void RS_placedPlantUpdateShadow(PlacedPlant *plant, VegetationFern *fern, float scale, float x, float y, float z)
{
    Vec3 top;
    Vec3 way;
    Vec3 middle;
    Vec3 from_middle;
    GroundHit hit;
    short rises[2];
    unsigned short lengths[2];
    float radius = fern->sphere.radius * scale;

    top.RS_set(x, y + (radius + radius), z);
    middle.RS_set(x, y + radius, z);

    unsigned int first = plant->light_change_count > current_vegetation.light_change_count - 2;

    if (first == 1) {
        rises[0] = plant->shadow_rise;
        lengths[0] = plant->shadow_lengths >> 8 & 0xfff;
    }
    for (unsigned int i = first; i <= 1; i++) {
        const Vec3 &direction = current_vegetation.light_directions[i];

        if (RS_rayHitsLandscape(&top, &direction, 100.0f, 4, &hit)) {
            const Vec3 &ground = hit.position;

            rises[i] = (short)((ground.u.values[1] - y) * 256.0f);
            way.RS_set(ground.u.values[0] - top.u.values[0], 0.0f, ground.u.values[2] - top.u.values[2]);
            from_middle.RS_setDifference(ground, middle);
        } else {
            way.RS_setAlong(top, direction, 100.0f);
            RS_landscapeSampleHeight(way.u.values[0], way.u.values[2], &way.u.values[1], 0);
            from_middle.RS_setDifference(way, middle);
            rises[i] = (short)((way.u.values[1] - y) * 256.0f);
            way.RS_set(way.u.values[0] - top.u.values[0], 0.0f, way.u.values[2] - top.u.values[2]);
        }
        lengths[i] = (unsigned short)(RS_vec3Length(&way) * 32.0f);
        fern->shadow_reach = MAX(fern->shadow_reach, RS_estimateSqrt(from_middle.RS_lengthSquared()) - radius);
    }

    unsigned int both = lengths[0] << 12 | lengths[1];

    plant->light_change_count = current_vegetation.light_change_count;
    plant->old_shadow_rise = rises[0];
    plant->shadow_rise = rises[1];
    plant->shadow_length_bytes[0] = both >> 16;
    plant->shadow_length_bytes[1] = both >> 8;
    plant->shadow_length_bytes[2] = both;
}

// Works out the squares of the distances where the trees and ferns fade. When the camera zooms in, they are larger. The scale turns a distance into a part of
// the way from start to end: 0 to 511 for the trees, 0 to 1 for the ferns.
void RS_vegetationUpdateFadeDistances(ViewCamera *camera)
{
    VegetationSettings *settings = current_vegetation.settings;
    float zoom = 1.0f / camera->distance_factor;
    float half_diagonal = (float)(int)current_vegetation.cell_size * 0.70710677f; // of a square of the ground
    float zoom_squared = zoom * zoom;
    float height_factor = RS_vegetationGetFernDistanceFactor(camera);

    height_factor *= height_factor;
    if (current_vegetation.tree_count) {
        if (settings->tree_to_sprite.end > settings->tree_to_sprite.start) {
            current_vegetation.tree_to_sprite.start = settings->tree_to_sprite.start * settings->tree_to_sprite.start * zoom_squared;
            current_vegetation.tree_to_sprite.end = settings->tree_to_sprite.end * settings->tree_to_sprite.end * zoom_squared;
            current_vegetation.tree_to_sprite.scale = 511.0f / (current_vegetation.tree_to_sprite.end - current_vegetation.tree_to_sprite.start);
        }
    }
    if (current_vegetation.fern_count) {
        for (int i = 0; i < (current_vegetation.fern_bundle->shader_count > 1 ? 2 : current_vegetation.fern_bundle->shader_count); i++) {
            if (settings->fern_to_sprite[i].end > settings->fern_to_sprite[i].start) {
                current_vegetation.fern_to_sprite_start[i] = settings->fern_to_sprite[i].start * settings->fern_to_sprite[i].start * zoom_squared * height_factor;
                current_vegetation.fern_to_sprite_end[i] = settings->fern_to_sprite[i].end * settings->fern_to_sprite[i].end * zoom_squared * height_factor;
                current_vegetation.fern_to_sprite_scale[i] = 1.0f / (current_vegetation.fern_to_sprite_end[i]
                                                                     - current_vegetation.fern_to_sprite_start[i]);
            }
            if (settings->fern_to_nothing[i].end > settings->fern_to_nothing[i].start) {
                current_vegetation.fern_to_nothing_start[i] = settings->fern_to_nothing[i].start * settings->fern_to_nothing[i].start * zoom_squared;
                current_vegetation.fern_to_nothing_end[i] = settings->fern_to_nothing[i].end * settings->fern_to_nothing[i].end * zoom_squared;
                current_vegetation.fern_to_nothing_scale[i] = 1.0f / (current_vegetation.fern_to_nothing_end[i]
                                                                      - current_vegetation.fern_to_nothing_start[i]);

                float limit = settings->fern_to_nothing[i].end * zoom + half_diagonal;

                current_vegetation.fern_limit[i] = limit * limit;
            }
        }
    }
}

// The squares that a view sees, from the camera outwards: gives the first square of the next piece. Each row is cut in two at the camera's column, and the
// right piece comes before the left one; the rows go from the camera's to the first one, then from there to the last one. Returns 0 if there are no more.
int RS_vegetationNextCellRun(int *column, int *row)
{
    int step;

    if (current_vegetation.column_step > 0 && current_vegetation.visible_cells[current_vegetation.next_span].first < current_vegetation.eye_column) {
        *column = MIN(current_vegetation.visible_cells[current_vegetation.next_span].last, current_vegetation.eye_column - 1);
        step = -1;
        current_vegetation.end_column = current_vegetation.visible_cells[current_vegetation.next_span].first - 1;
    } else {
        *row += current_vegetation.span_step;
        current_vegetation.next_span += current_vegetation.span_step;
        if (current_vegetation.next_span == current_vegetation.end_span) {
            if (current_vegetation.span_step > 0 || current_vegetation.span_step < 0 && current_vegetation.last_span == current_vegetation.eye_span)
                return 0;
            current_vegetation.span_step = 1;
            current_vegetation.end_span = current_vegetation.last_span + 1;
            current_vegetation.next_span = current_vegetation.eye_span + 1;
            *row = current_vegetation.eye_row + 1;
        }

        if (current_vegetation.visible_cells[current_vegetation.next_span].last >= current_vegetation.eye_column) {
            *column = MAX(current_vegetation.visible_cells[current_vegetation.next_span].first, current_vegetation.eye_column);
            step = 1;
            current_vegetation.end_column = current_vegetation.visible_cells[current_vegetation.next_span].last + 1;
        } else {
            *column = MIN(current_vegetation.visible_cells[current_vegetation.next_span].last, current_vegetation.eye_column - 1);
            step = -1;
            current_vegetation.end_column = current_vegetation.visible_cells[current_vegetation.next_span].first - 1;
        }
    }
    current_vegetation.column_step = step;
    return 1;
}

// Draws the layer of ferns that covers the ground.
void RS_vegetationDrawFernLayer()
{
    short unused[3]; // UNUSED

    RS_vegetationDrawFernLayerStrips();
}

// Draws the layer of ferns that covers the ground under the trees: in each run of squares that the view sees one strip, over the longest stretch where trees stand.
void RS_vegetationDrawFernLayerStrips()
{
    if (!current_vegetation.settings->fern_layer)
        return;
    RS_vegetationSetupFernLayer();

    float size = current_vegetation.cell_size;
    float scale = size * (1.0f / 128.0f);
    const VegetationVisibleTile *tile = current_vegetation.visible_tiles;
    const VegetationVisibleTile *end = tile + current_vegetation.visible_tile_count;

    while (tile < end) {
        short run_first; // columns
        short run_last;
        short run_row;

        tile = RS_getRun(run_first, run_last, run_row, tile, end);

        // What is not in the landscape is left out
        if (run_row < 0 || run_row >= current_vegetation.row_count)
            continue;
        run_first = run_first < 0 ? 0 : run_first;
        run_last = run_last > current_vegetation.column_count - 2 ? current_vegetation.column_count - 2 : run_last;
        if (run_last < run_first)
            continue;

        // The longest stretch of squares with trees
        short first = 0;
        short last = -1;
        short length = 0;
        int is_in_trees = 0;
        short column;

        for (column = run_first; column <= run_last; column++) {
            const unsigned short *square = &current_vegetation.first_trees[column + run_row * current_vegetation.column_count];

            if (square[2] != square[0]) { // there are trees in this square or in the next one
                if (!is_in_trees) {
                    length = 0;
                    is_in_trees = 1;
                }
                length++;
            } else if (is_in_trees) {
                if (length > last - first + 1) {
                    last = column - 1;
                    first = column - length;
                }
                is_in_trees = 0;
            }
        }
        if (is_in_trees && length > last - first + 1) {
            last = column - 1;
            first = column - length;
        }
        if (last < first)
            continue;

        float x = (first << 7) * scale;
        float z = (run_row << 7) * scale;
        int count = last - first + 2;

        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, (unsigned short)(count * 2));
        for (int i = 0; i < count; i++) {
            float height;

            RS_landscapeSampleHeight(x, z + size, &height, 0);
            RS_writePosition(x, height + scale * 1.3f, z + size);
            RS_writeSignedTexCoord(i * 2, 2);
            RS_landscapeSampleHeight(x, z, &height, 0);
            RS_writePosition(x, height + scale * 1.3f, z);
            RS_writeSignedTexCoord(i * 2, 0);
            x += size;
        }
    }
}

// Draws the canopy: a flat roof of leaves high over the squares that the view sees, one strip for each run of squares.
void RS_vegetationDrawCanopyStrips()
{
    if (!current_vegetation.settings->canopy)
        return;

    const VegetationVisibleTile *tile = current_vegetation.visible_tiles;
    const VegetationVisibleTile *end = tile + current_vegetation.visible_tile_count;
    Vec3 corner = current_landscape->data->corner;

    corner.u.values[1] += current_vegetation.settings->canopy_height;
    RS_vegetationSetupCanopy(&corner);
    GXSetClipMode(CLIPPING_OFF);
    while (tile < end) {
        short run_first; // columns
        short run_last;
        short run_row;

        tile = RS_getRun(run_first, run_last, run_row, tile, end);

        int count = run_last - run_first + 2;

        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, (unsigned short)(count * 2));
        for (int i = 0; i < count; i++) {
            RS_writePosition(run_first, run_row);
            RS_writeSignedTexCoord(i, 0);
            RS_writePosition(run_first, run_row + 1);
            RS_writeSignedTexCoord(i, 1);
            run_first++;
        }
    }
    GXSetClipMode(CLIPPING_ON);
    RS_vegetationEndCanopy();
}

// Draws the ferns that are seen as models, one shader of all of them after the other.
void RS_vegetationDrawFernModels(int is_solid)
{
    if (current_vegetation.fern_count == 0)
        return;
    if (RS_cacheStreamIsEmpty(current_vegetation.geometry_ferns))
        return;

    VegetationBundle *bundle = current_vegetation.fern_bundle;
    int is_new = 1;
    unsigned int alpha_to_draw = is_solid ? 255 : 0;
    unsigned char alpha_limit = 255 - alpha_to_draw; // everything below this is drawn as well

    RS_lightSetUse(current_vegetation.light_set);
    for (unsigned char shader = 0; shader < bundle->shader_count; shader++) {
        if (current_vegetation.settings->uses_sprites && shader == bundle->shader_count - 1)
            RS_lightSetUse(current_vegetation.decoration_light_set);
        RS_cacheStreamBeginRead(current_vegetation.geometry_ferns, is_solid, is_new);
        is_new = 0;
        RS_vegetationSetupFerns(is_solid, current_vegetation.render_stream, bundle, shader);
        do {
            const VegetationGeometryItem *item = current_vegetation.RS_getGeometryFern();
            int kind = item->kind;
            unsigned int alpha = item->alpha;

            if (alpha == alpha_to_draw || alpha < alpha_limit) {
                unsigned int part = bundle->first_shader_parts[kind][shader];
                unsigned int end_part = bundle->first_shader_parts[kind][shader + 1];

                if (part < end_part) {
                    unsigned int matrix = item->matrix;

                    if (!is_solid)
                        RS_constantColorSetAlpha(0, alpha);
                    loadPositionMatrix(matrix, 0);
                    loadNormalMatrixRow(matrix * 3, 0);
                    loadNormalMatrixRow(matrix * 3 + 1, 1);
                    loadNormalMatrixRow(matrix * 3 + 2, 2);
                    RS_callDisplayList(bundle->parts[part].batch->display_list.commands, bundle->parts[part].batch->display_list.size);
                }
            }
        } while (current_vegetation.geometry_ferns->RS_nextToRead());
    }
    RS_lightSetUse(1);
}

// Tells the graphics chip where the array for an attribute of the vertices is, straight away; fn_7F637410 would set the size of its entries as well.
inline void RS_loadArrayAddress(int attribute, const void *array)
{
    GXWGFifo[0].as_u16 = CP_POSITION_ARRAY + attribute - ATTRIBUTE_POSITION;
    GXWGFifo[0].as_u32 = OSCachedToPhysical(array);
}

// Draws the ferns that are seen as pictures: first those with one picture, then those that are changing into the picture of the next side and have two mixed.
// If decoration_light_set is not the usual one, 1, the first pass is left out and the second one draws them all.
void RS_vegetationDrawFernSprites(int is_solid)
{
    if (current_vegetation.fern_picture_count == 0)
        return;
    if (RS_cacheStreamIsEmpty(current_vegetation.sprite_ferns))
        return;

    int mixes_all = 1;

    if (current_vegetation.decoration_light_set == 1)
        mixes_all = 0;

    int is_new = 1;
    unsigned int alpha_to_draw = is_solid ? 255 : 0;
    unsigned char alpha_limit = 255 - alpha_to_draw; // everything below this is drawn as well

    for (unsigned char pass = 0; pass < 2; pass++) {
        RS_cacheStreamBeginRead(current_vegetation.sprite_ferns, is_solid, is_new);
        is_new = 0;
        RS_vegetationSetupSprites(is_solid, current_vegetation.render_stream, current_vegetation.fern_pictures->pictures[0],
                                  VEGETATION_MATERIAL_FERNS + pass);
        if (mixes_all && pass == 0)
            continue;
        do {
            const VegetationSpriteItem *item = current_vegetation.RS_getSpriteFern();
            unsigned int picture = item->kind_and_side;
            unsigned int alpha = item->alpha;
            unsigned int kind = picture; // kind_and_side as it is at first, and the kind of fern from below on

            if ((alpha == alpha_to_draw || alpha < alpha_limit) && (mixes_all || kind >> SPRITE_ITEM_BLENDS_SHIFT == pass)) {
                kind = picture >> SPRITE_ITEM_KIND_SHIFT & SPRITE_ITEM_KIND;
                unsigned int side = picture & SPRITE_ITEM_SIDE;
                const SidePictures *pictures = current_vegetation.fern_pictures->pictures[kind];
                unsigned int matrix = item->matrix;

                const unsigned char *count = pictures->piece_counts + pictures->strip_count * side;
                unsigned short corner = pictures->corner_count * side;

                GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                GXWGFifo[0].as_u32 = current_vegetation.ferns[kind].sprite.texture_commands[0][side];

                if (pass == 1) {
                    // The second half of the lists has what covers both pictures
                    count = pictures->piece_counts + pictures->strip_count * (side + VEGETATION_COLUMN_COUNT);
                    corner = pictures->corner_count * (side + VEGETATION_COLUMN_COUNT);
                    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                    GXWGFifo[0].as_u32 = current_vegetation.ferns[kind].sprite.texture_commands[1][side];
                    RS_constantColorSetGreen(3, current_vegetation.RS_getSpriteFern()->blend);
                }
                if (!is_solid)
                    RS_constantColorSetAlpha(0, alpha);
                loadPositionMatrix(matrix, 0);
                RS_loadArrayAddress(ATTRIBUTE_POSITION, pictures->pieces);
                RS_loadArrayAddress(ATTRIBUTE_TEXTURE_0, pictures->pieces);

                unsigned int rectangles = *count;

                // Each corner has the same number in both arrays, for its position and for its place in the texture
                GXBegin(PRIMITIVE_QUADS, 0, rectangles * 4);
                for (unsigned short i = 0; i < rectangles; i++) {
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                    GXWGFifo[0].as_u16 = corner;
                    GXWGFifo[0].as_u16 = corner++;
                }
            }
        } while (current_vegetation.sprite_ferns->RS_nextToRead());
    }
}

// Draws the trees that are seen as models: in each pass one shader of all trees, and of each one only the parts that are in view.
void RS_vegetationDrawTreeModels(int is_solid)
{
    if (current_vegetation.settings->uses_sprites)
        return;
    if (current_vegetation.tree_count == 0)
        return;
    if (RS_cacheStreamIsEmpty(current_vegetation.geometry_trees))
        return;

    VegetationBundle *bundle = current_vegetation.tree_bundle;
    unsigned int word_count = bundle->part_word_count;
    int is_new = 1;
    unsigned int alpha_to_draw = is_solid ? 255 : 0;
    unsigned char alpha_limit = 255 - alpha_to_draw; // everything below this is drawn as well
    int first_pass;
    int last_pass;

    RS_vegetationGetTreePasses(&first_pass, &last_pass, is_solid, bundle);

    int clip_state = CLIP_STATE_USUAL;

    for (int pass = first_pass; pass <= last_pass; pass++) {
        int shader = pass == TREE_PASS_TRUNKS ? current_vegetation.trunk_shader : current_vegetation.leaves_shader;

        if (shader == 255)
            continue;
        RS_cacheStreamBeginRead(current_vegetation.geometry_trees, is_solid, is_new);
        RS_vegetationSetupTrees(is_solid, is_new, current_vegetation.render_stream, bundle, pass, shader);
        is_new = 0;
        do {
            const VegetationGeometryItem *item = current_vegetation.RS_getGeometryTree();
            unsigned int alpha = item->alpha;

            if (alpha == alpha_to_draw || alpha < alpha_limit) {
                int is_near = item->kind & 1 << GEOMETRY_ITEM_NEAR_SHIFT;
                unsigned short number = bundle->first_parts[item->kind & 127];
                unsigned int matrix = item->matrix;
                const VegetationPart *part = &bundle->parts[number];
                unsigned short offset = sizeof(VegetationGeometryItem);

                if (pass == TREE_PASS_TRUNKS && is_near != clip_state) {
                    GXSetClipMode(is_near == 0);
                    clip_state = is_near;
                }
                if (!is_solid)
                    RS_constantColorSetAlpha(0, alpha);
                fn_7F63C510(matrix, POSITION_MATRIX_0);
                for (unsigned short word = 0; word < word_count; word++) {
                    unsigned int visible_parts = current_vegetation.geometry_trees->RS_getWord(offset);
                    unsigned short parts_left = 32;

                    offset += sizeof(visible_parts);
                    while (visible_parts) {
                        if (visible_parts & 1 && part->shader == shader)
                            RS_callDisplayList(bundle->parts[number].batch->display_list.commands, bundle->parts[number].batch->display_list.size);
                        visible_parts >>= 1;
                        number++;
                        parts_left--;
                        part++;
                    }
                    number += parts_left;
                    part += parts_left;
                }
            }
        } while (current_vegetation.geometry_trees->RS_nextToRead());
        if (clip_state != CLIP_STATE_USUAL) {
            GXSetClipMode(CLIPPING_ON);
            clip_state = CLIP_STATE_USUAL;
        }
        RS_vegetationEndTrees();
    }
}

// Draws the trees that are seen as pictures, in the same two passes as the ferns. A picture is made of eight upright strips; those that nearer trees hide are
// left out.
void RS_vegetationDrawTreeSprites(int is_solid)
{
    if (current_vegetation.settings->uses_sprites)
        return;
    if (current_vegetation.tree_count == 0)
        return;
    if (RS_cacheStreamIsEmpty(current_vegetation.sprite_trees))
        return;

    int is_new = 1;
    unsigned int alpha_to_draw = is_solid ? 255 : 0;
    unsigned char alpha_limit = 255 - alpha_to_draw; // everything below this is drawn as well
    int clip_state = CLIP_STATE_USUAL;

    for (unsigned char pass = 0; pass < 2; pass++) {
        RS_cacheStreamBeginRead(current_vegetation.sprite_trees, is_solid, is_new);
        is_new = 0;
        RS_vegetationSetupSprites(is_solid, current_vegetation.render_stream, current_vegetation.tree_pictures->pictures[0],
                                  VEGETATION_MATERIAL_TREES + pass);
        if (current_vegetation.settings->clip_sprite_dist == 0.0f) {
            GXSetClipMode(CLIPPING_OFF);
            clip_state = 0;
        }
        do {
            const VegetationSpriteItem *item = current_vegetation.RS_getSpriteTree();
            unsigned int picture = item->kind_and_side;
            unsigned int alpha = item->alpha;

            if ((alpha == alpha_to_draw || alpha < alpha_limit) && picture >> SPRITE_ITEM_BLENDS_SHIFT == pass) {
                unsigned int kind = picture >> SPRITE_ITEM_KIND_SHIFT & SPRITE_ITEM_KIND;
                unsigned int side = picture & SPRITE_ITEM_SIDE;
                const SidePictures *pictures = current_vegetation.tree_pictures->pictures[kind];
                unsigned int visible_strips = item->visible_strips;
                unsigned int matrix = item->matrix;

                const unsigned char *counts = pictures->piece_counts + pictures->strip_count * side;
                unsigned short next_corner = pictures->corner_count * side;

                GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                GXWGFifo[0].as_u32 = current_vegetation.trees[kind].sprite.texture_commands[0][side];

                if (pass == 1) {
                    // The second half of the lists has what covers both pictures
                    counts = pictures->piece_counts + pictures->strip_count * (side + VEGETATION_COLUMN_COUNT);
                    next_corner = pictures->corner_count * (side + VEGETATION_COLUMN_COUNT);
                    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
                    GXWGFifo[0].as_u32 = current_vegetation.trees[kind].sprite.texture_commands[1][side];
                    RS_constantColorSetGreen(3, current_vegetation.RS_getSpriteTree()->blend);
                }
                if (!is_solid)
                    RS_constantColorSetAlpha(0, alpha);
                fn_7F63C510(matrix, POSITION_MATRIX_0);
                fn_7F637410(ATTRIBUTE_POSITION, pictures->pieces, 2 * sizeof(short));
                fn_7F637410(ATTRIBUTE_TEXTURE_0, pictures->pieces, 2 * sizeof(short));

                for (unsigned int strip = 128; strip != 0; strip >>= 1) {
                    unsigned short corner = next_corner;
                    unsigned int pieces = *counts++;

                    next_corner += 32; // each strip has room for 8 pieces with 4 corners
                    if (visible_strips & strip && pieces) {
                        // Each corner has the same number in both arrays, for its position and for its place in the texture
                        GXBegin(PRIMITIVE_QUADS, 0, pieces * 4);
                        for (unsigned short i = 0; i < pieces; i++) {
                            GXWGFifo[0].as_u16 = corner;
                            GXWGFifo[0].as_u16 = corner++;
                            GXWGFifo[0].as_u16 = corner;
                            GXWGFifo[0].as_u16 = corner++;
                            GXWGFifo[0].as_u16 = corner;
                            GXWGFifo[0].as_u16 = corner++;
                            GXWGFifo[0].as_u16 = corner;
                            GXWGFifo[0].as_u16 = corner++;
                        }
                    }
                }
            }
        } while (current_vegetation.sprite_trees->RS_nextToRead());
        if (clip_state != CLIP_STATE_USUAL) {
            GXSetClipMode(CLIPPING_ON);
            clip_state = CLIP_STATE_USUAL;
        }
    }
}

// Draws the shadows of the ferns, each one as a picture that lies on the ground, on a level with VegetationSettings::uses_sprites.
void RS_vegetationDrawFernShadows()
{
    if (!current_vegetation.fern_shadows || RS_cacheStreamIsEmpty(current_vegetation.fern_shadows))
        return;

    Vec3 place;
    Vec3 side;
    Vec3 forward;
    Vec3 end;
    Vec3 half_sides[MAX_SHADOW_FERNS];
    unsigned int texture_commands[MAX_SHADOW_FERNS];
    const Vec3 *light = RS_shadowsGetLightDirection();

    side.RS_set(-light->u.values[2], 0.0f, light->u.values[0]);
    if (RS_abs(side.u.values[0]) < 0.000001f && RS_abs(side.u.values[2]) < 0.000001f)
        side.u.values[0] = 1.0f; // straight from above
    RS_vec3Normalize(&side);
    forward.RS_set(side.u.values[2], 0.0f, -side.u.values[0]);

    // The picture that shows them as the light does
    unsigned char picture = (unsigned char)(current_game->light_angles.y * ((float)VEGETATION_COLUMN_COUNT / 360.0f));
    picture = (VEGETATION_COLUMN_COUNT + VEGETATION_COLUMN_COUNT / 2 - picture) % VEGETATION_COLUMN_COUNT; // half a turn on, and they go the other way round

    RS_cacheStreamBeginRead(current_vegetation.fern_shadows, 0, 1);

    int texture_map = RS_vegetationSetupShadows();

    for (unsigned int i = 0; i < current_vegetation.fern_picture_count; i++) {
        half_sides[i].RS_setScaled(side, current_vegetation.ferns[i].sphere.radius);
        texture_commands[i] = current_vegetation.fern_pictures->pictures[i]->RS_getTexture(picture)->address & 0xffffff | (BP_TEXTURE_PIXELS >> 24) + texture_map << 24;
    }

    do {
        const VegetationLightItem *item = current_vegetation.RS_getLightItem();
        unsigned int kind = item->kind;
        float length = item->shadow_length;
        float rise = item->shadow_rise;

        place.u.values[0] = current_vegetation.RS_getLightItem()->place.u.values[0];
        place.u.values[1] = current_vegetation.RS_getLightItem()->place.u.values[1];
        place.u.values[2] = current_vegetation.RS_getLightItem()->place.u.values[2];
        GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
        GXWGFifo[0].as_u32 = texture_commands[kind];
        end.RS_setAlong(place, forward, length);
        end.u.values[1] += rise;
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(place.u.values[0] - half_sides[kind].u.values[0], place.u.values[1], place.u.values[2] - half_sides[kind].u.values[2]);
        RS_writeSignedTexCoord(0, 1);
        RS_writePosition(end.u.values[0] - half_sides[kind].u.values[0], end.u.values[1], end.u.values[2] - half_sides[kind].u.values[2]);
        RS_writeSignedTexCoord(0, 0);
        RS_writePosition(end.u.values[0] + half_sides[kind].u.values[0], end.u.values[1], end.u.values[2] + half_sides[kind].u.values[2]);
        RS_writeSignedTexCoord(1, 0);
        RS_writePosition(place.u.values[0] + half_sides[kind].u.values[0], place.u.values[1], place.u.values[2] + half_sides[kind].u.values[2]);
        RS_writeSignedTexCoord(1, 1);
    } while (current_vegetation.fern_shadows->RS_nextToRead());
}

// Makes the vegetation of a level, if it has one.
void RS_vegetationInit(LevelDataTable *table, GAME *game)
{
    RS_memClear(&current_vegetation, sizeof(current_vegetation));
    RS_placedPlantsInit(table, game);
    if (table->vegetation_models) {
        current_vegetation.settings = game->vegetation;
        current_vegetation.has_small_trees = current_landscape->data->corner_distance < 1.0f;
        current_vegetation.cell_size = (unsigned short)current_landscape->data->grids[1].cell_size;
        current_vegetation.max_trees_in_a_meta_tile = current_vegetation.settings->max_trees_in_a_meta_tile;
        RS_vegetationDataInit(table, game);
        RS_vegetationAddHitHandler();
        RS_vegetationStreamInit();
        RS_vegetationInitMaterials(game);
        current_vegetation.occluder = RS_vegetationOccluderCreate();
    }
}

// Releases the vegetation at the end of a level.
void RS_vegetationFree()
{
    if (current_vegetation.visible_cells) {
        RS_vegetationOccluderFree(current_vegetation.occluder);
        fn_7F3645D0();
        RS_vegetationStreamFree();
        RS_vegetationRemoveHitHandler();
        RS_vegetationDataFree();
        RS_memClear(&current_vegetation, sizeof(current_vegetation));
    }
}

// At the start of a frame: says which views are drawn. No tree fades out yet, and the lists of what is seen start empty.
void RS_vegetationStartFrame(int views)
{
    if (current_vegetation.visible_cells) {
        RS_vegetationSetDrawnViews(views);
        current_vegetation.is_new_frame = 1;
        current_vegetation.fading_tree_count = 0;
        RS_vegetationUpdateFernMargins();
    }
}

// Moves the ferns on in time: which one of the SWAY_FRAME_COUNT positions they are in. They go through all of them in 1.1 seconds.
void RS_vegetationUpdateSway(float seconds)
{
    if (!current_vegetation.visible_cells)
        return;
    current_vegetation.fern_time += seconds * 57.6f;
    if (current_vegetation.fern_time >= (float)SWAY_FRAME_COUNT)
        current_vegetation.fern_time -= (float)SWAY_FRAME_COUNT;
}

// While a view is drawn, after the solid things: draws the trees and ferns that shine through, the trees that fade out, and gives back the memory after the
// last view.
void RS_vegetationDrawTransparent()
{
    int view = current_view_number;

    if (!current_vegetation.visible_cells)
        return;
    if (!(current_vegetation.drawn_views >> view & 1))
        return;
    if (!draws_vegetation)
        return;

    RS_vegetationProjectedLightBegin();
    RS_vegetationDrawCanopy();
    RS_vegetationDrawFernSprites(0);
    RS_vegetationDrawFernModels(0);
    RS_vegetationDrawTreeSprites(0);
    RS_vegetationDrawTreeModels(0);
    RS_vegetationDrawFadingTrees();
    RS_vegetationDrawFernShadows();
    RS_vegetationProjectedLightEnd();
    if (main_renderer->RS_isLastView())
        RS_frameMemoryRemoveMark(frame_memory, &vegetation_memory_mark);
    current_vegetation.is_new_frame = 0;
}

// Draws the canopy.
void RS_vegetationDrawCanopy()
{
    int unused[4]; // UNUSED

    RS_vegetationDrawCanopyStrips();
}

// Hides the vegetation in a view, or shows it again. It is only shown if it was not hidden more often than shown.
void RS_vegetationSetViewportVisible(unsigned char view, int is_visible)
{
    if (current_vegetation.visible_cells) {
        if (is_visible) {
            if (--current_vegetation.disable_counts[view] == 0)
                current_vegetation.visible_views |= 1 << view;
        } else {
            if (++current_vegetation.disable_counts[view] == 1)
                current_vegetation.visible_views &= ~(1 << view);
        }
        RS_vegetationSetDrawnViews(current_vegetation.visible_views);
    }
}

// Sets which views the vegetation is drawn in, one bit for each. Those where it is not visible are left out.
void RS_vegetationSetDrawnViews(int views)
{
    int visible_views = current_vegetation.visible_views & views;

    if (visible_views != current_vegetation.active_views)
        current_vegetation.active_views = visible_views;
    current_vegetation.drawn_views = visible_views;
}

// Sets the two distances for the trees near a camera: a tree closer than hide_distance is only drawn if it was drawn closer than remember_distance in the last
// frame, too. So a tree that is suddenly right in front of the camera does not appear.
void RS_vegetationSetNearTreeDistances(float hide_distance, float remember_distance)
{
    current_vegetation.near_tree_hide_square = hide_distance * hide_distance;
    current_vegetation.near_tree_remember_square = remember_distance * remember_distance;
}

// Sets how many trees stand in a square of the ground at most, and keeps the old number for RS_vegetationRestoreTreeDensity. It has no effect: nothing
// else reads the number.
void RS_vegetationSetTreeDensity(int density)
{
    unsigned short last = current_vegetation.max_trees_in_a_meta_tile;

    current_vegetation.max_trees_in_a_meta_tile = density;
    current_vegetation.last_max_trees_in_a_meta_tile = last;
}

// As many trees stand in a square of the ground as before the last RS_vegetationSetTreeDensity.
void RS_vegetationRestoreTreeDensity()
{
    current_vegetation.max_trees_in_a_meta_tile = current_vegetation.last_max_trees_in_a_meta_tile;
}

// How high one of the placed trees is.
float RS_placedTreeGetHeight(unsigned int number)
{
    unsigned short flags = current_vegetation.placed_trees[number].flags;

    return current_vegetation.trees[flags & PLACED_TREE_KIND].size * current_vegetation.random_scales[flags >> PLACED_TREE_SCALE_SHIFT & PLACED_TREE_SCALE];
}

// How far a tree at a distance (squared) has changed into its picture. The picture appears first, then the model disappears.
void RS_treeGetFadeAlphas(unsigned char *alpha, unsigned char *picture_alpha, float distance)
{
    if (distance < current_vegetation.tree_to_sprite.end) {
        if (distance > current_vegetation.tree_to_sprite.start) {
            unsigned short part = RS_getFade(distance, current_vegetation.tree_to_sprite.start, current_vegetation.tree_to_sprite.scale);

            if (part <= 255) {
                *alpha = 255;
                *picture_alpha = part;
            } else {
                int rest = 511 - part;

                *alpha = rest;
                *picture_alpha = 255;
            }
        } else {
            *alpha = 255;
            *picture_alpha = 0;
        }
    } else {
        *alpha = 0;
        *picture_alpha = 255;
    }
}

// Remembers for the next frame that a tree is near the current view.
void RS_nearTreesAdd(const Vec3 *place)
{
    int view = current_view_number;
    unsigned int number = current_vegetation.near_tree_counts[view].count;

    if (number < MAX_NEAR_TREES) {
        current_vegetation.near_trees[view].places[number * 2] = place->u.values[0];
        current_vegetation.near_trees[view].places[number * 2 + 1] = place->u.values[2];
        current_vegetation.near_tree_counts[view].count++;
    }
}

// Whether a tree was near the current view in the last frame, too.
int RS_nearTreesHadTree(const Vec3 *place)
{
    unsigned int count = current_vegetation.near_tree_counts[current_view_number].last_count;
    const float *near_place = current_vegetation.near_trees[current_view_number].last_places;

    for (unsigned int i = 0; i < count; i++) {
        float x = *near_place++;
        float z = *near_place++;

        if (x == place->u.values[0] && z == place->u.values[2])
            return 1;
    }
    return 0;
}

// Before the first view of a frame: the trees that were near a view become those of the last frame, and the lists start empty again.
void RS_nearTreesStartFrame()
{
    if (current_view_number != 0)
        return;

    unsigned int count = RS_viewGetCount();

    for (unsigned int i = 0; i < count; i++) {
        float *places = current_vegetation.near_trees[i].places;

        current_vegetation.near_trees[i].places = current_vegetation.near_trees[i].last_places;
        current_vegetation.near_trees[i].last_places = places;
        current_vegetation.near_tree_counts[i].last_count = current_vegetation.near_tree_counts[i].count;
        current_vegetation.near_tree_counts[i].count = 0;
    }
}

// At the start of a frame: how much further than its radius each kind of fern may be out of the picture before it is left out (VegetationFern::view_margin), so
// that its shadow is still drawn. Those of the last shader, which lie on the ground, keep their number.
void RS_vegetationUpdateFernMargins()
{
    for (unsigned int i = 0; i < current_vegetation.fern_count; i++) {
        VegetationFern *fern = &current_vegetation.ferns[i];

        if (fern->shader != current_vegetation.fern_bundle->shader_count - 1) {
            if (fern->shadow_reach == 0.0f)
                fern->view_margin = fern->sphere.radius * 5.0f;
            else
                fern->view_margin = fern->shadow_reach + 4.0f;
        }
    }
}

// How much further away the ferns are drawn, as a factor: more when the camera is high above the ground.
float RS_vegetationGetFernDistanceFactor(ViewCamera *camera)
{
    float ground;

    if (current_vegetation.settings->uses_sprites)
        return 1.0f;

    const Vec3 &eye = camera->position;

    RS_landscapeSampleHeight(eye.u.values[0], eye.u.values[2], &ground, 0);

    float height = eye.u.values[1] - ground;
    float t = (fern_high_camera_height - height) / (fern_high_camera_height - fern_low_camera_height);

    return RS_clamp(t + (1.0f - t) * fern_high_camera_factor, 1.0f, fern_high_camera_factor);
}

// Starts to go through the squares that a view sees, at the one where the camera is, to the right. RS_vegetationNextCellRun goes on.
void RS_vegetationStartCellRuns(int *column, int *row)
{
    current_vegetation.next_span = current_vegetation.eye_span;
    current_vegetation.column_step = 1;
    current_vegetation.span_step = -1;
    *column = current_vegetation.eye_column;
    *row = current_vegetation.eye_row;
    current_vegetation.end_span = current_vegetation.first_span - 1;

    int last = current_vegetation.visible_cells[current_vegetation.next_span].last;

    current_vegetation.end_column = MAX(*column, last) + 1;
}

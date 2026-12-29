#include "asteroids/asteroid_field.h"
#include "math_asm.h"
#include "player/player.h"
#include "vegetation/vegetation.h"

// Looks whether a line hits a tree of the level, and where it hits the first one.
int RS_rayHitsTrees(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    int result;

    if (!(flags & RAY_TREES)) {
        result = 0;
    } else {
        Vec3 place;
        Vec3 way;

        place.RS_setDifference(*start, current_landscape->data->corner);
        way = *direction;
        RS_hitListPush(hit, 0);
        if (!RS_treeSearchFindFirst(&place, &way, length, 0.0f, !(flags & RAY_STARTS_INSIDE))) {
            RS_hitListPop(hit);
            result = 0;
        } else {
            hit->fraction = tree_search.distance / length;
            hit->distance = tree_search.distance;
            hit->position.RS_setAlong(*start, *direction, tree_search.distance);
            way.RS_setSum(tree_search.tip, current_landscape->data->corner);
            way.RS_setDifference(hit->position, way);
            RS_setConeNormal(hit->normal, way);
            RS_vec3Normalize(&hit->normal);
            hit->position_2 = hit->position;
            hit->normal_2 = hit->normal;
            hit->kind = 0;
            hit->hit_part = tree_search.hit_part;
            hit->object_handle = hit_source.landscape_handle;
            hit->hit_id = tree_search.tree | HIT_TREE;
            hit->room_model = 0;
            hit->part_volume = 0.0f;
            hit->object_volume = 0.0f;
            RS_hitListPop(hit);
            RS_hitListAdd(hit, hit);
            result = 1;
        }
    }
    return result;
}

// Looks whether something with a radius that moves along a line hits a tree of the level, and where it hits the first one: RS_rayHitsTrees for a ball.
int RS_sweepHitsTrees(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    int result;

    if (!(flags & RAY_TREES)) {
        result = 0;
    } else {
        Vec3 place;
        Vec3 way;

        place.RS_setDifference(*start, current_landscape->data->corner);
        way = *direction;
        RS_hitListPush(hit, 0);
        if (!RS_treeSearchFindFirst(&place, &way, length, radius, !(flags & RAY_STARTS_INSIDE))) {
            RS_hitListPop(hit);
            result = 0;
        } else {
            hit->fraction = tree_search.distance / length;
            hit->distance = tree_search.distance;
            hit->position_2.RS_setAlong(*start, *direction, tree_search.distance);
            way.RS_setSum(tree_search.tip, current_landscape->data->corner);
            way.RS_setDifference(hit->position_2, way);
            RS_setConeNormal(hit->normal, way);
            RS_vec3Normalize(&hit->normal);
            hit->position.RS_setAlong(hit->position_2, hit->normal, -radius);
            hit->normal_2 = hit->normal;
            hit->kind = 0;
            hit->hit_part = tree_search.hit_part;
            hit->object_handle = hit_source.landscape_handle;
            hit->hit_id = tree_search.tree | HIT_TREE;
            hit->room_model = 0;
            hit->part_volume = 0.0f;
            hit->object_volume = 0.0f;
            RS_hitListPop(hit);
            RS_hitListAdd(hit, hit);
            result = 1;
        }
    }
    return result;
}

static inline const VegetationTree &RS_getTreeKind(int number) { return current_vegetation.trees[number]; }

// Looks which tree something with a radius hits first that moves along a line, and leaves it in tree_search. For that a tree is a cone with its tip at
// the top.
int RS_treeSearchFindFirst(const Vec3 *start, const Vec3 *direction, float length, float radius, int is_from_outside)
{
    int column;
    int row;

    tree_search.hit_part = 1;
    tree_search.distance = length;
    RS_treeSearchListCells(start, direction, length, radius);

    int result = 0;

    while (RS_treeSearchNextCell(&column, &row)) {
        if (column >= 0 && column < current_vegetation.column_count && row >= 0 && row < current_vegetation.row_count) {
            const unsigned short *first = &current_vegetation.first_trees[column + row * current_vegetation.column_count];
            unsigned short number = first[0];
            const PlacedTree *tree = &current_vegetation.placed_trees[number];
            unsigned int count = first[1] - number;

            for (unsigned int i = 0; i < count; i++, number++, tree++) {
                Vec3 tip = tree->position;
                const VegetationTree &kind = RS_getTreeKind(tree->flags & PLACED_TREE_KIND);

                if (tree->flags & PLACED_TREE_GONE)
                    continue;

                tip.u.values[1] += kind.cone_height;
                tip.u.values[1] += kind.cone_inverse_sine * radius;

                float cosine_squared = kind.cone_cosine_squared;
                Vec3 from_tip;

                from_tip.RS_setDifference(*start, tip);

                // Where the line is on the cone: a * distance^2 + 2 * b * distance + c = 0.
                float a = direction->u.values[1] * direction->u.values[1] - cosine_squared;
                float b = direction->u.values[1] * from_tip.u.values[1] - cosine_squared * direction->RS_dot(from_tip);
                float c = from_tip.u.values[1] * from_tip.u.values[1] - cosine_squared * from_tip.RS_lengthSquared();
                float root = b * b - c * a;

                if (root <= 0.0f)
                    continue;

                float distance;

                if (RS_abs(a) < 1e-6f)
                    distance = -c / (b + b);
                else
                    distance = (RS_sqrt(root) - b) / a;
                if (distance < 0.0f) {
                    if (c >= 0.0f) { // the line starts inside of the cone
                        if (is_from_outside) { // then only if it goes further in
                            Vec3 normal;

                            from_tip.RS_setDifference(*start, tip);
                            RS_setConeNormal(normal, from_tip);
                            if (direction->RS_dot(normal) >= 0.0f)
                                continue;
                        }
                        tree_search.distance = 0.0f;
                        tree_search.tip = tip;
                        tree_search.hit_part = 129;
                        tree_search.tree = number;
                        return 1;
                    }
                } else if (distance < tree_search.distance) {
                    tree_search.distance = distance;
                    tree_search.tip = tip;
                    tree_search.tree = number;
                    result = 1;
                }
            }
        }
    }
    return result;
}

// Makes the list of the squares of ground whose trees something with a radius may hit that moves along a line, sorted by the distance.
void RS_treeSearchListCells(const Vec3 *start, const Vec3 *direction, float length, float radius)
{
    Vec3 low;
    Vec3 high;
    GroundHit found;
    int i;
    int column;
    int row;
    float margin = radius + current_vegetation.largest_cone_radius;
    float size = current_vegetation.cell_size;
    int first_column = fn_8003E69C(
        ((direction->u.values[0] >= 0.0f ? start->u.values[0] : start->u.values[0] + direction->u.values[0] * length) - margin) / size);
    int last_column = fn_8003E69C(
        ((direction->u.values[0] < 0.0f ? start->u.values[0] : start->u.values[0] + direction->u.values[0] * length) + margin) / size);
    int first_row = fn_8003E69C(
        ((direction->u.values[2] >= 0.0f ? start->u.values[2] : start->u.values[2] + direction->u.values[2] * length) - margin) / size);
    int last_row = fn_8003E69C(
        ((direction->u.values[2] < 0.0f ? start->u.values[2] : start->u.values[2] + direction->u.values[2] * length) + margin) / size);
    int count = 0;

    for (row = first_row; row <= last_row; row++) {
        for (column = first_column; column <= last_column; column++) {
            low.RS_set(column * size, -10000.0f, row * size);
            high.RS_set(low.u.values[0] + size, 10000.0f, low.u.values[2] + size);
            if (RS_hitsBox(found, start, direction, length, margin, low, high)) {
                int place = count;

                for (i = 0; i < count; i++) {
                    if (found.fraction * length <= tree_search.cells[i].distance) {
                        place = i;
                        break;
                    }
                }
                for (i = count - 1; i >= place; i--)
                    tree_search.cells[i + 1] = tree_search.cells[i];
                tree_search.cells[place].distance = found.fraction * length;
                tree_search.cells[place].column = column;
                tree_search.cells[place].row = row;
                count++;
                if (count == MAX_TREE_SEARCH_CELLS)
                    goto full; // no room for more
            }
        }
    }

full:
    tree_search.cell_count = count;
    tree_search.next_cell = 0;
}

// The next square of the ground for the search for a tree along a line. Returns 0 if there is none left, or if the hit so far is nearer than it.
int RS_treeSearchNextCell(int *column, int *row)
{
    const TreeSearchCell *cell = &tree_search.cells[tree_search.next_cell++];

    if (tree_search.next_cell > tree_search.cell_count || tree_search.distance <= cell->distance)
        return 0;
    *column = cell->column;
    *row = cell->row;
    return 1;
}

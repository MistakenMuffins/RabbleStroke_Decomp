#include "asteroids/asteroid_field.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "collision/edge_ray.h"
#include "collision/model_ray.h"
#include "effects/fx.h"
#include "hud/target_computer.h"
#include "level_data/level_objects.h"
#include "levels/level.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/generic_object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "tiles/tile_map.h"

// One of the three numbers of a vector.
#define RS_AXIS(vector, axis) (*((vector).u.values + (axis)))

#define SPHERE_VOLUME 4.1887903f // of a sphere with a radius of 1: 4/3 * pi

// Whether a place is in a box that is turned. box: velocity goes from its middle to a corner.
int RS_pointInTurnedBox(const Vec3 *place, const Transform *box)
{
    Vec3 way;

    way.RS_setDifference(*place, box->position);
    if (RS_abs(box->rotation[0].RS_dot(way)) <= box->velocity.u.values[0] && RS_abs(box->rotation[1].RS_dot(way)) <= box->velocity.u.values[1]
        && RS_abs(box->rotation[2].RS_dot(way)) <= box->velocity.u.values[2])
        return 1;
    return 0;
}

// Whether something with a radius that moves along a line hits a plane from its front side, and where.
unsigned char RS_sweepHitsPlane(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const float radius, float cosine,
                                const Vec3 *point, const Vec3 *normal)
{
    if (cosine >= 0.0f)
        return 0;

    float distance;
    float speed = -cosine; // towards the plane
    Vec3 way;
    way.RS_setDifference(*start, *point);
    float height = normal->RS_dot(way); // from the plane to the start
    if (height < 0.0f)
        return 0;

    height -= radius; // now from the plane to what moves
    if (height > length || length * speed < height)
        return 0;

    if (height <= 0.0f) { // it touches the plane already
        hit->fraction = 0.0f;
        float start_height = normal->u.values[0] * (start->u.values[0] - point->u.values[0]) + normal->u.values[1] * (start->u.values[1]
            - point->u.values[1])
            + normal->u.values[2] * (start->u.values[2] - point->u.values[2]);
        hit->position.u.values[0] = start->u.values[0] - normal->u.values[0] * start_height;
        hit->position.u.values[1] = start->u.values[1] - normal->u.values[1] * start_height;
        hit->position.u.values[2] = start->u.values[2] - normal->u.values[2] * start_height;
        hit->distance = 0.0f;
        hit->position_2.RS_setAlong(hit->position, *normal, radius);
        return HIT_PART_POLYGON | HIT_PART_INSIDE;
    }

    distance = height / speed;
    if (distance < 0.0f)
        distance = 0.0f;
    distance = distance < length ? distance : length;
    hit->fraction = distance / length;
    hit->distance = distance;
    hit->position_2.RS_setAlong(*start, *direction, distance);
    hit->position.RS_setBehind(hit->position_2, *normal, radius);
    return HIT_PART_POLYGON;
}

// The two axes in which a polygon with this normal looks largest: those other than the one that the normal follows most. They change places if the normal
// goes the other way, so that the edges run round the polygon in the same direction for both.
static inline void RS_getPlaneAxes(const Vec3 *normal, int *u, int *v)
{
    float x = RS_abs(normal->u.values[0]);
    float y = RS_abs(normal->u.values[1]);
    float z = RS_abs(normal->u.values[2]);
    int axis;

    if (x > y)
        axis = x > z ? 0 : 2;
    else
        axis = y > z ? 1 : 2;
    if (normal->u.values[axis] > 0.0f) {
        *u = other_axes[axis][0];
        *v = other_axes[axis][1];
    } else {
        *u = other_axes[axis][1];
        *v = other_axes[axis][0];
    }
}

// Whether a place on the plane of a polygon is in the polygon. Looks at both from the side on which the polygon is largest, and counts how many edges a line
// from the place along v crosses.
int RS_pointInPolygon(const Vec3 *place, int point_count, const Vec3 *points, const unsigned short *indices, int stride, const Vec3 *normal,
    unsigned int *edges)
{
    int u;
    int v;
    // These three are in the plane of the two axes.
    Vec2 center; // the place
    Vec2 along; // the edge
    Vec2 to_place; // from the start of the edge

    *edges = 0;
    RS_getPlaneAxes(normal, &u, &v);

    unsigned int edge = 1;
    int last_up = -1; // whether the last edge that the line met goes up, to larger u; -1: there was none yet
    int crossings = 0;

    center.values[0] = RS_AXIS(*place, u);
    center.values[1] = RS_AXIS(*place, v);

    int current = *indices;
    const int first = current;

    do {
        indices += stride;
        point_count--;

        const int next = point_count > 0 ? *indices : first;
        float from_end = -RS_AXIS(points[next], u);

        to_place.values[0] = along.values[0] = -RS_AXIS(points[current], u);

        float from_start = to_place.values[0];

        from_start += center.values[0];
        along.values[0] -= from_end;
        from_end += center.values[0];
        if (from_start != 0.0f || from_end != 0.0f) {
            to_place.values[1] = along.values[1] = -RS_AXIS(points[current], v);
            to_place.values[0] += center.values[0];
            along.values[1] += RS_AXIS(points[next], v);
            to_place.values[1] += center.values[1];

            float cross = to_place.values[0] * along.values[1] - to_place.values[1] * along.values[0];
            int is_inside = cross < 0.0f; // on the inner side of this edge

            if (!is_inside)
                *edges |= edge;
            if (along.values[0] != 0.0f) {
                int is_up = along.values[0] > 0.0f;

                if (last_up < 0 || last_up != is_up) {
                    // Whether the place is below the start and the end of the edge: only if it is between them does the line cross it.
                    int is_below_start = from_start < 0.0f;
                    int is_below_end = from_end < 0.0f;

                    if (from_start == 0.0f || from_end == 0.0f || (is_below_start != 0) ^ (is_below_end != 0)) {
                        last_up = is_up;
                        if (cross != 0.0f) {
                            // The same for the far end of the line, 10,000 away. If it is on the other side of the edge, the line crosses it.
                            int is_far_inside = cross - along.values[0] * 10000.0f < 0.0f;

                            if ((is_inside != 0) ^ (is_far_inside != 0))
                                crossings++;
                        } else {
                            crossings += is_up;
                        }
                    }
                }
            }
        }
        current = next;
        edge <<= 1;
    } while (point_count > 0);
    return crossings & 1;
}

// Looks which edge or corner of a polygon something with a radius hits first when it moves along a line. Each edge is a tube, and each corner a ball, as thick
// as the radius; the line then has to hit one of these. RS_sweepHitsTriangleEdges is the same for the triangles of the ground.
unsigned char RS_sweepHitsPolygonEdges(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, unsigned int edges,
                                       int point_count, const Vec3 *points, const unsigned short *indices, int stride)
{
    if (!edges)
        return 0;

    int first = indices[0];
    int next = first;
    float nearest = 1e37f;
    int result = 0;

    for (; edges && point_count > 0; edges >>= 1) {
        int current = next;

        indices += stride;
        if (--point_count > 0)
            next = *indices;
        else
            next = first;
        if (!(edges & 1))
            continue;

        const Vec3 &from = points[current];
        const Vec3 &to = points[next];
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
            continue;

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

// Looks which box or sphere of a model's shape is hit first, by a line or by something with a radius that moves along it. part: gets that one.
int RS_rayHitsVolumes(GroundHit *hit, const ModelVolumes *volumes, const Vec3 *direction, const Vec3 *start, float *length, float radius, int flags,
    ModelHitPart *part)
{
    float size = 0.0f;
    float left = *length;
    int is_any_hit = 0;
    GroundHit found;
    GroundHit best;

    const ModelVolume *volume;
    int i;

    for (i = 0, volume = volumes->volumes; i < volumes->count; i++) {
        int is_hit;

        switch (volume->type) {
        case VOLUME_BOX: {
            const ModelVolumeBox *box = &volume->box;

            if (radius == 0.0f)
                is_hit = RS_lineHitsTurnedBox(&found, start, direction, left, box->axes, &box->center, &box->half_size, flags);
            else
                is_hit = RS_radiusHitsTurnedBox(&found, start, direction, left, radius, box->axes, &box->center, &box->half_size, flags);
            if (is_hit) {
                size = box->half_size.u.values[0] * box->half_size.u.values[1] * box->half_size.u.values[2] * 8.0f;
                part->volume = volume;
            }
            volume = volume->RS_getAfterBox();
            break;
        }
        case VOLUME_SPHERE: {
            const Sphere *sphere = &volume->sphere;

            if (radius == 0.0f)
                is_hit = RS_rayHitsSphere(&found, start, direction, left, &sphere->center, sphere->radius, flags);
            else
                is_hit = RS_sweepHitsSphere(&found, start, direction, left, radius, &sphere->center, sphere->radius, flags);
            if (is_hit) {
                size = sphere->radius * sphere->radius * sphere->radius * SPHERE_VOLUME;
                part->volume = volume;
            }
            volume = volume->RS_getAfterSphere();
            break;
        }
        case VOLUME_UNK_1:
        default:
            return 0;
        }

        if (is_hit) {
            found.part_volume = size;
            if (!RS_hitListAdd(hit, &found))
                left *= found.fraction;
            is_any_hit = 1;
            best = found;
            if (left == 0.0f)
                break;
        }
    }

    if (is_any_hit) {
        *hit = best;
        *length = left;
    }
    return is_any_hit;
}

// Looks which polygon of a model's shape something with a radius hits first when it moves along a line: its inside, one of its edges or a corner.
int RS_sweepHitsPolygons(GroundHit *hit, const ModelPolygons *polygons, const Vec3 *normals, const Vec3 *points, const Vec3 *direction,
                         const Vec3 *start, float *length, float radius, ModelHitPart *part)
{
    const ModelPolygon *polygon = polygons->polygons;
    float left = *length;
    int is_hit = 0;
    const ModelPolygon *hit_polygon;
    GroundHit found;
    GroundHit best;

    for (unsigned int i = 0; i < polygons->count; i++) {
        int stride = polygon->RS_getStride();
        float cosine = direction->RS_dot(normals[polygon->normal]);
        unsigned char kind = RS_sweepHitsPlane(&found, start, direction, left, radius, cosine, &points[polygon->points[0]],
                                               &normals[polygon->normal]);

        if (kind) {
            unsigned int edges;

            if (!RS_pointInPolygon(&found.position, polygon->point_count, points, polygon->points, stride, &normals[polygon->normal], &edges)) {
                kind = RS_sweepHitsPolygonEdges(&found, start, direction, left, radius, edges, polygon->point_count, points, polygon->points, stride);
                switch (kind) {
                case 0:
                    break;
                case HIT_PART_EDGE:
                case HIT_PART_CORNER:
                case HIT_PART_EDGE | HIT_PART_INSIDE:
                case HIT_PART_CORNER | HIT_PART_INSIDE:
                    found.hit_part = kind;
                    found.normal = normals[polygon->normal];
                    found.normal_2 = found.normal;
                    if (RS_isRim(kind)) {
                        Vec3 center; // of what moves, when it hits

                        center.RS_setAlong(*start, *direction, found.distance);
                        found.normal_2.RS_setDifference(center, found.position);
                        RS_vec3Normalize(&found.normal_2);
                    } else if (RS_isRimFromStart(kind)) {
                        found.normal_2.RS_setDifference(*start, found.position);
                        RS_vec3Normalize(&found.normal_2);
                        found.fraction = 0.0f;
                        found.distance = 0.0f;
                    }
                    if (!RS_hitListAdd(hit, &found))
                        left *= found.distance / left;
                    is_hit = 1;
                    best = found;
                    hit_polygon = polygon;
                    break;
                }
            } else {
                found.hit_part = kind;
                found.normal = normals[polygon->normal];
                found.normal_2 = found.normal;
                if (!RS_hitListAdd(hit, &found))
                    left *= found.fraction;
                is_hit = 1;
                best = found;
                hit_polygon = polygon;
            }
        }
        if (left == 0.0f)
            break;
        polygon = polygon->RS_getNext(stride);
    }

    if (is_hit) {
        *hit = best;
        *length = left;
        part->polygon = hit_polygon;
    }
    return is_hit;
}

// Looks what something with a radius that moves along a line hits first in a node of a model's shape, and in the nodes below it. Like RS_rayHitsShapeNode,
// which does it for a line without a radius, but this looks itself whether the box of the node is hit.
int RS_sweepHitsShapeNode(GroundHit *hit, const ModelShapes *shapes, const ModelShapeNode *node, const Vec3 *low, const Vec3 *high,
                          const Vec3 *direction, const Vec3 *start, float *length, float radius, int flags, ModelHitPart *part)
{
    Vec3 child_low;
    Vec3 child_high;
    Vec3 size;
    int is_hit = RS_radiusHitsAnyPartOfBox(start, direction, *length, low, high, radius);

    if (!is_hit)
        return 0;

    const ModelVolumes *volumes = &node->volumes;
    const ModelPolygons *polygons = &node->polygons;

    is_hit = 0;
    if (volumes && !(flags & RAY_NO_VOLUMES) && RS_rayHitsVolumes(hit, volumes, direction, start, length, radius, flags, part))
        is_hit = 1;
    if (*length == 0.0f)
        return is_hit;
    if (polygons->count && !(flags & RAY_NO_POLYGONS)
        && RS_sweepHitsPolygons(hit, polygons, shapes->normals, shapes->points, direction, start, length, radius, part))
        is_hit = 1;
    if (*length == 0.0f)
        return is_hit;

    size.RS_setScaledDifference(*high, *low, 0.5f);
    for (int i = 0; i < 8 && *length > 0.0f; i++) {
        if (node->children[i]) {
            child_low.RS_setProductSum(size, sweep_child_corners[i], *low);
            child_high.RS_setSum(child_low, size);
            if (RS_sweepHitsShapeNode(hit, shapes, node->children[i], &child_low, &child_high, direction, start, length, radius, flags, part))
                is_hit = 1;
        }
    }
    return is_hit;
}

// Finds the shapes of a model that a search looks at. The default shape only counts if none of the others is there, or if the flags ask for it.
int RS_rayFindShapes(int model_handle, int flags, ModelShapes **shapes, ModelShape **found)
{
    ModelShapeIndices *indices;
    ModelShapes *model_shapes = RS_modelInstanceGetShapes(model_handle, &indices);
    int count = 0;

    if (model_shapes && model_shapes->count) {
        int needs_default = 1;

        if ((flags & RAY_COLLISION_ENEMY) && indices->indices[SHAPE_COLLISION_ENEMY] != -1) {
            ModelShape *shape = model_shapes->shapes[indices->indices[SHAPE_COLLISION_ENEMY]];
            if (shape->part_count) {
                found[count++] = shape;
                needs_default = 0;
            }
        }
        if ((flags & RAY_COLLISION_AI) && indices->indices[SHAPE_COLLISION_AI] != -1) {
            ModelShape *shape = model_shapes->shapes[indices->indices[SHAPE_COLLISION_AI]];
            if (shape->part_count) {
                found[count++] = shape;
                needs_default = 0;
            }
        }
        if ((flags & RAY_COLLISION_PLY) && indices->indices[SHAPE_COLLISION_PLY] != -1) {
            ModelShape *shape = model_shapes->shapes[indices->indices[SHAPE_COLLISION_PLY]];
            if (shape->part_count) {
                found[count++] = shape;
                needs_default = 0;
            }
        }
        if ((needs_default || (flags & RAY_DEFAULT_SHAPE)) && indices->indices[SHAPE_DEFAULT] != -1) {
            ModelShape *shape = model_shapes->shapes[indices->indices[SHAPE_DEFAULT]];
            if (shape->part_count)
                found[count++] = shape;
        }

        *shapes = model_shapes;
    }

    return count;
}

// Looks whether something with a radius that moves along a line hits the model of an object, and where first. Goes through all parts of the shapes
// that the flags ask for.
int RS_sweepHitsObjectModel(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const float radius, WObject *object, int flags)
{
    ModelShape *found_shapes[MODEL_SHAPES];
    Matrix34 world;
    Matrix34 hit_matrix; // of the part that was hit
    GroundHit found;
    GroundHit best;
    Matrix34 node_matrix;
    Matrix34 inverse;
    Vec3 part_start;
    Vec3 part_direction;
    ModelShapes *shapes;
    float reach;
    ModelHitPart hit_part;
    int model = object->model_handle;
    unsigned int i;
    unsigned int shape_count = RS_rayFindShapes(model, flags, &shapes, found_shapes);

    if (!shape_count)
        return 0;
    Mtx43ToMtxScaled(&object->transform, world);

    float left = length;
    if (length <= 0.0f)
        return 0;

    int is_hit = 0;
    best.fraction = 2.0f;
    for (i = 0; i < shape_count; i++) {
        const ModelShape *shape = found_shapes[i];

        for (unsigned int j = 0; j < shape->part_count; j++) {
            const ModelShapePart *part = &shape->parts[j];
            float (*matrix)[4];

            if (part->RS_getNode() == 0) {
                matrix = world;
            } else {
                PSMTXConcat(node_matrix, world, *RS_modelInstanceGetNodeMatrix(model, part->RS_getNode() - 1, 0));
                matrix = node_matrix;
            }
            RS_mtxInverse(inverse, matrix);
            reach = left;
            fn_8003E978(&part_start, &part_direction, inverse, start, direction);

            int first_hit = RS_hitListMark(hit);
            int is_part_hit = RS_sweepHitsShapeNode(&found, shapes, &part->tree->root, &part->tree->low, &part->tree->high, &part_direction,
                                                    &part_start, &reach, radius, flags, &hit_part);
            int hit_count = RS_hitListCountSinceMark(hit);

            if (is_part_hit) {
                if (hit_count) {
                    for (int k = 0; k < hit_count; k++) {
                        GroundHit *listed = ray_search.RS_getHit(first_hit + k);

                        fn_8003E9F8(&listed->position, &listed->normal, &listed->normal_2, matrix, &listed->position, &listed->normal,
                                    &listed->normal_2);
                        listed->part_volume = RS_getVolumeSize(*listed);
                        listed->distance = 0.0f;
                        listed->fraction = 0.0f;
                        listed->hit_id = part->RS_getNode();
                        listed->object_volume = 0.0f;
                        listed->position_2.RS_setAlong(listed->position, listed->normal_2, radius);
                        listed->object_handle = object->handle;
                        listed->room_model = 0;
                        listed->kind = HIT_KIND_OBJECT;
                    }
                }

                fn_8003E9F8(&best.position, &best.normal, &best.normal_2, matrix, &found.position, &found.normal, &found.normal_2);

                float fraction = reach / left;

                best.distance = left * fraction;
                best.hit_id = part->RS_getNode();
                best.hit_part = found.hit_part;
                best.part_volume = RS_getVolumeSize(found);
                if (found.hit_part & HIT_PART_INSIDE)
                    best.distance = 0.0f;
                left *= fraction;
                is_hit = 1;
                if (flags & HIT_WANTS_SHAPE)
                    RS_keepMatrix(hit_matrix, matrix);
                if (fraction == 0.0f)
                    break;
            }
        }
        if (left == 0.0f)
            break;
    }

    if (is_hit) {
        best.fraction = best.distance / length;
        best.kind = HIT_KIND_OBJECT;
        best.object_volume = 0.0f;
        best.position_2.RS_setAlong(best.position, best.normal_2, radius);
        best.object_handle = object->handle;
        best.room_model = 0;
        *hit = best;
        if (flags & HIT_WANTS_SHAPE)
            RS_keepHitPart(hit, shapes, hit_part, hit_matrix);
    }
    return is_hit;
}

// Looks which polygon of a model's shape a line hits first. Only their front sides count.
int RS_rayHitsPolygons(GroundHit *hit, const ModelPolygons *polygons, const Vec3 *normals, const Vec3 *points, const Vec3 *direction,
                       const Vec3 *start, float *length, ModelHitPart *part)
{
    const ModelPolygon *polygon = polygons->polygons;
    float left = *length;
    int is_hit = 0;
    const ModelPolygon *hit_polygon;
    GroundHit found;
    GroundHit best;
    Vec3 place;

    for (unsigned int i = 0; i < polygons->count; i++) {
        int stride = polygon->RS_getStride();
        float fraction = direction->RS_dot(normals[polygon->normal]);

        if (RS_hitsPlane(fraction, *start, points[polygon->points[0]], normals[polygon->normal], left)) {
            unsigned int edges;

            place.RS_setAlong(*start, *direction, left * fraction);
            if (RS_pointInPolygon(&place, polygon->point_count, points, polygon->points, stride, &normals[polygon->normal], &edges)) {
                found.position = place;
                is_hit = 1;
                found.fraction = fraction;
                found.normal = normals[polygon->normal];
                found.normal_2 = found.normal;
                left *= found.fraction;
                best = found;
                hit_polygon = polygon;
            }
        }
        if (left == 0.0f)
            break;
        polygon = polygon->RS_getNext(stride);
    }

    if (is_hit) {
        best.hit_part = HIT_PART_POLYGON;
        *hit = best;
        *length = left;
        part->polygon = hit_polygon;
    }
    return is_hit;
}

// Looks what a line hits first in a node of a model's shape, and in the nodes below it: its boxes and spheres, its polygons, then its eight parts. The
// caller has found out already that the line hits the box of the node.
int RS_rayHitsShapeNode(GroundHit *hit, const ModelShapes *shapes, const ModelShape *shape, const ModelShapeNode *node, const Vec3 *low,
                        const Vec3 *high, const Vec3 *direction, const Vec3 *start, float *length, int flags, ModelHitPart *part)
{
    const ModelVolumes *volumes = &node->volumes;
    const ModelPolygons *polygons = &node->polygons;
    int is_hit = 0;
    Vec3 child_low;
    Vec3 child_high;
    Vec3 size;

    if (volumes && !(flags & RAY_NO_VOLUMES) && RS_rayHitsVolumes(hit, volumes, direction, start, length, 0.0f, flags, part))
        is_hit = 1;
    if (*length == 0.0f)
        return is_hit;
    if (polygons->count && !(flags & RAY_NO_POLYGONS)
        && RS_rayHitsPolygons(hit, polygons, shapes->normals, shapes->points, direction, start, length, part))
        is_hit = 1;
    if (*length == 0.0f)
        return is_hit;

    size.RS_setScaledDifference(*high, *low, 0.5f);
    for (int i = 0; i < 8 && *length > 0.0f; i++) {
        if (node->children[i]) {
            child_low.RS_setProductSum(size, ray_child_corners[i], *low);
            child_high.RS_setSum(child_low, size);
            if (RS_lineHitsAnyPartOfBox(start, direction, *length, child_low, child_high)
                && RS_rayHitsShapeNode(hit, shapes, shape, node->children[i], &child_low, &child_high, direction, start, length, flags, part))
                is_hit = 1;
        }
    }
    return is_hit;
}

// Looks whether a line hits the model of an object, and where it does so first. Goes through all parts of the shapes
// that the flags ask for.
int RS_rayHitsObjectModel(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, WObject *object, int flags)
{
    ModelShape *found_shapes[MODEL_SHAPES];
    Matrix34 world;
    Matrix34 hit_matrix; // of the part that was hit
    GroundHit found;
    GroundHit best;
    Matrix34 node_matrix;
    Matrix34 inverse;
    Vec3 part_start;
    Vec3 part_direction;
    ModelShapes *shapes;
    float reach;
    ModelHitPart hit_part;
    int model = object->model_handle;
    unsigned int i;
    unsigned int shape_count = RS_rayFindShapes(model, flags, &shapes, found_shapes);

    if (!shape_count)
        return 0;
    Mtx43ToMtxScaled(&object->transform, world);

    float left = length;
    if (length <= 0.0f)
        return 0;

    int is_hit = 0;
    best.fraction = 2.0f;
    for (i = 0; i < shape_count; i++) {
        const ModelShape *shape = found_shapes[i];

        for (unsigned int j = 0; j < shape->part_count; j++) {
            const ModelShapePart *part = &shape->parts[j];
            float (*matrix)[4];

            if (part->RS_getNode() == 0) {
                matrix = world;
            } else {
                PSMTXConcat(node_matrix, world, *RS_modelInstanceGetNodeMatrix(model, part->RS_getNode() - 1, 0));
                matrix = node_matrix;
            }
            RS_mtxInverse(inverse, matrix);
            reach = left;
            fn_8003E978(&part_start, &part_direction, inverse, start, direction);

            int first_hit = RS_hitListMark(hit);
            int is_part_hit = RS_lineHitsPart(&found, shapes, shape, &part->tree->root, &part->tree->low, &part->tree->high,
                &part_direction, &part_start, &reach, flags, &hit_part);
            int hit_count = RS_hitListCountSinceMark(hit);

            if (is_part_hit) {
                if (hit_count) {
                    for (int k = 0; k < hit_count; k++) {
                        GroundHit *listed = ray_search.RS_getHit(first_hit + k);

                        fn_8003E9F8(&listed->position, &listed->normal, &listed->normal_2, matrix, &listed->position, &listed->normal,
                                    &listed->normal_2);
                        listed->part_volume = RS_getVolumeSize(*listed);
                        listed->distance = 0.0f;
                        listed->fraction = 0.0f;
                        listed->hit_id = part->RS_getNode();
                        listed->object_volume = 0.0f;
                        listed->position_2 = listed->position;
                        listed->object_handle = object->handle;
                        listed->room_model = 0;
                        listed->kind = HIT_KIND_OBJECT;
                    }
                }

                fn_8003E9F8(&best.position, &best.normal, &best.normal_2, matrix, &found.position, &found.normal, &found.normal_2);

                float fraction = reach / left;

                best.distance = left * fraction;
                best.hit_id = part->RS_getNode();
                best.hit_part = RS_getHitPart(found);
                best.part_volume = RS_getVolumeSize(found);
                if (RS_getHitPart(found) & HIT_PART_INSIDE)
                    best.distance = 0.0f;
                left *= fraction;
                is_hit = 1;
                if (flags & HIT_WANTS_SHAPE)
                    RS_keepMatrix(hit_matrix, matrix);
                if (fraction == 0.0f)
                    break;
            }
        }
        if (left == 0.0f)
            break;
    }

    if (is_hit) {
        best.fraction = best.distance / length;
        best.kind = HIT_KIND_OBJECT;
        best.object_volume = 0.0f;
        best.position_2 = best.position;
        best.object_handle = object->handle;
        best.room_model = 0;
        *hit = best;
        if (flags & HIT_WANTS_SHAPE)
            RS_keepHitPart(hit, shapes, hit_part, hit_matrix);
    }
    return is_hit;
}

// Looks whether a line hits a mini instance, and where first. All of it is in the instance's own space.
int RS_rayHitsMiniInstance(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const MiniInstance *model, int flags)
{
    ModelShape *found_shapes[MODEL_SHAPES];
    GroundHit found;
    GroundHit best;
    ModelShapes *shapes;
    float reach;
    ModelHitPart hit_part;
    unsigned int shape_count = RS_rayFindShapes((int)model, flags, &shapes, found_shapes); // the handle of a mini instance is its address

    if (!shape_count)
        return 0;

    float left = length;
    if (length <= 0.0f)
        return 0;

    int is_hit = 0;
    best.fraction = 2.0f;
    for (unsigned int i = 0; i < shape_count; i++) {
        const ModelShape *shape = found_shapes[i];

        for (unsigned int j = 0; j < shape->part_count; j++) {
            const ModelShapePart *part = &shape->parts[j];

            reach = left;
            int first_hit = RS_hitListMark(hit);
            int is_part_hit = RS_lineHitsPart(&found, shapes, shape, &part->tree->root, &part->tree->low, &part->tree->high,
                direction, start, &reach, flags, &hit_part);
            int hit_count = RS_hitListCountSinceMark(hit);

            if (is_part_hit) {
                for (int k = 0; k < hit_count; k++) {
                    GroundHit *listed = ray_search.RS_getHit(first_hit + k);

                    listed->part_volume = listed->hit_part & HIT_PART_VOLUME ? listed->part_volume : 0.0f;
                    listed->distance = 0.0f;
                    listed->fraction = 0.0f;
                    listed->hit_id = part->RS_getNode();
                    listed->object_volume = 0.0f;
                    listed->position_2 = listed->position;
                    listed->object_handle = -1;
                    listed->room_model = 0;
                    listed->kind = HIT_KIND_OBJECT;
                }

                float fraction = reach / left;

                best.position = found.position;
                best.normal = found.normal;
                best.normal_2 = found.normal_2;
                best.distance = left * fraction;
                best.hit_id = part->RS_getNode();
                best.hit_part = found.hit_part;
                best.part_volume = RS_getVolumeSize(found);
                left *= fraction;
                is_hit = 1;
                if (fraction == 0.0f)
                    break;
            }
        }
        if (left == 0.0f)
            break;
    }

    if (is_hit) {
        best.fraction = best.distance / length;
        best.kind = HIT_KIND_OBJECT;
        best.object_volume = 0.0f;
        best.position_2 = best.position;
        best.object_handle = -1;
        best.hit_id = 0;
        best.room_model = 0;
        *hit = best;
    }
    return is_hit;
}

// Looks whether something with a radius that moves along a line hits a mini instance, and where first. All of it is in the instance's own space.
int RS_sweepHitsMiniInstance(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const float radius,
                             const MiniInstance *model, int flags)
{
    ModelShape *found_shapes[MODEL_SHAPES];
    GroundHit found;
    GroundHit best;
    ModelShapes *shapes;
    float reach;
    ModelHitPart hit_part;
    unsigned int shape_count = RS_rayFindShapes((int)model, flags, &shapes, found_shapes); // the handle of a mini instance is its address

    if (!shape_count)
        return 0;

    float left = length;
    if (length <= 0.0f)
        return 0;

    int is_hit = 0;
    best.fraction = 2.0f;
    for (unsigned int i = 0; i < shape_count; i++) {
        const ModelShape *shape = found_shapes[i];

        for (unsigned int j = 0; j < shape->part_count; j++) {
            const ModelShapePart *part = &shape->parts[j];

            reach = left;
            int first_hit = RS_hitListMark(hit);
            int is_part_hit = RS_sweepHitsShapeNode(&found, shapes, &part->tree->root, &part->tree->low, &part->tree->high, direction, start, &reach,
                                                    radius, flags, &hit_part);
            int hit_count = RS_hitListCountSinceMark(hit);

            if (is_part_hit) {
                for (int k = 0; k < hit_count; k++) {
                    GroundHit *listed = ray_search.RS_getHit(first_hit + k);

                    listed->part_volume = listed->hit_part & HIT_PART_VOLUME ? listed->part_volume : 0.0f;
                    listed->distance = 0.0f;
                    listed->fraction = 0.0f;
                    listed->hit_id = part->RS_getNode();
                    listed->object_volume = 0.0f;
                    listed->position_2.RS_setAlong(listed->position, listed->normal_2, radius);
                    listed->object_handle = -1;
                    listed->room_model = 0;
                    listed->kind = HIT_KIND_OBJECT;
                }

                float fraction = reach / left;

                best.position = found.position;
                best.normal = found.normal;
                best.normal_2 = found.normal_2;
                best.distance = left * fraction;
                best.hit_id = part->RS_getNode();
                best.hit_part = found.hit_part;
                best.part_volume = RS_getVolumeSize(found);
                if (found.hit_part & HIT_PART_INSIDE)
                    best.distance = 0.0f;
                is_hit = 1;
                left *= fraction;
                if (fraction == 0.0f)
                    break;
            }
        }
        if (left == 0.0f)
            break;
    }

    if (is_hit) {
        best.fraction = best.distance / length;
        best.kind = HIT_KIND_OBJECT;
        best.object_volume = 0.0f;
        best.position_2.RS_setAlong(best.position, best.normal_2, radius);
        best.object_handle = -1;
        best.hit_id = 0;
        best.room_model = 0;
        *hit = best;
    }
    return is_hit;
}

// Whether a line hits the sphere around an object, or with RAY_OBJECT_BOXES the box around it, and where. It also counts if the line starts inside. With
// HIT_WANTS_SHAPE it leaves that shape in hit_source.
int RS_rayHitsObjectVolume(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, WObject *object, int flags)
{
    if (!(flags & RAY_OBJECT_BOXES)) {
        Sphere sphere;

        if (object->RS_calcSphere(&sphere)
            && RS_rayHitsSphere(hit, start, direction, length, &sphere.center, sphere.radius, flags | RAY_STARTS_INSIDE)) {
            hit->position_2 = hit->position;
            hit->object_volume = hit->part_volume = sphere.radius * sphere.radius * sphere.radius * SPHERE_VOLUME;
            hit->kind = HIT_KIND_OBJECT;
            hit->room_model = 0;
            hit->object_handle = object->handle;
            hit->hit_id = 0;

            if (flags & HIT_WANTS_SHAPE) {
                hit->hit_part = HIT_PART_KEPT;
                hit_source.object_shape.shape = HIT_SHAPE_SPHERE;
                hit_source.object_shape.sphere = sphere;
            }
            return 1;
        }
    } else {
        Transform box;

        if (object->RS_calcBox(&box)
            && RS_lineHitsTurnedBox(hit, start, direction, length, box.rotation, &box.position, &box.velocity, flags | RAY_STARTS_INSIDE)) {
            hit->distance = length * hit->fraction;
            hit->object_volume = hit->part_volume = box.velocity.u.values[0] * box.velocity.u.values[1] * box.velocity.u.values[2] * 8.0f;
            hit->kind = HIT_KIND_OBJECT;
            hit->room_model = 0;
            hit->object_handle = object->handle;
            hit->hit_id = 0;

            if (flags & HIT_WANTS_SHAPE) {
                hit->hit_part = HIT_PART_KEPT;
                hit_source.object_shape.shape = HIT_SHAPE_BOX;
                hit_source.object_shape.box = box;
            }
            return 1;
        }
    }
    return 0;
}

// Whether something with a radius that moves along a line hits the sphere around an object, or the box around it, and where. Like RS_rayHitsObjectVolume.
int RS_sweepHitsObjectVolume(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, WObject *object, int flags)
{
    if (radius == 0.0f)
        return RS_rayHitsObjectVolume(hit, start, direction, length, object, flags);

    if (!(flags & RAY_OBJECT_BOXES)) {
        Sphere sphere;

        if (object->RS_calcSphere(&sphere)
            && RS_sweepHitsSphere(hit, start, direction, length, radius, &sphere.center, sphere.radius, flags | RAY_STARTS_INSIDE)) {
            hit->position_2.RS_setAlong(hit->position, hit->normal_2, radius);
            hit->object_volume = hit->part_volume = sphere.radius * sphere.radius * sphere.radius * SPHERE_VOLUME;
            hit->kind = HIT_KIND_OBJECT;
            hit->room_model = 0;
            hit->object_handle = object->handle;
            hit->hit_id = 0;

            if (flags & HIT_WANTS_SHAPE) {
                hit->hit_part = HIT_PART_KEPT;
                hit_source.object_shape.shape = HIT_SHAPE_SPHERE;
                hit_source.object_shape.sphere = sphere;
            }
            return 1;
        }
    } else {
        Transform box;

        if (object->RS_calcBox(&box)
            && RS_radiusHitsTurnedBox(hit, start, direction, length, radius, box.rotation, &box.position, &box.velocity, flags | RAY_STARTS_INSIDE)) {
            hit->distance = length * hit->fraction;
            hit->object_volume = hit->part_volume = box.velocity.u.values[0] * box.velocity.u.values[1] * box.velocity.u.values[2] * 8.0f;
            hit->kind = HIT_KIND_OBJECT;
            hit->room_model = 0;
            hit->object_handle = object->handle;
            hit->hit_id = 0;

            if (flags & HIT_WANTS_SHAPE) {
                hit->hit_part = HIT_PART_KEPT;
                hit_source.object_shape.shape = HIT_SHAPE_BOX;
                hit_source.object_shape.box = box;
            }
            return 1;
        }
    }
    return 0;
}

// Looks for the first object of a node of the tree that a line hits, or something with a radius that moves along it: the volume around it first, then its
// model. If it has none with shapes, or with RAY_NO_MODELS, the volume is all that counts, but not if it starts inside of that (HIT_STARTS_IN_VOLUME) and
// leads out, unless RAY_STARTS_INSIDE is set. With HIT_WANTS_SHAPE that counts as well: hit_part is HIT_PART_KEPT then.
int RS_collideNodeObjects(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    GroundHit found;
    GroundHit best;
    int is_hit = 0;

    for (ObjectTreeItem *item = node->items; item; item = item->next) {
        WObject *object = item->object;

        if (object->RS_isHidden() || !RS_hasOneOf(&ray_search.types, object))
            continue;

        int is_object_hit = RS_sweepHitsObjectVolume(&found, start, direction, length, radius, object, flags);

        if (!is_object_hit)
            continue;

        int is_volume = 1;

        if (!(flags & RAY_NO_MODELS)) {
            float volume = found.object_volume;
            ModelShapeIndices *indices;

            if (object->model_handle && RS_modelInstanceGetShapes(object->model_handle, &indices)) {
                if (radius == 0.0f)
                    is_object_hit = RS_rayHitsObjectModel(&found, start, direction, length, object, flags);
                else
                    is_object_hit = RS_sweepHitsObjectModel(&found, start, direction, length, radius, object, flags);
            } else if (is_object_hit && is_volume && found.hit_part == HIT_STARTS_IN_VOLUME && !(flags & RAY_STARTS_INSIDE)
                       && found.normal_2.RS_dot(*direction) > 0.0f) {
                is_object_hit = 0;
            } else {
                last_hit_shape = hit_source.object_shape;
            }
            found.object_volume = volume;
        } else if (found.hit_part == HIT_STARTS_IN_VOLUME && !(flags & RAY_STARTS_INSIDE) && found.normal_2.RS_dot(*direction) > 0.0f) {
            is_object_hit = 0;
        } else {
            last_hit_shape = hit_source.object_shape;
        }

        if (is_object_hit) {
            best = found;
            is_hit = 1;
            if (found.fraction == 0.0f && ray_search.hits)
                continue;
            length *= found.fraction;
            if (length == 0.0f)
                break;
        }
    }
    if (is_hit)
        *hit = best;
    return is_hit;
}

// Looks for the first of all objects in the tree that a line hits, or something with a radius that moves along it.
int RS_collideObjects(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    return RS_searchNode(&ray_search.tree->root, start, direction, length, radius, flags, hit); // the same as RS_collideTreeNode
}

// Looks for the first thing that a line hits, or something with a radius that moves along it: the landscape and whatever else has added a test, then the
// objects. With a list of hits, everything that it hits right at its start goes there, and hit becomes the first one of the list. The list is only for this
// search.
int RS_collideSweep(const Vec3 *start, const Vec3 *direction, float length, const float radius, int flags, GroundHit *hit, const int *types,
                    int type_count, const int *hidden_handles, int hidden_count)
{
    GroundHit found;
    GroundHit best;
    const float whole = length;

    if (hidden_handles)
        RS_objectHideFromSearch(1, hidden_handles, hidden_count);

    float fraction = 1.0f;
    int is_hit = 0;

    if (flags & RAY_ADDED_TESTS) {
        for (int i = 0; i < ray_search.test_count; i++) {
            int is_test_hit;

            if (radius == 0.0f)
                is_test_hit = ray_search.line_tests[i](start, direction, length, flags, &found);
            else
                is_test_hit = ray_search.radius_tests[i](start, direction, length, radius, flags, &found);
            if (is_test_hit) {
                is_hit = 1;
                best = found;
                if (found.fraction <= 0.0f) {
                    if (ray_search.hits)
                        continue;
                    fraction = 0.0f;
                    goto done;
                }
                fraction *= found.fraction;
                length *= found.fraction;
            }
        }
    }
    if (flags & RAY_OBJECTS) {
        RS_objectTypesFromList(&ray_search.types, types, type_count);
        if (RS_collideObjects(start, direction, length, radius, flags, &found)) {
            is_hit = 1;
            best = found;
            fraction *= found.fraction;
        }
    }

done:
    if (is_hit) {
        best.fraction = fraction;
        if (ray_search.hits && ray_search.hits->count)
            *hit = ray_search.hits->hits[0];
        else
            *hit = best;
        hit->start = *start;
        hit->direction = *direction;
        hit->length = whole;
        hit->radius = radius;
    }
    if (hidden_handles)
        RS_objectHideFromSearch(0, hidden_handles, hidden_count);
    ray_search.hits = 0;
    return is_hit;
}

// Whether a line hits one object, or something with a radius that moves along it: the volume around it first, then its model, as in RS_collideNodeObjects.
int RS_rayHitObject(int object_handle, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    WObject *object = RS_handleResolve(object_handle);

    if (!object) {
        ray_search.hits = 0;
        return 0;
    }

    GroundHit found;
    GroundHit best;
    int is_hit = 0;
    int is_object_hit = RS_sweepHitsObjectVolume(&found, start, direction, length, radius, object, flags);

    if (is_object_hit) {
        int is_volume = 1;

        if (!(flags & RAY_NO_MODELS)) {
            float volume = found.object_volume;
            ModelShapeIndices *indices;

            if (object->model_handle && RS_modelInstanceGetShapes(object->model_handle, &indices)) {
                if (radius == 0.0f)
                    is_object_hit = RS_rayHitsObjectModel(&found, start, direction, length, object, flags);
                else
                    is_object_hit = RS_sweepHitsObjectModel(&found, start, direction, length, radius, object, flags);
            } else if (is_object_hit && is_volume && found.hit_part == HIT_STARTS_IN_VOLUME && !(flags & RAY_STARTS_INSIDE)
                && found.normal_2.RS_dot(*direction) > 0.0f) {
                is_object_hit = 0;
            } else {
                last_hit_shape = hit_source.object_shape;
            }
            found.object_volume = volume;
        } else if (found.hit_part == HIT_STARTS_IN_VOLUME && !(flags & RAY_STARTS_INSIDE) && found.normal_2.RS_dot(*direction) > 0.0f) {
            is_object_hit = 0;
        } else {
            last_hit_shape = hit_source.object_shape;
        }
        if (is_object_hit) {
            best = found;
            is_hit = 1;
        }
    }

    if (is_hit) {
        if (ray_search.hits && ray_search.hits->count)
            *hit = ray_search.hits->hits[0];
        else
            *hit = best;
        hit->start = *start;
        hit->direction = *direction;
        hit->length = length;
        hit->radius = radius;
    }
    ray_search.hits = 0;
    return is_hit;
}

// What is nearly 0 becomes 0.
static inline void RS_roundToZero(float &value)
{
    if (fn_8003E6EC(value, 0.0f, 0.000001f))
        value = 0.0f;
}

// Makes the numbers of a hit clean: what is nearly 0 becomes 0, and the hit is not outside of the line.
void RS_hitRoundToZero(GroundHit *hit)
{
    RS_roundToZero(hit->fraction);
    RS_roundToZero(hit->distance);
    RS_roundToZero(hit->normal.u.values[0]);
    RS_roundToZero(hit->normal.u.values[1]);
    RS_roundToZero(hit->normal.u.values[2]);
    hit->fraction = RS_clamp(hit->fraction, 0.0f, 1.0f);
}

// Puts the volumes of one node into the list, for RS_volumesListNode, from number first on. Returns how many it has looked at, or 0 if one is of a kind that it
// doesn't know.
static inline int RS_placeVolumes(int *sphere_count, int *box_count, PlacedVolume *volumes, int max_count, int first, Matrix34 matrix,
    const ModelVolumes *list, float min_volume)
{
    int count = first;
    int i = 0;
    const ModelVolume *volume = list->volumes;

    for (; count < max_count && i < list->count; i++) {
        switch (volume->type) {
        case VOLUME_BOX:
            volumes[count].volume = volume->box.half_size.u.values[0] * volume->box.half_size.u.values[1] * volume->box.half_size.u.values[2] * 8.0f;
            if (volumes[count].volume >= min_volume) {
                fn_8003EAA0(&volumes[count].center, &volumes[count].axes[0], &volumes[count].axes[1], &volumes[count].axes[2], matrix,
                    &volume->box.center, &volume->box.axes[0], &volume->box.axes[1], &volume->box.axes[2]);
                volumes[count].half_size = volume->box.half_size;
                volumes[count].kind = PLACED_BOX;
                count++;
                (*box_count)++;
            }
            volume = volume->RS_getAfterBox();
            break;
        case VOLUME_SPHERE:
            volumes[count].volume = volume->sphere.radius * volume->sphere.radius * volume->sphere.radius * SPHERE_VOLUME;
            if (volumes[count].volume >= min_volume) {
                PSMTXMultVec(&volumes[count].center, matrix, &volume->sphere.center);
                volumes[count].radius = volume->sphere.radius;
                volumes[count].kind = PLACED_SPHERE;
                count++;
                (*sphere_count)++;
            }
            volume = volume->RS_getAfterSphere();
            break;
        case VOLUME_UNK_1:
        default:
            return 0;
        }
    }
    // BUG: this counts those that were left out as well, so the caller goes on behind a gap in the list
    return i;
}

// Lists the volumes of a node of a model's shape, and of all nodes below it, where they are in the level. Volumes smaller than min_volume are left out.
// Returns how many it has looked at.
int RS_volumesListNode(int *sphere_count, int *box_count, PlacedVolume *volumes, int max_count, int first, float min_volume, Matrix34 matrix,
    const ModelShapeNode *node)
{
    const ModelVolumes *list = &node->volumes;

    if (!list)
        return 0;

    int found = RS_placeVolumes(sphere_count, box_count, volumes, max_count, first, matrix, list, min_volume);

    if (found + first != max_count) {
        for (int i = 0; i < 8; i++) {
            if (node->children[i])
                found += RS_volumesListNode(sphere_count, box_count, volumes, max_count, first + found, min_volume, matrix, node->children[i]);
            if (found + first == max_count)
                break;
        }
    }
    return found;
}

// Lists the volumes that a model is made of for collisions, where they are in the level. A model without any gives the box around all of it. Volumes smaller
// than min_volume are left out.
int RS_volumesListModel(int *sphere_count, int *box_count, const Transform *place, int model_instance, PlacedVolume *volumes, int max_count,
                        float min_volume)
{
    int count = 0;

    *sphere_count = *box_count = 0;
    if (model_instance) {
        ModelShape *found_shapes[MODEL_SHAPES];
        Matrix34 world;
        Matrix34 node_matrix;
        ModelShapes *shapes;

        Mtx43ToMtxScaled(place, world);

        unsigned int shape_count = RS_rayFindShapes(model_instance, RAY_DEFAULT_SHAPE, &shapes, found_shapes);

        if (shape_count) {
            for (unsigned int i = 0; i < shape_count; i++) {
                const ModelShape *shape = found_shapes[i];

                for (unsigned int j = 0; j < shape->part_count; j++) {
                    const ModelShapePart *part = &shape->parts[j];
                    float (*matrix)[4];

                    if (part->RS_getNode() == 0) {
                        matrix = world;
                    } else {
                        PSMTXConcat(node_matrix, world, *RS_modelInstanceGetNodeMatrix(model_instance, part->RS_getNode() - 1, 0));
                        matrix = node_matrix;
                    }
                    count += RS_volumesListNode(sphere_count, box_count, volumes, max_count, count, min_volume, matrix, &part->tree->root);
                    if (count == max_count)
                        return count;
                }
            }
            if (count)
                return count;
        }

        PlacedVolume &box = volumes[count];

        RS_modelInstanceGetTurnedBox(model_instance, node_matrix, &box.half_size);
        PSMTXConcat(node_matrix, world, node_matrix);
        RS_mtxGetAxes(node_matrix, &box.axes[0], &box.axes[1], &box.axes[2]);
        box.center.u.values[0] = node_matrix[0][3];
        box.center.u.values[1] = node_matrix[1][3];
        box.center.u.values[2] = node_matrix[2][3];
        box.volume = box.half_size.u.values[0] * box.half_size.u.values[1] * box.half_size.u.values[2] * 8.0f;
        box.kind = PLACED_BOX;
        if (box.volume >= min_volume) {
            (*box_count)++;
            return 1;
        }
    }
    return 0;
}

// Like RS_volumesListModel, but only for a node of the model and all nodes that hang on it; part_number 0: all of them. The volumes that move with no node are
// always in the list. If it finds nothing, only part_number 0 gives the box around all of the model.
int RS_volumesListModelPart(int *sphere_count, int *box_count, const Transform *place, int model_instance, int part_number, PlacedVolume *volumes,
                            int max_count, float min_volume)
{
    int count = 0;

    *sphere_count = *box_count = 0;
    if (!model_instance)
        return 0;

    ModelShape *found_shapes[MODEL_SHAPES];
    Matrix34 world;
    unsigned char is_known[256]; // for each node of the model: whether is_wanted is worked out
    unsigned char is_wanted[256]; // whether it is the node that is asked for, or hangs on it
    Matrix34 node_matrix;
    ModelShapes *shapes;

    Mtx43ToMtxScaled(place, world);

    unsigned int shape_count = RS_rayFindShapes(model_instance, RAY_DEFAULT_SHAPE, &shapes, found_shapes);

    if (shape_count) {
        RS_memClear(is_known, sizeof(is_known));
        RS_memClear(is_wanted, sizeof(is_wanted));
        is_wanted[0] = 1;
        for (unsigned int i = 0; i < shape_count; i++) {
            const ModelShape *shape = found_shapes[i];

            for (unsigned int j = 0; j < shape->part_count; j++) {
                const ModelShapePart *part = &shape->parts[j];
                float (*matrix)[4];

                if (part->node == 0) {
                    matrix = world;
                } else {
                    if (part_number) {
                        if (!is_known[part->node]) {
                            unsigned short parents[128];

                            is_known[part->node] = 1;
                            int parent_count = RS_modelInstanceGetParentNodes(parents, 128, model_instance, part->node, 0);
                            for (int k = 0; k < parent_count; k++) {
                                if (parents[k] == part_number) {
                                    is_wanted[part->node] = 1;
                                    break;
                                }
                            }
                        }
                    } else {
                        is_wanted[part->node] = 1;
                    }
                    if (!is_wanted[part->node])
                        continue;
                    PSMTXConcat(node_matrix, world, *RS_modelInstanceGetNodeMatrix(model_instance, part->node - 1, 0));
                    matrix = node_matrix;
                }
                if (is_wanted[part->node]) {
                    count += RS_volumesListNode(sphere_count, box_count, volumes, max_count, count, min_volume, matrix, &part->tree->root);
                    if (count == max_count)
                        return count;
                }
            }
        }
        if (count)
            return count;
    }

    if (!part_number) {
        PlacedVolume &box = volumes[count];

        RS_modelInstanceGetTurnedBox(model_instance, node_matrix, &box.half_size);
        PSMTXConcat(node_matrix, world, node_matrix);
        RS_mtxGetAxes(node_matrix, &box.axes[0], &box.axes[1], &box.axes[2]);
        box.center.u.values[0] = node_matrix[0][3];
        box.center.u.values[1] = node_matrix[1][3];
        box.center.u.values[2] = node_matrix[2][3];
        box.volume = box.half_size.u.values[0] * box.half_size.u.values[1] * box.half_size.u.values[2] * 8.0f;
        box.kind = PLACED_BOX;
        if (box.volume >= min_volume) {
            (*box_count)++;
            return 1;
        }
    }
    return 0;
}

// Gets the search for hits ready for a level: an empty tree of objects, no other tests. The level itself says how large it is later (RS_collideSetLevelBounds).
int RS_collideInit(int max_depth, int node_count)
{
    Vec3 low;
    Vec3 high;

    low.RS_set(-1000000.0f, 0.0f, -1000000.0f);
    high.RS_set(1000000.0f, 0.0f, 1000000.0f);
    hit_source.landscape_handle = -1;
    ray_search.tree = RS_objectTreeCreate(&low, &high, max_depth, node_count, object_limit);
    ray_search.test_count = 0;
    ray_search.hits = 0;
    ray_search.saved_count = 0;
    return 1;
}

// Ends the search for hits when a part of a level is over: frees the tree of objects.
int RS_collideFree()
{
    delete ray_search.tree;
    hit_source.landscape_handle = -1;
    return 1;
}

// Lets the search for hits know another test: one for a line, and one for something with a radius that moves along it.
void RS_collideAddTest(RayLineTest test_line, RayRadiusTest test_radius)
{
    ray_search.line_tests[ray_search.test_count] = test_line;
    ray_search.radius_tests[ray_search.test_count++] = test_radius;
}

// The opposite of RS_collideAddTest: takes a test out of the search for hits. Those behind it move up.
void RS_collideRemoveTest(RayLineTest test_line, RayRadiusTest test_radius)
{
    for (int i = 0; i < ray_search.test_count; i++) {
        if (ray_search.line_tests[i] == test_line && ray_search.radius_tests[i] == test_radius) {
            for (int next = i + 1; next < ray_search.test_count; next++, i++) {
                ray_search.line_tests[i] = ray_search.line_tests[next];
                ray_search.radius_tests[i] = ray_search.radius_tests[next];
            }
            ray_search.test_count--;
            return;
        }
    }
}

// Tells the search for hits which object the ground belongs to.
void RS_collideSetLandscapeObject(int handle)
{
    hit_source.landscape_handle = handle;
}

// Tells the tree of all objects that can be hit how large the level is.
void RS_collideSetLevelBounds(const Vec3 *min, const Vec3 *max)
{
    RS_objectTreeSetBounds(ray_search.tree, min, max);
}

// Puts an object into the search for hits, by the sphere around it.
ObjectTreeItem *RS_collideAddObject(R3Object *object)
{
    Sphere sphere;

    object->RS_calcSphere(&sphere);
    return RS_objectTreeAdd(ray_search.tree, object, &sphere.center, sphere.radius);
}

// Takes an object out of the search for hits.
void RS_collideRemoveObject(ObjectTreeItem *item)
{
    if (item)
        RS_objectTreeRemove(ray_search.tree, item);
}

// Tells the search for hits that an object has moved. The sphere around its model must be worked out again when it is asked for.
void RS_collideObjectMoved(R3Object *object, ObjectTreeItem *item)
{
    Sphere sphere;

    if (item) {
        object->RS_calcSphere(&sphere);

        WObject *moved = RS_objectTreeMove(ray_search.tree, item, &sphere.center, sphere.radius);
        if (moved->model_handle)
            RS_modelInstanceForgetSphere(moved->model_handle);
    }
}

// How far a place is from a line that has no end.
float RS_vec3DistanceToLine(const Vec3 *place, const Vec3 *start, const Vec3 *line)
{
    float x = place->u.values[0] - start->u.values[0];
    float y = place->u.values[1] - start->u.values[1];
    float z = place->u.values[2] - start->u.values[2];
    float along = (line->u.values[0] * x + line->u.values[1] * y + line->u.values[2] * z)
        / (line->u.values[0] * line->u.values[0] + line->u.values[1] * line->u.values[1] + line->u.values[2] * line->u.values[2]);

    float off_x = x - line->u.values[0] * along;
    float off_y = y - line->u.values[1] * along;
    float off_z = z - line->u.values[2] * along;

    return RS_sqrt(off_x * off_x + off_y * off_y + off_z * off_z);
}

// Whether a place is in a sphere.
int RS_pointInSphere(const Vec3 *place, const Sphere *sphere)
{
    Vec3 way;

    way.RS_setDifference(*place, sphere->center);
    return way.RS_lengthSquared() <= sphere->radius * sphere->radius;
}

// Whether a place is in a box that is not turned.
bool RS_pointInBox(const Vec3 *place, const BoundingBox *box)
{
    if (place->u.values[0] >= box->minimum.u.values[0] && place->u.values[0] <= box->maximum.u.values[0]
        && place->u.values[1] >= box->minimum.u.values[1] && place->u.values[1] <= box->maximum.u.values[1]
        && place->u.values[2] >= box->minimum.u.values[2] && place->u.values[2] <= box->maximum.u.values[2])
        return 1;
    return 0;
}

// Looks for the first object that a line hits, or something with a radius that moves along it, in a node of the tree and in all nodes below it.
int RS_collideTreeNode(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    const float whole = length;
    int is_hit = 0;
    Vec3 line;

    if (node->items) {
        is_hit = RS_collideNodeObjects(node, start, direction, length, radius, flags, hit);
        if (is_hit) {
            length *= hit->fraction;
            if (length == 0.0f)
                return 1;
        }
    }

    line.RS_setScaled(*direction, length);
    for (int i = 0; i < 4; i++) {
        if (node->children[i] && RS_objectTreeNodeHitsSweep(node->children[i], start, &line, radius)) {
            if (RS_collideTreeNode(node->children[i], start, direction, length, radius, flags, hit)) {
                length *= hit->fraction;
                if (length == 0.0f)
                    return 1;
                is_hit = 1;
                line.RS_setScaled(*direction, length);
            }
        }
    }
    if (is_hit)
        hit->fraction = hit->distance / whole;
    return is_hit;
}

// Looks for the first thing on a line: RS_collideSweep without a radius, the same as RS_collideRay.
int RS_collideLine(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit, const int *types, int type_count,
    const int *hidden_handles, int hidden_count)
{
    return RS_collideSweep(start, direction, length, 0.0f, flags, hit, types, type_count, hidden_handles, hidden_count);
}

// Sets the list that gets everything the next search hits.
void RS_collideSetHitList(HitList *list)
{
    ray_search.hits = list;
}

// Finds the first thing on a line.
int RS_collideRay(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit, const int *types, int type_count,
    const int *hidden_handles, int hidden_count)
{
    return RS_collideSweep(start, direction, length, 0.0f, flags, hit, types, type_count, hidden_handles, hidden_count);
}

// Finds the first thing on a line, or within a radius of it: RS_collideSweep with references.
int RS_collideSweepRef(const Vec3 &start, const Vec3 &direction, float length, float radius, int flags, GroundHit *hit, const int *types,
    int type_count, const int *hidden_handles, int hidden_count)
{
    return RS_collideSweep(&start, &direction, length, radius, flags, hit, types, type_count, hidden_handles, hidden_count);
}

// Whether what has hit something was inside of it from the start.
int RS_hitStartsInside(const GroundHit *hit)
{
    if (hit->hit_part & HIT_PART_INSIDE)
        return 1;
    return 0;
}

// Looks whether a line hits the triangles that a model is drawn with, and where, instead of the simple shapes for collisions.
int RS_rayHitsModelTriangles(int model_handle, Matrix34 matrix, const Vec3 *start, const Vec3 *direction, float length, int, GroundHit *hit)
{
    int is_hit = 0;
    float distance;

    if (RS_modelInstanceIsMini(model_handle)) {
        MiniInstance *instance = RS_modelInstanceAsMini(model_handle);
        if (instance)
            is_hit = RS_rayHitsMiniTriangles(instance, &distance, &hit->normal, matrix, start, direction, length);
    } else {
        AnimState *animation = RS_modelInstanceGetAnimation(model_handle);
        if (animation)
            is_hit = RS_rayHitsAnimTriangles(animation, &distance, &hit->normal, matrix, start, direction, length);
    }
    if (is_hit) {
        hit->fraction = distance / length;
        hit->position.RS_setAlong(*start, *direction, distance);
        hit->position_2 = hit->position;
        hit->normal_2 = hit->normal;
        hit->distance = distance;
        hit->part_volume = 0.0f;
        hit->object_volume = 0.0f;
        hit->kind = HIT_KIND_OBJECT;
        hit->hit_part = HIT_PART_POLYGON;
        hit->room_model = 0;
        hit->hit_id = 0;
        hit->object_handle = -1;
        return 1;
    }
    return 0;
}

// Gives the search another list of hits until RS_hitListPop brings the last one back.
void RS_hitListPush(GroundHit *hit, HitList *list)
{
    ray_search.saved_hits[ray_search.saved_count++] = ray_search.hits;
    ray_search.hits = list;
}

// Goes back to the list of hits that the search had before the last RS_hitListPush.
void RS_hitListPop(GroundHit *hit)
{
    ray_search.hits = ray_search.saved_hits[--ray_search.saved_count];
}

// Adds a hit to the list of the search, if it has one, and the hit is right at the start of the line. A full list takes no more, but says that it did.
int RS_hitListAdd(GroundHit *unused_hit, const GroundHit *hit)
{
    HitList *list = ray_search.hits;

    if (list && hit->fraction == 0.0f) {
        if (list->count < list->max_count) {
            list->hits[list->count] = *hit;
            list->count++;
        }
        return 1;
    }
    return 0;
}

// Remembers how many hits the list of the search has, and returns it; 0 without a list. RS_hitListCountSinceMark tells how many came after that.
int RS_hitListMark(GroundHit *hit)
{
    HitList *list = ray_search.hits;

    if (list) {
        list->marks[list->mark_count++] = list->count;
        return list->count;
    }
    return 0;
}

// How many hits the list of the search has got since the last RS_hitListMark; 0 without a list.
int RS_hitListCountSinceMark(GroundHit *hit)
{
    HitList *list = ray_search.hits;

    if (list)
        return list->count - list->marks[--list->mark_count];
    return 0;
}

// Gives one of the hits in the list of the search, which has to have one.
GroundHit *RS_hitListGet(GroundHit *, int number)
{
    return ray_search.RS_getHit(number);
}

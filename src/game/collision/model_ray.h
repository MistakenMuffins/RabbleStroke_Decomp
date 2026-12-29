#ifndef MODEL_RAY_H
#define MODEL_RAY_H

// The search for what a line hits, or something with a radius that moves along it: first the objects near it, by the sphere or box around them, then what
// their models collide with.

#include "models/model.h"
#include "objects/object.h"
#include "collision/object_tree.h"
#include "tiles/tile_map.h"

// GroundHit::hit_part after a search in a model: what was hit.
enum {
    HIT_PART_POLYGON = 1, // these three: the inside, an edge or a corner of a polygon. A line without a radius always gives 1
    HIT_PART_EDGE = 2,
    HIT_PART_CORNER = 3,
    HIT_PART_KEPT = 4, // last_hit_shape has the shape
    HIT_PART_VOLUME = 0x40, // a box or a sphere
    HIT_PART_INSIDE = 0x80 // it started inside of it (RS_hitStartsInside)
};

enum { HIT_STARTS_IN_VOLUME = HIT_PART_VOLUME | HIT_PART_INSIDE };

// What a search along a line leaves out or takes; more of the flags in model.h.
enum {
    RAY_OBJECTS = 2,
    RAY_ADDED_TESTS = 4 | 8 | 16, // any of these: the tests of RaySearch count
    RAY_NO_MODELS = 0x20, // the boxes or spheres around the objects are enough
    RAY_OBJECT_BOXES = 0x40, // the boxes around the objects count, not the spheres
    RAY_NO_POLYGONS = 0x80,
    RAY_NO_VOLUMES = 0x100,
    RAY_COLLISION_AI = 0x200 | 0x400, // either of these: the model's shape "collision_ai" counts, if it has one
    RAY_COLLISION_PLY = 0x800 | 0x1000,
    RAY_DEFAULT_SHAPE = 0x2000, // the default shape counts, too, not only if there is no other
    RAY_COLLISION_ENEMY = 0x8000 | 0x10000
};

// The part of a model that was hit.
union ModelHitPart {
    const ModelVolume *volume;
    const ModelPolygon *polygon;
};

enum { BOX_SIDE_EDGE = 4 }; // see RS_sweepHitsRoundedBox

// Where a line enters a box that is turned, in the space of the box. Like BoxHit.
struct TurnedBoxHit {
    float fraction;
    Vec3 start;
    Vec3 line;
    short side; // 0: it starts inside; 1 to 3: the side at the end of an axis; -1 to -3: the opposite side
    unsigned char unk_1e[0x20 - 0x1e];
};

enum { MAX_RAY_TESTS = 4, MAX_SAVED_HIT_LISTS = 8 };

struct RaySearch {
    signed char test_count;
    RayLineTest line_tests[MAX_RAY_TESTS];
    RayRadiusTest radius_tests[MAX_RAY_TESTS];
    ObjectTree *tree; // all objects that can be hit
    ObjectTypes types; // the ones that the search is for
    HitList *hits; // gets all hits that it finds; 0: only the first one counts
    HitList *saved_hits[MAX_SAVED_HIT_LISTS]; // see RS_hitListPush
    signed char saved_count;

    GroundHit *RS_getHit(int number) const { return &hits->hits[number]; }
};

extern "C" RaySearch ray_search;

// Whether a line runs through a box, no matter where. low and high: two opposite corners.
inline int RS_lineHitsAnyPartOfBox(const Vec3 *start, const Vec3 *direction, float length, const Vec3 &low, const Vec3 &high)
{
    BoxHit box_hit;

    return RS_rayHitsGrownBox(start, direction, length, 0.0f, &low, &high, &box_hit);
}

// Whether something with a radius that moves along a line hits a box, no matter where.
inline int RS_radiusHitsAnyPartOfBox(const Vec3 *start, const Vec3 *direction, float length, const Vec3 *low, const Vec3 *high, float radius)
{
    BoxHit box_hit;

    if (!RS_rayHitsGrownBox(start, direction, length, radius, low, high, &box_hit))
        return 0;
    return RS_sweepHitsBox(start, direction, length, radius, low, high, &box_hit);
}

inline void RS_keepMatrix(Matrix34 result, Matrix34 matrix) { *(MatrixValue *)result = *(MatrixValue *)matrix; }

// Whether a line runs through the front of a plane. fraction: the cosine of the angle between the line and the normal at first, then where on the line it is.
inline int RS_hitsPlane(float &fraction, const Vec3 &start, const Vec3 &point, const Vec3 &normal, float length)
{
    if (fraction >= 0.0f)
        return 0;

    Vec3 way;
    way.RS_setDifference(point, start);
    float place = normal.RS_dot(way) / (fraction * length);
    if (place >= 0.0f && place <= 1.0f) {
        fraction = place;
        return 1;
    }
    return 0;
}

// Turns a direction from the space of a box to the one that its axes are in; RS_LEAVE_BOX does the same with a place.
#define RS_TURN_FROM_BOX(result, axes, direction) \
    (((result).u.values[0] = (axes)[0].u.values[0] * (direction).u.values[0] + (axes)[1].u.values[0] * (direction).u.values[1] + (axes)[2].u.values[0] * (direction).u.values[2]), \
     ((result).u.values[1] = (axes)[0].u.values[1] * (direction).u.values[0] + (axes)[1].u.values[1] * (direction).u.values[1] + (axes)[2].u.values[1] * (direction).u.values[2]), \
     ((result).u.values[2] = (axes)[0].u.values[2] * (direction).u.values[0] + (axes)[1].u.values[2] * (direction).u.values[1] + (axes)[2].u.values[2] * (direction).u.values[2]))
#define RS_LEAVE_BOX(result, axes, center, place) \
    (((result).u.values[0] = (axes)[0].u.values[0] * (place).u.values[0] + (axes)[1].u.values[0] * (place).u.values[1] + (axes)[2].u.values[0] * (place).u.values[2] + (center)->u.values[0]), \
     ((result).u.values[1] = (axes)[0].u.values[1] * (place).u.values[0] + (axes)[1].u.values[1] * (place).u.values[1] + (axes)[2].u.values[1] * (place).u.values[2] + (center)->u.values[1]), \
     ((result).u.values[2] = (axes)[0].u.values[2] * (place).u.values[0] + (axes)[1].u.values[2] * (place).u.values[1] + (axes)[2].u.values[2] * (place).u.values[2] + (center)->u.values[2]))

// Whether an edge or a corner of a polygon was hit, on the way or right from the start.
inline int RS_isRim(unsigned char part) { return part == HIT_PART_EDGE || part == HIT_PART_CORNER; }
inline int RS_isRimFromStart(unsigned char part) { return part == (HIT_PART_EDGE | HIT_PART_INSIDE) || part == (HIT_PART_CORNER | HIT_PART_INSIDE); }

extern "C" {

// Whether a line hits a box that is turned, and grown by a radius on all sides.
int RS_rayHitsGrownTurnedBox(const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *axes, const Vec3 *center, const Vec3 *half_size,
    TurnedBoxHit *hit);
int RS_pointInTurnedBox(const Vec3 *place, const Transform *box); // whether a place is in a box that is turned; velocity goes from its middle to a corner
// Fill the hit once RS_rayHitsGrownTurnedBox has found one. The second is for something with a radius, and still can find that it misses the box.
int RS_rayFillTurnedBoxHit(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *axes, const Vec3 *center, const Vec3 *half_size,
    int flags, const TurnedBoxHit *box_hit);
int RS_sweepFillTurnedBoxHit(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *axes, const Vec3 *center,
    const Vec3 *half_size, int flags, const TurnedBoxHit *box_hit);
// Whether something with a radius really hits a box, once its middle has reached the box that is larger by the radius: that one has round edges and
// corners. All in the space of the box. fraction and side: from the test with the larger box; they change if it is an edge or a corner that it hits, side to
// BOX_SIDE_EDGE then, and place becomes the place on the edge.
int RS_sweepHitsRoundedBox(const Vec3 *start, const Vec3 *line, float radius, const Vec3 *half_size, Vec3 *place, float *fraction, int *side);
// Looks for the place on the surface of a box that is the closest to start. side: the direction of that side, in the space of the box. normal: from the
// place to start; returns 0 if they are too close to tell, or start is outside on one axis at most: then normal is the same as side.
int RS_boxFindClosestPoint(Vec3 *place, Vec3 *side, Vec3 *normal, const Vec3 *start, const Vec3 *axes, const Vec3 *center, const Vec3 *half_size,
    const Vec3 *box_start);

}

// Whether something with a radius (which may be 0) that moves along a line hits a box that is turned, and where.
inline int RS_lineHitsTurnedBox(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, const Vec3 *axes, const Vec3 *center,
    const Vec3 *half_size, int flags)
{
    TurnedBoxHit box_hit;

    if (!RS_rayHitsGrownTurnedBox(start, direction, length, 0.0f, axes, center, half_size, &box_hit))
        return 0;
    return RS_rayFillTurnedBoxHit(hit, start, direction, length, axes, center, half_size, flags, &box_hit);
}

inline int RS_radiusHitsTurnedBox(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *axes,
    const Vec3 *center, const Vec3 *half_size, int flags)
{
    TurnedBoxHit box_hit;

    if (!RS_rayHitsGrownTurnedBox(start, direction, length, radius, axes, center, half_size, &box_hit))
        return 0;
    return RS_sweepFillTurnedBoxHit(hit, start, direction, length, radius, axes, center, half_size, flags, &box_hit);
}

extern "C" {

// Whether a place on the plane of a polygon is in it. edges: gets a bit for each edge that the place is outside of.
int RS_pointInPolygon(const Vec3 *place, int point_count, const Vec3 *points, const unsigned short *indices, int stride, const Vec3 *normal,
    unsigned int *edges);

// Whether something with a radius that moves along a line hits a plane, given by a place on it and its normal. cosine: of the angle between the line and
// the normal. Returns HIT_PART_POLYGON, with HIT_PART_INSIDE if it touches the plane already, or 0.
unsigned char RS_sweepHitsPlane(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, float cosine, const Vec3 *point,
    const Vec3 *normal);
// Whether it hits an edge or a corner of a polygon. edges: a bit for each edge that counts (from RS_pointInPolygon). Returns HIT_PART_EDGE or
// HIT_PART_CORNER, with HIT_PART_INSIDE if it touches it already, or 0.
unsigned char RS_sweepHitsPolygonEdges(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, unsigned int edges, int point_count,
    const Vec3 *points, const unsigned short *indices, int stride);

// All of these work in the model's own space. length gets shorter with each hit, and part gets what was hit.
int RS_rayHitsVolumes(GroundHit *hit, const ModelVolumes *volumes, const Vec3 *direction, const Vec3 *start, float *length, float radius, int flags,
    ModelHitPart *part);
int RS_rayHitsPolygons(GroundHit *hit, const ModelPolygons *polygons, const Vec3 *normals, const Vec3 *points, const Vec3 *direction, const Vec3 *start,
    float *length, ModelHitPart *part);
int RS_sweepHitsPolygons(GroundHit *hit, const ModelPolygons *polygons, const Vec3 *normals, const Vec3 *points, const Vec3 *direction, const Vec3 *start,
    float *length, float radius, ModelHitPart *part);
// A node of the tree and all nodes below it. low and high: two corners of the node's box.
int RS_rayHitsShapeNode(GroundHit *hit, const ModelShapes *shapes, const ModelShape *shape, const ModelShapeNode *node, const Vec3 *low, const Vec3 *high,
    const Vec3 *direction, const Vec3 *start, float *length, int flags, ModelHitPart *part);
int RS_sweepHitsShapeNode(GroundHit *hit, const ModelShapes *shapes, const ModelShapeNode *node, const Vec3 *low, const Vec3 *high, const Vec3 *direction,
    const Vec3 *start, float *length, float radius, int flags, ModelHitPart *part);

// Which shapes of a model a search looks at. found: room for MODEL_SHAPES of them. Returns how many.
int RS_rayFindShapes(int model_handle, int flags, ModelShapes **shapes, ModelShape **found);

// The model of an object.
int RS_rayHitsObjectModel(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, WObject *object, int flags);
int RS_sweepHitsObjectModel(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, WObject *object, int flags);
// The sphere or the box around an object.
int RS_rayHitsObjectVolume(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, WObject *object, int flags);
int RS_sweepHitsObjectVolume(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, WObject *object, int flags);

// The objects of a node of the tree, and those of its children, too. RS_collideObjects does so with the whole tree. Returns whether there is a hit.
int RS_collideNodeObjects(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);
int RS_collideTreeNode(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);
int RS_collideObjects(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);

// How many hits the list has, and how many came since the last RS_hitListMark; 0 without a list. Each RS_hitListMark needs one RS_hitListCountSinceMark.
int RS_hitListMark(GroundHit *hit);
int RS_hitListCountSinceMark(GroundHit *hit);
GroundHit *RS_hitListGet(GroundHit *hit, int number); // one of the list; hit is not used

extern Vec3 world_axes[3]; // the axes of a box that is not turned; set at the start of the game
extern const Vec3 ray_child_corners[8]; // where the eight parts of a node's box start, in halves of its size
extern const Vec3 sweep_child_corners[8]; // the same again
extern const int other_axes[3][2]; // for each axis the other two

}

// HIT_PART_... of a hit.
inline unsigned char RS_getHitPart(const GroundHit &hit) { return hit.hit_part; }

// The size of the volume that was hit, or 0 for a polygon.
inline float RS_getVolumeSize(const GroundHit &hit) { return hit.hit_part & HIT_PART_VOLUME ? hit.part_volume : 0.0f; }

inline int RS_hasOneOf(const ObjectTypes *types, const WObject *object)
{
    unsigned int common = 0;

    for (int i = 0; i < 3; i++)
        common |= types->bits[i] & object->types.bits[i];
    return common ? 1 : 0;
}

// Looks for the first object that a line hits, or something with a radius that moves along it, in a node of the tree and in all nodes below it.
// RS_collideTreeNode is this, too; here it is for RS_collideObjects, which has it built in.
inline int RS_searchNode(const ObjectTreeNode *node, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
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

// Whether a line hits a part of a model's shape.
inline int RS_lineHitsPart(GroundHit *hit, const ModelShapes *shapes, const ModelShape *shape, const ModelShapeNode *node, const Vec3 *low,
    const Vec3 *high, const Vec3 *direction, const Vec3 *start, float *length, int flags, ModelHitPart *part)
{
    if (!RS_lineHitsAnyPartOfBox(start, direction, *length, *low, *high))
        return 0;
    return RS_rayHitsShapeNode(hit, shapes, shape, node, low, high, direction, start, length, flags, part);
}

// Leaves the part of a model that was hit in last_hit_shape, in the space of the level. matrix: where the part is.
inline void RS_keepHitPart(GroundHit *hit, ModelShapes *const &shapes, const ModelHitPart &part, Matrix34 matrix)
{
    if (!(hit->hit_part & HIT_PART_VOLUME)) {
        const ModelPolygon *polygon = part.polygon;

        hit->hit_part = HIT_PART_KEPT;

        Vec3 *corners = last_hit_shape.corners;
        const Vec3 *points = shapes->points;

        last_hit_shape.corner_count = polygon->point_count;
        last_hit_shape.shape = HIT_SHAPE_POLYGON;
        for (int i = 0; i < polygon->point_count && i < MAX_HIT_CORNERS; i++) {
            switch (polygon->vertex_format) {
            case 0:
                PSMTXMultVec(&corners[i], matrix, &points[polygon->points[i]]);
                break;
            case 1:
                PSMTXMultVec(&corners[i], matrix, &points[polygon->points[i * 2]]);
                break;
            case 2:
                PSMTXMultVec(&corners[i], matrix, &points[polygon->points[i * 2]]);
                break;
            case 3:
                PSMTXMultVec(&corners[i], matrix, &points[polygon->points[i * 3]]);
                break;
            }
        }
    } else {
        hit->hit_part = HIT_PART_KEPT;
        switch (part.volume->type) {
        case VOLUME_BOX:
            last_hit_shape.shape = HIT_SHAPE_BOX;
            fn_8003EAA0(&last_hit_shape.center, &last_hit_shape.axes[0], &last_hit_shape.axes[1], &last_hit_shape.axes[2], matrix, &part.volume->box.center,
                &part.volume->box.axes[0], &part.volume->box.axes[1], &part.volume->box.axes[2]);
            last_hit_shape.half_size = part.volume->box.half_size;
            break;
        case VOLUME_SPHERE:
            last_hit_shape.shape = HIT_SHAPE_SPHERE;
            PSMTXMultVec(&last_hit_shape.sphere.center, matrix, &part.volume->sphere.center);
            last_hit_shape.sphere.radius = part.volume->sphere.radius;
            break;
        }
    }
}

#endif

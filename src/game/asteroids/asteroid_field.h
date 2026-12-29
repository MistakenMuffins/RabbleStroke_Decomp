#ifndef ASTEROID_FIELD_H
#define ASTEROID_FIELD_H

// The large asteroids: the ones that can be shot and flown into. They are no objects; a craft that comes near one gets an OBJasteroidTracker for it,
// so that it can be aimed at. To find those near a place quickly they are in an octree. (The small ones are in asteroids.h.)

#include "asteroids/asteroids.h"
#include "globals.h"
#include "objects/object.h"
#include "tiles/tile_map.h"

enum {
    ASTEROID_DETAIL_COUNT = 5,
    ASTEROID_GENERATION_COUNT = 3, // a whole one breaks into 2 parts, each of them into 3 small ones
    ASTEROID_SPARE_COUNT = 400, // room for the parts
    ASTEROID_GROUP_COUNT = 64, // see Asteroid::group
    ASTEROID_NO_MODEL = 127 // in AsteroidField::mine_model
};

// In AsteroidModel::flags.
enum { ASTEROID_MODEL_IS_HOMING = 1 }; // it turns towards a player who is near

// In Asteroid::state.
enum {
    ASTEROID_GONE = 0,
    ASTEROID_THERE = 1,
    ASTEROID_LEAVING = 2, // it has left the area: it fades out and comes in again on the other side
    ASTEROID_WAITING = 3 // for the flag of its zone. UNUSED: nothing sets this
};

struct AsteroidModel {
    int details[ASTEROID_DETAIL_COUNT]; // model instances, the one for close by first; 0 behind the last one
    float radius; // around the place of the asteroid
    unsigned short health[ASTEROID_GENERATION_COUNT];
    unsigned char detail_count;
    unsigned char flags;
    float fragment_speed; // the speed at which the parts move apart
    L3DasteroidModel *data;
};

// Where the asteroids are, from the level data.
struct AsteroidZone {
    Vec3 center;
    Vec3 half_size;
    int count;
    int present_count; // how many there are now; the parts of broken ones count as well
    float min_speed; // along each axis
    float max_speed;
    float min_turn_speed; // in degrees per second
    float max_turn_speed;
    float min_scale;
    float max_scale;
    int flag; // a flag of the level, or 0; for ASTEROID_WAITING
    float homing_distance_squared; // a player who is nearer than this lets them turn towards him, and mines only move then
    float homing_turn_speed; // in radians per second
    Vec3 drift; // what all of them move, besides their own velocity
    float start_speed_scale; // for start_share of the way through the zone, along its z axis (but see AsteroidField::RS_move)
    float end_speed_scale; // from end_share on. Between the two it changes evenly
    float start_share;
    float end_share;
    unsigned char is_box; // else it is a ball
    unsigned char is_mines; // there are mines in it, in rows, and no asteroids
    unsigned char unk_62; // from the level data, never read; unk_64 too
    unsigned char is_refilled; // when one is destroyed another one comes
    unsigned short unk_64;
};

struct Asteroid {
    Vec3 position;
    Vec3 velocity;
    Vec3 rotation[3]; // its x, y and z axes
    Vec3 axis; // it turns around this one
    float scale;
    float turn_speed; // in degrees for each frame
    float speed; // the length of velocity
    float distance; // how far in front of the camera it is drawn, below 0; the nearest one if there are several views
    unsigned short health;
    unsigned char state; // ASTEROID_...
    unsigned char model; // which one of AsteroidField::models
    unsigned char is_seen; // by a camera, or it could come into view before a turn of all groups is over
    unsigned char opacity;
    unsigned char generation; // 0: a whole one, 1 and 2: parts
    unsigned char group; // of those out of view one group is moved in each frame; of the others, four groups look for what they fly into
    unsigned char zone;
    unsigned char unk_61[0x64 - 0x61];
};

struct AsteroidField {
    Asteroid *asteroids;
    AsteroidZone *zones;
    AsteroidModel *models;
    int extra_models[3]; // model instances too, for each L3DasteroidMine::kind. UNUSED: they are never drawn
    unsigned char mine_model; // which one of models is the mines ("fltMawMineSharedMed" and "...Low"), or ASTEROID_NO_MODEL
    unsigned char model_count;
    unsigned char zone_count;
    unsigned char is_new_picture; // set once for each picture, cleared when the first view has been drawn
    int asteroid_count; // with ASTEROID_SPARE_COUNT places that are free at first
    int searching_asteroid; // RS_octreeSweepHits leaves it out; -1: none
    unsigned char is_reset; // the zones are filled again in the next frame. UNUSED: nothing sets it
    unsigned char group; // Asteroid::group of those whose turn it is
    unsigned char is_solid; // whether RS_rayHitsAsteroids and RS_sweepHitsAsteroids are known to the search for hits
    short mine_damage;
    float mine_distance_squared; // a mine explodes when a player comes this close
    Vec3 area_center; // of the last zone without mines: all asteroids but the mines stay in there, whatever their zone is
    Vec3 area_half_size;

    AsteroidField() NAMED(AsteroidField__ctor);
    ~AsteroidField();
    void RS_makeZones() NAMED(AsteroidField__RS_makeZones); // from the level data; makes the asteroids too
    void RS_fillZones() NAMED(AsteroidField__RS_fillZones); // puts the asteroids into the zones
    void RS_update(float seconds) NAMED(AsteroidField__RS_update);
    // Moves one for some time. way_to_player: from it to the nearest player.
    void RS_move(int asteroid, float distance_squared, Vec3 *way_to_player, float seconds) NAMED(AsteroidField__RS_move);
    void RS_draw() NAMED(AsteroidField__RS_draw);
    void RS_damage(int asteroid, int damage, int shot_handle, int sender_handle, const Message *message) NAMED(AsteroidField__RS_damage);
    void RS_makeAsteroids() NAMED(AsteroidField__RS_makeAsteroids);
    void RS_freeZones() NAMED(AsteroidField__RS_freeZones); // and the asteroids
    void RS_freeAsteroids() NAMED(AsteroidField__RS_freeAsteroids);
    Asteroid *RS_getExisting(int asteroid) NAMED(AsteroidField__RS_getExisting); // 0 if it is gone

    int RS_isEmpty() const { return asteroid_count == 0; }
};

// The octree. Each part of space is a node: one with children has 8 of them for its 8 corners, the others (leaves) have a list of the asteroids that
// touch them. A leaf with too many gets children.
enum {
    OCTREE_CHILD_COUNT = 8,
    OCTREE_POOL_NODES = 2750, // further ones are allocated one by one
    OCTREE_LEAF_ROOM = 4, // a leaf with this many gets children, and the list of a leaf that has to stay one grows by this many
    OCTREE_LEAF_GONE = 105 // in OctreePlace::leaves when it is in none
};

#define OCTREE_HALF_SIZE 32768.0f // of the first node, whose center is 0, 0, 0
#define OCTREE_SPLIT_HALF_SIZE 1024.0f // a leaf with less than this never gets children

struct AIMOVEfreeRoaming;
struct OctreeNode;

struct OctreeLeaf {
    int *asteroids;
    Vec3 center;
    float half_size;
    unsigned short count;
    unsigned short capacity;
};

struct OctreeNode {
    unsigned char has_children;
    union {
        OctreeLeaf leaf;
        OctreeNode *children[OCTREE_CHILD_COUNT];
    } u;
};

// Where an asteroid is in the octree.
struct OctreePlace {
    OctreeNode *leaves[OCTREE_CHILD_COUNT];
    Vec3 low; // it stays in the same leaves as long as it is between these two
    Vec3 high;
    unsigned char leaf_count;
};

extern "C" AsteroidField *asteroid_field;

// The list of all asteroids.
inline Asteroid *RS_getAsteroids() { return asteroid_field->asteroids; }

// The asteroid with this number, whether it is there or not.
inline Asteroid *RS_getAsteroid(int asteroid) { return asteroid_field ? &asteroid_field->asteroids[asteroid] : 0; }

struct OBJtracker : R3Object {
    OBJtracker(int type) : R3Object(type) {}
    virtual void RS_delete();
    virtual void RS_update();
};

// An object that is always where an asteroid is, so that it can be aimed at.
struct OBJasteroidTracker : OBJtracker {
    unsigned short asteroid;
    Vec3 position;

    OBJasteroidTracker(int type) : OBJtracker(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    void RS_setAsteroid(unsigned short asteroid) NAMED(OBJasteroidTracker__RS_setAsteroid);

    // What RS_setAsteroid does.
    void RS_follow(unsigned short new_asteroid)
    {
        asteroid = new_asteroid;
        position = RS_getAsteroid(asteroid)->position;
        RS_transformReset(&RS_changeTransform());
        RS_changeTransform().position = position;
        RS_applyTransform();
        RS_objectAddType(this, GRP_HARMLESS);
    }
};

// The trackers for the asteroids in front of a craft.
struct AsteroidTrackers {
    TrackedAsteroid *items;
    unsigned short *found; // the asteroids that the last search has found
    unsigned int count; // how many it can have
    float length; // how far it looks
    float radius;
    int type; // the trackers get this object type
    float time_left; // until the next search

    AsteroidTrackers() : items(0), count(0) {}
    ~AsteroidTrackers();
    void RS_make(int count, float length, float radius, int type) NAMED(AsteroidTrackers__RS_make);
    void RS_update(const Vec3 *start, const Vec3 *direction, float seconds) NAMED(AsteroidTrackers__RS_update);
};

extern "C" {

extern OctreeNode *octree_root; // the first node
extern OctreeNode *octree_nodes; // OCTREE_POOL_NODES of them
extern int *octree_items; // the lists of all leaves, one behind the other
extern OctreePlace *octree_places; // one for each asteroid
extern unsigned short octree_node_count; // how many nodes of the pool are used
extern unsigned short octree_item_room; // how many asteroids fit into octree_items
extern const int asteroid_target_types[1]; // the type of the objects that asteroids break on: GRP_AI

void RS_asteroidsCreate(); // makes the asteroids of a level
void RS_asteroidsListenForHits(); // lets them be told when something hits them
void RS_asteroidsUpdate(float seconds);
void RS_asteroidsStartPicture(); // a new picture begins
void RS_asteroidsDraw(); // draws them in the view that is drawn now
void RS_asteroidsFree();

// Whether a line hits one; for the search for hits (RS_collideAddTest). flags: they only count with RAY_WATER.
int RS_rayHitsAsteroids(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
int RS_sweepHitsAsteroids(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit); // or comes this close to it
int RS_asteroidsFindNearLine(const Vec3 *start, const Vec3 *direction, float length, int max, float radius, unsigned short *result); // finds those near a line
// Finds those that a ring touches. direction: at right angles to it.
int RS_asteroidsFindInRing(unsigned short *result, int max, const Vec3 *place, float inner_radius, float outer_radius, float half_height,
    const Vec3 *direction);
Asteroid *RS_asteroidsGetExisting(int asteroid); // 0 if it is gone
int RS_asteroidsTakeHit(const Message *message); // damages the one that was hit

// The searches in the octree, from a node on. They add to what the ones before have found.
void RS_octreeFindNearLine(const Vec3 *start, const Vec3 *direction, float length, float radius, int max, unsigned short *result, int *count,
    const AsteroidField *field, const OctreeNode *node, const Vec3 *center, float half_size);
// start and height: the line through the middle of the ring
void RS_octreeFindInRing(const Vec3 *start, const Vec3 *place, const Vec3 *direction, float half_height, float height, int max, float inner_radius,
    unsigned short *result, float outer_radius, int *count, const AsteroidField *field, const OctreeNode *node, float half_size, const Vec3 *center);
void RS_octreeSweepHits(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float *length, float radius, const AsteroidField *field,
    const OctreeNode *node, const Vec3 *center, float half_size, int *is_found);

// Turns a roaming object away from the large asteroids in a node that it is about to fly into. upright, turn, climb: as for RS_roamAvoidPlayers.
void RS_roamAvoidAsteroidsInNode(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb, const OctreeNode *node,
    const Vec3 *center, float half_size);
// When something that flies straight on is inside a cylinder without ends: the first and the last distance along its way. Returns 0 if it never is.
// center and axis: a point on the axis of the cylinder, and the direction of that.
int RS_lineIntersectCylinder(const Vec3 *start, const Vec3 *direction, const Vec3 *center, const Vec3 *axis, float radius, float *first, float *last);

void RS_octreeAddToNode(OctreeNode *node, int asteroid, const Asteroid *place, float radius, float half_size, Vec3 center); // puts an asteroid into a node
void RS_octreeMove(int asteroid); // it has moved
void RS_octreeRemove(int asteroid); // takes it out of its leaves
void RS_octreeFree(); // frees the octree
void RS_octreeClear();
void RS_octreeInit(int asteroid_count); // makes it
OctreeNode *RS_octreeCreateLeaf(const Vec3 &center, float half_size); // makes a leaf
void RS_octreeNodeFree(OctreeNode *node); // frees a node and its children
void RS_octreeAdd(int asteroid, const Asteroid *place, float radius); // puts an asteroid into the octree
void RS_octreePack(); // puts the lists of all leaves into one block
unsigned short RS_octreeCountRoom(const OctreeNode *node); // how many asteroids fit into its leaves
void RS_octreePackNode(OctreeNode *node, int *used); // moves the lists of its leaves into the block

// Lets a function know when something hits the landscape, and lets the search for hits know what else there is (RS_collideAddTest, and RS_collideRemoveTest the
// opposite).
void RS_worldDummyAddHandler(int (*callback)(const Message *message));
void RS_worldDummyRemoveHandler(int (*callback)(const Message *message)); // no longer
void RS_collideAddTest(RayLineTest test_line, RayRadiusTest test_radius);
void RS_collideRemoveTest(RayLineTest test_line, RayRadiusTest test_radius);

}

inline void RS_octreeInsert(int asteroid, const Asteroid *place, float radius)
{
    OctreeNode *node = octree_root;
    float half_size = OCTREE_HALF_SIZE;
    Vec3 center;

    center.u.values[0] = 0.0f;
    center.u.values[1] = 0.0f;
    center.u.values[2] = 0.0f;
    RS_octreeAddToNode(node, asteroid, place, radius, half_size, center);
}

#define OCTREE_SET(result, x, y, z) \
    { \
        (result).u.values[0] = x; \
        (result).u.values[1] = y; \
        (result).u.values[2] = z; \
    }

// Finds the large asteroids near a line. RS_asteroidsFindNearLine does the same.
inline int RS_findAsteroids(const Vec3 *start, const Vec3 *direction, float length, int max, float radius, unsigned short *result)
{
    int count = 0;
    Vec3 center;

    center.u.values[0] = 0.0f;
    center.u.values[1] = 0.0f;
    center.u.values[2] = 0.0f;
    if (asteroid_field)
        RS_octreeFindNearLine(start, direction, length, radius, max, result, &count, asteroid_field, octree_root, &center, OCTREE_HALF_SIZE);
    return count;
}

// Gets the middle of a child. half_size: of the child.
#define OCTREE_CHILD_CENTER(result, center, half_size, child) \
    if ((child) == 0) \
        OCTREE_SET(result, (center).u.values[0] + (half_size), (center).u.values[1] + (half_size), (center).u.values[2] + (half_size)) \
    else if ((child) == 1) \
        OCTREE_SET(result, (center).u.values[0] + (half_size), (center).u.values[1] + (half_size), (center).u.values[2] - (half_size)) \
    else if ((child) == 2) \
        OCTREE_SET(result, (center).u.values[0] + (half_size), (center).u.values[1] - (half_size), (center).u.values[2] + (half_size)) \
    else if ((child) == 3) \
        OCTREE_SET(result, (center).u.values[0] + (half_size), (center).u.values[1] - (half_size), (center).u.values[2] - (half_size)) \
    else if ((child) == 4) \
        OCTREE_SET(result, (center).u.values[0] - (half_size), (center).u.values[1] + (half_size), (center).u.values[2] + (half_size)) \
    else if ((child) == 5) \
        OCTREE_SET(result, (center).u.values[0] - (half_size), (center).u.values[1] + (half_size), (center).u.values[2] - (half_size)) \
    else if ((child) == 6) \
        OCTREE_SET(result, (center).u.values[0] - (half_size), (center).u.values[1] - (half_size), (center).u.values[2] + (half_size)) \
    else \
        OCTREE_SET(result, (center).u.values[0] - (half_size), (center).u.values[1] - (half_size), (center).u.values[2] - (half_size))

// Whether a ball is not completely outside a node.
#define OCTREE_TOUCHES(center, half_size, place, radius) \
    (!((place).u.values[0] + (radius) < (center).u.values[0] - (half_size)) \
        && !((place).u.values[0] - (radius) > (center).u.values[0] + (half_size)) \
        && !((place).u.values[1] + (radius) < (center).u.values[1] - (half_size)) \
        && !((place).u.values[1] - (radius) > (center).u.values[1] + (half_size)) \
        && !((place).u.values[2] + (radius) < (center).u.values[2] - (half_size)) \
        && !((place).u.values[2] - (radius) > (center).u.values[2] + (half_size)))

// Whether something with a radius that moves along a line hits a box.
inline int RS_radiusHitsBox(const Vec3 *start, const Vec3 *direction, float length, const Vec3 *low, const Vec3 *high, float radius, BoxHit *hit)
{
    if (!RS_rayHitsGrownBox(start, direction, length, radius, low, high, hit))
        return 0;
    return RS_sweepHitsBox(start, direction, length, radius, low, high, hit);
}

// The same if the radius may be 0.
inline int RS_lineHitsBox(const Vec3 *start, const Vec3 *direction, const float &length, const Vec3 *low, const Vec3 *high, float radius, BoxHit *hit)
{
    if (radius == 0.0f)
        return RS_rayHitsGrownBox(start, direction, length, 0.0f, low, high, hit);
    return RS_radiusHitsBox(start, direction, length, low, high, radius, hit);
}

inline OctreeNode *RS_octreeMakeLeaf(const Vec3 &center, float half_size)
{
    OctreeNode *node;

    if (octree_node_count < OCTREE_POOL_NODES)
        node = &octree_nodes[octree_node_count++];
    else
        node = (OctreeNode *)RS_memAlloc(sizeof(OctreeNode), 0);
    node->has_children = 0;
    node->u.leaf.center = center;
    node->u.leaf.half_size = half_size;
    node->u.leaf.count = 0;
    node->u.leaf.asteroids = 0;
    node->u.leaf.capacity = 0;
    return node;
}

inline void RS_octreeFreeNode(OctreeNode *node)
{
    if (!node->has_children) {
        if (node->u.leaf.asteroids
            && (node->u.leaf.asteroids < octree_items || node->u.leaf.asteroids >= octree_items + octree_item_room)) // it isn't in the block of all lists
            RS_memFree(node->u.leaf.asteroids);
    } else {
        for (int i = 0; i < OCTREE_CHILD_COUNT; i++) {
            if (node->u.children[i])
                RS_octreeNodeFree(node->u.children[i]);
        }
    }
    if (node < octree_nodes || node >= octree_nodes + OCTREE_POOL_NODES)
        RS_memFree(node);
}

#endif

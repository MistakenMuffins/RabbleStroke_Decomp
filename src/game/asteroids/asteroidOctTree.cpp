// The octree of the large asteroids: which of them are in which part of space.

#include "asteroids/asteroid_field.h"

#define PLACE octree_places[asteroid]
#define POSITION(axis) asteroid_field->asteroids[asteroid].position.u.values[axis]
#define CENTER(axis) PLACE.leaves[leaf]->u.leaf.center.u.values[axis]
#define HALF_SIZE PLACE.leaves[leaf]->u.leaf.half_size

// Works out between which two coordinates the asteroid can move along an axis without touching another leaf, and without leaving one that it touches.
#define SET_BOUNDS(axis) \
    PLACE.low.u.values[axis] = CENTER(axis) - HALF_SIZE + radius; \
    PLACE.high.u.values[axis] = CENTER(axis) + HALF_SIZE - radius; \
    if (POSITION(axis) < PLACE.low.u.values[axis]) { \
        PLACE.low.u.values[axis] = CENTER(axis) - HALF_SIZE - radius; \
        PLACE.high.u.values[axis] = CENTER(axis) - HALF_SIZE + radius; \
    } else if (POSITION(axis) > PLACE.high.u.values[axis]) { \
        PLACE.low.u.values[axis] = CENTER(axis) + HALF_SIZE - radius; \
        PLACE.high.u.values[axis] = CENTER(axis) + HALF_SIZE + radius; \
    }

// Puts a large asteroid into a node of the octree. A leaf that is full gets children, unless it is too small for that; it gets a longer list then.
void RS_octreeAddToNode(OctreeNode *node, int asteroid, const Asteroid *place, float radius, float half_size, Vec3 center)
{
    int i;

    if (!node->has_children) {
        if (half_size < OCTREE_SPLIT_HALF_SIZE || node->u.leaf.count < OCTREE_LEAF_ROOM) {
            int leaf;

            if (++node->u.leaf.count > node->u.leaf.capacity) {
                int *asteroids;

                node->u.leaf.capacity += OCTREE_LEAF_ROOM;
                asteroids = (int *)RS_memAlloc(node->u.leaf.capacity * sizeof(int), 0);
                for (i = 0; i < node->u.leaf.count - 1; i++)
                    asteroids[i] = node->u.leaf.asteroids[i];
                asteroids[i] = asteroid;
                if (node->u.leaf.asteroids
                    && (node->u.leaf.asteroids < octree_items || node->u.leaf.asteroids >= octree_items + octree_item_room))
                    RS_memFree(node->u.leaf.asteroids);
                node->u.leaf.asteroids = asteroids;
            } else {
                node->u.leaf.asteroids[node->u.leaf.count - 1] = asteroid;
            }
            PLACE.leaves[PLACE.leaf_count++] = node;
            // Looks for the leaf that its middle is in.
            for (leaf = 0; leaf < PLACE.leaf_count; leaf++) {
                if (!(POSITION(0) < CENTER(0) - HALF_SIZE) && !(POSITION(0) > CENTER(0) + HALF_SIZE)
                    && !(POSITION(1) < CENTER(1) - HALF_SIZE) && !(POSITION(1) > CENTER(1) + HALF_SIZE)
                    && !(POSITION(2) < CENTER(2) - HALF_SIZE) && !(POSITION(2) > CENTER(2) + HALF_SIZE))
                    break;
            }
            if (leaf != PLACE.leaf_count) {
                SET_BOUNDS(0)
                SET_BOUNDS(1)
                SET_BOUNDS(2)
            }
        } else {
            int *asteroids = node->u.leaf.asteroids;
            float child_size = half_size * 0.5f;
            int count = node->u.leaf.count;

            // It is no longer a leaf: the asteroids in it forget it and go into the children that they touch, and then the new one does.
            node->has_children = 1;
            for (i = 0; i < node->u.leaf.count; i++) {
                for (int j = 0; j < octree_places[asteroids[i]].leaf_count; j++) {
                    if (octree_places[asteroids[i]].leaves[j] == node) {
                        for (int k = j; k < OCTREE_CHILD_COUNT - 1; k++)
                            octree_places[asteroids[i]].leaves[k] = octree_places[asteroids[i]].leaves[k + 1];
                        break;
                    }
                }
                octree_places[asteroids[i]].leaf_count--;
            }
            for (i = 0; i < OCTREE_CHILD_COUNT; i++) {
                Vec3 child_center;

                OCTREE_CHILD_CENTER(child_center, center, child_size, i);
                node->u.children[i] = RS_octreeMakeLeaf(child_center, child_size);
                for (int j = 0; j < count; j++) {
                    float other_radius = asteroid_field->models[asteroid_field->asteroids[asteroids[j]].model].radius
                        * asteroid_field->asteroids[asteroids[j]].scale;

                    if (OCTREE_TOUCHES(child_center, child_size, asteroid_field->asteroids[asteroids[j]].position, other_radius))
                        RS_octreeAddToNode(node->u.children[i], asteroids[j], &asteroid_field->asteroids[asteroids[j]], other_radius, child_size,
                                           child_center);
                }
            }
            if (asteroids && (asteroids < octree_items || asteroids >= octree_items + octree_item_room))
                RS_memFree(asteroids);
            RS_octreeAddToNode(node, asteroid, place, radius, half_size, center);
        }
    } else {
        float child_size = half_size * 0.5f;

        for (i = 0; i < OCTREE_CHILD_COUNT; i++) {
            Vec3 child_center;

            OCTREE_CHILD_CENTER(child_center, center, child_size, i);
            if (OCTREE_TOUCHES(child_center, child_size, place->position, radius))
                RS_octreeAddToNode(node->u.children[i], asteroid, place, radius, child_size, child_center);
        }
    }
}

// Puts a large asteroid that has moved into other leaves of the octree, if it has left the space that it could move in without that.
void RS_octreeMove(int asteroid)
{
    if (POSITION(0) < PLACE.low.u.values[0] || POSITION(0) > PLACE.high.u.values[0] || POSITION(1) < PLACE.low.u.values[1]
        || POSITION(1) > PLACE.high.u.values[1] || POSITION(2) < PLACE.low.u.values[2] || POSITION(2) > PLACE.high.u.values[2]) {
        RS_octreeRemove(asteroid);
        RS_octreeInsert(asteroid, &asteroid_field->asteroids[asteroid],
                        asteroid_field->models[asteroid_field->asteroids[asteroid].model].radius * asteroid_field->asteroids[asteroid].scale);
    }
}

// Takes a large asteroid out of the leaves of the octree that it is in. In each leaf the last number of the list moves to its place. Afterwards it is in no
// leaf (RS_octreeAdd puts it into others).
void RS_octreeRemove(int asteroid)
{
    int i;

    for (i = 0; i < octree_places[asteroid].leaf_count; i++) {
        int number = asteroid;

        octree_places[number].leaves[i]->u.leaf.count--;
        do {
        } while (0);

        if (octree_places[number].leaves[i]->u.leaf.count) {
            int j;

            for (j = 0; octree_places[number].leaves[i]->u.leaf.asteroids[j] != number; j++)
                ;
            octree_places[number].leaves[i]->u.leaf.asteroids[j] =
                octree_places[number].leaves[i]->u.leaf.asteroids[octree_places[number].leaves[i]->u.leaf.count];
        }
    }
    octree_places[asteroid].leaf_count = 0;
    for (i = 0; i < OCTREE_CHILD_COUNT; i++)
        octree_places[asteroid].leaves[i] = (OctreeNode *)OCTREE_LEAF_GONE;
}

// Frees the octree of the large asteroids.
void RS_octreeFree()
{
    if (octree_root) {
        RS_octreeFreeNode(octree_root);
        octree_root = 0;
    }
    if (octree_places) {
        RS_memFree(octree_places);
        octree_places = 0;
    }
    if (octree_nodes) {
        RS_memFree(octree_nodes);
        octree_nodes = 0;
    }
    if (octree_items) {
        RS_memFree(octree_items);
        octree_items = 0;
    }
}

// Lets the octree of the large asteroids start as one that isn't there.
void RS_octreeClear()
{
    octree_root = 0;
    octree_places = 0;
    octree_nodes = 0;
    octree_node_count = 0;
    octree_items = 0;
    octree_item_room = 0;
}

// Makes the octree of the large asteroids, with nothing in it.
void RS_octreeInit(int asteroid_count)
{
    Vec3 center;

    octree_nodes = (OctreeNode *)RS_memAlloc(OCTREE_POOL_NODES * sizeof(OctreeNode), 0);
    center.u.values[0] = 0.0f;
    center.u.values[1] = 0.0f;
    center.u.values[2] = 0.0f;
    octree_root = RS_octreeCreateLeaf(center, OCTREE_HALF_SIZE);
    octree_places = (OctreePlace *)RS_memAlloc(asteroid_count * sizeof(OctreePlace), 0);
    for (int i = 0; i < asteroid_count; i++)
        octree_places[i].leaf_count = 0;
}

// Makes a leaf of the octree of the large asteroids, with nothing in it.
OctreeNode *RS_octreeCreateLeaf(const Vec3 &center, float half_size)
{
    return RS_octreeMakeLeaf(center, half_size);
}

// Frees a node of the octree of the large asteroids, and all below it.
void RS_octreeNodeFree(OctreeNode *node)
{
    RS_octreeFreeNode(node);
}

// Puts a large asteroid into the octree, from the first node on.
void RS_octreeAdd(int asteroid, const Asteroid *place, float radius)
{
    OctreeNode *node = octree_root;
    float half_size = OCTREE_HALF_SIZE;
    Vec3 center;

    center.u.values[0] = 0.0f;
    center.u.values[1] = 0.0f;
    center.u.values[2] = 0.0f;
    RS_octreeAddToNode(node, asteroid, place, radius, half_size, center);
}

// Puts the lists of all leaves of the octree into one block, so that they need no longer be allocated one by one.
void RS_octreePack()
{
    int used;

    octree_item_room = RS_octreeCountRoom(octree_root);
    octree_items = (int *)RS_memAlloc(octree_item_room * sizeof(int), 0);
    used = 0;
    RS_octreePackNode(octree_root, &used);
}

// Returns how many asteroids fit into the leaves below a node of the octree.
unsigned short RS_octreeCountRoom(const OctreeNode *node)
{
    if (!node->has_children)
        return node->u.leaf.capacity;

    int total = 0;

    for (int i = 0; i < OCTREE_CHILD_COUNT; i++)
        total += RS_octreeCountRoom(node->u.children[i]);
    return total;
}

// Moves the lists of the leaves below a node of the octree into the block for all of them.
void RS_octreePackNode(OctreeNode *node, int *used)
{
    if (!node->has_children) {
        int *asteroids = node->u.leaf.asteroids;

        if (asteroids) {
            node->u.leaf.asteroids = &octree_items[*used];
            for (int i = 0; i < node->u.leaf.count; i++)
                octree_items[(*used)++] = asteroids[i];
            *used += node->u.leaf.capacity - node->u.leaf.count;
            RS_memFree(asteroids);
        }
    } else {
        for (int i = 0; i < OCTREE_CHILD_COUNT; i++)
            RS_octreePackNode(node->u.children[i], used);
    }
}

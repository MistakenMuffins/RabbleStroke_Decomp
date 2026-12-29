#ifndef OBJECT_TABLE_H
#define OBJECT_TABLE_H

// The table of all objects, and the lists that they are in: one for each type and one for each priority.
// RS_objectTableInit sets it up, RS_objectAdd adds an object, RS_objectAddType gives an object another type.

#include "objects/object_search.h"

enum {
    NO_INDEX = 0xffff, // the end of a list
    OBJECT_ID_BITS = 14 // of an object's id: its index. The other 18 are the generation of that place in the table.
};

// One place in a list.
struct ObjectNode {
    u16 next;
    u16 previous;
    // An object's id in the list of its handle, its address in the list of its priority, or 0 when it is removed, and its
    // handle in the other lists, or -1 when it is removed.
    int value;
};

struct ObjectList {
    u16 first;
    u16 last;
    int removed_value; // RS_objectListPurge takes the nodes that have it out of the list
};

struct FreeObject {
    u16 next;
    u16 previous;
};

struct ObjectTable {
    void *memory; // holds the arrays below
    ObjectList priorities[16];
    ObjectList types[OBJECT_TYPE_COUNT];
    unsigned char unk_2f4[0x374 - 0x2f4];
    ObjectList updates; // the objects that still have to be updated in this frame
    FreeObject *free_objects;
    WObject **objects;
    u16 first_free_object;
    u16 free_object_count;
    u16 *object_generations; // goes up when a place gets free, so that old ids can be told apart
    ObjectNode *nodes;
    u16 *node_generations;
    u16 first_free_node;
    u16 last_free_node;

    // RS_objectTableInit sets the table up.
    ObjectTable() {}

    u16 RS_findListNode(int handle)
    {
        u16 index = handle;
        if (index != NO_INDEX && node_generations[index] == (u32)handle >> 16)
            return index;
        return NO_INDEX;
    }

    // The index of an object, or -1 if it is gone.
    int RS_findObject(u32 id)
    {
        int index = id & ((1 << OBJECT_ID_BITS) - 1);
        if (object_generations[index] == id >> OBJECT_ID_BITS)
            return index;
        return -1;
    }

    // The object of a handle that is known to be good.
    WObject *RS_getObject(int handle)
    {
        u32 id = nodes[(u16)handle].value;
        return objects[id & ((1 << OBJECT_ID_BITS) - 1)];
    }
};

extern "C" {

extern ObjectTable all_objects;
extern int object_node_limit; // how many nodes there are

void *RS_memAlloc(unsigned int size, int flags); // allocates memory
unsigned int RS_memGetFreePhysical(); // how much memory is free, in bytes
void RS_memFree(void *memory); // frees memory
void RS_memFreeLater(void *memory, int frames); // frees it after so many frames: the graphics chip can still need it
Transform *RS_objectGetTransform(int handle); // the transform of the object of a handle, or 0
Transform *RS_handleGetTransform(int handle);
int RS_objectExists(int handle); // whether the object of a handle still exists
int RS_handleExists(int handle);
void DCStoreRange(const void *memory, unsigned int size); // writes the data cache back to memory
void *RS_memSet(void *memory, int value, unsigned int size); // memset
int RS_memCompare(const void *a, const void *b, unsigned int size); // memcmp: 0 if they are the same
void *RS_memClear(void *memory, unsigned int size); // clears memory, and returns it

WObject *RS_handleResolve(int handle);
void RS_nodeFree(int node); // makes a node free
int RS_nodeFreeAll(); // makes all nodes free
// Put a value at the start of a list, at its end or before a node. They give the handle of its node.
int RS_objectListAddFirst(ObjectList *list, int value);
int RS_objectListAddLast(ObjectList *list, int value);
int RS_objectListInsertBefore(ObjectList *list, int node, int value);
void RS_objectPlaceFree(int index); // makes the place of an object free
void RS_objectListPurge(ObjectList *list); // takes the removed objects out of a list
void RS_objectRemoveLeastImportant(); // removes the least important object that can be missed, to make room for another one
void RS_objectSearchAlloc(); // makes room for the results of a search
void RS_objectSearchFree();
void RS_objectHideFromSearch(int hide, const int *handles, int count); // hides objects from ObjectIterator, or shows them again
void RS_objectUpdateAllOfType(int type, float seconds); // updates all objects of a type for one frame
void RS_objectRemoveByHandle(int handle); // removes the object, or marks it for that
void RS_objectTypesFromList(ObjectTypes *types, const int *list, int count); // makes a set from a list of types

}

// The node of a handle, or NO_INDEX if it is gone. A handle has the index in the low half and the generation in the high.
inline u16 RS_findNode(int handle)
{
    u16 index = handle;
    if (index != NO_INDEX && all_objects.node_generations[index] == (u32)handle >> 16)
        return index;
    return NO_INDEX;
}

// Takes the first free node. Gives its handle.
inline int RS_takeNode()
{
    int node = -1;
    if (all_objects.first_free_node != NO_INDEX) {
        node = all_objects.first_free_node;
        int next = all_objects.nodes[node].next;
        all_objects.first_free_node = next;
        if (all_objects.first_free_node != NO_INDEX)
            all_objects.nodes[all_objects.first_free_node].previous = NO_INDEX;
        else
            all_objects.last_free_node = NO_INDEX;
    }
    node |= all_objects.node_generations[node] << 16;
    return node;
}

inline u16 RS_nextNode(u16 node) { return all_objects.nodes[node].next; }

// The same as RS_isInCone for the way from a place to an object, or 0 if that is gone.
inline int RS_isObjectInCone(int handle, const Transform *transform, const Vec3 &line, const ConeSearch &cone, float length_squared)
{
    const WObject *object = RS_handleResolve(handle);
    if (object) {
        Vec3 way;
        way.RS_setDifference(object->transform.position, transform->position);
        float distance_squared = way.RS_dot(way);
        if (distance_squared < length_squared) {
            float along = line.RS_dot(way);
            along = along < 0.0f ? -(along * along) : along * along;
            float low = cone.min_cosine;
            low = low * low * (low < 0.0f ? -distance_squared : distance_squared) * length_squared;
            if (along >= low)
                return 1;
        }
    }
    return 0;
}

// How far an object is from a transform; 1e37 if it is gone.
inline float RS_getDistanceTo(const Transform *from, int handle)
{
    const Transform *to = RS_objectGetTransform(handle);

    if (!to)
        return 1e37f;

    Vec3 way;

    way.RS_setDifference(to->position, from->position);
    return RS_vec3Length(&way);
}

#endif

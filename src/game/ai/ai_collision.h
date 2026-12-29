#ifndef AI_COLLISION_H
#define AI_COLLISION_H

// Keeps the characters, walkers and droids that the computer controls from walking through each other. Each has a circle around it, and all circles are
// in two lists, one sorted by x and one by z, so that those near each other are found quickly.

#include "characters/character.h"

enum { AI_COLLISION_END = 105 };

// One object in one of the two lists.
struct AIcollisionNode {
    union {
        R3Object *object;
        int end; // AI_COLLISION_END: the first or the last one of the list, which has no object
    };
    float place; // x or z of its position
    float radius;
    AIcollisionNode *previous;
    AIcollisionNode *next;
    unsigned char flags; // see NEARBY_...
};

struct AIcollisionLists {
    float largest_radius; // of all that are in the lists
    AIcollisionNode *x_list; // the first one, sorted by x
    AIcollisionNode *z_list;

    AIcollisionLists() NAMED(AIcollisionLists__ctor);
    ~AIcollisionLists();

    AIcollisionNode *RS_allocNode() NAMED(AIcollisionLists__RS_allocNode);
    void RS_freeNode(AIcollisionNode *node) NAMED(AIcollisionLists__RS_freeNode);
    void RS_add(NearbyEntry *nearby, const Vec3 *position, float radius, R3Object *object, int flags) NAMED(AIcollisionLists__RS_add);
    void RS_remove(NearbyEntry *nearby) NAMED(AIcollisionLists__RS_remove);
    void RS_move(NearbyEntry *nearby, const Transform *transform) NAMED(AIcollisionLists__RS_move); // the object has another position now
    void RS_pushOut(NearbyEntry *nearby, Transform *transform) NAMED(AIcollisionLists__RS_pushOut); // moves an object away from all others that it touches
    void RS_addFlags(NearbyEntry *nearby, unsigned char flags) NAMED(AIcollisionLists__RS_addFlags); // see NEARBY_...
    void RS_setRadius(NearbyEntry *nearby, float radius) NAMED(AIcollisionLists__RS_setRadius);
    R3Object *RS_findNearest(NearbyEntry *nearby, int flags) NAMED(AIcollisionLists__RS_findNearest); // the nearest other object with all of these flags, or 0
    // Moves an object with this radius away from another one, if they touch; returns whether they do.
    int RS_pushFrom(Transform *transform, const AIcollisionNode *other, float radius) NAMED(AIcollisionLists__RS_pushFrom);
};

extern "C" {

extern AIcollisionLists *ai_collision_lists; // 0 until the first object is added

void RS_aiCollisionRemove(NearbyEntry *nearby); // takes an object out of the lists
void RS_aiCollisionMove(NearbyEntry *nearby, const Transform *transform); // the object has another position now
void RS_aiCollisionPushOut(NearbyEntry *nearby, Transform *transform); // moves an object away from all others that it touches
void RS_aiCollisionSetRadius(NearbyEntry *nearby, float radius); // changes the radius of its circle
void RS_aiCollisionFreeLists(); // removes the lists

}

// The same as RS_aiCollisionInit, RS_aiCollisionAdd and RS_aiCollisionRemove.
inline void RS_initNearby(NearbyEntry &nearby)
{
    nearby.x_node = 0;
    nearby.z_node = 0;
    nearby.is_waiting = 0;
    nearby.touch_flags = 0;
}

inline void RS_addToCollisionLists(NearbyEntry *nearby, const Vec3 *position, float radius, R3Object *object, int flags)
{
    if (!ai_collision_lists)
        ai_collision_lists = new AIcollisionLists;
    ai_collision_lists->RS_add(nearby, position, radius, object, flags);
}

inline void RS_removeFromCollisionLists(NearbyEntry *nearby)
{
    if (!ai_collision_lists)
        ai_collision_lists = new AIcollisionLists;
    ai_collision_lists->RS_remove(nearby);
}

#endif

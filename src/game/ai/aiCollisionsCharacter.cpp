
class type_info;
#pragma implementation "OBJaiCollisionBlocker"

#include "ai/ai_collision.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "objects/object_table.h"

#define NO_NODE_DISTANCE 1e11f // farther away than anything

// Makes the two lists of AIcollisionLists. Each has one node before all others and one after them, so that a search always ends.
AIcollisionLists::AIcollisionLists()
{
    largest_radius = 0.0f;

    AIcollisionNode *first = RS_allocNode();
    x_list = first;
    first->end = AI_COLLISION_END;
    first->place = -10000000.0f;
    first->radius = 0.0f;
    first->previous = 0;
    AIcollisionNode *last = first->next = RS_allocNode();
    last->end = AI_COLLISION_END;
    last->place = 10000000.0f;
    last->radius = 0.0f;
    last->previous = x_list;
    last->next = 0;

    first = RS_allocNode();
    z_list = first;
    first->end = AI_COLLISION_END;
    first->place = -10000000.0f;
    first->radius = 0.0f;
    first->previous = 0;
    last = first->next = RS_allocNode();
    last->end = AI_COLLISION_END;
    last->place = 10000000.0f;
    last->radius = 0.0f;
    last->previous = z_list;
    last->next = 0;
}

// Whether nobody waits because of this one.
inline int RS_goesFirst(const AIcollisionNode *node) { return node->flags & NEARBY_GOES_FIRST; }

// Moves an object away from all others that it touches, and notes what it touches. Of two that touch, one is told to wait: the one whose object
// has the higher address, but never because of one with NEARBY_GOES_FIRST. The loop only looks through the list that is sorted by x: whoever touches it is in
// there as well.
void AIcollisionLists::RS_pushOut(NearbyEntry *nearby, Transform *transform)
{
    nearby->is_waiting = 0;
    nearby->touch_flags &= ~(NEARBY_TOUCHES_BLOCKER | NEARBY_TOUCHES);
    AIcollisionNode *x_node = nearby->x_node;
    if (!x_node)
        return;
    AIcollisionNode *z_node = nearby->z_node;
    for (int i = 0; i < 1; i++) {
        AIcollisionNode *node = z_node;
        if (i == 0)
            node = x_node;
        float edge = node->place - node->radius;
        AIcollisionNode *other = node->previous;
        float limit = edge - largest_radius;
        while (other->place > limit) {
            if (other->place + other->radius > edge && RS_pushFrom(transform, other, node->radius)) {
                if (node->object > other->object && !RS_goesFirst(other))
                    nearby->is_waiting = 1;
                if (other->flags & NEARBY_BLOCKER)
                    nearby->touch_flags |= NEARBY_TOUCHES_BLOCKER;
                nearby->touch_flags |= NEARBY_TOUCHES;
            }
            other = other->previous;
        }
        node = z_node;
        if (i == 0)
            node = x_node;
        edge = node->place + node->radius;
        other = node->next;
        limit = edge + largest_radius;
        while (other->place < limit) {
            if (other->place - other->radius < edge && RS_pushFrom(transform, other, node->radius)) {
                if (node->object > other->object && !RS_goesFirst(other))
                    nearby->is_waiting = 1;
                if (other->flags & NEARBY_BLOCKER)
                    nearby->touch_flags |= NEARBY_TOUCHES_BLOCKER;
                nearby->touch_flags |= NEARBY_TOUCHES;
            }
            other = other->next;
        }
    }
}

// How far away the object of a node is, as a square.
inline float RS_nodeDistance(const AIcollisionNode *node, const Transform *transform)
{
    if (node && node->end != AI_COLLISION_END)
        return RS_distanceSquared(node->object->transform.position, transform->position);
    return NO_NODE_DISTANCE;
}

// Finds the nearest other object that has all of these flags (see NEARBY_...), or 0. It goes through both lists in both directions at the same time
// and always looks at the nearest of the four that are next. It takes the first one that fits, so it can miss a nearer one.
R3Object *AIcollisionLists::RS_findNearest(NearbyEntry *nearby, int flags)
{
    if (!nearby->x_node)
        return 0;
    const Transform *transform = &nearby->x_node->object->transform;
    AIcollisionNode *z_previous = nearby->z_node->previous;
    AIcollisionNode *z_next = nearby->z_node->next;
    AIcollisionNode *x_previous = nearby->x_node->previous;
    AIcollisionNode *x_next = nearby->x_node->next;
    float x_previous_distance = RS_nodeDistance(x_previous, transform);
    float x_next_distance = RS_nodeDistance(x_next, transform);
    float z_previous_distance = RS_nodeDistance(z_previous, transform);
    float z_next_distance = RS_nodeDistance(z_next, transform);
    R3Object *result = 0;
    do {
        int nearest = 0;
        float distance = x_previous_distance;
        if (x_next_distance < distance) {
            nearest = 1;
            distance = x_next_distance;
        }
        if (z_previous_distance < distance) {
            nearest = 2;
            distance = z_previous_distance;
        }
        if (z_next_distance < distance) {
            nearest = 3;
            distance = z_next_distance;
        }
        if (distance == NO_NODE_DISTANCE)
            break;
        switch (nearest) {
        case 0:
            if ((x_previous->flags & flags) == flags)
                result = x_previous->object;
            else {
                x_previous = x_previous->previous;
                x_previous_distance = RS_nodeDistance(x_previous, transform);
            }
            break;
        case 1:
            if ((x_next->flags & flags) == flags)
                result = x_next->object;
            else {
                x_next = x_next->next;
                x_next_distance = RS_nodeDistance(x_next, transform);
            }
            break;
        case 2:
            if ((z_previous->flags & flags) == flags)
                result = z_previous->object;
            else {
                z_previous = z_previous->previous;
                z_previous_distance = RS_nodeDistance(z_previous, transform);
            }
            break;
        case 3:
            if ((z_next->flags & flags) == flags)
                result = z_next->object;
            else {
                z_next = z_next->next;
                z_next_distance = RS_nodeDistance(z_next, transform);
            }
            break;
        }
    } while (!result);
    return result;
}

// If an object touches another one it is moved away from that, a part of the way in each frame, and half as much to the side, so that two do not block
// each other for ever. If both are at the same place the direction is random. Returns whether they touch.
int AIcollisionLists::RS_pushFrom(Transform *transform, const AIcollisionNode *other, float radius)
{
    Vec3 way;
    way.RS_setDifference(transform->position, other->object->transform.position);
    float distance = RS_vec3Length(&way);
    float wanted = radius + other->radius;
    if (distance < wanted) {
        float step = wanted - distance + 0.1f;
        step *= frame_seconds;
        step *= 0.15f;
        step *= game_frame_rate;
        distance = step;
        way.u.values[1] = 0.0f;
        if (RS_vec3Normalize(&way) < 0.00001f) {
            way.u.values[0] = RS_randRange(-1.0f, 1.0f);
            way.u.values[2] = RS_randRange(-1.0f, 1.0f);
            RS_vec3Normalize(&way);
        }
        transform->position.RS_addScaled(way, distance);
        float side = way.u.values[0] * transform->rotation[0].u.values[0];
        side += way.u.values[2] * transform->rotation[0].u.values[2];
        if (side > 0.0f)
            side = 0.5f;
        else
            side = -0.5f;
        transform->position.RS_addScaled(transform->rotation[0], distance * side);
        return 1;
    }
    return 0;
}

// Removes the lists for AI collisions, when a part of a level is over (GAMElevel::RS_free).
void RS_aiCollisionFreeLists()
{
    if (ai_collision_lists) {
        delete ai_collision_lists;
        ai_collision_lists = 0;
    }
}

// The first values of what an object has for the lists for AI collisions: it is not in them yet.
void RS_aiCollisionInit(NearbyEntry &nearby)
{
    RS_initNearby(nearby);
}

// Puts an object into the lists for AI collisions, so that the others do not walk through it. Makes the lists if there are none yet.
void RS_aiCollisionAdd(NearbyEntry *nearby, const Vec3 *position, float radius, R3Object *object, int flags)
{
    RS_addToCollisionLists(nearby, position, radius, object, flags);
}

// Sets more flags of an object in the lists for AI collisions, see NEARBY_...
void RS_aiCollisionAddFlags(NearbyEntry &nearby, unsigned char flags)
{
    ai_collision_lists->RS_addFlags(&nearby, flags);
}

// Takes an object out of the lists for AI collisions.
void RS_aiCollisionRemove(NearbyEntry *nearby)
{
    RS_removeFromCollisionLists(nearby);
}

// An object has moved: keeps the lists for AI collisions sorted.
void RS_aiCollisionMove(NearbyEntry *nearby, const Transform *transform)
{
    ai_collision_lists->RS_move(nearby, transform);
}

// Moves an object away from all others that it touches, unless it is one that stays where it is.
void RS_aiCollisionPushOut(NearbyEntry *nearby, Transform *transform)
{
    if (!(nearby->touch_flags & NEARBY_STAYS))
        ai_collision_lists->RS_pushOut(nearby, transform);
}

// Changes the radius of an object's circle in the lists for AI collisions.
void RS_aiCollisionSetRadius(NearbyEntry *nearby, float radius)
{
    ai_collision_lists->RS_setRadius(nearby, radius);
}

// The nearest other object that has all of these flags (see NEARBY_...), or 0.
R3Object *RS_aiCollisionFindNearest(NearbyEntry *nearby, int flags)
{
    if (!ai_collision_lists)
        return 0;
    return ai_collision_lists->RS_findNearest(nearby, flags);
}

// Removes the lists for AI collisions and all their nodes.
AIcollisionLists::~AIcollisionLists()
{
    AIcollisionNode *node = x_list;
    while (node) {
        AIcollisionNode *old = node;
        node = node->next;
        delete old;
    }
    node = z_list;
    while (node) {
        AIcollisionNode *old = node;
        node = node->next;
        delete old;
    }
}

// Puts an object into both lists, where it belongs by its position.
void AIcollisionLists::RS_add(NearbyEntry *nearby, const Vec3 *position, float radius, R3Object *object, int flags)
{
    for (int i = 0; i <= 1; i++) {
        AIcollisionNode *node = RS_allocNode();
        AIcollisionNode **result;
        AIcollisionNode *other;
        node->object = object;
        node->radius = radius;
        node->flags = flags;
        if (i == 0) {
            node->place = position->u.values[0];
            result = &nearby->x_node;
            other = x_list;
        } else {
            node->place = position->u.values[2];
            result = &nearby->z_node;
            other = z_list;
        }
        for (; node->place >= other->next->place; other = other->next)
            ;
        node->previous = other;
        node->next = other->next;
        other->next = node;
        node->next->previous = node;
        *result = node;
    }
    if (radius > largest_radius)
        largest_radius = radius;
}

// Takes an object out of both lists. If it was the largest one, the largest of the others is looked for.
void AIcollisionLists::RS_remove(NearbyEntry *nearby)
{
    if (nearby->x_node) {
        if (nearby->x_node->radius == largest_radius) {
            AIcollisionNode *node = x_list->next;
            largest_radius = 0.0f;
            for (; node; node = node->next) {
                if (node->radius > largest_radius)
                    largest_radius = node->radius;
            }
        }
        nearby->x_node->previous->next = nearby->x_node->next;
        nearby->x_node->next->previous = nearby->x_node->previous;
        nearby->z_node->previous->next = nearby->z_node->next;
        nearby->z_node->next->previous = nearby->z_node->previous;
        RS_freeNode(nearby->x_node);
        RS_freeNode(nearby->z_node);
        nearby->x_node = 0;
        nearby->z_node = 0;
    }
}

// Changes the radius of an object's circle.
void AIcollisionLists::RS_setRadius(NearbyEntry *nearby, float radius)
{
    if (nearby->x_node)
        nearby->x_node->radius = radius;
    if (nearby->z_node)
        nearby->z_node->radius = radius;
    if (radius > largest_radius && (nearby->x_node || nearby->z_node))
        largest_radius = radius;
}

// Memory for a node of the lists for AI collisions.
AIcollisionNode *AIcollisionLists::RS_allocNode()
{
    return (AIcollisionNode *)RS_memAlloc(sizeof(AIcollisionNode), 0);
}

// Frees the memory of a node of the lists for AI collisions.
void AIcollisionLists::RS_freeNode(AIcollisionNode *node)
{
    RS_memFree(node);
}

// Does nothing. RS_aiLevelStart calls it when a level starts.
void RS_characterCollisionStart()
{
}

// Frees lbl_800A2F0C when a level ends.
void RS_characterCollisionEnd()
{
    if (lbl_800A2F0C)
        delete lbl_800A2F0C;
}

// Runs in each frame, but does nothing: lbl_800A2F0C is always 0. BUG: it calls itself, so with something in lbl_800A2F0C it would never end.
void RS_characterCollisionUpdate()
{
    if (lbl_800A2F0C)
        RS_characterCollisionUpdate();
}

// Makes an OBJaiCollisionBlocker: an object that keeps the others away from the camera.
OBJaiCollisionBlocker *OBJaiCollisionBlocker::RS_create(int type)
{
    return new OBJaiCollisionBlocker(type);
}

// A new OBJaiCollisionBlocker gets a circle with a radius of 2 in the lists for AI collisions. It is moved to the camera later (RS_collisionBlockerUpdate).
void RS_collisionBlockerInit(OBJaiCollisionBlocker *blocker)
{
    RS_transformReset(&blocker->RS_changeTransform());
    RS_initNearby(blocker->nearby);
    RS_addToCollisionLists(&blocker->nearby, &blocker->transform.position, 2.0f, blocker, 0);
    ai_collision_lists->RS_addFlags(&blocker->nearby, NEARBY_BLOCKER);
    RS_objectAddType(blocker, GRP_HARMLESS);
    blocker->RS_applyTransform();
}

// Sets more flags of an object, in both of its nodes.
void AIcollisionLists::RS_addFlags(NearbyEntry *nearby, unsigned char flags)
{
    if (nearby->x_node) {
        nearby->x_node->flags |= flags;
        nearby->z_node->flags |= flags;
    }
}

extern "C" {

// Moves the OBJaiCollisionBlocker to where the camera of the first player is.
void RS_collisionBlockerUpdate(OBJaiCollisionBlocker *blocker)
{
    View *view = RS_viewGet(0);
    Transform &transform = blocker->RS_changeTransform();
    transform.position = view->camera->draw_position;
    ai_collision_lists->RS_move(&blocker->nearby, &transform);
}

}

// An object has moved: puts its two nodes where they belong now, so that the lists stay sorted.
void AIcollisionLists::RS_move(NearbyEntry *nearby, const Transform *transform)
{
    for (int i = 0; i <= 1; i++) {
        AIcollisionNode *node;
        if (i == 0) {
            node = nearby->x_node;
            if (!node)
                return;
            node->place = transform->position.u.values[0];
        } else {
            node = nearby->z_node;
            node->place = transform->position.u.values[2];
        }
        if (node->place < node->previous->place) {
            node->previous->next = node->next;
            node->next->previous = node->previous;
            AIcollisionNode *other = node->previous;
            while (other->previous->place > node->place)
                other = other->previous;
            AIcollisionNode *previous = other->previous;
            node->next = other;
            node->previous = previous;
            previous->next = node;
            node->next->previous = node;
        } else if (node->place > node->next->place) {
            node->previous->next = node->next;
            node->next->previous = node->previous;
            AIcollisionNode *other = node->next;
            while (other->next->place < node->place)
                other = other->next;
            AIcollisionNode *next = other->next;
            node->previous = other;
            node->next = next;
            other->next = node;
            node->next->previous = node;
        }
    }
}

extern "C" {

// Takes the OBJaiCollisionBlocker out of the lists for AI collisions and deletes it.
void RS_collisionBlockerDelete(OBJaiCollisionBlocker *blocker)
{
    RS_removeFromCollisionLists(&blocker->nearby);
    delete blocker;
}

}

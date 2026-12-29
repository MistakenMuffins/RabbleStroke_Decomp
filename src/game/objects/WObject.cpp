// The class WObject.

class type_info;
#pragma implementation "WObject"

#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"

// Rounds a size up to whole words.
#define ALIGN_4(size) (((size) + 3) & ~3)

// The table of all objects.
ObjectTable all_objects;

// Makes a node free: adds it to the end of the list of free nodes. Its old handles are no good from then on.
void RS_nodeFree(int node)
{
    if (all_objects.last_free_node != NO_INDEX) {
        all_objects.nodes[node].previous = all_objects.last_free_node;
        all_objects.nodes[all_objects.last_free_node].next = node;
        all_objects.nodes[node].next = NO_INDEX;
        all_objects.last_free_node = node;
    } else {
        all_objects.first_free_node = all_objects.last_free_node = node;
        all_objects.nodes[node].next = all_objects.nodes[node].previous = NO_INDEX;
    }
    all_objects.node_generations[node]++;
}

// Makes all nodes free.
int RS_nodeFreeAll()
{
    all_objects.first_free_node = 0;
    all_objects.last_free_node = object_node_limit - 1;
    for (int i = 0; i < object_node_limit; i++) {
        all_objects.nodes[i].next = i + 1;
        all_objects.nodes[i].previous = i - 1;
    }
    all_objects.nodes[0].previous = NO_INDEX;
    all_objects.nodes[object_node_limit - 1].next = NO_INDEX;
    // BUG: sizeof gives the size of a pointer here: only the first four bytes are cleared.
    RS_memSet(all_objects.node_generations, 0, sizeof(all_objects.node_generations));
    return 1;
}

// Takes the removed objects out of a list.
void RS_objectListPurge(ObjectList *list)
{
    int node = list->first;
    while (node != NO_INDEX) {
        if (all_objects.nodes[node].value == list->removed_value) {
            int neighbour = all_objects.nodes[node].previous;
            if (neighbour != NO_INDEX)
                all_objects.nodes[neighbour].next = all_objects.nodes[node].next;
            if (node == list->last)
                list->last = neighbour;
            neighbour = all_objects.nodes[node].next;
            if (neighbour != NO_INDEX)
                all_objects.nodes[neighbour].previous = all_objects.nodes[node].previous;
            if (node == list->first)
                list->first = neighbour;
            RS_nodeFree(node);
            node = neighbour;
        } else {
            node = all_objects.nodes[node].next;
        }
    }
}

// Puts a value at the start of a list. Gives the handle of its node.
int RS_objectListAddFirst(ObjectList *list, int value)
{
    int handle = RS_takeNode();
    u16 node = handle;
    all_objects.nodes[node].value = value;
    all_objects.nodes[node].next = list->first;
    if (list->first != NO_INDEX) {
        all_objects.nodes[list->first].previous = node;
        list->first = node;
    } else {
        list->first = list->last = node;
    }
    return handle;
}

// Puts a value at the end of a list. Gives the handle of its node.
int RS_objectListAddLast(ObjectList *list, int value)
{
    int handle = RS_takeNode();
    u16 node = handle;
    all_objects.nodes[node].value = value;
    all_objects.nodes[node].next = NO_INDEX;
    all_objects.nodes[node].previous = list->last;
    if (list->last != NO_INDEX) {
        all_objects.nodes[list->last].next = node;
        list->last = node;
    } else {
        list->last = list->first = node;
    }
    return handle;
}

// Puts a value into a list, before a node. Gives the handle of its own node.
int RS_objectListInsertBefore(ObjectList *list, int next, int value)
{
    if (list->first == NO_INDEX || next == list->first)
        return RS_objectListAddFirst(list, value);
    if (next == NO_INDEX)
        return RS_objectListAddLast(list, value);

    int handle = RS_takeNode();
    u16 node = handle;
    all_objects.nodes[node].value = value;
    all_objects.nodes[node].next = next;
    all_objects.nodes[all_objects.nodes[node].previous = all_objects.nodes[next].previous].next = node;
    all_objects.nodes[next].previous = node;
    return handle;
}

// Makes the place of an object free: adds it to the end of the ring of free places. The object's old id is no good from
// then on.
void RS_objectPlaceFree(int index)
{
    all_objects.free_objects[index].next = all_objects.first_free_object;
    all_objects.free_objects[all_objects.free_objects[index].previous
        = all_objects.free_objects[all_objects.first_free_object].previous].next = index;
    all_objects.free_objects[all_objects.first_free_object].previous = index;
    all_objects.object_generations[index]++;
}

// Fills in an empty list.
inline void RS_initList(ObjectList &list, int removed_value)
{
    list.first = list.last = NO_INDEX;
    list.removed_value = removed_value;
}

extern "C" {

// Sets up the table of all objects.
int RS_objectTableInit(int object_count, int node_count)
{
    object_limit = object_count;
    object_node_limit = node_count;
    int size = ALIGN_4(object_count * sizeof(FreeObject));
    size += ALIGN_4(object_count * sizeof(WObject *));
    size += ALIGN_4(object_count * sizeof(u16));
    size += ALIGN_4(node_count * sizeof(ObjectNode));
    size += ALIGN_4(node_count * sizeof(u16));
    all_objects.memory = RS_memAlloc(size, 0x100);

    char *next = (char *)all_objects.memory;
    all_objects.free_objects = (FreeObject *)next;
    next += ALIGN_4(object_count * sizeof(FreeObject));
    all_objects.objects = (WObject **)next;
    next += ALIGN_4(object_count * sizeof(WObject *));
    all_objects.object_generations = (u16 *)next;
    next += ALIGN_4(object_count * sizeof(u16));
    all_objects.nodes = (ObjectNode *)next;
    next += ALIGN_4(node_count * sizeof(ObjectNode));
    all_objects.node_generations = (u16 *)next;
    // BUG: sizeof gives the size of a pointer here, not of the array: only the first four bytes are cleared.
    RS_memSet(all_objects.objects, 0, sizeof(all_objects.objects));
    RS_memSet(all_objects.object_generations, 0, sizeof(all_objects.object_generations));

    for (int i = 0; i < object_limit; i++) {
        all_objects.free_objects[i].next = i + 1;
        all_objects.free_objects[i].previous = i - 1;
    }
    all_objects.free_objects[0].previous = object_limit - 1;
    all_objects.free_objects[object_limit - 1].next = 0;
    all_objects.first_free_object = 0;
    all_objects.free_object_count = object_limit;
    RS_nodeFreeAll();

    for (int i = 0; i < 16; i++)
        RS_initList(all_objects.priorities[i], 0);
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++)
        RS_initList(all_objects.types[i], -1);
    RS_initList(all_objects.updates, -1);
    frame_seconds = 1.0f / 60.0f;
    frame_number = 0;
    RS_objectSearchAlloc();
    return 1;
}

// Updates all objects of one type, except new ones and those that were updated in this frame already.
void RS_objectUpdateAllOfType(int type, float frame_time)
{
    frame_seconds = frame_time;
    ObjectIterator iterator;
    for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        WObject *object = RS_objectFromHandle(handle);
        if (!object)
            continue;
        if (!(object->flags & OBJECT_REMOVE_LATER)) {
            if (object->flags & OBJECT_NEW || object->added_frame == frame_number)
                continue;
            object->flags |= OBJECT_UPDATING;
            u32 start = OSGetTick();
            object->RS_update();
            object->RS_updateEffects();
            int ticks = OSGetTick() - start;
            object->update_time = (object->update_time + ticks) >> 1;
            object->flags &= ~OBJECT_UPDATING;
            object->added_frame = frame_number;
        }
        if (object->flags & OBJECT_REMOVE_LATER) {
            object->flags |= OBJECT_REMOVED;
            object->RS_delete();
        } else if (object->flags & TRANSFORM_CHANGED) {
            object->RS_applyTransform();
        }
    }
}

// Takes the first node out of a list and makes it free.
inline void RS_removeFirst(ObjectList *list)
{
    int node = list->first;
    if (node != NO_INDEX) {
        int next = all_objects.nodes[node].next;
        list->first = next;
        if (list->first != NO_INDEX)
            all_objects.nodes[list->first].previous = NO_INDEX;
        else
            list->last = NO_INDEX;
    }
    RS_nodeFree(node);
}

// The first node of a list, or NO_INDEX.
inline int RS_firstNode(ObjectList *list) { return list->first; }

// Updates the new objects for the first time, then counts the frame.
void RS_objectUpdateNew(float frame_time)
{
    frame_seconds = frame_time;
    int node = RS_firstNode(&all_objects.updates);
    while (node != NO_INDEX) {
        ObjectTable &table = all_objects;
        WObject *object = RS_objectFromHandle(table.nodes[node].value);
        if (object) {
            object->flags |= OBJECT_UPDATING;
            object->RS_update();
            object->RS_updateEffects();
            object->flags &= ~(OBJECT_UPDATING | OBJECT_NEW);
            if (object->flags & OBJECT_REMOVE_LATER) {
                object->flags |= OBJECT_REMOVED;
                object->RS_delete();
            } else if (object->flags & TRANSFORM_CHANGED) {
                object->RS_applyTransform();
            }
        }
        int next = all_objects.nodes[node].next;
        RS_removeFirst(&all_objects.updates);
        node = next;
    }
    frame_number++;
}

}

// Starts going through the objects of a type: gives the handle of the first one, or -1.
int RS_objectIterFirst(int type, ObjectIterator *iterator)
{
    int handle = NO_HANDLE;
    iterator->index = NO_INDEX;

    const ObjectList *list = &all_objects.types[type];
    int index = list->first;
    while (index != NO_INDEX && (handle = all_objects.nodes[index].value) == NO_HANDLE)
        index = RS_nextNode(index);
    iterator->index = index;

    if (handle != NO_HANDLE && all_objects.RS_getObject(handle)->RS_isHidden())
        return RS_objectIterNext(iterator);
    return handle;
}

// Gives the handle of the next object of a type, or -1 after the last one. Skips hidden objects.
int RS_objectIterNext(ObjectIterator *iterator)
{
    int handle = NO_HANDLE;
    if (iterator->index != NO_INDEX) {
        int index = all_objects.nodes[iterator->index].next;
        while (index != NO_INDEX) {
            handle = all_objects.nodes[index].value;
            if (handle != NO_HANDLE) {
                if (!all_objects.RS_getObject(handle)->RS_isHidden())
                    break;
                handle = NO_HANDLE;
            }
            index = all_objects.nodes[index].next;
        }
        iterator->index = index;
    }
    return handle;
}

// WObject's destructor: takes the object out of all lists and makes its place free.
WObject::~WObject()
{
    int node;
    for (int i = 0; i < type_count; i++) {
        node = RS_findNode(type_nodes[i]);
        if (node != NO_INDEX)
            all_objects.nodes[node].value = -1;
    }

    node = RS_findNode(priority_node);
    if (node != NO_INDEX) {
        ObjectList *list = &all_objects.priorities[priority];
        int neighbour = all_objects.nodes[node].previous;
        if (neighbour != NO_INDEX)
            all_objects.nodes[neighbour].next = all_objects.nodes[node].next;
        if (node == list->last)
            list->last = neighbour;
        neighbour = all_objects.nodes[node].next;
        if (neighbour != NO_INDEX)
            all_objects.nodes[neighbour].previous = all_objects.nodes[node].previous;
        if (node == list->first)
            list->first = neighbour;
        RS_nodeFree(node);
    }

    RS_nodeFree((u16)handle);
    u16 index = id & ((1 << OBJECT_ID_BITS) - 1);
    RS_objectPlaceFree(index);
    all_objects.objects[index] = 0;
}

// Removes the last object of the lowest priority that can be removed, to make room for another one.
// New objects are spared at first. Never returns if there is none.
void RS_objectRemoveLeastImportant()
{
    int spared = OBJECT_UPDATING | OBJECT_REMOVED | OBJECT_NEW;
    for (int i = 0; i < 2; i++) {
        for (int priority = 0; priority < 16; priority++) {
            ObjectList *list = &all_objects.priorities[priority];
            for (int node = list->last; node != NO_INDEX;
                 node = all_objects.nodes[node].previous) {
                if (all_objects.nodes[node].value == 0)
                    continue;
                WObject *object = (WObject *)all_objects.nodes[node].value;
                if (!(object->flags & spared) && !object->RS_isLocked()) {
                    object->flags |= OBJECT_REMOVE_LATER | OBJECT_REMOVED | OBJECT_LOCKED | OBJECT_UNK_10;
                    object->RS_delete();
                    return;
                }
            }
        }
        spared &= ~OBJECT_NEW;
    }
    while (true) {
    }
}

// Adds an object to the table, and to the lists of its priority and of the objects to update.
void RS_objectAdd(WObject *object, int priority)
{
    int index = all_objects.first_free_object;
    all_objects.first_free_object = all_objects.free_objects[all_objects.free_objects[index].previous].next
        = all_objects.free_objects[index].next;
    all_objects.free_objects[all_objects.free_objects[index].next].previous = all_objects.free_objects[index].previous;

    object->id = all_objects.object_generations[index] << OBJECT_ID_BITS | index;
    all_objects.objects[index] = object;
    object->flags = OBJECT_NEW;
    object->type_count = 0;
    object->types.RS_clear();

    object->handle = RS_takeNode();
    u16 own_node = object->handle;
    all_objects.nodes[own_node].next = all_objects.nodes[own_node].previous = NO_INDEX;
    all_objects.nodes[own_node].value = object->id;

    object->lock_count = object->hidden_count = 0;
    object->added_frame = frame_number;
    object->priority = priority;
    object->priority_node = RS_objectListAddFirst(&all_objects.priorities[object->priority], (int)object);
    RS_objectListAddLast(&all_objects.updates, object->handle);
    object->update_time = object->model_handle = 0;
}

// Gives an object another type.
void RS_objectAddType(WObject *object, int type)
{
    int bit = 1 << (type & 31);
    int word = type >> 5;
    if (object->type_count > 15)
        return;

    // The list of a type is in the order of the priorities.
    int node = (all_objects.types + type)->first;
    int handle = object->handle;
    while (node != NO_INDEX) {
        int listed = all_objects.nodes[node].value;
        ObjectTable &table = all_objects;
        u16 listed_node = table.RS_findListNode(listed);
        if (listed_node != NO_INDEX) {
            int index = table.RS_findObject(table.nodes[listed_node].value);
            if (index != -1) {
                WObject *other = table.objects[index];
                if (other && other->priority > object->priority)
                    break;
            }
        }
        node = all_objects.nodes[node].next;
    }
    int type_node = RS_objectListInsertBefore(all_objects.types + type, node, handle);

    // The object's own nodes are in the order of the types.
    int i = 0;
    int place = 0;
    for (; i < type; i++)
        place += (object->types.bits[i >> 5] >> (i & 31)) & 1;
    for (i = object->type_count - 1; i >= place; i--)
        object->type_nodes[i + 1] = object->type_nodes[i];
    object->types.bits[word] |= bit;
    object->type_nodes[place] = type_node;
    object->type_count++;
}

// Takes a type away from an object.
void RS_objectRemoveType(WObject *object, int type)
{
    int bit = 1 << (type & 31);
    int word = type >> 5;
    if (!(object->types.bits[word] & bit))
        return;

    // The object's own nodes are in the order of the types.
    int place = 0;
    for (int i = 0; i < type; i++)
        place += (object->types.bits[i >> 5] >> (i & 31)) & 1;
    u16 node = RS_findNode(object->type_nodes[place]);
    if (node != NO_INDEX)
        all_objects.nodes[node].value = -1;
    object->type_count--;
    for (; place < object->type_count; place++)
        object->type_nodes[place] = object->type_nodes[place + 1];
    object->types.bits[word] &= ~bit;
}

// The last node of a list, or NO_INDEX.
inline int RS_lastNode(ObjectList *list) { return list->last; }

extern "C" {

// Removes all objects, from the highest priority to the lowest. Gives 1 if none is left.
int RS_objectRemoveAll()
{
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++)
        RS_objectListPurge(&all_objects.types[i]);
    for (int i = 15; i >= 0; i--) {
        int node;
        while ((node = RS_lastNode(&all_objects.priorities[i])) != NO_INDEX) {
            WObject *object = (WObject *)all_objects.nodes[node].value;
            if (object) {
                object->flags |= OBJECT_REMOVE_LATER | OBJECT_REMOVED | OBJECT_UNK_10;
                object->RS_delete();
            }
        }
    }
    if (all_objects.free_object_count != object_limit)
        return 0;
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++)
        RS_objectListPurge(&all_objects.types[i]);
    return 1;
}

// Finds the objects of the listed types that are in a cone around a line that starts at a transform.
void RS_objectFindInCone(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    const ConeSearch *cone = static_cast<const ConeSearch *>(search);
    float length_squared = line->RS_dot(*line);
    float min_squared = cone->min_distance * cone->min_distance;

    for (int i = 0; list[i] != OBJECT_TYPE_COUNT; i++) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(list[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            WObject *object = RS_objectFromHandle(handle);
            if (object)
                RS_addIfInCone(*found, handle, object->transform.position, start->position, *line, *cone, length_squared,
                               min_squared);
        }
    }
}

// Finds which of the listed objects are in a cone around a line that starts at a transform.
void RS_objectFindListedInCone(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    const ConeSearch *cone = static_cast<const ConeSearch *>(search);
    float length_squared = line->RS_dot(*line);
    float min_squared = cone->min_distance * cone->min_distance;

    for (int i = 0; list[i] != NO_HANDLE; i++) {
        int handle = list[i];
        WObject *object = RS_objectFromHandle(handle);
        if (object)
            RS_addIfInCone(*found, handle, object->transform.position, start->position, *line, *cone, length_squared,
                           min_squared);
    }
}

// Finds the objects of the listed types that are in a tube around a line that starts at a transform.
void RS_objectFindInTube(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    const TubeSearch *tube = static_cast<const TubeSearch *>(search);
    float length_squared = line->RS_dot(*line);
    float min_squared = tube->min_distance * tube->min_distance;
    float radius_squared = tube->radius;
    radius_squared *= radius_squared;

    for (int i = 0; list[i] != OBJECT_TYPE_COUNT; i++) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(list[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            WObject *object = RS_objectFromHandle(handle);
            if (object)
                RS_addIfInTube(*found, handle, object->transform.position, start->position, *line, length_squared, min_squared,
                               radius_squared);
        }
    }
}

// Finds which of the listed objects are in a tube around a line that starts at a transform.
void RS_objectFindListedInTube(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    const TubeSearch *tube = static_cast<const TubeSearch *>(search);
    float length_squared = line->RS_dot(*line);
    float min_squared = tube->min_distance * tube->min_distance;
    float radius_squared = tube->radius;
    radius_squared *= radius_squared;

    for (int i = 0; list[i] != NO_HANDLE; i++) {
        int handle = list[i];
        WObject *object = RS_objectFromHandle(handle);
        if (object)
            RS_addIfInTube(*found, handle, object->transform.position, start->position, *line, length_squared, min_squared,
                           radius_squared);
    }
}

// Finds the objects of the listed types that are in a cone or tube around a line that starts at a transform. Returns how many handles it wrote.
int RS_objectFindInShape(int *handles, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    FoundObjects found;

    if ((search->flags & SEARCH_SHAPE_MASK) == SEARCH_CONE)
        RS_objectFindInCone(&found, start, line, search, list);
    else if ((search->flags & SEARCH_SHAPE_MASK) == SEARCH_TUBE)
        RS_objectFindInTube(&found, start, line, search, list);

    if ((search->flags & SEARCH_ORDER_MASK) == SEARCH_NEAREST_FIRST)
        found.RS_sortAll();

    int i;
    int count = found.RS_getCount();
    for (i = 0; i < max_count && i < count; i++)
        handles[i] = found.items[i].handle;
    return i;
}

// Finds which of the listed objects are in a cone or tube around a line that starts at a transform. Returns how many handles it wrote.
int RS_objectFindListedInShape(int *handles, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    FoundObjects found;

    if ((search->flags & SEARCH_SHAPE_MASK) == SEARCH_CONE)
        RS_objectFindListedInCone(&found, start, line, search, list);
    else if ((search->flags & SEARCH_SHAPE_MASK) == SEARCH_TUBE)
        RS_objectFindListedInTube(&found, start, line, search, list);

    if ((search->flags & SEARCH_ORDER_MASK) == SEARCH_NEAREST_FIRST)
        found.RS_sortAll();

    int i;
    int count = found.RS_getCount();
    for (i = 0; i < max_count && i < count; i++)
        handles[i] = found.items[i].handle;
    return i;
}

// Finds the objects of the listed types that are within a distance of a transform.
//
// Returns how many handles it wrote.
int RS_objectFindInRange(int *handles, int max_count, const Transform *start, float radius, const int *list)
{
    Vec3 offset;
    FoundObjects found;
    float radius_squared = radius * radius;

    int i;
    for (i = 0; list[i] != OBJECT_TYPE_COUNT; i++) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(list[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            WObject *object = RS_objectFromHandle(handle);
            if (object) {
                offset.RS_setDifference(start->position, object->transform.position);
                float distance_squared = offset.RS_dot(offset);
                if (distance_squared <= radius_squared)
                    found.RS_add(handle, distance_squared);
            }
        }
    }

    i = found.count;
    int written;
    for (written = 0; written < max_count && written < i; written++)
        handles[written] = found.items[written].handle;
    return written;
}

// Finds the objects of the listed types, nearest to a transform first.
//
// Returns how many handles it wrote.
int RS_objectFindNearestOfTypes(int *handles, int max_count, const Transform *start, const int *list)
{
    FoundObjects found;

    int i;
    for (i = 0; list[i] != OBJECT_TYPE_COUNT; i++) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(list[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            WObject *object = RS_objectFromHandle(handle);
            if (object)
                RS_addByDistance(found, handle, object->transform.position, start->position);
        }
    }

    found.RS_sortAll();

    i = found.RS_getCount();
    int written;
    for (written = 0; written < max_count && written < i; written++)
        handles[written] = found.items[written].handle;
    return written;
}

// Sorts the listed objects, nearest to a transform first.
//
// Returns how many handles it wrote.
int RS_objectFindNearestListed(int *handles, int max_count, const Transform *start, const int *list)
{
    FoundObjects found;

    for (int i = 0; list[i] != NO_HANDLE; i++) {
        int handle = list[i];
        WObject *object = RS_objectFromHandle(handle);
        if (object)
            RS_addByDistance(found, handle, object->transform.position, start->position);
    }

    found.RS_sortAll();

    int i;
    int count = found.RS_getCount();
    for (i = 0; i < max_count && i < count; i++)
        handles[i] = found.items[i].handle;
    return i;
}

// Frees the table of all objects, if it is empty.
int RS_objectTableFree()
{
    if (all_objects.free_object_count != object_limit)
        return 0;
    RS_memFree(all_objects.memory);
    object_node_limit = object_limit = 0;
    RS_objectSearchFree();
    return 1;
}

// Takes the removed objects out of the lists of all types.
void RS_objectPurgeTypeLists()
{
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++)
        RS_objectListPurge(&all_objects.types[i]);
}

// Draws all objects of a type.
void RS_objectDrawAllOfType(int type, int mode)
{
    ObjectIterator iterator;
    for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        WObject *object = RS_objectFromHandle(handle);
        if (object && !(object->flags & (OBJECT_REMOVE_LATER | OBJECT_REMOVED | OBJECT_NEW)))
            object->RS_draw(mode);
    }
}

}

// Finds the object of a handle, or 0 if it is gone.
WObject *RS_handleResolve(int handle)
{
    return RS_objectFromHandle(handle);
}

// Whether the object of a handle still exists.
int RS_objectExists(int handle)
{
    return RS_objectFromHandle(handle) ? 1 : 0;
}

// Finds the transform of the object of a handle, or 0 if the object is gone.
Transform *RS_objectGetTransform(int handle)
{
    WObject *object = RS_objectFromHandle(handle);
    if (object)
        return &object->transform;
    return 0;
}

// Hides objects from everything that goes through the objects of a type, or shows them again.
void RS_objectHideFromSearch(int hide, const int *handles, int count)
{
    if (!handles)
        return;
    for (int i = 0; i < count; i++, handles++) {
        WObject *object = RS_objectFromHandle(*handles);
        if (object)
            object->RS_hideFromTypes(hide);
    }
}

// Removes an object, or marks it for that if it is being updated or locked.
void RS_objectRemove(WObject *object)
{
    if (object)
        object->RS_remove();
}

// Removes the object of a handle, or marks it for that if it is being updated or locked.
void RS_objectRemoveByHandle(int handle)
{
    WObject *object = RS_objectFromHandle(handle);
    if (object)
        object->RS_remove();
}

// Removes another object if there is only one place left.
void *WObject::operator new(unsigned int size)
{
    if (all_objects.free_object_count == 1)
        RS_objectRemoveLeastImportant();
    void *object = RS_memAlloc(size, 0);
    all_objects.free_object_count--;
    return object;
}

void WObject::operator delete(void *object)
{
    RS_memFree(object);
    all_objects.free_object_count++;
}

// Whether an object has a type.
int RS_objectHasType(WObject *object, int type)
{
    if (object->types.bits[type >> 5] & (1 << (type & 31)))
        return 1;
    return 0;
}

// Makes a set of object types from a list.
void RS_objectTypesFromList(ObjectTypes *types, const int *list, int count)
{
    types->RS_clear();
    while (count-- > 0)
        types->RS_add(*list++);
}

WObject *RS_objectFromHandle(int handle)
{
    if (handle != NO_INDEX) {
        WObject *object = 0;
        u16 node = RS_findNode(handle);
        if (node != NO_INDEX) {
            u32 id = all_objects.nodes[node].value;
            int index = id & ((1 << OBJECT_ID_BITS) - 1);
            object = all_objects.objects[index];
            if (object && all_objects.object_generations[index] != id >> OBJECT_ID_BITS)
                object = 0;
        }
        return object;
    }
    return 0;
}

void WObject::RS_update()
{
}

void WObject::RS_updateEffects()
{
}

// An object of the world draws nothing unless its class has a function of its own for it.
void WObject::RS_draw(int)
{
}

int WObject::RS_changeNodeMatrix(NodeCallbackInfo *)
{
    return 0;
}

// Gives the sphere around the object's model, in the world. The one of a mini instance is moved with the object, but its radius stays as it is.
int WObject::RS_calcSphere(Sphere *result)
{
    if (!model_handle)
        return 0;
    if (RS_modelInstanceGetWorldSphere(&transform, model_handle, result))
        return 1;
    if (RS_modelInstanceIsMini(model_handle)) {
        const Sphere *sphere = RS_miniInstanceGetSphere(model_handle);
        Matrix34 matrix;

        Mtx43ToMtxScaled(&transform, matrix);
        PSMTXMultVec(&result->center, matrix, &sphere->center);
        result->radius = sphere->radius;
        return 1;
    }
    return 0;
}

// For an object that has a model.
static inline const Sphere *RS_getModelSphere(R3Object *object)
{
    if (RS_modelInstanceIsMini(object->model_handle)) {
        Sphere *sphere = RS_miniInstanceGetSphere(object->model_handle);
        Matrix34 matrix;

        Mtx43ToMtxScaled(&object->transform, matrix);
        PSMTXMultVec(&sphere->center, matrix, &sphere->center);
        return sphere;
    }
    return RS_modelInstanceGetWorldSphere(&object->transform, object->model_handle, 0);
}

// Gives the sphere around the object's model, in the world. It stays in the model until somebody asks for it again.
const Sphere *WObject::RS_getSphere()
{
    R3Object *object = static_cast<R3Object *>(this);

    if (!object->model_handle)
        return 0;
    return RS_getModelSphere(object);
}

// Gives the box around the object's model, in the world: a transform with its center and directions, and half its size in velocity.
int WObject::RS_calcBox(Transform *result)
{
    if (model_handle) {
        Matrix34 matrix;
        Matrix34 box;

        RS_modelInstanceGetTurnedBox(model_handle, box, &result->velocity);
        Mtx43ToMtxScaled(&transform, matrix);
        PSMTXConcat(matrix, matrix, box);
        result->velocity.RS_scale(transform.scale);
        RS_transformFromMtx(result, matrix);
        result->scale = 1.0f;
        result->speed = 0.0f;
        return 1;
    }
    return 0;
}

// Quicksort: puts the objects that a search found in order, nearest first.
void FoundObjects::RS_sort(int first, int last)
{
    if (first >= last)
        return;

    int middle = (first + last) >> 1;
    FoundObject swapped = items[first];
    items[first] = items[middle];
    items[middle] = swapped;

    int split = first;
    for (int i = first + 1; i <= last; i++) {
        if (items[i].distance < items[first].distance) {
            split++;
            FoundObject other = items[split];
            items[split] = items[i];
            items[i] = other;
        }
    }

    FoundObject pivot = items[first];
    items[first] = items[split];
    items[split] = pivot;

    RS_sort(first, split - 1);
    RS_sort(split + 1, last);
}

// Makes room for the results of a search.
void RS_objectSearchAlloc()
{
    found_objects = (FoundObject *)RS_memAlloc(object_limit * sizeof(FoundObject), 0);
    object_search_count = 0;
}

// Frees the room for the results of a search.
void RS_objectSearchFree()
{
    RS_memFree(found_objects);
    found_objects = 0;
}

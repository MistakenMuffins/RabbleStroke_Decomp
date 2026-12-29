#include "characters/character.h"
#include "graphics/view.h"
#include "level_data/area.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "level_data/object_create.h"
#include "level_data/point_lights.h"
#include "models/model.h"
#include "objects/object.h"
#include "scripts/script.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// Makes a pointer from its distance from base.
template <class T> inline T *RS_relocate(T *&pointer, const void *base)
{
    pointer = (T *)((int)base + (int)pointer);
    return pointer;
}

inline void RS_includeNumber(float &min, float &max, float number)
{
    if (number < min)
        min = number;
    else if (number > max)
        max = number;
}

// The multiple of 4 below and above a number.
inline float RS_roundDown(const float &number)
{
    if (number < 0.0f)
        return number - 4.0f - RS_remainder(number, 4.0f);
    else
        return number - RS_remainder(number, 4.0f);
}

inline float RS_roundUp(const float &number)
{
    if (number < 0.0f)
        return number - RS_remainder(number, 4.0f);
    else
        return number + 4.0f - RS_remainder(number, 4.0f);
}

// Sets up the level data after it was loaded: its pointers are distances at first. Then sets up what keeps track of its objects. debug is not used.
void RS_levelDataInit(LevelDataTable *table, void *splines, void *debug)
{
    Vec3 min;
    Vec3 max;
    unsigned int i;
    L3DmodelObject *model_object;

    level_data.table = table;
    level_data.more_count = 0;
    level_data.more_objects = 0;
    min.u.values[0] = min.u.values[1] = min.u.values[2] = 0.0f;
    max.u.values[0] = max.u.values[1] = max.u.values[2] = 0.0f;

    if (table->objects) {
        table->objects = (L3Dobject **)((int)table->objects + (int)table);
        for (i = 0; i < table->object_count; i++)
            table->objects[i] = (L3Dobject *)((int)table->objects[i] + (int)table);
    }

    if (table->model_object_count) {
        L3DmodelObject **list = RS_relocate(table->model_objects, table);
        for (i = 0; i < table->model_object_count; i++) {
            L3Dobject *place = RS_relocate(list[i], list);
            model_object = static_cast<L3DmodelObject *>(place);
            model_object->made = 0;
            if (model_object->name)
                RS_relocate(model_object->name, model_object);
            if (model_object->areas)
                RS_relocate(model_object->areas, model_object);
            if (!(model_object->common.flags & L3D_COMMON_UNK_2) && model_object->common.vrml)
                RS_relocate(model_object->common.vrml, model_object);
            RS_includeNumber(min.u.values[0], max.u.values[0], place->position.u.values[0]);
            RS_includeNumber(min.u.values[1], max.u.values[1], place->position.u.values[1]);
            RS_includeNumber(min.u.values[2], max.u.values[2], place->position.u.values[2]);
        }
    } else
        table->model_objects = 0;

    if (table->unk_44) {
        L3Dobject **list = RS_relocate(table->unk_48, table);
        for (i = 0; i < table->unk_44; i++) {
            L3Dobject *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
        }
    } else
        table->unk_48 = 0;

    if (table->projector_count) {
        L3Dprojector **list = RS_relocate(table->projectors, table);
        for (i = 0; i < table->projector_count; i++) {
            L3Dprojector *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
            if (l3d_obj->shine.name)
                RS_relocate(l3d_obj->shine.name, l3d_obj);
        }
    } else
        table->projectors = 0;

    if (table->unk_14) {
        L3Dobject **list = RS_relocate(table->unk_18, table);
        for (i = 0; i < table->unk_14; i++) {
            L3Dobject *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
            RS_includeNumber(min.u.values[0], max.u.values[0], l3d_obj->position.u.values[0]);
            RS_includeNumber(min.u.values[1], max.u.values[1], l3d_obj->position.u.values[1]);
            RS_includeNumber(min.u.values[2], max.u.values[2], l3d_obj->position.u.values[2]);
        }
    } else
        table->unk_18 = 0;

    if (table->line_count) {
        L3Dobject **list = RS_relocate(table->lines, table);
        for (i = 0; i < table->line_count; i++) {
            L3Dobject *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
            if (l3d_obj->line.distances)
                RS_relocate(l3d_obj->line.distances, l3d_obj);
            if (l3d_obj->line.event_count)
                RS_relocate(l3d_obj->events, l3d_obj);
            l3d_obj->line_object.unk_2c = 0xffff;
        }
    } else
        table->lines = 0;

    if (table->waypoint_count) {
        RS_relocate(table->waypoints, table);
        for (i = 0; i < table->waypoint_count; i++) {
            Waypoint *waypoint = &table->waypoints[i];
            RS_relocate(waypoint->links, table->waypoints);
        }
    } else
        table->waypoints = 0;

    if (table->waypoint_path_count) {
        RS_relocate(table->waypoint_paths, table);
        for (i = 0; i < table->waypoint_path_count; i++) {
            WaypointPath *path = &table->waypoint_paths[i];
            RS_relocate(path->waypoints, table->waypoint_paths);
        }
    } else
        table->waypoint_paths = 0;

    if (table->box_area_count) {
        L3Dobject **list = RS_relocate(table->box_areas, table);
        for (i = 0; i < table->box_area_count; i++) {
            L3Dobject *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
        }
    } else
        table->box_areas = 0;

    if (table->round_area_count) {
        L3Dobject **list = RS_relocate(table->round_areas, table);
        for (i = 0; i < table->round_area_count; i++) {
            L3Dobject *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
        }
    } else
        table->round_areas = 0;

    if (table->unk_5c) {
        L3D_24 **list = RS_relocate(table->unk_60, table);
        for (i = 0; i < table->unk_5c; i++) {
            L3D_24 *l3d_obj = RS_relocate(list[i], list);
            if (l3d_obj->name)
                RS_relocate(l3d_obj->name, l3d_obj);
            RS_relocate(l3d_obj->unk_1c, l3d_obj);
            RS_relocate(l3d_obj->unk_24, l3d_obj);
        }
    }

    if (table->unk_74)
        RS_relocate(table->unk_78, table);

    if (table->class_default_count) {
        table->class_defaults = (L3Dobject **)((int)table->class_defaults + (int)table);
        // Behind them are the places of those that are there.
        L3DmodelObject **list = (L3DmodelObject **)&table->class_defaults[table->class_default_count];
        int count = 0;
        for (i = 0; i < table->class_default_count; i++) {
            if (table->class_defaults[i]) {
                model_object = (L3DmodelObject *)((int)list[count] + (int)list);
                model_object->made = 0;
                list[count] = model_object;
                count++;
                table->class_defaults[i] = model_object;
                if (model_object->name)
                    RS_relocate(model_object->name, model_object);
                if (model_object->areas)
                    RS_relocate(model_object->areas, model_object);
                if (!(model_object->common.flags & L3D_COMMON_UNK_2) && model_object->common.vrml)
                    RS_relocate(model_object->common.vrml, model_object);
            }
        }
    }

    if (table->unk_84)
        RS_relocate(table->unk_84, table);

    if (table->saved_flag_count) {
        RS_relocate(table->saved_flags, table);
        for (i = 0; i < table->saved_flag_count; i++)
            RS_relocate(table->saved_flags[i], table->saved_flags);
    }

    if (table->saved_counter_count) {
        RS_relocate(table->saved_counters, table);
        for (i = 0; i < table->saved_counter_count; i++)
            RS_relocate(table->saved_counters[i], table->saved_counters);
    }

    if (table->saved_number_count) {
        RS_relocate(table->saved_numbers, table);
        for (i = 0; i < table->saved_number_count; i++)
            RS_relocate(table->saved_numbers[i], table->saved_numbers);
    }

    if (table->vegetation_models) {
        RS_relocate(table->vegetation_models, table);
        RS_relocate(table->vegetation_models->unk_c, table->vegetation_models);
        RS_relocate(table->vegetation_models->shares, table->vegetation_models);
        for (i = 0; i < table->vegetation_models->tree_count + table->vegetation_models->fern_count; i++)
            table->vegetation_models->names[i] = (const char *)((int)table->vegetation_models + (int)table->vegetation_models->names[i]);
    }

    if (table->unk_24) {
        RS_relocate(table->unk_28, table);
        for (i = 0; i < table->unk_24; i++) {
            RS_relocate(table->unk_28[i], table->unk_28);
            if (table->unk_28[i]->name)
                RS_relocate(table->unk_28[i]->name, table->unk_28[i]);
        }
    } else
        table->unk_28 = 0;

    min.u.values[0] = RS_roundDown(min.u.values[0]);
    min.u.values[2] = RS_roundDown(min.u.values[2]);
    max.u.values[0] = RS_roundUp(max.u.values[0]);
    max.u.values[2] = RS_roundUp(max.u.values[2]);

    level_data.width = (int)((max.u.values[0] - min.u.values[0]) * 0.25f);
    if (level_data.width < 1)
        level_data.width = 1;
    level_data.depth = (int)((max.u.values[2] - min.u.values[2]) * 0.25f);
    if (level_data.depth < 1)
        level_data.depth = 1;
    level_data.min_x = min.u.values[0];
    level_data.min_z = min.u.values[2];
    level_data.max_x = max.u.values[0];
    level_data.max_z = max.u.values[2];

    Vec3 search_min;
    Vec3 search_max;
    search_min.RS_setScaled(min, 2.0f);
    search_max.RS_setScaled(max, 2.0f);
    RS_collideSetLevelBounds(&search_min, &search_max);
    RS_linePlaceSetCurveData(splines);
    RS_loadedClassesClear(0);
    for (i = 0; i < table->object_count; i++)
        RS_l3dLoadClass(table->objects[i]);

    RS_waitingObjectsInit();
    RS_levelObjectsInit();
    RS_addedLevelDataInit();
    RS_destroyedCountsInit();
    RS_areasInit();
    RS_levelLightsInit();
}

// Whether the level data allows an object to be made now.
int RS_l3dCanCreate(L3Dobject *l3d_obj)
{
    int number;
    L3DpickupPart *pickup = l3d_obj->RS_getPickupPart();
    if (!pickup) {
        L3DhealthPart *health = l3d_obj->RS_getHealthPart();
        if (!health) {
            L3DconditionPart *part = l3d_obj->RS_getConditionPart();
            if (!part)
                return 1;
            if (part->is_held)
                return 0;
            number = RS_getHandleIndex(part->condition.flag);
            if (number >= 0 && !RS_isFlagSet(number))
                return 0;
            number = RS_getHandleIndex(part->condition.counter);
            if (number >= 0 && RS_getCounter(number) < part->condition.minimum)
                return 0;
            return 1;
        }
        if (health->is_held)
            return 0;
        number = RS_getHandleIndex(health->condition.flag);
        if (number >= 0 && !RS_isFlagSet(number))
            return 0;
        number = RS_getHandleIndex(health->condition.counter);
        if (number >= 0 && RS_getCounter(number) < health->condition.minimum)
            return 0;
        return 1;
    }
    if (pickup->is_held)
        return 0;
    number = RS_getHandleIndex(pickup->condition.flag);
    if (number >= 0 && !RS_isFlagSet(number))
        return 0;
    number = RS_getHandleIndex(pickup->condition.counter);
    if (number >= 0 && RS_getCounter(number) < pickup->condition.minimum)
        return 0;
    return 1;
}

// Makes the list of the objects that wait until they may be made: at first, these are all that have a model.
void RS_waitingObjectsInit()
{
    lbl_800A1D2E = 0;
    lbl_800A1D2C = 0;
    lbl_800A1D10 = 800.0f;
    lbl_800A1D14 = lbl_800A1D10 * lbl_800A1D10;
    lbl_800A1D18 = lbl_800A1D10 * 1.2f;
    lbl_800A1D1C = lbl_800A1D18 * lbl_800A1D18;

    // how large the level is
    float min_x = level_data.table->model_objects[0]->position.u.values[0];
    float min_z = level_data.table->model_objects[0]->position.u.values[2];
    float max_x = level_data.table->model_objects[0]->position.u.values[0];
    float max_z = level_data.table->model_objects[0]->position.u.values[2];
    unsigned int i;
    for (i = 1; i < level_data.table->model_object_count; i++) {
        L3DmodelObject *l3d_obj = level_data.table->model_objects[i];
        if (l3d_obj->position.u.values[0] < min_x)
            min_x = l3d_obj->position.u.values[0];
        else if (l3d_obj->position.u.values[0] > max_x)
            max_x = l3d_obj->position.u.values[0];
        if (l3d_obj->position.u.values[2] < min_z)
            min_z = l3d_obj->position.u.values[2];
        else if (l3d_obj->position.u.values[2] > max_z)
            max_z = l3d_obj->position.u.values[2];
    }

    u16 waiting = 1; // the size of the grid here, and an entry of the list below
    float zero = 0.0f;
    waiting_grid = (WaitingGrid *)RS_memAlloc(sizeof(WaitingGrid) + sizeof(u16), 0);
    waiting_grid->width = waiting;
    waiting_grid->depth = waiting;
    waiting_grid->unk_4 = zero;
    waiting_grid->unk_8 = zero;
    waiting_grid->unk_c = zero;
    waiting_grid->unk_10 = zero;
    waiting_grid->unk_14 = zero;
    RS_memSet(waiting_grid->first, 0xff, sizeof(u16));

    waiting_objects = (WaitingObject *)RS_memAlloc(level_data.table->model_object_count * sizeof(WaitingObject), 0);
    for (i = 0; i < level_data.table->model_object_count; i++) {
        waiting_objects[i].previous = i - 1;
        waiting_objects[i].next = i + 1;
        waiting_objects[i].l3d_obj = 0;
    }
    if (i) {
        waiting_objects[i - 1].next = WAITING_NONE;
        waiting_objects[0].previous = WAITING_NONE;
    }

    free_waiting_object = 0;
    first_waiting_object = WAITING_NONE;
    for (i = 0; i < level_data.table->model_object_count; i++) {
        if (level_data.table->model_objects[i]->common.flags & L3D_COMMON_NEVER_FAR)
            continue;

        waiting = free_waiting_object;
        free_waiting_object = waiting_objects[waiting].next;
        if (free_waiting_object != WAITING_NONE)
            waiting_objects[free_waiting_object].previous = WAITING_NONE;
        waiting_objects[waiting].next = first_waiting_object;
        if (first_waiting_object != WAITING_NONE)
            waiting_objects[first_waiting_object].previous = waiting;
        waiting_objects[waiting].previous = WAITING_NONE;
        first_waiting_object = waiting;
        L3DmodelObject *l3d_obj = level_data.table->model_objects[i];
        waiting_objects[waiting].l3d_obj = l3d_obj;
        l3d_obj->common.flags |= L3D_COMMON_IS_WAITING;
    }
}

// Once in each frame: makes the objects of the level that may be made now, and removes those that are too far away.
void RS_levelObjectsUpdate(int frame)
{
    RS_levelObjectsClearViews();
    for (unsigned int view = 0; view < RS_viewGetCount(); view++) {
        View *shown = RS_viewGet(view);
        if (shown)
            RS_levelObjectsAddView(&shown->camera->corners[0], RS_vec3Distance(&shown->camera->corners[0], &shown->camera->corners[1]));
    }

    u16 next;
    for (u16 waiting = first_waiting_object; waiting != WAITING_NONE; waiting = next) {
        next = waiting_objects[waiting].next;
        if (!RS_l3dCanCreate(waiting_objects[waiting].l3d_obj))
            continue;

        static_cast<L3DmodelObject *>(waiting_objects[waiting].l3d_obj)->common.flags &= ~L3D_COMMON_IS_WAITING;
        if (next != WAITING_NONE)
            waiting_objects[next].previous = waiting_objects[waiting].previous;
        if (waiting_objects[waiting].previous == WAITING_NONE)
            first_waiting_object = next;
        else
            waiting_objects[waiting_objects[waiting].previous].next = next;
        if (free_waiting_object != WAITING_NONE)
            waiting_objects[free_waiting_object].previous = waiting;
        waiting_objects[waiting].next = free_waiting_object;
        waiting_objects[waiting].previous = WAITING_NONE;
        free_waiting_object = waiting;

        float radius;
        if (RS_l3dGetObjectSize(waiting_objects[waiting].l3d_obj, &radius)) {
            int handle = RS_objectCreateFromRecord(waiting_objects[waiting].l3d_obj);
            if (handle != -1)
                RS_levelObjectsAddNear(waiting_objects[waiting].l3d_obj, handle, radius);
        } else {
            RS_objectCreateFromRecord(waiting_objects[waiting].l3d_obj);
        }
    }

    RS_levelObjectsRemoveFar(frame);
    RS_levelObjectsCreateNear(frame);
}

// Makes the lists of the objects that exist and of those that are too far away.
void RS_levelObjectsInit()
{
    int i;

    level_objects.made_nodes = (RecordObject *)RS_memAlloc(object_limit * sizeof(RecordObject), 0);
    for (i = 0; i < object_limit; i++) {
        level_objects.made_nodes[i].previous = &level_objects.made_nodes[i - 1];
        level_objects.made_nodes[i].next = &level_objects.made_nodes[i + 1];
        level_objects.made_nodes[i].handle = -1;
    }
    level_objects.free_made_node = level_objects.made_nodes;
    level_objects.free_made_node->previous = 0;
    level_objects.made_nodes[object_limit - 1].next = 0;

    for (i = 0; i < OBJECT_LIST_COUNT; i++) {
        level_objects.near_lists[i].next = 0;
        level_objects.near_lists[i].previous = 0;
        level_objects.near_lists[i].handle = -1;
        level_objects.near_lists[i].radius_squared = 0.0f;
        level_objects.near_counts[i] = 0;
        level_objects.far_lists[i].next = 0;
        level_objects.far_lists[i].previous = 0;
        level_objects.far_lists[i].l3d_obj = 0;
        level_objects.far_lists[i].radius_squared = 0.0f;
        level_objects.far_counts[i] = 0;
    }

    level_objects.near_nodes = (NearObject *)RS_memAlloc(object_limit * sizeof(NearObject), 0);
    for (i = 0; i < object_limit; i++) {
        level_objects.near_nodes[i].previous = &level_objects.near_nodes[i - 1];
        level_objects.near_nodes[i].next = &level_objects.near_nodes[i + 1];
        level_objects.near_nodes[i].handle = -1;
        level_objects.near_nodes[i].radius_squared = 0.0f;
    }
    level_objects.near_lists[OBJECT_LIST_FREE].next = level_objects.near_nodes;
    level_objects.near_nodes->previous = &level_objects.near_lists[OBJECT_LIST_FREE];
    level_objects.near_nodes[object_limit - 1].next = 0;
    level_objects.near_counts[OBJECT_LIST_FREE] = object_limit;

    level_objects.far_nodes = (FarObject *)RS_memAlloc(level_data.table->model_object_count * sizeof(FarObject), 0);
    for (i = 0; i < (int)level_data.table->model_object_count; i++) {
        level_objects.far_nodes[i].previous = &level_objects.far_nodes[i - 1];
        level_objects.far_nodes[i].next = &level_objects.far_nodes[i + 1];
        level_objects.far_nodes[i].l3d_obj = 0;
        level_objects.far_nodes[i].radius_squared = 0.0f;
    }
    level_objects.far_lists[OBJECT_LIST_FREE].next = level_objects.far_nodes;
    level_objects.far_nodes->previous = &level_objects.far_lists[OBJECT_LIST_FREE];
    level_objects.far_nodes[level_data.table->model_object_count - 1].next = 0;
    level_objects.far_counts[OBJECT_LIST_FREE] = level_data.table->model_object_count;

    level_objects.view_count = 0;
    level_objects.model_sphere_count = 0;
}

// Removes the objects of one of the four lists that are too far away from all players.
void RS_levelObjectsRemoveFar(int frame)
{
    int list = frame & 3;
    NearObject *next;

    for (NearObject *near_object = level_objects.near_lists[list].next; near_object; near_object = next) {
        next = near_object->next;
        R3Object *object = RS_handleToObject(near_object->handle);
        if (!object) {
            RS_listRemove(near_object);
            level_objects.near_counts[list]--;
            RS_listAdd(near_object, &level_objects.near_lists[OBJECT_LIST_FREE]);
            level_objects.near_counts[OBJECT_LIST_FREE]++;
            continue;
        }

        int is_far = 1;
        for (unsigned int i = 0; i < level_objects.view_count; i++) {
            float distance = RS_vec3DistanceSquared(&object->transform.position, &level_objects.views[i].center);
            distance -= level_objects.views[i].radius_squared;
            distance -= near_object->radius_squared + 50.0f * 50.0f;
            if (!(distance > 0.0f))
                is_far = 0;
        }
        if (is_far) {
            RS_listRemove(near_object);
            level_objects.near_counts[list]--;
            RS_listAdd(near_object, &level_objects.near_lists[OBJECT_LIST_FREE]);
            level_objects.near_counts[OBJECT_LIST_FREE]++;
            RS_objectRemove(object);
            RS_levelObjectsAddFar(near_object->l3d_obj);
        }
    }
}

// Makes the objects again that players have come near to.
void RS_levelObjectsCreateNear(int frame)
{
    FarObject *next;
    float size; // first a distance, then a radius

    for (FarObject *far_object = level_objects.far_lists[OBJECT_LIST_FAR].next; far_object; far_object = next) {
        unsigned int i;
        float nearest;
        next = far_object->next;

        for (i = 0, nearest = 1e37f; i < level_objects.view_count; i++) {
            size = RS_vec3DistanceSquared(&far_object->center, &level_objects.views[i].center);
            size -= level_objects.views[i].radius_squared;
            size -= far_object->radius_squared;
            if (size < nearest)
                nearest = size;
        }
        if (nearest > 0.0f || !RS_l3dCanCreate(far_object->l3d_obj))
            continue;

        RS_listRemove(far_object);
        level_objects.far_counts[OBJECT_LIST_FAR]--;
        RS_listAdd(far_object, &level_objects.far_lists[OBJECT_LIST_FREE]);
        level_objects.far_counts[OBJECT_LIST_FREE]++;

        int handle = RS_objectCreateFromRecord(far_object->l3d_obj);
        if (handle != -1 && RS_l3dGetObjectSize(far_object->l3d_obj, &size))
            RS_addNearObject(far_object->l3d_obj, handle, size);
    }
}

// Adds the level data of an object that is too far away to be made. Returns 0 if it is not to be made again, or has no size.
int RS_levelObjectsAddFar(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();
    float radius;

    if (!common)
        return 0;
    if (common->flags & (L3D_COMMON_NEVER_FAR | L3D_COMMON_NOT_MARKED | L3D_COMMON_IS_GONE))
        return 0;
    if (!RS_l3dGetObjectSize(l3d_obj, &radius))
        return 0;

    FarObject *far_object = level_objects.far_lists[OBJECT_LIST_FREE].next;
    RS_listRemove(far_object);
    level_objects.far_counts[OBJECT_LIST_FREE]--;
    RS_listAdd(far_object, &level_objects.far_lists[OBJECT_LIST_FAR]);
    level_objects.far_counts[OBJECT_LIST_FAR]++;
    far_object->l3d_obj = l3d_obj;
    far_object->center = l3d_obj->position;
    far_object->radius_squared = radius * radius;
    return 1;
}

// The sphere around a model. It is worked out once for each name; after that the model does not have to be loaded. Always returns 1.
int RS_modelGetSphereByName(const char *model_name, Vec3 *center, float *radius)
{
    for (unsigned int i = 0; i < level_objects.model_sphere_count; i++) {
        ModelSphere &known = level_objects.model_spheres[i];
        if (!RS_stringCompareNoCase(known.name, model_name)) {
            *center = known.sphere.center;
            *radius = known.sphere.radius;
            return 1;
        }
    }

    Sphere sphere;
    int model = RS_modelInstanceCreate(model_name, 0, 0, 0);
    RS_modelInstanceGetLocalSphere(model, &sphere);
    RS_modelInstanceRemove(model);

    if (level_objects.model_sphere_count < MODEL_SPHERE_MAX) {
        RS_gsysStrcpy(level_objects.model_spheres[level_objects.model_sphere_count].name, model_name);
        level_objects.model_spheres[level_objects.model_sphere_count].sphere.center = sphere.center;
        level_objects.model_spheres[level_objects.model_sphere_count].sphere.radius = sphere.radius;
        level_objects.model_sphere_count++;
    }
    *center = sphere.center;
    *radius = sphere.radius;
    return 1;
}

// Adds an object to the list of those that were made from its level data.
void RS_l3dAddObject(L3Dobject *l3d_obj, int handle)
{
    if (l3d_obj->number == 0xffff || l3d_obj->shape)
        return;

    if (!level_objects.free_made_node) {
        // All are in use: take away the objects that are gone.
        for (unsigned int i = 0; i < level_data.table->model_object_count; i++) {
            L3Dobject *other = level_data.table->model_objects[i];
            RecordObjectIterator iterator;
            for (int made = RS_recordObjectIterFirst(other, &iterator); made != -1; made = RS_recordObjectIterNext(&iterator)) {
                if (!RS_handleResolve(made))
                    RS_l3dRemoveObject(other, made);
            }
        }
    }

    RecordObject *node = level_objects.free_made_node;
    if ((level_objects.free_made_node = node->next) != 0)
        node->next->previous = 0;

    L3DmodelObject *model_object = static_cast<L3DmodelObject *>(l3d_obj);
    node->next = model_object->made;
    if (node->next)
        node->next->previous = node;
    node->previous = 0;
    model_object->made = node;
    node->handle = handle;
}

// Adds an object of a class to the level data.
L3Dobject *RS_l3dAddOfClass(int object_class, const char *model_name)
{
    const L3Dobject *other = level_data.table->class_defaults[object_class];
    unsigned int *room = &more_objects_room;

    if (level_data.more_count >= *room) {
        *room += 128;
        L3Dobject **more_objects = (L3Dobject **)RS_memAlloc(*room * sizeof(L3Dobject *), 0);
        if (level_data.more_count) {
            RS_memCopy(more_objects, level_data.more_objects, level_data.more_count * sizeof(L3Dobject *));
            RS_memFree(level_data.more_objects);
        }
        level_data.more_objects = more_objects;
    }
    return RS_addLevelData(other, model_name);
}

// Adds a copy of an object to the level data.
L3Dobject *RS_l3dAddCopy(L3Dobject *other, const char *model_name)
{
    unsigned int *room = &more_objects_room;

    if (level_data.more_count >= *room) {
        *room += 128;
        L3Dobject **more_objects = (L3Dobject **)RS_memAlloc(*room * sizeof(L3Dobject *), 0);
        if (level_data.more_count) {
            RS_memCopy(more_objects, level_data.more_objects, level_data.more_count * sizeof(L3Dobject *));
            RS_memFree(level_data.more_objects);
        }
        level_data.more_objects = more_objects;
    }
    return RS_addLevelData(other, model_name);
}

// Frees what belongs to the level data.
void RS_levelDataFree()
{
    RS_levelLightsFree();
    RS_areasFree();
    RS_destroyedCountsFree();
    RS_addedLevelDataFree();
    RS_loadedClassesUnload();
    RS_levelObjectsFree();
    RS_waitingObjectsFree();
}

// Hides an object of the level, or shows it again. (Only its flag; the scripts do the rest.)
void RS_l3dSetHidden(L3Dobject *l3d_obj, int is_hidden)
{
    L3DmodelObject *model_object = static_cast<L3DmodelObject *>(l3d_obj);

    if (is_hidden)
        model_object->common.flags |= L3D_COMMON_IS_HIDDEN;
    else
        model_object->common.flags &= ~L3D_COMMON_IS_HIDDEN;
}

// Frees the lists of the objects that wait.
void RS_waitingObjectsFree()
{
    RS_memFree(waiting_objects);
    RS_memFree(waiting_grid);
}

// The number of the first object of a class in the level data, or 0xffff. start: a handle, the search starts behind it; 0: at the first.
unsigned int RS_l3dFindByClass(int object_class, unsigned int start)
{
    unsigned int i;

    if (!start) {
        i = 0;
    } else {
        int number = start & 0xffff;
        if (number == 0 || number == 0xffff || (start >> 16 & 0xff) != 0)
            return 0xffff;
        i = number;
    }
    if (i >= level_data.table->object_count)
        return 0xffff;

    for (; i < level_data.table->object_count; i++) {
        if (level_data.table->objects[i]->object_class == object_class)
            return level_data.table->objects[i]->number;
    }
    return 0xffff;
}

// The name of the model that objects of a class have if their level data gives no other one.
const char *RS_l3dGetClassModelName(unsigned int object_class)
{
    if (object_class >= L3D_CLASS_COUNT)
        return 0;

    L3Dcommon *common = level_data.table->class_defaults[object_class]->RS_getCommon();
    if (!common)
        return 0;
    return common->vrml;
}

// Finds an object of the level data by its name.
L3Dobject *RS_l3dFindByName(const char *name)
{
    for (unsigned int i = 0; i < level_data.table->object_count; i++) {
        L3Dobject *l3d_obj = level_data.table->objects[i];
        if (l3d_obj->name && !RS_stringCompareNoCase(name, l3d_obj->name))
            return l3d_obj;
    }
    return 0;
}

// Frees the lists of objects.
void RS_levelObjectsFree()
{
    RS_memFree(level_objects.far_nodes);
    RS_memFree(level_objects.near_nodes);
    RS_memFree(level_objects.made_nodes);
}

// Forgets where the players are.
void RS_levelObjectsClearViews()
{
    level_objects.view_count = 0;
}

// Adds a sphere with what a player sees.
void RS_levelObjectsAddView(const Vec3 *center, float radius)
{
    if (level_objects.view_count >= VIEW_COUNT || radius <= 1.0f)
        return;

    level_objects.views[level_objects.view_count].center = *center;
    level_objects.views[level_objects.view_count].radius = radius;
    level_objects.views[level_objects.view_count].radius_squared = radius * radius;
    level_objects.view_count++;
}

// Adds an object that exists to the shortest of the four lists.
int RS_levelObjectsAddNear(L3Dobject *l3d_obj, int handle, float radius)
{
    return RS_addNearObject(l3d_obj, handle, radius);
}

// The sphere around the model of an entry of the level data. Returns 0 if it has no model.
int RS_l3dGetModelSphere(L3Dobject *l3d_obj, Vec3 *center, float *radius)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (!common || !common->vrml)
        return 0;
    return RS_modelGetSphereByName(common->vrml, center, radius);
}

// How far a model reaches from its origin.
float RS_modelGetReach(const char *model_name)
{
    Vec3 center;
    float radius;

    if (RS_modelGetSphereByName(model_name, &center, &radius))
        return RS_vec3Length(&center) + radius;
    return 100.0f;
}

// Takes an object out of the list of those that were made from its level data.
void RS_l3dRemoveObject(L3Dobject *l3d_obj, int handle)
{
    if (l3d_obj->number == 0xffff || l3d_obj->shape)
        return;

    L3DmodelObject *model_object = static_cast<L3DmodelObject *>(l3d_obj);
    for (RecordObject *node = model_object->made; node; node = node->next) {
        if (node->handle == handle) {
            if (!node->previous)
                model_object->made = node->next;
            else
                node->previous->next = node->next;
            if (node->next)
                node->next->previous = node->previous;

            node->next = level_objects.free_made_node;
            if (node->next)
                node->next->previous = node;
            node->previous = 0;
            level_objects.free_made_node = node;
            return;
        }
    }
}

// The first object that was made from this level data.
int RS_recordObjectIterFirst(L3Dobject *l3d_obj, RecordObjectIterator *iterator)
{
    L3DmodelObject *model_object = static_cast<L3DmodelObject *>(l3d_obj);

    if (!model_object->made)
        return -1;
    if (iterator)
        iterator->current = model_object->made->next;
    return model_object->made->handle;
}

// The next object that was made from the same level data.
int RS_recordObjectIterNext(RecordObjectIterator *iterator)
{
    RecordObject *node = iterator->current;

    if (!node || node->handle == -1)
        return -1;
    iterator->current = node->next;
    return node->handle;
}

// Forgets the values that stay from one level to the next.
void RS_savedValuesClear()
{
    RS_memSet(saved_values, 0, sizeof(saved_values));
}

// Sets the value of a flag that stays from one level to the next.
void RS_persistFlagSet(int number, int value)
{
    const char *name = level_data.table->saved_flags[number - 1];
    int i;
    int free;

    for (i = 0, free = -1; i < SAVED_VALUE_COUNT; i++) {
        if (free < 0 && saved_values[i].kind == SAVED_NONE)
            free = i;
        if (saved_values[i].kind == SAVED_FLAG && !RS_stringCompareNoCase(name, saved_values[i].name)) {
            saved_values[i].flag = value;
            return;
        }
    }
    if (free >= 0) {
        RS_gsysStrcpy(saved_values[free].name, name);
        saved_values[free].kind = SAVED_FLAG;
        saved_values[free].flag = value;
    }
}

// Looks for a flag that stays from one level to the next. Returns 0 if there is none yet.
int RS_persistFlagGet(int number, int *value)
{
    const char *name = level_data.table->saved_flags[number - 1];

    for (int i = 0; i < SAVED_VALUE_COUNT; i++) {
        if (saved_values[i].kind == SAVED_FLAG && !RS_stringCompareNoCase(name, saved_values[i].name)) {
            *value = saved_values[i].flag ? 1 : 0;
            return 1;
        }
    }
    return 0;
}

// Sets the value of a counter that stays from one level to the next.
void RS_persistCounterSet(int number, int value)
{
    const char *name = level_data.table->saved_counters[number - 1];
    int i;
    int free;

    for (i = 0, free = -1; i < SAVED_VALUE_COUNT; i++) {
        if (free < 0 && saved_values[i].kind == SAVED_NONE)
            free = i;
        if (saved_values[i].kind == SAVED_COUNTER && !RS_stringCompareNoCase(name, saved_values[i].name)) {
            saved_values[i].counter = value;
            return;
        }
    }
    if (free >= 0) {
        RS_gsysStrcpy(saved_values[free].name, name);
        saved_values[free].kind = SAVED_COUNTER;
        saved_values[free].counter = value;
    }
}

// Looks for a counter that stays from one level to the next. Returns 0 if there is none yet.
int RS_persistCounterGet(int number, int *value)
{
    const char *name = level_data.table->saved_counters[number - 1];

    for (int i = 0; i < SAVED_VALUE_COUNT; i++) {
        if (saved_values[i].kind == SAVED_COUNTER && !RS_stringCompareNoCase(name, saved_values[i].name)) {
            *value = saved_values[i].counter;
            return 1;
        }
    }
    return 0;
}

// Sets the value of a number that stays from one level to the next.
void RS_persistTimerSet(int number, float value)
{
    const char *name = level_data.table->saved_numbers[number - 1];
    int i;
    int free;

    for (i = 0, free = -1; i < SAVED_VALUE_COUNT; i++) {
        if (free < 0 && saved_values[i].kind == SAVED_NONE)
            free = i;
        if (saved_values[i].kind == SAVED_NUMBER && !RS_stringCompareNoCase(name, saved_values[i].name)) {
            saved_values[i].number = value;
            return;
        }
    }
    if (free >= 0) {
        RS_gsysStrcpy(saved_values[free].name, name);
        saved_values[free].kind = SAVED_NUMBER;
        saved_values[free].number = value;
    }
}

// Looks for a number that stays from one level to the next. Returns 0 if there is none yet.
int RS_persistTimerGet(int number, float *value)
{
    const char *name = level_data.table->saved_numbers[number - 1];

    for (int i = 0; i < SAVED_VALUE_COUNT; i++) {
        if (saved_values[i].kind == SAVED_NUMBER && !RS_stringCompareNoCase(name, saved_values[i].name)) {
            *value = saved_values[i].number;
            return 1;
        }
    }
    return 0;
}

// Starts without added level data.
void RS_addedLevelDataInit()
{
    level_data.more_count = 0;
    level_data.more_objects = 0;
    more_objects_room = 0;
}

// Frees the level data that was added.
void RS_addedLevelDataFree()
{
    unsigned int i;

    for (i = 0; i < level_data.more_count; i++) {
        if (level_data.more_objects[i])
            RS_memFree(level_data.more_objects[i]);
    }
    if (i)
        RS_memFree(level_data.more_objects);
    level_data.more_count = 0;
}

// Does nothing.
void RS_l3dOnObjectRemoved(L3Dobject *l3d_obj)
{
}

// Starts to count destroyed objects.
void RS_destroyedCountsInit()
{
    unsigned int i;

    for (i = 0; i < 5; i++) {
        for (unsigned int j = 0; j < L3D_CLASS_COUNT; j++)
            destroyed_counts.counts[i][j] = 0;
    }

    destroyed_counts.killers = (unsigned char *)RS_memAlloc(level_data.table->object_count, 0);
    for (i = 0; i < level_data.table->object_count; i++)
        destroyed_counts.killers[i] = KILLER_NONE;
}

// Frees the list of who has destroyed what.
void RS_destroyedCountsFree()
{
    RS_memFree(destroyed_counts.killers);
}

// How many objects of a class somebody has destroyed.
int RS_destroyedCountsGet(unsigned int object_class, int killer)
{
    if (object_class > L3D_CLASS_COUNT)
        return 0;

    switch (killer) {
    case 0:
        return destroyed_counts.counts[0][object_class];
    case 1:
        return destroyed_counts.counts[1][object_class];
    // BUG: RS_destroyedCountsAdd counts for 8 in the last row, not in this one.
    case 2:
    case 8:
        return destroyed_counts.counts[2][object_class];
    case 3:
        return destroyed_counts.counts[3][object_class];
    }
    return 0;
}

// Who has destroyed the object of this level data.
int RS_l3dGetKiller(L3Dobject *l3d_obj)
{
    if (!l3d_obj)
        return KILLER_NONE;
    if (l3d_obj->RS_isAdded())
        return KILLER_NONE;
    return destroyed_counts.killers[l3d_obj->number & 0x7fff];
}

// Counts that an object is destroyed.
void RS_destroyedCountsAdd(L3Dobject *l3d_obj, int killer)
{
    int row;

    switch (killer) {
    case 0:
        row = 0;
        break;
    case 1:
        row = 1;
        break;
    case 2:
        row = 2;
        break;
    case 3:
        row = 3;
        break;
    default:
        row = 4;
        break;
    }
    destroyed_counts.counts[row][l3d_obj->object_class]++;
    if (!l3d_obj->RS_isAdded())
        destroyed_counts.killers[l3d_obj->number & 0x7fff] = killer;
}

// Sets a transform to where the level data puts an object.
void RS_l3dGetTransform(Transform *transform, L3Dobject *l3d_obj)
{
    Matrix34 matrix;
    RS_mtxFromRotX(matrix, l3d_obj->rotation[0]);
    RS_mtxRotY(matrix, l3d_obj->rotation[1]);
    RS_mtxRotZ(matrix, l3d_obj->rotation[2]);
    RS_mtxTranslate(matrix, &l3d_obj->position);
    RS_transformFromMtx(transform, matrix);
    transform->velocity.RS_set(0.0f, 0.0f, 0.0f);
    transform->speed = 0.0f;
    transform->scale = 1.0f;
}

// Where the level data puts an object, as a matrix.
void RS_l3dGetMatrix(Matrix34 result, L3Dobject *l3d_obj)
{
    RS_mtxFromRotX(result, l3d_obj->rotation[0]);
    RS_mtxRotY(result, l3d_obj->rotation[1]);
    RS_mtxRotZ(result, l3d_obj->rotation[2]);
    RS_mtxTranslate(result, &l3d_obj->position);
}

// Changes the level data of an object so that it is put in this place.
void RS_recordPlaceAtObject(L3Dobject *l3d_obj, const Transform *transform)
{
    RS_l3dSetPlace(l3d_obj, transform);
}

// Changes the level data of an object so that it is put where this matrix is.
void RS_l3dSetMatrix(L3Dobject *l3d_obj, Matrix34 matrix)
{
    Transform transform;

    RS_transformFromMtx(&transform, matrix);
    RS_l3dSetPlace(l3d_obj, &transform);
}

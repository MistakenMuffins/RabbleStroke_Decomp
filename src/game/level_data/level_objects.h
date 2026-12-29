#ifndef LEVEL_OBJECTS_H
#define LEVEL_OBJECTS_H

// Keeps track of the objects of the level. Objects with a model only exist while a player is near enough: each frame a part of them is
// checked, and those that are too far away are removed. They are made again from the level data when somebody comes near.

#include "cutscene/cutscene.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "level_data/object_create.h"
#include "objects/object_table.h"
#include "math/vector.h"

// Takes a node out of its list.
template <class NODE> inline void RS_listRemove(NODE *node)
{
    if ((node->previous->next = node->next) != 0)
        node->next->previous = node->previous;
}

// Puts a node at the start of a list. Each list starts with a node that is only its head.
template <class NODE> inline void RS_listAdd(NODE *node, NODE *head)
{
    node->previous = head;
    if ((node->next = head->next) != 0)
        node->next->previous = node;
    head->next = node;
}

// An object that exists.
struct NearObject {
    NearObject *previous;
    NearObject *next;
    int handle;
    float radius_squared;
    L3Dobject *l3d_obj;
};

// The level data of an object that was too far away.
struct FarObject {
    FarObject *previous;
    FarObject *next;
    L3Dobject *l3d_obj;
    Vec3 center;
    float radius_squared;
};

// What a player can see is inside of this.
struct ViewSphere {
    Vec3 center;
    float radius;
    float radius_squared;
};

// The sphere around a model, for models that may not be loaded any more.
struct ModelSphere {
    char name[0x44];
    Sphere sphere;
};

enum { MODEL_SPHERE_MAX = 64 };

// The lists of near objects are used in turn: each frame the objects in one of them are checked. Of the lists of far objects, only the
// first one is used. The last list of both has the free nodes.
enum {
    OBJECT_LIST_FAR = 0,
    OBJECT_LIST_FREE = 4,
    OBJECT_LIST_COUNT = 5
};

struct LevelObjects {
    NearObject near_lists[OBJECT_LIST_COUNT];
    int near_counts[OBJECT_LIST_COUNT];
    FarObject far_lists[OBJECT_LIST_COUNT];
    int far_counts[OBJECT_LIST_COUNT];
    NearObject *near_nodes;
    FarObject *far_nodes;
    RecordObject *made_nodes;
    RecordObject *free_made_node;
    ViewSphere views[2];
    unsigned int view_count;
    ModelSphere model_spheres[MODEL_SPHERE_MAX];
    unsigned int model_sphere_count;
};

// An object that waits until the level data allows it to be made.
enum { WAITING_NONE = 0xffff };

struct WaitingObject {
    u16 previous;
    u16 next;
    L3Dobject *l3d_obj;
};

// Parts of the level's area, each with a list of waiting objects. There is only one part.
struct WaitingGrid {
    u16 width;
    u16 depth;
    float unk_4;
    float unk_8;
    float unk_c;
    float unk_10;
    float unk_14;
    u16 first[0]; // width * depth of them, WAITING_NONE: an empty list
};

// A value that stays from one level to the next. Levels look for it by its name.
enum {
    SAVED_NONE = 0,
    SAVED_FLAG = 1,
    SAVED_COUNTER = 2,
    SAVED_NUMBER = 3
};

enum { SAVED_VALUE_COUNT = 64 };

struct SavedValue {
    char name[64];
    unsigned char kind; // see SAVED_...
    union {
        unsigned char flag;
        int counter;
        float number;
    };
};

// Who has destroyed the objects of the level.
struct DestroyedCounts {
    u16 counts[5][L3D_CLASS_COUNT]; // by the four players, and by anybody else; by class
    unsigned char *killers; // for each object of the level; KILLER_NONE: it is still there
};

enum { KILLER_NONE = 10 };

extern LevelObjects level_objects;
extern SavedValue saved_values[SAVED_VALUE_COUNT];
extern DestroyedCounts destroyed_counts;
extern WaitingObject *waiting_objects;
extern float lbl_800A1D10; // 800, 960 and their squares
extern float lbl_800A1D14;
extern float lbl_800A1D18;
extern float lbl_800A1D1C;
extern u16 free_waiting_object; // the first one that is not in use any more
extern u16 first_waiting_object; // the first one in use
extern WaitingGrid *waiting_grid;
extern u16 lbl_800A1D2C;
extern u16 lbl_800A1D2E;
extern unsigned int more_objects_room; // how many L3Dobjects there is room for in LevelData::more_objects

extern "C" {

void RS_waitingObjectsFree(); // frees the waiting objects
void RS_levelObjectsFree(); // frees the lists of objects
void RS_addedLevelDataFree(); // frees the level data that was added
void RS_destroyedCountsFree(); // frees DestroyedCounts::killers
void RS_addedLevelDataInit(); // starts without added level data
void RS_destroyedCountsInit(); // starts with nothing destroyed
void RS_levelObjectsClearViews(); // forgets where the players are
void RS_levelObjectsAddView(const Vec3 *center, float radius); // adds what a player sees; nothing if the radius is not above 1
int RS_levelObjectsAddNear(L3Dobject *l3d_obj, int handle, float radius); // adds an object that exists; returns 1
void RS_collideSetLevelBounds(const Vec3 *min, const Vec3 *max); // tells the search for objects how large the level is
void RS_linePlaceSetCurveData(void *unk_r3); // sets line_curve_data
void RS_areasInit(); // sets up the areas of the level
void RS_waitingObjectsInit(); // makes the list of the waiting objects
void RS_levelObjectsInit(); // makes the lists of objects
void RS_levelObjectsRemoveFar(int frame); // removes the objects of one list that are too far away from the players
void RS_levelObjectsCreateNear(int frame); // makes those that players have come near to
int RS_levelObjectsAddFar(L3Dobject *l3d_obj); // adds one that is too far away; returns 0 if it is not to be made again, or has no size
float RS_modelGetReach(const char *model_name); // how far a model reaches from its origin; 100 if it has no size

int RS_destroyedCountsGet(unsigned int object_class, int killer); // how many objects of a class were destroyed; killer as in RS_destroyedCountsAdd
int RS_l3dGetKiller(L3Dobject *l3d_obj); // who has destroyed it, as in RS_destroyedCountsAdd; KILLER_NONE: nobody
void RS_l3dGetMatrix(Matrix34 result, L3Dobject *l3d_obj); // where the level data puts it
void RS_l3dSetMatrix(L3Dobject *l3d_obj, Matrix34 matrix); // RS_recordPlaceAtObject with a matrix

}

// Puts an entry of the level data at a place, with its angles in degrees. The same as RS_recordPlaceAtObject.
inline void RS_l3dSetPlace(L3Dobject *l3d_obj, const Transform *transform)
{
    RS_transformToAngles(transform, &l3d_obj->angles);
    l3d_obj->angles.RS_scale(57.29578f); // from radians to degrees
    l3d_obj->position = transform->position;
}

// Adds an object to the level data with the same data as another one. There has to be room for it in more_objects. Its model's name goes
// behind its data.
inline L3Dobject *RS_addLevelData(const L3Dobject *other, const char *model_name)
{
    L3Dobject *l3d_obj = (L3Dobject *)RS_memAlloc(other->data_size + 128, 0);
    RS_memCopy(l3d_obj, other, other->data_size);
    level_data.more_objects[level_data.more_count] = l3d_obj;
    l3d_obj->number = level_data.more_count | 0x8000;

    if (model_name) {
        L3Dcommon *common = l3d_obj->RS_getCommon();
        if (common) {
            char *name = (char *)&l3d_obj->bytes[l3d_obj->data_size];
            common->vrml = name;
            RS_gsysStrcpy(name, model_name);
        }
    }
    level_data.more_count++;
    return l3d_obj;
}

inline int RS_addNearObject(L3Dobject *l3d_obj, int handle, float radius)
{
    NearObject *near_object = level_objects.near_lists[OBJECT_LIST_FREE].next;
    RS_listRemove(near_object);
    level_objects.near_counts[OBJECT_LIST_FREE]--;

    int i;
    int list;
    for (i = 1, list = 0; i < OBJECT_LIST_FREE; i++) {
        if (level_objects.near_counts[i] < level_objects.near_counts[list])
            list = i;
    }
    RS_listAdd(near_object, &level_objects.near_lists[list]);
    level_objects.near_counts[list]++;
    near_object->handle = handle;
    near_object->radius_squared = radius * radius;
    near_object->l3d_obj = l3d_obj;
    return 1;
}

#endif

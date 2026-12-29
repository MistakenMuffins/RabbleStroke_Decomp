#include "cutscene/cutscene.h"
#include "cutscene/cutscene_actor.h"
#include "cutscene/cutscene_create.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "stdlib.h"

// Returns it, or 0.
static inline R3Object *RS_createObject(const CSObjectInfo *object_info, float *start, float *end)
{
    R3Object *result = 0;
    OBJcsGeneric *object = RS_gsysStrncmp(object_info->model_name, "mov",
                                          3) == 0 ? OBJcutsceneMovie::RS_create(GRP_ROCKETS) : RS_csObjectCreate(GRP_ROCKETS);

    if (object) {
        object->RS_init(object_info, start, end);
        result = object;
    }
    return result;
}

// Makes the object that plays an actor of a cutscene: a movie if the name of its model says so, else one like any other.
//
// start and end: get the length of its animation. texts: those of the cutscene's file.
void RS_csActorCreateObject(CSRTObjReference *actor, const CSActorInfo *info, const char *texts,
                            const CSObjectInfo *object_info, float *start, float *end)
{
    actor->RS_setObject(RS_createObject(object_info, start, end), info, texts);
}

// Moves an actor of a cutscene to where the cutscene's animation has it now, and gives the parts of its model their values.
void RS_csActorUpdate(CSRTObjReference *actor, AnimState *scene_model, int model, float)
{
    if (actor->handle != -1) {
        WObject *object = RS_handleToObject(actor->handle);

        if (object) {
            Matrix34 *matrix = RS_modelInstanceGetNodeMatrix(model, actor->node == -1 ? actor->info->node : actor->node, 0);
            Transform &transform = object->RS_changeTransform();
            Vec3 old_position = transform.position; // never read

            RS_transformFromMtx(&transform, *matrix);
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            object->RS_applyTransform();
            if (actor->parts) {
                AnimState *object_model = RS_modelInstanceGetAnimation(object->model_handle);

                if (object_model) {
                    for (unsigned int i = 0; i < actor->info->part_count; i++) {
                        if (actor->parts[i] != -1) {
                            float value = RS_animGetTrackValue(scene_model, 0, actor->info->parts[i].value_offset);

                            RS_animSetTrackValue(object_model, 0, actor->parts[i], value);
                        }
                    }
                }
            }
        } else {
            actor->RS_forgetObject();
        }
    }
}

// Constructor of an actor of a cutscene: it has no object yet.
CSRTObjReference::CSRTObjReference()
{
    parts = 0;
    handle = -1;
    info = 0;
    node = -1;
}

// Makes the object that plays an actor of a cutscene and stands for an object of the level.
//
// texts: those of the cutscene's file. l3d_object: what the level's object was made from.
void RS_csActorCreateFromLevelObject(CSRTObjReference *actor, const CSActorInfo *info, const char *texts, L3Dobject *l3d_object)
{
    OBJcsGeneric *object = RS_csObjectCreate(GRP_ROCKETS);

    RS_csObjectUseLevelObject(object, l3d_object);
    actor->RS_setObject(object, info, texts);
}

// Destructor of an actor of a cutscene: its object goes too.
CSRTObjReference::~CSRTObjReference()
{
    RS_deactivate();
}

// An actor has no object any more.
void RS_csActorForgetObject(CSRTObjReference *actor)
{
    actor->RS_forgetObject();
}

// Removes the object of an actor of a cutscene.
void CSRTObjReference::RS_deactivate()
{
    if (handle != -1) {
        RS_objectRemoveByHandle(handle);
        if (parts) {
            delete[] parts;
            parts = 0;
        }
        handle = -1;
    }
}

// Stops the sounds of an actor's object for a while, or lets them go on.
void RS_csActorSetQuiet(CSRTObjReference *actor, int is_quiet)
{
    if (actor->handle != -1) {
        OBJcsGeneric *object = dynamic_cast<OBJcsGeneric *>(RS_handleToObject(actor->handle));

        if (object)
            RS_csObjectSetQuiet(object, is_quiet);
    }
}

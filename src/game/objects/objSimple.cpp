// The classes OBJsimple, OBJsimpleAI, OBJsimpleIndestructibleGeneric, OBJwaterShieldObjectAI and OBJsimpleDestructibleGeneric.

class type_info;
#pragma implementation "OBJsimple"
#pragma implementation "OBJsimpleAI"
#pragma implementation "OBJsimpleIndestructibleGeneric"
#pragma implementation "OBJwaterShieldObjectAI"
#pragma implementation "OBJsimpleDestructibleGeneric"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/point_lights.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"
#include "player/player.h"
#include "portals/lightmaps.h"

// Sets up what all simple objects share, from the level data.
void RS_simpleObjectInit(OBJsimple *object, L3Dobject *l3d_obj)
{
    object->l3d_obj = l3d_obj;
    RS_l3dGetTransform(&object->RS_changeTransform(), l3d_obj);
    object->RS_applyTransform();

    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common) {
        RS_objectAddType(object, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml)
            RS_objectSetModelByName(object, common->vrml, 0, 0);
    }

    L3DaiModePart *ai_mode = l3d_obj->RS_getAiModePart();
    if (ai_mode) {
        switch (ai_mode->mode) {
        case 1: RS_objectSetAiMode(object, 1); break;
        case 2: RS_objectSetAiMode(object, 2); break;
        case 3: RS_objectSetAiMode(object, 3); break;
        case 4: RS_objectSetAiMode(object, 4); break;
        case 5: RS_objectSetAiMode(object, 8); break;
        case 6: RS_objectSetAiMode(object, 9); break;
        case 7: RS_objectSetAiMode(object, 10); break;
        case 8: RS_objectSetAiMode(object, 11); break;
        case 9: RS_objectSetAiMode(object, 12); break;
        }
    }

    object->ion_part = l3d_obj->RS_getIonPart();
    if (object->ion_part) {
        int ion_resistance = object->ion_part->ion_health;
        object->max_health = 32767;
        object->max_ion_health = ion_resistance;
        object->health = 32767;
        object->ion_health = ion_resistance;
    }
    object->ion_sparks_handle = -1;
    RS_objectAddType(object, GRP_DESTRUCTIBLE);
    RS_objectAddType(object, GRP_HARMLESS);
    RS_objectAddType(object, GRP_AI_AVOID);
    object->tree_item = RS_collideAddObject(object);
    RS_objectFindRooms(object);
}

// Updates a simple object that an ion weapon has switched off: it works again when the time is over, and has sparks until then.
void OBJsimple::RS_update()
{
    if (object_flags & OBJECT_ION_DISABLED) {
        ion_time_left -= frame_seconds;
        if (ion_time_left <= 0.0f) {
            RS_objectSetHealth(this, max_ion_health, 1);
            object_flags &= ~OBJECT_ION_DISABLED;

            ion_part = l3d_obj->RS_getIonPart();
            if (ion_part && ion_part->end_script) {
                flags |= OBJECT_LOCKED;
                RS_scriptRun(l3d_obj->RS_getAddress(ion_part->end_script), 1, l3d_obj, l3d_obj);
                flags &= ~OBJECT_LOCKED;
            }
            RS_ionEnded();
            RS_eventTurnOffAtObject(*this, "ion_disabled");
        } else if (!RS_handleToObject(ion_sparks_handle)) {
            ion_sparks_handle = RS_ionSparksAdd(handle, 0, 1);
            RS_eventTurnOnAtObject(*this, "ion_disabled");
        }
    }
}

// A simple object is hit. Once ion weapons have taken all that it stands of them, it is switched off for a while.
int OBJsimple::RS_takeIonHit(Message *message)
{
    ion_part = l3d_obj->RS_getIonPart();
    if (ion_part && message->type == MESSAGE_ION_HIT && !(object_flags & OBJECT_ION_DISABLED)
        && !RS_objectChangeHealth(this, -message->damage, 1)) {
        ion_time_left = ion_part->seconds;
        if (ion_time_left <= 0.0f)
            ion_time_left = 1e37f;
        object_flags |= OBJECT_ION_DISABLED;

        if (ion_part->hit_script) {
            flags |= OBJECT_LOCKED;
            RS_scriptRunByHandle(l3d_obj->RS_getAddress(ion_part->hit_script), 1, l3d_obj, message->sender_handle);
            flags &= ~OBJECT_LOCKED;
        }
        if (!RS_ionDisabled(message)) {
            ion_sparks_handle = RS_ionSparksAdd(handle, 0, 1);
            RS_eventTurnOnAtObject(*this, "ion_disabled");
        }
    }
    return 1;
}

// Gives a simple object the model of the destroyed object. Without a name that is its own model's name with "destroyed" behind it, or
// in half of the cases with "dest02" if there is such a model. Returns whether the model exists.
int RS_simpleObjectSetDestroyedModel(OBJsimple *object, const char *model)
{
    char name[80];
    if (object->l3d_obj) {
        L3Dcommon *common = object->l3d_obj->RS_getCommon();
        if (common && !model) {
            if (RS_randIntMax(100) > 50) {
                RS_gsysStrcpy(name, common->vrml);
                RS_gsysStrcat(name, "dest02");
                if (RS_modelIsLoaded(name))
                    model = name;
            }
            if (!model) {
                RS_gsysStrcpy(name, common->vrml);
                RS_gsysStrcat(name, "destroyed");
                model = name;
            }
        }
    }

    if (!model)
        return 0;
    if (!RS_modelIsLoaded(model))
        return 0;
        RS_objectSetModelByName(object, model, 0, 0);
        RS_modelInstanceUpdatePose(object->model_handle);
        object->object_flags |= OBJECT_HAS_DESTROYED_MODEL;
    return 1;
}

// Constructor of the base class of the simple objects.
OBJsimple::OBJsimple(int type) : R3Object(type)
{
    object_flags |= OBJECT_IS_SIMPLE;
    l3d_obj = 0;
    ion_part = 0;
    ion_time_left = 0.0f;
    ion_sparks_handle = -1;
}

// Removes what a simple object has: its place in the list of the level data that it was made from, and its model.
void OBJsimple::RS_free()
{
    if (l3d_obj)
        RS_l3dRemoveObject(l3d_obj, handle);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Deletes a simple object, with its model and its place in the list of the level data that it was made from.
void OBJsimple::RS_delete()
{
    if (l3d_obj)
        RS_l3dRemoveObject(l3d_obj, handle);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// A simple object without an AI gets a message: only the effects of a hit are shown.
int OBJsimple::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    return -1;
}

// A simple object is destroyed: it gets the model of the destroyed object. Returns whether there is one.
int OBJsimple::RS_destroy(Message *message)
{
    RS_destroyed(message);
    if (!RS_simpleObjectSetDestroyedModel(this, 0))
        return 0;
    return 1;
}

// Takes the shadow of a simple object out of the lightmaps once it is destroyed.
void RS_simpleObjectRemoveShadow(OBJsimple *object)
{
    if (current_portals) {
        L3DfloorShadowPart *part = object->l3d_obj->RS_getFloorShadowPart();
        if (part && current_portals->data->lightmaps)
            RS_lightmapsRemoveShadow(current_portals->data->lightmaps, object->l3d_obj, part);
    }
}

// A simple object explodes, and its shadow is taken out of the lightmaps.
int OBJsimple::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_objsimpleXplo");
    if (current_portals) {
        L3DfloorShadowPart *part = l3d_obj->RS_getFloorShadowPart();
        if (part && current_portals->data->lightmaps)
            RS_lightmapsRemoveShadow(current_portals->data->lightmaps, l3d_obj, part);
    }
    return 1;
}

// Sets up a simple object that has an AI.
void OBJsimpleAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    ion_part = 0;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
}

// Updates a simple object with an AI for one frame: only its AI has something to do.
void OBJsimpleAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

// Something has hit a simple object: its AI works out what that does. Returns the object's health.
int OBJsimpleAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

// The simple object that it belongs to is destroyed. Returns whether its model shows that and it stays.
int OBJsimpleAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

OBJsimpleIndestructibleGeneric *OBJsimpleIndestructibleGeneric::RS_create(int type)
{
    return new OBJsimpleIndestructibleGeneric(type);
}

// Sets up an object that cannot be destroyed, and gives it the type GRP_WALKABLE.
void OBJsimpleIndestructibleGeneric::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    if (!RS_objectHasType(this, GRP_WALKABLE))
        RS_objectAddType(this, GRP_WALKABLE);
}

void OBJsimpleIndestructibleGeneric::RS_delete()
{
    if (l3d_obj)
        RS_l3dRemoveObject(l3d_obj, handle);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

OBJwaterShieldObjectAI *OBJwaterShieldObjectAI::RS_create(int type)
{
    return new OBJwaterShieldObjectAI(type);
}

// Sets up a water shield, with the shape that it is drawn with.
void OBJwaterShieldObjectAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    ion_part = 0;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
    shape = RS_postInstanceCreate(4, 5, 7, 0, 0, 0, 0);
}

// Draws a water shield: dark, with a blue that comes and goes.
void OBJwaterShieldObjectAI::RS_draw(int mode)
{
    if (mode == 1) {
        Color color;

        color.r = color.g = 10;
        color.b = (unsigned char)(sinf(shading_state->time * 2.0f) * 5.0f + 25.0f);
        RS_postInstanceAdd(shape, 240, &color, matrix, model_handle);
    }
}

// Deletes a water shield, with its shape, its model and its place in the list of the level data that it was made from.
void OBJwaterShieldObjectAI::RS_delete()
{
    RS_postInstanceFree(shape);
    if (OBJsimple::l3d_obj)
        RS_l3dRemoveObject(OBJsimple::l3d_obj, handle);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

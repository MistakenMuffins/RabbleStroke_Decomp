// The class R3Object.

class type_info;
#pragma implementation "R3Object"

#include "audio/atmosphere.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "level_data/object_create.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/aim_nodes.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "portals/portals.h"

enum { MAX_AIM_NODE = 127 };

extern int single_aim_nodes[MAX_AIM_NODE + 1]; // the first one is -1 until the list is filled in

// Which of its points is nearest to a line, or to its start if line is 0. Returns the number of the point, which is 0 if the object has no
// aim_nodes.
int R3Object::RS_chooseAimPoint(const Vec3 *start, const Vec3 *line)
{
    if (!aim_node_count)
        return 0;

    float nearest_distance = 1e37f;
    unsigned int nearest = 0;
    Vec3 position;
    Matrix34 matrix;
    Matrix34 node_matrix;
    if (line) {
        if (!(object_flags & OBJECT_NAMED_AIM_NODES)) {
            for (unsigned int i = 0; i < aim_node_count; i++) {
                RS_modelGetNodePosition(&position, model_handle, &transform, aim_nodes[i]);
                float distance = RS_vec3DistanceToLine(&position, start, line);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = i;
                }
            }
        } else {
            Mtx43ToMtxScaled(&transform, matrix);
            for (unsigned int i = 0; i < aim_node_count; i++) {
                RS_modelGetNodeMatrix(node_matrix, model_handle, matrix, aim_nodes[i]);
                RS_mtxGetPosition(&position, node_matrix);
                float distance = RS_vec3DistanceToLine(&position, start, line);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = i;
                }
            }
        }
    } else {
        if (!(object_flags & OBJECT_NAMED_AIM_NODES)) {
            for (unsigned int i = 0; i < aim_node_count; i++) {
                RS_modelGetNodePosition(&position, model_handle, &transform, aim_nodes[i]);
                position.RS_setDifference(position, *start);
                float distance = RS_vec3Length(&position);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = i;
                }
            }
        } else {
            Mtx43ToMtxScaled(&transform, matrix);
            for (unsigned int i = 0; i < aim_node_count; i++) {
                RS_modelGetNodeMatrix(node_matrix, model_handle, matrix, aim_nodes[i]);
                RS_mtxGetPosition(&position, node_matrix);
                position.RS_setDifference(position, *start);
                float distance = RS_vec3Length(&position);
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = i;
                }
            }
        }
    }
    return nearest + 1;
}

// Finds the nodes of an object's model that others aim at: those whose names begin with "tar". The table aim_node_table keeps them for the next object
// with the same model. Returns whether there are any.
int RS_objectFindAimNodes(R3Object *object, int is_new)
{
    ModelNodeSearch search;

    if (object->aim_node_count && !is_new)
        return 0;
    object->object_flags |= OBJECT_NAMED_AIM_NODES;
    if (!object->model_handle) {
        object->aim_node_count = 0;
        return 0;
    }

    const char *name = RS_modelInstanceGetName(object->model_handle);
    unsigned int model;
    for (model = 0; model < aim_node_table.model_count; model++) {
        if (aim_node_table.model_names[model] == name) {
            object->aim_node_count = aim_node_table.node_counts[model];
            object->aim_nodes = object->aim_node_count ? &aim_node_table.nodes[aim_node_table.first_nodes[model]] : 0;
            return 1;
        }
    }
    if (model >= MAX_AIM_MODELS) {
        object->aim_node_count = 0;
        return 0;
    }

    aim_node_table.model_names[model] = name;
    aim_node_table.first_nodes[model] = aim_node_table.node_count;
    int count = 0;
    int found = RS_modelNodeSearchStart(&search, object->model_handle, 0);
    while (found) {
        if (search.name[0] == 't' && search.name[1] == 'a' && search.name[2] == 'r') {
            aim_node_table.nodes[aim_node_table.node_count++] = search.index;
            count++;
        }
        found = RS_modelNodeSearchNext(&search);
    }
    aim_node_table.node_counts[model] = count;
    aim_node_table.model_count++;
    object->aim_node_count = aim_node_table.node_counts[model];
    object->aim_nodes = object->aim_node_count ? &aim_node_table.nodes[aim_node_table.first_nodes[model]] : 0;
    return count ? 1 : 0;
}

// Finds the rooms that an object is in. If one of them has a mirror, the object gets the type GRP_FX_MIRROR_GEOMETRY, else it loses that; only objects
// of some types get it.
void RS_objectFindRooms(R3Object *object)
{
    Portals *portals = current_portals;
    if (portals) {
        Sphere sphere;
        if (object->RS_calcSphere(&sphere))
            RS_portalLocationFindRooms(current_portals, &object->rooms, &sphere.center, sphere.radius);
        else
            object->rooms.count = 0;
        if (portals->data->has_mirrors
            && (RS_objectHasType(object, GRP_DRAW_IN_TGT_COMP) || RS_objectHasType(object, GRP_DRAW_NOT_IN_TGT_COMP)
                || RS_objectHasType(object, GRP_PLAYER))) {
            unsigned int i;
            for (i = 0; i < object->rooms.count; i++) {
                if (portals->models[portals->rooms[object->rooms.rooms[i]].model].flags & PROP_IS_MIRROR)
                    break;
            }
            if (i == object->rooms.count) {
                if (RS_objectHasType(object, GRP_FX_MIRROR_GEOMETRY))
                    RS_objectRemoveType(object, GRP_FX_MIRROR_GEOMETRY);
            } else {
                if (!RS_objectHasType(object, GRP_FX_MIRROR_GEOMETRY))
                    RS_objectAddType(object, GRP_FX_MIRROR_GEOMETRY);
            }
        }
    }
}

// Whether nothing is drawn upside down in a room with this model.
inline int RS_hasNoMirror(const PropModel &model)
{
    return !(model.flags & PROP_IS_MIRROR);
}

// Draws an object with a model in one of the modes of WObject::RS_draw. This is what most objects do; those with DRAW_SINKS are moved up or
// down for as long as it takes. Nothing is drawn up to mode 6 if this view sees none of the rooms that the object is in.
void RS_objectDrawModel(R3Object &object, int mode, int model)
{
    float height = 0.0f;

    if (mode <= 6 && RS_objectIsInHiddenRooms(&object))
        return;

    if ((object.draw_flags & DRAW_SINKS) && mode != 0) {
        height = RS_landscapeGetSink(current_view_number, object.matrix[0][3], object.matrix[2][3]);
        if (height != 0.0f) {
            object.matrix[1][3] += height;
            RS_modelInstanceForgetSphere(model);
        }
    }

    switch (mode) {
    case 0: // the shadows
        if (object.draw_flags & DRAW_SHADOW)
            RS_modelInstanceCastShadow(model, object.matrix, 1.0f);
        if (object.draw_flags & DRAW_REFLECTION)
            RS_modelInstanceAddReflection(model, object.matrix);
        break;
    case 1:
        if (object.draw_flags & (DRAW_FADES | DRAW_FADES_NEARER)) {
            float distance = RS_vec3Distance(&object.transform.position, &current_view->camera->position);
            if (current_game->has_no_landscape) {
                if (object.draw_flags & DRAW_FADES_NEARER)
                    object.distance_fade = RS_clamp(distance - 45.0f, 0.0f, 700.0f) * (1.0f / 700.0f);
                else
                    object.distance_fade = RS_clamp(distance - 50.0f, 0.0f, 1000.0f) * (0.7f * (1.0f / 1000.0f));
            }
        } else {
            object.distance_fade = 0.0f;
        }
        if (object.draw_flags & DRAW_IN_TARGET_COMPUTER)
            current_bloom->target_mode = object.target_mode;
        {
            unsigned int lights = RS_roomSetLights(object.rooms.count ? object.rooms.rooms[0] : -1, 0);
            RS_modelInstanceDraw(model, 0, 0, object.matrix, 0, object.distance_fade, 0);
            RS_lightListUnpack(RS_worldLightsGetList(), lights);
        }
        if (object.draw_flags & DRAW_IN_TARGET_COMPUTER)
            current_bloom->target_mode = 0;
        break;
    case 7:
        if (object.draw_flags & DRAW_IN_TARGET_COMPUTER)
            current_bloom->target_mode = object.target_mode;
        RS_modelInstanceDraw(model, 0, (void *)4, object.matrix, 0x200000 | INSTANCE_FLAG_AT_ONCE | 1, 0.0f, 1);
        if (object.draw_flags & DRAW_IN_TARGET_COMPUTER)
            current_bloom->target_mode = 0;
        break;
    case 10:
        RS_modelInstanceDraw(model, 0, (void *)1, object.matrix, 100, object.distance_fade, 0);
        break;
    case 9: {
        const Sphere *target = RS_modelShadeGetCurrentGround();
        const Sphere *sphere = object.RS_getSphere();
        if (RS_vec3Distance(&target->center, &sphere->center) <= target->radius + sphere->radius)
            RS_modelInstanceDrawShadowOn(model, object.matrix, target, 0, (int)RS_modelShadeGetCurrent(), 0);
        break;
    }
    case 8: { // its image in the ground, if all its rooms have a mirror there
        if (object.rooms.count) {
            Portals *portals = current_portals;
            int has_mirror = 0;
            unsigned int i;
            for (i = 0; i < object.rooms.count; i++) {
                Room *room = &portals->rooms[object.rooms.rooms[i]];
                if (!(room->flags & PORTAL_SF_IS_PLACED_OUTSIDE)) {
                    has_mirror = 1;
                    if (RS_hasNoMirror(portals->models[room->model]))
                        break;
                }
            }
            if (has_mirror && i == object.rooms.count) {
                Sphere sphere;
                float scale = object.matrix[1][1];
                float y = object.matrix[1][3];

                object.matrix[1][1] = -scale;
                object.matrix[1][3] = y - 2.0f * (y - current_portals->data->mirror_height);
                RS_modelInstanceGetLocalSphere(model, &sphere);
                PSMTXMultVec(&sphere.center, object.matrix, &sphere.center);
                if (RS_sphereInView(&sphere.center, sphere.radius, &current_view->camera->planes))
                    RS_modelInstanceDraw(model, 0, (void *)1, object.matrix, 0x20600268, 0.0f, 1);
                object.matrix[1][1] = scale;
                object.matrix[1][3] = y;
            }
        }
        break;
    }
    case 2: // the engines
        if (object.draw_flags & DRAW_ENGINES)
            object.engine_effects->RS_drawEngine();
        break;
    }

    if ((object.draw_flags & DRAW_SINKS) && mode != 0 && height != 0.0f) {
        object.matrix[1][3] -= height;
        RS_modelInstanceForgetSphere(model);
    }
}

// Whether the view that is drawn now does not see an object, because it sees none of the rooms that the object is in.
int RS_objectIsInHiddenRooms(const R3Object *object)
{
    if (current_portals) {
        const Portals *portals = current_portals;
        if (!portals->is_enabled)
            return 0;
        if (object->rooms.count == 0) {
            if ((portals->data->views_outside >> current_view_number) & 1)
                return 0;
        } else {
            if (object->rooms.is_incomplete)
                return 0;
            for (unsigned int i = 0; i < object->rooms.count; i++) {
                if (RS_isRoomVisible(object->rooms.rooms[i]))
                    return 0;
            }
        }
        return 1;
    }
    return 0;
}

// Makes the types and the model of an object fit its flags for the drawing (draw_flags) and its shadows (shadow_flags).
void RS_objectApplyDrawFlags(R3Object *object)
{
    RS_modelInstanceClearShadow(object->model_handle);
    if (current_game && (current_game->flags & ALL_SHADOWS_400) && object->shadow_flags)
        object->shadow_flags |= SHADOW_NO_GROUND_SEARCH;
    if (object->shadow_flags) {
        object->shadow_flags |= SHADOW_ON;
        if (object->model_handle)
            RS_modelInstanceSetShadowFlags(object->model_handle, object->shadow_flags);
        object->draw_flags |= DRAW_SHADOW;
    } else {
        object->draw_flags &= ~DRAW_SHADOW;
    }
    RS_objectAddOrRemoveType(object, GRP_PRE_RENDER, object->draw_flags & (DRAW_SHADOW | DRAW_REFLECTION) ? 1 : 0);
    if (object->draw_flags & DRAW_LATE_FOR_PLAYER) {
        RS_objectAddOrRemoveType(object, GRP_FX_POST_RENDER, 0);
        RS_objectAddOrRemoveType(object, GRP_FX_PLAYER_POST_RENDER, object->draw_flags & (DRAW_ENGINES | DRAW_LATE) ? 1 : 0);
    } else {
        RS_objectAddOrRemoveType(object, GRP_FX_POST_RENDER, object->draw_flags & (DRAW_ENGINES | DRAW_LATE) ? 1 : 0);
    }
    if (object->draw_flags & DRAW_ENGINES) {
        if (!object)
            object->engine_effects = 0;
        else
            object->engine_effects = dynamic_cast<FXCraftEngineBase *>(object);
    } else {
        object->engine_effects = 0;
    }
    if (object->draw_flags & DRAW_NO_GLOW)
        RS_modelInstanceSetFlags(object->model_handle, MODEL_WITHOUT_GLOW);
    else
        RS_modelInstanceChangeFlags(object->model_handle, 0, MODEL_WITHOUT_GLOW);
}

// Draws an object with its model: the shared version of all that draw nothing else.
void R3Object::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
}

// Constructor of the objects in a level.
R3Object::R3Object(int type) : WObject(type)
{
    affiliation = 0;
    tree_item = 0;
    object_flags = 0;
    draw_flags = 0;
    shadow_flags = 0;
    node_names = 0;
    callbacks[0] = 0;
    target_mode = 0;
    max_health = 32767;
    health = 32767;
    max_ion_health = 32767;
    aim_node_count = 0;
    is_falling = 0;
    distance_fade = 0.0f;
    ion_health = 32767;
    RS_portalLocationInit(&rooms);
}

// Destructor of all objects with a model: releases what it holds in tree_item.
R3Object::~R3Object()
{
    if (tree_item) {
        RS_collideRemoveObject(tree_item);
        tree_item = 0;
    }
}

// An object gets a message: only the effects of a hit are shown.
int R3Object::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    return -1;
}

extern "C" {

// Does nothing.
void fn_7F2FC4BC(R3Object *object)
{
}

}

// The object of a handle, or 0 if it is gone.
R3Object *RS_handleGetObject(int handle)
{
    return static_cast<R3Object *>(RS_objectFromHandle(handle));
}

R3Object *RS_handleToObject(int handle)
{
    return static_cast<R3Object *>(RS_objectFromHandle(handle));
}

// The transform of the object of a handle, or 0 if the object is gone.
Transform *RS_handleGetTransform(int handle)
{
    return RS_objectGetTransform(handle);
}

// Whether the object of a handle still exists.
int RS_handleExists(int handle)
{
    return RS_objectExists(handle);
}

// Which side the object of a handle is on, see SIDE_...; 0 if it is gone.
int RS_handleGetSide(int object_handle)
{
    R3Object *object = static_cast<R3Object *>(RS_objectFromHandle(object_handle));
    if (object)
        return object->affiliation;
    return 0;
}

// Where one of the points is that others aim at. 0 is its middle, the others are aim_nodes. Returns 0, with the middle, if there is no such point.
int R3Object::RS_getAimPoint(int point, Vec3 *position)
{
    if (point == 0) {
        *position = transform.position;
        return 1;
    }
    if (point <= aim_node_count) {
        if (!(object_flags & OBJECT_NAMED_AIM_NODES)) {
            RS_modelGetNodePosition(position, model_handle, &transform, aim_nodes[point - 1]);
        } else {
            Matrix34 matrix;
            Matrix34 node_matrix;
            Mtx43ToMtxScaled(&transform, matrix);
            RS_modelGetNodeMatrix(node_matrix, model_handle, matrix, aim_nodes[point - 1]);
            RS_mtxGetPosition(position, node_matrix);
        }
        return 1;
    }
    *position = transform.position;
    return 0;
}

// Sets the nodes of the model that others aim at.
void R3Object::RS_setAimNodes(const int *nodes, int count)
{
    aim_nodes = nodes;
    aim_node_count = count;
    object_flags &= ~OBJECT_NAMED_AIM_NODES;
}

// Others aim only at one node of its model. Any object can point into one shared list for that, which has every number once.
void R3Object::RS_setAimNode(int node)
{
    if (single_aim_nodes[0] < 0) {
        for (int i = MAX_AIM_NODE; i >= 0; i--)
            single_aim_nodes[i] = i;
    }
    RS_setAimNodes(&single_aim_nodes[node], 1);
}

// Empties the table of the nodes that others aim at, for a new level.
void RS_aimNodesClear()
{
    aim_node_table.model_count = 0;
    aim_node_table.node_count = 0;
}

// Puts an object somewhere.
void R3Object::RS_setTransform(const Transform *transform)
{
    this->transform = *transform;
}

// Brings what depends on the transform up to date, if that has changed: the matrix, tree_item and the rooms that it is in.
void R3Object::RS_applyTransform()
{
    if (flags & TRANSFORM_CHANGED) {
        flags &= ~TRANSFORM_CHANGED;
        Mtx43ToMtxScaled(&transform, matrix);
        if (tree_item)
            RS_collideObjectMoved(this, tree_item);
        if (current_portals)
            RS_objectFindRooms(this);
    }
}

// 0, for all objects without one of their own.
int R3Object::RS_getCrashDamage()
{
    return 0;
}

// Asks a model for the size of an object. Always 0: size is not set.
int RS_objectGetNoSize(L3Dobject *l3d_obj, float *size)
{
    return 0;
}

extern "C" {

// Always 0.
int fn_7F2FC804(R3Object *object)
{
    return 0;
}

}

// Sets the health of an object, or how much it still stands of ion weapons.
int RS_objectSetHealth(R3Object *object, int value, int which)
{
    if (which == 0)
        return object->health = value > object->max_health ? object->max_health : value;
    return object->ion_health = value > object->max_ion_health ? object->max_ion_health : value;
}

// Changes the health of an object, or how much it still stands of ion weapons, unless it is invulnerable.
int RS_objectChangeHealth(R3Object *object, int change, int which)
{
    if (which == 0) {
        if (object->object_flags & OBJECT_INVULNERABLE)
            return object->health;
        object->health += change;
        return object->health = object->health < 0 ? 0 : object->health > object->max_health ? object->max_health : object->health;
    }
    if (object->object_flags & OBJECT_INVULNERABLE)
        return object->ion_health;
    object->ion_health += change;
    return object->ion_health = object->ion_health < 0 ? 0 : object->ion_health > object->max_ion_health ? object->max_ion_health : object->ion_health;
}

void R3Object::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHit");
}

// Something has destroyed it. The usual one starts no effects.
int R3Object::RS_destroyed(Message *message)
{
    return 1;
}

// An event of a script or an animation. The usual one does nothing.
void R3Object::RS_userEvent(unsigned int event, int number, float value)
{
}

// What a script condition asks an object. The usual one answers 0.
int R3Object::RS_answerCondition(int question, int value, float number)
{
    return 0;
}

// The print of a walker's foot. The usual object leaves none.
void R3Object::RS_leaveFootprint(int foot, int is_down)
{
}

// An ion weapon has switched it off. 0: it needs sparks and a sound.
int R3Object::RS_ionDisabled(Message *message)
{
    return 0;
}

// The ion weapon's effect is over. Does nothing.
void R3Object::RS_ionEnded()
{
}

extern "C" {

// Always 0.
int fn_7F2FC968(R3Object *object)
{
    return 0;
}

// Does nothing.
void fn_7F2FC970(R3Object *object)
{
}

}

// The player that an object belongs to: 0, 1, or -1 for none.
int RS_objOwnerPlayerIndex(R3Object *object)
{
    if (object->object_flags & OBJECT_OF_PLAYER_1)
        return 0;
    if (object->object_flags & OBJECT_OF_PLAYER_2)
        return 1;
    return -1;
}

// Says which player an object belongs to: 0 or 1, or any other number for none.
void RS_objectSetOwnerPlayer(R3Object *object, int player)
{
    object->object_flags &= ~(OBJECT_OF_PLAYER_1 | OBJECT_OF_PLAYER_2);
    switch (player) {
    case 0:
        object->object_flags |= OBJECT_OF_PLAYER_1;
        break;
    case 1:
        object->object_flags |= OBJECT_OF_PLAYER_2;
        break;
    }
}

// Gives an object another model, or none: without a name it only loses its old one. Returns whether it has one now.
int RS_objectSetModelByName(R3Object *object, const char *model_name, int track_count, int flags)
{
    if (object->model_handle) {
        RS_modelInstanceRemove(object->model_handle);
        object->model_handle = 0;
    }
    if (model_name)
        object->model_handle = RS_modelInstanceCreate(model_name, track_count, flags, (ModelNameEntry *)object->node_names);
    RS_objectTellModelChanged(object);
    RS_objectApplyDrawFlags(object);
    RS_objectFindAimNodes(object, (object->object_flags >> 19) & 1);
    return object->model_handle ? 1 : 0;
}

// Gives an object another model instance, or none, and frees the one that it had. Returns whether it has a model now.
int RS_gameObjSetModel(R3Object *object, int model)
{
    if (object->model_handle) {
        RS_modelInstanceRemove(object->model_handle);
        object->model_handle = 0;
    }
    if (model)
        object->model_handle = model;
    RS_objectTellModelChanged(object);
    RS_objectApplyDrawFlags(object);
    RS_objectFindAimNodes(object, (object->object_flags & OBJECT_NAMED_AIM_NODES) != 0);
    return object->model_handle != 0;
}

// Adds a callback to an object's list. Without room for it, nothing happens.
void RS_objectAddCallback(R3Object *object, R3instCallback *callback)
{
    for (int i = 0; i < 4; i++) {
        if (!object->callbacks[i]) {
            object->callbacks[i] = callback;
            if (i < 3)
                object->callbacks[i + 1] = 0;
            return;
        }
    }
}

// Tells all callbacks of an object that it has another model.
void RS_objectTellModelChanged(R3Object *object)
{
    for (int i = 0; i < 4 && object->callbacks[i]; i++)
        object->callbacks[i]->RS_onModelChanged();
}

// Sets how the target computer shows an object, see TARGET_... Modes above 7 are the same colors once more: 8 stands for 1, and so on.
void RS_objectSetAiMode(R3Object *object, int mode)
{
    if (mode == TARGET_OFF)
        RS_objectClearDrawFlags(object, 0, DRAW_IN_TARGET_COMPUTER);
    else
        RS_objectAddDrawFlags(object, 0, DRAW_IN_TARGET_COMPUTER);
    if (mode > TARGET_FRIENDLY_BLINK)
        object->target_mode = mode - TARGET_FRIENDLY_BLINK;
    else
        object->target_mode = mode;
}

// Sets flags for the drawing of an object: these of its shadow_flags and of its draw_flags.
void RS_objectAddDrawFlags(R3Object *object, int shadows, int flags)
{
    if (!water_shader) // the level has no water
        flags &= ~DRAW_REFLECTION;
    int old_shadows = object->shadow_flags;
    object->shadow_flags = shadows | old_shadows;
    object->draw_flags |= flags;
    RS_objectApplyDrawFlags(object);
}

// Clears flags for the drawing of an object.
void RS_objectClearDrawFlags(R3Object *object, int shadows, int flags)
{
    object->shadow_flags &= ~shadows;
    object->draw_flags &= ~flags;
    RS_objectApplyDrawFlags(object);
}

// Whether an object has one of these flags for its drawing, see DRAW_...
int RS_objectHasDrawFlags(R3Object *object, int flags)
{
    return object->draw_flags & flags ? 1 : 0;
}

// Whether an object throws one of these shadows.
int RS_objectHasShadowFlags(R3Object *object, int shadows)
{
    return object->shadow_flags & shadows ? 1 : 0;
}

// Gives an object a type or takes it away, if that changes anything.
void RS_objectAddOrRemoveType(WObject *object, int type, int has_type)
{
    if (has_type) {
        if (!RS_objectHasType(object, type))
            RS_objectAddType(object, type);
    } else if (RS_objectHasType(object, type)) {
        RS_objectRemoveType(object, type);
    }
}

// What every object answers to a question of the sounds (SOUND_QUESTION_...). Returns 0 if it does not know the question.
// Several classes have an answer of their own to one of them and pass the other on to this one.
int R3Object::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    switch (query) {
    case AUD::SOUND_QUESTION_ENGINE_SPEEDS:
        answer->engine_speeds.low = 0.0f;
        answer->engine_speeds.high = 400.0f;
        return 1;
    case AUD::SOUND_QUESTION_MATERIAL:
        answer->material = SOUND_MATERIAL_METAL;
        return 1;
    }
    return 0;
}

// Sets a message to its first values: nobody has sent it, and it says nothing.
void RS_messageInit(Message *message)
{
    message->sender_handle = -1;
    message->shot_handle = -1;
    message->side = 0;
    message->type = 0;
    message->weapon = 0;
    message->damage = 0;
    message->hit = 0;
    message->direction = 0;
    message->get_laser_info = 0;
}

// Gives a message to an object. Returns what the object answers, or -1 if there is no object.
int RS_objectSendMessage(Message *message, R3Object *object)
{
    if (object)
        return object->RS_handleMessage(message);
    return -1;
}

// Sends a message to the object of a handle. Returns the object's answer, or -1 if it is gone.
int RS_objectSendMessageByHandle(Message *message, int handle)
{
    R3Object *object = (R3Object *)RS_objectFromHandle(handle);
    int result;
    if (object)
        result = object->RS_handleMessage(message);
    else
        result = -1;
    return result;
}

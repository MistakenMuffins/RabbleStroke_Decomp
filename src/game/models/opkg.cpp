#include "graphics/rendering.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "models/mesh_draw.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player_config.h"
#include "shading/material_draw.h"
#include "shading/projected_light.h"

// Finds the first volume of a type in a node of a shape's tree and in all below it. Returns the box or sphere itself, or 0.
void *RS_shapeFindVolume(ModelShapeNode *node, int type)
{
    ModelVolumes &volumes = node->volumes;

    if (volumes.count) {
        const ModelVolume *volume = volumes.volumes;
        const void *found;

        for (int i = 0; i < volumes.count; i++) {
            switch (volume->type) {
            case VOLUME_BOX:
                found = &volume->box;
                if (type == VOLUME_BOX)
                    return (void *)found;
                volume = volume->RS_getAfterBox();
                break;
            case VOLUME_SPHERE:
                found = &volume->sphere;
                if (type == VOLUME_SPHERE)
                    return (void *)found;
                volume = volume->RS_getAfterSphere();
                break;
            case VOLUME_UNK_1:
            default:
                return 0;
            }
        }
    } else {
        for (int i = 0; i < 8; i++) {
            if (node->children[i]) {
                void *found = RS_shapeFindVolume(node->children[i], type);

                if (found)
                    return found;
            }
        }
    }
    return 0;
}

// Finds the shapes of a model by their names, and the sphere around it: the one of the shape "bsphere", or else that of its meshes.
void RS_modelFindShapes(Model *model)
{
    if (model->shapes) {
        for (int i = 0; i < MODEL_SHAPES; i++) {
            NamedNode node;

            if (RS_modelFindNamedNode(&node, model->named_nodes, node_group_names[NODE_COLL_SUBSET], shape_names[i]))
                model->shape_indices.indices[i] = node.index;
            else
                model->shape_indices.indices[i] = -1;
        }
        if (model->shape_indices.indices[SHAPE_BSPHERE] != -1) {
            ModelShape *shape = model->shapes->shapes[model->shape_indices.indices[SHAPE_BSPHERE]];

            if (shape->part_count) {
                Sphere *sphere = (Sphere *)RS_shapeFindVolume(&shape->parts[0].tree->root, VOLUME_SPHERE);

                if (sphere) {
                    model->sphere_node = shape->parts[0].node;
                    model->sphere.center = sphere->center;
                    model->sphere.radius = sphere->radius;
                    return;
                }
            }
        }
    } else {
        for (int i = 0; i < MODEL_SHAPES; i++)
            model->shape_indices.indices[i] = -1;
    }

    model->sphere_node = -1;

    Sphere *sphere = RS_meshesGetSphere(&model->meshes);

    if (sphere) {
        model->sphere.center = sphere->center;
        model->sphere.radius = sphere->radius;
    } else {
        model->sphere.center.u.values[0] = 0.0f;
        model->sphere.center.u.values[1] = 0.0f;
        model->sphere.center.u.values[2] = 0.0f;
        model->sphere.radius = 0.0f;
    }
}

extern "C" {

// Sets up the ModelManager: all models are free, and there are no instances.
void RS_modelsInit()
{
    RS_memClear(&model_manager, sizeof(model_manager));
    model_manager.first = 0;
    model_manager.first_free = model_manager.models;
    model_manager.free_count = MAX_MODELS;

    int i;

    for (i = 0; i < MAX_MODELS; i++) {
        model_manager.models[i].next = &model_manager.models[i + 1];
        model_manager.models[i].previous = &model_manager.models[i - 1];
    }
    model_manager.models[0].previous = 0;
    model_manager.models[i - 1].next = 0;

    ModelInstanceTable *table = (ModelInstanceTable *)RS_memAlloc(sizeof(ModelInstanceTable), 256);

    model_manager.instances = table->instances;
    model_manager.generations = table->generations;
    model_manager.free_places = RS_placeListCreate(MAX_MODEL_INSTANCES);
    RS_modelExtensionsClear();
}

inline bool RS_isModelLoaded(const char *name)
{
    return RS_findModel(name) != 0;
}

inline Model *RS_newModel()
{
    Model *model = model_manager.first_free;

    if (model) {
        model_manager.first_free = model->next;
        if (model_manager.first_free)
            model->next->previous = 0;
        model->next = model_manager.first;
        model->previous = 0;
        if (model->next)
            model->next->previous = model;
        model_manager.first = model;
    }
    return model;
}

// Adds a model whose file is in memory to the list. Returns whether there was room for it; 1 as well if it is there already.
//
// The name is what comes after the path's last slash. parts: still as they are in the file, with offsets instead of addresses.
int RS_opkgRegisterStaticPackage(const char *path, const ModelParts *parts)
{
    const char *name = RS_gsysStrrchr(path, '/');

    if (!name++)
        name = path;

    if (RS_isModelLoaded(name)) {
        RS_debugPrint("opkgRegisterStaticPackage() - %s already registered\n", path);
        return 1;
    }

    int result = 0;
    Model *model = RS_newModel();

    if (model) {
        model->node_data = parts->node_data;
        model->mesh_data = parts->mesh_data;
        model->materials = parts->materials;
        model->shapes = parts->shapes;
        model->named_nodes = parts->named_nodes;
        model->part_count = 0;
        model->parts = 0;
        RS_gsysStrncpy(model->name, name, sizeof(model->name));
        model->values_size = RS_modelNodesOffsetsToAddresses(model->node_data, &model->nodes, &model->node_count, &model->unk_74);
        model->moved_vertices_size = RS_modelMeshesOffsetsToAddresses(model->mesh_data, &model->meshes, 0);
        RS_materialsInitTextures(model->materials, model->name);
        if (model->shapes)
            RS_modelShapesOffsetsToAddresses(model->shapes);
        result = 1;
        RS_modelFindShapes(model);
        RS_modelExtensionsLoad(model);
    }
    return result;
}

inline void RS_freeModel(Model *model)
{
    if (model) {
        if (model->next)
            model->next->previous = model->previous;
        if (model->previous)
            model->previous->next = model->next;
        if (model_manager.first == model) {
            model_manager.first = model->previous;
            if (!model_manager.first)
                model_manager.first = model->next;
        }
        model->previous = 0;
        model->next = model_manager.first_free;
        if (model->next)
            model->next->previous = model;
        model_manager.first_free = model;
    }
}

// Takes a model out of the list, if nothing uses it. Returns whether it did.
//
// restore_file: whether to turn the addresses in the model's file into offsets again, so that it can be used once more.
int RS_modelRemoveIfUnused(Model *model, int restore_file)
{
    if (model->instance_count == 0 && model->display_list_users == 0) {
        RS_modelExtensionsFree(model);
        RS_materialsUnlinkTextures(model->materials);
        if (restore_file) {
            if (model->shapes)
                RS_modelShapesAddressesToOffsets(model->shapes);
            RS_modelMeshesAddressesToOffsets(model->mesh_data, &model->meshes);
            RS_modelNodesAddressesToOffsets(model->node_data);
        }
        model->shapes = 0;
        model->materials = 0;
        model->mesh_data = 0;
        model->node_data = 0;
        model->named_nodes = 0;
        model->part_count = 0;
        RS_memFree(model->parts);
        model->moved_vertices_size = 0;
        model->values_size = 0;
        model->node_count = 0;
        model->name[0] = 0;
        RS_memClear(&model->nodes, sizeof(model->nodes));
        RS_memClear(&model->meshes, sizeof(model->meshes));
        RS_freeModel(model);
        return 1;
    }
    return 0;
}

// Gives a model a list of names for its parts, and finds the nodes that they stand for.
void RS_modelSetNodeNames(Model *model, ModelNameEntry *names)
{
    model->node_names = names;
    model->part_count = 0;
    while (names[model->part_count].group != -1 && names[model->part_count].name && names[model->part_count].name[0])
        model->part_count++;
    if (model->part_count > 0) {
        model->parts = (ModelPart *)RS_memAlloc(model->part_count * sizeof(ModelPart), 0);
        for (int i = 0; i < model->part_count; i++) {
            NamedNode node;

            if (RS_modelFindNamedNode(&node, model->named_nodes, node_group_names[names[i].group], names[i].name)) {
                model->parts[i].value = node.index;
                if (names[i].group)
                    model->parts[i].value |= names[i].group << 28;
            } else {
                model->parts[i].value = -1;
            }
        }
    }
}

// Removes a model instance.
void RS_modelInstanceRemove(int model_handle)
{
    if (model_handle && (model_handle & 1) == 0) {
        RS_memFree((MiniInstance *)model_handle);
    } else {
        ModelInstance *instance = RS_modelInstance(model_handle);

        if (instance) {
            RS_instanceExtensionsFree(instance);
            model_manager.instance_count--;
            instance->model->instance_count--;
            if (instance->display_list)
                RS_modelInstanceDropDisplayList(model_handle);
            if (instance->impostor)
                RS_impostorFree(instance->impostor);
            if (model_handle && (model_handle & 1)) {
                unsigned int index = (unsigned int)model_handle >> 1 & 0x3ff;

                model_manager.generations[index] = (model_manager.generations[index] + 1) & 0x7ff;
                RS_placeListGiveBack(model_manager.free_places, index);
            }
            delete instance;
        }
    }
}

// Makes a mini instance of the model with this name, or returns 0. The flags are set for all of the model's materials.
MiniInstance *RS_miniInstanceCreate(const char *name, int material_flags)
{
    Model *model = RS_findModel(name);

    if (!model)
        return 0;

    return RS_newMiniInstance(model, material_flags);
}

// Sets a function that is called for each node when a model instance is worked out or drawn.
void RS_modelInstanceSetNodeCallback(int model_handle, int is_joint, int is_after, NodeCallback callback, void *user)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (callback)
        instance->callback_user = user;

    switch (is_joint) {
    case 0:
        switch (is_after) {
        case 0:
            if (callback)
                RS_animSetNodeCallback(&instance->animation, RS_modelInstanceBeforeNode, 1, instance);
            else
                RS_animSetNodeCallback(&instance->animation, 0, 1, 0);
            instance->node_callbacks[0][0] = callback;
            break;
        case 1:
            if (callback)
                RS_animSetNodeCallback(&instance->animation, RS_modelInstanceAfterNode, 0, instance);
            else
                RS_animSetNodeCallback(&instance->animation, 0, 0, 0);
            instance->node_callbacks[0][1] = callback;
            break;
        }
        break;
    case 1:
        switch (is_after) {
        case 0:
            if (callback)
                RS_animSetJointCallback(&instance->animation, RS_modelInstanceBeforeJoint, 1, instance);
            else
                RS_animSetJointCallback(&instance->animation, 0, 1, 0);
            instance->node_callbacks[1][0] = callback;
            break;
        case 1:
            if (callback)
                RS_animSetJointCallback(&instance->animation, RS_modelInstanceAfterJoint, 0, instance);
            else
                RS_animSetJointCallback(&instance->animation, 0, 0, 0);
            instance->node_callbacks[1][1] = callback;
            break;
        }
        break;
    }
}

// Returns whether a model instance is in the view that is drawn now, and remembers it for the rest of the frame.
int RS_modelInstanceIsInView(int model_handle, Matrix34 matrix)
{
    if (model_handle && (model_handle & 1) == 0) {
        Sphere *sphere = RS_miniInstanceGetLocalSphere((MiniInstance *)model_handle);
        Vec3 center;

        PSMTXMultVec(&center, matrix, &sphere->center);
        return RS_sphereInView(&center, sphere->radius, &current_view->camera->planes);
    }

    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance->flags & INSTANCE_FLAG_IN_VIEW)
        return 1;

    int view = 1 << current_view_number;

    if (instance->checked_frame == shading_state->frame_count) {
        if (instance->checked_views & view) {
            return instance->visible_views & view ? 1 : 0;
        }
        instance->checked_views |= view;
    } else {
        instance->checked_frame = shading_state->frame_count;
        instance->visible_views = 0;
        instance->checked_views = view;
    }

    Sphere *sphere = RS_modelInstanceGetSphere(matrix, instance, 0);

    if (!RS_sphereInView(&sphere->center, sphere->radius, &current_view->camera->planes))
        return 0;
    instance->visible_views |= view;
    return 1;
}

// Lets go of what RS_impostorAdd keeps for a view in which the instance can't be seen.
inline void RS_releaseView(ModelInstance *instance, int view)
{
    ModelExtra *extra = instance->impostor;

    if (extra && extra->views[view].texture)
        RS_preImpostorPoolReleaseTexture(&extra->views[view]);
}

// Draws a model instance, if it is in the view that is drawn now.
void RS_modelInstanceDraw(int model_handle, int mode, void *user, Matrix34 matrix, int flags, float unlit_part, int anim_view)
{
    if (!model_handle)
        return;

    int view = current_view_number;
    Matrix34 view_matrix;
    int draw_flags;
    int detail;

    if ((model_handle & 1) == 0) {
        MiniInstance *instance = (MiniInstance *)model_handle;
        bool has_view_matrix = (flags & MODEL_IN_VIEW_SPACE) != 0;

        if (!has_view_matrix)
            PSMTXConcat(view_matrix, model_view_matrix, matrix);

        draw_flags = flags & MODEL_PART_FLAGS;

        if (flags & MODEL_TEST_PARTS)
            draw_flags = flags & ~INSTANCE_FLAG_IN_VIEW;

        if (flags & (MODEL_DRAW_BEST | MESH_NO_MATERIAL))
            detail = 0;
        else
            detail = RS_modelGetDetailFlags(-matrix[2][3], RS_miniInstanceGetRadius(instance));
        if (flags & MODEL_WITHOUT_GLOW_MAPS)
            detail |= DRAW_WITHOUT_GLOW_MAPS;
        if (flags & MODEL_WITHOUT_GLOW)
            detail |= DRAW_WITHOUT_GLOW;
        if (flags & MODEL_WITHOUT_LIGHTS)
            detail |= DRAW_WITHOUT_LIGHTS;
        RS_miniInstanceDraw(instance, has_view_matrix ? matrix : view_matrix, mode == 1, draw_flags, detail, 0);
        return;
    }

    ModelInstance *instance = RS_modelInstance(model_handle);

    flags |= instance->flags;
    if (flags & MODEL_REDO_SPHERE)
        instance->is_sphere_valid = 0;
    if (!RS_instanceExtensionsAskDraw(instance, matrix, mode, user))
        return;

    Sphere *sphere;

    if (!(flags & INSTANCE_FLAG_IN_VIEW)) {
        int view_bit = 1 << view;

        if (instance->checked_frame == shading_state->frame_count) {
            if (instance->checked_views & view_bit) {
                if (!(instance->visible_views & view_bit))
                    goto hidden;
                goto known;
            }
            instance->checked_views |= view_bit;
        } else {
            instance->checked_frame = shading_state->frame_count;
            instance->visible_views = 0;
            instance->checked_views = view_bit;
        }
        sphere = RS_modelInstanceGetSphere(matrix, instance, 0);
        if (!RS_sphereInView(&sphere->center, sphere->radius, &current_view->camera->planes)) {
        hidden:
            if (!anim_view)
                RS_releaseView(instance, view);
            return;
        }
        instance->visible_views |= view_bit;
        goto drawn;
    } else {
        instance->visible_views |= 1 << view;
    }
known:
    sphere = RS_modelInstanceGetSphere(matrix, instance, 0);
drawn:
    RS_instanceExtensionsDraw(instance, matrix, mode, user);

    float scale;

    if (instance->counter_scale > 0.0f) {
        scale = RS_mtxShrinkNearCamera(shrunk_model_matrix, matrix, &sphere->center, instance->counter_scale);
        matrix = shrunk_model_matrix;
    } else {
        scale = 1.0f;
    }

    int shade = 0;

    if (!(flags & MODEL_WITHOUT_SHADE))
        shade = instance->shade;
    if (instance->impostor && !anim_view && current_view->is_main) {
        if (!RS_impostorAdd(instance->impostor, (ModelShade *)shade, matrix, sphere, sphere->radius * scale, unlit_part, instance->color.a))
            return;
    }

    PSMTXConcat(view_matrix, model_view_matrix, matrix);

    draw_flags = flags & MODEL_PART_FLAGS;

    float distance = -(model_view_matrix[2][0] * sphere->center.u.values[0] + model_view_matrix[2][1] * sphere->center.u.values[1]
        + model_view_matrix[2][2] * sphere->center.u.values[2] + model_view_matrix[2][3]);

    if (flags & MODEL_TEST_PARTS)
        draw_flags = flags & ~INSTANCE_FLAG_IN_VIEW;

    if (flags & MODEL_DRAW_BEST)
        detail = 0;
    else if (flags & MODEL_LEAST_DETAIL)
        detail = 0x123f;
    else if (flags & MODEL_FIXED_DETAIL)
        detail = DRAW_SIMPLER_KINDS;
    else
        detail = RS_modelGetDetailFlags(distance, instance->model->sphere.radius * scale);
    if (flags & MODEL_WITHOUT_GLOW_MAPS)
        detail |= DRAW_WITHOUT_GLOW_MAPS;
    if (flags & MODEL_WITHOUT_GLOW)
        detail |= DRAW_WITHOUT_GLOW;
    if (flags & MODEL_WITHOUT_LIGHTS)
        detail |= DRAW_WITHOUT_LIGHTS;
    RS_animDraw(&instance->animation, view_matrix, mode == 1, distance, draw_flags, shade, detail, unlit_part,
        model_manager.anim_views[anim_view], sphere, 0);
}

// Draws a model instance with a sphere from the caller, unless its own shadow is the one that is drawn (own_shade).
void RS_modelInstanceDrawShadowOn(int model_handle, Matrix34 matrix, const Sphere *sphere, int flags, int own_shade, int is_second)
{
    Matrix34 view_matrix;
    Sphere view_sphere;

    if (flags != MODEL_IN_VIEW_SPACE) {
        PSMTXConcat(view_matrix, model_view_matrix, matrix);
        matrix = view_matrix;
    }

    int draw_flags = MESH_NO_MATERIAL | INSTANCE_FLAG_AT_ONCE | MESH_IN_SPHERE | MESH_ONLY_NORMALS;

    draw_flags |= flags & MODEL_PART_FLAGS;

    PSMTXMultVec(&view_sphere.center, model_view_matrix, &sphere->center);
    view_sphere.radius = sphere->radius;

    if (model_handle && (model_handle & 1) == 0) {
        RS_miniInstanceDraw((MiniInstance *)model_handle, matrix, is_second, draw_flags, 0x1fff, &view_sphere);
        return;
    }

    ModelInstance *instance = RS_modelInstance(model_handle);

    if (own_shade && instance->shade == own_shade)
        return;
    if (flags & MODEL_REDO_SPHERE)
        instance->is_sphere_valid = 0;

    Sphere *instance_sphere = RS_modelInstanceGetSphere(matrix, instance, 0);

    if (flags & MODEL_REDO_SPHERE)
        instance->is_sphere_valid = 0;
    RS_animDraw(&instance->animation, matrix, is_second, 0.0f, draw_flags, 0, 0x1fff, 0.0f, model_manager.anim_views[0],
        instance_sphere, &view_sphere);
}

// Draws a model instance with a matrix for its directions and a separate position.
void RS_modelInstanceDrawAt(int model_handle, int mode, Matrix34 matrix, const Vec3 *position, int flags)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    Vec3 view_position;
    Matrix34 view_matrix;

    fn_8003E8E0(&view_position, model_view_matrix, position);
    PSMTXConcat(view_matrix, model_view_matrix, matrix);
    RS_setPosition(view_matrix, view_position);

    flags |= instance->flags;
    instance->visible_views |= 1 << current_view_number;

    int detail;

    if (flags & (MODEL_DRAW_BEST | MESH_NO_MATERIAL))
        detail = 0;
    else
        detail = RS_modelGetDetailFlags(-view_position.u.values[2], instance->model->sphere.radius);
    if (flags & MODEL_WITHOUT_GLOW_MAPS)
        detail |= DRAW_WITHOUT_GLOW_MAPS;

    int shade = instance->shade;
    int draw_flags = flags & MODEL_PART_FLAGS;

    instance->is_sphere_valid = 0;

    Sphere *sphere = RS_modelInstanceGetSphere(matrix, instance, 0);

    instance->is_sphere_valid = 0;
    RS_animDraw(&instance->animation, view_matrix, mode == 1, -view_position.u.values[2], draw_flags, shade, detail, 0.0f,
        model_manager.anim_views[0], sphere, 0);
}

// Gives the sphere around a model instance, without the object's transform.
void RS_modelInstanceGetLocalSphere(int model_handle, Sphere *result)
{
    if (model_handle && (model_handle & 1) == 0) {
        Sphere *sphere = RS_miniInstanceGetLocalSphere((MiniInstance *)model_handle);

        result->center = sphere->center;
        result->radius = sphere->radius;
    } else {
        ModelInstance *instance = RS_modelInstance(model_handle);

        if (instance->model->sphere_node == -1) {
            *result = instance->model->sphere;
        } else {
            result->radius = instance->model->sphere.radius;
            if (instance->model->sphere_node > 0)
                PSMTXMultVec(&result->center, instance->node_matrices[instance->model->sphere_node - 1], &instance->model->sphere.center);
            else
                result->center = instance->model->sphere.center;
        }
    }
}

// Gives the sphere around a model instance. The transform it is applied to may have a scale. The result may be 0.
Sphere *RS_modelInstanceGetWorldSphere(const Transform *transform, int model_handle, Sphere *result)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        Matrix34 scaled;

        Mtx43ToMtxScaled(transform, scaled);
        return instance->RS_getSphere(scaled, result);
    }
    return 0;
}

// Gives the box around a model instance: a matrix with its center and directions, and half its size.
void RS_modelInstanceGetTurnedBox(int model_handle, Matrix34 result, Vec3 *half_size)
{
    OrientedBox *box;

    if (model_handle && (model_handle & 1) == 0)
        box = RS_miniInstanceGetTurnedBox((MiniInstance *)model_handle);
    else
        box = RS_animGetTurnedBox(&RS_modelInstance(model_handle)->animation);

    Vec3 axis;

    RS_setPosition(result, box->center);
    half_size->u.values[0] = VecNormalize(&axis, &box->axes[0]);
    result[0][0] = axis.u.values[0];
    result[1][0] = axis.u.values[1];
    result[2][0] = axis.u.values[2];
    half_size->u.values[1] = VecNormalize(&axis, &box->axes[1]);
    result[0][1] = axis.u.values[0];
    result[1][1] = axis.u.values[1];
    result[2][1] = axis.u.values[2];
    half_size->u.values[2] = VecNormalize(&axis, &box->axes[2]);
    result[0][2] = axis.u.values[0];
    result[1][2] = axis.u.values[1];
    result[2][2] = axis.u.values[2];
}

// Every part of an instance's memory starts at a multiple of 32 bytes.
inline int RS_align32(int size)
{
    return (size + 31) & ~31;
}

// Makes an instance of the model with this name and returns its handle; or a mini instance if that is allowed and the model is simple enough, and returns its
// address. Returns 0 if it can't.
//
// names: the nodes to look up if this is the first instance that needs them, or 0.
unsigned int RS_modelInstanceCreate(const char *name, int track_count, int flags, ModelNameEntry *names)
{
    ModelInstance *instance = 0;

    if (model_manager.instance_count < MAX_MODEL_INSTANCES) {
        Model *model = RS_findModel(name);

        if (model) {
            if (flags & INSTANCE_MINI && RS_modelCanBeMini(&model->nodes, &model->meshes) && !RS_modelHasExtensionData(model))
                return (unsigned int)RS_newMiniInstance(model, 0);

            int tracks;
            int i;

            if (track_count > 0) {
                tracks = track_count;
                if (tracks > MAX_MODEL_TRACKS)
                    tracks = MAX_MODEL_TRACKS;
            } else {
                tracks = 1;
            }

            int size = RS_align32(model->node_count * sizeof(Matrix34)) + sizeof(ModelInstance);

            size += RS_align32(model->values_size * tracks);
            size += RS_align32(model->unk_74);
            size += RS_align32(model->moved_vertices_size);

            char *memory = (char *)RS_memAlloc(size, 1);

            if (!memory)
                return 0;
            instance = new (memory) ModelInstance;
            instance->flags = 0;
            instance->model = model;
            memory += sizeof(ModelInstance);
            if (model->node_count) {
                instance->node_matrices = (Matrix34 *)memory;
                memory += RS_align32(model->node_count * sizeof(Matrix34));
            } else {
                instance->node_matrices = 0;
            }
            instance->track_count = tracks;
            if (model->values_size) {
                instance->values[0] = (float *)memory;
                memory += RS_align32(model->values_size * instance->track_count);
                for (i = 1; i < instance->track_count; i++)
                    instance->values[i] = (float *)((char *)instance->values[i - 1] + model->values_size);
            } else {
                for (i = 0; i < instance->track_count; i++)
                    instance->values[i] = 0;
            }
            if (model->unk_74) {
                instance->unk_27c = memory;
                memory += RS_align32(model->unk_74);
            } else {
                instance->unk_27c = 0;
            }
            if (model->moved_vertices_size)
                instance->unk_280 = memory;
            else
                instance->unk_280 = 0;
            instance->node_callbacks[0][0] = instance->node_callbacks[0][1] = 0;
            instance->node_callbacks[1][0] = instance->node_callbacks[1][1] = 0;
            instance->color.r = instance->color.g = instance->color.b = instance->color.a = 255;
            RS_animInit(&instance->animation, instance->values[0], instance->node_matrices, instance->unk_27c, &model->nodes);
            RS_animSetMeshes(&instance->animation, &model->meshes, instance->unk_280, model->materials);
            RS_animSetTrackToRest(&instance->animation, 0);
            RS_animUpdateNodeMatrices(&instance->animation);
            if (!model->meshes.data->matrix_count)
                flags |= INSTANCE_NO_EXTRA;
            instance->is_sphere_valid = 0;
            instance->shadow_flags = 0;
            instance->checked_views = instance->visible_views = 0;
            instance->display_list = 0;
            instance->shade = 0;
            instance->checked_frame = shading_state->frame_count ^ 0xcdcd;
            instance->counter_scale = 0.0f;
            if (!(flags & INSTANCE_NO_EXTRA))
                instance->impostor = RS_impostorCreate(&instance->animation, instance->model);
            else
                instance->impostor = 0;
            if (!model->parts && model->named_nodes && names)
                RS_modelSetNodeNames(model, names);
            model->instance_count++;
            model_manager.instance_count++;
            RS_instanceExtensionsLoad(instance);
        }
    }
    if (instance) {
        unsigned int place = RS_placeListTake(model_manager.free_places);

        model_manager.instances[place] = instance;
        return model_manager.generations[place] << 11 | place << 1 | 1;
    }
    return 0;
}

// Has the water show a model instance in this view, with a ModelPicture, if it is near enough; it fades away
// at the end of that distance, which is 70 times the radius.
void RS_modelInstanceAddReflection(int model_handle, Matrix34 matrix)
{
    if (!RS_landscapeHasWater() || !RS_waterShaderHasReflections(water_shader))
        return;

    ModelInstance *instance = RS_modelInstance(model_handle);

    if (!model_manager.pictures)
        return;

    Sphere *sphere = instance->RS_getSphere(matrix, 0);
    float distance = RS_vec3Distance(&sphere->center, &current_view->camera->draw_position);
    float farthest = RS_clamp(sphere->radius, 1.0f, 100.0f) * 70.0f;

    if (distance < farthest) {
        Vec3 place;
        Vec3 direction;
        Vec3 mirrored_camera;
        float place_radius;
        int is_partly_under;
        float opacity = RS_modelReflectionFindOnWater(sphere, &place, &place_radius, &direction, &is_partly_under, &mirrored_camera, sphere->radius);

        if (opacity > 0.0f) {
            float part = distance / farthest;

            if (part > 0.8f) {
                part = (part - 0.8f) * 5.0f;
                opacity *= 1.0f - part;
            }
            if (opacity > 0.0f)
                RS_modelPictureUse(instance, matrix, sphere, sphere->radius, &place, place_radius, &direction, is_partly_under, opacity,
                    distance, &mirrored_camera);
        }
    }
}

// Gives the model instances that need a ModelPicture in this frame one each, the nearest first, and sets it up.
void RS_modelReflectionsRender()
{
    ModelPictures *pictures = model_manager.pictures;

    if (!pictures)
        return;

    ModelPictureUser *users = pictures->users;
    unsigned char order[64];
    unsigned int i;

    for (i = 0; i < pictures->user_count; i++)
        order[i] = i;
    for (i = 0; i < pictures->user_count; i++)
        for (unsigned int j = i + 1; j < pictures->user_count; j++) {
            unsigned char a = order[i];
            unsigned char b = order[j];

            if (users[a].distance > users[b].distance) {
                order[i] = b;
                order[j] = a;
            }
        }
    for (i = 0; i < pictures->user_count; i++) {
        ModelPictureUser *user = &pictures->users[order[i]];
        ModelInstance *instance = user->instance;
        ModelPicture *picture = pictures->RS_takePicture(instance);

        if (picture) {
            RS_modelReflectionDrawPicture(picture, user->matrix, user->sphere, user->radius, &user->direction, user->is_partly_under != 0, &user->mirrored_camera,
                                          user->view);
            RS_modelReflectionAdd(picture, &user->place, user->place_radius, user->opacity, RS_waterShaderGetReflectionAlpha(water_shader), user->view);
        }
    }
}

// Draws a model instance's display list as lines in the instance's color, at once or at the end of the view.
//
// in_view: whether matrix has the view's matrix in it already.
void RS_modelInstanceDrawWireframe(int model_handle, Matrix34 matrix, int line_width, int in_view, int late)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (!instance->color.a)
        return;
    if (late && !draws_wireframes_at_once) {
        Matrix34 view_matrix;
        float (*seen)[4];

        if (!in_view) {
            PSMTXConcat(view_matrix, current_view->camera->view_matrix[0], matrix);
            seen = view_matrix;
        } else {
            seen = matrix;
        }
        if (late_wireframe_count < MAX_LATE_INSTANCES) {
            late_wireframes[late_wireframe_count].in_view = in_view;
            late_wireframes[late_wireframe_count].line_width = line_width;
            __builtin_memcpy(late_wireframes[late_wireframe_count].matrix, matrix, sizeof(Matrix34));
            late_wireframes[late_wireframe_count].display_list = instance->display_list;
            late_wireframes[late_wireframe_count].color.r = instance->color.r;
            late_wireframes[late_wireframe_count].color.g = instance->color.g;
            late_wireframes[late_wireframe_count].color.b = instance->color.b;
            late_wireframes[late_wireframe_count].color.a = instance->color.a;
            late_wireframes[late_wireframe_count].depth = seen[2][3];
            late_wireframe_count++;
        }
    } else {
        RS_wireframeDraw(instance->display_list, matrix, &instance->color, line_width, in_view);
    }
}

// Draws the model instances that were kept for the end of the view, the farthest one first.
void RS_wireframesDrawLate()
{
    if (late_wireframe_count) {
        unsigned char order[MAX_LATE_INSTANCES];
        unsigned int i;

        for (i = 0; i < late_wireframe_count; i++)
            order[i] = i;
        for (i = 0; i < late_wireframe_count; i++)
            for (unsigned int j = i + 1; j < late_wireframe_count; j++) {
                unsigned char a = order[i];
                unsigned char b = order[j];

                if (late_wireframes[a].depth > late_wireframes[b].depth) {
                    order[i] = b;
                    order[j] = a;
                }
            }
        for (i = 0; i < late_wireframe_count; i++) {
            LateInstance *late = &late_wireframes[order[i]];

            RS_wireframeDraw(late->display_list, late->matrix, &late->color, late->line_width, late->in_view != 0);
        }
    }
    late_wireframe_count = 0;
    draws_wireframes_at_once = 1;
}

// Draws the first lists of the queue of mini instances, one kind after another: first those of the models' meshes, then those of
// their second meshes. Tells the textures how large they are on the screen.
void RS_miniQueueDraw(float bump_scale)
{
    if (!mini_queue.kind_count)
        return;

    bool lit = true;

    RS_materialPrepareDraw(mini_queue.material_flags);
    shading_state->bump_scale = bump_scale;
    RS_miniPartsStartDraw();

    QueuedPart **first = mini_queue.first;

    for (unsigned char second = 0; second < 2; second++) {
        int is_second = second == 1 ? 1 : 0;

        for (int kind = 0; kind < (int)mini_queue.kind_count; kind++) {
            QueuedPart *queued = *first++;

            if (!queued)
                continue;
            RS_miniPartsSetupMaterial(&mini_queue.kinds[kind], 0, is_second);
            for (; queued; queued = queued->next) {
                Matrix34 &matrix = mini_queue.matrices[queued->instance];
                Sphere *sphere = &mini_queue.spheres[queued->instance];

                if (sphere->radius > 0.0f) {
                    RS_lightsUseForSphere(&sphere->center, 0, sphere->radius);
                    lit = true;
                } else if (lit) {
                    RS_lightsUseGlobal();
                    lit = false;
                }
                RS_miniPartDraw(&queued->part, matrix, 255, 3, queued->brightness, queued->normal_scale);
                if (queued->raises_textures && queued->part.instance->materials->flags & MATERIALS_TEXTURE_COUNT) {
                    Sphere *own_sphere = queued->part.instance->model_meshes->data->sphere;

                    if (RS_isViewDrawn()) {
                        const float (*projection)[4] = current_view->camera->projection;
                        float z = matrix[2][0] * own_sphere->center.u.values[0] + matrix[2][1] * own_sphere->center.u.values[1]
                            + matrix[2][2] * own_sphere->center.u.values[2] + matrix[2][3];
                        float scale = 1.0f / (projection[3][2] * z + projection[3][3]);

                        RS_modelRaiseTexturePriorities(texture_priorities, queued->part.instance->materials,
                                                       RS_abs(own_sphere->radius * 1.333f * 2.0f * scale));
                    }
                }
            }
        }
    }
    shading_state->bump_scale = 1.0f;
    RS_gfxSetBumpScale(0, 1.0f);
}

// Draws the second lists of the queue of mini instances (those that RS_miniQueueAddFaded adds), one kind after another.
void RS_miniQueueDrawFaded(float bump_scale)
{
    if (!mini_queue.kind_count)
        return;

    bool lit = true;

    RS_materialPrepareDraw(0);
    shading_state->bump_scale = bump_scale;
    RS_miniPartsStartDraw();

    QueuedPart **first = mini_queue.second_first;

    for (unsigned char second = 0; second < 2; second++) {
        int is_second = second == 1 ? 1 : 0;

        for (int kind = 0; kind < (int)mini_queue.kind_count; kind++) {
            QueuedPart *queued = *first++;

            if (!queued)
                continue;
            RS_miniPartsSetupMaterial(&mini_queue.kinds[kind], 1, is_second);
            for (; queued; queued = queued->next) {
                Matrix34 &matrix = mini_queue.matrices[queued->instance];
                Sphere *sphere = &mini_queue.spheres[queued->instance];

                if (sphere->radius > 0.0f) {
                    RS_lightsUseForSphere(&sphere->center, 0, sphere->radius);
                    lit = true;
                } else if (lit) {
                    RS_lightsUseGlobal();
                    lit = false;
                }
                RS_miniPartDraw(&queued->part, matrix, queued->alpha, queued->depth_function, queued->brightness, queued->normal_scale);
            }
        }
    }
    shading_state->bump_scale = 1.0f;
    RS_gfxSetBumpScale(0, 1.0f);
}

// Adds a mini instance to the queue: each of its parts goes to the end of the list of its kind.
//
// second: whether to draw the second meshes. sphere: in the world, or 0.
void RS_miniQueueAdd(const MiniInstanceKinds *kinds, MiniInstance *instance, Matrix34 matrix, int second, unsigned char raises_textures,
    unsigned char brightness, const Sphere *sphere, float normal_scale)
{
    if (mini_queue.instance_count >= mini_queue.max_instances)
        return;

    mini_queue.material_flags |= instance->materials->flags;
    __builtin_memcpy(mini_queue.matrices[mini_queue.instance_count], matrix, sizeof(Matrix34));
    if (sphere) {
        mini_queue.spheres[mini_queue.instance_count++] = *sphere;
    } else {
        Sphere *own_sphere = RS_miniInstanceGetLocalSphere(instance);

        PSMTXMultVec(&mini_queue.spheres[mini_queue.instance_count].center, matrix, &own_sphere->center);
        mini_queue.spheres[mini_queue.instance_count++].radius = own_sphere->radius;
    }

    MiniInstancePart part;
    MiniInstancePart next;

    RS_miniInstanceFirstPart(instance, &part, 0);

    int first_kind = second ? mini_queue.kind_count : 0;

    for (int i = 0; i < kinds->count; i++) {
        if (mini_queue.part_count >= mini_queue.max_parts)
            return;

        QueuedPart *queued = &mini_queue.parts[mini_queue.part_count++];

        queued->next = 0;
        queued->instance = mini_queue.instance_count - 1;
        queued->normal_scale = (unsigned char)(normal_scale * 255.0f);
        queued->brightness = brightness;
        queued->raises_textures = raises_textures;
        queued->part = part;

        int kind = kinds->kinds[i] + first_kind;

        if (!mini_queue.first[kind])
            mini_queue.first[kind] = queued;
        else
            mini_queue.last[kind]->next = queued;
        mini_queue.last[kind] = queued;
        RS_miniInstanceNextPart(instance, &next, &part);
        part = next;
    }
}

// Adds a mini instance to the queue: each of its parts goes to the start of the second list of its kind.
//
// second: whether to draw the second meshes. sphere: in the world, or 0.
void RS_miniQueueAddFaded(const MiniInstanceKinds *kinds, MiniInstance *instance, Matrix34 matrix, int second, unsigned char alpha,
    unsigned char depth_function, unsigned char brightness, const Sphere *sphere, float normal_scale)
{
    if (mini_queue.instance_count >= mini_queue.max_instances)
        return;

    __builtin_memcpy(mini_queue.matrices[mini_queue.instance_count], matrix, sizeof(Matrix34));
    if (sphere) {
        mini_queue.spheres[mini_queue.instance_count++] = *sphere;
    } else {
        Sphere *own_sphere = RS_miniInstanceGetLocalSphere(instance);

        PSMTXMultVec(&mini_queue.spheres[mini_queue.instance_count].center, matrix, &own_sphere->center);
        mini_queue.spheres[mini_queue.instance_count++].radius = own_sphere->radius;
    }

    MiniInstancePart part;
    MiniInstancePart next;

    RS_miniInstanceFirstPart(instance, &part, 0);

    int first_kind = second ? mini_queue.kind_count : 0;

    for (int i = 0; i < kinds->count; i++) {
        if (mini_queue.part_count >= mini_queue.max_parts)
            return;

        QueuedPart *queued = &mini_queue.parts[mini_queue.part_count++];

        queued->instance = mini_queue.instance_count - 1;
        queued->normal_scale = (unsigned char)(normal_scale * 255.0f);
        queued->alpha = alpha;
        queued->brightness = brightness;
        queued->depth_function = depth_function;
        queued->part = part;

        int kind = kinds->kinds[i] + first_kind;

        queued->next = mini_queue.second_first[kind];
        mini_queue.second_first[kind] = queued;
        RS_miniInstanceNextPart(instance, &next, &part);
        part = next;
    }
}

// Finds out which kinds of the queue a mini instance's parts are, and adds those that the queue doesn't have yet.
void RS_miniQueueFindKinds(MiniInstanceKinds *result, MiniInstance *instance)
{
    MiniInstancePart part;
    MiniInstancePart next;

    RS_miniInstanceFirstPart(instance, &part, 1);
    result->count = 0;
    if (RS_miniInstanceFirstPart(instance, &part, 0)) {
        while (1) {
            unsigned int kind;

            for (kind = 0; kind < mini_queue.kind_count; kind++)
                if (RS_miniInstancePartsMatch(&part, &mini_queue.kinds[kind]))
                    break;
            if (kind == mini_queue.kind_count) {
                mini_queue.kinds[kind] = part;
                mini_queue.kind_count = kind + 1;
            }
            result->kinds[result->count++] = kind;
            if (!RS_miniInstanceNextPart(instance, &next, &part))
                break;
            part = next;
        }
    }
}

// Makes the queue of mini instances: how many parts and how many instances fit in it.
void RS_miniQueueCreate(unsigned int parts, unsigned int instances)
{
    mini_queue.max_parts = parts;
    mini_queue.max_instances = instances;
    mini_queue.kind_count = 0;

    unsigned int size = mini_queue.max_instances * (sizeof(Matrix34) + sizeof(Sphere));

    mini_queue.parts = (QueuedPart *)RS_memAlloc(mini_queue.max_parts * sizeof(QueuedPart), 0);
    mini_queue.matrices = (Matrix34 *)RS_memAlloc(size, 0);
    // the spheres are in the same block, behind the last matrix
    mini_queue.spheres = (Sphere *)&mini_queue.matrices[mini_queue.max_instances];
    mini_queue.first = (QueuedPart **)RS_memAlloc(3 * 2 * MAX_QUEUE_KINDS * sizeof(QueuedPart *), 0);
    mini_queue.last = mini_queue.first + 2 * MAX_QUEUE_KINDS;
    mini_queue.second_first = mini_queue.last + 2 * MAX_QUEUE_KINDS;
    mini_queue.kinds = (MiniInstancePart *)RS_memAlloc(MAX_QUEUE_KINDS * sizeof(MiniInstancePart), 0);
    has_mini_queue = 1;
}

// The mini instance that an object's model_handle stands for, or 0: the numbers of other models are odd.
MiniInstance *RS_miniInstanceGet(int model_handle)
{
    while (model_handle) {
        if (model_handle & 1)
            break;
        return (MiniInstance *)model_handle;
    }
    return 0;
}

// Makes what the models need for one level: the queue of mini instances, the ModelShades and the ModelPictures.
void RS_modelsStartLevel(const ModelSettings *settings)
{
    if (settings->queue_parts)
        RS_miniQueueCreate(settings->queue_parts, settings->queue_instances);
    model_manager.shades = RS_modelShadesCreate(settings->first_shade_count, settings->first_shade_size, settings->second_shade_count,
        settings->second_shade_size, settings->unk_10 != 0);
    if (settings->first_picture_count)
        model_manager.pictures = RS_modelPicturesCreate(settings->first_picture_count, settings->first_picture_size,
            settings->second_picture_count, settings->second_picture_size);
}

// Frees what the models have for one level only: the values of their parts, the queue of mini instances, the
// ModelPictures and the ModelShades.
void RS_modelsEndLevel()
{
    for (Model *model = model_manager.first; model; model = model->next) {
        if (model->parts) {
            RS_memFree(model->parts);
            model->parts = 0;
        }
    }
    RS_miniQueueDestroy();
    RS_modelPicturesDestroy(model_manager.pictures);
    RS_modelShadesDestroy(model_manager.shades);
    model_manager.pictures = 0;
    model_manager.shades = 0;
}

// Returns whether a model with this name is loaded.
bool RS_modelIsLoaded(const char *name)
{
    return RS_findModel(name) != 0;
}

// Gives some of the parts that a model instance's model has. Always returns 1.
int RS_modelInstanceGetParts(int model_handle, ModelParts *parts)
{
    if (model_handle && (model_handle & 1) == 0) {
        MiniInstance *instance = (MiniInstance *)model_handle;

        parts->node_data = instance->node_data;
        parts->mesh_data = instance->meshes.data;
        parts->materials = 0;
        parts->shapes = instance->shapes;
        parts->named_nodes = instance->named_nodes;
    } else {
        ModelInstance *instance = RS_modelInstance(model_handle);

        parts->node_data = instance->model->node_data;
        parts->mesh_data = instance->model->mesh_data;
        parts->materials = instance->model->materials;
        parts->shapes = instance->model->shapes;
        parts->named_nodes = instance->model->named_nodes;
    }
    return 1;
}

// Returns the meshes of the model with this name, or 0.
ModelMeshes *RS_modelGetMeshes(const char *name)
{
    Model *model = RS_findModel(name);

    return model ? &model->meshes : 0;
}

// Returns the materials of the model with this name, or 0.
MaterialList *RS_modelGetMaterials(const char *name)
{
    Model *model = RS_findModel(name);

    return model ? model->materials : 0;
}

// Frees the model with this name, if nothing uses it. Returns whether it did.
//
// restore_file: see RS_modelRemoveIfUnused.
bool RS_modelRemoveByName(const char *name, int restore_file)
{
    Model *model = RS_findModel(name);

    if (model && RS_modelRemoveIfUnused(model, restore_file))
        return true;
    return false;
}

// Returns the index of a locator in a model instance's model, or -1 if there is none with that name.
int RS_modelInstanceFindLocator(int model_handle, const char *name)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        NamedNode node;

        if (RS_modelFindNamedNode(&node, instance->model->named_nodes, node_group_names[NODE_LOCATOR_MATRIX], name))
            return node.index;
    }
    return -1;
}

// Finds a named node of a model instance's model. Returns whether it exists; the index is 0 if not.
int RS_modelInstanceFindNode(int *index, int model_handle, const char *name, int group)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        NamedNode node;

        if (RS_modelFindNamedNode(&node, instance->model->named_nodes, node_group_names[group], name)) {
            *index = node.index;
            return 1;
        }
    }
    *index = 0;
    return 0;
}

// Frees what a model instance keeps in impostor.
void RS_modelInstanceFreeImpostor(int model_handle)
{
    if (model_handle && (model_handle & 1) == 0)
        return;

    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance->impostor) {
        RS_impostorFree(instance->impostor);
        instance->impostor = 0;
    }
}

// Makes what a model instance keeps in impostor, if it is not there yet.
void RS_modelInstanceMakeImpostor(int model_handle)
{
    if (model_handle && (model_handle & 1) == 0)
        return;

    ModelInstance *instance = RS_modelInstance(model_handle);

    if (!instance->impostor)
        instance->impostor = RS_impostorCreate(&instance->animation, instance->model);
}

// Sets counter_scale of a model instance, which makes it larger far away than near the camera. A mini instance has none.
void RS_modelInstanceSetCounterScale(int model_handle, float scale)
{
    if (model_handle && (model_handle & 1) == 0)
        return;

    RS_modelInstance(model_handle)->counter_scale = scale;
}

// Returns whether there is such a model instance. A mini instance is one if its block of memory is small enough.
int RS_modelInstanceExists(int model_handle)
{
    if (model_handle && (model_handle & 1) == 0)
        return RS_memGetSize((void *)model_handle) < 684;
    return RS_modelInstance(model_handle) != 0;
}

// Whether what an object holds in model_handle is a mini instance: those are addresses, while the numbers of other models are odd.
int RS_modelInstanceIsMini(int model_handle)
{
    int is_mini = 0;

    if (model_handle)
        is_mini = model_handle % 2 == 0;
    return is_mini;
}

// Sets by how much a model instance seems farther away when its level of detail is chosen. Returns the old value, or 0 if there is no instance.
float RS_modelInstanceSetDetailBias(int model_handle, float bias)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        AnimState *animation = &instance->animation;
        float old = animation->detail_bias;

        animation->detail_bias = bias;
        return old;
    }
    return 0.0f;
}

// Sets some flags of a model instance and clears others. A flag in both is set.
void RS_modelInstanceChangeFlags(int model_handle, int set, int clear)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance)
        instance->flags = (instance->flags & ~clear) | set;
}

// Sets all flags of a model instance.
void RS_modelInstanceSetFlags(int model_handle, int flags)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance)
        instance->flags = flags;
}

// Sets the color of a model instance.
void RS_modelInstanceSetColor(int model_handle, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    if (model_handle && (model_handle & 1) == 0) {
        Color color;

        color.r = r;
        color.g = g;
        color.b = b;
        color.a = a;
        ((MiniInstance *)model_handle)->color = color;
    } else {
        ModelInstance *instance = RS_modelInstance(model_handle);

        instance->color.r = r;
        instance->color.g = g;
        instance->color.b = b;
        instance->color.a = a;
        instance->animation.color = instance->color;
    }
}

// Sets the color of a model instance, but not its opacity.
void RS_modelInstanceSetRgb(int model_handle, unsigned char red, unsigned char green, unsigned char blue)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        instance->color.r = red;
        instance->color.g = green;
        instance->color.b = blue;
        instance->animation.color = instance->color;
    }
}

// Sets the opacity of a model instance: the alpha of its color.
void RS_modelInstanceSetOpacity(int model_handle, unsigned char opacity)
{
    if (model_handle && (model_handle & 1) == 0) {
        ((MiniInstance *)model_handle)->color.a = opacity;
    } else {
        ModelInstance *instance = RS_modelInstance(model_handle);

        instance->color.a = opacity;
        instance->animation.color.a = opacity;
    }
}

// Returns the materials of a model instance.
MaterialList *RS_modelInstanceGetMaterials(int model_handle)
{
    if (model_handle && (model_handle & 1) == 0)
        return ((MiniInstance *)model_handle)->materials;
    return RS_modelInstance(model_handle)->animation.materials;
}

// Finds a material of a model instance by its name.
Material *RS_modelInstanceFindMaterial(int model_handle, const char *name)
{
    MaterialList *materials;

    if (model_handle && (model_handle & 1) == 0)
        materials = ((MiniInstance *)model_handle)->materials;
    else
        materials = RS_modelInstance(model_handle)->animation.materials;
    if (!materials)
        return 0;
    return RS_materialFindByName(materials, name);
}

// Makes a range play all of a clip, and gets the clip ready if it is not yet. Returns whether there is such a model instance.
int RS_modelInstancePrepareClip(int model_handle, AnimClip *clip, AnimRange *range)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        range->clip = clip;
        if (!clip->RS_hasAddresses()) {
            RS_animClipPrepare(clip, &range->first_frame, &range->last_frame);
        } else {
            range->first_frame = clip->first_frame;
            range->last_frame = clip->last_frame;
        }
        return 1;
    }
    return 0;
}

// Makes a range play all of a clip. Returns whether there is such a model instance.
int RS_modelInstanceGetClipRange(int model_handle, AnimClip *clip, AnimRange *range)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        range->first_frame = clip->first_frame;
        range->last_frame = clip->last_frame;
        return 1;
    }
    return 0;
}

// Works out how fast a clip moves the model: its distance times a scale (callers pass 1 / its length).
int RS_modelInstanceGetClipVelocity(int model_handle, AnimClip *clip, Vec3 *velocity, float scale)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        ClipMotion *motion = clip->motion;

        if (motion) {
            velocity->u.values[0] = motion->distance.u.values[0] * scale;
            velocity->u.values[1] = motion->distance.u.values[1] * scale;
            velocity->u.values[2] = motion->distance.u.values[2] * scale;
        } else {
            velocity->RS_set(0.0f, 0.0f, 0.0f);
        }
        return 1;
    }
    return 0;
}

// Starts a range's clip on a track of a model instance's animation.
int RS_modelInstanceStartClip(int model_handle, AnimRange *range, int track)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animStartTrack(&instance->animation, track, range->clip, 1.0f, instance->values[track]);
        RS_animSetTrackToRest(&instance->animation, track);
        return 1;
    }
    return 0;
}

// Stops a track of a model instance's animation. Returns whether there is such an instance.
int RS_modelInstanceStopTrack(int model_handle, int track)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animStopTrack(&instance->animation, track );
        return 1;
    }
    return 0;
}

}

// Sets how much a track of a model instance's animation counts. Returns whether there is such an instance.
int RS_modelInstanceSetTrackWeight(int model_handle, int track , float value)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animSetTrackWeight(&instance->animation, track , value);
        return 1;
    }
    return 0;
}

// Sets how much each part of a model instance counts in a track of its animation: see RS_animSetTrackPartWeights. Returns whether there is one.
int RS_modelInstanceSetTrackNodeWeights(int model_handle, float *weights, int has_inverse_weights, int track)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animSetTrackPartWeights(&instance->animation, track, weights, has_inverse_weights);
        return 1;
    }
    return 0;
}

// Sets the order in which a model instance's animation goes through its tracks.
int RS_modelInstanceSetTrackOrder(int model_handle, unsigned char *track_order)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animSetTrackOrder(&instance->animation, track_order);
        return 1;
    }
    return 0;
}

// Sets the frame of a track of a model instance's animation. Returns whether there is such an instance.
int RS_modelInstanceSetTrackFrame(int model_handle, int track , float value)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animUpdateTrack(&instance->animation, track , value);
        return 1;
    }
    return 0;
}

// Returns whether a model instance's model has a part.
int RS_modelInstanceHasPart(int model_handle, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (!instance || part < 0 || part >= instance->model->part_count)
        return 0;

    ModelPart *parts = instance->model->parts;

    unsigned int type = parts[part].type;

    return type == 1 && parts[part].value != -1;
}

// Returns the value of one of a model's moving parts.
float RS_modelInstanceGetPartValue(int model_handle, int part, int track)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    return RS_animGetTrackValue(&instance->animation, track, instance->model->parts[part].offset);
}

// Sets the value of one of a model's moving parts.
void RS_modelInstanceSetPartValue(int model_handle, int part, float value, int track)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    RS_animSetTrackValue(&instance->animation, track, instance->model->parts[part].offset, value);
}

// Sets the value (three numbers) of a part of a model instance on a track.
void RS_modelInstanceSetPartVector(int model_handle, int part, const Vec3 *value, int track)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    RS_animSetTrackVector(&instance->animation, track, instance->model->parts[part].offset, value);
}

// Returns where a part of a model instance's model has its value, or -1 if there is no such instance.
int RS_modelNamedNode(int model_handle, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (!instance)
        return -1;
    return instance->model->parts[part].offset;
}

// Returns the place of a name in a list that a model instance's model has, or -1 if it isn't there.
int RS_modelInstanceFindName(int model_handle, const char *name)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        if (!instance->model->node_names)
            return -1;
        for (int i = 0; instance->model->node_names[i].name; i++) {
            if (RS_stringCompareNoCase(name, instance->model->node_names[i].name) == 0)
                return i;
        }
    }
    return -1;
}

// Constructor: prepares a search for the named nodes of a model instance. RS_modelNodeSearchStart starts it.
ModelNodeSearch::ModelNodeSearch()
{
    search = new NamedNodeSearch;
    name = 0;
    group_name = 0;
    index = 0;
}

// ModelNodeSearch's destructor.
ModelNodeSearch::~ModelNodeSearch()
{
    delete search;
}

// Starts a search for the named nodes of a model instance's model, in one group or (NODE_GROUPS) in all of them. Returns whether there is one.
int RS_modelNodeSearchStart(ModelNodeSearch *result, int model_handle, int group)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        NamedNodes *nodes = instance->model->named_nodes;

        if (nodes) {
            NamedNodeSearch *search = result->search;
            const char *group_name;

            if (group == NODE_GROUPS)
                group_name = 0;
            else
                group_name = node_group_names[group];

            int found = RS_modelStartNodeSearch(search, nodes, group_name);

            if (found) {
                result->name = search->name;
                result->group_name = search->group_name;
                result->index = search->node.index;
            } else {
                result->name = 0;
                result->group_name = 0;
                result->index = 0;
            }
            return found;
        }
    }
    return 0;
}

// Goes on with the search that RS_modelNodeSearchStart started. Returns whether there is another node; at the end the names and the index are 0.
int RS_modelNodeSearchNext(ModelNodeSearch *result)
{
    NamedNodeSearch *search = result->search;

    int found = RS_modelNextNamedNode(search);

    if (found) {
        result->name = search->name;
        result->group_name = search->group_name;
        result->index = search->node.index;
    } else {
        result->name = 0;
        result->group_name = 0;
        result->index = 0;
    }
    return found;
}

// Gives the matrix of a part of a model instance. The result may be the transform itself.
void RS_modelGetNodeMatrix(Matrix34 result, int model_handle, Matrix34 transform, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (transform != result) {
        RS_animGetPartMatrix(&instance->animation, result, transform, part);
    } else {
        Matrix34 matrix;

        RS_animGetPartMatrix(&instance->animation, matrix, transform, part);
        RS_memCopy(result, matrix, sizeof(matrix));
    }
}

// Gives the matrix of a part of a model instance without its scale. The result may be the transform itself.
void RS_modelInstanceGetPartMatrix(Matrix34 result, int model_handle, Matrix34 transform, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    int value = instance->model->parts[part].value;

    if (transform != result) {
        RS_animGetPartMatrix(&instance->animation, result, transform, value);
        RS_mtxRemoveScale(result, result);
    } else {
        Matrix34 matrix;

        RS_animGetPartMatrix(&instance->animation, matrix, transform, value);
        RS_mtxRemoveScale(result, matrix);
    }
}

// Gives the transform of a part of a model instance, not moving. The transform it is applied to may have a scale.
void RS_modelGetNodeTransform(Transform *result, int model_handle, const Transform *transform, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    int value = instance->model->parts[part].value;
    Matrix34 matrix;
    Matrix34 scaled;

    Mtx43ToMtxScaled(transform, scaled);
    RS_animGetPartMatrix(&instance->animation, matrix, scaled, value);
    RS_transformFromMtx(result, matrix);
    result->velocity.RS_set(0.0f, 0.0f, 0.0f);
    result->speed = 0.0f;
}

// Gives the transform of a part of a model instance, not moving.
void RS_modelInstanceGetPartTransform(Transform *result, int model_handle, Matrix34 transform, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    Matrix34 matrix;

    RS_animGetPartMatrix(&instance->animation, matrix, transform, instance->model->parts[part].value);
    RS_transformFromMtx(result, matrix);
    result->velocity.RS_set(0.0f, 0.0f, 0.0f);
    result->speed = 0.0f;
}

// The same as RS_modelInstanceGetPartMatrix.
static inline void RS_getPartMatrix(Matrix34 result, int model_handle, Matrix34 transform, int part)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    int value = instance->model->parts[part].value;

    if (transform != result) {
        RS_animGetPartMatrix(&instance->animation, result, transform, value);
        RS_mtxRemoveScale(result, result);
    } else {
        Matrix34 matrix;

        RS_animGetPartMatrix(&instance->animation, matrix, transform, value);
        RS_mtxRemoveScale(result, matrix);
    }
}

// Gives the position of a part of a model instance. The transform it is applied to may have a scale.
void RS_modelGetNodePosition(Vec3 *result, int model_handle, const Transform *transform, int part)
{
    Matrix34 matrix;
    Matrix34 scaled;

    Mtx43ToMtxScaled(transform, scaled);
    RS_getPartMatrix(matrix, model_handle, scaled, part);
    result->RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
}

// Starts a frame for the models: clears counters.
void RS_modelsStartFrame(void)
{
    RS_modelShadesStartFrame();
    RS_modelPicturesStartFrame(model_manager.pictures);
    RS_meshDrawStartFrame();
}

// Takes over what the models need from the view that is drawn now.
void RS_modelsUseView(void)
{
    View *view = current_view;
    ViewCamera *camera = view->camera;

    model_manager.camera = camera;
    __builtin_memcpy(model_view_matrix, camera->view_matrix[0], sizeof(Matrix34));
    model_manager.far_distance = camera->far_distance;
    for (int i = 0; i < 3; i++)
        model_manager.anim_views[i] = view->anim_views[i];
}

// Does nothing. It is called after views were drawn.
void fn_7F227FAC()
{
}

// Draws the models that wait for their turn, and forgets them.
void RS_modelsDrawWaiting()
{
    RS_modelQueueDraw();
    RS_modelQueueClear();
}

// Works out the pose of a model instance's animation.
void RS_modelInstanceUpdatePose(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        RS_animUpdateNodeMatrices(&instance->animation);
        instance->is_sphere_valid = 0;
    }
}

// What an animation calls for each node while a model instance has a callback of its own (RS_modelInstanceSetNodeCallback sets both). There are four of them, one for
// each place in ModelInstance::node_callbacks.
int RS_modelInstanceBeforeNode(Matrix34 matrix, int node, Matrix34 *parent, void *context)
{
    ModelInstance *instance = (ModelInstance *)context;
    WObject *object = model_manager.callback_object;
    NodeCallbackInfo info;

    info.is_joint = 0;
    info.is_after = 0;
    info.matrix = matrix;
    info.node = node;
    info.parent = parent;
    info.value = model_manager.callback_value;
    info.user = instance->callback_user;

    int result;

    if (object)
        result = object->RS_changeNodeMatrix(&info);
    else
        result = instance->node_callbacks[0][0](&info);
    return result;
}

int RS_modelInstanceAfterNode(Matrix34 matrix, int node, Matrix34 *parent, void *context)
{
    ModelInstance *instance = (ModelInstance *)context;
    WObject *object = model_manager.callback_object;
    NodeCallbackInfo info;

    info.is_joint = 0;
    info.is_after = 1;
    info.matrix = matrix;
    info.node = node;
    info.parent = parent;
    info.value = model_manager.callback_value;
    info.user = instance->callback_user;

    int result;

    if (object)
        result = object->RS_changeNodeMatrix(&info);
    else
        result = instance->node_callbacks[0][1](&info);
    return result;
}

int RS_modelInstanceBeforeJoint(Matrix34 matrix, int node, Matrix34 *parent, void *context)
{
    ModelInstance *instance = (ModelInstance *)context;
    WObject *object = model_manager.callback_object;
    NodeCallbackInfo info;

    info.is_joint = 1;
    info.is_after = 0;
    info.matrix = matrix;
    info.node = node;
    info.parent = parent;
    info.value = model_manager.callback_value;
    info.user = instance->callback_user;

    int result;

    if (object)
        result = object->RS_changeNodeMatrix(&info);
    else
        result = instance->node_callbacks[1][0](&info);
    return result;
}

int RS_modelInstanceAfterJoint(Matrix34 matrix, int node, Matrix34 *parent, void *context)
{
    ModelInstance *instance = (ModelInstance *)context;
    WObject *object = model_manager.callback_object;
    NodeCallbackInfo info;

    info.is_joint = 1;
    info.is_after = 1;
    info.matrix = matrix;
    info.node = node;
    info.parent = parent;
    info.value = model_manager.callback_value;
    info.user = instance->callback_user;

    int result;

    if (object)
        result = object->RS_changeNodeMatrix(&info);
    else
        result = instance->node_callbacks[1][1](&info);
    return result;
}

// Returns in which views a model instance can be seen, one bit for each, or 0 for a mini instance.
int RS_modelInstanceGetVisibleViews(int model_handle)
{
    if (model_handle && (model_handle & 1) == 0)
        return 0;
    return RS_modelInstance(model_handle)->visible_views;
}

inline void RS_scale(float &result, float value, float scale)
{
    result = value * scale;
}

// Makes a matrix smaller, the more the nearer the camera is. Returns the scale.
float RS_mtxShrinkNearCamera(Matrix34 result, Matrix34 matrix, const Vec3 *position, float near_scale)
{
    float distance = RS_min(RS_vec3Distance(position, &model_manager.camera->position) / model_manager.far_distance, 1.0f);
    float scale = distance * (near_scale - 1.0f) + 1.0f;

    for (int column = 0; column < 3; column++) {
        RS_scale(result[0][column], matrix[0][column], scale);
        RS_scale(result[1][column], matrix[1][column], scale);
        RS_scale(result[2][column], matrix[2][column], scale);
    }
    result[0][3] = matrix[0][3];
    result[1][3] = matrix[1][3];
    result[2][3] = matrix[2][3];
    return scale;
}

// Whether a mini instance is only one batch that nothing is seen through (RS_miniInstanceHasOnlyOneBatch). 0 for the handle of any other model instance, which is an odd
// number.
int RS_miniInstanceIsOneBatch(MiniInstance *instance)
{
    if (instance && ((int)instance & 1) == 0)
        return RS_miniInstanceHasOnlyOneBatch(instance);
    return 0;
}

// What RS_modelInstanceDraw leaves out of the material, without the distance: DRAW_...
inline int RS_getDetailFlags(int flags)
{
    if (flags & MODEL_DRAW_BEST)
        return 0;
    return 12;
}

// Sets up the material of the first part of a mini instance, so that something else can be drawn with it. Does nothing for the handle of any other
// model instance, which is an odd number.
void RS_miniInstanceSetupMaterial(MiniInstance *instance, int flags)
{
    if (instance && ((int)instance & 1) == 0)
        RS_miniInstanceSetBatchMaterial(instance, RS_getDetailFlags(flags));
}

// Returns the shapes of a model instance, and which of them to use for what.
ModelShapes *RS_modelInstanceGetShapes(int model_handle, ModelShapeIndices **indices)
{
    if (model_handle && (model_handle & 1) == 0) {
        MiniInstance *mini = (MiniInstance *)model_handle;

        *indices = &mini->shape_indices;
        return mini->shapes;
    }

    ModelInstance *instance = RS_modelInstance(model_handle);

    *indices = &instance->model->shape_indices;
    return instance->model->shapes;
}

// Returns the matrix of a model instance's node, or copies it if there is a place for it.
Matrix34 *RS_modelInstanceGetNodeMatrix(int model_handle, int node, Matrix34 *result)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    Matrix34 *matrix = &instance->node_matrices[node];

    if (!result)
        return matrix;
    __builtin_memcpy(result, matrix, sizeof(Matrix34));
    return result;
}

// Returns the name of a model instance's model, for messages.
const char *RS_modelInstanceGetName(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance)
        return instance->model->name;
    if (model_handle && (model_handle & 1) == 0)
        return "(mini instance)";
    return "(no name)";
}

// Gives a list of up to max_count numbers from RS_animGetParentNodes, from the last to the first if reversed is set. Returns how many.
int RS_modelInstanceGetParentNodes(unsigned short *result, int max_count, int model_handle, int node, int reversed)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance) {
        unsigned short values[128];
        int found = 128;

        if (RS_animGetParentNodes(&instance->animation, values, &found, node)) {
            int count = max_count;

            if (count > found)
                count = found;
            if (reversed) {
                for (int i = 0; i < count; i++)
                    result[i] = values[count - i - 1];
            } else {
                for (int i = 0; i < count; i++)
                    result[i] = values[i];
            }
            return count;
        }
    }
    return 0;
}

// Returns the animation of a model instance, or 0.
AnimState *RS_modelInstanceGetAnimation(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance)
        return &instance->animation;
    return 0;
}

MiniInstance *RS_modelInstanceAsMini(int model_handle)
{
    while (model_handle) {
        if (model_handle & 1)
            break;
        return (MiniInstance *)model_handle;
    }
    return 0;
}

// Gives the sphere around a model instance with a transform, which is worked out once. The result may be 0.
Sphere *RS_modelInstanceGetSphere(Matrix34 matrix, ModelInstance *instance, Sphere *result)
{
    return instance->RS_getSphere(matrix, result);
}

// Copies the sphere around a mini instance's model to a place of the instance's own, where the caller may change it.
Sphere *RS_miniInstanceGetSphere(int mini_instance)
{
    MiniInstance *instance = (MiniInstance *)mini_instance;

    instance->own_sphere.center = instance->sphere->center;
    instance->own_sphere.radius = instance->sphere->radius;
    return &instance->own_sphere;
}

// Gives the bounding box of a model instance.
void RS_modelInstanceGetBox(int model_handle, BoundingBox *result)
{
    BoundingBox *box;

    if (model_handle && (model_handle & 1) == 0)
        box = RS_miniInstanceGetBox((MiniInstance *)model_handle);
    else
        box = RS_animGetBox(&RS_modelInstance(model_handle)->animation);
    result->minimum = box->minimum;
    result->maximum = box->maximum;
}

void RS_modelInstanceForgetSphere(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    if (instance)
        instance->is_sphere_valid = 0;
}

// Makes all places for model extensions free, when the model manager is made.
int RS_modelExtensionsClear(void)
{
    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++)
        model_extensions[i].create = 0;
    return 1;
}

// Adds a model extension. Returns its place, or -1 if all are taken.
int RS_modelExtensionAdd(ModelCreate create, ModelDestroy destroy, ModelCreateInstance create_instance, ModelDestroyInstance destroy_instance,
    ModelBeforeDraw before_draw, ModelDraw draw)
{
    for (int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        if (!model_extensions[i].create && !model_extensions[i].destroy && !model_extensions[i].create_instance
            && !model_extensions[i].destroy_instance && !model_extensions[i].before_draw && !model_extensions[i].draw) {
            model_extensions[i].create = create;
            model_extensions[i].destroy = destroy;
            model_extensions[i].create_instance = create_instance;
            model_extensions[i].destroy_instance = destroy_instance;
            model_extensions[i].before_draw = before_draw;
            model_extensions[i].draw = draw;
            return i;
        }
    }
    return -1;
}

// Whether any model extension made something for the model.
int RS_modelHasExtensionData(Model *model)
{
    for (int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        if (model->extensions[i])
            return 1;
    }
    return 0;
}

// Lets every model extension make its data for a new model.
void RS_modelExtensionsLoad(Model *model)
{
    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        if (model_extensions[i].create)
            model->extensions[i] = model_extensions[i].create(model);
        else
            model->extensions[i] = 0;
    }
}

// Lets every model extension free its data of a model.
void RS_modelExtensionsFree(Model *model)
{
    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        void *model_data = model->extensions[i];

        if (model_data && model_extensions[i].destroy)
            model_extensions[i].destroy(model_data);
    }
}

// Lets the model extensions make their data for a new instance.
void RS_instanceExtensionsLoad(ModelInstance *instance)
{
    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        void *model_data = instance->model->extensions[i];

        if (model_data && model_extensions[i].create_instance)
            instance->extensions[i] = model_extensions[i].create_instance(model_data, instance);
    }
}

// Lets the model extensions free their data of an instance.
void RS_instanceExtensionsFree(ModelInstance *instance)
{
    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        void *model_data = instance->model->extensions[i];

        if (model_data && model_extensions[i].destroy_instance)
            model_extensions[i].destroy_instance(model_data, instance->extensions[i], instance);
    }
}

// Asks the extensions of a model instance whether it is to be drawn.
bool RS_instanceExtensionsAskDraw(ModelInstance *instance, Matrix34 matrix, int mode, void *user)
{
    bool hidden = false;

    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        void *model_data = instance->model->extensions[i];

        if (model_data && model_extensions[i].before_draw)
            hidden |= !model_extensions[i].before_draw(model_data, instance->extensions[i], instance, matrix, mode, user);
    }
    return !hidden;
}

// Lets the extensions of a model instance draw.
void RS_instanceExtensionsDraw(ModelInstance *instance, Matrix34 matrix, int mode, void *user)
{
    for (unsigned int i = 0; i < MAX_MODEL_EXTENSIONS; i++) {
        void *model_data = instance->model->extensions[i];

        if (model_data && model_extensions[i].draw)
            model_extensions[i].draw(model_data, instance->extensions[i], instance, matrix, mode, user);
    }
}

// Makes the ModelPictures of a level: how many of the first set and their size, then the second set.
ModelPictures *RS_modelPicturesCreate(unsigned int first_count, unsigned short first_size, unsigned int second_count, unsigned short second_size)
{
    ModelPictures *pictures = (ModelPictures *)RS_memAlloc(sizeof(ModelPictures), 0);

    for (unsigned int i = 0; i < first_count; i++)
        pictures->first[i] = RS_modelReflectionCreate(first_size, 0);
    for (unsigned int i = 0; i < second_count; i++)
        pictures->second[i] = RS_modelReflectionCreate(second_size, 0);
    pictures->first_count = first_count;
    pictures->second_count = second_count;
    pictures->first_used = 0;
    pictures->second_used = 0;
    return pictures;
}

// Frees the ModelPictures of a level.
void RS_modelPicturesDestroy(ModelPictures *pictures)
{
    unsigned int i;

    if (pictures) {
        for (i = 0; i < pictures->first_count; i++)
            RS_modelReflectionFree(pictures->first[i]);
        for (i = 0; i < pictures->second_count; i++)
            RS_modelReflectionFree(pictures->second[i]);
        RS_memFree(pictures);
    }
}

// Starts a frame for the ModelPictures: nothing is in use.
void RS_modelPicturesStartFrame(ModelPictures *pictures)
{
    if (pictures) {
        pictures->user_count = 0;
        pictures->second_used = 0;
        pictures->first_used = 0;
    }
}

// Remembers that a model instance is drawn with a ModelPicture in the view that is drawn now.
void RS_modelPictureUse(ModelInstance *instance, Matrix34 matrix, Sphere *sphere, float radius, const Vec3 *place, float place_radius,
    const Vec3 *direction, int is_partly_under, float opacity, float distance, const Vec3 *mirrored_camera)
{
    ModelPictures *pictures = model_manager.pictures;

    if (pictures->user_count < 64) {
        ModelPictureUser *user = &pictures->users[pictures->user_count++];

        int view = current_view_number;
        user->instance = instance;
        user->view = view;
        __builtin_memcpy(user->matrix, matrix, sizeof(Matrix34));
        user->sphere = sphere;
        user->radius = radius;
        user->place = *place;
        user->direction = *direction;
        user->place_radius = place_radius;
        user->opacity = opacity;
        user->distance = distance;
        user->is_partly_under = is_partly_under;
        user->mirrored_camera = *mirrored_camera;
    }
}

// Works out with how much detail a model is drawn: a bit for each thing that can be left out at this distance from the
// camera. Models with a large radius keep their detail for longer.
int RS_modelGetDetailFlags(float distance, float radius)
{
    float size = RS_clamp(radius, 1.0f, 1500.0f);
    float near_distance = RS_clamp(size * 35.0f, 10.0f, 1000000000.0f);
    float middle_distance = RS_clamp(size * 75.0f, 20.0f, 1000000000.0f);
    float far_distance = RS_clamp(size * 150.0f, 150.0f, 1000000000.0f);
    int flags;

    distance -= radius;
    flags = distance > near_distance * 0.2f ? DRAW_WITHOUT_COLOR_BUMPS : 0;
    if (distance > near_distance)
        flags |= DRAW_WITHOUT_LIGHT_BUMPS | DRAW_WITHOUT_BUMPS;
    if (distance > middle_distance)
        flags |= DRAW_WITHOUT_REFLECTION;
    if (distance > far_distance)
        flags |= DRAW_WITHOUT_SHINE_MAPS | DRAW_WITHOUT_SHINE_AND_REFLECTION;
    return flags;
}

// Gives a model instance the display list of its model, which is made for the first one that wants it.
void RS_modelInstanceUseDisplayList(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);
    Model *model = instance->model;

    if (!model->display_list)
        model->display_list = RS_wireframeCreate(model->shapes, model);
    instance->display_list = model->display_list;
    model->display_list_users++;
}

// Takes the display list from a model instance, and frees it if no other instance uses it.
void RS_modelInstanceDropDisplayList(int model_handle)
{
    ModelInstance *instance = RS_modelInstance(model_handle);

    instance->model->display_list_users--;
    if (instance->model->display_list_users == 0) {
        RS_wireframeFree(instance->display_list);
        instance->model->display_list = 0;
    }
    instance->display_list = 0;
}

// Empties the list of the wireframes that RS_wireframesDrawLate draws at the end, and starts to fill it again.
void RS_wireframesClearLate()
{
    late_wireframe_count = 0;
    draws_wireframes_at_once = 0;
}

// Empties the queue of mini instances.
void RS_miniQueueClear()
{
    RS_memClear(mini_queue.first, mini_queue.kind_count * 2 * sizeof(QueuedPart *));
    RS_memClear(mini_queue.second_first, mini_queue.kind_count * 2 * sizeof(QueuedPart *));
    mini_queue.material_flags = 0;
    mini_queue.instance_count = 0;
    mini_queue.part_count = 0;
}

// Frees the queue of mini instances.
void RS_miniQueueDestroy()
{
    if (has_mini_queue) {
        RS_memFree(mini_queue.kinds);
        RS_memFree(mini_queue.first);
        RS_memFree(mini_queue.matrices);
        RS_memFree(mini_queue.parts);
        RS_memClear(&mini_queue, sizeof(mini_queue));
        has_mini_queue = 0;
    }
}

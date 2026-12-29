#include "effects/marks.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "models/mesh_draw.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "objects/cloth.h"
#include "objects/object_table.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/material_draw.h"
#include "weapons/laser.h"

extern "C" {

// Draws a mini instance: a model without nodes that move. What is transparent waits for the end of the view, unless INSTANCE_FLAG_AT_ONCE is set. A batch
// can have distances between which it is drawn; near these it is faded in and out.
void RS_miniInstanceDraw(MiniInstance *instance, Matrix34 matrix, int is_second, int flags, int detail, Sphere *sphere)
{
    float distance_squared = 0.0f;
    int skipped;
    unsigned char fog_mask;
    int has_distance = 0;
    int is_queued = 0;

    if (!instance->model_meshes->data->group_count)
        return;

    if (!(flags & INSTANCE_FLAG_AT_ONCE)) {
        if (is_second) {
            RS_modelQueueAddMini(instance, matrix, 1, flags, detail);
            return;
        }
        if (instance->color.a < 255) {
            if (instance->model_meshes->data->meshes)
                RS_modelQueueAddMini(instance, matrix, 0, flags, detail);
            if (instance->model_meshes->data->second_meshes)
                RS_modelQueueAddMini(instance, matrix, 1, flags, detail);
            return;
        }
        if (instance->model_meshes->data->second_meshes) {
            RS_modelQueueAddMini(instance, matrix, 1, flags, detail);
            is_queued = 1;
        }
    }

    ModelMesh *mesh = is_second ? instance->model_meshes->data->second_meshes : instance->model_meshes->data->meshes;
    if (!mesh)
        return;

    fog_mask = 0;
    Vec3 center;
    PSMTXMultVec(&center, matrix, &instance->model_meshes->data->sphere->center);
    if (!(flags & MESH_NO_MATERIAL)) {
        int material_flags = instance->materials->flags;

        if (material_flags & MATERIALS_TEXTURE_COUNT && RS_isViewDrawn()) {
            const float (*projection)[4] = current_view->camera->projection;
            float scale = RS_estimateInverse(projection[3][2] * center.u.values[2] + projection[3][3]);

            RS_modelRaiseTexturePriorities(texture_priorities, instance->materials,
                                           RS_abs(instance->model_meshes->data->sphere->radius * 1.333f * 2.0f * scale));
        }
        if (detail & DRAW_WITHOUT_LIGHT_MAPS)
            material_flags &= 0xffff & ~MATERIALS_ANY_BUMPS;
        if (detail & DRAW_WITHOUT_LIGHT_BUMPS && !(material_flags & MATERIALS_NO_LIGHT_BUMPS))
            material_flags &= 0xffff & ~MATERIALS_ANY_BUMPS;
        RS_materialPrepareDraw(material_flags);
        if (!(flags & MESH_NO_LIGHTS))
            RS_lightsUseForSphere(&center, 0, instance->model_meshes->data->sphere->radius);
        if (!(detail & DRAW_WITHOUT_FOG_LAYERS))
            fog_mask = RS_layeredFogObjectMask(flags >> 7 & 1, RS_heightInWorld(current_view->camera, center),
                                               instance->model_meshes->data->sphere->radius);
    }

    GXSetCurrentMtx(0);
    if (normal_scale_matrix && !(flags & MESH_PLAIN_NORMALS)) {
        Matrix34 normal_source;
        PSMTXConcat(normal_source, normal_scale_matrix, matrix);
        fn_8003BC20(matrix, normal_source, drawn_vertex_formats.normal_matrix);
    } else {
        fn_8003BB14(matrix, drawn_vertex_formats.normal_matrix);
    }
    if (instance->model_meshes->data->lod_group_count) {
        has_distance = 1;
        distance_squared = center.RS_lengthSquared();
    }

    Color color;
    color.r = instance->color.r;
    color.g = instance->color.g;
    color.b = instance->color.b;
    skipped = 0;
    if (flags & (MESH_ONLY_TANGENTS | MESH_ONLY_NORMALS | MESH_NORMALS_AND_TEXTURE | MESH_TANGENTS_AND_TEXTURE)) {
        if (flags & MESH_ONLY_TANGENTS) {
            skipped = SKIP_NORMALS | SKIP_TEXTURE | SKIP_COLORS;
        } else if (flags & MESH_ONLY_NORMALS) {
            skipped = SKIP_TANGENTS | SKIP_TEXTURE | SKIP_COLORS;
        } else if (flags & MESH_TANGENTS_AND_TEXTURE) {
            skipped = SKIP_NORMALS | SKIP_COLORS;
        } else {
            skipped = SKIP_TANGENTS | SKIP_COLORS;
        }
    } else if (!(instance->model_meshes->data->flags & MESHES_NEED_TANGENTS) && (detail & DRAW_SIMPLER_KINDS) == DRAW_SIMPLER_KINDS) {
        skipped = SKIP_TANGENTS | SKIP_COLORS;
    }

    int is_faded = 0;
    for (; mesh; mesh = mesh->next) {
        RS_vertexFormatsSet(&drawn_vertex_formats, mesh->formats, mesh->format_count, skipped);
        for (ModelMeshPart *part = mesh->first_part; part; part = part->next) {
            ModelMeshBatchList **batches = solid_batches;
            unsigned char *alphas = solid_batch_alphas;
            unsigned int count = 0;

            for (ModelMeshBatchList *list = part->batches; list; list = list->next) {
                ModelMeshBatch *batch = list->batch;

                if (!(flags & INSTANCE_FLAG_IN_VIEW)) {
                    Vec3 batch_center;
                    PSMTXMultVec(&batch_center, matrix, &batch->bounds->sphere.center);
                    if (!RS_viewContainsSphere(&batch_center, &current_view->camera->planes, batch->bounds->sphere.radius))
                        continue;
                    if (flags & MESH_IN_SPHERE) {
                        float reach = batch->bounds->sphere.radius + sphere->radius;
                        if (RS_vec3DistanceSquared(&batch_center, &sphere->center) > reach * reach)
                            continue;
                    }
                }

                if (!has_distance || batch->range == 0xffff) {
                    if (flags & MESH_ONLY_FADED)
                        continue;
                    batches[count] = list;
                    alphas[count] = instance->color.a;
                    count++;
                    if (instance->color.a < 255)
                        is_faded = 1;
                    continue;
                }

                const ModelMeshRange *range = &instance->model_meshes->data->lod_groups[batch->range];
                int nearest = batch->nearest;
                int farthest = batch->farthest;
                float from = nearest ? range->distances[nearest - 1] : 0.0f;
                float to = farthest != 255 ? range->distances[farthest - 1] : 1e15f;
                float fade_from = from * 0.92f;
                float fade_to = to * 1.08f;
                if (flags & MESH_FARTHEST_DETAIL) {
                    if (fade_to * fade_to < 1e15f)
                        continue;
                } else if (flags & MESH_NEAREST_DETAIL) {
                    if (fade_from * fade_from > 0.0f)
                        continue;
                }
                if (distance_squared < fade_from * fade_from || distance_squared > fade_to * fade_to)
                    continue;

                float distance = RS_estimateSqrt(distance_squared);
                unsigned char alpha;
                if (distance < from) {
                    alpha = (unsigned char)((float)instance->color.a * RS_clamp((distance - fade_from) / (from - fade_from), 0.0f, 1.0f));
                } else if (distance > to) {
                    alpha = (unsigned char)((float)instance->color.a * RS_clamp((fade_to - distance) / (fade_to - to), 0.0f, 1.0f));
                } else {
                    if (flags & MESH_ONLY_FADED)
                        continue;
                    alpha = instance->color.a;
                }
                if (alpha < 255) {
                    if (!is_second && !(flags & INSTANCE_FLAG_AT_ONCE)) {
                        if (!is_queued && instance->model_meshes->data->meshes) {
                            RS_modelQueueAddMini(instance, matrix, 0, flags | MESH_ONLY_FADED, detail);
                            is_queued = 1;
                        }
                        continue;
                    }
                    is_faded = 1;
                }
                alphas[count] = alpha;
                batches[count] = list;
                count++;
            }

            if (count) {
                int state = render_state->alpha_output;

                if (state && is_faded) {
                    RS_viewportSetWritesAlpha(current_view->viewport, 0);
                    RS_renderStateSetAlphaOutput(0);
                }
                RS_meshDrawBatches(&drawn_vertex_formats, solid_batches, solid_batch_alphas, count, color,
                                   &instance->materials->materials[part->material], 0, 0, 0, flags, 0, detail, 1, fog_mask, 0, 0.0f);
                if (is_faded && state) {
                    RS_viewportSetWritesAlpha(current_view->viewport, 1);
                    RS_renderStateSetAlphaOutput(state);
                }
            }
        }
    }
}

// Compares parts of two mini instances: the same vertex formats, both with or both without colors, and a material that
// looks the same. Then they are drawn together.
int RS_miniInstancePartsMatch(const MiniInstancePart *a, const MiniInstancePart *b)
{
    if (a->mesh != b->mesh) {
        if (a->mesh->format_count != b->mesh->format_count)
            return 0;
        for (unsigned int i = 0; i < a->mesh->format_count; i++)
            if (a->mesh->formats[i] != b->mesh->formats[i])
                return 0;
    }
    if (a->part != b->part) {
        if (a->RS_hasColors() != b->RS_hasColors())
            return 0;
        if (!RS_materialsLookAlike(a->RS_getMaterial(), b->RS_getMaterial()))
            return 0;
    }
    return 1;
}

// Tells whether a model is simple enough for a MiniInstance: no joints, only one matrix and one group of meshes.
bool RS_modelCanBeMini(ModelNodes *nodes, ModelMeshes *meshes)
{
    if (nodes->data->joint_count)
        return 0;
    if (meshes->data->matrix_count > 1 || meshes->data->group_count > 1)
        return 0;
    if (meshes->data->first_group.drawn_matrix_count)
        return 0;
    else
        return meshes->data->first_group.mixed_matrix_count == 0;
}

// Fills in a mini instance; it is opaque and white at first.
void RS_miniInstanceInit(MiniInstance *instance, ModelNodes *nodes, ModelMeshes *meshes, MaterialList *materials)
{
    instance->model_nodes = nodes;
    instance->model_meshes = meshes;
    instance->color.a = 255;
    instance->color.b = 255;
    instance->color.g = 255;
    instance->color.r = 255;
    instance->materials = materials;
}

// Returns the radius of the sphere around a mini instance, from the model's file.
float RS_miniInstanceGetRadius(MiniInstance *instance)
{
    return instance->model_meshes->data->sphere->radius;
}

// Returns the sphere around a mini instance, from the model's file.
Sphere *RS_miniInstanceGetLocalSphere(MiniInstance *instance)
{
    return instance->model_meshes->data->sphere;
}

// Returns the box around a mini instance that is turned as fits best, from the model's file.
OrientedBox *RS_miniInstanceGetTurnedBox(MiniInstance *instance)
{
    return instance->model_meshes->data->oriented_box;
}

// Returns the box around a mini instance, from the model's file.
BoundingBox *RS_miniInstanceGetBox(MiniInstance *instance)
{
    return instance->model_meshes->data->bounding_box;
}

// Finds the first part of a mini instance.
int RS_miniInstanceFirstPart(MiniInstance *instance, MiniInstancePart *result, int second)
{
    ModelMesh *mesh;

    if (second)
        mesh = instance->model_meshes->data->second_meshes;
    else
        mesh = instance->model_meshes->data->meshes;
    if (!mesh)
        return 0;
    result->instance = instance;
    result->mesh = mesh;
    result->part = mesh->first_part;
    return 1;
}

// Finds the part of a mini instance that comes after another one: in the same mesh, or the first one of the next mesh.
int RS_miniInstanceNextPart(MiniInstance *instance, MiniInstancePart *result, const MiniInstancePart *part)
{
    if (!part->part->next) {
        result->mesh = part->mesh->next;
        if (!result->mesh)
            return 0;
        result->part = result->mesh->first_part;
    } else {
        result->part = part->part->next;
        result->mesh = part->mesh;
    }
    result->instance = instance;
    return 1;
}

// Starts the drawing of mini instances: all use the first matrix of the graphics chip.
void RS_miniPartsStartDraw()
{
    GXSetCurrentMtx(0);
}

// Gets ready to draw parts of mini instances with one mesh and one material: tells the graphics chip about both.
void RS_miniPartsSetupMaterial(const MiniInstancePart *kind, int is_transparent, int is_second)
{
    int draw_flags = 0;
    if (is_second)
        draw_flags = DRAW_SIMPLER_KINDS;
    mini_part_attributes = 0xffff;

    const ModelMesh *mesh = kind->mesh;
    RS_vertexFormatsSet(&drawn_vertex_formats, mesh->formats, mesh->format_count, is_second ? SKIP_TANGENTS | SKIP_COLORS : 0);

    Color color;
    color.r = color.g = color.b = 255;

    unsigned char alpha = 255;
    if (is_transparent)
        alpha = 0;
    color.a = alpha;
    mini_part_normal_scale = RS_materialSetupDraw(kind->RS_getMaterial(), &color, 0, 0, draw_flags, 0, 0.0f,
                                                  RS_layeredFogObjectMask(0, 0.0f, 1000000000.0f));
}

// Draws one part of a mini instance, after RS_miniPartsSetupMaterial. scale: how long its normals are, in 255ths.
void RS_miniPartDraw(const MiniInstancePart *part, Matrix34 matrix, int alpha, int depth_function, unsigned int brightness, int scale)
{
    float size = scale * (1.0f / 255.0f);

    RS_meshLoadMatrix(matrix, mini_part_normal_scale * size);
    RS_gfxSetDepth(depth_function, render_state->writes_depth ? 1 : 0);
    RS_constantColorSetAlpha(0, alpha);
    RS_constantColorSetAlpha(1, brightness * current_light_set->full_brightness >> 8);
    RS_gfxSetBumpScale(0, size);
    for (ModelMeshBatchList *list = part->part->batches; list; list = list->next) {
        ModelMeshBatch *batch = list->batch;

        if (mini_part_attributes != batch->attributes) {
            mini_part_attributes = batch->attributes;
            RS_vertexFormatsSetAttributes(&drawn_vertex_formats, batch->attributes, (unsigned char)(batch->last_texture + 1));
        }
        RS_vertexFormatsSetArrays(&drawn_vertex_formats, batch);
        GXCallDisplayList(batch->display_list.commands, batch->display_list.size);
    }
}

// Returns whether a mini instance is only one batch that nothing is seen through: then it can be drawn without its lists.
int RS_miniInstanceHasOnlyOneBatch(MiniInstance *instance)
{
    if (!instance->model_meshes || instance->model_meshes->data->group_count != 1)
        return 0;
    const ModelMesh *mesh = instance->model_meshes->data->meshes;
    if (!mesh || mesh->next)
        return 0;
    if (instance->model_meshes->data->second_meshes)
        return 0;
    const ModelMeshPart *part = mesh->first_part;
    if (!part || part->next)
        return 0;
    if (!part->batches || part->batches->next)
        return 0;
    return 1;
}

// Sets the material of a mini instance with only one batch (RS_miniInstanceHasOnlyOneBatch).
void RS_miniInstanceSetBatchMaterial(MiniInstance *instance, int draw_flags)
{
    const ModelMeshPart *part = instance->model_meshes->data->meshes->first_part;
    int fog_mask = RS_layeredFogObjectMask(0, 0.0f, 1000000000.0f);

    RS_materialSetupDraw(&instance->materials->materials[part->material], &instance->color, 0, 0, draw_flags, 0, 0.0f, fog_mask);
}

// Sets up the drawing of models at the start of the game: there are no matrices for the instances yet, and nobody wants to know when a model moves.
void RS_meshDrawInit(int has_three)
{
    lbl_800A1E74 = has_three & 1 ? 3 : 2;
    mesh_frame = 0xaaaa;
    mixed_matrix_buffer = 0;
    mixed_matrix_capacity = 0;
    is_mesh_frame_active = 0;
    normal_scale_matrix = 0;
    RS_animViewsFreeAll();
    RS_animDirtyIdsFreeAll();
}

// Gets the memory for the matrices of the instances of one frame.
void RS_meshDrawCreateMatrices(unsigned short matrix_count)
{
    normal_scale_matrix = 0;
    mixed_matrix_capacity = matrix_count;
    mixed_matrix_buffer = (Matrix34 *)RS_memAlloc(matrix_count * sizeof(Matrix34), 1);
}

// Frees the memory for the matrices of the instances.
void RS_meshDrawFreeMatrices()
{
    RS_memFree(mixed_matrix_buffer);
    normal_scale_matrix = 0;
    mixed_matrix_buffer = 0;
    mixed_matrix_capacity = 0;
}

// Sets normal_scale_matrix, a matrix of the light set, or 0.
void RS_meshDrawSetNormalMatrix(Matrix34 matrix)
{
    normal_scale_matrix = matrix;
}

// Starts a frame for the models: nothing waits for its turn to be drawn any more, and the memory for matrices is free again.
void RS_meshDrawStartFrame(void)
{
    mesh_frame++;
    RS_modelQueueClear();
    is_mesh_frame_active = 1;
    next_mixed_matrix = mixed_matrix_buffer;
}

// Waits until the locked cache has copied all matrices, if something was drawn with them since the last time.
void RS_meshDrawEndFrame()
{
    if (is_mesh_frame_active) {
        is_mesh_frame_active = 0;
        fn_8003A940();
    }
}

// Finds a piece of cloth in the data of a model.
ClothShape *RS_animGetJointConnection(const AnimState *animation, unsigned int index, int version)
{
    const ModelNodeData *data = animation->nodes->data;

    if (data->joint_connections[version].count <= index)
        return 0;
    return &data->joint_connections[version].items[index];
}

}

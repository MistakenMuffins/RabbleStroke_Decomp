#include "arcade/arcade.h"
#include "graphics/viewport.h"
#include "models/mesh_draw.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "shading/layered_fog.h"
#include "shading/material_draw.h"
#include "weapons/laser.h"

// Gives an animation the meshes and the materials that it moves, and memory for what RS_meshMoveVertices and others work out for each frame.
void RS_animSetMeshes(AnimState *animation, ModelMeshes *meshes, void *memory, MaterialList *materials)
{
    unsigned int i;

    if (animation->meshes)
        RS_occlusionPlanesFree(&animation->planes);
    animation->materials = materials;
    animation->meshes = meshes;
    if (memory) {
        unsigned int moved_count = 0;

        animation->mixed_matrices = (MixedMatrices *)memory;
        animation->moved_vertices = (MovedVertices *)&animation->mixed_matrices[meshes->data->group_count];
        for (i = 0; i < 2; i++) {
            const ModelMesh *mesh = i == 0 ? animation->meshes->data->meshes : animation->meshes->data->second_meshes;

            for (; mesh; mesh = mesh->next) {
                for (const ModelMeshPart *part = mesh->first_part; part; part = part->next) {
                    for (const ModelMeshBatchList *list = part->batches; list; list = list->next) {
                        if (list->batch->moved_vertices > moved_count)
                            moved_count = list->batch->moved_vertices;
                    }
                }
            }
        }
        moved_count++;

        for (i = 0; i < meshes->data->group_count; i++) {
            animation->mixed_matrices[i].matrices = 0;
            animation->mixed_matrices[i].frame = ~mesh_frame; // any but this one
        }
        for (i = 0; i < moved_count; i++) {
            animation->moved_vertices[i].memory = 0;
            animation->moved_vertices[i].frame = ~mesh_frame;
        }
        for (ModelNodeMixGroup *group = &animation->meshes->data->first_group; group; group = group->next)
            animation->mixed_matrices[group->place].group = group;
    } else {
        animation->moved_vertices = 0;
        animation->mixed_matrices = 0;
    }

    animation->matrix_size = 160;
    animation->matrix_count = 12;
    for (i = 0; i < MAX_ANIM_VIEWS; i++) {
        animation->view_frames[i] = mesh_frame ^ 0xffff0000;
        animation->memory_frames[i] = 0xffffffff;
        animation->view_matrices[i] = 0;
    }
    animation->changes = 255;
    if (animation->meshes->data->occluders)
        RS_occlusionPlanesCreate(&animation->planes);
}

// How high the middle of a sphere is in the world, from the space that the matrix turns into the camera's.
static inline float RS_getHeight(const Sphere *sphere, Matrix34 matrix)
{
    Vec3 center;

    PSMTXMultVec(&center, matrix, &sphere->center);
    return RS_heightInWorld(current_view->camera, center);
}

// Whether a sphere can be seen by the camera of the view that is drawn now.
static inline int RS_isInCurrentView(const Vec3 &center, float radius)
{
    return RS_viewContainsSphere(&center, &current_view->camera->planes, radius);
}

// Draws a model with nodes. What is transparent waits for the end of the view, unless INSTANCE_FLAG_AT_ONCE is set. A batch can have distances between which
// it is drawn; near these it is faded in and out, and drawn after the others then. The matrices of the nodes are made once in a frame for each view, in the
// frame's memory, where the graphics chip reads them.
void RS_animDraw(AnimState *animation, Matrix34 matrix, int is_second, float distance, int flags, int shade, int detail, float unlit_part,
    unsigned char view, Sphere *sphere, Sphere *wanted)
{
    FrameMemoryMark mark;
    int needs_arrays;
    int is_faded;
    int is_queued;
    int mesh_flags = animation->meshes->data->flags;
    unsigned int late_count;
    int skipped;
    unsigned char fog_mask;
    unsigned char *matrices;
    unsigned char *normal_matrices;
    unsigned char *texture_matrices;
    unsigned int i; // these two: also the numbers of the distances between which a batch is drawn, see ModelMeshBatch::nearest
    unsigned int j;

    if (!(flags & INSTANCE_FLAG_AT_ONCE)) {
        if (is_second) {
            RS_modelQueueAdd(animation, matrix, 1, flags, detail, distance, shade, unlit_part, view, sphere);
            return;
        }
        if (animation->color.a < 255) {
            if (animation->meshes->data->meshes)
                RS_modelQueueAdd(animation, matrix, 0, flags, detail, distance, shade, unlit_part, view, sphere);
            if (animation->meshes->data->second_meshes)
                RS_modelQueueAdd(animation, matrix, 1, flags, detail, distance, shade, unlit_part, view, sphere);
            return;
        }
        if (animation->meshes->data->second_meshes)
            RS_modelQueueAdd(animation, matrix, 1, flags, detail, distance, shade, unlit_part, view, sphere);
    }

    ModelMesh *mesh = is_second ? animation->meshes->data->second_meshes : animation->meshes->data->meshes;
    if (!mesh)
        return;

    fog_mask = 0;
    if (!(flags & MESH_NO_MATERIAL)) {
        int material_flags = animation->materials->flags;
        Vec3 center;
        const Sphere *model_sphere = animation->meshes->data->sphere;

        if (material_flags & MATERIALS_TEXTURE_COUNT && RS_isViewDrawn() && sphere) {
            const ViewCamera *camera = current_view->camera;
            const float (*view_matrix)[4] = camera->view_matrix[0];
            const float (*projection)[4] = camera->projection;
            float z = view_matrix[2][0] * sphere->center.u.values[0] + view_matrix[2][1] * sphere->center.u.values[1]
                + view_matrix[2][2] * sphere->center.u.values[2] + view_matrix[2][3];
            float size = RS_estimateInverse(projection[3][2] * z + projection[3][3]);

            RS_modelRaiseTexturePriorities(texture_priorities, animation->materials, RS_abs(sphere->radius * 1.333f * 2.0f * size));
        }
        if (detail & DRAW_WITHOUT_LIGHT_MAPS)
            material_flags &= 0xffff & ~MATERIALS_ANY_BUMPS;
        if (detail & DRAW_WITHOUT_LIGHT_BUMPS && !(material_flags & MATERIALS_NO_LIGHT_BUMPS))
            material_flags &= 0xffff & ~MATERIALS_ANY_BUMPS;
        RS_materialPrepareDraw(material_flags);
        if (!(detail & DRAW_WITHOUT_FOG_LAYERS)) {
            int is_in_fog = flags >> 7 & 1;

            if (!sphere) {
                fog_mask = RS_layeredFogObjectMask(is_in_fog, RS_getHeight(model_sphere, matrix), model_sphere->radius);
            } else {
                fog_mask = RS_layeredFogObjectMask(is_in_fog, sphere->center.u.values[1], sphere->radius);
            }
        }
        if (!(flags & (MESH_NO_LIGHTS | MODEL_LIGHTS_BY_PART))) {
            if (!sphere) {
                PSMTXMultVec(&center, matrix, &model_sphere->center);
                RS_lightsUseForSphere(&center, 0, model_sphere->radius);
            } else {
                RS_lightsUseForSphere(&sphere->center, 1, sphere->radius);
            }
        }
    }

    int has_one_node;
    if (animation->meshes->data->matrix_count == 1 && flags & MESH_ONE_NODE) {
        if (normal_scale_matrix && !(flags & MESH_PLAIN_NORMALS)) {
            Matrix34 normal_source;
            PSMTXConcat(normal_source, normal_scale_matrix, matrix);
            fn_8003BC20(matrix, normal_source, drawn_vertex_formats.normal_matrix);
        } else {
            fn_8003BB14(matrix, drawn_vertex_formats.normal_matrix);
        }
        has_one_node = 1;
    } else {
        has_one_node = 0;
    }

    normal_matrices = 0;
    RS_frameMemorySetMark(frame_memory, &mark);
    {
        matrices = 0;
        texture_matrices = 0;
        if (!has_one_node) {
            if (animation->view_frames[view] != mesh_frame || !frame_memory->RS_isCurrent(animation->memory_frames[view])) {
                NodeDrawMatrices *memory = (NodeDrawMatrices *)RS_frameMemoryAlloc(frame_memory,
                    animation->matrix_size * animation->meshes->data->matrix_count, &animation->memory_frames[view]);
                animation->view_matrices[view] = memory;
                if (!memory)
                    goto done;
                matrices = (unsigned char *)memory->matrix;
                normal_matrices = (unsigned char *)memory->normal_matrix;
                texture_matrices = (unsigned char *)memory->texture_matrix;
                Matrix34 *binds = animation->meshes->data->binds;
                RS_drawMatricesStart(matrices, animation->matrix_count);
                for (ModelNodeMixGroup *group = &animation->meshes->data->first_group; group; group = group->next) {
                    if (group->node == 0)
                        *(MatrixValue *)MODEL_DRAW_CACHE->matrix = *(MatrixValue *)matrix;
                    else
                        PSMTXConcat(MODEL_DRAW_CACHE->matrix, matrix, animation->node_matrices[group->node - 1]);
                    int has_normal_source;
                    if (normal_scale_matrix && !(flags & MESH_PLAIN_NORMALS)) {
                        PSMTXConcat(MODEL_DRAW_CACHE->normal_source, normal_scale_matrix, MODEL_DRAW_CACHE->matrix);
                        has_normal_source = 1;
                    } else {
                        has_normal_source = 0;
                    }
                    if (group->drawn_matrix_count == 0 && group->mixed_matrix_count == 0) {
                        RS_drawMatricesAdd(animation->matrix_size, has_normal_source);
                        continue;
                    }
                    if (group->bind != 0xffff)
                        PSMTXConcat(MODEL_DRAW_CACHE->bound_matrix, MODEL_DRAW_CACHE->matrix, binds[group->bind]);
                    if (group->drawn_matrix_count)
                        RS_drawMatricesAddMixed(group->items, group->drawn_matrix_count, animation->node_matrices, binds, (unsigned char)animation->matrix_size);
                    if (group->mixed_matrix_count) {
                        RS_drawMatricesAdd(animation->matrix_size, 0);
                        MixedMatrices *mixed = &animation->mixed_matrices[group->place];
                        if (!mixed->matrices || mixed->frame != mesh_frame) {
                            if (next_mixed_matrix + group->mixed_matrix_count > mixed_matrix_buffer + mixed_matrix_capacity)
                                goto done;
                            mixed->matrices = next_mixed_matrix;
                            mixed->frame = mesh_frame;
                            RS_meshMixMatrices(&group->items[group->drawn_matrix_count], group->mixed_matrix_count, animation->node_matrices, binds,
                                        &binds[group->bind], mixed->matrices);
                            next_mixed_matrix += group->mixed_matrix_count;
                        }
                    }
                }
                RS_drawMatricesFinish();
                if (animation->meshes->data->occluders && !(flags & INSTANCE_FLAG_IN_VIEW))
                    RS_occlusionPlanesUpdate(&animation->planes, animation->meshes->data->occluders, matrix, animation->node_matrices);
                animation->view_frames[view] = mesh_frame;
            } else {
                NodeDrawMatrices *memory = (NodeDrawMatrices *)animation->view_matrices[view];
                if (!memory)
                    goto done;
                matrices = (unsigned char *)memory->matrix;
                normal_matrices = (unsigned char *)memory->normal_matrix;
                texture_matrices = (unsigned char *)memory->texture_matrix;
                LCQueueWait(0);
            }
        } else {
            LCQueueWait(0);
        }

        Color color;
        color.r = animation->color.r;
        color.g = animation->color.g;
        color.b = animation->color.b;
        if (!has_one_node) {
            fn_7F637410(ARRAY_POSITION_MATRICES, matrices, (unsigned char)animation->matrix_size);
            fn_7F637410(ARRAY_NORMAL_MATRICES, normal_matrices, (unsigned char)animation->matrix_size);
            fn_7F637410(ARRAY_TEXTURE_MATRICES, texture_matrices, (unsigned char)animation->matrix_size);
        }

        LateBatches *late = late_parts;
        late_count = 0;
        unsigned int late_batch_count = 0;
        is_queued = 0;
        needs_arrays = 1;
        is_faded = 0;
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
        } else if (!(mesh_flags & MESHES_NEED_TANGENTS) && (detail & (DRAW_WITHOUT_LIGHT_BUMPS | DRAW_WITHOUT_COLOR_BUMPS)) == (DRAW_WITHOUT_LIGHT_BUMPS | DRAW_WITHOUT_COLOR_BUMPS)) {
            skipped = SKIP_TANGENTS | SKIP_COLORS;
        }

        float further = animation->detail_bias < 0.0f ? animation->detail_bias * -animation->detail_bias : animation->detail_bias * animation->detail_bias;
        float distance_factor = RS_isViewDrawn() ? current_view->camera->distance_factor_squared : 1.0f;
        for (; mesh; mesh = mesh->next) {
            int needs_formats = 1;

            for (ModelMeshPart *part = mesh->first_part; part; part = part->next) {
                ModelMeshBatchList **batches = MODEL_DRAW_CACHE->batches;
                unsigned int count = 0;
                ModelMeshBatchList **drawn = MODEL_DRAW_CACHE->batches;

                late->batches = &late_batches[late_batch_count];
                late->alphas = &late_batch_alphas[late_batch_count];
                late->mesh = mesh;
                late->part = part;
                late->count = 0;
                for (ModelMeshBatchList *list = part->batches; list; list = list->next) {
                    if (list->moving_node && (animation->node_flags[list->moving_node - 1] & NODE_IS_SHOWN) == 0)
                        continue;

                    ModelMeshBatch *batch = list->batch;
                    Vec3 center;
                    Matrix34 node_matrix;
                    Vec3 middle;
                    float size;
                    float (*place)[4];
                    if (list->moving_node) {
                        PSMTXConcat(node_matrix, matrix, animation->node_matrices[list->moving_node - 1]);
                        place = node_matrix;
                    } else {
                        place = matrix;
                    }

                    PSMTXMultVec(&center, place, &batch->bounds->sphere.center);
                    float radius;
                    if (!list->moving_node || !(animation->node_flags[list->moving_node - 1] & NODE_IS_SCALED)) {
                        radius = batch->bounds->sphere.radius;
                    } else {
                        Vec3 axis;
                        axis.RS_set(place[0][0], place[0][1], place[0][2]);
                        radius = batch->bounds->sphere.radius * RS_vec3Length(&axis);
                    }
                    if (!(flags & INSTANCE_FLAG_IN_VIEW) && batch->node_count == 0) {
                        if (!RS_isInCurrentView(center, radius))
                            continue;
                        if (flags & MESH_IN_SPHERE) {
                            if (radius > 500.0f)
                                continue;
                            size = radius + wanted->radius;
                            if (RS_vec3DistanceSquared(&center, &wanted->center) > size * size)
                                continue;
                        }
                        if (animation->meshes->data->occluders && RS_occlusionPlanesHideBatch(&animation->planes, batch, place))
                            continue;
                    }
                    if (flags & MODEL_LIGHTS_BY_PART) {
                        if (!(flags & (MESH_NO_LIGHTS | MESH_NO_MATERIAL)))
                            RS_lightsUseForSphere(&center, 0, radius);
                    }

                    unsigned char alpha;
                    if (batch->range != 0xffff) {
                        const ModelMeshRange *range = &animation->meshes->data->lod_groups[batch->range];
                        if (batch->node_count == 0) {
                            if (range->node)
                                fn_8003E710(&middle, matrix, animation->node_matrices[range->node - 1], &range->center);
                            else
                                PSMTXMultVec(&middle, matrix, &range->center);
                        } else {
                            fn_8003E710(&middle, matrix, animation->node_matrices[animation->root_joint - 1], &range->center);
                        }

                        float distance_squared;
                        if (flags & MESH_FARTHEST_DETAIL)
                            distance_squared = 1e15f;
                        else if (flags & MESH_NEAREST_DETAIL)
                            distance_squared = 0.0f;
                        else if (flags & MESH_DETAIL_BY_BIAS)
                            distance_squared = RS_min(animation->detail_bias * animation->detail_bias, 1e37f);
                        else
                            distance_squared = RS_clamp((middle.RS_lengthSquared() + further) * distance_factor, 0.0f, 1e37f);

                        i = batch->nearest;
                        j = batch->farthest;
                        float from = i ? range->distances[i - 1] : 0.0f;
                        float to = j != 255 ? range->distances[j - 1] : 1e15f;
                        float fade_from = from * 0.92f;
                        float fade_to = to * 1.08f;
                        if (distance_squared < fade_from * fade_from || distance_squared > fade_to * fade_to)
                            continue;

                        float batch_distance = RS_estimateSqrt(distance_squared);
                        if (!is_second && animation->meshes->data->meshes && (batch_distance < from || batch_distance > to)
                            && !(flags & INSTANCE_FLAG_AT_ONCE)) {
                            if (!is_queued) {
                                RS_modelQueueAdd(animation, matrix, 0, flags | MESH_ONLY_FADED, detail,
                                                 distance + 0.001f, shade, unlit_part, view, sphere);
                                is_queued = 1;
                            }
                            continue;
                        }
                        if (batch_distance < from) {
                            size = from - fade_from;
                            alpha = (unsigned char)((float)animation->color.a * RS_clamp((batch_distance - fade_from) / size, 0.0f, 1.0f));
                            is_faded = 1;
                        } else if (batch_distance > to) {
                            size = fade_to - to;
                            alpha = (unsigned char)((float)animation->color.a * RS_clamp((fade_to - batch_distance) / size, 0.0f, 1.0f));
                            is_faded = 1;
                        } else {
                            if (flags & MESH_ONLY_FADED)
                                continue;
                            alpha = animation->color.a;
                        }
                    } else {
                        if (flags & MESH_ONLY_FADED)
                            continue;
                        alpha = animation->color.a;
                    }

                    if (alpha != 255) {
                        late_batch_count++;
                        late->alphas[late->count] = alpha;
                        late->batches[late->count++] = list;
                    } else {
                        list->depth = (short)RS_clamp(center.u.values[2], -32767.0f, 32767.0f);
                        *drawn++ = list;
                        count++;
                    }
                }

                if (late->count) {
                    late++;
                    late_count++;
                }
                if (count) {
                    GXSetCurrentMtx(0);
                    if (needs_formats) {
                        RS_vertexFormatsSet(&drawn_vertex_formats, mesh->formats, mesh->format_count, skipped);
                        needs_formats = 0;
                    }
                    if (flags & MESH_FARTHEST_FIRST) {
                        for (i = 0; i < count; i++) {
                            for (j = i + 1; j < count; j++) {
                                ModelMeshBatchList *a = batches[i];
                                ModelMeshBatchList *b = batches[j];
                                if (a->depth > b->depth) {
                                    batches[i] = b;
                                    batches[j] = a;
                                }
                            }
                        }
                        RS_depthStateSetBlendedWritesDepth(1);
                    }
                    RS_meshDrawBatches(&drawn_vertex_formats, MODEL_DRAW_CACHE->batches, 0, count, color,
                                       &animation->materials->materials[part->material], !has_one_node, normal_matrices, animation->matrix_size, flags, (ModelShade *)shade, detail, needs_arrays ? 1 : 0, fog_mask, animation, unlit_part);
                    if (mesh_flags & MESHES_SHARE_ARRAYS)
                        needs_arrays = 0;
                    if (flags & MESH_FARTHEST_FIRST)
                        RS_depthStateSetBlendedWritesDepth(0);
                }
            }
        }

        if (late_count) {
            GXSetCurrentMtx(0);
            int state = render_state->alpha_output;
            if (state) {
                RS_viewportSetWritesAlpha(current_view->viewport, 0);
                RS_renderStateSetAlphaOutput(0);
            }
            if (is_faded && animation->color.a == 255)
                RS_depthStateSetBlendedWritesDepth(1);
            late = late_parts;
            mesh = 0;
            for (i = 0; i < late_count; i++, late++) {
                if (mesh != late->mesh) {
                    mesh = late->mesh;
                    RS_vertexFormatsSet(&drawn_vertex_formats, mesh->formats, mesh->format_count, skipped);
                }
                RS_meshDrawBatches(&drawn_vertex_formats, late->batches, late->alphas, late->count, color,
                                   &animation->materials->materials[late->part->material], !has_one_node, normal_matrices, animation->matrix_size, flags, (ModelShade *)shade, detail, needs_arrays ? 1 : 0, fog_mask, animation, unlit_part);
                if (mesh_flags & MESHES_SHARE_ARRAYS)
                    needs_arrays = 0;
            }
            if (is_faded && animation->color.a == 255)
                RS_depthStateSetBlendedWritesDepth(0);
            if (state) {
                RS_viewportSetWritesAlpha(current_view->viewport, 1);
                RS_renderStateSetAlphaOutput(state);
            }
        }
    }
done:
    RS_frameMemoryRemoveMark(frame_memory, &mark);
}

// Tells whether a model instance has anything to draw.
int RS_animHasMeshes(const AnimState *animation)
{
    if (!animation->meshes)
        return 0;
    return animation->meshes->data->group_count ? 1 : 0;
}

// Returns the sphere around a model, from the model's file.
Sphere *RS_animGetSphere(AnimState *animation)
{
    return animation->meshes->data->sphere;
}

// Returns the box around a model that is turned as fits best, from the model's file.
OrientedBox *RS_animGetTurnedBox(AnimState *animation)
{
    return animation->meshes->data->oriented_box;
}

// Returns the box around a model, from the model's file.
BoundingBox *RS_animGetBox(AnimState *animation)
{
    return animation->meshes->data->bounding_box;
}

// Returns the sphere around some meshes, from the model's file.
Sphere *RS_meshesGetSphere(ModelMeshes *meshes)
{
    return meshes->data->sphere;
}

// Returns the box around some meshes that is turned as fits best, from the model's file.
OrientedBox *RS_meshesGetTurnedBox(ModelMeshes *meshes)
{
    return meshes->data->oriented_box;
}

// Gives the graphics chip the matrix of a model, and one for its normals that is made longer if scale isn't 0.
void RS_meshLoadMatrix(Matrix34 matrix, float scale)
{
    float normal_matrix[3][3];

    fn_8003BB14(matrix, normal_matrix);
    if (scale != 0.0f)
        fn_8003BAAC(normal_matrix, 0, scale);
}

// All views of animations are free again.
void RS_animViewsFreeAll()
{
    used_anim_views = 0;
    used_anim_view_count = 0;
}

// Reserves the first free one of eight numbers.
u8 RS_animViewAllocate(const char *name)
{
    u8 number;

    for (number = 0; number < 8 && used_anim_views & 1 << number; number++)
        ;
    used_anim_views |= 1 << number;
    anim_view_names[number] = name;
    used_anim_view_count++;
    return number;
}

// Gives back a number from RS_animViewAllocate.
void RS_animViewFree(u8 number)
{
    used_anim_views &= ~(1 << number);
    used_anim_view_count--;
}

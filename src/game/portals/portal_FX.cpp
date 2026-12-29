#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "math_asm.h"
#include "models/batch_ray.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "portals/portals.h"
#include "shading/layered_fog.h"
#include "shading/texture_priority.h"

extern "C" {

// Finds the next named node of a search. Returns whether there is one.
int RS_modelNextNamedNode(NamedNodeSearch *search)
{
    NamedNodes *nodes = search->nodes;
    NamedNodeGroup *group = nodes->RS_getGroup(nodes->group_offsets[search->group]);

    if (group->count == search->next_in_group) {
        if (search->wanted_group)
            return 0;
        search->group++;
        if (search->group == nodes->group_count)
            return 0;
        group = nodes->RS_getGroup(nodes->group_offsets[search->group]);
        search->next = nodes->RS_getNodes(group);
        search->next_in_group = 0;
    }

    const NamedNodeEntry *entry = (const NamedNodeEntry *)search->next;

    search->node.unk_0 = entry->unk_0;
    search->node.index = entry->index;
    search->group_name = group->name;

    const char *end = entry->name;

    search->name = end;
    while (*end)
        end++;
    search->next = end + 1;
    search->next_in_group++;
    return 1;
}

// Finds where a line first hits a model whose nodes move, among what is drawn at the distance that it has from the camera now.
int RS_rayHitsAnimTriangles(AnimState *animation, float *hit_length, Vec3 *normal, Matrix34 matrix, const Vec3 *start, const Vec3 *direction,
                            float length)
{
    Matrix34 moved;
    Matrix34 inverse;
    Vec3 local_start; // these two: as the batch sees them
    Vec3 local_direction;
    RayPositionFormat formats[MAX_VERTEX_FORMATS];
    int is_hit = 0;

    *hit_length = length;
    float more = animation->detail_bias < 0.0f ? animation->detail_bias * -animation->detail_bias : animation->detail_bias * animation->detail_bias;
    float scale = 1.0f;
    for (unsigned int i = 0; i < 2; i++) { // the second time: what is transparent
        ModelMesh *mesh = i == 0 ? animation->meshes->data->meshes : animation->meshes->data->second_meshes;

        for (; mesh; mesh = mesh->next) {
            for (unsigned int j = 0; j < mesh->format_count; j++) {
                unsigned int format = mesh->formats[j];
                int is_moved = format >> 23 & 1;

                if (!is_moved) {
                    switch (format & 3) {
                    case FORMAT_8_BITS:
                        formats[j].component_size = 1;
                        formats[j].size = 3;
                        formats[j].type = PACKED_FORMAT(PACKED_S8, format >> 6 & 31);
                        break;
                    case FORMAT_16_BITS:
                        formats[j].component_size = 2;
                        formats[j].size = 6;
                        formats[j].type = PACKED_FORMAT(PACKED_S16, format >> 6 & 31);
                        break;
                    case FORMAT_FLOAT:
                        formats[j].component_size = 4;
                        formats[j].size = 12;
                        formats[j].type = 0;
                        break;
                    }
                } else {
                    return 0;
                }
            }

            for (ModelMeshPart *part = mesh->first_part; part; part = part->next) {
                for (ModelMeshBatchList *list = part->batches; list; list = list->next) {
                    const ModelMeshBatch *batch = list->batch;

                    if (batch->range != 0xffff) {
                        const ModelMeshRange *range = &animation->meshes->data->lod_groups[batch->range];
                        Vec3 center;

                        if (batch->node_count == 0) {
                            if (range->node)
                                fn_8003E710(&center, matrix, animation->node_matrices[range->node - 1], &range->center);
                            else
                                PSMTXMultVec(&center, matrix, &range->center);
                        } else {
                            fn_8003E710(&center, matrix, animation->node_matrices[animation->root_joint - 1], &range->center);
                        }
                        float distance_squared = RS_getDetailDistance(center, more, scale);
                        int nearest = batch->nearest;
                        int farthest = batch->farthest;
                        float from = nearest ? range->distances[nearest - 1] : 0.0f;
                        float to = farthest != 255 ? range->distances[farthest - 1] : 1e15f;
                        if (distance_squared < from * from || distance_squared > to * to)
                            continue;
                    }

                    float (*place)[4];
                    if (!list->moving_node) {
                        place = matrix;
                    } else {
                        PSMTXConcat(moved, matrix, animation->node_matrices[list->moving_node - 1]);
                        place = moved;
                    }
                    Vec3 hit_normal;
                    RayBatch ray_batch;

                    RS_mtxInverse(inverse, place);
                    fn_8003E978(&local_start, &local_direction, inverse, start, direction);
                    ray_batch.RS_set(batch);
                    if (ray_batch.RS_findHit(hit_length, hit_normal, local_start, local_direction, formats)) {
                        is_hit = 1;
                        RS_vec3Normalize(&hit_normal);
                        fn_8003E8E0(normal, place, &hit_normal);
                    }
                }
            }
        }
    }
    return is_hit;
}

// Finds where a line first hits a mini instance: RS_rayHitsAnimTriangles for a model without nodes that move.
int RS_rayHitsMiniTriangles(MiniInstance *instance, float *hit_length, Vec3 *normal, Matrix34 matrix, const Vec3 *start, const Vec3 *direction,
                            float length)
{
    Matrix34 inverse;
    Vec3 local_start; // these two: as the batch sees them
    Vec3 local_direction;
    RayPositionFormat formats[MAX_VERTEX_FORMATS];
    int is_hit = 0;
    float more = 0.0f;
    float scale = 1.0f;

    *hit_length = length;
    for (unsigned int i = 0; i < 2; i++) { // the second time: what is transparent
        ModelMesh *mesh = i == 0 ? instance->model_meshes->data->meshes : instance->model_meshes->data->second_meshes;

        for (; mesh; mesh = mesh->next) {
            for (unsigned int j = 0; j < mesh->format_count; j++) {
                unsigned int format = mesh->formats[j];

                switch (format & 3) {
                case FORMAT_8_BITS:
                    formats[j].component_size = 1;
                    formats[j].size = 3;
                    formats[j].type = PACKED_FORMAT(PACKED_S8, format >> 6 & 31);
                    break;
                case FORMAT_16_BITS:
                    formats[j].component_size = 2;
                    formats[j].size = 6;
                    formats[j].type = PACKED_FORMAT(PACKED_S16, format >> 6 & 31);
                    break;
                case FORMAT_FLOAT:
                    formats[j].component_size = 4;
                    formats[j].size = 12;
                    formats[j].type = 0;
                    break;
                }
            }

            for (ModelMeshPart *part = mesh->first_part; part; part = part->next) {
                for (ModelMeshBatchList *list = part->batches; list; list = list->next) {
                    const ModelMeshBatch *batch = list->batch;

                    if (batch->range != 0xffff) {
                        const ModelMeshRange *range = &instance->model_meshes->data->lod_groups[batch->range];
                        Vec3 center;

                        PSMTXMultVec(&center, matrix, &range->center);
                        float distance_squared = RS_getDetailDistance(center, more, scale);
                        int nearest = batch->nearest;
                        int farthest = batch->farthest;
                        float from = nearest ? range->distances[nearest - 1] : 0.0f;
                        float to = farthest != 255 ? range->distances[farthest - 1] : 1e15f;
                        if (distance_squared < from * from || distance_squared > to * to)
                            continue;
                    }

                    Vec3 hit_normal;
                    RayBatch ray_batch;

                    RS_mtxInverse(inverse, matrix);
                    fn_8003E978(&local_start, &local_direction, inverse, start, direction);
                    ray_batch.RS_set(batch);
                    if (ray_batch.RS_findHit(hit_length, hit_normal, local_start, local_direction, formats)) {
                        is_hit = 1;
                        RS_vec3Normalize(&hit_normal);
                        fn_8003E8E0(normal, matrix, &hit_normal);
                    }
                }
            }
        }
    }
    return is_hit;
}

// Makes the effects of a level with rooms. For PORTAL_EFFECTS_FOG_RANGES the rooms are found by the names of their models.
PortalEffects *RS_portalFxCreate(Portals *portals, int flags, unsigned int kind)
{
    PortalEffects *effects = (PortalEffects *)RS_memAlloc(sizeof(PortalEffects), 256);
    unsigned int i;
    int count;
    Room *room;
    PropModel *model;

    portal_effects = effects;
    effects->kind = kind;
    switch (kind) {
    case PORTAL_EFFECTS_FOG:
        count = 0;
        for (i = 0; i < portals->num_sectors; i++) {
            room = &portals->rooms[i];
            model = &portals->models[room->model];

            if (RS_stringCompareNoCase(model->name, "grndhothchasm") == 0) {
                effects->fog_ranges[count].RS_set(35.0f, 25.0f);
                RS_mtxGetColumn(&effects->fog_places[count++], 3, room->matrix);
            } else if (RS_gsysStrncmpNoCase(model->name, "grndhothhangar_", 15) == 0) {
                effects->fog_ranges[count].RS_set(40.0f, 40.0f);
                RS_mtxGetColumn(&effects->fog_places[count++], 3, room->matrix);
            } else if (RS_stringCompareNoCase(model->name, "grndhothmedicalcenter") == 0) {
                effects->fog_ranges[count].RS_set(12.5643187f, 15.3090839f);
                RS_mtxGetColumn(&effects->fog_places[count++], 3, room->matrix);
            } else if (room->flags & PORTAL_SF_UNK_80) {
                effects->fog_ranges[count].RS_setBoth(room->bounds.sphere.radius);
                RS_mtxGetColumn(&effects->fog_places[count++], 3, room->matrix);
            }
        }
        effects->fog_place_count = count;
        break;
    case PORTAL_EFFECTS_GAS:
        effects->bend_xz = 0.002f;
        effects->bend_zx = -0.004f;
        effects->bend_zy = 0.01f;
        effects->bend_zz = 0.0001f;
        RS_portalFxPrepareGlows(portals, GLOW_PASS_HIDE);
        count = 0;
        for (i = 0; i < portals->num_sectors; i++) {
            room = &portals->rooms[i];
            model = &portals->models[room->model];

            if (model->flags & PROP_HAS_GAS_SPHERE) {
                if (count == 0)
                    RS_memCopy(&effects->sphere_texture, RS_materialGetTexture(&RS_modelInstanceGetMaterials(model->model)->materials[0], 0),
                                sizeof(TextureObject));
                effects->spheres[count] = RS_postInstanceCreate(24, 5, 8, 0, 0, 0, 0);
                room->sphere = count++;
            }
        }
        break;
    case PORTAL_EFFECTS_FOG_3:
        break;
    }
    if (flags & PORTALS_HAS_PICTURE)
        RS_portalFxAllocCopyBuffers();
    return effects;
}

// Moves the effects of the rooms: starts new flashes in the gas before the first camera, or makes the fog as thick as it should be where the camera is.
void RS_portalFxUpdate(Portals *portals, PortalEffects *effects, float seconds)
{
    const ViewCamera *camera = RS_viewGet(0)->camera;
    unsigned int i;

    switch (effects->kind) {
    case PORTAL_EFFECTS_FOG:
    case PORTAL_EFFECTS_FOG_3: {
        LayeredFog *fog = current_layered_fog;

        if (fog->flags && effects->fog_place_count) {
            float least = 1.0e9f;
            unsigned int nearest = 0;

            for (i = 0; i < effects->fog_place_count; i++) {
                float distance = RS_vec3Distance(&camera->draw_position, &effects->fog_places[i]) - effects->fog_ranges[i].inner;
                // BUG: it takes the range of the nearest place until now, not of this one.
                float range = effects->fog_ranges[nearest].outer;
                distance = RS_clamp(distance, 0.0f, range) / range;

                if (distance < least) {
                    least = distance;
                    nearest = i;
                }
            }
            fog->settings[0].max_intensity = (unsigned char)(least * 255.0f);
        }
        break;
    }
    case PORTAL_EFFECTS_GAS: {
        PortalFlash *flash = effects->flashes;

        for (i = 0; i < PORTAL_FLASHES; i++, flash++) {
            flash->time -= seconds;
            if (flash->time < 0.0f) {
                Vec3 place;

                flash->time = flash->duration = RS_randFloat() * 0.1f + 0.1f;
                flash->radius = RS_randFloat() * 100.0f + 100.0f;
                if (RS_randInt() & 1) {
                    flash->color.r = 100;
                    flash->color.g = 80;
                    flash->color.b = 30;
                    flash->color.a = 255;
                } else {
                    flash->color.r = 70;
                    flash->color.g = 48;
                    flash->color.b = 18;
                    flash->color.a = 255;
                }
                const Vec3 &direction = camera->forward[0];

                place.RS_setAlong(camera->draw_position, direction, RS_randFloat() * 750.0f + 100.0f);
                RS_portalWorldTraceFindNearest(portals, portals->data->room_path, &place, &flash->place, 0);
                flash->place.u.values[0] += (RS_randFloat() - 0.5f) * 150.0f;
                flash->place.u.values[1] += (RS_randFloat() - 0.5f) * 150.0f;
                flash->place.u.values[2] += (RS_randFloat() - 0.5f) * 150.0f;
            }
        }
        break;
    }
    }
}

// Lets the flashes in the gas light what is around them. Each gets brighter until its middle, then darker again.
void RS_portalFxAddLights(Portals *portals, PortalEffects *effects)
{
    if (effects->kind == PORTAL_EFFECTS_GAS) {
        PortalFlash *flash = effects->flashes;

        for (unsigned int i = 0; i < PORTAL_FLASHES; i++, flash++) {
            if (flash->time > 0.0f) {
                float part = flash->time / flash->duration; // of its time, later how bright it is
                float brightness;
                Color color;

                if (part > 0.5f)
                    brightness = (1.0f - part) * 2.0f;
                else
                    brightness = part * 2.0f;
                part = RS_smoothStep(brightness);

                color.r = (unsigned char)(part * flash->color.r);
                color.g = (unsigned char)(part * flash->color.g);
                color.b = (unsigned char)(part * flash->color.b);
                color.a = 255;
                RS_lightAddPoint(1, 2, &color, &flash->place, flash->radius, 255);
            }
        }
    }
}

// Draws the glowing parts of all rooms that a view sees: the balls of gas and the shields.
void RS_portalFxDrawPass(int view, int pass)
{
    Portals *portals = current_portals;

    if (!portals)
        return;

    PortalsData *data = portals->data;
    VisibleRoom *visible = data->visible[view];

    RS_prepareGlows(portals, pass);
    if (pass == GLOW_PASS_PICTURE) {
        Matrix34 matrix;

        RS_mtxLightPerspective(matrix, current_view->camera->up_slope, current_view->camera->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
        GXLoadTexMtxImm(matrix, 121, 0);
    }
    if (pass == GLOW_PASS_SHIELD)
        RS_portalFxSetBendMatrix(portal_effects);

    for (int i = 0; i < data->visible_count[view]; i++) {
        Room *room = visible[i].room;
        const PropModel *model = &portals->models[room->model];

        if (pass == GLOW_PASS_SHIELD && (model->flags & PROP_HAS_GAS_SPHERE)) {
            Color color;

            color.r = color.g = color.b = (unsigned char)(sinf(shading_state->time * 2.0f) * 4.0f + 10.0f);
            RS_postInstanceAdd(data->effects->spheres[room->sphere], 55, &color, room->matrix, portals->models[room->model].model);
        } else if (model->flags & (PROP_HAS_GAS_SPHERE | PROP_HAS_GAS_SHIELD)) {
            RS_roomDraw(portals, room, visible[i].distance, pass);
        }
    }
}

// Sets up the matrix (121) that bends the picture behind the gas; it trembles a little.
void RS_portalFxSetBendMatrix(PortalEffects *effects)
{
    Vec4 depth;
    Matrix34 matrix;
    Matrix34 result;

    RS_memClear(matrix, sizeof(matrix));
    matrix[0][2] = effects->bend_xz;
    matrix[2][0] = effects->bend_zx;
    matrix[2][1] = effects->bend_zy;
    matrix[2][2] = effects->bend_zz;
    PSMTXConcat(matrix, matrix, effects->matrix);
    PSMTXConcat(result, matrix, current_view->camera->facing_matrix[0]);

    float depth_factor = RS_randFloat() * 0.01f + 1.0f;

    // The last two rows change places.
    depth.x = result[1][0];
    depth.y = result[1][1];
    depth.z = result[1][2];
    depth.w = depth_factor;
    result[1][0] = result[2][0];
    result[1][1] = result[2][1];
    result[1][2] = result[2][2];
    result[1][3] = result[2][3];
    result[2][0] = depth.x;
    result[2][1] = depth.y;
    result[2][2] = depth.z;
    result[2][3] = depth.w;
    GXLoadTexMtxImm(result, 121, 0);
}

// Frees the effects of a level with rooms.
void RS_portalFxFree(PortalEffects *effects)
{
    for (unsigned int i = 0; i < 2; i++) {
        if (effects->spheres[i])
            RS_postInstanceFree(effects->spheres[i]);
    }
    RS_memFree(effects->pixels);
    RS_memFree(effects);
    portal_effects = 0;
}

// Makes the memory for a copy of the picture, as large as the first view, if the effects need one.
void RS_portalFxAllocCopyBuffers()
{
    PortalEffects *effects = portal_effects;

    if (effects && (current_portals->data->flags & PORTALS_HAS_PICTURE) && !effects->pixels) {
        Viewport *viewport = RS_viewGet(0)->viewport;
        unsigned short width = viewport->RS_getWidth();
        unsigned short height = viewport->RS_getHeight();

        effects->pixels = RS_memAlloc(GXGetTexBufferSize(width, height, 6, 0, 0), 14);
        fn_7F63999C(&effects->picture, effects->pixels, width, height, 6, 0, 0, 0);
    }
}

// Frees the memory for the copy of the picture.
void RS_portalFxFreeCopyBuffers()
{
    PortalEffects *effects = portal_effects;

    if (effects && effects->pixels) {
        RS_textureCacheRemoveTexture(&effects->picture);
        RS_memFree(effects->pixels);
        effects->pixels = 0;
    }
}

// Copies the picture in a viewport for the effects.
void RS_portalFxCopyPicture(Viewport *viewport)
{
    PortalEffects *effects = portal_effects;

    if (effects && effects->pixels)
        RS_viewportCopyToTexture(viewport, &effects->picture, 0, COPY_FORMAT_OF_TEXTURE, 0);
}

// Draws the balls of gas and the shields that a view sees.
void RS_portalFxDraw(Portals *portals, PortalEffects *effects, int view)
{
    if (effects->kind == PORTAL_EFFECTS_GAS) {
        RS_portalFxDrawPass(view, GLOW_PASS_PICTURE);
        RS_portalFxDrawPass(view, GLOW_PASS_SHIELD);
        RS_portalFxPrepareGlows(portals, GLOW_PASS_HIDE);
    }
}

// Lets a shield flash now and then. Where it is decides when.
void RS_portalFxFlashShield(PropModel *model, Room *room, int effect)
{
    if (effect == GLOW_PASS_SHIELD) {
        unsigned int phase = (unsigned char)(unsigned int)(-room->matrix[2][3] * 0.2f);
        float time = 0.9f - RS_remainder(phase * 0.00392156886f + shading_state->time, 0.9f);

        unsigned char alpha;

        if (time < 0.7f)
            alpha = (unsigned char)(RS_smoothStep(time * 1.42857146f) * ((RS_randInt() & 63) | 128));
        else
            alpha = 0;
        model->glow->color.a = alpha;
    }
}

// Prepares the materials of all glowing models for a pass.
void RS_portalFxPrepareGlows(Portals *portals, int pass)
{
    RS_prepareGlows(portals, pass);
}

// Sets the matrix of the effects from another one, at most once in 64 frames.
void RS_portalFxSetMatrix(Matrix34 matrix)
{
    PortalEffects *effects = portal_effects;

    if (effects->matrix_frame != (unsigned int)shading_state->frame_count >> 6) {
        RS_mtxInverseNoScale(effects->matrix, matrix);
        effects->matrix_frame = (unsigned int)shading_state->frame_count >> 6;
    }
}

// Makes the glow of a model invisible.
void RS_portalGlowHide(PropModel *model)
{
    model->glow->color.a = 0;
}

// Gives a ball of gas its own texture.
void RS_portalGlowUseSphereTexture(PropModel *model)
{
    Material *material = model->glow;
    PortalEffects *effects = portal_effects;

    material->color.a = 255;
    RS_materialSetTexture(material, 0, 0, &effects->sphere_texture);
    RS_materialSetCoordSource(material, 0, COORD_SOURCE_TEXTURE);
    RS_materialSetCoordPostMatrix(material, 0, 125);
    RS_materialSetCoordNormalized(material, 0, 0);
}

// Gives the glow of a model the picture as its texture, so that it bends what is behind it. Its own texture is kept.
void RS_portalGlowUsePicture(PropModel *model)
{
    PortalEffects *effects = portal_effects;
    Material *material = model->glow;

    material->color.a = 255;
    if (!effects->has_shield_texture) {
        RS_memCopy(&effects->shield_texture, RS_materialGetTexture(material, 0), sizeof(TextureObject));
        effects->has_shield_texture = 1;
    }
    RS_materialSetTexture(material, 0, 0, &effects->picture);
    material->flags &= ~MATERIAL_UNK_40010000;
    RS_materialSetTextureUse(material, 2, -1);
    RS_materialSetCoordSource(material, 0, COORD_SOURCE_VIEW_PLACE);
    RS_materialSetCoordPostMatrix(material, 0, 121);
    RS_materialSetCoordNormalized(material, 0, 0);
}

// Gives a shield its own texture back, for its color and as its alpha.
void RS_portalGlowUseShieldTexture(PropModel *model)
{
    Material *material = model->glow;

    RS_materialSetTexture(material, 0, 0, &portal_effects->shield_texture);
    RS_materialSetTextureUse(material, 2, 1);
    material->flags |= MATERIAL_UNK_40010000;
    RS_materialSetCoordSource(material, 0, COORD_SOURCE_VIEW_PLACE);
    RS_materialSetCoordSource(material, 2, COORD_SOURCE_VIEW_PLACE);
    RS_materialSetCoordPostMatrix(material, 0, 121);
    RS_materialSetCoordPostMatrix(material, 2, 121);
    RS_materialSetCoordNormalized(material, 0, 0);
    RS_materialSetCoordNormalized(material, 2, 0);
}

}

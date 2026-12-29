#include "console.h"
#include "effects/effect.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "models/bundle_index.h"
#include "models/mesh_draw.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "vegetation/vegetation.h"

// Puts the models that RS_modelBundleAddModel chose together, so that they are drawn at once: lists their parts by model and by material, and puts their vertices
// into arrays that all of them share.
VegetationBundle *RS_modelBundleCreate(int has_index16, const char *name, float sway)
{
    VegetationBundle *bundle = (VegetationBundle *)RS_memAlloc(sizeof(VegetationBundle), 256);
    unsigned int i;
    unsigned int j;
    unsigned int k;
    ModelMeshBatch *batch;

    if (name)
        bundle->measures = (VegetationMeasures *)RS_textureFind(name, 0);
    for (i = 0; i < bundle_models.count; i++) {
        bundle->first_parts[i] = bundle->part_count;
        for (j = 0; j < 2; j++) {
            ModelMesh *mesh = j ? bundle_models.models[i]->model_meshes->data->second_meshes : bundle_models.models[i]->model_meshes->data->meshes;

            if (mesh) {
                bundle->material_flags |= bundle_models.models[i]->materials->flags;
                if (!bundle->vertex_format_count) {
                    bundle->vertex_format_count = mesh->format_count;
                    for (k = 0; k < mesh->format_count; k++)
                        bundle->vertex_formats[k] = mesh->formats[k];
                }
                for (ModelMeshPart *mesh_part = mesh->first_part; mesh_part; mesh_part = mesh_part->next) {
                    Material *material = &bundle_models.models[i]->materials->materials[mesh_part->material];
                    unsigned char shader;

                    for (shader = 0; shader < bundle->shader_count; shader++) {
                        if (RS_materialsLookAlike(material, bundle->shaders[shader]))
                            break;
                    }
                    if (shader == bundle->shader_count) {
                        bundle->shaders[shader] = material;
                        bundle->attributes[bundle->shader_count] = mesh_part->batches->batch->attributes;
                        bundle->shader_count++;
                    }
                    for (ModelMeshBatchList *batches = mesh_part->batches; batches; batches = batches->next) {
                        batch = batches->batch;

                        VegetationPart *part = &bundle->parts[bundle->part_count];

                        part->batch = batch;
                        part->shader = shader;
                        part->first_position = bundle->vertex_count;
                        if (!bundle->measures)
                            RS_modelBundleAddPart(bundle, part, batch, has_index16, bundle_models.sways[i] & 1);
                        bundle->part_count++;
                    }
                }
            }
        }
    }
    bundle->first_parts[i] = bundle->part_count;

    // The parts of each model, by material.
    for (j = 0; j < bundle_models.count; j++) {
        for (k = bundle->first_parts[j]; k < bundle->first_parts[j + 1]; k++) {
            for (i = k + 1; i < bundle->first_parts[j + 1]; i++) {
                if (bundle->parts[k].shader > bundle->parts[i].shader) {
                    VegetationPart part = bundle->parts[i];

                    bundle->parts[i] = bundle->parts[k];
                    bundle->parts[k] = part;
                }
            }
        }
    }
    for (j = 0; j < bundle_models.count; j++) {
        i = bundle->first_parts[j];

        for (k = 0; k < MAX_BUNDLE_SHADERS; k++) {
            bundle->first_shader_parts[j][k] = i;
            bundle->first_shader_parts[j][k + 1] = bundle->first_parts[j + 1];
            while (i < bundle->first_parts[j + 1] && bundle->parts[i].shader == k)
                i++;
        }
    }
    bundle->part_word_count = 0;
    for (j = 0; j < bundle_models.count; j++) {
        int count = (bundle->first_parts[j + 1] - bundle->first_parts[j] + 31) >> 5;

        if (count > bundle->part_word_count)
            bundle->part_word_count = count;
    }
    if (bundle->measures) {
        RS_modelBundleUseFile(bundle);
    } else {
        for (i = 0; i < bundle_models.count; i++) {
            if (bundle_models.sways[i] & 1) {
                RS_modelBundleMakeSwayFrames(bundle, sway);
                break;
            }
        }
        for (j = 0; j < MAX_BUNDLE_PARTS; j++) {
            batch = bundle->parts[j].batch;
            if (!batch)
                break;
            bundle->parts[j].positions = batch->positions;
            bundle->parts[j].normals = batch->normals;
            bundle->parts[j].texture_coordinates = batch->texture_coordinates;
            batch->positions = bundle->positions;
            batch->normals = bundle->normals;
            batch->texture_coordinates = bundle->texture_coordinates;
        }
    }
    return bundle;
}

// Gives the place of a vertex of a bundle's part.
void RS_modelBundleGetVertex(Vec3 *result, VegetationBundle *bundle, unsigned int part, unsigned int vertex)
{
    const void *positions = bundle->parts[part].positions;
    unsigned int type = bundle->vertex_formats[0] & 3;

    switch (type) {
    case FORMAT_8_BITS: {
        const PackedDirection *bytes = (const PackedDirection *)positions;

        result->u.values[0] = bytes[vertex].x;
        result->u.values[1] = bytes[vertex].y;
        result->u.values[2] = bytes[vertex].z;
        result->RS_scale(1.0f / (1 << (bundle->vertex_formats[0] >> 6 & 31)));
        break;
    }
    case FORMAT_16_BITS: {
        const PackedVec3 *shorts = (const PackedVec3 *)positions;

        result->u.values[0] = shorts[vertex].x;
        result->u.values[1] = shorts[vertex].y;
        result->u.values[2] = shorts[vertex].z;
        result->RS_scale(1.0f / (1 << (bundle->vertex_formats[0] >> 6 & 31)));
        break;
    }
    case FORMAT_FLOAT: {
        const Vec3 *vectors = (const Vec3 *)positions;

        *result = vectors[vertex];
        break;
    }
    }
}

void RS_modelBundleAddPart(VegetationBundle *bundle, VegetationPart *part, ModelMeshBatch *batch, int has_index16, bool sways)
{
    bundle->position_size = 3 << (bundle->vertex_formats[0] & 3);
    bundle->normal_size = 3 << (bundle->vertex_formats[0] >> 2 & 3);
    bundle->texture_coordinate_size = 2 << (bundle->vertex_formats[0] >> 4 & 3);
    // What sways needs its own positions.
    bundle->vertex_count = RS_modelBundleAddItems(&bundle->positions, bundle->vertex_count, &bundle->position_capacity, batch->positions,
                                                  batch->position_count, bundle->position_size, !sways);
    bundle->texture_coordinate_count = RS_modelBundleAddItems(&bundle->texture_coordinates, bundle->texture_coordinate_count,
                                                              &bundle->texture_coordinate_capacity, batch->texture_coordinates, batch->texture_coordinate_count, bundle->texture_coordinate_size, 1);
    DCFlushRange(bundle->positions, bundle->vertex_count * bundle->position_size);
    DCFlushRange(bundle->texture_coordinates, bundle->texture_coordinate_count * bundle->texture_coordinate_size);
    if (batch->normals) {
        bundle->normal_count = RS_modelBundleAddItems(&bundle->normals, bundle->normal_count, &bundle->normal_capacity, batch->normals,
                                                      batch->normal_count, bundle->normal_size, 1);
        DCFlushRange(bundle->normals, bundle->normal_count * bundle->normal_size);
    }

    unsigned char *command = (unsigned char *)batch->display_list.commands;
    unsigned char *end = command + batch->display_list.size;

    part->commands = RS_memAlloc(batch->display_list.size, 0);
    RS_memCopy(part->commands, command, batch->display_list.size);
    while (command < end) {
        switch (*command & 0xf8) { // the lowest bits: the vertex format
        case DISPLAY_LIST_NOP:
            command++;
            break;
        case DISPLAY_LIST_QUADS:
        case DISPLAY_LIST_TRIANGLES:
        case DISPLAY_LIST_TRIANGLE_STRIP:
        case DISPLAY_LIST_TRIANGLE_FAN:
            command++;
            if (has_index16)
                command = (unsigned char *)RS_modelBundleChangeShortIndices(command, bundle, batch);
            else
                command = (unsigned char *)RS_modelBundleChangeByteIndices(command, bundle, batch);
            break;
        }
    }
    DCFlushRange(batch->display_list.commands, batch->display_list.size);
}

// Makes the frames of all models of a bundle that sway in the wind: the positions of all, SWAY_FRAME_COUNT times.
void RS_modelBundleMakeSwayFrames(VegetationBundle *bundle, float sway)
{
    unsigned int type = bundle->vertex_formats[0] & 3;
    float scale = 1.0f;

    if (type != FORMAT_FLOAT)
        scale /= 1 << (bundle->vertex_formats[0] >> 6 & 31);

    float inverse_scale = 1.0f / scale;

    bundle->frame_size = bundle->vertex_count * 3 << type;

    unsigned char *frames = (unsigned char *)RS_memAlloc(bundle->frame_size * SWAY_FRAME_COUNT, 6);
    unsigned int frame_count = SWAY_FRAME_COUNT;
    unsigned int i;

    for (i = 0; i < frame_count; i++)
        RS_memCopy(frames + i * bundle->frame_size, bundle->positions, bundle->frame_size);
    RS_memFree(bundle->positions);
    bundle->positions = frames;
    for (i = 0; i < bundle_models.count; i++) {
        if (bundle_models.sways[i] & 1) {
            unsigned int first = bundle->parts[bundle->first_parts[i]].first_position;
            unsigned char *positions = frames + (3 << type) * first;
            unsigned int count = (i == bundle_models.count - 1 ? bundle->vertex_count
                                  : bundle->parts[bundle->first_parts[i + 1]].first_position) - first;

            RS_modelBundleSwayVertices(bundle, sway, SWAY_FRAME_COUNT, positions, count, type, scale, inverse_scale);
        }
    }
}

// Makes the frames of some positions of a bundle that sway in the wind. Each moves in circles of its own, the farther the farther it is from the trunk.
void RS_modelBundleSwayVertices(VegetationBundle *bundle, float sway, unsigned int frame_count, unsigned char *positions, unsigned int position_count,
                                unsigned int type, float scale, float inverse_scale)
{
    for (unsigned int i = 0; i < position_count; i++) {
        unsigned char *packed = positions + (3 << type) * i;
        Vec3 position;

        RS_vertexUnpackPosition(&position, packed, type, scale);

        float distance = RS_sqrt(position.u.values[0] * position.u.values[0] + position.u.values[2] * position.u.values[2]);
        // Where it is in its circle, from 0 to 1: a different place for each position.
        float x_turn = RS_remainder((position.u.values[0] + position.u.values[1] + position.u.values[2]) * 100.0f, 1.0f);
        float y_turn = RS_remainder((position.u.values[0] + position.u.values[1] + position.u.values[2]) * 200.0f, 1.0f);
        float z_turn = RS_remainder((position.u.values[0] + position.u.values[1] + position.u.values[2]) * 300.0f, 1.0f);

        for (unsigned int frame = 0; frame < frame_count; frame++) {
            Vec3 moved;
            float amplitude = sway * distance;
            float x_offset = sinf(x_turn * 2.0f * 3.1415927f) * 0.0125f;
            moved.u.values[0] = position.u.values[0] + amplitude * x_offset;
            float y_offset = sinf(y_turn * 2.0f * 3.1415927f) * 0.0090909088f;
            moved.u.values[1] = position.u.values[1] + amplitude * y_offset;
            float z_offset = sinf(z_turn * 2.0f * 3.1415927f) * 0.0125f;
            moved.u.values[2] = position.u.values[2] + amplitude * z_offset;
            RS_vertexPackPosition(&moved, packed, type, inverse_scale);
            packed += bundle->frame_size;
            x_turn += 1.0f / (frame_count - 1);
            y_turn += 1.0f / (frame_count - 1);
            z_turn += 1.0f / (frame_count - 1);
        }
    }
}

// Changes the indices of a drawing command, which counted the vertices of the batch, to those of the bundle: for indices with 8 bits. The number of
// vertices, in 16 bits, comes before them.
void *RS_modelBundleChangeByteIndices(void *vertices, VegetationBundle *bundle, ModelMeshBatch *batch)
{
    unsigned char *index = (unsigned char *)vertices;
    unsigned int normal_count = 1;
    unsigned int count = *(unsigned short *)index;

    index += sizeof(unsigned short);
    if (batch->attributes & VERTEX_TANGENTS)
        normal_count = 3;

    for (unsigned int i = 0; i < count; i++) {
        unsigned int old_index = *index;

        *index = RS_findItem(bundle->positions, bundle->vertex_count, batch->positions, old_index, bundle->position_size);
        index++;
        for (unsigned int j = 0; j < normal_count; j++) {
            if (batch->normals) {
                old_index = *index;
                *index = RS_findItem(bundle->normals, bundle->normal_count, batch->normals, old_index, bundle->normal_size);
            }
            index++;
        }
        old_index = *index;
        *index = RS_findItem(bundle->texture_coordinates, bundle->texture_coordinate_count, batch->texture_coordinates, old_index,
            bundle->texture_coordinate_size);
        index++;
    }
    return index;
}

// Changes the indices of a drawing command, which counted the vertices of the batch, to those of the bundle: for indices with 16 bits. The number of
// vertices, in 16 bits, comes before them.
void *RS_modelBundleChangeShortIndices(void *vertices, VegetationBundle *bundle, ModelMeshBatch *batch)
{
    unsigned short *index = (unsigned short *)vertices;
    unsigned int normal_count = 1;
    unsigned int count = *index++;

    if (batch->attributes & VERTEX_TANGENTS)
        normal_count = 3;

    for (unsigned int i = 0; i < count; i++) {
        unsigned int old_index = *index;

        *index = RS_findItem(bundle->positions, bundle->vertex_count, batch->positions, old_index, bundle->position_size);
        index++;
        for (unsigned int j = 0; j < normal_count; j++) {
            if (batch->normals) {
                old_index = *index;
                *index = RS_findItem(bundle->normals, bundle->normal_count, batch->normals, old_index, bundle->normal_size);
            }
            index++;
        }
        old_index = *index;
        *index = RS_findItem(bundle->texture_coordinates, bundle->texture_coordinate_count, batch->texture_coordinates, old_index,
            bundle->texture_coordinate_size);
        index++;
    }
    return index;
}

// Lets the parts of a bundle use the finished vertices and drawing commands of its file.
void RS_modelBundleUseFile(VegetationBundle *bundle)
{
    VegetationMeasures *file = bundle->measures;

    if (!file->is_ready) {
        if (file->positions)
            file->positions = (void *)((int)file->positions + (int)file);
        if (file->normals)
            file->normals = (void *)((int)file->normals + (int)file);
        if (file->texture_coordinates)
            file->texture_coordinates = (void *)((int)file->texture_coordinates + (int)file);
        if (file->measures)
            file->measures = (unsigned char *)((int)file->measures + (int)file);
        if (file->commands)
            file->commands = (unsigned char *)((int)file->commands + (int)file);
        if (file->command_sizes)
            file->command_sizes = (int *)((int)file->command_sizes + (int)file);
        file->is_ready = 1;
    }
    bundle->frame_size = file->frame_size;

    int offset = 0;
    ModelMeshBatch *batch;

    for (unsigned int i = 0; i < MAX_BUNDLE_PARTS && (batch = bundle->parts[i].batch); i++) {
        batch->positions = file->positions;
        batch->normals = file->normals;
        batch->texture_coordinates = file->texture_coordinates;
        batch->display_list.commands = file->commands + offset;
        batch->display_list.size = file->command_sizes[i];
        offset += file->command_sizes[i];
    }
}

// Starts a new bundle of models: none are chosen yet.
void RS_modelBundleStart()
{
    RS_memClear(&bundle_models, sizeof(bundle_models));
}

// Adds a model to those that RS_modelBundleCreate puts together. Returns its number.
unsigned char RS_modelBundleAddModel(MiniInstance *model, int sways)
{
    unsigned int number = bundle_models.count;

    bundle_models.models[number] = model;
    bundle_models.sways[number] = sways;
    bundle_models.count++;
    return number;
}

// Frees a bundle, and gives its models back the vertices and drawing commands of their own.
void RS_modelBundleFree(VegetationBundle *bundle)
{
    if (bundle->measures) {
        RS_memFree(bundle);
    } else {
        ModelMeshBatch *batch;

        for (unsigned int i = 0; i < MAX_BUNDLE_PARTS && (batch = bundle->parts[i].batch); i++) {
            batch->positions = bundle->parts[i].positions;
            batch->normals = bundle->parts[i].normals;
            batch->texture_coordinates = bundle->parts[i].texture_coordinates;
            RS_memCopy(batch->display_list.commands, bundle->parts[i].commands, batch->display_list.size);
            DCFlushRange(batch->display_list.commands, batch->display_list.size);
            RS_memFree(bundle->parts[i].commands);
        }
        RS_memFree(bundle->positions);
        RS_memFree(bundle->normals);
        if (bundle->texture_coordinates)
            RS_memFree(bundle->texture_coordinates);
        RS_memFree(bundle);
    }
}

// Sets up the graphics chip for the models of a bundle.
void RS_modelBundleSetupDraw(VegetationBundle *bundle)
{
    RS_materialPrepareDraw(bundle->material_flags);
    RS_lightsUseGlobal();
    GXSetCurrentMtx(0);
    RS_vertexFormatsSet(&drawn_vertex_formats, bundle->vertex_formats, bundle->vertex_format_count, 0);
    RS_vertexFormatsSetArrays(&drawn_vertex_formats, bundle->parts[0].batch);
}

// Sets up the graphics chip for one of the materials of a bundle.
void RS_modelBundleSetupMaterial(VegetationBundle *bundle, int material, const Color *color, int render_flags, int keeps_material, int fog_mask)
{
    RS_vertexFormatsSetAttributes(&drawn_vertex_formats, bundle->attributes[material], 1);
    if (!keeps_material) {
        if (render_flags) {
            int flags = bundle->shaders[material]->flags;

            bundle->shaders[material]->flags = flags | render_flags;
            RS_materialSetupDraw(bundle->shaders[material], color ? color : &render_state->white, 0, 0, 512, 0, 0.0f, fog_mask);
            bundle->shaders[material]->flags = flags;
        } else {
            RS_materialSetupDraw(bundle->shaders[material], color ? color : &render_state->white, 0, 0, 512, 0, 0.0f, fog_mask);
        }
    }
    if (gx_state->dirty_state)
        fn_7F638140();
}

// Returns how many vertices a part of a bundle has.
unsigned int RS_modelBundleGetVertexCount(VegetationBundle *bundle, unsigned int part)
{
    return bundle->parts[part].batch->position_count;
}

// Adds something to an array of a bundle: the positions, normals or texture coordinates of a batch. Returns how many there are then.
int RS_modelBundleAddItems(void **array, unsigned short count, unsigned short *capacity, const void *added, unsigned short added_count,
                           unsigned int size, int only_new)
{
    unsigned char *items = (unsigned char *)*array;
    const unsigned char *new_items = (const unsigned char *)added;

    if (!items) {
        *array = RS_memAlloc(added_count * size, 6);
        RS_memCopy(*array, added, added_count * size);
        *capacity = added_count;
        return added_count;
    }
    for (unsigned int i = 0; i < added_count; i++) {
        if (only_new) {
            unsigned int j;

            for (j = 0; j < count; j++) {
                if (!RS_memCompare(new_items + i * size, items + j * size, size))
                    break;
            }
            if (j != count)
                continue;
        }
        count++;
        if (count > *capacity) {
            *capacity += 256;

            unsigned char *larger = (unsigned char *)RS_memAlloc(*capacity * size, 6);

            RS_memCopy(larger, items, (count - 1) * size);
            RS_memFree(items);
            *array = larger;
            items = larger;
        }
        RS_memCopy(items + (count - 1) * size, new_items + i * size, size);
    }
    return count;
}

// Unpacks the position of a vertex.
void RS_vertexUnpackPosition(Vec3 *result, const void *position, unsigned int type, float scale)
{
    switch (type) {
    case FORMAT_8_BITS: {
        const PackedDirection *bytes = (const PackedDirection *)position;

        result->u.values[0] = scale * bytes->x;
        result->u.values[1] = scale * bytes->y;
        result->u.values[2] = scale * bytes->z;
        break;
    }
    case FORMAT_16_BITS: {
        const PackedVec3 *shorts = (const PackedVec3 *)position;

        result->u.values[0] = scale * shorts->x;
        result->u.values[1] = scale * shorts->y;
        result->u.values[2] = scale * shorts->z;
        break;
    }
    case FORMAT_FLOAT:
        *result = *(const Vec3 *)position;
        break;
    }
}

// Packs the position of a vertex.
void RS_vertexPackPosition(const Vec3 *position, void *result, unsigned int type, float scale)
{
    switch (type) {
    case FORMAT_8_BITS: {
        PackedDirection *bytes = (PackedDirection *)result;

        bytes->x = (signed char)(position->u.values[0] * scale);
        bytes->y = (signed char)(position->u.values[1] * scale);
        bytes->z = (signed char)(position->u.values[2] * scale);
        break;
    }
    case FORMAT_16_BITS: {
        PackedVec3 *shorts = (PackedVec3 *)result;

        shorts->x = (short)(position->u.values[0] * scale);
        shorts->y = (short)(position->u.values[1] * scale);
        shorts->z = (short)(position->u.values[2] * scale);
        break;
    }
    case FORMAT_FLOAT:
        *(Vec3 *)result = *position;
        break;
    }
}

// Does nothing. Its one caller gives it how big the trees of a kind are.
void RS_modelBundleSaveMeasures(VegetationBundle *, unsigned int, const float *, int) {}

// Returns the measures of a kind of tree, from the file.
const float *RS_modelBundleGetMeasures(VegetationBundle *bundle, unsigned int tree)
{
    return bundle->measures->RS_getMeasures(tree);
}

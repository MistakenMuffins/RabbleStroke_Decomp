#include "cutscene/cutscene.h"
#include "models/model_file.h"
#include "objects/cloth.h"

// Turns the offsets in the meshes of a model's file into addresses. Returns how many bytes an instance needs for moved vertices, or 0.
int RS_modelMeshesOffsetsToAddresses(ModelMeshData *file, ModelMeshes *meshes, const ModelMeshes *other)
{
    const ModelMeshData *other_file = 0;
    unsigned int max_count = 0;
    int total = 0;
    unsigned int i;

    meshes->data = file;
    if (other)
        other_file = other->data;

    RS_FIX_OFFSET(meshes->data->binds, file);
    RS_FIX_OFFSET(meshes->data->meshes, file);
    RS_FIX_OFFSET(meshes->data->second_meshes, file);
    if (meshes->data->lod_groups) {
        RS_FIX_OFFSET(meshes->data->lod_groups, file);
        for (i = 0; i < meshes->data->lod_group_count; i++)
            RS_FIX_OFFSET(meshes->data->lod_groups[i].distances, file);
    }

    ModelNodeMixGroup *part = &meshes->data->first_group;
    for (i = 0; i < meshes->data->group_count; i++) {
        RS_FIX_OFFSET(part->next, file);
        for (unsigned int j = 0; j < part->drawn_matrix_count + part->mixed_matrix_count; j++)
            RS_FIX_OFFSET(part->items[j].nodes, file);
        total += part->mixed_matrix_count + part->drawn_matrix_count;
        part = part->next;
    }

    for (i = 0; i < 2; i++) {
        for (ModelMesh *mesh = i == 0 ? meshes->data->meshes : meshes->data->second_meshes; mesh; mesh = mesh->next) {
            RS_FIX_OFFSET(mesh->next, file);
            RS_FIX_OFFSET(mesh->first_part, file);
            for (ModelMeshPart *mesh_part = mesh->first_part; mesh_part; mesh_part = mesh_part->next) {
                RS_FIX_OFFSET(mesh_part->next, file);
                RS_FIX_OFFSET(mesh_part->batches, file);
                for (ModelMeshBatchList *list = mesh_part->batches; list; list = list->next) {
                    RS_FIX_OFFSET(list->next, file);
                    RS_FIX_OFFSET(list->batch, file);
                    ModelMeshBatch *batch = list->batch;
                    if (!batch->is_ready) {
                        batch->is_ready = 1;
                        RS_FIX_OFFSET(batch->nodes, file);
                        RS_vertexOffsetToAddress(batch->positions, file, other_file);
                        RS_vertexOffsetToAddress(batch->normals, file, other_file);
                        RS_vertexOffsetToAddress(batch->colors, file, other_file);
                        RS_vertexOffsetToAddress(batch->texture_coordinates, file, other_file);
                        RS_FIX_OFFSET(batch->bounds, file);
                        RS_FIX_OFFSET(batch->display_list.commands, file);
                        if (batch->moved_vertices > max_count)
                            max_count = batch->moved_vertices;
                    }
                }
            }
        }
    }

    if (meshes->data->occluders) {
        RS_FIX_OFFSET(meshes->data->occluders, file);
        for (ModelHidingShape *item = meshes->data->occluders; item; item = item->next) {
            RS_FIX_OFFSET(item->next, file);
            RS_FIX_OFFSET(item->corners, file);
            RS_FIX_OFFSET(item->edges, file);
        }
    }
    RS_FIX_OFFSET(meshes->data->sphere, file);
    RS_FIX_OFFSET(meshes->data->oriented_box, file);
    RS_FIX_OFFSET(meshes->data->bounding_box, file);

    if (!total)
        return 0;
    int count = meshes->data->group_count + 1;
    count += max_count;
    return count * sizeof(Vec3);
}

// Turns the addresses in the meshes of a model back into offsets, as they are in its file: the opposite of RS_modelMeshesOffsetsToAddresses.
void RS_modelMeshesAddressesToOffsets(ModelMeshData *file, ModelMeshes *meshes)
{
    unsigned int i;

    RS_FIX_ADDRESS(meshes->data->sphere, file);
    RS_FIX_ADDRESS(meshes->data->oriented_box, file);
    RS_FIX_ADDRESS(meshes->data->bounding_box, file);

    if (meshes->data->occluders) {
        ModelHidingShape *next;
        for (ModelHidingShape *item = meshes->data->occluders; item; item = next) {
            next = item->next;
            RS_FIX_ADDRESS(item->next, file);
            RS_FIX_ADDRESS(item->corners, file);
            RS_FIX_ADDRESS(item->edges, file);
        }
        RS_FIX_ADDRESS(meshes->data->occluders, file);
    }

    for (i = 0; i < 2; i++) {
        ModelMesh *next_mesh;
        for (ModelMesh *mesh = i == 0 ? meshes->data->meshes : meshes->data->second_meshes; mesh; mesh = next_mesh) {
            ModelMeshPart *next_part;
            for (ModelMeshPart *part = mesh->first_part; part; part = next_part) {
                ModelMeshBatchList *next_list;
                for (ModelMeshBatchList *list = part->batches; list; list = next_list) {
                    ModelMeshBatch *batch = list->batch;
                    if (batch->is_ready) {
                        batch->is_ready = 0;
                        RS_FIX_ADDRESS(batch->nodes, file);
                        RS_FIX_ADDRESS(batch->positions, file);
                        RS_FIX_ADDRESS(batch->normals, file);
                        RS_FIX_ADDRESS(batch->colors, file);
                        RS_FIX_ADDRESS(batch->texture_coordinates, file);
                        RS_FIX_ADDRESS(batch->bounds, file);
                        RS_FIX_ADDRESS(batch->display_list.commands, file);
                    }
                    next_list = list->next;
                    RS_FIX_ADDRESS(list->next, file);
                    RS_FIX_ADDRESS(list->batch, file);
                }
                next_part = part->next;
                RS_FIX_ADDRESS(part->next, file);
                RS_FIX_ADDRESS(part->batches, file);
            }
            next_mesh = mesh->next;
            RS_FIX_ADDRESS(mesh->next, file);
            RS_FIX_ADDRESS(mesh->first_part, file);
        }
    }

    ModelNodeMixGroup *item = &meshes->data->first_group;
    for (i = 0; i < meshes->data->group_count; i++) {
        for (unsigned int j = 0; j < item->drawn_matrix_count + item->mixed_matrix_count; j++)
            RS_FIX_ADDRESS(item->items[j].nodes, file);
        ModelNodeMixGroup *old = item;
        item = item->next;
        RS_FIX_ADDRESS(old->next, file);
    }

    if (meshes->data->lod_groups) {
        for (i = 0; i < meshes->data->lod_group_count; i++)
            RS_FIX_ADDRESS(meshes->data->lod_groups[i].distances, file);
        RS_FIX_ADDRESS(meshes->data->lod_groups, file);
    }
    RS_FIX_ADDRESS(meshes->data->binds, file);
    RS_FIX_ADDRESS(meshes->data->meshes, file);
    RS_FIX_ADDRESS(meshes->data->second_meshes, file);
}

// Turns the offsets in the shapes of a model's file into addresses.
void RS_modelShapesOffsetsToAddresses(ModelShapes *file)
{
    RS_FIX_OFFSET(file->points, file);
    RS_FIX_OFFSET(file->normals, file);
    RS_FIX_OFFSET(file->unk_10, file);
    RS_FIX_OFFSET(file->unk_c, file);
    RS_FIX_OFFSET(file->unk_8, file);
    RS_FIX_OFFSET(file->unk_14, file);
    for (unsigned int i = 0; i < file->count; i++) {
        RS_FIX_OFFSET(file->shapes[i], file);
        ModelShape *shape = file->shapes[i];
        for (unsigned int j = 0; j < shape->part_count; j++) {
            if (shape->parts[j].tree) {
                shape->parts[j].tree = RS_offsetToAddress(shape->parts[j].tree, file);
                ModelShapeNode *root = &shape->parts[j].tree->root;
                RS_FIX_OFFSET(root->volumes.volumes, file);
                for (unsigned int k = 0; k < 8; k++) {
                    if (root->children[k]) {
                        root->children[k] = RS_offsetToAddress(root->children[k], file);
                        RS_modelShapeNodeOffsetsToAddresses(root->children[k], file);
                    }
                }
            }
        }
    }
}

// Turns the addresses in the shapes of a model back into offsets, as they are in its file: the opposite of RS_modelShapesOffsetsToAddresses.
void RS_modelShapesAddressesToOffsets(ModelShapes *file)
{
    for (unsigned int i = 0; i < file->count; i++) {
        ModelShape *shape = file->shapes[i];
        for (unsigned int j = 0; j < shape->part_count; j++) {
            if (shape->parts[j].tree) {
                ModelShapeNode *root = &shape->parts[j].tree->root;
                for (unsigned int k = 0; k < 8; k++) {
                    if (root->children[k]) {
                        RS_modelShapeNodeAddressesToOffsets(root->children[k], file);
                        RS_FIX_ADDRESS(root->children[k], file);
                    }
                }
                RS_FIX_ADDRESS(root->volumes.volumes, file);
                RS_FIX_ADDRESS(shape->parts[j].tree, file);
            }
        }
        RS_FIX_ADDRESS(file->shapes[i], file);
    }
    RS_FIX_ADDRESS(file->points, file);
    RS_FIX_ADDRESS(file->normals, file);
    RS_FIX_ADDRESS(file->unk_10, file);
    RS_FIX_ADDRESS(file->unk_c, file);
    RS_FIX_ADDRESS(file->unk_8, file);
    RS_FIX_ADDRESS(file->unk_14, file);
}

// Turns the offsets in the nodes of a model's file into addresses, also in the code that the file brings along. Returns how much memory an instance needs for them.
int RS_modelNodesOffsetsToAddresses(ModelNodeData *file, ModelNodes *nodes, int *node_count, int *other_count)
{
    unsigned int i;

    RS_FIX_OFFSET(file->nodes, file);
    RS_FIX_OFFSET(file->code_places, file);
    file->code = RS_offsetToAddress(file->code, file); // there is always some
    RS_FIX_OFFSET(file->unk_18, file);
    RS_FIX_OFFSET(file->rest_values, file);
    RS_FIX_OFFSET(file->rest_nodes, file);
    RS_FIX_OFFSET(file->rest_joints, file);
    RS_FIX_OFFSET(file->rest_cameras, file);
    RS_FIX_OFFSET(file->rest_lights, file);

    if (file->events) {
        RS_FIX_OFFSET(file->events, file);
        RS_FIX_OFFSET(file->event_texts, file);
        for (i = 0; i < file->event_count; i++)
            RS_FIX_OFFSET(file->events[i].times, file);
    }
    if (file->unk_5c) {
        RS_FIX_OFFSET(file->unk_5c, file);
        for (i = 0; i < file->unk_58; i++)
            RS_FIX_OFFSET(file->unk_5c[i].unk_0, file);
    }
    if (file->unk_18) {
        for (i = 0; i < file->unk_14; i++)
            RS_FIX_OFFSET(file->unk_18[i].unk_4, file);
    }
    if (file->unk_64) {
        RS_FIX_OFFSET(file->unk_64, file);
        for (i = 0; i < file->unk_60; i++)
            RS_FIX_OFFSET(file->unk_64[i], file);
    }
    for (unsigned int list = 0; list < 2; list++) {
        if (file->joint_connections[list].items) {
            RS_FIX_OFFSET(file->joint_connections[list].items, file);
            for (i = 0; i < file->joint_connections[list].count; i++)
                RS_FIX_OFFSET(file->joint_connections[list].items[i].links, file);
        }
    }
    RS_FIX_OFFSET(file->rest_curves, file);
    RS_FIX_OFFSET(file->standing_places, file);
    RS_FIX_OFFSET(file->standing_matrices, file);

    for (i = 0; i < file->code_place_count; i++) {
        const ModelCodePlace *place = &file->code_places[i];
        unsigned char *code = file->code;
        int offset = place->offset;
        switch (place->kind) {
        case CODE_ADDRESS:
            *(int *)&code[offset] += (int)code;
            break;
        case CODE_ADDRESS_HIGH: {
            // The processor takes the low half as a number with a sign, so the high one is 1 more if that is below 0.
            unsigned int address = (*(unsigned short *)&code[offset] << 16 | place->low) + (int)code;
            *(unsigned short *)&code[offset] = (address & 0x8000) ? (address >> 16) + 1 : address >> 16;
            break;
        }
        case CODE_ADDRESS_LOW:
            *(unsigned short *)&code[offset] += (unsigned short)(int)file->code;
            break;
        }
    }
    DCFlushRange(file->code, file->code_size);
    ICInvalidateRange(file->code, file->code_size);

    nodes->data = file;
    *node_count = file->node_count;
    *other_count = file->node_count;
    return file->curve_count * 16 + file->transform_count * 104 + file->joint_count * 80 + file->camera_count * 28 + file->light_count * 24
        + file->rest_values_size;
}

// Turns the addresses in the nodes of a model back into offsets, as they are in its file: the opposite of RS_modelNodesOffsetsToAddresses.
void RS_modelNodesAddressesToOffsets(ModelNodeData *file)
{
    unsigned int i;

    for (i = 0; i < file->code_place_count; i++) {
        const ModelCodePlace *place = &file->code_places[i];
        unsigned char *code = file->code;
        int offset = place->offset;
        switch (place->kind) {
        case CODE_ADDRESS:
            *(int *)&code[offset] -= (int)code;
            break;
        case CODE_ADDRESS_HIGH: {
            unsigned int address = (int)code + place->low;
            if (address & 0x8000) {
                int high = *(unsigned short *)&code[offset];
                high--;
                high -= address >> 16;
                *(unsigned short *)&code[offset] = high;
            } else {
                *(unsigned short *)&code[offset] -= address >> 16;
            }
            break;
        }
        case CODE_ADDRESS_LOW:
            *(unsigned short *)&code[offset] -= (unsigned short)(int)file->code;
            break;
        }
    }

    RS_FIX_ADDRESS(file->standing_places, file);
    RS_FIX_ADDRESS(file->standing_matrices, file);
    RS_FIX_ADDRESS(file->rest_curves, file);
    for (unsigned int list = 0; list < 2; list++) {
        if (file->joint_connections[list].items) {
            for (i = 0; i < file->joint_connections[list].count; i++)
                RS_FIX_ADDRESS(file->joint_connections[list].items[i].links, file);
            RS_FIX_ADDRESS(file->joint_connections[list].items, file);
        }
    }
    if (file->unk_64) {
        for (i = 0; i < file->unk_60; i++)
            RS_FIX_ADDRESS(file->unk_64[i], file);
        RS_FIX_ADDRESS(file->unk_64, file);
    }
    if (file->unk_18) {
        for (i = 0; i < file->unk_14; i++)
            RS_FIX_ADDRESS(file->unk_18[i].unk_4, file);
    }
    if (file->unk_5c) {
        for (i = 0; i < file->unk_58; i++)
            RS_FIX_ADDRESS(file->unk_5c[i].unk_0, file);
        RS_FIX_ADDRESS(file->unk_5c, file);
    }
    if (file->events) {
        for (i = 0; i < file->event_count; i++)
            RS_FIX_ADDRESS(file->events[i].times, file);
        RS_FIX_ADDRESS(file->events, file);
        RS_FIX_ADDRESS(file->event_texts, file);
    }
    RS_FIX_ADDRESS(file->unk_18, file);
    RS_FIX_ADDRESS(file->rest_values, file);
    RS_FIX_ADDRESS(file->rest_nodes, file);
    RS_FIX_ADDRESS(file->rest_joints, file);
    RS_FIX_ADDRESS(file->rest_cameras, file);
    RS_FIX_ADDRESS(file->rest_lights, file);
    file->code = RS_addressToOffset(file->code, file);
    RS_FIX_ADDRESS(file->nodes, file);
    RS_FIX_ADDRESS(file->code_places, file);
}

// Turns the offsets in a node of a shape into addresses, and in all nodes below it.
void RS_modelShapeNodeOffsetsToAddresses(ModelShapeNode *node, ModelShapes *file)
{
    RS_FIX_OFFSET(node->volumes.volumes, file);
    for (unsigned int i = 0; i < 8; i++) {
        if (node->children[i]) {
            node->children[i] = RS_offsetToAddress(node->children[i], file);
            RS_modelShapeNodeOffsetsToAddresses(node->children[i], file);
        }
    }
}

// Turns the addresses in a node of a shape back into offsets, and in all nodes below it.
void RS_modelShapeNodeAddressesToOffsets(ModelShapeNode *node, ModelShapes *file)
{
    for (unsigned int i = 0; i < 8; i++) {
        if (node->children[i]) {
            RS_modelShapeNodeAddressesToOffsets(node->children[i], file);
            RS_FIX_ADDRESS(node->children[i], file);
        }
    }
    RS_FIX_ADDRESS(node->volumes.volumes, file);
}

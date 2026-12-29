#include "arcade/arcade.h"
#include "math_asm.h"
#include "models/mesh_draw.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "objects/object_table.h"

enum { MAX_SHAPE_CORNERS = 32, MAX_SHAPE_EDGES = 32 };

// Tells the graphics chip about the vertex formats of a mesh, and keeps how big their parts are. A format has the types of its parts in its low bits
// (two bits each: 0 for 8 bits, 1 for 16 bits, 2 for floats), how many bits of each are behind the point, and what the normals have besides.
void RS_vertexFormatsSet(VertexFormats *drawer, const int *formats, unsigned int format_count, int skipped)
{
    drawer->skipped = skipped;
    drawer->count = format_count;
    for (unsigned int i = 0; i < format_count; i++) {
        unsigned int format = formats[i];

        GXSetVtxAttrFmt(i, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
        if (!(format & FORMAT_MOVED)) {
            switch (format & 3) {
            case FORMAT_8_BITS:
                GXSetVtxAttrFmt(i, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, format >> 6 & 31);
                drawer->position_sizes[i] = 3;
                break;
            case FORMAT_16_BITS:
                GXSetVtxAttrFmt(i, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S16, format >> 6 & 31);
                drawer->position_sizes[i] = 6;
                break;
            case FORMAT_FLOAT:
                GXSetVtxAttrFmt(i, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
                drawer->position_sizes[i] = 12;
                break;
            }
        } else {
            switch (format & 3) {
            case FORMAT_8_BITS:
                drawer->source_sizes[i] = 3;
                drawer->position_types[i] = PACKED_FORMAT(PACKED_S8, format >> 6 & 31);
                drawer->end_marks[i] = 0x80808080;
                break;
            case FORMAT_16_BITS:
                drawer->source_sizes[i] = 6;
                drawer->position_types[i] = PACKED_FORMAT(PACKED_S16, format >> 6 & 31);
                drawer->end_marks[i] = 0x80008000;
                break;
            case FORMAT_FLOAT:
                drawer->source_sizes[i] = 12;
                drawer->position_types[i] = 0;
                drawer->end_marks[i] = 0x7f800000;
                break;
            }
            drawer->position_sizes[i] = 12;
            GXSetVtxAttrFmt(i, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
        }

        int normal_kind = format & FORMAT_TANGENTS ? NORMAL_AND_TANGENTS_3 : NORMAL_ALONE;
        if (normal_kind == NORMAL_AND_TANGENTS_3 && skipped & SKIP_TANGENTS)
            normal_kind = NORMAL_ALONE;
        int fraction_bits;
        switch (format >> 2 & 3) {
        case FORMAT_8_BITS:
            fraction_bits = format >> 11 & 31;
            GXSetVtxAttrFmt(i, ATTRIBUTE_NORMAL, normal_kind, NUMBER_S8, fraction_bits);
            drawer->normal_sizes[i] = 3;
            drawer->normal_types[i] = PACKED_FORMAT(PACKED_S8, fraction_bits);
            break;
        case FORMAT_16_BITS:
            fraction_bits = format >> 11 & 31;
            GXSetVtxAttrFmt(i, ATTRIBUTE_NORMAL, normal_kind, NUMBER_S16, fraction_bits);
            drawer->normal_sizes[i] = 6;
            drawer->normal_types[i] = PACKED_FORMAT(PACKED_S16, fraction_bits);
            break;
        case FORMAT_FLOAT:
            GXSetVtxAttrFmt(i, ATTRIBUTE_NORMAL, normal_kind, NUMBER_F32, 0);
            drawer->normal_sizes[i] = 12;
            drawer->normal_types[i] = 0;
            break;
        }

        switch (format >> 4 & 3) {
        case FORMAT_8_BITS:
            GXSetVtxAttrFmt(i, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, format >> 16 & 31);
            drawer->texture_coordinate_sizes[i] = 2;
            break;
        case FORMAT_16_BITS:
            GXSetVtxAttrFmt(i, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S16, format >> 16 & 31);
            drawer->texture_coordinate_sizes[i] = 4;
            break;
        case FORMAT_FLOAT:
            GXSetVtxAttrFmt(i, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
            drawer->texture_coordinate_sizes[i] = 8;
            break;
        }
    }
}

// Tells the graphics chip which parts the vertices of a batch have, and how wide the index of each is.
void RS_vertexFormatsSetAttributes(VertexFormats *drawer, unsigned short attributes, unsigned int texture_count)
{
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, attributes & VERTEX_POSITION_INDEX16 ? STORED_AS_INDEX_16 : STORED_AS_INDEX_8);
    if (drawer->skipped)
        attributes = RS_vertexFormatsSkipAttributes(drawer, attributes, texture_count);
    if (attributes & VERTEX_TANGENTS)
        GXSetVtxDesc(ATTRIBUTE_NORMAL_AND_TANGENTS, attributes & VERTEX_NORMAL_INDEX16 ? STORED_AS_INDEX_16 : STORED_AS_INDEX_8);
    else if (attributes & VERTEX_NORMAL)
        GXSetVtxDesc(ATTRIBUTE_NORMAL, attributes & VERTEX_NORMAL_INDEX16 ? STORED_AS_INDEX_16 : STORED_AS_INDEX_8);
    if (attributes & VERTEX_COLOR)
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, attributes & VERTEX_COLOR_INDEX16 ? STORED_AS_INDEX_16 : STORED_AS_INDEX_8);
    if (attributes & VERTEX_TEXTURE) {
        for (unsigned char i = 0; i < texture_count; i++)
            GXSetVtxDesc(ATTRIBUTE_TEXTURE_0 + i, attributes & VERTEX_TEXTURE_INDEX16 ? STORED_AS_INDEX_16 : STORED_AS_INDEX_8);
    }
}

// Has the graphics chip read some bytes of each vertex as a color.
static inline void RS_readAsColor(VertexFormats *drawer, unsigned int size)
{
    unsigned int i;

    if (size == 1) {
        for (i = 0; i < drawer->count; i++)
            GXSetVtxAttrFmt(i, ATTRIBUTE_COLOR_0, COLOR_WITHOUT_ALPHA, COLOR_AS_RGB565, 0);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_AS_INDEX_8);
        fn_7F637410(ATTRIBUTE_COLOR_0, white_vertex_bytes, 1);
    } else {
        int types[2]; // of the first and of the second color
        if (size <= 4) {
            types[0] = size - 2 + COLOR_AS_RGB565;
        } else if (size == 5) {
            types[0] = COLOR_AS_RGB8;
            types[1] = COLOR_AS_RGB565;
        } else {
            types[0] = COLOR_AS_RGBX8;
            types[1] = size - 6 + COLOR_AS_RGB565;
        }
        for (i = 0; i < drawer->count; i++) {
            GXSetVtxAttrFmt(i, ATTRIBUTE_COLOR_0, COLOR_WITHOUT_ALPHA, types[0], 0);
            if (size > 4)
                GXSetVtxAttrFmt(i, ATTRIBUTE_COLOR_1, COLOR_WITHOUT_ALPHA, types[1], 0);
        }
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY);
        if (size > 4)
            GXSetVtxDesc(ATTRIBUTE_COLOR_1, STORED_DIRECTLY);
    }
}

// Leaves out what the vertices of a batch have but the drawing does not need. The bytes are in the drawing commands all the same, so they are read as a
// color that nobody looks at. Returns the flags of what is left.
unsigned short RS_vertexFormatsSkipAttributes(VertexFormats *drawer, unsigned short attributes, unsigned int)
{
    int normal_size = attributes & VERTEX_NORMAL_INDEX16 ? 2 : 1;
    int normal_count = attributes & VERTEX_TANGENTS ? 3 : 1;
    int texture_size = attributes & VERTEX_TEXTURE ? (attributes & VERTEX_TEXTURE_INDEX16 ? 2 : 1) : 0;
    int color_size = attributes & VERTEX_COLOR ? (attributes & VERTEX_COLOR_INDEX16 ? 2 : 1) : 0;
    unsigned int size = 0; // of what is left out
    unsigned short result = attributes;

    if (drawer->skipped & SKIP_NORMALS) {
        size = normal_size * normal_count;
        attributes = result & ~(VERTEX_NORMAL | VERTEX_TANGENTS);
    } else if (drawer->skipped & SKIP_TANGENTS && normal_count == 3) {
        size = normal_size * 2;
        attributes = result & ~VERTEX_TANGENTS;
    }
    if (drawer->skipped & SKIP_COLORS)
        size += color_size;
    if (drawer->skipped & SKIP_TEXTURE) {
        size += texture_size;
        attributes &= ~VERTEX_TEXTURE;
    }
    if (size != 0 && attributes != result) {
        // Two colors have eight bytes at the most.
        if (size > 8) {
            size -= texture_size;
            attributes |= VERTEX_TEXTURE;
        }
        attributes &= ~VERTEX_COLOR;
        RS_readAsColor(drawer, size);
        result = attributes;
    }
    return result;
}

// Draws batches of a model with one material. alphas: how solid each batch is, or 0 for the alpha of the color. The nodes' matrices are in arrays that the
// graphics chip reads by itself; only if the material wants longer normals it gets those from here.
void RS_meshDrawBatches(VertexFormats *drawer, ModelMeshBatchList **batches, const unsigned char *alphas, unsigned int count, Color color,
                        Material *material, int has_nodes, const unsigned char *normal_matrices, int normal_matrix_size, int flags, ModelShade *shade, int detail, int needs_arrays, unsigned char fog_mask, AnimState *animation, float scale)
{
    if (!(flags & MESH_NO_MATERIAL) && !material->color.a)
        return;
    if (flags & MESH_UNK_2000 && !(material->unk_18 & 1))
        return;
    if (detail & (DETAIL_UNK_80000000 | DETAIL_UNK_40000000) && !(detail & DETAIL_UNK_80000000 && (material->kind & 2 || material->flags & 2))
        && !(detail & DETAIL_UNK_40000000 && material->flags & 0x1000000))
        return;

    int attributes = 0xffff;
    float normal_scale;
    color.a = alphas ? *alphas : 255;
    if (!(flags & MESH_NO_MATERIAL))
        normal_scale = RS_materialSetupDraw(material, &color, batches[0]->batch->attributes & VERTEX_COLOR ? 1 : 0, shade, detail, flags >> 9 & 1,
                                            scale, fog_mask);
    else
        normal_scale = 0.0f;

    int node = 0xffff;
    for (unsigned int i = 0; i < count; i++, batches++) {
        if (alphas && !*alphas)
            continue;
        ModelMeshBatchList *list = *batches;
        ModelMeshBatch *batch = list->batch;
        if (attributes != batch->attributes) {
            attributes = batch->attributes;
            RS_vertexFormatsSetAttributes(drawer, attributes, (unsigned char)(batch->last_texture + 1));
        }
        if (!(flags & MESH_NO_MATERIAL) && alphas && color.a != *alphas) {
            color.a = *alphas;
            RS_constantColorSetAlpha(0, color.a);
        }

        if (has_nodes) {
            if (batch->node_count == 1) {
                if (normal_scale != 0.0f) {
                    fn_7F63C510(batch->nodes[0], 0);
                    fn_8003BA38((const float (*)[3])&normal_matrices[batch->nodes[0] * normal_matrix_size], 0, normal_scale);
                    fn_7F63C6AC(batch->nodes[0], 30, 0);
                } else {
                    fn_7F63C510(batch->nodes[0], 0);
                    fn_7F63C590(batch->nodes[0], 0);
                    fn_7F63C6AC(batch->nodes[0], 30, 0);
                }
                node = 0xffff;
            } else {
                if (node != list->node) {
                    fn_7F63C510(list->node, 0);
                    if (normal_scale != 0.0f)
                        fn_8003BA38((const float (*)[3])&normal_matrices[list->node * normal_matrix_size], 0, normal_scale);
                    else
                        fn_7F63C590(list->node, 0);
                    fn_7F63C6AC(list->node, 30, 0);
                    node = list->node;
                }
                if (batch->node_count != 0 && !RS_meshMoveVertices(drawer, batch, list->group, animation))
                    return;
            }
        } else if (normal_scale > 0.0f) {
            fn_8003BAAC(drawer->normal_matrix, 0, normal_scale);
            normal_scale = 0.0f;
        }

        if (needs_arrays) {
            if (batch->node_count <= 1)
                RS_setBatchArrays(drawer, batch);
            RS_setBatchColors(drawer, batch);
        }
        GXSetClipMode(0);
        GXCallDisplayList(batch->display_list.commands, batch->display_list.size);
        if (alphas)
            alphas++;
    }
}

// What follows after an array whose size is only known here: in the file the weights of the nodes, in the frame's memory the normals after the positions.
static inline const unsigned char *RS_getAfterArray(const void *array, unsigned int size)
{
    const unsigned char *bytes = (const unsigned char *)array;

    return &bytes[size];
}

// Tells the graphics chip where the positions and normals of a batch are whose vertices hang on several nodes. The processor moves them first, once in a
// frame for each instance. Returns 0 if there is no memory for them.
int RS_meshMoveVertices(VertexFormats *drawer, ModelMeshBatch *batch, int group, AnimState *animation)
{
    int format = batch->RS_getFormat();
    unsigned char position_size = drawer->position_sizes[format];
    unsigned char normal_size = drawer->normal_sizes[format];
    unsigned int positions_size = position_size * batch->position_count + 31 & ~31; // of all of them

    if (animation->moved_vertices[batch->moved_vertices].frame != mesh_frame
        || !frame_memory->RS_isCurrent(animation->moved_vertices[batch->moved_vertices].memory_frame)) {
        unsigned char *memory = (unsigned char *)RS_frameMemoryAlloc(frame_memory, positions_size + normal_size * batch->normal_count + 31 & ~31,
            &animation->moved_vertices[batch->moved_vertices].memory_frame);
        animation->moved_vertices[batch->moved_vertices].memory = memory;
        if (!memory)
            return 0;

        unsigned char *normals = &memory[positions_size];
        fn_8003BD44(memory, batch->positions, drawer->position_types[format], drawer->source_sizes[format], normals, batch->normals,
            drawer->normal_types[format], normal_size, batch->nodes, batch->node_count, animation->mixed_matrices[group].matrices,
            RS_getAfterArray(batch->positions, drawer->source_sizes[format] * batch->position_count + 31 & ~31),
            RS_getAfterArray(batch->normals, normal_size * batch->normal_count + 31 & ~31), drawer->end_marks[format]);
        animation->moved_vertices[batch->moved_vertices].frame = mesh_frame;
        fn_7F637410(ATTRIBUTE_POSITION, memory, position_size);
        fn_7F637410(ATTRIBUTE_NORMAL, normals, normal_size);
    } else {
        fn_7F637410(ATTRIBUTE_POSITION, animation->moved_vertices[batch->moved_vertices].memory, position_size);
        fn_7F637410(ATTRIBUTE_NORMAL, RS_getAfterArray(animation->moved_vertices[batch->moved_vertices].memory, positions_size), normal_size);
    }
    return 1;
}

// Tells the graphics chip where the vertices of a batch are.
void RS_vertexFormatsSetArrays(VertexFormats *drawer, ModelMeshBatch *batch)
{
    RS_setBatchArrays(drawer, batch);
    RS_setBatchColors(drawer, batch);
}

// Makes the planes behind which a model's shapes hide its batches: those of a shape's sides that the camera sees from behind, and one through the camera for
// each edge between such a side and another one.
void RS_occlusionPlanesUpdate(ModelBuffers *planes, const ModelHidingShape *shapes, Matrix34 matrix, Matrix34 *node_matrices)
{
    planes->count = 0;
    for (const ModelHidingShape *shape = shapes; shape; shape = shape->next) {
        Vec3 corners[MAX_SHAPE_CORNERS];
        unsigned char edge_uses[MAX_SHAPE_EDGES]; // how many of the sides that count have each edge
        unsigned char is_backwards[MAX_SHAPE_EDGES]; // whether the last of them has it the other way round
        Matrix34 node_matrix;

        RS_memSet(edge_uses, 0, sizeof(edge_uses));
        if (shape->node) {
            PSMTXConcat(node_matrix, matrix, node_matrices[shape->node - 1]);
            fn_8003E7F4(corners, node_matrix, shape->corners, shape->corner_count);
        } else {
            fn_8003E7F4(corners, matrix, shape->corners, shape->corner_count);
        }

        int is_first = 1;
        const ModelHidingPolygon *polygon = shape->polygons;
        unsigned int i;
        for (i = 0; i < shape->polygon_count; i++) {
            ModelPlane &plane = planes->planes[planes->count];
            Vec3 a;
            Vec3 b;

            b.RS_setDifference(corners[polygon->corners[polygon->count - 1].corner], corners[polygon->corners[0].corner]);
            a.RS_setDifference(corners[polygon->corners[1].corner], corners[polygon->corners[0].corner]);
            RS_vec3Cross(&plane.normal, &a, &b);
            RS_vec3Normalize(&plane.normal);
            planes->planes[planes->count].distance = plane.normal.RS_dot(corners[polygon->corners[0].corner]);
            if (planes->planes[planes->count].distance > 0.0f) {
                if (is_first) {
                    planes->starts[planes->count] = 1;
                    is_first = 0;
                } else {
                    planes->starts[planes->count] = 0;
                }
                planes->count++;
                for (unsigned int j = 0; j < polygon->count; j++) {
                    int edge = polygon->corners[j].edge & 0x7fff;
                    edge_uses[edge]++;
                    is_backwards[edge] = polygon->corners[j].edge >> 15;
                }
            }
            polygon = (const ModelHidingPolygon *)&polygon->corners[polygon->count];
        }

        if (!is_first) {
            for (i = 0; i < shape->edge_count; i++) {
                if (edge_uses[i] == 1) {
                    ModelPlane &plane = planes->planes[planes->count];

                    RS_vec3Cross(&plane.normal, &corners[shape->edges[i].from], &corners[shape->edges[i].to]);
                    if (is_backwards[i])
                        plane.normal.RS_setNegative(plane.normal);
                    RS_vec3Normalize(&plane.normal);
                    planes->starts[planes->count] = 0;
                    planes->planes[planes->count++].distance = 0.0f;
                }
            }
        }
    }
}

// Whether a batch can't be seen because it is behind one of the shapes of a model that hide something: then it is behind all planes of that shape.
// Its sphere is tried first, and its box where that isn't enough.
int RS_occlusionPlanesHideBatch(ModelBuffers *planes, ModelMeshBatch *batch, Matrix34 matrix)
{
    if (batch->bounds) {
        int needs_box = 1;
        float x = batch->bounds->sphere.radius * matrix[0][0];
        float y = batch->bounds->sphere.radius * matrix[1][0];
        float z = batch->bounds->sphere.radius * matrix[2][0];
        float radius = RS_sqrt(x * x + y * y + z * z);
        Vec3 center;
        Vec3 box_center;
        Vec3 box_axes[3];

        PSMTXMultVec(&center, matrix, &batch->bounds->sphere.center);
        for (unsigned int i = 0; i < planes->count;) {
            if (!(planes->planes[i].normal.RS_dot(center) - planes->planes[i].distance > radius)) {
                if (needs_box) {
                    PSMTXMultVec(&box_center, matrix, &batch->bounds->box.center);
                    needs_box = 0;
                    for (unsigned int j = 0; j < 3; j++)
                        fn_8003E8E0(&box_axes[j], matrix, &batch->bounds->box.axes[j]);
                }

                float size = fabsf(planes->planes[i].normal.RS_dot(box_axes[0])) + fabsf(planes->planes[i].normal.RS_dot(box_axes[1]))
                    + fabsf(planes->planes[i].normal.RS_dot(box_axes[2]));
                if (!(planes->planes[i].normal.RS_dot(box_center) - planes->planes[i].distance > size)) {
                    // Not behind this shape: on to the next one.
                    i++;
                    while (i < planes->count && planes->starts[i] != 1)
                        i++;
                    continue;
                }
            }
            i++;
            if (i == planes->count || planes->starts[i] == 1)
                return 1;
        }
    }
    return 0;
}

// Gets the memory for the planes of a model's shapes. RS_occlusionPlanesFree frees it.
void RS_occlusionPlanesCreate(ModelBuffers *planes)
{
    planes->planes = new ModelPlane[MAX_MODEL_PLANES];
    planes->starts = new int[MAX_MODEL_PLANES];
}

// Frees the memory. ModelBuffers' destructor.
ModelBuffers::~ModelBuffers()
{
    if (planes)
        delete planes;
    if (starts)
        delete starts;
}

// Frees the planes of a model's shapes.
void RS_occlusionPlanesFree(ModelBuffers *planes)
{
    if (planes->planes)
        delete planes->planes;
    if (planes->starts)
        delete planes->starts;
    planes->planes = 0;
    planes->starts = 0;
}

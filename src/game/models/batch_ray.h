#ifndef BATCH_RAY_H
#define BATCH_RAY_H

// Where a line first hits the triangles of a model: from the same drawing commands that the graphics chip gets.

#include "math_asm.h"
#include "models/mesh_draw.h"
#include "models/model.h"

// How the positions of a vertex format are stored.
struct RayPositionFormat {
    unsigned short component_size;
    unsigned short type; // a value for the processor's quantization registers; 0 for floats
    unsigned short size;
    unsigned short unk_6; // never set
};

struct RayBatch;

extern "C" {
// Follows a line through the triangles of a batch. If it hits one nearer than *length: sets that and the triangle's normal, and returns 1.
int RS_rayHitsBatch(float *length, Vec3 *normal, const Vec3 *start, const Vec3 *direction, const RayPositionFormat *formats, const RayBatch *batch);
}

// The triangles of a batch.
struct RayBatch {
    const void *positions;
    const unsigned char *commands;
    const unsigned char *commands_end;
    unsigned short vertex_size; // in the commands
    unsigned short has_index16; // whether the positions' indices have 16 bits

    // Takes a batch whose vertices only have indices.
    void RS_set(const ModelMeshBatch *batch)
    {
        positions = batch->positions;
        commands = (const unsigned char *)batch->display_list.commands;
        commands_end = commands + batch->display_list.size;

        int attributes = batch->attributes;
        if (attributes & VERTEX_POSITION_INDEX16) {
            has_index16 = 1;
            vertex_size = 2;
        } else {
            has_index16 = 0;
            vertex_size = 1;
        }
        int normal_count = attributes & VERTEX_TANGENTS ? 3 : 1;
        vertex_size += attributes & VERTEX_NORMAL_INDEX16 ? normal_count * 2 : normal_count;
        if (attributes & VERTEX_COLOR)
            vertex_size += attributes & VERTEX_COLOR_INDEX16 ? 2 : 1;
        if (attributes & VERTEX_TEXTURE) {
            int texture_count = batch->last_texture + 1;
            vertex_size += attributes & VERTEX_TEXTURE_INDEX16 ? texture_count * 2 : texture_count;
        }
    }

    int RS_findHit(float *length, Vec3 &normal, const Vec3 &start, const Vec3 &direction, const RayPositionFormat *formats) const
    {
        return RS_rayHitsBatch(length, &normal, &start, &direction, formats, this);
    }
};

// How far away something counts as for its distances (ModelMeshBatch::nearest), squared. center: as the camera sees it.
inline float RS_getDetailDistance(const Vec3 &center, float more, float scale)
{
    return RS_clamp((center.RS_lengthSquared() + more) * scale, 0.0f, 1e37f);
}

#endif

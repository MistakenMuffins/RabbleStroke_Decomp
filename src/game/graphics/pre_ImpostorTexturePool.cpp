#include "graphics/image.h"
#include "graphics/impostors.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/renderer_init.h"

// Makes the textures for the impostors of a level. texture_counts: how many of each size, from 64 pixels down to 4.
void RS_preImpostorPoolStartup(const unsigned short *texture_counts)
{
    ImpostorPool *pool = (ImpostorPool *)RS_memAlloc(sizeof(ImpostorPool), 256);
    unsigned int i;

    for (i = 0; i < IMPOSTOR_LEVEL_COUNT; i++) {
        pool->level_counts[i] = texture_counts[i];
        pool->level_starts[i] = pool->count;
        pool->count += texture_counts[i];
    }
    if (pool->count) {
        int size = 0;

        pool->textures = (TextureObject *)RS_memAlloc(pool->count * sizeof(TextureObject), 256);
        for (i = 0; i < IMPOSTOR_LEVEL_COUNT; i++) {
            int width = IMPOSTOR_LARGEST_SIZE >> i;

            size += pool->level_counts[i] * GXGetTexBufferSize(width, width, GX_TF_RGB5A3, 0, 1);
        }
        pool->pixels = (unsigned char *)RS_memAlloc(size, 14);

        int offset = 0;
        int texture = 0;

        for (i = 0; i < IMPOSTOR_LEVEL_COUNT; i++) {
            int width = IMPOSTOR_LARGEST_SIZE >> i;

            for (unsigned int j = 0; j < pool->level_counts[i]; j++) {
                fn_7F63999C(&pool->textures[texture++], &pool->pixels[offset], width, width, GX_TF_RGB5A3, WRAP_CLAMP, WRAP_CLAMP, 0);
                offset += GXGetTexBufferSize(width, width, GX_TF_RGB5A3, 0, 1);
            }
        }
        impostor_record_memory = (ImpostorRecord *)RS_memAlloc(pool->count * sizeof(ImpostorRecord), 0);
        RS_impostorsSetRecords(impostor_record_memory, pool->count);
    }
    impostor_pool = pool;
}

// For each frame: the textures of impostors that were given back can be used again after some frames, when the graphics chip surely does not draw
// them any more.
void RS_preImpostorPoolUpdate()
{
    ImpostorPool *pool = impostor_pool;

    if (!pool)
        return;
    int level = 0;
    unsigned int level_end = pool->level_counts[0];

    for (unsigned int i = 0; i < pool->count; i++) {
        if (i == level_end) {
            level++;
            level_end = i + pool->level_counts[level];
        }
        if (pool->timeouts[i]) {
            pool->timeouts[i]++;
            if (pool->timeouts[i] > IMPOSTOR_TIMEOUT) {
                pool->used_bits[i >> 5] ^= 1 << (i & 31); // it was set
                pool->used_count--;
                pool->level_used_counts[level]--;
                pool->timeouts[i] = 0;
            }
        }
    }
}

// Takes a texture for the impostor of a view: one of this size, or the largest one that is free. Returns 0 if there is none.
int RS_preImpostorPoolObtainTexture(ModelExtraView *view, int level)
{
    ImpostorPool *pool = impostor_pool;

    if (pool->used_count == pool->count)
        return 0;
    if (pool->level_counts[level] == pool->level_used_counts[level]) {
        for (int i = 0; i < IMPOSTOR_LEVEL_COUNT; i++) {
            if (pool->level_used_counts[i] < pool->level_counts[i]) {
                level = i;
                break;
            }
        }
    }

    int start = pool->level_starts[level];
    int count = pool->level_counts[level];
    unsigned int bits = pool->used_bits[start >> 5];
    int i = start;

    if (i < start + count) { // there is always one that is free
        do {
            if (!(i & 31) && (bits = pool->used_bits[i >> 5]) == 0xffffffff)
                i += 31; // all 32 are used
            else if (!(bits & (1 << (i & 31))))
                break;
        } while (++i < start + count);
    }
    view->texture = &pool->textures[i];
    pool->used_bits[i >> 5] |= 1 << (i & 31);
    pool->used_count++;
    pool->level_used_counts[level]++;
    return 1;
}

// Frees the textures of the impostors.
void RS_preImpostorPoolShutdown()
{
    ImpostorPool *pool = impostor_pool;

    if (!pool)
        return;
    for (unsigned int i = 0; i < pool->count; i++)
        RS_textureCacheRemoveTexture(&pool->textures[i]);
    if (pool->pixels)
        RS_memFree(pool->pixels);
    if (pool->textures)
        RS_memFree(pool->textures);
    if (impostor_record_memory) {
        RS_impostorsSetRecords(0, 0);
        RS_memFree(impostor_record_memory);
        impostor_record_memory = 0;
    }
    RS_memFree(pool);
    impostor_pool = 0;
}

// Returns whether there are textures left for impostors of this size.
int RS_preImpostorPoolHasTexture(int level)
{
    return impostor_pool->level_used_counts[level] < impostor_pool->level_counts[level];
}

// Gives the texture of an impostor back. It is free some frames later (RS_preImpostorPoolUpdate).
void RS_preImpostorPoolReleaseTexture(ModelExtraView *view)
{
    impostor_pool->timeouts[view->texture - impostor_pool->textures] = 1;
    view->texture = 0;
}

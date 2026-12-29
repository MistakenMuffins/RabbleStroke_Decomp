#include "audio/audio.h"
#include "data/texture_streamer.h"
#include "graphics/image.h"
#include "landscape/landscape.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/material_textures.h"
#include "shading/tev.h"
#include "shading/texture_bank.h"
#include "shading/texture_projection.h"

// Gets the texture manager ready: no textures, all nodes in the list of the free ones, and the list of the file "pool" read.
TextureManager::TextureManager()
{
    RS_memClear(this, sizeof(TextureManager));
    records = (TextureRecord *)RS_memAlloc(TEXTURE_PRIORITY_COUNT * sizeof(TextureRecord), 256);
    nodes = (TextureNode *)RS_memAlloc(TEXTURE_NODE_COUNT * sizeof(TextureNode), 256);
    for (int i = 0; i < TEXTURE_NODE_COUNT - 1; i++)
        nodes[i].next = i + 1;
    nodes[TEXTURE_NODE_COUNT - 1].next = TEXTURE_NODE_NONE;
    pool = (TextureBankFile *)RS_dataManRead("pool", 0, 0, 1, 0, 0, 0);
    RS_loadingWait(0, 0, 1);

    lists = (TextureNumberLists *)RS_memAlloc(sizeof(TextureNumberLists), 256);
    lists->items = (TextureNumberList *)RS_memAlloc(TEXTURE_NUMBER_LIST_COUNT * sizeof(TextureNumberList), 256);
    lists->order = new UsageList(TEXTURE_NUMBER_LIST_COUNT);
    lists->count = TEXTURE_NUMBER_LIST_COUNT;
}

// Lets the textures that got more of their sizes become sharp smoothly: the smallest number of the size that the graphics chip may take goes down to 0,
// which takes about a quarter of a second.
void RS_texMgrUpdateBlending(TextureManager *manager, float seconds)
{
    int word = 0;

    for (unsigned int i = 0; i < TEXTURE_PRIORITY_COUNT; i++) {
        if ((i & 31) == 0) {
            word = manager->used[i >> 5];
            if (word == 0) {
                i += 31;
                continue;
            }
        }
        int bit = 1 << (i & 31);
        if (word & bit) {
            TextureRecord *record = &manager->records[i];
            if (record->blend != 0.0f) { // 0: it is as sharp as it gets
                record->blend += seconds * 3.68053f; // in a second
                if (record->blend > 1.0f)
                    record->blend = 1.0f;
                float min_lod = record->blend_range * (1.0f - record->blend);
                for (int node = record->first_node; node != TEXTURE_NODE_NONE; node = manager->nodes[node].next)
                    fn_7F639DF8(manager->nodes[node].texture, min_lod);
                if (record->blend >= 1.0f)
                    record->blend = 0.0f;
            }
        }
    }
}

// Adds a texture to those that use one of the texture manager's pictures. The first one tells the manager how large the picture is; a later one gets the larger
// sizes at once if they are in memory now. The texture's user data gets the number of the picture.
void RS_texMgrSetupRecord(TextureManager *manager, TextureObject *texture, u8 number, int has_priority_boost, const char *)
{
    u8 index = number - 1;
    TextureRecord *record = &manager->records[index];
    int next = record->first_node;

    record->first_node = manager->free_node;
    manager->free_node = manager->nodes[manager->free_node].next;

    TextureNode *node = &manager->nodes[record->first_node];
    node->next = next;
    node->texture = texture;

    int level_count = record->entry->level_count;
    int width = fn_7F639E64(texture);
    int height = fn_7F639E74(texture);

    if (record->width == 0 || record->height == 0 || record->mipmap_count == 0) {
        record->width = width << level_count;
        record->height = height << level_count;
        record->mipmap_count = (u8)fn_7F639FF4(texture) + 1;
    } else if (manager->levels[index]) {
        int missing = record->entry->level_count - manager->levels[index];

        RS_textureReplacePixels(texture, record->all_pixels, record->width >> missing, record->height >> missing,
                                record->mipmap_count + manager->levels[index], record->blend_range * (1.0f - record->blend));
    }
    record->has_priority_boost = has_priority_boost;
    fn_7F639E48(texture, (index + 1) << TEXTURE_NUMBER_SHIFT);
}

// A picture has more or less of its larger sizes in memory from now on: gives all textures that use it the new pixels. With more sizes than before they
// become sharp smoothly (RS_texMgrUpdateBlending).
void RS_texMgrUseLoadedLevels(TextureManager *manager, unsigned char number, unsigned char *pixels, unsigned char levels)
{
    unsigned char index = number - 1;
    TextureRecord *record = &manager->records[index];
    int node = record->first_node;

    record->all_pixels = pixels;
    int more = levels - manager->levels[index];
    if (more > 0) {
        float min_lod = fn_7F639FC0(manager->nodes[node].texture);
        record->blend_range = min_lod + (levels - manager->levels[index]);
        record->blend = 0.0001f; // not 0: RS_texMgrUpdateBlending goes on with it
    } else {
        record->blend_range = 0.0f;
        record->blend = 0.0f;
    }
    for (; node != TEXTURE_NODE_NONE; node = manager->nodes[node].next) {
        int missing = record->entry->level_count - levels;
        RS_textureReplacePixels(manager->nodes[node].texture, pixels, record->width >> missing, record->height >> missing,
                                levels + record->mipmap_count, record->blend_range);
    }
    manager->levels[index] = levels;
}

// Tells what the streaming of textures needs to know about a picture. The sizes in bytes come from the format of the first texture that uses it.
void RS_texMgrGetStreamInfo(TextureManager *manager, TextureStreamInfo *info, int number)
{
    unsigned char index = number - 1;
    TextureRecord *record = &manager->records[index];
    TextureObject *texture = manager->nodes[record->first_node].texture;
    unsigned int size = record->width * record->height; // of the largest size

    fn_7F639FF4(texture); // UNUSED: its result
    switch (GXGetTexObjFmt(texture)) {
    case GX_TF_I4:
    case GX_TF_C4:
    case GX_TF_CMPR:
        size >>= 1;
        break;
    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
        size <<= 1;
        break;
    case GX_TF_RGBA8:
        size <<= 2;
        break;
    case GX_TF_I8:
    case GX_TF_C8:
        break;
    }
    info->width = record->width;
    info->height = record->height;
    info->level_count = record->entry->level_count;
    info->pixels = record->pixels;
    info->levels = manager->levels[index];
    int level_count = info->level_count;
    unsigned int small_size = size;
    if (level_count == 2)
        small_size = size / 4; // half as wide and high
    info->small_size = small_size;
    unsigned int large_size = 0;
    if (level_count == 2)
        large_size = size;
    info->large_size = large_size;
    info->key = record->pool_offset;
    info->size = size;
    for (int level = 1; level < record->mipmap_count + level_count; level++)
        info->size += size >> (level << 1);
}

// Lists the numbers of all pictures from the disc that the materials of a model use, each one once. The lists of the models that were asked for last are kept.
const unsigned char *RS_texMgrGetTextureSet(TextureManager *manager, const MaterialList *materials, unsigned int *count)
{
    *count = 0;
    UsageList *order = manager->lists->order;
    TextureNumberList *list;
    int number;

    for (UsageNode *node = order->first; node; node = node->next) {
        number = node->number;
        if (manager->lists->items[number].materials == materials) {
            list = &manager->lists->items[number];
            *count = list->count;
            if (node != order->first)
                RS_usageListMoveToFront(order, number);
            return list->numbers;
        }
    }

    if (order->count >= TEXTURE_NUMBER_LIST_COUNT) {
        number = RS_usageListGetOldest(order);
        RS_usageListMoveToFront(order, number);
        list = &manager->lists->items[number];
    } else {
        number = order->count;
        RS_usageListAdd(order, number);
        list = &manager->lists->items[number];
    }

    unsigned char *numbers = list->numbers;
    // The list does not exist yet: collects the numbers from the textures of all materials.
    for (unsigned int i = 0; i < materials->count; i++) {
        const MaterialTextures &textures = materials->materials[i].textures;
        for (unsigned int k = 0; k < textures.texture_count; k++) {
            int texture_number = GXGetTexObjUserData(&textures.list[k].texture) >> TEXTURE_NUMBER_SHIFT & TEXTURE_NUMBER_MASK;
            if (texture_number) {
                unsigned int m;
                for (m = 0; m < *count; m++) {
                    if (numbers[m] == texture_number)
                        break;
                }
                if (m == *count) {
                    numbers[m] = texture_number;
                    *count = m + 1;
                }
            }
        }
    }
    list->materials = materials;
    list->count = *count;
    return numbers;
}

// Makes a picture known whose larger sizes are only on the disc, and returns its number. pixels: of the sizes that are in memory.
// BUG: nothing checks whether one of the TEXTURE_PRIORITY_COUNT records is free.
int RS_texMgrAddRecord(TextureManager *manager, const TextureBankFile *file, const TextureBankEntry *entry, unsigned char *pixels)
{
    unsigned int index;
    int word = 0;

    // The first one that is not used. A word with 32 used ones is skipped.
    for (index = 0; index < TEXTURE_PRIORITY_COUNT; index++) {
        if ((index & 31) == 0) {
            word = manager->used[index >> 5];
            if (word == -1) {
                index += 31;
                continue;
            }
        }
        int bit = 1 << (index & 31);
        if (!(word & bit))
            break;
    }
    manager->used[index >> 5] |= 1 << (index & 31);

    TextureRecord *record = &manager->records[index];
    RS_memClear(record, sizeof(TextureRecord));
    record->entry = entry;
    record->pixels = pixels;
    record->first_node = TEXTURE_NODE_NONE;
    record->pool_offset = RS_texMgrFindPoolOffset(manager, entry, file);
    return (unsigned char)(index + 1);
}

// A picture is about to be freed with its file: its number is free again.
void RS_texMgrRemoveRecord(TextureManager *manager, unsigned char number)
{
    unsigned char index = number - 1;

    if (manager->levels[index])
        RS_texMgrDropLoadedLevels(manager, index + 1);
    manager->used[index >> 5] ^= 1 << (index & 31);
    manager->levels[index] = 0;
    // BUG: that one counts from 0, so it clears the priority of the next picture, not of this one.
    RS_texturePrioritiesRemoveTexture(texture_priorities, (unsigned char)(index + 1));
}

// A texture no longer uses a picture: takes it out of the picture's list, and takes the number out of its user data.
void RS_texMgrUnlinkTexture(TextureManager *manager, TextureObject *texture, int number)
{
    unsigned char index = number - 1;
    TextureRecord *record = &manager->records[index];
    int previous = TEXTURE_NODE_NONE;

    for (int node = record->first_node; node != TEXTURE_NODE_NONE; node = manager->nodes[node].next) {
        if (manager->nodes[node].texture == texture) {
            if (previous == TEXTURE_NODE_NONE)
                record->first_node = manager->nodes[node].next;
            else
                manager->nodes[previous].next = manager->nodes[node].next;
            manager->nodes[node].next = manager->free_node;
            manager->free_node = node;
            fn_7F639E48(texture, GXGetTexObjUserData(texture) & ~(TEXTURE_NUMBER_MASK << TEXTURE_NUMBER_SHIFT));
            break;
        }
        previous = node;
    }
}

// Whether TextureRecord::has_priority_boost is set for a picture.
int RS_texMgrHasPriorityBoost(TextureManager *manager, unsigned char number)
{
    unsigned char index = number - 1;
    return manager->records[index].has_priority_boost != 0;
}

// The longer side of the largest size of a picture, in pixels.
unsigned int RS_texMgrGetLongestSide(TextureManager *manager, unsigned char number)
{
    unsigned char index = number - 1;
    TextureRecord *record = &manager->records[index];
    return record->width > record->height ? record->width : record->height;
}

// How many sizes of a picture are only on the disc.
unsigned int RS_texMgrGetDiscLevelCount(TextureManager *manager, unsigned char number)
{
    unsigned char index = number - 1;
    return manager->records[index].entry->level_count;
}

// The larger sizes of a picture are no longer in memory: all textures that use it go back to the pixels that are always there.
void RS_texMgrDropLoadedLevels(TextureManager *manager, unsigned char number)
{
    unsigned char index = number - 1;
    TextureRecord *record = &manager->records[index];

    record->all_pixels = 0;
    for (int node = record->first_node; node != TEXTURE_NODE_NONE; node = manager->nodes[node].next) {
        int missing = record->entry->level_count;
        RS_textureReplacePixels(manager->nodes[node].texture, record->pixels, record->width >> missing, record->height >> missing,
                                record->mipmap_count, 0.0f);
    }
    record->blend = 0.0f;
    record->blend_range = 0.0f;
    manager->levels[index] = 0;
}

// Forgets all lists of RS_texMgrGetTextureSet.
void RS_texMgrClearTextureSets(TextureManager *manager)
{
    UsageList *order = manager->lists->order;

    while (order->count) {
        int number = RS_usageListGetOldest(order);
        TextureNumberList *list = &manager->lists->items[number];
        list->count = 0;
        list->materials = 0;
        RS_usageListRemove(order, number);
    }
}

// Finds the place of a picture in the pool's file, in bytes. If the pool does not have its checksum, another picture of the same file that has its pixels at the same
// place will do. It never ends if the pool has none of them.
unsigned int RS_texMgrFindPoolOffset(TextureManager *manager, const TextureBankEntry *entry, const TextureBankFile *file)
{
    unsigned int tried[8]; // BUG: nothing checks that there are not more
    unsigned int tried_count = 1;

    tried[0] = entry - file->entries;
    unsigned int place = entry->place & TEXTURE_PLACE_MASK;
    for (;;) {
        unsigned int i;
        const TextureBankEntry *pool_entry = manager->pool->entries;
        for (i = 0; i < manager->pool->count; i++, pool_entry++) {
            if (RS_memCompare(&entry->checksum, &pool_entry->checksum, sizeof(TextureChecksum)) == 0)
                return (pool_entry->place & TEXTURE_PLACE_MASK) * TEXTURE_PLACE_UNIT;
        }
        // The next picture with the same place that was not tried yet.
        for (i = 0; i < file->count; i++) {
            unsigned int k;
            for (k = 0; k < tried_count; k++) {
                if (i == tried[k])
                    break;
            }
            if (k == tried_count && place == (file->entries[i].place & TEXTURE_PLACE_MASK)) {
                tried[tried_count++] = i;
                entry = &file->entries[i];
                break;
            }
        }
    }
}

// Gives a texture other pixels, with another number of sizes. Everything else stays as it is.
void RS_textureReplacePixels(TextureObject *texture, void *pixels, unsigned short width, unsigned short height, unsigned char mipmap_count,
                             float min_lod)
{
    RS_textureCacheInvalidateTexture(texture);
    int min_filter = fn_7F639FA0(texture);
    int mag_filter = fn_7F639FB4(texture);
    float bias = fn_7F63A028(texture);
    int clamps_bias = fn_7F63A068(texture);
    int is_edge_lod = fn_7F63A074(texture);
    int max_aniso = fn_7F63A088(texture);
    unsigned int data = GXGetTexObjUserData(texture);
    int format = GXGetTexObjFmt(texture);
    int wrap_s = fn_7F639E8C(texture);
    fn_7F63999C(texture, pixels, width, height, format, wrap_s, fn_7F639E98(texture), 1);
    fn_7F639C30(texture, min_filter, mag_filter, min_lod, mipmap_count - 1.0f, bias, clamps_bias, is_edge_lod, max_aniso);
    fn_7F639E48(texture, data);
}

// Makes the texture projections, one for each of the MATERIAL_USE_... of a material. All are off.
void RS_textureProjectionsInit()
{
    texture_projections = new TextureProjections;
}

// Constructor of a texture projection: it is off.
TextureProjection::TextureProjection()
{
    RS_reset();
}

// Turns a texture projection off: the texture's own coordinates, without any matrix.
void TextureProjection::RS_reset()
{
    source = COORD_SOURCE_TEXTURE;
    uses_2x4 = 0;
    matrix_id = TEXTURE_MATRIX_NONE;
    normalizes = 0;
    is_on = 0;
    post_matrix_id = SECOND_MATRIX_NONE;
}

// Sets what a texture projection starts from: COORD_SOURCE_...
void TextureProjection::RS_setSource(int new_source, unsigned char new_uses_2x4)
{
    source = new_source;
    uses_2x4 = new_uses_2x4;
}

// Sets the matrix that a texture projection uses.
void TextureProjection::RS_setMatrixId(int id)
{
    matrix_id = id;
}

// Sets the second matrix that a texture projection uses.
void TextureProjection::RS_setPostMatrixId(int id, unsigned char new_normalizes)
{
    normalizes = new_normalizes;
    post_matrix_id = id;
}

// Unpacks where the coordinates of one of a material's textures come from: MaterialTextureUse::coord. kind: see material_use_places.
void RS_textureProjectionSetFromMaterial(TextureProjection *result, const Material *material, int kind)
{
    int coord = material->textures.uses[material_use_places[kind]].coord;

    if (coord) {
        int number = (coord & MATERIAL_COORD_MATRIX) >> MATERIAL_COORD_MATRIX_SHIFT;

        if (number)
            result->matrix_id = number * 3 + TEXTURE_MATRIX_0;
        else
            result->matrix_id = TEXTURE_MATRIX_NONE;
        number = (coord & MATERIAL_COORD_POST_MATRIX) >> MATERIAL_COORD_POST_MATRIX_SHIFT;
        if (number)
            result->post_matrix_id = (number - 1) * 3 + SECOND_MATRIX_0;
        else
            result->post_matrix_id = SECOND_MATRIX_NONE;
        result->normalizes = (coord & MATERIAL_COORD_NORMALIZED) >> MATERIAL_COORD_NORMALIZED_SHIFT;
        result->source = coord & MATERIAL_COORD_SOURCE;
        result->uses_2x4 = (coord & MATERIAL_COORD_2X4) >> MATERIAL_COORD_2X4_SHIFT;
    } else {
        result->matrix_id = TEXTURE_MATRIX_NONE;
        result->post_matrix_id = SECOND_MATRIX_NONE;
        result->uses_2x4 = 0;
        result->normalizes = 0;
        result->source = COORD_SOURCE_TEXTURE;
    }
}

// Gives the graphics chip the matrix of a texture projection.
void TextureProjection::RS_loadMatrix(Matrix34 matrix)
{
    GXLoadTexMtxImm(matrix, matrix_id, MATRIX_IS_2X4);
}

// Gives the graphics chip the second matrix of a texture projection.
void TextureProjection::RS_loadPostMatrix(Matrix34 matrix)
{
    GXLoadTexMtxImm(matrix, post_matrix_id, MATRIX_IS_3X4);
}

// Reserves texture coordinates for a texture of a material, and sets up what they are made of. Returns their number.
int RS_textureProjectionAddCoord(TextureProjection *settings, StageCounters *counters)
{
    int coord_source;

    switch (settings->source) {
    case COORD_SOURCE_TEXTURE:
    case COORD_SOURCE_TEXTURE + 1:
    case COORD_SOURCE_TEXTURE + 2:
    case COORD_SOURCE_TEXTURE_3:
    default:
        coord_source = settings->source + COORDS_OF_TEXTURE_0;
        break;
    case COORD_SOURCE_VIEW_PLACE:
        settings->matrix_id = POSITION_MATRIX_0;
    case COORD_SOURCE_PLACE:
        coord_source = COORDS_OF_POSITION;
        break;
    case COORD_SOURCE_VIEW_NORMAL:
        settings->matrix_id = TEXTURE_MATRIX_0;
    case COORD_SOURCE_NORMAL:
        coord_source = COORDS_OF_NORMAL;
        break;
    }
    return RS_stageCountersAddTexCoord(counters, settings->source <= COORD_SOURCE_TEXTURE_3 || settings->uses_2x4 ? COORDS_BY_2X4 : COORDS_BY_3X4, coord_source,
                                       settings->matrix_id, settings->normalizes, settings->post_matrix_id);
}

// Sets the matrix for the coordinates of one of a material's textures: TEXTURE_MATRIX_1 or a later one. TEXTURE_MATRIX_0 gives the number 0, which stands for TEXTURE_MATRIX_NONE.
void RS_materialSetCoordMatrix(Material *material, int kind, int matrix)
{
    MaterialTextureUse *use = &material->textures.uses[material_use_places[kind]];
    u16 number = matrix != TEXTURE_MATRIX_NONE ? (matrix - TEXTURE_MATRIX_0) / 3 : 0;

    use->coord = (use->coord & ~MATERIAL_COORD_MATRIX) | number << MATERIAL_COORD_MATRIX_SHIFT;
    RS_renderStateForgetMaterial(material);
}

// Sets the second matrix for the coordinates of one of a material's textures: SECOND_MATRIX_0 ... or SECOND_MATRIX_NONE.
void RS_materialSetCoordPostMatrix(Material *material, int kind, int post_matrix)
{
    MaterialTextureUse *use = &material->textures.uses[material_use_places[kind]];
    u16 number = post_matrix != SECOND_MATRIX_NONE ? (post_matrix - SECOND_MATRIX_0) / 3 + 1 : 0;

    use->coord = (use->coord & ~MATERIAL_COORD_POST_MATRIX) | number << MATERIAL_COORD_POST_MATRIX_SHIFT;
    RS_renderStateForgetMaterial(material);
}

// Sets whether the coordinates of one of a material's textures are made 1 long before the second matrix.
void RS_materialSetCoordNormalized(Material *material, int kind, int is_normalized)
{
    MaterialTextureUse *use = &material->textures.uses[material_use_places[kind]];

    use->coord &= ~MATERIAL_COORD_NORMALIZED;
    if (is_normalized)
        use->coord |= MATERIAL_COORD_NORMALIZED;
    RS_renderStateForgetMaterial(material);
}

// Sets whether the matrix for the coordinates of one of a material's textures only counts with two rows. Texture coordinates always use two.
void RS_materialSetCoordUses2x4(Material *material, int kind, int is_on)
{
    MaterialTextureUse *use = &material->textures.uses[material_use_places[kind]];

    use->coord &= ~MATERIAL_COORD_2X4;
    if (is_on)
        use->coord |= MATERIAL_COORD_2X4;
    RS_renderStateForgetMaterial(material);
}

// Sets where the coordinates of one of a material's textures come from: COORD_SOURCE_...
void RS_materialSetCoordSource(Material *material, int kind, int source)
{
    MaterialTextureUse *use = &material->textures.uses[material_use_places[kind]];

    use->coord = (use->coord & ~MATERIAL_COORD_SOURCE) | source;
    RS_renderStateForgetMaterial(material);
}

// Loads the matrix for the coordinates of one of a material's textures.
void RS_materialLoadCoordMatrix(const Material *material, int kind, Matrix34 matrix)
{
    const MaterialTextureUse *use = &material->textures.uses[material_use_places[kind]];
    int number = (use->coord & MATERIAL_COORD_MATRIX) >> MATERIAL_COORD_MATRIX_SHIFT;

    GXLoadTexMtxImm(matrix, number ? number * 3 + TEXTURE_MATRIX_0 : TEXTURE_MATRIX_NONE, MATRIX_IS_2X4);
}

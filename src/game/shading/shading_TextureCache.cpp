#include "cutscene/cutscene.h"
#include "data/texture_streamer.h"
#include "graphics_library.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/material_textures.h"
#include "shading/renderer_init.h"
#include "shading/tev.h"
#include "shading/texture_bank.h"
#include "shading/texture_cache.h"

// Divides the memory of the graphics chip for textures: the palettes at the end of the second half, then the textures that stay there for good,
// from the ends of both halves, then as many regions as fit into what is left.
void RS_textureCacheDivideMemory(TextureCache *cache)
{
    unsigned int second = TEXTURE_MEMORY_HALF; // up to where the second half is free
    fn_7F637CD8();
    unsigned int first = TEXTURE_MEMORY_HALF; // and the first one
    unsigned int i;

    for (i = 0; i < LARGE_PALETTE_COUNT; i++) {
        second -= LARGE_PALETTE_SIZE;
        fn_7F63A4AC(&cache->palettes[i], TEXTURE_MEMORY_HALF + second, PALETTE_OF_256);
    }
    second -= SMALL_PALETTE_SIZE;
    fn_7F63A4AC(&cache->small_palette, TEXTURE_MEMORY_HALF + second, PALETTE_OF_16);

    signed char numbers[KEPT_TEXTURE_COUNT];
    int in_second = RS_textureCacheFindBestSplit(cache, numbers, 0, TEXTURE_MEMORY_HALF - second);

    for (i = 0; i < KEPT_TEXTURE_COUNT; i++) {
        TextureObject *texture = cache->kept[i];
        if (texture) {
            int format = GXGetTexObjFmt(texture);
            int is_32_bit = format == GX_TF_RGBA8;
            int has_palette = format >= GX_TF_C4 && format <= GX_TF_C14X2;
            unsigned int size = RS_getTextureSize(texture, format);
            unsigned int even;
            unsigned int odd;
            unsigned int even_size;
            unsigned int odd_size;
            if (is_32_bit) { // it lies in both halves, the others in one
                first -= size / 2;
                second -= size / 2;
                even = first;
                odd = TEXTURE_MEMORY_HALF + second;
                odd_size = size / 2;
                even_size = odd_size;
            } else {
                if (has_palette) {
                    first -= size;
                    even = first;
                } else {
                    int bit = 1 << numbers[i];
                    if (!(in_second & bit)) {
                        first -= size;
                        even = first;
                    } else {
                        second -= size;
                        even = TEXTURE_MEMORY_HALF + second;
                    }
                }
                even_size = size;
                odd_size = 0;
                odd = 0;
            }
            fn_7F63A428(&cache->kept_regions[i], even, even_size, odd, odd_size);
            fn_7F639E48(texture, i | TEXTURE_IS_KEPT);
            RS_loadKeptTexture(texture);
        }
    }

    // A region needs the same place in both halves.
    unsigned int place = first & ~(TEXTURE_REGION_SIZE - 1);
    unsigned int end = second & ~(TEXTURE_REGION_SIZE - 1);
    if (end > place)
        end = place;
    cache->region_count = end / TEXTURE_REGION_SIZE;
    for (i = 0; i < cache->region_count; i++) {
        first = i * TEXTURE_REGION_SIZE;
        second = TEXTURE_MEMORY_HALF + first;
        fn_7F63A334(&cache->regions[i], 0, first, TEXTURE_CACHE_32K, second, TEXTURE_CACHE_32K);
    }
    fn_7F63A334(&cache->c4_region, 0, 0, TEXTURE_CACHE_32K, TEXTURE_REGION_SIZE, TEXTURE_CACHE_32K);

    // All regions are empty now.
    for (i = 0; i < TEXTURE_REGION_COUNT; i++) {
        if (cache->textures[i]) {
            int data = GXGetTexObjUserData(cache->textures[i]);
            fn_7F639E48(cache->textures[i], data & ~TEXTURE_IS_IN_REGION);
            cache->textures[i] = 0;
        }
    }
    RS_usageListClear(cache->order, cache->region_count);
    fn_7F63A29C(&cache->palette, SMALL_PALETTE);
    fn_7F63A610();
}

// Gives the graphics chip a region of its texture memory for a texture that is about to be used. It keeps the one that it has; else it gets a free
// one, or that of the texture that was not used for the longest time. A GX_TF_C4 texture only borrows the memory of two regions, whose textures stay in the list.
TextureRegion *RS_textureCacheAssignRegion(TextureObject *texture, int)
{
    TextureCache *cache = texture_cache;
    int format = GXGetTexObjFmt(texture);
    int old_data = GXGetTexObjUserData(texture);
    int data = old_data;
    int number = data >> TEXTURE_NUMBER_SHIFT & TEXTURE_NUMBER_MASK;
    if (number)
        RS_texturePrioritiesCountUse(texture_priorities, number);

    UsageList *order = cache->order;
    if (format == GX_TF_C4) {
        TextureRegion *region = &cache->c4_region;
        if (order->count > 1) {
            int oldest = RS_usageListGetOldest(order);
            int second_oldest = RS_usageListGetSecondOldest(order);
            fn_7F63A334(region, 0, oldest * TEXTURE_REGION_SIZE, TEXTURE_CACHE_32K, second_oldest * TEXTURE_REGION_SIZE, TEXTURE_CACHE_32K);
        }
        return region;
    }

    int index;
    if (!(data & TEXTURE_KIND_MASK)) {
        if (order->count >= cache->region_count) {
            index = RS_usageListGetOldest(order);
            RS_usageListMoveToFront(order, index);
            RS_textureCacheEvictTexture(cache, index);
        } else {
            index = RS_textureCacheFindFreeRegion(cache);
            RS_usageListAdd(order, index);
        }
        data &= ~(TEXTURE_REGION_MASK << TEXTURE_REGION_SHIFT);
        int in_region = data | TEXTURE_IS_IN_REGION;
        data = in_region | index << TEXTURE_REGION_SHIFT;
        cache->textures[index] = texture;
    } else {
        index = data >> TEXTURE_REGION_SHIFT & TEXTURE_REGION_MASK;
        RS_usageListMoveToFront(order, index);
    }

    TextureRegion *region = &cache->regions[index];
    int bit = 1 << index; // of TEXTURE_IS_STALE
    if (data & bit) {
        data ^= bit;
        fn_7F63A4E4(region);
    }
    if (data != old_data)
        fn_7F639E48(texture, data);
    return region;
}

// What one way to share the textures out says about a texture: whether it is in the second half.
inline bool RS_isInSecond(int way, int number)
{
    int bit = 1 << number;
    return way & bit;
}

// Finds the best way to share the textures that stay in the memory of the graphics chip out to its two halves: tries them all, and takes the one
// where the fuller half is the emptiest.
int RS_textureCacheFindBestSplit(TextureCache *cache, signed char *numbers, int first_used, int second_used)
{
    int sizes[KEPT_TEXTURE_COUNT];
    int count = 0;
    int i;

    for (i = 0; i < KEPT_TEXTURE_COUNT; i++) {
        numbers[i] = -1;
        int format;
        TextureObject *texture = cache->kept[i];
        if (texture) {
            format = GXGetTexObjFmt(texture);
            if (format != GX_TF_RGBA8) { // these need as much of both halves
                int has_palette = format >= GX_TF_C4 && format <= GX_TF_C14X2;
                int size = RS_getTextureSize(texture, format);
                if (has_palette) {
                    first_used -= size; // BUG: they are always in the first half, so it should be added
                } else {
                    sizes[count] = size;
                    numbers[i] = count;
                    count++;
                }
            }
        }
    }

    int best = 0;
    int best_used = TEXTURE_MEMORY_HALF;
    for (int way = 0; way < 1 << count; way++) {
        int used[2];
        used[0] = first_used;
        used[1] = second_used;
        for (i = 0; i < count; i++)
            used[RS_isInSecond(way, i)] += sizes[i];
        int most = used[0] < used[1] ? used[1] : used[0];
        if (most < best_used) {
            best = way;
            best_used = most;
        }
    }
    return best;
}

// Gets the use of the graphics chip's texture memory ready, and has the chip's library ask here for regions.
void RS_textureCacheInit()
{
    TextureCache *cache = (TextureCache *)RS_memAlloc(sizeof(TextureCache), 262);

    cache->order = new UsageList(TEXTURE_REGION_COUNT);
    RS_memCopy(cache->colors, c4_palette_colors, sizeof(cache->colors));
    GXInitTlutObj(&cache->palette, cache->colors, GX_TL_IA8, sizeof(cache->colors) / sizeof(cache->colors[0]));
    texture_cache = cache;
    RS_textureCacheDivideMemory(cache);
    fn_7F63A658(RS_textureCacheAssignRegion);
    fn_7F63A66C(RS_textureCacheGetPaletteRegion);
}

// Keeps a texture in the memory of the graphics chip from now on. The name is only kept, nothing reads it here.
void RS_textureCacheAddKept(TextureObject *texture, const char *name)
{
    TextureCache *cache = texture_cache;

    for (int i = 0; i < KEPT_TEXTURE_COUNT; i++) {
        if (!cache->kept[i]) {
            cache->kept[i] = texture;
            cache->kept_names[i] = name;
            break;
        }
    }
    cache->kept_count++;
    RS_textureCacheDivideMemory(cache);
}

// No longer keeps a texture in the memory of the graphics chip.
void RS_textureCacheRemoveKept(TextureObject *texture)
{
    TextureCache *cache = texture_cache;

    for (int i = 0; i < KEPT_TEXTURE_COUNT; i++) {
        if (cache->kept[i] == texture) {
            cache->kept[i] = 0;
            break;
        }
    }
    cache->kept_count--;
    RS_textureCacheDivideMemory(cache);
}

// Loads a texture that stays in the memory of the graphics chip, after its pixels have changed for example.
void RS_textureCacheLoadKept(TextureObject *texture)
{
    fn_7F63A680(texture, RS_textureCacheGetKeptRegion(texture));
}

// Where a texture that stays in the memory of the graphics chip is there. Its user data is the number of the place then (with TEXTURE_IS_KEPT, which
// falls out when the address is worked out).
TextureRegion *RS_textureCacheGetKeptRegion(const TextureObject *texture)
{
    return &texture_cache->kept_regions[GXGetTexObjUserData(texture)];
}

// A texture gets other pixels: the ones in the memory of the graphics chip are no longer right, wherever they are.
void RS_textureCacheInvalidateTexture(TextureObject *texture)
{
    TextureCache *cache = texture_cache;
    int data = GXGetTexObjUserData(texture);
    int kind = data & TEXTURE_KIND_MASK;

    if (kind == TEXTURE_IS_IN_REGION)
        fn_7F63A4E4(&cache->regions[data >> TEXTURE_REGION_SHIFT & TEXTURE_REGION_MASK]);
    if (kind != TEXTURE_IS_KEPT)
        fn_7F639E48(texture, data | TEXTURE_IS_STALE);
}

// A texture gives its region in the memory of the graphics chip back, before its pixels are freed for example.
void RS_textureCacheRemoveTexture(TextureObject *texture)
{
    TextureCache *cache = texture_cache;
    int data = GXGetTexObjUserData(texture);

    if ((data & TEXTURE_KIND_MASK) == TEXTURE_IS_IN_REGION) {
        int region = data >> TEXTURE_REGION_SHIFT & TEXTURE_REGION_MASK;
        RS_usageListRemove(cache->order, region);
        fn_7F639E48(cache->textures[region], data & ~TEXTURE_IS_IN_REGION);
        cache->textures[region] = 0;
    }
}

// Takes all textures out of the regions of the graphics chip's memory.
void RS_textureCacheRemoveAllTextures()
{
    TextureCache *cache = texture_cache;

    fn_7F637CD8();
    fn_7F63A610();
    for (unsigned int i = 0; i < TEXTURE_REGION_COUNT; i++) {
        if (cache->textures[i]) {
            RS_usageListRemove(cache->order, i);
            int data = GXGetTexObjUserData(cache->textures[i]);
            fn_7F639E48(cache->textures[i], data & ~TEXTURE_IS_IN_REGION);
            cache->textures[i] = 0;
        }
    }
}

// Where one of the three palettes is in the memory of the graphics chip: SMALL_PALETTE, or the number of a large one.
PaletteRegion *RS_textureCacheGetPaletteRegion(u32 number)
{
    if (number == SMALL_PALETTE)
        return &texture_cache->small_palette;
    return &texture_cache->palettes[number];
}

// Finds the first region of the graphics chip's memory that has no texture.
unsigned int RS_textureCacheFindFreeRegion(const TextureCache *cache)
{
    unsigned int i;

    for (i = 0; i < cache->region_count; i++) {
        if (!cache->textures[i])
            break;
    }
    return i;
}

// The texture in one of the regions gives it up. The caller puts another one there.
void RS_textureCacheEvictTexture(TextureCache *cache, int region)
{
    RS_forgetRegion(cache, region);
}

// Gets the list of the files with pictures ready: none is loaded.
void RS_textureBanksInit()
{
    RS_memClear(texture_banks, sizeof(texture_banks));
}

// Adds a file with pictures to those that are loaded. The pictures whose larger sizes are only on the disc get a number of the texture manager. Returns the number of
// the file, from 1 on, or 0 if it is empty or there is no room.
unsigned int RS_textureBankAdd(const char *name, TextureBankFile *file, unsigned char *pixels)
{
    unsigned int i;

    TextureBank *bank = texture_banks;
    for (i = 0; i < TEXTURE_BANK_COUNT; i++, bank++) {
        if (!bank->is_used) {
            bank->file = file;
            if (bank->file->count == 0)
                return 0;
            bank->is_used = 1;
            bank->pixels = pixels;
            RS_gsysStrcpy(bank->name, name);
            for (unsigned int k = 0; k < file->count; k++) {
                TextureBankEntry *entry = &file->entries[k];
                if (entry->level_count)
                    entry->number = RS_texMgrAddRecord(texture_manager, file, entry, pixels + (entry->place & TEXTURE_PLACE_MASK) * TEXTURE_PLACE_UNIT);
                else
                    entry->number = 0;
            }
            break;
        }
    }
    return i == TEXTURE_BANK_COUNT ? 0 : i + 1;
}

// Forgets a file with pictures that is about to be freed. number: what RS_textureBankAdd gave; 0 does nothing.
void RS_textureBankRemove(unsigned int number)
{
    if (number == 0 || number > TEXTURE_BANK_COUNT)
        return;

    TextureBank *bank = &texture_banks[number - 1];
    for (unsigned int i = 0; i < bank->file->count; i++) {
        TextureBankEntry *entry = &bank->file->entries[i];
        if (entry->number) {
            RS_textureStreamingForget(entry->number);
            RS_texMgrRemoveRecord(texture_manager, entry->number);
        }
    }
    bank->is_used = 0;
}

// Finds a picture by its checksum in the files that are loaded, the last place first. Returns its pixels, or 0; for the other results see material_textures.h.
void *RS_textureBanksFindPixels(const TextureChecksum *checksum, u8 *size_shifts, u8 *mipmaps, u8 *number)
{
    for (int i = TEXTURE_BANK_COUNT - 1; i >= 0; i--) {
        TextureBank *bank = &texture_banks[i];
        if (bank->is_used) {
            const TextureBankEntry *entry = bank->file->entries;
            for (unsigned int k = 0; k < bank->file->count; k++, entry++) {
                if (RS_memCompare(&entry->checksum, checksum, sizeof(TextureChecksum)) == 0) {
                    *mipmaps = entry->level_count;
                    unsigned int place = entry->place;
                    *number = entry->number;
                    *size_shifts = place >> TEXTURE_PLACE_SHIFTS;
                    return bank->pixels + (place & TEXTURE_PLACE_MASK) * TEXTURE_PLACE_UNIT;
                }
            }
        }
    }
    return 0;
}

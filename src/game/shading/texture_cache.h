#ifndef TEXTURE_CACHE_H
#define TEXTURE_CACHE_H

// Which textures the graphics chip has in its own memory: a few stay there for good, the others take turns in regions of the same size. The chip's library asks for
// a region with RS_textureCacheAssignRegion whenever a texture is about to be used.

#include "common.h"
#include "graphics_library.h"
#include "graphics/image.h"
#include "shading/texture_priority.h"
#include "shading/usage_list.h"

enum { TEXTURE_REGION_COUNT = 16, KEPT_TEXTURE_COUNT = 12, LARGE_PALETTE_COUNT = 2, SMALL_PALETTE = LARGE_PALETTE_COUNT };

// The chip's texture memory has two halves, which it reads at the same time. A region has as much in each of them.
enum { TEXTURE_MEMORY_HALF = 512 * 1024, TEXTURE_REGION_SIZE = 32 * 1024 };
enum { TEXTURE_CACHE_32K = 0 }; // fn_7F63A334: a region of TEXTURE_REGION_SIZE

// A color of a palette takes 32 bytes there. fn_7F63A4AC counts the colors in sixteens.
enum { LARGE_PALETTE_SIZE = 256 * 32, SMALL_PALETTE_SIZE = 16 * 32, PALETTE_OF_16 = 1, PALETTE_OF_256 = 16 };

// The user data of a texture. The bits between belong to the texture manager (TEXTURE_NUMBER_SHIFT), the lowest ones say in which regions
// there may still be old pixels of it.
enum {
    TEXTURE_IS_IN_REGION = 0x80000000,
    TEXTURE_IS_KEPT = 0x40000000,
    TEXTURE_KIND_MASK = 0xc0000000,
    TEXTURE_REGION_SHIFT = 16,
    TEXTURE_REGION_MASK = 0xf,
    TEXTURE_IS_STALE = 0xffff // one bit for each region
};

struct TextureCache {
    unsigned short colors[16]; // of palette: a copy of c4_palette_colors
    PaletteObject palette; // is always in small_palette
    int kept_count;
    unsigned int region_count; // how many regions there are now
    TextureRegion regions[TEXTURE_REGION_COUNT];
    TextureRegion kept_regions[KEPT_TEXTURE_COUNT];
    TextureRegion c4_region; // for GX_TF_C4 textures: the memory of the two regions that were not used for the longest time (RS_textureCacheAssignRegion)
    PaletteRegion palettes[LARGE_PALETTE_COUNT];
    PaletteRegion small_palette;
    TextureObject *kept[KEPT_TEXTURE_COUNT]; // 0: free
    const char *kept_names[KEPT_TEXTURE_COUNT];
    TextureObject *textures[TEXTURE_REGION_COUNT]; // which one is in which of the regions
    UsageList *order; // of the regions
};

extern "C" {

extern TextureCache *texture_cache;
extern const unsigned short c4_palette_colors[16];

void RS_textureCacheInit(); // gets it ready
void RS_textureCacheDivideMemory(TextureCache *cache); // divides the chip's memory again, for the textures that stay there now
// Finds the best way to share the kept textures out to the two halves. Returns one bit for each: whether it is in the second one; numbers gets which bit.
int RS_textureCacheFindBestSplit(TextureCache *cache, signed char *numbers, int first_used, int second_used);
TextureRegion *RS_textureCacheAssignRegion(TextureObject *texture, int texture_map);
PaletteRegion *RS_textureCacheGetPaletteRegion(u32 number);
unsigned int RS_textureCacheFindFreeRegion(const TextureCache *cache); // the first region that is free
void RS_textureCacheEvictTexture(TextureCache *cache, int region); // its texture is no longer there: RS_forgetRegion

void fn_7F63A428(TextureRegion *region, unsigned int even, unsigned int even_size, unsigned int odd, unsigned int odd_size); // a region where a texture stays
void fn_7F63A4E4(const TextureRegion *region); // the chip forgets what it has there
void fn_7F63A680(TextureObject *texture, const TextureRegion *region); // loads a texture into its region
void fn_7F637CD8(); // waits until the chip is done with the textures before

}

// What RS_textureCacheGetKeptRegion does.
inline TextureRegion *RS_getKeptRegion(const TextureObject *texture)
{
    return &texture_cache->kept_regions[GXGetTexObjUserData(texture)];
}

// What RS_textureCacheLoadKept does.
inline void RS_loadKeptTexture(TextureObject *texture)
{
    fn_7F63A680(texture, RS_getKeptRegion(texture));
}

// How many bytes the largest size of a texture has.
inline unsigned int RS_getTextureSize(const TextureObject *texture, int format)
{
    return GXGetTexBufferSize(fn_7F639E64(texture), fn_7F639E74(texture), format, 0, 0);
}

// What RS_textureCacheEvictTexture does: the texture's user data no longer says that it is in a region.
inline void RS_forgetRegion(TextureCache *cache, int region)
{
    TextureObject *texture = cache->textures[region];
    fn_7F639E48(texture, GXGetTexObjUserData(texture) & ~TEXTURE_IS_IN_REGION);
}

#endif

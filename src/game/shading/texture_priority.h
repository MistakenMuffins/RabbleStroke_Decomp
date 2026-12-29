#ifndef TEXTURE_PRIORITY_H
#define TEXTURE_PRIORITY_H

#include "common.h"
#include "graphics_library.h"

// What a texture is found by among those that are loaded.
struct TextureChecksum {
    unsigned int words[5];
};

// How much each texture is needed, for the streaming of textures. A texture's number counts from 1; the arrays count from 0.
enum { TEXTURE_PRIORITY_COUNT = 127, TEXTURE_NODE_COUNT = 1024, LARGE_TEXTURE_SIDE = 512 };

struct TexturePriorities {
    TexturePriorities(float new_boost_factor, float new_large_factor, float new_least_needed_priority) NAMED(TexturePriorities__ctor);

    float weights[TEXTURE_PRIORITY_COUNT]; // factor for each texture, from the models that use it (RS_texturePrioritiesSetModelWeight); usually 1
    float boost_factor; // factor for the textures that RS_texMgrHasPriorityBoost finds
    float large_factor; // for textures with a side over LARGE_TEXTURE_SIDE
    float least_needed_priority; // textures with less than this are not needed
    float priorities[TEXTURE_PRIORITY_COUNT]; // from 0 to less than 10; these fall a little in every frame
    unsigned int uses[TEXTURE_PRIORITY_COUNT]; // in this frame
    unsigned short order_count;
    unsigned char order[TEXTURE_PRIORITY_COUNT]; // all textures, the most important ones first; the first order_count of them are needed. These count from 0
    unsigned char unk_681[3];
};

struct MaterialList;

struct TextureObject;
struct TextureRecord;
struct TextureNode;
struct TextureBankFile;
struct TextureNumberLists;

// All textures whose pixels come from the disc in larger sizes when they are needed. A texture's number counts from 1; the arrays count from 0.
struct TextureManager {
    TextureRecord *records; // TEXTURE_PRIORITY_COUNT of them
    int used[4]; // one bit for each of the records
    unsigned char levels[128]; // how many of its largest sizes are in memory now
    unsigned short free_node; // the first one that is not used
    unsigned char unk_96[2];
    TextureNode *nodes; // TEXTURE_NODE_COUNT of them
    TextureBankFile *pool; // the file "pool", which says where the largest sizes are
    TextureNumberLists *lists; // of RS_texMgrGetTextureSet

    TextureManager() NAMED(TextureManager__ctor);
};

struct TextureFile;

// A texture that is ready for drawing, set up by RS_textureInit.
struct LoadedTexture {
    TextureObject texture;
    PaletteObject palette; // its own
    PaletteObject *used_palette; // the one that is used: palette, that of an ImagePalette, or 0
    TextureFile *file;
    unsigned short flags; // 0: not loaded
    unsigned char unk_36[2];

    LoadedTexture() : flags(0) {}
};

extern "C" void RS_textureFree(LoadedTexture *texture); // frees it: it is not used any more

extern "C" {

extern TexturePriorities *texture_priorities;
void RS_texturePrioritiesSort(TexturePriorities *priorities); // makes order and order_count
void RS_texturePrioritiesStartFrame(TexturePriorities *priorities); // before and after a frame is drawn
void RS_texturePrioritiesEndFrame(TexturePriorities *priorities);
extern TextureManager *texture_manager;
// Raises the priority of a texture that is drawn now, if it is lower than this.
void RS_texturePrioritiesRaise(TexturePriorities *priorities, const TextureObject *texture, float priority);

unsigned int GXGetTexObjUserData(const TextureObject *texture);
void RS_textureCacheRemoveAllTextures(); // takes all textures out of the graphics chip's memory
void RS_textureCacheRemoveTexture(TextureObject *texture); // before its pixels are freed: it gives its place in the graphics chip's memory back
void RS_textureCacheInvalidateTexture(TextureObject *texture); // the graphics chip no longer has it in its texture memory
unsigned int GXGetTexObjData(const TextureObject *texture); // the physical address of its pixels
int GXGetTexObjFmt(const TextureObject *texture);
void GXInitTlutObj(PaletteObject *palette, void *colors, int format, unsigned short count);
unsigned int GXGetTexBufferSize(unsigned short width, unsigned short height, int format, int has_mipmaps, unsigned char max_lod);
void fn_7F639BE8(TextureObject *texture, void *pixels, unsigned short width, unsigned short height, int format, int wrap_s, int wrap_t,
    int has_mipmaps, unsigned int palette); // describes a picture with a palette
void fn_7F639C30(TextureObject *texture, int min_filter, int mag_filter, float min_lod, float max_lod, float lod_bias, int clamps_bias,
    int is_edge_lod, int max_aniso); // how it is read: FILTER_, which of its smaller versions, ANISOTROPY_
void fn_7F639DC0(TextureObject *texture, int min_filter, int mag_filter); // FILTER_
unsigned short fn_7F639E64(const TextureObject *texture); // its width
unsigned short fn_7F639E74(const TextureObject *texture); // its height
// Gives back what the one with the same parameters has set.
void fn_7F639EBC(const TextureObject *texture, int *min_filter, int *mag_filter, float *min_lod, float *max_lod, float *lod_bias,
    unsigned char *clamps_bias, unsigned char *is_edge_lod, int *max_aniso);
float fn_7F639FF4(const TextureObject *texture); // the smallest version that is used
float fn_7F639FC0(const TextureObject *texture); // the largest one
float fn_7F63A028(const TextureObject *texture);
int fn_7F639E8C(const TextureObject *texture); // WRAP_, across
int fn_7F639E98(const TextureObject *texture); // and down
int fn_7F639FA0(const TextureObject *texture); // FILTER_, for a picture that looks smaller than it is
int fn_7F639FB4(const TextureObject *texture); // and for one that looks larger
unsigned char fn_7F63A068(const TextureObject *texture);
unsigned char fn_7F63A074(const TextureObject *texture);
int fn_7F63A088(const TextureObject *texture); // ANISOTROPY_
void fn_7F639DF8(TextureObject *texture, float min_lod); // the largest version that is used
void fn_7F639E48(TextureObject *texture, unsigned int user_data); // a number for the game's own use
void RS_textureCacheAddKept(TextureObject *texture, const char *name); // keeps a texture in the graphics chip's memory from now on
void RS_textureCacheLoadKept(TextureObject *texture); // loads a kept texture again, after its pixels have changed
TextureRegion *RS_textureCacheGetKeptRegion(const TextureObject *texture); // where it is kept in the graphics chip's memory
// The numbers of the textures that the materials use, each one once. The manager keeps the lists of 128 models.
const unsigned char *RS_texMgrGetTextureSet(TextureManager *manager, const MaterialList *materials, unsigned int *count);
int RS_texMgrHasPriorityBoost(TextureManager *manager, unsigned char number); // whether its priority is multiplied by boost_factor
unsigned int RS_texMgrGetLongestSide(TextureManager *manager, unsigned char number); // the longer side in pixels

}

#endif

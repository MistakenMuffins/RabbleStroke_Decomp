#ifndef MATERIAL_TEXTURES_H
#define MATERIAL_TEXTURES_H

// The textures of materials: the ones that the texture manager loads into the memory of the graphics chip when they are needed have a number, which
// stands in the user data of the texture object.

#include "shading/tev.h"
#include "shading/texture_priority.h"

struct MaterialList;

enum { TEXTURE_NUMBER_SHIFT = 20, TEXTURE_NUMBER_MASK = 0x7f };

extern "C" {

// Finds a picture by its checksum in the files that are loaded. Returns its pixels, or 0. size_shifts: two times 4 bits, for how many times the width
// and the height are doubled (with 8) or halved; mipmaps: how many of the larger sizes are missing; number: that of the texture manager, or 0.
void *RS_textureBanksFindPixels(const TextureChecksum *checksum, u8 *size_shifts, u8 *mipmaps, u8 *number);
// Makes a texture ready for drawing. bias_kind: which number of TextureLodBiases is for it. name: of the model, for the texture manager. Returns whether the texture
// manager has it.
int RS_materialTextureInit(const TextureChecksum *checksum, TextureObject *texture, PaletteObject *palette, u16 width, u16 height, int format, unsigned int mipmap_count,
    int bias_kind, int wrap_s, int wrap_t, const char *name);
int RS_textureUnlink(TextureObject *texture); // the texture manager forgets one. Returns whether it had it
void RS_texMgrSetupRecord(TextureManager *manager, TextureObject *texture, u8 number, int has_priority_boost, const char *name);
void RS_texMgrUnlinkTexture(TextureManager *manager, TextureObject *texture, int number); // it has nothing to do with that texture any more
void RS_texMgrClearTextureSets(TextureManager *manager); // forgets all lists of RS_texMgrGetTextureSet

}

// Takes a texture out of the texture manager, if it has a number there, as RS_textureUnlink does. Returns
// whether it had one.
inline int RS_forgetTexture(TextureObject *texture)
{
    int number = GXGetTexObjUserData(texture) >> TEXTURE_NUMBER_SHIFT & TEXTURE_NUMBER_MASK;

    if (number)
        RS_texMgrUnlinkTexture(texture_manager, texture, number);
    return number != 0;
}

#endif

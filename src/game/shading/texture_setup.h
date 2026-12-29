#ifndef TEXTURE_SETUP_H
#define TEXTURE_SETUP_H

// Loading a texture for a LoadedTexture, and forgetting it.

#include "graphics/image.h"

// Makes a texture ready for drawing. pixels: where they are, or 0 if they are in the file itself.
inline void RS_setUpTexture(LoadedTexture *result, TextureFile *file, void *pixels, int is_clamped)
{
    result->flags |= is_clamped ? IMAGE_IS_LOADED | IMAGE_IS_CLAMPED : IMAGE_IS_LOADED;
    RS_textureInitFromFile(&result->texture, &result->palette, file, pixels, !is_clamped, 0.0f);
    switch ((unsigned char)file->format) {
    case TEXTURE_FILE_C4:
    case TEXTURE_FILE_C8:
        result->flags |= IMAGE_HAS_PALETTE;
    }
    result->file = file;
    result->used_palette = &result->palette;
}

// The texture is about to go: the graphics chip's texture memory must not have it any more.
inline void RS_releaseTexture(LoadedTexture *texture)
{
    if (texture->flags & IMAGE_IS_LOADED) {
        RS_textureCacheRemoveTexture(&texture->texture);
        texture->flags = 0;
    }
}

#endif

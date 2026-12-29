#include "graphics/image.h"
#include "landscape/landscape.h"
#include "levels/level.h"
#include "models/model.h"
#include "shading/material_textures.h"
#include "shading/tev.h"

// Makes all textures of some materials ready for drawing, and finds out which kinds of bump maps there are. name: of the model.
void RS_materialsInitTextures(MaterialList *materials, const char *name)
{
    int has_numbers = 0;
    Material *material = materials->materials;
    int has_light_bumps = 0;

    for (int i = 0; i < materials->count; material++, i++) {
        int kind = material->kind;
        MaterialTextures &textures = material->textures;
        int wrap_s = !(material->flags & MATERIAL_CLAMP_S);
        int wrap_t = !(material->flags & MATERIAL_CLAMP_T);

        if (material->flags & MATERIAL_XYZ_BUMPS) {
            if (material->flags & MATERIAL_LIGHT_PICTURE_1)
                material->flags &= ~MATERIAL_LIGHT_PICTURE_1;
        }
        if (kind & (MATERIAL_HAS_LIGHT_BUMPS | MATERIAL_HAS_UNK_80)) {
            if (material->flags & MATERIAL_XYZ_BUMPS) {
                if (material->flags & MATERIAL_LIGHT_PICTURE_1) // never: these two flags together were taken apart above
                    materials->flags |= MATERIALS_XYZ_BUMPS_PICTURE_1;
                else if (material->flags & MATERIAL_LIGHT_PICTURE_2)
                    materials->flags |= MATERIALS_XYZ_BUMPS_PICTURE_2;
                else
                    materials->flags |= MATERIALS_XYZ_BUMPS;
            } else {
                if (material->flags & MATERIAL_LIGHT_PICTURE_1)
                    materials->flags |= MATERIALS_BUMPS_PICTURE_1;
                else if (material->flags & MATERIAL_LIGHT_PICTURE_2)
                    materials->flags |= MATERIALS_BUMPS_PICTURE_2;
                else
                    materials->flags |= MATERIALS_BUMPS;
            }
            if (kind & MATERIAL_HAS_LIGHT_BUMPS)
                has_light_bumps = 1;
        }
        if (material->flags & (MATERIAL_UNK_20 | MATERIAL_COLOR_HAS_BUMPS))
            materials->flags |= MATERIALS_NEED_BUMP_AXES;

        for (int j = 0; j < textures.texture_count; j++) {
            MaterialTexture *texture = &textures.list[j];
            int bias_kind;

            switch (texture->kind) {
            case 3:
            case 4:
                bias_kind = 4;
                if (texture->format == MATERIAL_FORMAT_16)
                    bias_kind = 3;
                break;
            case 5:
                bias_kind = 2;
                break;
            case 7:
            case 8:
                bias_kind = 7;
                break;
            default:
                bias_kind = 1;
                break;
            }
            has_numbers = (has_numbers != 0) | (RS_materialTextureInit(&texture->checksum, &texture->texture, &texture->palette, texture->width,
                texture->height, texture->format, texture->mipmap_count, bias_kind, wrap_s, wrap_t, name) != 0);
        }
        textures.has_textures = 1;
    }

    if (!has_light_bumps && (materials->flags & MATERIALS_ANY_BUMPS))
        materials->flags |= MATERIALS_NO_LIGHT_BUMPS;
    if (has_numbers) {
        unsigned int count;

        RS_texMgrClearTextureSets(texture_manager);
        RS_texMgrGetTextureSet(texture_manager, materials, &count);
        materials->flags |= count << MATERIALS_TEXTURE_COUNT_SHIFT & MATERIALS_TEXTURE_COUNT;
    }
}

// Makes one of the textures of a material ready for drawing. Its picture is found by a checksum, and can be larger or smaller than the material says.
int RS_materialTextureInit(const TextureChecksum *checksum, TextureObject *texture, PaletteObject *palette, u16 width, u16 height, int format,
                           unsigned int mipmap_count, int bias_kind, int wrap_s, int wrap_t, const char *name)
{
    u8 size_shifts;
    u8 missing_mipmaps;
    u8 number;
    void *pixels = RS_textureBanksFindPixels(checksum, &size_shifts, &missing_mipmaps, &number);

    if (size_shifts || missing_mipmaps) {
        // Four bits for each side: 8 says that it is doubled instead of halved, the rest how many times.
        int width_shift = size_shifts >> 4;
        int height_shift = size_shifts & 15;

        if (width_shift & 8)
            width <<= width_shift & 7;
        else
            width >>= width_shift & 7;
        if (height_shift & 8)
            height <<= height_shift & 7;
        else
            height >>= height_shift & 7;
        width >>= missing_mipmaps;
        height >>= missing_mipmaps;
        mipmap_count -= missing_mipmaps;
    }
    const TextureLodBiases *biases = RS_lodBiasesGet();

    if (format == MATERIAL_FORMAT_16)
        format = GX_TF_C4;
    if (format == MATERIAL_FORMAT_15)
        format = GX_TF_CMPR;
    int is_smooth = 1; // the colors of a palette can't be mixed between two sizes
    if (format == GX_TF_C8) {
        u16 *colors = (u16 *)pixels; // the pixels come after them

        GXInitTlutObj(palette, colors, GX_TL_RGB5A3, 256);
        is_smooth = 0;
        fn_7F639BE8(texture, &colors[256], width, height, GX_TF_C8, wrap_s, wrap_t, 0, 0);
    } else if (format == GX_TF_C4) {
        is_smooth = 0;
        fn_7F639BE8(texture, pixels, width, height, GX_TF_C4, wrap_s, wrap_t, 0, 2);
    } else {
        fn_7F63999C(texture, pixels, width, height, format, wrap_s, wrap_t, 0);
    }

    if (mipmap_count > 1) {
        float bias = 0.0f;

        switch (bias_kind) {
        case 3:
            bias = biases->unk_8;
            break;
        case 4:
            bias = biases->bump_bias;
            break;
        case 2:
            bias = biases->unk_4;
            break;
        case 5:
            bias = biases->unk_14;
            break;
        case 6:
            bias = biases->unk_18;
            break;
        case 1:
            bias = biases->color_bias;
            break;
        case 7:
            bias = biases->unk_10;
            break;
        }
        fn_7F639C30(texture, is_smooth ? FILTER_LINEAR_BOTH_MIPMAPS : FILTER_LINEAR_NEAREST_MIPMAP, FILTER_LINEAR, 0.0f, mipmap_count - 1.0f, bias, 0, 0, ANISOTROPY_1);
    }
    if (number) {
        int has_priority_boost = (bias_kind >= 2 && bias_kind <= 4) || bias_kind == 7;

        RS_texMgrSetupRecord(texture_manager, texture, number, has_priority_boost, name);
    }
    return number != 0;
}

// Lets the texture manager forget all textures of some materials.
void RS_materialsUnlinkTextures(MaterialList *materials)
{
    for (unsigned int i = 0; i < materials->count; i++) {
        MaterialTextures &textures = materials->materials[i].textures;

        for (unsigned int j = 0; j < textures.texture_count; j++)
            RS_forgetTexture(&textures.list[j].texture);
        textures.has_textures = 0;
    }
    materials->flags = 0;
}

// Lets the texture manager forget a texture. Returns whether it had it.
int RS_textureUnlink(TextureObject *texture)
{
    return RS_forgetTexture(texture);
}

// Lets the texture manager forget one of the textures of a material, and counts one less for the materials.
void RS_materialUnlinkTexture(MaterialList *materials, Material *material, int place)
{
    if (RS_forgetTexture(RS_materialGetTexture(material, place))) {
        materials->flags = (materials->flags & ~MATERIALS_TEXTURE_COUNT)
            | ((materials->flags & MATERIALS_TEXTURE_COUNT) - (1 << MATERIALS_TEXTURE_COUNT_SHIFT));
    }
}

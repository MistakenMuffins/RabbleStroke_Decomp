#include "graphics/image.h"
#include "graphics_library.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "shading/texture_setup.h"
#include "weapons/laser.h"
#include "graphics_numbers.h"

// Makes a picture that has no file of the game: with pixels of its own, which are all 0 at first. format: TEXTURE_FILE_...
void RS_imageCreateBlank(ScreenImage *image, int width, int height, int format, int unk_r7, int is_clamped)
{
    int pixel_bits = 0;
    int palette_size = 0;

    switch ((unsigned char)format) {
    case TEXTURE_FILE_I4:
        pixel_bits = 4;
        break;
    case TEXTURE_FILE_IA4:
        pixel_bits = 8;
        break;
    case TEXTURE_FILE_I8:
        pixel_bits = 8;
        break;
    case TEXTURE_FILE_IA8:
        pixel_bits = 16;
        break;
    case TEXTURE_FILE_C4:
        pixel_bits = 4;
        palette_size = 16 * sizeof(unsigned short);
        break;
    case TEXTURE_FILE_C8:
        pixel_bits = 8;
        palette_size = 256 * sizeof(unsigned short);
        break;
    case TEXTURE_FILE_C14:
        pixel_bits = 16;
        palette_size = 16384 * sizeof(unsigned short);
        break;
    case TEXTURE_FILE_RGB5A3:
        pixel_bits = 16;
        break;
    case TEXTURE_FILE_RGB565:
        pixel_bits = 16;
        break;
    case TEXTURE_FILE_RGB5A3_B:
        pixel_bits = 16;
        break;
    case TEXTURE_FILE_RGBA8:
        pixel_bits = 32;
        break;
    case TEXTURE_FILE_RGBA8_B:
        pixel_bits = 32;
        break;
    case TEXTURE_FILE_CMPR:
        pixel_bits = 16; // more than it needs: 4
        break;
    }

    int size = width * height * pixel_bits / 8;
    int head_size = palette_size + TEXTURE_FILE_HEAD_SIZE;
    size += head_size;

    TextureFile *file = (TextureFile *)RS_memAlloc(size, 6);
    RS_memSet(file, 0, size);
    file->width = width;
    file->height = height;
    file->format = format;
    file->unk_6 = unk_r7;
    file->unk_8 = 1;
    file->mipmap_count = 1;
    file->unk_c = 0;
    file->unk_10 = 0;
    RS_setUpTexture(image, file, file->pixels, is_clamped);
    image->flags |= IMAGE_OWNS_FILE;
}

// Draws a picture flat on the screen: from its upper left corner to the right and down, unless flags say something else. Up is positive.
void RS_imageDraw(ScreenImage *image, float x, float y, float width, float height, int flags, const Color *color, int keeps_matrix)
{
    if (!color)
        color = &image_default_color;
    if (!color->a)
        return;

    if (flags & IMAGE_DRAW_FROM_RIGHT)
        x -= width;
    if (flags & IMAGE_DRAW_FROM_BOTTOM)
        y += height;
    if (flags & IMAGE_DRAW_CENTERED) {
        x -= width * 0.5f;
        y += height * 0.5f;
    }

    float right;
    float bottom;
    if (flags & IMAGE_DRAW_MIRROR_X) {
        right = x;
        x += width;
    } else {
        right = x + width;
    }
    if (flags & IMAGE_DRAW_MIRROR_Y) {
        bottom = y;
        y = bottom - height;
    } else {
        bottom = y - height;
    }

    RS_imageSetupDraw(image, keeps_matrix, 0, 0);
    GXSetTevColor(GX_TEVREG0, *color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(x, y);
    RS_writeFlatPosition(0.0f, 0.0f);
    RS_writeFlatPosition(right, y);
    RS_writeFlatPosition(1.0f, 0.0f);
    RS_writeFlatPosition(right, bottom);
    RS_writeFlatPosition(1.0f, 1.0f);
    RS_writeFlatPosition(x, bottom);
    RS_writeFlatPosition(0.0f, 1.0f);
}

// Draws a part of a picture flat on the screen. low and high: which part, from 0 to 1.
void RS_imageDrawPart(ScreenImage *image, const Vec2 *place, const Vec2 *size, const Vec2 *low, const Vec2 *high, int flags, const Color *color,
                      int keeps_matrix)
{
    if (!color)
        color = &image_part_default_color;
    if (!color->a)
        return;

    float x = place->values[0];
    float y = place->values[1];
    if (flags & IMAGE_DRAW_FROM_RIGHT)
        x -= size->values[0];
    if (flags & IMAGE_DRAW_FROM_BOTTOM)
        y += size->values[1];
    if (flags & IMAGE_DRAW_CENTERED) {
        x -= size->values[0] * 0.5f;
        y += size->values[1] * 0.5f;
    }

    float right;
    float bottom;
    if (flags & IMAGE_DRAW_MIRROR_X) {
        right = x;
        x += size->values[0];
    } else {
        right = x + size->values[0];
    }
    if (flags & IMAGE_DRAW_MIRROR_Y) {
        bottom = y;
        y = bottom - size->values[1];
    } else {
        bottom = y - size->values[1];
    }

    RS_imageSetupDraw(image, keeps_matrix, 0, 0);
    GXSetTevColor(GX_TEVREG0, *color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(x, y);
    RS_writeFlatPosition(low->values[0], low->values[1]);
    RS_writeFlatPosition(right, y);
    RS_writeFlatPosition(high->values[0], low->values[1]);
    RS_writeFlatPosition(right, bottom);
    RS_writeFlatPosition(high->values[0], high->values[1]);
    RS_writeFlatPosition(x, bottom);
    RS_writeFlatPosition(low->values[0], high->values[1]);
}

// Draws a part of a picture at a place in front of the camera, turned to it. low and high: which part, from 0 to 1.
void RS_imageDrawInWorld(ScreenImage *image, const Vec3 *place, const Vec2 *size, const Vec2 *low, const Vec2 *high, int flags, const Color *color)
{
    if (!color)
        color = &image_in_world_default_color;
    if (!color->a)
        return;

    float x = place->u.values[0];
    float y = place->u.values[1];
    if (flags & IMAGE_DRAW_FROM_RIGHT)
        x -= size->values[0];
    if (flags & IMAGE_DRAW_FROM_BOTTOM)
        y += size->values[1];
    if (flags & IMAGE_DRAW_CENTERED) {
        x -= size->values[0] * 0.5f;
        y += size->values[1] * 0.5f;
    }

    float right;
    float bottom;
    if (flags & IMAGE_DRAW_MIRROR_X) {
        right = x;
        x += size->values[0];
    } else {
        right = x + size->values[0];
    }
    if (flags & IMAGE_DRAW_MIRROR_Y) {
        bottom = y;
        y = bottom - size->values[1];
    } else {
        bottom = y - size->values[1];
    }

    RS_imageSetupDraw(image, 0, 1, (flags & IMAGE_DRAW_HIDDEN_BY_THINGS) != 0);
    GXSetTevColor(GX_TEVREG0, *color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writePosition(x, y, place->u.values[2]);
    RS_writeFlatPosition(low->values[0], low->values[1]);
    RS_writePosition(right, y, place->u.values[2]);
    RS_writeFlatPosition(high->values[0], low->values[1]);
    RS_writePosition(right, bottom, place->u.values[2]);
    RS_writeFlatPosition(high->values[0], high->values[1]);
    RS_writePosition(x, bottom, place->u.values[2]);
    RS_writeFlatPosition(low->values[0], high->values[1]);
}

// Sets up the graphics chip for drawing a picture: its color is multiplied with that of the texture, or takes the texture's place with IMAGE_ONLY_SHAPE. A second texture
// makes it less opaque.
void RS_imageSetupDraw(ScreenImage *image, int keeps_matrix, int is_in_world, int is_hidden_by_things)
{
    int scale = image->flags & IMAGE_TWICE_AS_BRIGHT ? 1 : image->flags & IMAGE_FOUR_TIMES_AS_BRIGHT ? 2 : 0;

    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    if (!keeps_matrix || is_in_world)
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    if (image->flags & IMAGE_ADDITIVE)
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_BLACK);
    else
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    if (is_in_world && is_hidden_by_things)
        GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    else
        GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);

    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    if (image->flags & IMAGE_ONLY_SHAPE)
        setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXA, GX_CC_ZERO, 0, 0, 1, scale, GX_TEVPREV);
    else
        setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, scale, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, scale, GX_TEVPREV);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    if (image->flags & IMAGE_HAS_ALPHA_TEXTURE) {
        GXSetNumTevStages(2);
        fn_7F63B978(1, 0, 1, CHANNEL_NONE);
        if (image->flags & IMAGE_ONLY_SHAPE)
            setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXA, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, scale, GX_TEVPREV);
        fn_7F63A210(&image->alpha_texture, 1);
    } else {
        GXSetNumTevStages(1);
    }

    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    if (is_in_world)
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    else
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
    if (image->flags & IMAGE_HAS_PALETTE)
        fn_7F63A29C(image->used_palette, 0);
    fn_7F63A210(image, 0);
}

// Makes the texture of a file ready for drawing. is_clamped: it does not repeat.
void RS_textureInit(LoadedTexture *result, TextureFile *file, int is_clamped)
{
    RS_setUpTexture(result, file, file->pixels, is_clamped);
}

// The width of a texture in pixels.
int RS_textureGetWidth(const LoadedTexture *texture)
{
    return texture->file->width;
}

// The height of a texture in pixels.
int RS_textureGetHeight(const LoadedTexture *texture)
{
    return texture->file->height;
}

// Lets go of a texture. Its file stays.
void RS_textureFree(LoadedTexture *texture)
{
    RS_releaseTexture(texture);
}

// Makes a copy of a picture's colors that can be changed without changing the picture's file. Returns 0 if the picture has no palette.
ImagePalette *RS_imageCopyPalette(ScreenImage *image)
{
    ImagePalette *result = (ImagePalette *)RS_memAlloc(sizeof(ImagePalette), 6);
    int count;

    switch ((unsigned char)image->file->format) {
    case TEXTURE_FILE_C4:
        count = 16;
        break;
    case TEXTURE_FILE_C8:
        count = 256;
        break;
    default:
        return 0; // BUG: the memory is never freed
    }
    GXInitTlutObj(&result->object, result->colors, GX_TL_RGB5A3, count);
    RS_memCopy(result->colors, image->file->colors, count * sizeof(unsigned short));
    return result;
}

// Loads the texture of a picture.
void ScreenImage::RS_init(const char *name, int is_clamped)
{
    TextureFile *file = RS_textureFind(name, 0);

    if (!file)
        RS_debugPrint("IMGextended::init(%s) failed\n", name);
    RS_setUpTexture(this, file, file->pixels, is_clamped);
}

// Frees a picture: its textures, and its file if it has one of its own.
void RS_imageFree(ScreenImage *image)
{
    if (image->flags & IMAGE_IS_LOADED) {
        if (image->flags & IMAGE_HAS_ALPHA_TEXTURE)
            RS_textureCacheRemoveTexture(&image->alpha_texture);
        if (image->flags & IMAGE_OWNS_FILE)
            RS_memFree(image->file);
        RS_releaseTexture(image);
    }
}

// Gives a picture a second texture, the one for its opacity.
void RS_imageSetAlphaTexture(ScreenImage *image, const char *name)
{
    TextureFile *file = RS_textureFind(name, 0);

    int is_clamped = image->flags & IMAGE_IS_CLAMPED;
    RS_textureInitFromFile(&image->alpha_texture, 0, file, file->pixels, !is_clamped, 0.0f);
    image->alpha_file = file;
    image->flags |= IMAGE_HAS_ALPHA_TEXTURE;
}

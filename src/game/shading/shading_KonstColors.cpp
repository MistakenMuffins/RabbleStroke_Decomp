#include "effects/marks.h"
#include "graphics/image.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "shading/tev.h"

// Makes the texture of a file ready for drawing. palette: for the formats that need one, else 0. pixels: 0 for those of the file. wrap: WRAP_CLAMP or WRAP_REPEAT,
// in both directions. lod_bias: what is added to the number of the smaller picture that the graphics chip takes.
void RS_textureInitFromFile(TextureObject *texture, PaletteObject *palette, TextureFile *file, void *pixels, int wrap, float lod_bias)
{
    int color_count = 0;
    int format;

    if (!pixels)
        pixels = file->pixels;
    switch ((unsigned char)file->format) {
    case TEXTURE_FILE_I4:
        format = GX_TF_I4;
        color_count = 0;
        break;
    case TEXTURE_FILE_IA4:
        format = GX_TF_IA4;
        break;
    case TEXTURE_FILE_I8:
        format = GX_TF_I8;
        break;
    case TEXTURE_FILE_IA8:
        format = GX_TF_IA8;
        color_count = 0;
        break;
    case TEXTURE_FILE_C4:
        format = GX_TF_C4;
        color_count = 16;
        break;
    case TEXTURE_FILE_C8:
        format = GX_TF_C8;
        color_count = 256;
        break;
    case TEXTURE_FILE_C14: // color_count stays 0
        format = GX_TF_C14X2;
        break;
    case TEXTURE_FILE_RGB565:
        format = GX_TF_RGB565;
        break;
    case TEXTURE_FILE_RGB5A3:
    case TEXTURE_FILE_RGB5A3_B:
        format = GX_TF_RGB5A3;
        break;
    case TEXTURE_FILE_RGBA8:
        format = GX_TF_RGBA8;
        break;
    case TEXTURE_FILE_RGBA8_B:
        format = GX_TF_RGBA8;
        break;
    case TEXTURE_FILE_CMPR:
        format = GX_TF_CMPR;
        break;
    default:
        format = GX_TF_I4;
        break;
    }

    if (format == GX_TF_C4 || format == GX_TF_C8 || format == GX_TF_C14X2) {
        unsigned short *colors = (unsigned short *)pixels; // the pixels come after them

        GXInitTlutObj(palette, colors, GX_TL_RGB5A3, color_count);
        fn_7F639BE8(texture, &colors[color_count], file->width, file->height, format, wrap, wrap, 0, 0);
    } else {
        fn_7F63999C(texture, pixels, file->width, file->height, format, wrap, wrap, 0);
    }
    if (file->mipmap_count > 1)
        fn_7F639C30(texture, FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, file->mipmap_count - 1.0f, lod_bias, 0, 0, ANISOTROPY_1);
}

// Makes all constant colors 0.
void RS_constantColorsClear()
{
    for (int i = 0; i < CONSTANT_COLOR_COUNT; i++) {
        constant_colors[i].r = 0;
        constant_colors[i].g = 0;
        constant_colors[i].b = 0;
        constant_colors[i].a = 0;
        fn_7F63B6B4(i, constant_colors[i]);
    }
}

// Changes the alpha of a constant color.
void RS_constantColorSetAlpha(int constant, int alpha)
{
    Color *color = &constant_colors[constant];
    if (color->a != alpha) {
        color->a = alpha;
        fn_7F63B6B4(constant, constant_colors[constant]);
    }
}

// Changes a constant color, but not its alpha.
void RS_constantColorSetRgb(int constant, int r, int g, int b)
{
    Color *color = &constant_colors[constant];
    if (color->r != r || color->g != g || color->b != b) {
        color->r = r;
        color->g = g;
        color->b = b;
        fn_7F63B6B4(constant, *color);
    }
}

// Changes a constant color.
void RS_constantColorSetRgba(int constant, u8 r, u8 g, u8 b, u8 a)
{
    Color *color = &constant_colors[constant];
    if (color->r != r || color->g != g || color->b != b || color->a != a) {
        color->r = r;
        color->g = g;
        color->b = b;
        color->a = a;
        fn_7F63B6B4(constant, *color);
    }
}

// Changes a constant color.
void RS_constantColorSet(int constant, const Color *color)
{
    Color *current = &constant_colors[constant];
    if (current->r != color->r || current->g != color->g || current->b != color->b || current->a != color->a) {
        *current = *color;
        fn_7F63B6B4(constant, *current);
    }
}

// Changes the red part of a constant color. Materials use the parts for different things.
void RS_constantColorSetRed(int constant, int r)
{
    Color *color = &constant_colors[constant];
    if (color->r != r) {
        color->r = r;
        fn_7F63B6B4(constant, constant_colors[constant]);
    }
}

// Changes the green part of a constant color. Materials use the parts for different things.
void RS_constantColorSetGreen(int constant, int g)
{
    Color *color = &constant_colors[constant];
    if (color->g != g) {
        color->g = g;
        fn_7F63B6B4(constant, constant_colors[constant]);
    }
}

// Changes the blue part of a constant color. Materials use the parts for different things.
void RS_constantColorSetBlue(int constant, int b)
{
    Color *color = &constant_colors[constant];
    if (color->b != b) {
        color->b = b;
        fn_7F63B6B4(constant, constant_colors[constant]);
    }
}

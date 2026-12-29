#include "effects/marks.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics/viewport_stack.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "console.h"
#include "shading/tev.h"

enum { SAMPLE_COUNT = 7 };

extern "C" {

// Makes the two materials for RS_viewportSetupFlat, both white: one without and one with a texture. And no viewport is in use yet.
void RS_viewportInitMaterials()
{
    RS_memClear(&flat_color_material, sizeof(Material));
    flat_color_material.flags |= MATERIAL_UNLIT | MATERIAL_KEEPS_DEPTH;
    flat_color_material.kind = MATERIAL_KIND_PLAIN;
    flat_color_material.color.r = 255;
    flat_color_material.color.g = 255;
    flat_color_material.color.b = 255;
    flat_color_material.color.a = 255;

    RS_memClear(&flat_texture_material, sizeof(Material));
    flat_texture_material.flags |= MATERIAL_UNLIT | MATERIAL_KEEPS_DEPTH;
    flat_texture_material.kind = MATERIAL_KIND_TEXTURE;
    flat_texture_material.color.r = 255;
    flat_texture_material.color.g = 255;
    flat_texture_material.color.b = 255;
    flat_texture_material.color.a = 255;

    viewport_stack_count = 0;
}

}

// The same as RS_viewportOutsideStrip, for RS_viewportApply.
inline int RS_isOutsideStrip(Viewport *viewport, int strip)
{
    RS_viewportUpdatePixels(viewport);

    unsigned int top = viewport->y;
    unsigned int bottom = top + viewport->height - 1;
    unsigned int middle = viewport->mode->height / 2;

    if (strip == 1 && top >= middle)
        return 1;
    if (strip == 2 && bottom < middle)
        return 1;
    return 0;
}

// Gives the settings of a viewport to the graphics chip, so that everything is drawn into it from now on. The strip is the half of the screen
// that is drawn: 0 for all of it at once, 1 for the upper and 2 for the lower one. is_applied: the chip has all of this already. Returns whether any of the
// viewport is in there.
int RS_viewportApply(Viewport *viewport, unsigned char strip, ViewCamera *camera, int is_applied)
{
    viewport->last_strip = strip;
    viewport->camera = camera;
    if (RS_isOutsideStrip(viewport, viewport->last_strip))
        return 0;
    if (is_applied)
        return 1;

    RS_viewportSetGXViewport(viewport, 0, 0);
    RS_viewportApplyFog(viewport);
    GXSetPixelFmt(viewport->pixel_format, viewport->pixel_format == PIXELS_RGB565_DEPTH_16 ? viewport->z_format : DEPTH_LINEAR);
    fn_7F63C06C(viewport->has_dither);
    fn_7F63BED8(viewport->writes_color);
    fn_7F63BF04(viewport->writes_alpha);
    fn_7F63C098(viewport->has_fixed_alpha, viewport->fixed_alpha);
    fn_7F638B60(viewport->pixel_format == PIXELS_RGB565_DEPTH_16, viewport->mode->sample_pattern, 0, 0); // the pattern for antialiasing
    int projection = viewport->projection_count - 1;
    fn_7F63C390(viewport->projections[projection], viewport->projection_types[projection]);

    unsigned int middle = viewport->mode->height / 2;
    unsigned int top = viewport->y;
    unsigned int height = viewport->height;
    unsigned int bottom = top + height - 1;
    switch (strip) {
    case 0:
        viewport->strip_top = 0;
        if (viewport->has_border)
            GXSetScissor(viewport->x + viewport->border, top + viewport->border, viewport->width - viewport->border * 2,
                height - viewport->border * 2);
        else
            GXSetScissor(viewport->x, top, viewport->width, height);
        break;

    case 1:
        // Two lines more than the half: the filter against flicker needs those around each line (RS_screenCopyPicture).
        if (bottom > middle + 1)
            bottom = middle + 1;
        GXSetScissor(viewport->x, top, viewport->width, bottom - top + 1);
        viewport->strip_top = 0;
        break;

    case 2: {
        // It also begins two lines earlier, or one if the half is odd: it has to begin with an even line.
        unsigned int overlap = 2;
        if (middle & 1)
            overlap = 1;
        middle -= overlap;
        unsigned int strip_top = middle;
        if (middle < top)
            middle = top;
        GXSetScissor(viewport->x, middle, viewport->width, bottom - middle + 1);
        viewport->strip_top = strip_top;
        middle = strip_top;
        break;
    }
    }

    fn_7F63C8C0(0, viewport->strip_top); // moves the picture up, so that the strip begins at the first line of the graphics chip's memory
    return 1;
}

// Copies the picture of a viewport into a texture, and makes the smaller copies of the texture (its levels): the graphics chip can halve a picture
// while it copies, so that each two levels need the picture only once. For the others the texture itself is drawn into the viewport, smaller.
// half: 1 and 2 for the halves of a picture of 450 lines, which go into the same texture one after the other. The lower one begins with line 224
// (RS_viewportApply), where a row of the texture's blocks begins, too. The upper one brings a few lines too many, which the lower one covers.
TextureObject *RS_viewportCopyToTexture(Viewport *viewport, TextureObject *texture, int flags, int format, int half)
{
    int clears_color = flags & 1;
    int clears_alpha = flags >> 1 & 1;
    int clears_depth = flags >> 2 & 1;

    if (viewport->pixel_format != PIXELS_RGBA6_DEPTH_24)
        clears_alpha = 0; // the picture has none

    int clears = 0;

    if (clears_color || clears_alpha || clears_depth)
        clears = 1;
    RS_shadingResetMaterial(shading_state);

    unsigned int width = viewport->width & ~1;
    unsigned int height = viewport->height & ~1;
    int texture_format = GXGetTexObjFmt(texture);
    u8 *pixels = (u8 *)(GXGetTexObjData(texture) | OS_BASE_CACHED);
    u8 level_count = (u8)(fn_7F639FF4(texture) + 1.0f);
    int is_halved = fn_7F639E64(texture) == width >> 1;

    if (format == -1) { // for a texture with one channel the red of the picture is taken
        format = texture_format;
        if (texture_format == GX_TF_I4)
            format = GX_CTF_R4;
        else if (texture_format == GX_TF_I8)
            format = GX_CTF_R8;
        else if (texture_format == GX_TF_IA8)
            format = GX_CTF_RA8;
    }
    if (clears) {
        int writes_alpha = viewport->writes_alpha ? 1 : 0; // only what is written is cleared

        if (clears_alpha != writes_alpha)
            fn_7F63BF04(clears_alpha);

        int writes_color = viewport->writes_color ? 1 : 0;

        if (clears_color != writes_color)
            fn_7F63BED8(clears_color);
        GXSetZMode(0, PASSES_ALWAYS, clears_depth);
    }
    if (flags & 8) // the picture is filtered
        fn_7F638B60(0, 0, 1, copy_filter);
    else
        fn_7F638B60(0, 0, 0, 0);
    for (u8 level = 1; level <= level_count; level += 2) {
        u16 level_width = width >> (level - 1);
        u16 level_height = height >> (level - 1);
        unsigned int offset;
        int copied_height;

        if (level_count > 1)
            offset = GXGetTexBufferSize(width, height, texture_format, 1, level - 1);
        else
            offset = 0;
        copied_height = level_height;
        if (half) {
            if (half == 1)
                copied_height = 228;
            if (half == 2) {
                offset = GXGetTexBufferSize(width, 224, texture_format, 0, 0);
                copied_height = 226;
            }
        }
        fn_7F6384F8(viewport->x, viewport->y, level_width, copied_height);
        if (is_halved)
            fn_7F6385A8(level_width >> 1, level_height >> 1, format, 1);
        else
            fn_7F6385A8(level_width, level_height, format, 0);
        fn_7F638EE4(pixels + offset, level == level_count && clears);
        if (level == level_count)
            break;
        fn_7F6385A8(level_width >> 1, level_height >> 1, format, 1);
        fn_7F638EE4(pixels + GXGetTexBufferSize(width, height, texture_format, 1, level), clears);
        if (level + 1 == level_count)
            break;
        fn_7F637CB4();
        RS_viewportDrawTextureLevel(viewport, texture, level + 1);
    }
    fn_7F63BF04(viewport->writes_alpha);
    fn_7F63BED8(viewport->writes_color);
    RS_textureCacheInvalidateTexture(texture);
    fn_7F637CB4();
    return texture;
}

// Draws a level of a texture into a viewport, over a rectangle of the size of that level, so that RS_viewportCopyToTexture can copy the next smaller ones from it.
// For that the texture is drawn without its smaller levels for a moment.
void RS_viewportDrawTextureLevel(Viewport *viewport, TextureObject *texture, unsigned int level)
{
    unsigned short width = fn_7F639E64(texture) >> level;
    unsigned short height = fn_7F639E74(texture) >> level;

    if (viewport->has_border)
        GXSetScissor(viewport->x + viewport->border, viewport->y + viewport->border, width - viewport->border * 2, height - viewport->border * 2);
    RS_textureCacheRemoveTexture(texture);

    Material material;
    unsigned char clamps_bias;
    unsigned char is_edge_lod;
    int min_filter;
    int mag_filter;
    float min_lod;
    float max_lod;
    float lod_bias;
    int max_aniso;

    fn_7F639EBC(texture, &min_filter, &mag_filter, &min_lod, &max_lod, &lod_bias, &clamps_bias, &is_edge_lod, &max_aniso);
    fn_7F639C30(texture, FILTER_NEAREST, FILTER_NEAREST, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);

    RS_memClear(&material, sizeof(material));
    material.color.r = 255;
    material.color.g = 255;
    material.color.b = 255;
    material.kind = MATERIAL_KIND_TEXTURE;
    material.flags = MATERIAL_UNLIT;
    material.color.a = 255;
    RS_materialSetTexture(&material, 0, 0, texture);
    RS_materialSetTextureCount(&material, 1);

    RS_pushViewport(viewport, 0, 0);
    if (viewport->projection_count > 1)
        fn_7F63C390(viewport->projections[0], viewport->projection_types[0]);
    RS_viewportSetGXViewport(viewport, width, height);
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&material, &material.color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    RS_gfxSetDepth(PASSES_ALWAYS, 0);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_sendSquareCorner(-1, 1, 0, 0);
    RS_sendSquareCorner(1, 1, 1, 0);
    RS_sendSquareCorner(1, -1, 1, 1);
    RS_sendSquareCorner(-1, -1, 0, 1);

    RS_textureCacheRemoveTexture(texture);
    fn_7F639C30(texture, min_filter, mag_filter, min_lod, max_lod, lod_bias, clamps_bias, is_edge_lod, max_aniso);
    RS_textureCacheRemoveTexture(RS_materialGetTexture(&material, 0));
    if (viewport->has_border)
        GXSetScissor(viewport->x + viewport->border, viewport->y + viewport->border, viewport->width - viewport->border * 2,
            viewport->height - viewport->border * 2);
    RS_viewportSetGXViewport(viewport, 0, 0);

    int projection = viewport->projection_count - 1;

    fn_7F63C390(viewport->projections[projection], viewport->projection_types[projection]);
    RS_popViewport();
}

// Turns a place in the picture of a viewport (-1 to 1, up is positive) into pixels of the screen. Places outside of it are moved to its edge.
void RS_viewportPlaceToPixels(Viewport *viewport, int *x, int *y, const Vec2 *place)
{
    RS_viewportUpdatePixels(viewport);

    float side = place->values[0] * 0.5f + 0.5f; // both from 0 to 1 now
    float down = 1.0f - (place->values[1] * 0.5f + 0.5f);

    *x = (unsigned int)(side * viewport->width + viewport->x);
    *y = (unsigned int)(down * viewport->height + viewport->y);
    if (*x < 0)
        *x = 0;
    else if (*x >= viewport->width + viewport->x)
        *x = viewport->width + viewport->x - 1;
    // BUG: a viewport that does not begin at 0 still lets places before it through, here and above.
    if (*y < 0)
        *y = 0;
    else if (*y >= viewport->height + viewport->y)
        *y = viewport->height + viewport->y - 1;
}

// Sets up the vertices for a square over the whole viewport: small whole numbers, with the place in the texture if there is one. Then draws it
// if draws is set.
void RS_viewportSetupSquare(int has_texture, int draws)
{
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    if (has_texture) {
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    }
    if (draws) {
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_sendSquareCorner(-1, 1);
        if (has_texture)
            RS_writeSignedTexCoord(0, 0);
        RS_sendSquareCorner(1, 1);
        if (has_texture)
            RS_writeSignedTexCoord(1, 0);
        RS_sendSquareCorner(1, -1);
        if (has_texture)
            RS_writeSignedTexCoord(1, 1);
        RS_sendSquareCorner(-1, -1);
        if (has_texture)
            RS_writeSignedTexCoord(0, 1);
    }
}

// Blurs a texture: draws it over the viewport, blurred to the sides, copies that back into it, and draws it again, blurred up and down. So the result is in the
// viewport, and the texture is only half done. Each pixel becomes the mix of seven pixels of the texture that are blur pixels apart. They count 1/16, 2/16,
// 3/16, 4/16, 3/16, 2/16 and 1/16, and brightness (in 256ths) is added to all but the one in the middle.
void RS_viewportBlurTexture(Viewport *viewport, TextureObject *texture, float blur, int brightness)
{
    Matrix34 matrix;
    unsigned int i;

    float width = fn_7F639E64(texture);
    float height = fn_7F639E74(texture);
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(SAMPLE_COUNT);
    GXSetNumTevStages(SAMPLE_COUNT);
    for (i = 0; i < SAMPLE_COUNT; i++) {
        GXSetTexCoordGen2(i, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0 + i * 3, 0, SECOND_MATRIX_NONE);
        fn_7F63B978(i, i, 0, CHANNEL_NONE);
    }
    setTevColor(0, GX_CC_ZERO, GX_CC_A2, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_A1, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(2, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B728(3, COLOR_CONSTANT_1_4);
    setTevColor(3, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(4, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(5, GX_CC_ZERO, GX_CC_A1, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(6, GX_CC_ZERO, GX_CC_A2, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A2, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_A1, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(3, ALPHA_CONSTANT_1_4);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(5, GX_CA_ZERO, GX_CA_A1, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(6, GX_CA_ZERO, GX_CA_A2, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG0, brightness + 48);
    setTevRegisterAlpha(GX_TEVREG1, brightness + 32);
    setTevRegisterAlpha(GX_TEVREG2, brightness + 16);

    RS_mtxIdentity(matrix);
    for (i = 0; i < SAMPLE_COUNT; i++) {
        matrix[0][3] = blur * (i - 3.0f) / width;
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0 + i * 3, MATRIX_IS_2X4);
    }
    RS_viewportSetupSquare(1, 1);

    int format = GXGetTexObjFmt(texture);
    if (format == GX_TF_I8)
        format = viewport->writes_color ? GX_CTF_R8 : GX_CTF_A8;
    if (format == GX_TF_I4)
        format = GX_CTF_R4;
    if (format == GX_TF_IA8)
        format = GX_CTF_RA8;
    RS_viewportCopyToTexture(viewport, texture, 0, format, 0);

    matrix[0][3] = 0.0f;
    for (i = 0; i < SAMPLE_COUNT; i++) {
        matrix[1][3] = blur * (i - 3.0f) / height;
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0 + i * 3, MATRIX_IS_2X4);
    }
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_sendSquareCorner(-1, 1, 0, 0);
    RS_sendSquareCorner(1, 1, 1, 0);
    RS_sendSquareCorner(1, -1, 1, 1);
    RS_sendSquareCorner(-1, -1, 0, 1);
    fn_7F63B784(3, ALPHA_CONSTANT_1);
}

// Adds all lines of a texture to each other, each times alpha: every one is drawn over the whole viewport. So each column of the picture gets one color.
void RS_viewportAddTextureLines(Viewport *, TextureObject *texture, u8 alpha)
{
    Matrix34 matrix;

    fn_7F639E64(texture); // the width: not used
    float height = fn_7F639E74(texture);

    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG0, alpha);
    RS_viewportSetupSquare(1, 0);
    RS_mtxIdentity(matrix);
    matrix[1][1] = 1.0f / height;
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    for (unsigned int i = 0; i < height; i++) {
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_sendSquareCorner(-1, 1);
        RS_writeSignedTexCoord(0, i);
        RS_sendSquareCorner(1, 1);
        RS_writeSignedTexCoord(1, i);
        RS_sendSquareCorner(1, -1);
        RS_writeSignedTexCoord(1, i + 1);
        RS_sendSquareCorner(-1, -1);
        RS_writeSignedTexCoord(0, i + 1);
    }
}

// Draws a texture over a viewport. alpha: 255 for the alpha of the texture and without mixing, less mixes it with the picture, everywhere the same.
void RS_viewportDrawTexture(Viewport *, TextureObject *texture, u8 alpha, int uses_swap)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(alpha < 255, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    int alpha_input = GX_CA_TEXA;
    if (alpha < 255)
        alpha_input = GX_CA_A0;
    int swap_table = GX_TEV_SWAP0;
    if (uses_swap)
        swap_table = GX_TEV_SWAP1;
    setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, alpha_input, 0, 0, 1, 0, GX_TEVPREV, swap_table);
    setTevRegisterAlpha(GX_TEVREG0, alpha);
    RS_viewportSetupSquare(1, 1);
}

// Draws a texture multiplied with itself twice, so that only what is bright stays.
void RS_viewportDrawTextureBrightParts(Viewport *, TextureObject *texture)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_viewportSetupSquare(1, 1);
}

// Draws the alpha of a texture as a color.
void RS_viewportDrawTextureAlpha(Viewport *, TextureObject *texture)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    RS_viewportSetupSquare(1, 1);
}

// Draws a texture 16 times as bright: the first stage adds it to itself and makes that 4 times as much, the second one twice.
void RS_viewportDrawTextureBrighter(Viewport *, TextureObject *texture)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, SCALE_BY_4, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, SCALE_BY_2, GX_TEVPREV);
    setTevAlpha(0, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, SCALE_BY_4, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, SCALE_BY_2, GX_TEVPREV);
    RS_viewportSetupSquare(1, 1);
}

// Changes only the alpha of the picture. logic_op: how alpha goes together with what is there, one of LOGIC_...
void RS_viewportCombineAlpha(Viewport *viewport, int logic_op, u8 alpha)
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumChans(1);
    RS_setUpSquare(GX_BM_LOGIC, GX_BL_ZERO, GX_BL_ZERO, logic_op);
    GXSetZCompLoc(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG0, alpha);
    if (viewport->writes_color)
        fn_7F63BED8(0);
    fn_7F63BF04(1);
    RS_viewportSetupSquare(0, 1);
    if (viewport->writes_color)
        fn_7F63BED8(1);
    fn_7F63BF04(viewport->writes_alpha);
    GXSetNumChans(0);
}

// Adds a texture to the picture. is_turned: by a quarter; uses_alpha: its alpha instead of its colors.
void RS_viewportAddTexture(Viewport *, TextureObject *texture, int is_turned, int uses_alpha)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, uses_alpha ? GX_CC_TEXA : GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_viewportSetupSquare(1, 0);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    if (is_turned) {
        RS_sendSquareCorner(-1, 1, 0, 1);
        RS_sendSquareCorner(1, 1, 0, 0);
        RS_sendSquareCorner(1, -1, 1, 0);
        RS_sendSquareCorner(-1, -1, 1, 1);
    } else {
        RS_sendSquareCorner(-1, 1, 0, 0);
        RS_sendSquareCorner(1, 1, 1, 0);
        RS_sendSquareCorner(1, -1, 1, 1);
        RS_sendSquareCorner(-1, -1, 0, 1);
    }
}

// Makes the picture darker where the texture has alpha: draws black with that, times alpha.
void RS_viewportDarkenByTexture(Viewport *, TextureObject *texture, u8 alpha)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 0, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG0, alpha);
    RS_viewportSetupSquare(1, 1);
}

// Adds a color to the picture.
void RS_viewportAddColor(Viewport *, const Color *color)
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumChans(1);
    RS_setUpSquare(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
    GXSetZCompLoc(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegister(GX_TEVREG0, *color);
    RS_viewportSetupSquare(0, 1);
    GXSetNumChans(0);
}

// Takes a color away from the picture.
void RS_viewportSubtractColor(Viewport *, const Color *color)
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumChans(1);
    RS_setUpSquare(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
    GXSetZCompLoc(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegister(GX_TEVREG0, *color);
    RS_viewportSetupSquare(0, 1);
    GXSetNumChans(0);
}

// Draws a texture, but where a channel of it is darker than in the color, that of the color. The first stage compares each channel (bias and scale 3)
// and gives 255 where the color has more, the second one chooses by that.
void RS_viewportDrawTextureWithMinimum(Viewport *, TextureObject *texture, const Color *color)
{
    RS_shadingResetMaterial(shading_state);
    RS_setUpSquare(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    GXSetZCompLoc(1);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_C0, GX_CC_TEXC, GX_CC_ONE, GX_CC_ZERO, 3, 0, 1, 3, GX_TEVPREV);
    setTevColor(1, GX_CC_TEXC, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegister(GX_TEVREG0, *color);
    RS_viewportSetupSquare(1, 1);
}

// Fills a viewport with a color. blends: with the alpha of the color, else it covers everything.
void RS_viewportDrawColor(Viewport *, const Color *color, int blends)
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumChans(1);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    int blend_type = GX_BM_NONE;
    if (blends)
        blend_type = GX_BM_BLEND;
    RS_setUpSquare(blend_type, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegister(GX_TEVREG0, *color);
    RS_viewportSetupSquare(0, 1);
    GXSetNumChans(0);
}

// Prepares drawing one flat thing without a depth test, with a color, a texture or both. If there is no texture, the alpha of the color is only used if
// has_alpha is set. The vertices have floats for the place, and small whole numbers for the texture.
void RS_viewportSetupFlat(const Color *color, TextureObject *texture, int has_alpha)
{
    Color opaque;

    RS_materialPrepareDraw(0);
    RS_lightsUseNone();
    if (!texture) {
        if (color && !has_alpha) {
            opaque.r = color->r;
            opaque.g = color->g;
            opaque.b = color->b;
            opaque.a = 255;
            color = &opaque;
        }
        RS_materialSetupDraw(&flat_color_material, color ? color : &flat_color_material.color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    } else {
        RS_materialSetTexture(&flat_texture_material, 0, 0, texture);
        RS_materialSetTextureCount(&flat_texture_material, 1);
        RS_materialSetupDraw(&flat_texture_material, color ? color : &flat_texture_material.color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    }
    RS_gfxSetDepth(PASSES_ALWAYS, 0);
    GXClearVtxDesc();
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    if (texture) {
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    }
    GXSetLineWidth(6, LINE_TEXTURE_WHOLE);
}

// The same as RS_viewportSetWritesAlpha and RS_viewportSetFixedAlpha.
inline void RS_setWritesAlpha(Viewport *viewport, int writes_alpha)
{
    if (viewport->writes_alpha != writes_alpha) {
        viewport->writes_alpha = writes_alpha;
        if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
            fn_7F63BF04(viewport->writes_alpha);
    }
}

inline void RS_setFixedAlpha(Viewport *viewport, int has_fixed_alpha, int alpha)
{
    if (viewport->has_fixed_alpha != has_fixed_alpha || viewport->fixed_alpha != alpha) {
        viewport->has_fixed_alpha = has_fixed_alpha;
        viewport->fixed_alpha = alpha;
        if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
            fn_7F63C098(viewport->has_fixed_alpha, viewport->fixed_alpha);
    }
}

// Fills a viewport with a color, by a square far away from the camera. writes_depth: its depth counts for what is drawn
// afterwards. sets_alpha: the picture gets the alpha of the color as well. has_alpha: the color is mixed with the picture by its alpha.
void RS_viewportFill(Viewport *viewport, const Color *color, int sets_alpha, int writes_depth, int has_alpha)
{
    RS_viewportSetupFlat(color, 0, has_alpha);

    float size = 1.0f;
    if (writes_depth)
        RS_gfxSetDepth(PASSES_ALWAYS, 1);
    int writes_alpha = viewport->RS_isWritingAlpha();
    int has_fixed_alpha = viewport->RS_hasFixedAlpha();
    int fixed_alpha = viewport->fixed_alpha;
    if (sets_alpha) {
        RS_setWritesAlpha(viewport, true);
        RS_setFixedAlpha(viewport, true, color->a);
    }
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writePosition(-size, size, -1000.0f);
    RS_writePosition(size, size, -1000.0f);
    RS_writePosition(size, -size, -1000.0f);
    RS_writePosition(-size, -size, -1000.0f);
    if (sets_alpha) {
        RS_setWritesAlpha(viewport, writes_alpha);
        RS_setFixedAlpha(viewport, has_fixed_alpha, fixed_alpha);
    }
}

// Draws a texture over a viewport, for example the last picture of the game behind something else. height: 1 for all of it, less leaves something free above
// and below.
void RS_viewportDrawPicture(Viewport *, TextureObject *texture, const Color *color, float height)
{
    RS_viewportSetupFlat(color, texture, false);

    float width = 1.0f;
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writePosition(-width, height, -1000.0f);
    RS_writeTexCoord(0, 0);
    RS_writePosition(width, height, -1000.0f);
    RS_writeTexCoord(1, 0);
    RS_writePosition(width, -height, -1000.0f);
    RS_writeTexCoord(1, 1);
    RS_writePosition(-width, -height, -1000.0f);
    RS_writeTexCoord(0, 1);
}

// Makes a viewport with the default settings.
Viewport::Viewport()
{
    RS_viewportReset(this);
}

// Gives a viewport its default settings: only colors are written, the whole range of depths is used, and the only projection is one for
// flat pictures, from -1 to 1 in both directions.
void RS_viewportReset(Viewport *viewport)
{
    float projection[4][4];

    RS_memClear(viewport, sizeof(Viewport));
    viewport->writes_color = true;
    viewport->area.width = viewport->area.height = 1.0f;
    viewport->pixel_format = PIXELS_RGB8_DEPTH_24;
    viewport->mode = RS_screenGet();
    viewport->border = 1;
    viewport->far_depth = 1.0f;
    viewport->z_format = DEPTH_FINER_FAR_3;
    RS_mtx44Ortho(projection, 1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 1000.01f);
    RS_viewportPushProjection(viewport, projection, 1, false);
}

// Copies a viewport.
void RS_viewportCopy(Viewport *result, const Viewport *viewport)
{
    RS_memCopy(result, viewport, sizeof(Viewport));
}

// Gives a viewport a place in pixels.
void RS_viewportSetRect(Viewport *viewport, int x, int y, int width, int height, int)
{
    viewport->in_pixels = true;
    viewport->x = x;
    viewport->y = y;
    viewport->width = width;
    viewport->height = height;
    if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport) {
        RS_viewportSetGXViewport(viewport, 0, 0);
        GXSetScissor(viewport->x, viewport->y, viewport->width, viewport->height);
    }
}

// Sets the range of depths that a viewport uses.
void RS_viewportSetDepthRange(Viewport *viewport, float near_depth, float far_depth)
{
    viewport->near_depth = near_depth;
    viewport->far_depth = far_depth;
    if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
        RS_viewportSetGXViewport(viewport, 0, 0);
}

// Sets what the graphics chip keeps for each pixel (GXSetPixelFmt).
void RS_viewportSetPixelFormat(Viewport *viewport, int pixel_format)
{
    viewport->pixel_format = pixel_format;
    if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
        GXSetPixelFmt(pixel_format, viewport->z_format);
}

// Draws nearer to the camera by this much from here on, or with 0 as before: moves the depth in the projection that the graphics chip has.
void RS_viewportSetDepthOffset(Viewport *, float offset)
{
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_XF;
    GXWGFifo[0].as_u32 = XF_PROJECTION_LAST;
    GXWGFifo[0].as_f32 = offset * gx_state->projection[4] + gx_state->projection[5];
}

// Lets only a part of a viewport be drawn to, given from 0 to 1.
void RS_viewportSetScissor(Viewport *viewport, int, float x, float y, float width, float height)
{
    viewport->scissor.y = y;
    viewport->scissor.x = x;
    viewport->scissor.width = width;
    viewport->scissor.height = height;
    RS_viewportUpdatePixels(viewport);

    float full_width = viewport->width;
    float full_height = viewport->height;
    unsigned short top = (unsigned short)RS_min(full_height * viewport->scissor.y, full_height - 1.0f);
    unsigned short pixels_y = (unsigned short)RS_min(full_height * viewport->scissor.height, full_height);
    unsigned short left = (unsigned short)RS_min(full_width * viewport->scissor.x, full_width - 1.0f);
    unsigned short pixels_x = (unsigned short)RS_min(full_width * viewport->scissor.width, full_width);

    top += viewport->y;
    left += viewport->x;
    GXSetScissor(left, top, pixels_x, pixels_y);
    viewport->use_scissor = 1;
}

// Draws in all of a viewport again.
void RS_viewportClearScissor(Viewport *viewport)
{
    GXSetScissor(viewport->x, viewport->y, viewport->width, viewport->height);
    viewport->use_scissor = false;
}

// Uses another projection until RS_viewportPopProjection.
void RS_viewportPushProjection(Viewport *viewport, const float projection[4][4], int type, int is_applied)
{
    RS_memCopy(viewport->projections[viewport->projection_count], projection, sizeof(viewport->projections[0]));
    viewport->projection_types[viewport->projection_count] = type;
    if (is_applied)
        fn_7F63C390(viewport->projections[viewport->projection_count], viewport->projection_types[viewport->projection_count]);
    viewport->projection_count++;
}

// Goes back to the projection before RS_viewportPushProjection.
void RS_viewportPopProjection(Viewport *viewport, int is_applied)
{
    viewport->projection_count--;
    if (is_applied) {
        int last = viewport->projection_count - 1;
        if (last >= 0)
            fn_7F63C390(viewport->projections[last], viewport->projection_types[last]);
    }
}

// Uses the projection for flat pictures, the first one of every viewport, until RS_viewportSetProjection.
void RS_viewportUseFlatProjection(Viewport *viewport)
{
    if (viewport->projection_count > 1)
        fn_7F63C390(viewport->projections[0], viewport->projection_types[0]);
}

// Gives the graphics chip the last projection of a viewport.
void RS_viewportSetProjection(Viewport *viewport)
{
    int last = viewport->projection_count - 1;
    fn_7F63C390(viewport->projections[last], viewport->projection_types[last]);
}

// Draws into a viewport until RS_viewportPop. strip: 0 for the whole screen, 1 for its upper and 2 for its lower half.
// Returns whether there is anything to draw there.
int RS_viewportPush(Viewport *viewport, unsigned char strip, ViewCamera *camera)
{
    int is_applied = false; // the viewport before is the same, so the graphics chip has its settings already
    ViewportUse *use;
    if (viewport_stack_count != 0) {
        use = &viewport_stack[viewport_stack_count - 1];
        is_applied = use->viewport == viewport && use->strip == strip && use->camera == camera;
    }

    use = &viewport_stack[viewport_stack_count++];
    use->viewport = viewport;
    use->camera = camera;
    use->strip = strip;
    return RS_viewportApply(viewport, strip, camera, is_applied);
}

// Draws into the viewport before RS_viewportPush again.
void RS_viewportPop(Viewport *)
{
    RS_popViewport();
}

// The screen can be rendered in two halves: strip 1 is the top, strip 2 the bottom.
// Returns 1 if the viewport lies entirely in the other half, so there is nothing to draw.
int RS_viewportOutsideStrip(Viewport *viewport, int strip)
{
    RS_viewportUpdatePixels(viewport);

    unsigned int top = viewport->y;
    unsigned int bottom = top + viewport->height - 1;
    unsigned int middle = viewport->mode->height / 2;

    if (strip == 1 && top >= middle)
        return 1;
    if (strip == 2 && bottom < middle)
        return 1;
    return 0;
}

// Sets whether what is drawn into a viewport changes its colors.
void RS_viewportSetWritesColor(Viewport *viewport, bool writes_color)
{
    if (viewport->writes_color != writes_color) {
        viewport->writes_color = writes_color;
        if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
            fn_7F63BED8(viewport->writes_color);
    }
}

// Sets whether what is drawn into a viewport changes its alpha.
void RS_viewportSetWritesAlpha(Viewport *viewport, bool writes_alpha)
{
    if (viewport->writes_alpha != writes_alpha) {
        viewport->writes_alpha = writes_alpha;
        if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
            fn_7F63BF04(viewport->writes_alpha);
    }
}

// Sets whether everything that is drawn into a viewport leaves the same alpha there, and which.
void RS_viewportSetFixedAlpha(Viewport *viewport, bool has_fixed_alpha, u8 alpha)
{
    if (viewport->has_fixed_alpha != has_fixed_alpha || viewport->fixed_alpha != alpha) {
        viewport->has_fixed_alpha = has_fixed_alpha;
        viewport->fixed_alpha = alpha;
        if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
            fn_7F63C098(viewport->has_fixed_alpha, viewport->fixed_alpha);
    }
}

// The width of a part of the picture through its height as they look on the TV. The picture and its borders fill the whole TV.
inline float RS_areaAspect(const ScreenMode *mode, unsigned int width, unsigned int height)
{
    return width * (mode->height + mode->border_bottom + mode->border_top) * mode->aspect / (height * mode->width);
}

// Returns the width of a viewport through its height as they look on the TV, where a pixel isn't a square.
float RS_viewportAspect(Viewport *viewport)
{
    RS_viewportUpdatePixels(viewport);

    return RS_areaAspect(viewport->mode, viewport->width, viewport->height);
}

// Uses other fog in a viewport until RS_viewportPopFog. color can be 0: black.
void RS_viewportPushFog(Viewport *viewport, int type, float start, float end, const Color *color)
{
    FogSettings *fog = &viewport->fogs[viewport->fog_count];
    fog->type = type;
    fog->start = start;
    fog->end = end;
    if (color) {
        fog->color = *color;
    } else {
        fog->color.r = fog->color.g = fog->color.b = fog->color.a = 0;
    }
    viewport->fog_count++;
    if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
        RS_viewportApplyFog(viewport);
}

// Goes back to the fog before RS_viewportPushFog.
void RS_viewportPopFog(Viewport *viewport)
{
    viewport->fog_count--;
    if (viewport_stack_count != 0 && viewport_stack[viewport_stack_count - 1].viewport == viewport)
        RS_viewportApplyFog(viewport);
}

// Gives the last fog of a viewport to the graphics chip. Without any, or without a camera, there is none.
void RS_viewportApplyFog(Viewport *viewport)
{
    ViewCamera *camera = viewport->camera;
    if (camera && viewport->fog_count != 0) {
        FogSettings *fog = &viewport->fogs[viewport->fog_count - 1];
        fn_7F63BB3C(fog->type, fog->start, fog->end, camera->near_distance, camera->far_distance, fog->color);
    } else {
        fn_7F63BB3C(0, 0.0f, 1.0f, 0.0f, 1.0f, render_state->black);
    }
}

// Gives a viewport's place to the graphics chip, with another size if width or height is not 0.
void RS_viewportSetGXViewport(Viewport *viewport, unsigned int width, unsigned int height)
{
    fn_7F63C794(viewport->x, viewport->y, width != 0 ? width : viewport->width, height != 0 ? height : viewport->height,
        viewport->near_depth, viewport->far_depth);
}

// Works out which pixels of the screen a viewport covers.
void RS_viewportUpdatePixels(Viewport *viewport)
{
    unsigned int screen_width = viewport->mode->width;
    unsigned int screen_height = viewport->mode->height;
    float width = screen_width;
    float height = screen_height;

    if (!viewport->in_pixels) {
        viewport->y = (unsigned short)RS_min(height * viewport->area.y, height - 1.0f);
        viewport->height = (unsigned short)RS_min(height * viewport->area.height, height);
        viewport->x = (unsigned short)RS_min(width * viewport->area.x, width - 1.0f);
        viewport->width = (unsigned short)RS_min(width * viewport->area.width, width);
    }
}

// Notes what writes into the alpha of a viewport's picture.
void RS_viewportSetAlphaUser(Viewport *viewport, const char *alpha_user)
{
    viewport->alpha_user = alpha_user;
}

// The alpha of a viewport's picture is free again.
void RS_viewportClearAlphaUser(Viewport *viewport)
{
    viewport->alpha_user = 0;
}

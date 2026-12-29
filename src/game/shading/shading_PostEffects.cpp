#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "weapons/laser.h"

extern "C" {

// Makes the PictureMemory: a viewport for small pictures and the table for the depth of field
// (RS_postFxFillDepthOfFieldTexture), a texture of 256 x 256 greys.
void RS_postFxInit()
{
    PictureMemory *memory = (PictureMemory *)RS_memAlloc(sizeof(PictureMemory), 256);

    memory->small_viewport = new Viewport;
    RS_viewportSetRect(memory->small_viewport, 512, 0, 128, 128, 0);
    RS_viewportSetPixelFormat(memory->small_viewport, PIXELS_RGB8_DEPTH_24);
    memory->blur_table_height = 256;
    memory->blur_table_width = 256;
    memory->blur_table_size = GXGetTexBufferSize(256, 256, GX_TF_I8, 0, 0);
    memory->blur_table_pixels = (unsigned char *)RS_memAlloc(memory->blur_table_size, 6);
    fn_7F63999C(&memory->blur_table, memory->blur_table_pixels, memory->blur_table_width, memory->blur_table_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F639C30(&memory->blur_table, FILTER_NEAREST, FILTER_NEAREST, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
    RS_memClear(memory->blur_indirect_matrix, sizeof(memory->blur_indirect_matrix));
    memory->blur_indirect_matrix[1][1] = 0.5f;
    memory->blur_indirect_matrix[0][0] = 0.5f;
    post_fx = memory;
}

// Makes the textures of the PictureMemory that need the size of the views. They share the memory of RS_postFxAllocCopyBuffer: first the last picture of
// each view for motion blur, if there is room for it, then two pictures of half the size. Several textures
// share each of those two places.
void RS_postFxCreateViewTextures()
{
    PictureMemory *memory = post_fx;

    if (memory->pixels_copy) {
        unsigned short width = RS_viewGet(0)->viewport->RS_getWidth();
        unsigned short height = RS_viewGet(0)->viewport->RS_getHeight();
        unsigned short half_width = width >> 1;
        unsigned short half_height = height >> 1;
        unsigned short view_count = RS_viewGetCount();
        int size = GXGetTexBufferSize(width, height, GX_TF_RGB565, 0, 0);
        int half_size = GXGetTexBufferSize(half_width, half_height, GX_TF_RGB565, 0, 0);
        unsigned char *pixels;
        unsigned int i;

        GXGetTexBufferSize(half_width, half_height, GX_TF_IA8, 0, 0);
        if (!memory->has_three_bytes)
            size = 0;
        pixels = (unsigned char *)memory->pixels_copy;
        for (i = 0; i < view_count; i++) {
            memory->view_pixels[i] = pixels;
            pixels += size;
        }
        memory->pixels = pixels;
        pixels += half_size;
        memory->half_pixels = pixels;
        for (i = 0; i < view_count; i++)
            fn_7F63999C(&memory->motion_blur_textures[i], memory->view_pixels[i], width, height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&memory->picture_texture, memory->pixels, half_width, half_height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&memory->half_texture, memory->half_pixels, half_width, half_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&memory->unk_80, memory->half_pixels, 128, 128, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&memory->depth_texture, memory->half_pixels, half_width, half_height, GX_TF_IA8, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F639C30(&memory->depth_texture, FILTER_NEAREST, FILTER_NEAREST, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
        fn_7F63999C(&memory->alpha_texture, memory->pixels, width, height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
        for (i = 0; i < 2; i++)
            memory->motion_blur_frames[i] = 0;
    }
}

// Whether these settings change the picture at all.
static inline int RS_hasOverexposure(const ViewCamera *camera)
{
    return camera->effects.overexposure.r + camera->effects.overexposure.g + camera->effects.overexposure.b > 0;
}

static inline int RS_hasMotionBlur(const ViewCamera *camera)
{
    int scale = camera->effects.motion_blur_scale;
    int bias = camera->effects.motion_blur_bias;
    int sum = bias + scale;

    return camera->extra_motion_blur_bias + (camera->extra_motion_blur_scale + sum) > 0;
}

static inline int RS_hasColorCorrection(const ViewCamera *camera)
{
    return camera->effects.color_correction[0] || camera->effects.color_correction[1] || camera->effects.color_correction[2];
}

// Changes the finished picture of a view as its camera says: overexposure, motion blur, depth of field and color correction.
void RS_postFxDraw(int view)
{
    PictureMemory *memory = post_fx;

    RS_viewGet(view);

    ViewCamera *camera = RS_viewGet(view)->camera;

    if (RS_hasOverexposure(camera))
        RS_postFxDrawOverexposure(&camera->effects.overexposure);
    if (memory->has_three_bytes && RS_hasMotionBlur(camera))
        RS_postFxDrawMotionBlur(view, &memory->motion_blur_textures[view], camera->extra_motion_blur_scale + camera->effects.motion_blur_scale,
                                camera->extra_motion_blur_bias + camera->effects.motion_blur_bias);
    if (camera->effects.depth_of_field_width > 0.0f)
        RS_postFxDrawDepthOfField(camera->effects.depth_of_field_distance, camera->effects.depth_of_field_width,
                                  camera->effects.depth_of_field_blurriness);
    if (RS_hasColorCorrection(camera))
        RS_postFxDrawColorCorrection(camera->effects.color_correction);
}

// Makes what is very bright in the picture glow (the registry calls it overexposure): from the picture's brightness the threshold's alpha is taken away, and eight
// times what is left of it is added to the picture, in the threshold's color.
void RS_postFxDrawOverexposure(const Color *threshold)
{
    if (threshold->r + threshold->g + threshold->b) {
        TextureObject *picture = &post_fx->half_texture;

        RS_viewportCopyToTexture(current_view->viewport, picture, 0, GX_TF_I8, 0);
        RS_postFxSetupDraw();
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_OLD);
        fn_7F63A210(picture, 0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        GXSetNumTevStages(2);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63B978(1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_A0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_4, GX_TEVPREV);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_2, GX_TEVPREV);
        setTevRegister(GX_TEVREG0, *threshold);
        RS_postFxDrawSquare();
    }
}

// Draws the last picture of a view over the new one, a little larger, for motion blur. How strong it is comes from the motion mask (its alpha times scale, plus
// bias). Then the finished picture is kept for the next frame.
void RS_postFxDrawMotionBlur(int view, TextureObject *last_picture, unsigned int scale, unsigned int bias)
{
    if (scale || bias) {
        PictureMemory *memory;

        if (scale > 255)
            scale = 255;
        if (bias > 255)
            bias = 255;
        memory = post_fx;
        // Only if it really is the last one.
        if (memory->motion_blur_frames[view] == shading_state->frame_count - 1) {
            Matrix34 matrix;

            RS_postFxSetupDraw();
            fn_7F63A210(last_picture, 0);
            fn_7F63A210(&memory->motion_mask, 1);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
            GXSetNumTexGens(2);
            GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
            GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);

            float zoom = 1.05f;

            RS_mtxFromScale(matrix, zoom);
            fn_8003ED90(matrix, (1.0f - zoom) * 0.5f, (1.0f - zoom) * 0.5f, 0.0f);
            GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
            GXSetNumTevStages(2);
            fn_7F63B978(0, 1, 1, CHANNEL_NONE);
            fn_7F63B978(1, 0, 0, CHANNEL_NONE);
            setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_A1, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
            setTevRegisterAlpha(GX_TEVREG0, scale);
            setTevRegisterAlpha(GX_TEVREG1, bias);
            RS_postFxDrawSquare();
        }
        RS_viewportCopyToTexture(RS_viewGet(view)->viewport, last_picture, 0, COPY_FORMAT_OF_TEXTURE, 0);
        memory->motion_blur_frames[view] = shading_state->frame_count;
    }
}

// Draws the color over the whole picture of a view, see ScreenTint.
void RS_screenTintDraw(int view)
{
    ScreenTint *tint = &post_fx->tints[view];

    if (tint->opacity != 0.0f && tint->color.a) {
        RS_postFxSetupDraw();
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, tint->fades_away ? GX_BL_ONE : GX_BL_INVSRCALPHA, LOGIC_OLD);
        GXSetNumTevStages(1);
        GXSetNumChans(1);
        GXSetNumTexGens(0);
        fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
        fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);

        Color color = tint->color;

        color.a = (unsigned char)(color.a * tint->opacity);
        setTevRegister(GX_TEVREG0, color);
        RS_postFxDrawSquare();
    }
}

// Draws the picture out of focus, except for what is near a certain distance.
// Its copy is drawn over it, a little moved by an indirect stage. The z of the picture is looked up in PictureMemory::blur_table, which says how much.
void RS_postFxDrawDepthOfField(float distance, float range, unsigned char opacity)
{
    if (range > 0.0f && opacity > 10) {
        PictureMemory *memory = post_fx;

        if (RS_postFxFillDepthOfFieldTexture(memory, current_view->camera, distance - range, distance + range)) {
            Viewport *viewport = current_view->viewport;

            RS_viewportCopyToTexture(viewport, &memory->picture_texture, 0, COPY_FORMAT_OF_TEXTURE, 0);

            TextureObject *depth;
            if (viewport->pixel_format == PIXELS_RGB565_DEPTH_16) {
                RS_depthPictureRequest(&memory->depth_texture);
                depth = &memory->depth_texture;
            } else {
                RS_viewportCopyToTexture(viewport, &memory->depth_texture, 0, TEXTURE_DEPTH_16, 0);
                depth = &memory->depth_texture;
            }

            RS_postFxSetupDraw();
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
            GXSetNumTexGens(3);
            GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
            GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
            GXSetTexCoordGen2(2, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
            fn_7F63A210(&memory->blur_table, 0);
            fn_7F63A210(&memory->picture_texture, 2);
            GXSetNumTevStages(2);
            fn_7F63B978(0, 0, 0, CHANNEL_NONE);
            fn_7F63B978(1, 2, 2, CHANNEL_NONE);
            setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
            setTevRegisterAlpha(GX_TEVREG0, opacity);
            setTevAlpha(0, GX_CA_A0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
            fn_7F63A210(depth, 1);
            fn_7F63B268(1);
            fn_7F63B17C(0, 1, 1);
            fn_7F63AE54(0, 0, 0, GX_ITB_NONE, INDIRECT_MATRIX_0, GX_ITW_0, GX_ITW_0, 0, 0, 0);
            fn_7F63B28C(1);
            fn_7F63AEC0(INDIRECT_MATRIX_0, memory->blur_indirect_matrix, 1);
            RS_postFxDrawSquare();
            fn_7F63B268(0);
            fn_7F63B28C(0);
        }
    }
}

// Makes the whole picture darker or brighter: a part of the color below 0 is taken away from what is on the screen, one above 0 is added to it.
void RS_postFxDrawColorCorrection(const short change[3])
{
    if (change[0] || change[1] || change[2]) {
        Color color;

        RS_postFxSetupDraw();
        GXSetNumChans(1);
        GXSetNumTexGens(0);
        fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
        GXSetNumTevStages(1);
        fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        if (change[0] < 0 || change[1] < 0 || change[2] < 0) {
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
            color.r = change[0] < 0 ? -change[0] : 0;
            color.g = change[1] < 0 ? -change[1] : 0;
            color.b = change[2] < 0 ? -change[2] : 0;
            color.a = 0;
            setTevRegister(GX_TEVREG0, color);
            RS_postFxDrawSquare();
        }
        if (change[0] > 0 || change[1] > 0 || change[2] > 0) {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
            color.r = change[0] > 0 ? change[0] : 0;
            color.g = change[1] > 0 ? change[1] : 0;
            color.b = change[2] > 0 ? change[2] : 0;
            color.a = 0;
            setTevRegister(GX_TEVREG0, color);
            RS_postFxDrawSquare();
        }
    }
}

// Sends a square over the whole picture, with a texture.
void RS_postFxDrawSquare()
{
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeScreenCorner(-1, 1, 0, 0);
    RS_writeScreenCorner(1, 1, 1, 0);
    RS_writeScreenCorner(1, -1, 1, 1);
    RS_writeScreenCorner(-1, -1, 0, 1);
}

// Fills PictureMemory::blur_table, the table that says for each depth in the picture how much is seen of the blurred picture: nothing between the two
// distances, and the more the further it is outside of them. Returns 0 if the second distance is not behind the first one.
// The depth has 16 bits: the low byte is the column and the high byte the row, in blocks of 8 x 4 pixels.
int RS_postFxFillDepthOfFieldTexture(PictureMemory *memory, ViewCamera *camera, float near_distance, float far_distance)
{
    float near_depth = RS_cameraGetDepth(camera, near_distance);
    float far_depth = RS_cameraGetDepth(camera, far_distance);

    if (!(near_depth < far_depth))
        return 0;
    if (near_depth == memory->blur_near && far_depth == memory->blur_far)
        return 1;

    float middle = (near_depth + far_depth) * 0.5f;
    float half = (far_depth - near_depth) * 0.5f;
    float step = 1.0f / ((float)(memory->blur_table_width * memory->blur_table_height) - 1.0f);
    float strength = RS_clamp(half * 1000.0f - 1.5f, 1.5f, 1000.0f);
    int i = 0;

    memory->blur_near = near_depth;
    memory->blur_far = far_depth;
    for (int y = 0; y < memory->blur_table_height; y += 4) {
        for (int x = 0; x < memory->blur_table_width; x += 8) {
            for (int row = y; row < y + 4; row++) {
                for (int column = x; column < x + 8; column++) {
                    float distance = (float)(column + row * memory->blur_table_width) * step - middle;
                    float opacity;

                    distance = RS_abs(distance);
                    if (distance < half) {
                        opacity = 1.0f - distance / half;
                        opacity = RS_clamp(opacity * strength, 0.0f, 1.0f);
                    } else {
                        opacity = 0.0f;
                    }
                    memory->blur_table_pixels[i++] = (unsigned char)(opacity * 255.0f);
                }
            }
        }
    }
    DCFlushRangeNoSync(memory->blur_table_pixels, memory->blur_table_size);
    return 1;
}

// Starts with no colors over the picture.
void RS_postFxReset()
{
    PictureMemory *memory = post_fx;
    ScreenTint *tint = memory->tints;

    memory->unk_198 = 0;
    for (unsigned int i = 0; i < RS_viewGetCount(); i++, tint++) {
        tint->fades_away = 0;
        tint->opacity = 0.0f;
        tint->color.r = 0;
        tint->color.g = 0;
        tint->color.b = 0;
        tint->color.a = 0;
        tint->speed = 0.0f;
    }
    RS_textureInitFromFile(&memory->motion_mask, 0, RS_packagesFindFile("motionMask", 0), 0, 0, 0.0f);
}

// Takes memory for a copy of the picture. has_three_bytes: three bytes for each pixel instead of one; motion blur needs them.
void RS_postFxAllocCopyBuffer(int width, int height, int has_three_bytes)
{
    PictureMemory *memory = post_fx;
    int count = width * height;

    memory->pixel_count = count;

    int size = has_three_bytes ? count * 3 : count;

    memory->pixels_copy_size = size;
    memory->pixels_copy = RS_memAlloc(size, 14);
    memory->has_three_bytes = has_three_bytes;
}

// How many pixels the copy of the picture has.
int RS_postFxGetCopyBufferSize()
{
    if (!post_fx)
        return 0;
    return post_fx->pixel_count;
}

// Frees the copy of the picture.
void RS_postFxFreeCopyBuffer()
{
    PictureMemory *memory = post_fx;

    RS_memFree(memory->pixels_copy);
    memory->pixels_copy = 0;
    memory->pixel_count = 0;
    memory->pixels_copy_size = 0;
}

// The last picture of the first view, which motion blur draws over the new one.
TextureObject *RS_postFxGetMotionBlurTexture()
{
    return &post_fx->motion_blur_textures[0];
}

// Lets the colors over the picture fade away.
void RS_screenTintsUpdate(float seconds)
{
    ScreenTint *tint = post_fx->tints;

    for (unsigned int i = 0; i < RS_viewGetCount(); i++, tint++) {
        if (tint->opacity != 0.0f) {
            tint->opacity -= tint->speed * seconds;
            if (tint->opacity < 0.0f)
                tint->opacity = 0.0f;
        }
    }
}

}

// Whether there is a color over the picture of any view.
int RS_screenTintsAreVisible()
{
    ScreenTint *tint = post_fx->tints;

    for (unsigned int i = 0; i < RS_viewGetCount(); tint++, i++) {
        if (tint->opacity != 0.0f && tint->color.a)
            return 1;
    }
    return 0;
}

// Puts a color over the picture of a view that fades away, if there is none already.
void RS_screenTintFlash(int view, const Color *color, float seconds)
{
    ScreenTint *tint = &post_fx->tints[view];

    if (tint->opacity <= 0.0f) {
        tint->color = *color;
        tint->opacity = 1.0f;
        tint->speed = 1.0f / seconds;
        tint->fades_away = 1;
    }
}

// Puts a color over the picture of a view that stays, if there is none that fades away. One without alpha takes it away.
void RS_screenTintSet(int view, const Color *color)
{
    ScreenTint *tint = &post_fx->tints[view];

    if (tint->speed == 0.0f) {
        tint->color = *color;
        tint->opacity = color->a ? 1.0f : 0.0f;
        tint->speed = 0.0f;
        tint->fades_away = 0;
    }
}

// Sets the graphics chip up for drawing over the whole picture.
void RS_postFxSetupDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumChans(0);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXClearVtxDesc();
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
}

#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "objects/object_table.h"
#include "shading/feedback_texture.h"
#include "shading/tev.h"

// Chooses how a feedback texture moves.
void FeedbackTexture::RS_setKind(int new_kind)
{
    kind = new_kind & FEEDBACK_TEXTURE_KINDS - 1;
    switch (kind) {
    case 0:
        turn[0] = turn[1] = drift[0] = drift[1] = 1.0f;
        flicker_speed = 2.0f;
        flicker = 20.0f;
        feedback_turn_speed = 0.5f;
        feedback_turn = 0.75f;
        feedback_zoom_speed_x = 0.06f;
        feedback_zoom_speed_y = 0.063f;
        feedback_zoom_x = feedback_zoom_y = 0.01f;
        feedback_offset_x = feedback_offset_y = 0.0f;
        feedback_brightness = 235;
        feedback_alpha = 3;
        break;
    case 1:
        turn[0] = turn[1] = 0.0f;
        drift[0] = drift[1] = 0.05f;
        flicker_speed = 1.1f;
        flicker = 40.0f;
        is_feedback_even = 1;
        feedback_turn_speed = 0.0f;
        feedback_turn = 0.22f;
        feedback_zoom_speed_x = feedback_zoom_speed_y = 0.0f;
        feedback_zoom_x = feedback_zoom_y = -0.002f;
        feedback_offset_x = 0.0f;
        feedback_offset_y = -0.002f;
        feedback_brightness = 130;
        feedback_alpha = 5;
        break;
    case 2:
        is_turning_evenly = 1;
        turn[0] = 6.38f;
        turn[1] = 4.73f;
        drift[0] = 0.021f;
        drift[1] = 0.02f;
        flicker_speed = 0.48f;
        flicker = 99.9f;
        is_feedback_even = 1;
        feedback_turn_speed = 0.0f;
        feedback_turn = 0.26f;
        feedback_zoom_speed_x = 0.0f;
        feedback_zoom_speed_y = 0.0f;
        feedback_zoom_x = -0.025f;
        feedback_zoom_y = -0.026f;
        feedback_offset_x = feedback_offset_y = 0.0f;
        feedback_brightness = 235;
        feedback_alpha = 1;
        break;
    case 3:
        is_turning_evenly = 1;
        turn[0] = 6.26f;
        turn[1] = 4.37f;
        drift[0] = 0.07f;
        drift[1] = 0.07f;
        flicker_speed = 0.74f;
        flicker = 86.0f;
        is_feedback_even = 1;
        feedback_turn_speed = 0.0f;
        feedback_turn = 0.3f;
        feedback_zoom_speed_x = 0.0f;
        feedback_zoom_speed_y = 0.0f;
        feedback_zoom_x = -0.023f;
        feedback_zoom_y = -0.024f;
        feedback_offset_x = feedback_offset_y = 0.0f;
        feedback_brightness = 186;
        feedback_alpha = 21;
        break;
    }
}

// Draws the next picture of a feedback texture.
void FeedbackTexture::RS_update()
{
    Viewport *viewport = feedback_texture_viewport;
    float time = shading_state->time;
    Matrix34 matrix;

    RS_viewportSetRect(viewport, width <= 128 ? 512 : 0, 0, width, height, 0);
    RS_viewportPush(viewport, 0, 0);

    // The two places where the pictures are read. The matrices also turn the coordinates of the square, -1 to 1, into 0 to 1.
    if (!is_turning_evenly) {
        float angle = turn[0] * sinf(time * 0.5f);
        angle *= sinf(time * 0.3f);
        RS_mtxFromRotZ(matrix, angle * 3.6f);
    } else {
        RS_mtxFromRotZ(matrix, turn[0] * time);
    }
    RS_mtxScaleAxes(matrix, 0.5f, 0.5f, 0.0f);
    float x = drift[0] * sinf(time * 0.142f);
    x = x * cosf(time * 0.121f) + 0.5f;
    float y = drift[0] * cosf(time * 0.131f);
    y = y * sinf(time * 0.112f) + 0.5f;
    fn_8003ED90(matrix, x, y, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);

    if (!is_turning_evenly) {
        float angle = turn[1] * cosf(time * 0.9f);
        angle *= sinf(time * 1.1f);
        RS_mtxFromRotZ(matrix, angle * 3.6f);
    } else {
        RS_mtxFromRotZ(matrix, turn[1] * time);
    }
    RS_mtxScaleAxes(matrix, 0.5f, 0.5f, 0.0f);
    float second_x = drift[1] * sinf(time * 0.354f);
    second_x = second_x * cosf(time * 0.242f) + 0.5f;
    float second_y = drift[1] * cosf(time * 0.382f);
    second_y = second_y * sinf(time * 0.211f) + 0.5f;
    fn_8003ED90(matrix, second_x, second_y, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);

    RS_feedbackTextureSetupDraw();
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    fn_7F63A210(&sources[0], 0);
    if (has_second_source)
        fn_7F63A210(&sources[1], 1);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    GXSetNumTevStages(second_strength && has_second_source ? 5 : 2);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 0, CHANNEL_NONE);
    fn_7F63B978(2, 0, 1, CHANNEL_NONE);
    fn_7F63B978(3, 1, 1, CHANNEL_NONE);
    fn_7F63B978(4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);

    // The first picture is read at both places, and the two are multiplied by each other. The same with the second picture. Then second_strength mixes them.
    int input = is_grey ? GX_CC_TEXA : GX_CC_TEXC;
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_CPREV, input, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(3, GX_CC_ZERO, GX_CC_C1, input, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(4, GX_CC_CPREV, GX_CC_C1, GX_CC_A1, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevRegisterAlpha(GX_TEVREG0, (u8)(sinf(time * flicker_speed) * flicker + 205.0f));
    setTevRegisterAlpha(GX_TEVREG1, second_strength);
    RS_feedbackTextureDrawSquare();

    // The texture as it was is added, a little larger and turned, but only as far as its green is above feedback_alpha.
    if (is_feedback_even) {
        RS_mtxFromRotZ(matrix, feedback_turn);
        RS_mtxScaleAxes(matrix, feedback_zoom_x + 0.5f, feedback_zoom_y + 0.5f, 0.0f);
    } else {
        RS_mtxFromRotZ(matrix, sinf(time * feedback_turn_speed) * feedback_turn);
        RS_mtxScaleAxes(matrix, cosf(time * feedback_zoom_speed_x) * feedback_zoom_x + 0.5f,
            sinf(time * feedback_zoom_speed_y) * feedback_zoom_y + 0.5f, 0.0f);
    }
    fn_8003ED90(matrix, feedback_offset_x, feedback_offset_y, 0.0f);
    fn_8003ED90(matrix, 0.5f, 0.5f, 0.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_OLD);
    fn_7F63A210(&texture, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    GXSetNumTevStages(2);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlphaSwap(0, GX_CA_A0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_2, GX_TEVPREV);
    Color color;
    color.r = color.g = color.b = feedback_brightness;
    color.a = feedback_alpha;
    setTevRegister(GX_TEVREG0, color);
    RS_feedbackTextureDrawSquare();

    RS_viewportCopyToTexture(viewport, &texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(viewport);
}

// Draws a square that fills the picture, with all of a texture on it.
void RS_feedbackTextureDrawSquare()
{
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeScreenCorner(-1, 1, -1, -1);
    RS_writeScreenCorner(1, 1, 1, -1);
    RS_writeScreenCorner(1, -1, 1, 1);
    RS_writeScreenCorner(-1, -1, -1, 1);
}

// Makes the viewport for drawing into textures.
void RS_feedbackTexturesInit()
{
    feedback_texture_viewport = new Viewport;
    RS_viewportSetPixelFormat(feedback_texture_viewport, PIXELS_RGB8_DEPTH_24);
}

// Makes a feedback texture with nothing in it.
FeedbackTexture::FeedbackTexture(unsigned short width, unsigned short height, int format)
{
    RS_memClear(this, sizeof(FeedbackTexture));
    pixels = RS_memAlloc(GXGetTexBufferSize(width, height, format, 0, 0), 270);
    fn_7F63999C(&texture, pixels, width, height, format, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F639C30(&texture, FILTER_LINEAR, FILTER_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
    this->width = width;
    this->height = height;
    is_grey = (unsigned int)format <= GX_TF_I8;
    RS_setKind(0);
}

// Removes a feedback texture.
FeedbackTexture::~FeedbackTexture()
{
    RS_textureCacheRemoveTexture(&texture);
    RS_memFreeLater(pixels, 5);
}

// Sets one of the two pictures that a feedback texture is made of.
void FeedbackTexture::RS_setSource(int index, const char *name)
{
    TextureObject *source = &sources[index];

    RS_textureCacheRemoveTexture(source);
    RS_textureInitFromFile(source, 0, RS_textureFind(name, 0), 0, 1, 0.0f);
    if (index == 1)
        has_second_source = 1;
}

// Sets up the graphics chip for drawing into a feedback texture.
void RS_feedbackTextureSetupDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumChans(0);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
}

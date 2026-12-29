#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "system/memory_heap.h"

extern "C" {

// Makes the two textures of the glow, half and a quarter as large as the view, both in the same memory: the larger one is only needed until the smaller
// one is made. The sizes of that are even.
void RS_bloomSetMemory(void *pixels)
{
    GlowPass *glow = current_bloom;

    if (!glow)
        return;
    if (glow->pixels) {
        RS_textureCacheRemoveTexture(&glow->textures[0]);
        RS_textureCacheRemoveTexture(&glow->textures[1]);
        delete glow->viewport;
    }
    if (pixels) {
        glow->width = RS_viewGet(0)->viewport->RS_getWidth();
        glow->height = RS_viewGet(0)->viewport->RS_getHeight();
        glow->half_width = glow->width / 2;
        glow->half_height = glow->height / 2;
        glow->quarter_width = glow->half_width / 2 & ~1;
        glow->quarter_height = glow->half_height / 2 & ~1;
        fn_7F63999C(&glow->textures[0], pixels, glow->half_width, glow->half_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&glow->textures[1], pixels, glow->quarter_width, glow->quarter_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);

        Viewport *viewport = new Viewport;

        glow->viewport = viewport;
        RS_viewportSetRect(viewport, 0, 0, glow->quarter_width, glow->quarter_height, 0);
        RS_viewportSetPixelFormat(viewport, PIXELS_RGBA6_DEPTH_24);
        RS_viewportSetWritesColor(viewport, false);
        RS_viewportSetWritesAlpha(viewport, true);
        viewport->is_for_texture = 1;
    }
    glow->pixels = pixels;
}

// Adds the stages that write how much a material glows into the alpha of the picture: a sixteenth of the alpha that the material has so far, plus
// GlowPass::target_mode times 16, and all of it twice. So the lowest five bits are the glow, and target_mode stands above them.
//
// ignores_alpha: the glow is the same everywhere, 28 of those 31. kind: GLOW_... With GLOW_TARGET_COMPUTER alone no stage is added, and the last one there is writes
// target_mode without the material's alpha.
void RS_bloomAddStages(StageCounters *counters, int kind, int ignores_alpha)
{
    GlowPass *glow = current_bloom;
    int stage;

    if (kind == GLOW_TARGET_COMPUTER) {
        stage = counters->tev_stage - 1;
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K3_B);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 1, GX_TEVPREV);
    } else {
        stage = counters->tev_stage;

        int next = stage + 1;

        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        fn_7F63B978(next, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        // RS_previousAlpha is made for an alpha. For a color its number for the first stage would not be zero but GX_CC_A2. There is always a stage before
        // though, and the numbers for "what the stage before gave" are the same.
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(next, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(next), 0, 0, 1, 0, GX_TEVPREV);
        if (!ignores_alpha) {
            RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_8);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 3, GX_TEVPREV);
        } else {
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
        }
        RS_setConstantAlpha(next, ALPHA_CONSTANT_K3_B);
        setTevAlpha(next, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, ignores_alpha ? GX_CA_ZERO : GX_CA_APREV, 0, 0, 1, 1, GX_TEVPREV);
        RS_stageCountersAdd(counters, 2, 0, 0, 0);
    }
    if (!ignores_alpha)
        RS_constantColorSetBlue(3, (unsigned char)(glow->target_mode << 4));
    else
        RS_constantColorSetBlue(3, (unsigned char)(glow->target_mode << 4 | 14));
}

// Ends what RS_bloomBegin started: copies the alpha of the picture, which says what glows, into a texture and blurs it. is_left_out: it is not copied, and
// this picture gets no glow.
//
// With a targeting computer the alpha also has GlowPass::target_mode in it (RS_bloomAddStages). Only the five bits of the glow are kept then, and they are
// drawn brighter to make up for it.
void RS_bloomEnd(Viewport *viewport, int is_left_out)
{
    GlowPass *glow = current_bloom;

    if (!glow->is_running)
        return;
    RS_renderStateSetAlphaOutput(0);
    if (!is_left_out && (glow->settings->illum_source || glow->settings->phong_source)) {
        if (glow->has_target_computer) {
            RS_viewportUseFlatProjection(viewport);
            RS_viewportCombineAlpha(viewport, LOGIC_BOTH, 31); // the lowest five bits of the alpha
            RS_viewportSetProjection(viewport);
        }
        RS_viewportCopyToTexture(viewport, &glow->textures[0], COPY_CLEARS_ALPHA, GX_CTF_A8, 0);

        Viewport *small_viewport = glow->viewport;

        RS_viewportPush(small_viewport, 0, 0);
        if (glow->has_target_computer)
            RS_viewportDrawTextureBrighter(viewport, &glow->textures[0]);
        else
            RS_viewportDrawTexture(viewport, &glow->textures[0], 255, 0);
        RS_viewportCopyToTexture(small_viewport, &glow->textures[1], COPY_CLEARS_ALPHA, GX_CTF_A8, 0);
        RS_viewportBlurTexture(small_viewport, &glow->textures[1], glow->settings->gauss_tap_scale, glow->settings->gauss_amplify);
        RS_viewportCopyToTexture(small_viewport, &glow->textures[1], COPY_CLEARS_ALPHA, GX_CTF_A8, 0);
        RS_viewportPop(small_viewport);
        glow->has_picture = 1;
    }
    RS_viewportClearAlphaUser(viewport);
}

// Adds the blurred picture of what glows to the picture, in the color of the settings.
void RS_bloomDraw(Viewport *viewport)
{
    GlowPass *glow = current_bloom;

    glow->is_running = 0;
    if (glow->has_picture) {
        if (glow->settings->illum_source || glow->settings->phong_source) {
            RS_viewportUseFlatProjection(viewport);
            RS_bloomSetupDraw();
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_OLD);
            fn_7F63A210(&glow->textures[1], 0);
            GXSetNumTexGens(1);
            GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
            GXSetNumTevStages(1);
            fn_7F63B978(0, 0, 0, CHANNEL_NONE);
            setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevRegister(GX_TEVREG0, glow->settings->color);
            RS_bloomDrawSquare();
            RS_viewportSetProjection(viewport);
        }
        glow->has_picture = 0;
    }
}

// Sends a square over the whole picture, with a texture.
void RS_bloomDrawSquare()
{
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeScreenCorner(-1, 1, 0, 0);
    RS_writeScreenCorner(1, 1, 1, 0);
    RS_writeScreenCorner(1, -1, 1, 1);
    RS_writeScreenCorner(-1, -1, 0, 1);
}

// Starts the glow for a level. If the level has no settings for it, they are filled with the usual ones.
void RS_bloomStartup(BloomSettings *settings, unsigned char *pixels)
{
    GlowPass *glow = (GlowPass *)RS_memAlloc(sizeof(GlowPass), MEMORY_FLAG_CLEAR);

    if (!settings->is_filled_in) {
        settings->illum_source = settings->phong_source = 1;
        settings->gauss_tap_scale = 1.009f;
        settings->gauss_amplify = 40;
        settings->color.r = 255;
        settings->color.g = 255;
        settings->color.b = 225;
        settings->color.a = 40;
        settings->is_filled_in = 1;
    }
    glow->settings = settings;
    current_bloom = glow;
    RS_bloomSetMemory(pixels);
}

// Ends the glow.
void RS_bloomShutdown()
{
    GlowPass *glow = current_bloom;

    RS_textureCacheRemoveTexture(&glow->textures[0]);
    RS_textureCacheRemoveTexture(&glow->textures[1]);
    delete glow->viewport;
    RS_memFree(glow);
    current_bloom = 0;
}

// Sets GlowPass::has_target_computer, if there is a glow.
void RS_bloomSetTargetComputer(int is_on)
{
    if (current_bloom)
        current_bloom->has_target_computer = is_on;
}

// Returns whether GlowPass::has_target_computer is set.
int RS_bloomHasTargetComputer()
{
    if (!current_bloom)
        return 0;
    return current_bloom->has_target_computer != 0;
}

static inline int RS_addSource(int sources, int is_on, int source)
{
    if (is_on)
        sources |= source;
    return sources;
}

// From here on what is drawn writes how much it glows into the alpha of the picture, if that has one and the level wants it.
//
// all_glows: not by the settings, but by GlowPass::has_target_computer. goes_on: after something else was drawn without it.
void RS_bloomBegin(Viewport *viewport, int all_glows, int goes_on)
{
    GlowPass *glow = current_bloom;

    if (all_glows)
        glow->is_running = glow->has_target_computer && viewport->pixel_format == PIXELS_RGBA6_DEPTH_24;
    else
        glow->is_running = ((unsigned char)glow->settings->illum_source || (unsigned char)glow->settings->phong_source || glow->has_target_computer)
            && viewport->pixel_format == PIXELS_RGBA6_DEPTH_24;
    if (glow->is_running) {
        if (!goes_on || !viewport->alpha_user)
            RS_viewportSetAlphaUser(viewport, "blooming");
        if (!all_glows) {
            int sources = RS_addSource(RS_addSource(0, glow->settings->illum_source, GLOW_ILLUM), glow->settings->phong_source, GLOW_PHONG);

            if (glow->has_target_computer)
                sources |= GLOW_TARGET_COMPUTER;
            glow->sources = sources;
        } else {
            glow->sources = GLOW_TARGET_COMPUTER;
        }
        RS_renderStateSetAlphaOutput(glow->sources);
    }
}

// What is drawn from here on doesn't write how much it glows, until RS_bloomBegin again. Used for a part of the sky.
void RS_bloomPause(Viewport *)
{
    if (current_bloom->is_running)
        RS_renderStateSetAlphaOutput(0);
}

// Returns whether what is drawn now glows by the settings of the level.
int RS_bloomIsRunningForLevel()
{
    GlowPass *glow = current_bloom;

    return glow->is_running && (glow->settings->illum_source || glow->settings->phong_source);
}

// Sets the graphics chip up for drawing over the whole picture.
void RS_bloomSetupDraw()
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

}

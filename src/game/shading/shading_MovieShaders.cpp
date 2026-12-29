#include "effects/marks.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "movie/video.h"
#include "shading/movie_screen.h"
#include "shading/tev.h"
#include "shading/texture_projection.h"
#include "graphics_numbers.h"

extern "C" {

// Goes back to the movie that was shown before the one that is shown now, if there was one.
void RS_movieShadersResumePushedMovie()
{
    MovieScreen *screen = current_movie_screen;
    if (screen->has_return) {
        screen->has_return = false;
        RS_openMovie(screen->return_name, screen->return_flags);
    }
}

// Adds the stages for a material that shows the movie (MATERIAL_MOVIE). Its picture is in three textures, one for the brightness and two for the
// colors, and the stages turn that into red, green and blue. For the movie screen itself this is done more exactly than elsewhere.
// into_register: only the brightness is needed, and goes into register 1.
void RS_movieShadersAddMovieLookup(StageCounters *counters, Material *material, int into_register)
{
    MovieScreen *screen = current_movie_screen;
    int stage;

    if (screen->video == -1 || !screen->has_picture || screen->is_closing) {
        stage = counters->tev_stage;
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, into_register ? GX_TEVREG1 : GX_TEVPREV);
        return;
    }

    // These movies are upside down in their textures, and do not fill them.
    Matrix34 matrix;

    if (RS_vidManagerGetKind(screen->video) == VIDEO_VID) {
        float texture_width;
        float texture_height;
        float width;
        float height;

        RS_vidManagerGetTextureSize(screen->video, &texture_width, &texture_height);
        RS_vidManagerGetShownSize(screen->video, &width, &height);
        RS_mtxFromScaleFactors(matrix, width / texture_width, -height / texture_height, 0.0f);
        fn_8003ED90(matrix, 0.0f, height / texture_height, 1.0f);
    } else {
        RS_mtxFromScaleFactors(matrix, 1.0f, 1.0f, 0.0f);
        fn_8003ED90(matrix, 0.0f, 0.0f, 1.0f);
    }
    GXLoadTexMtxImm(matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);

    TextureProjection *projection = &texture_projections->items[MATERIAL_USE_COLOR];

    if (into_register) {
        stage = counters->tev_stage;
        int map = counters->texture_map;
        RS_stageCountersAdd(counters, 1, 0, 1, 0);
        fn_7F63A210(&screen->textures[0], map);

        int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, projection->source + COORDS_OF_TEXTURE_0, projection->matrix_id, 0, SECOND_MATRIX_18);

        fn_7F63B978(stage, coord, map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVREG1);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVREG1);
        return;
    }

    stage = counters->tev_stage;
    int map = counters->texture_map;

    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;

    RS_stageCountersAdd(counters, 4, 0, 3, 0);
    fn_7F63A210(&screen->textures[0], map);
    fn_7F63A210(&screen->textures[1], map + 1);
    fn_7F63A210(&screen->textures[2], map + 2);

    int color_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, projection->source + COORDS_OF_TEXTURE_0, projection->matrix_id, 0, SECOND_MATRIX_18);
    int brightness_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, projection->source + COORDS_OF_TEXTURE_0, projection->matrix_id, 0, SECOND_MATRIX_18);

    // Red and blue are worked out in the color of the stages, green in their alpha. The last stage puts them together.
    if (screen->is_drawing) {
        int stage_5 = counters->tev_stage;
        int stage_6 = stage_5 + 1;

        RS_stageCountersAdd(counters, 2, 0, 0, 0);
        fn_7F63B978(stage, color_coord, map + 1, CHANNEL_NONE);
        fn_7F63B978(stage_2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        fn_7F63B978(stage_3, color_coord, map + 2, CHANNEL_NONE);
        fn_7F63B978(stage_4, brightness_coord, map, CHANNEL_NONE);
        fn_7F63B978(stage_5, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        fn_7F63B978(stage_6, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 0, 0, GX_TEVREG1);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 0, 0, GX_TEVREG1);
        fn_7F63B728(stage_2, COLOR_CONSTANT_K0);
        setTevColor(stage_2, GX_CC_ZERO, GX_CC_C1, GX_CC_KONST, GX_CC_C0, 0, 0, 0, 0, GX_TEVPREV);
        RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_A1, GX_CA_KONST, GX_CA_A0, BIAS_NONE, GX_TEV_SUB, 0, SCALE_BY_1, GX_TEVPREV);
        fn_7F63B728(stage_3, COLOR_CONSTANT_K1);
        setTevColor(stage_3, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV, 0, 0, 0, 0, GX_TEVPREV);
        fn_7F63B784(stage_3, ALPHA_CONSTANT_K1_A);
        RS_setHasConstantAlpha(stage_3, 1);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, BIAS_NONE, GX_TEV_SUB, 0, SCALE_BY_1, GX_TEVPREV);
        fn_7F63B728(stage_4, COLOR_CONSTANT_K2);
        setTevColor(stage_4, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV, 0, 0, 0, 0, GX_TEVPREV);
        fn_7F63B784(stage_4, ALPHA_CONSTANT_K2_A);
        RS_setHasConstantAlpha(stage_4, 1);
        setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_2, GX_TEVPREV);
        fn_7F63B728(stage_5, COLOR_CONSTANT_K3);
        setTevColor(stage_5, GX_CC_ZERO, GX_CC_C1, GX_CC_KONST, GX_CC_CPREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_2, GX_TEVPREV);
        setTevAlpha(stage_5, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 0, 0, GX_TEVPREV);
        setTevColor(stage_6, GX_CC_CPREV, GX_CC_APREV, GX_CC_C2, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage_6, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevRegisterSigned(GX_TEVREG0, (SignedColor){-114, 0, -139, 68});
        setTevRegisterParts(GX_TEVREG2, 0, 255, 0, 0);
        RS_constantColorSet(0, &(const Color){0, 0, 255, 50});
        RS_constantColorSet(1, &(const Color){205, 0, 0, 104});
        RS_constantColorSet(2, &(const Color){149, 0, 149, 149});
        RS_constantColorSet(3, &(const Color){0, 0, 3, 0});
    } else {
        fn_7F63B978(stage, color_coord, map + 1, CHANNEL_NONE);
        fn_7F63B978(stage_2, color_coord, map + 2, CHANNEL_NONE);
        fn_7F63B978(stage_3, brightness_coord, map, CHANNEL_NONE);
        fn_7F63B978(stage_4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_C0, 0, 0, 0, 0, GX_TEVPREV);
        setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_CPREV, BIAS_NONE, GX_TEV_ADD, 0, SCALE_BY_2, GX_TEVPREV);
        setTevColor(stage_3, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63B728(stage_4, COLOR_CONSTANT_K1);
        setTevColor(stage_4, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_A0, BIAS_NONE, GX_TEV_SUB, 0, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A2, GX_CA_APREV, BIAS_NONE, GX_TEV_SUB, 0, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(stage_3, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);

        int opacity = screen->opacity;

        if (opacity != 255) {
            stage = counters->tev_stage;
            fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
            fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
            setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
        }

        // Register 0 is what red, green (in the alpha) and blue start with, 1 how much the first color texture adds to blue and takes from green, and 2 how much
        // the second one adds to red and takes from green.
        float brightness = material->movie_brightness * (1.0f / 255.0f);
        SignedColor bias;
        Color blue;
        Color red;
        Color constant;

        bias.r = (short)(brightness * -90.0f);
        bias.b = (short)(brightness * -114.0f);
        bias.a = (short)(brightness * 135.0f);
        bias.g = 0;
        blue.b = (unsigned char)(brightness * 226.0f);
        blue.a = (unsigned char)(brightness * 88.0f);
        blue.r = blue.g = 0;
        red.r = (unsigned char)(brightness * 179.0f);
        red.a = (unsigned char)(brightness * 182.0f);
        red.g = red.b = 0;
        constant.r = constant.b = (unsigned char)(brightness * 255.0f);
        constant.g = 0;
        constant.a = opacity;

        fn_7F63B638(GX_TEVREG0, bias);
        GXSetTevColor(GX_TEVREG1, blue);
        GXSetTevColor(GX_TEVREG2, red);
        RS_constantColorSet(1, &constant);
    }
}

// Draws the movie in the middle of the screen, in its own size. Before its first picture is there, the whole screen is filled.
void RS_movieShadersDraw(Viewport *viewport)
{
    MovieScreen *screen = current_movie_screen;
    screen->is_drawing = true;
    RS_materialPrepareDraw(0);
    RS_lightsUseNone();
    RS_materialSetupDraw(screen->material, &render_state->white, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    RS_gfxSetDepth(PASSES_ALWAYS, 0);
    GXClearVtxDesc();
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);
    Vec2 corners[2]; // the upper left one and the lower right one
    corners[0].values[0] = -1.0f;
    corners[0].values[1] = 1.0f;
    corners[1].values[0] = 1.0f;
    corners[1].values[1] = -1.0f;
    if (screen->video != -1 && screen->has_picture && !screen->is_closing) {
        Vec2 size;
        RS_vidManagerGetShownSize(screen->video, &size.values[0], &size.values[1]);
        corners[0].values[0] = -size.values[0] / viewport->RS_getWidth();
        corners[1].values[0] = size.values[0] / viewport->RS_getWidth();
        corners[0].values[1] = size.values[1] / viewport->RS_getHeight();
        corners[1].values[1] = -size.values[1] / viewport->RS_getHeight();
    }
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writePosition(corners[0].values[0], corners[0].values[1], -1000.0f);
    RS_writeTexCoord(0, 1);
    RS_writePosition(corners[1].values[0], corners[0].values[1], -1000.0f);
    RS_writeTexCoord(1, 1);
    RS_writePosition(corners[1].values[0], corners[1].values[1], -1000.0f);
    RS_writeTexCoord(1, 0);
    RS_writePosition(corners[0].values[0], corners[1].values[1], -1000.0f);
    RS_writeTexCoord(0, 0);
    if (screen->is_drawing) {
        RS_shadingResetMaterial(shading_state);
        screen->is_drawing = false;
    }
}

// Makes the movie screen. There is no movie on it yet.
void RS_movieShadersInit()
{
    RS_vidManagerInit();
    MovieScreen *screen = (MovieScreen *)RS_memAlloc(sizeof(MovieScreen), 256);
    screen->opacity = 255;
    screen->chunk_count = 10;
    screen->video = -1;
    Material *material = (Material *)RS_memAlloc(sizeof(Material), 256);
    screen->material = material;
    material->kind = MATERIAL_KIND_TEXTURE;
    material->flags |= MATERIAL_UNLIT | MATERIAL_KEEPS_DEPTH | MATERIAL_MOVIE;
    material->movie_brightness = 255;
    material->color.r = 255;
    material->color.g = 255;
    material->color.b = 255;
    material->color.a = 255;
    current_movie_screen = screen;
}

// Sets the functions from which movies with MOVIE_OWN_MEMORY get their memory.
void RS_movieShadersSetMemoryFunctions(void *(*allocate)(unsigned int size), void (*release)(void *memory),
                                       void *(*allocate_cache)(unsigned int size))
{
    MovieScreen *screen = current_movie_screen;
    screen->allocate = allocate;
    screen->release = release;
    screen->allocate_cache = allocate_cache;
}

// Opens a movie. If there is one already, it is closed first.
void RS_movieShadersStartMovie(const char *name, int flags)
{
    RS_openMovie(name, flags);
}

// Closes the movie.
void RS_movieShadersStopMovie()
{
    MovieScreen *screen = current_movie_screen;
    if (!screen->is_closing && screen->video != -1) {
        RS_vidManagerClose(screen->video);
        screen->is_closing = true;
    }
}

// Closes the movie, and nothing is opened after it.
void RS_movieShadersPrepareShutdown()
{
    MovieScreen *screen = current_movie_screen;
    if (!screen->is_closing && screen->video != -1) {
        RS_vidManagerClose(screen->video);
        screen->has_return = false;
        screen->is_closing = true;
        screen->is_next_waiting = false;
    }
}

// Whether there is no movie on the screen.
int RS_movieShadersShutdownComplete()
{
    return current_movie_screen->video == -1;
}

// Lets the movie go on, and opens the next one as soon as the last one is gone.
void RS_movieShadersHandle(float seconds)
{
    MovieScreen *screen = current_movie_screen;
    if (screen->is_closing) {
        RS_vidManagerRemoveClosed();
        if (RS_vidManagerIsEmpty()) {
            screen->video = -1;
            screen->is_closing = false;
            if (screen->is_next_waiting) {
                RS_movieShadersOpenVideo(screen, screen->flags);
                screen->is_next_waiting = false;
                screen->is_over = false;
            }
        }
    } else if (screen->video != -1 && !screen->is_paused) {
        RS_vidManagerUpdate(screen->video, seconds);
        if (RS_vidManagerIsOver(screen->video)) {
            if (screen->when_over) {
                screen->when_over();
                screen->when_over = 0;
            }
            screen->is_over = true;
        }
    }
}

// Takes over the new picture of the movie on the screen.
void RS_movieShadersUpdateTextures()
{
    MovieScreen *screen = current_movie_screen;
    if (!screen->is_paused && !screen->is_closing && screen->video != -1) {
        if (screen->has_textures) {
            screen->has_picture = RS_vidManagerUpdateTextures(screen->video, &screen->textures[0], &screen->textures[1], &screen->textures[2]);
        } else {
            screen->has_picture = screen->has_textures = RS_vidManagerGetTextures(screen->video, &screen->textures[0], &screen->textures[1],
                &screen->textures[2]);
        }
        if (screen->has_picture) {
            for (unsigned int i = 0; i < 3; i++)
                RS_textureCacheInvalidateTexture(&screen->textures[i]);
        }
    }
}

// Opens the movie whose name the movie screen has.
void RS_movieShadersOpenVideo(MovieScreen *screen, int flags)
{
    void *(*allocate)(unsigned int size) = 0;
    void (*release)(void *memory) = 0;
    void *(*allocate_cache)(unsigned int size) = 0;
    if (flags & MOVIE_OWN_MEMORY) {
        allocate = screen->allocate;
        release = screen->release;
        allocate_cache = screen->allocate_cache;
    }
    int video_flags = 0;
    if (flags & MOVIE_LOOPED)
        video_flags = VIDEO_LOOPED;
    if (flags & MOVIE_WITHOUT_PICTURE_POOL)
        video_flags |= VIDEO_WITHOUT_PICTURE_POOL;
    screen->video = RS_vidManagerOpen(screen->name, allocate, release, allocate_cache, video_flags, screen->chunk_count);
    screen->has_picture = screen->has_textures = RS_vidManagerGetTextures(screen->video, &screen->textures[0], &screen->textures[1],
        &screen->textures[2]);
}

// Whether nothing is to be waited for: there is no movie, or its picture is there.
int RS_movieShadersIsReady()
{
    MovieScreen *screen = current_movie_screen;
    if (screen->video == -1 || (screen->has_picture && !screen->is_closing))
        return true;
    return false;
}

}

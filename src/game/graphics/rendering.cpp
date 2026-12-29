#include "asteroids/asteroids.h"
#include "graphics/image.h"
#include "graphics/impostors.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "level_data/point_lights.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "portals/portals.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "tiles/tile_map.h"

// The sizes of the display modes in pixels. The whole screen has 480 lines.
enum { WIDTH = 512, HEIGHT = 450, BORDER_TOP = 16, BORDER_BOTTOM = 14 };
enum { LETTERBOX_HEIGHT = 304, LETTERBOX_BORDER = 88 };
enum { HALF_HEIGHT = 224, SPLIT_BAR_HEIGHT = 2 };

extern "C" {

// Makes everything that draws the picture, when the game starts.
void RS_renderInit()
{
    RS_memClear(&rendering_state, sizeof(Rendering));
    rendering_state.copy_height = 456;

    int format = RS_renderDetectTvFormat();
    ScreenMode *mode = new ScreenMode(format, WIDTH, 500, rendering_state.is_progressive);
    rendering_state.mode = mode;
    RS_screenSetWide(mode, 0);
    RS_videoSetFrameRate(format == SCREEN_FORMAT_PAL);

    new ShadingState(3, 96);
    RS_viewTableInit();

    Renderer *renderer = new Renderer(mode);
    rendering_state.renderer = renderer;
    RS_renderDefineDisplayModes(renderer);
    RS_renderRegisterPass(renderer, 0, 0, RS_renderPass0PerViewPrep);
    RS_renderRegisterPass(renderer, 1, 0, RS_renderPass1);
    RS_renderRegisterPass(renderer, 2, 0, RS_renderPass2Scene);
    RS_renderRegisterPass(renderer, 3, 0, RS_renderPass3ViewHud);
    RS_renderRegisterPass(renderer, 4, 0, RS_renderPass4ScreenHud);
    RS_renderSetDisplayMode(renderer, "game_nrm_1vp", 8000.0f, 40.0f, &rendering_state.no_fog, &rendering_state.no_effects);

    int light_set = RS_lightSetCreate("GlobalsOnly", 0);
    global_light_set = light_set;
    level_light_sets = LIGHT_SET_FIRST;
    scene_light_sets = light_set | LIGHT_SET_FIRST;

    frame_copier = new FrameCopier;
}

// Draws a frame of the game: all views, in one or two halves. With is_hidden it draws nothing. If all views are hidden, it still draws what is over the whole screen,
// even with is_hidden.
void RS_renderFrame(int is_hidden)
{
    ScreenMode *mode = rendering_state.mode;
    Renderer *renderer = rendering_state.renderer;
    Viewport *screen = mode->viewport;

    shading_state->is_drawing = true;
    RS_scatteringUpdate();
    if (RS_scatteringIsOn())
        RS_lightsSetScatteringColor(RS_scatteringGetLightColor());
    RS_texturePrioritiesStartFrame(texture_priorities);

    unsigned int i;
    for (i = 0; i < RS_viewGetCount(); i++) {
        if (RS_viewIsShown(i))
            break;
    }
    bool has_no_view = i == RS_viewGetCount();

    if (is_hidden || has_no_view) {
        RS_laserShotsDraw(1); // only gives back what it has taken for this frame
        PDLManager::RS_draw(0, 1);
        if (!has_no_view) {
            RS_debugTextStartFrame();
            return;
        }
    }

    RS_screenStartFrame(mode, 0);
    RS_modelsStartFrame();
    RS_shadingStartFrame(shading_state);
    RS_renderRunPass(renderer, 0, -1, 0, 0);
    if (!has_no_view)
        RS_renderRunPass(renderer, 1, -1, 0, 0);

    u8 first_strip, last_strip;
    unsigned int last_view = 255;
    RS_renderGetStripRange(renderer, &first_strip, &last_strip);
    for (i = 0; i < RS_viewGetCount(); i++) {
        if (RS_viewIsShown(i) && !RS_viewportOutsideStrip(RS_viewGet(i)->viewport, last_strip))
            last_view = i;
    }

    for (u8 strip = first_strip; strip <= last_strip; strip++) {
        for (i = 0; i < RS_viewGetCount(); i++) {
            if (!RS_viewIsShown(i))
                continue;

            renderer->RS_setLastView(strip == last_strip && i == last_view);
            View *extra_view = RS_hudPreView(&target_display_switch, i);
            if (extra_view)
                RS_renderPreView(i, extra_view);

            RS_viewSetCurrent(i);
            View *view = current_view;
            ViewCamera *camera = view->camera;
            Viewport *viewport = view->viewport;
            RS_modelsUseView();
            if (RS_viewportPush(viewport, strip, camera)) {
                if (strip == first_strip || RS_viewGetCount() > 1)
                    RS_shadingBeginView(shading_state, i);
                RS_viewportPushProjection(viewport, camera->projection, PROJECTION_PERSPECTIVE, 1);
                RS_renderRunPass(renderer, 2, i, viewport, camera);
                RS_viewportPopProjection(viewport, 1);
                RS_renderRunPass(renderer, 3, i, viewport, camera);
                RS_renderDrawSorted(renderer, i, viewport, 1);
                RS_shadingEndView(shading_state, i);
            }
            RS_viewportPop(viewport);
        }

        renderer->RS_setLastView(strip == last_strip);
        fn_7F227FAC();
        RS_viewClearCurrent();
        RS_renderStripDone(renderer, strip);

        RS_viewportPush(screen, strip, 0);
        RS_renderRunPass(renderer, 4, -1, screen, 0);
        RS_messageBoxDraw(screen);
        renderer->RS_setLastView(false);
        RS_viewportPop(screen);
        RS_debugTextStartFrame();
        RS_screenEndFrame(mode, strip);
    }
    RS_texturePrioritiesEndFrame(texture_priorities);
}

// The third pass: draws the world in one view. First what is shown on a targeting display, as its picture is copied then; next what is solid, then what one can see
// through, and at last what lies over all that. The impostors that wait are drawn at the end of each part.
void RS_renderPass2Scene(int view, Viewport *viewport, ViewCamera *)
{
    if (current_game->uses_near_depth)
        RS_viewportSetDepthRange(viewport, 0.0f, 0.5f);

    projected_lights->lights = RS_worldLightsGetList();
    if (current_game->flags & GAME_DRAWS_SKY_FIRST)
        RS_objectDrawAllOfType(GRP_SKY, DRAW_NORMAL);
    RS_portalFxCopyPicture(viewport);
    RS_bloomBegin(viewport, (current_game->flags & GAME_NO_LEVEL_GLOW) != 0, 0);
    RS_impostorsRunCommand(IMPOSTORS_BEGIN, 255);
    RS_aiSharedFindViewRight(&ai_shared);
    RS_csServicesDrawBeforeWorld(&current_game->cutscenes);
    RS_objectDrawAllOfType(GRP_DRAW_IN_TGT_COMP, DRAW_NORMAL);
    RS_objectDrawAllOfType(GRP_BLOKE_DRAW, DRAW_FLAT_FIGURES);
    if (!(current_game->flags & GAME_DRAWS_PLAYERS_LATE))
        RS_objectDrawAllOfType(GRP_PLAYER, DRAW_NORMAL);
    if (RS_bloomHasTargetComputer()) {
        PDLManager::RS_draw(1, 0);
        RS_figurePicturesDraw(1);
    }

    RS_impostorsRunCommand(IMPOSTORS_FLUSH, 0);
    RS_targetDisplayGrabComputerPicture(&target_display_switch, view);
    RS_objectDrawAllOfType(GRP_DRAW_NOT_IN_TGT_COMP, DRAW_NORMAL);
    if (!(current_game->flags & GAME_DRAWS_COCKPITS_LATE))
        RS_objectDrawAllOfType(GRP_COCKPIT, DRAW_NORMAL);
    RS_csServicesDraw(&current_game->cutscenes, 1);
    RS_vegetationDrawSolid();
    RS_vegTypesDraw(0);
    RS_tilesDraw();
    RS_landscapeDraw();
    RS_portalsDrawRooms(view);

    RS_impostorsRunCommand(IMPOSTORS_FLUSH, 1);
    if (!(current_game->flags & GAME_DRAWS_SKY_FIRST) && rendering_state.shown_views >> view & 1)
        RS_objectDrawAllOfType(GRP_SKY, DRAW_NORMAL);
    RS_bloomEnd(viewport, 0);
    RS_asteroidsDraw();
    RS_asteroidDustDraw();
    RS_asteroidStreamsDraw();
    RS_figurePicturesDraw(0);
    RS_landscapeDrawShadowsAndWater();
    RS_tilesDrawFadedAndShadows();
    RS_vegTypesDraw(1);
    RS_vegetationDrawTransparent();
    RS_modelsDrawWaiting();
    RS_portalsDrawShadows(view);
    RS_modelShadesDrawOnObjects(view);
    RS_levelLightsDrawGlows();

    RS_viewportPushFog(viewport, 0, 0.0f, 0.0f, 0); // no fog from here on
    RS_objectDrawAllOfType(GRP_FX_POST_RENDER, DRAW_SEE_THROUGH);
    RS_bloomDraw(viewport);
    RS_portalsDrawMirrorDepth(view);
    if (!(current_game->flags & GAME_SHADOWS_LATE)) {
        RS_volumetricShadowsDraw();
        RS_volumetricShadowsDarken();
    }
    RS_postInstanceRenderViewport(view);
    if (current_game->flags & GAME_DRAWS_PLAYERS_LATE)
        RS_objectDrawAllOfType(GRP_PLAYER, DRAW_NORMAL);

    RS_impostorsRunCommand(IMPOSTORS_FLUSH, 2);
    RS_volumetricFogsDraw(view);
    if (current_game->flags & GAME_SHADOWS_LATE) {
        RS_volumetricShadowsDraw();
        RS_volumetricShadowsDarken();
    }
    RS_fxDraw();

    RS_impostorsRunCommand(IMPOSTORS_END, 3);
    RS_screenTintDraw(view);
    RS_wireframesClearLate();
    RS_objectDrawAllOfType(GRP_FX_PLAYER_POST_RENDER, DRAW_SEE_THROUGH);
    RS_wireframesDrawLate();
    RS_objectDrawAllOfType(GRP_SKY, DRAW_SEE_THROUGH);
    RS_bombsDraw(DRAW_NORMAL);
    RS_laserShotsDraw(0);
    RS_laserImagesDrawOfType(GRP_LASER_OBJECTS);
    RS_stunTrailsDraw();
    if (current_game->flags & GAME_DRAWS_COCKPITS_LATE)
        RS_objectDrawAllOfType(GRP_COCKPIT, DRAW_NORMAL);
    RS_modelsDrawWaiting();
    RS_targetDisplayDraw(&target_display_switch, view);
    RS_viewportPopFog(viewport);
    RS_pointTestsUpdateView(view);
    projected_lights->lights = 0;
}

// Makes the display modes. The names tell what they are for: with one or two views ("vp"), with antialiasing ("aa") or without
// ("nrm"), and with black lines at the top and bottom that the television adds ("hard") or that are drawn ("soft").
void RS_renderDefineDisplayModes(Renderer *renderer)
{
    Viewport *split_bar = new Viewport;
    RS_viewportSetRect(split_bar, 0, HALF_HEIGHT, WIDTH, SPLIT_BAR_HEIGHT, 0);

    int game = RS_displayModeAdd(renderer, "game_nrm_1vp");
    RS_displayModeSetFrame(renderer, game, WIDTH, HEIGHT, BORDER_TOP, BORDER_BOTTOM, 0);
    RS_displayModeAddViewport(renderer, game, 0, 0, WIDTH, HEIGHT);

    int split_game = RS_displayModeAdd(renderer, "game_nrm_2vp");
    RS_displayModeSetFrame(renderer, split_game, WIDTH, HEIGHT, BORDER_TOP, BORDER_BOTTOM, 0);
    RS_displayModeSetEdge(renderer, split_game, 0.16f);
    RS_displayModeAddViewport(renderer, split_game, 0, 0, WIDTH, HALF_HEIGHT);
    RS_displayModeAddViewport(renderer, split_game, 0, HALF_HEIGHT + SPLIT_BAR_HEIGHT, WIDTH, HALF_HEIGHT);
    RS_displayModeAddOverlay(renderer, split_game, split_bar, RS_splitBarDrawGrey);

    int hard = RS_displayModeAdd(renderer, "letterboxed_hard_1vp_nrm");
    RS_displayModeSetFrame(renderer, hard, WIDTH, LETTERBOX_HEIGHT, LETTERBOX_BORDER, LETTERBOX_BORDER, DISPLAY_PICTURE);
    RS_displayModeAddViewport(renderer, hard, 0, 0, WIDTH, LETTERBOX_HEIGHT);

    int soft = RS_displayModeAdd(renderer, "letterboxed_soft_1vp_nrm");
    RS_displayModeSetFrame(renderer, soft, WIDTH, HEIGHT, BORDER_TOP, BORDER_BOTTOM, 0);
    RS_displayModeAddViewport(renderer, soft, 0, LETTERBOX_BORDER - BORDER_TOP, WIDTH, LETTERBOX_HEIGHT);

    int hard_aa = RS_displayModeAdd(renderer, "letterboxed_hard_1vp_aa");
    RS_displayModeSetFrame(
        renderer, hard_aa, WIDTH, LETTERBOX_HEIGHT, LETTERBOX_BORDER, LETTERBOX_BORDER, DISPLAY_ANTIALIASING | DISPLAY_LOW);
    RS_displayModeAddViewport(renderer, hard_aa, 0, 0, WIDTH, HEIGHT);
    RS_displayModeAddOverlay(renderer, hard_aa, 0, RS_letterboxDrawHardAntialiased);

    int soft_aa = RS_displayModeAdd(renderer, "letterboxed_soft_1vp_aa");
    RS_displayModeSetFrame(
        renderer, soft_aa, WIDTH, HEIGHT, BORDER_TOP, BORDER_BOTTOM, DISPLAY_ANTIALIASING | DISPLAY_LOW | DISPLAY_NO_PICTURE);
    RS_displayModeAddViewport(renderer, soft_aa, 0, 0, WIDTH, HEIGHT);
    RS_displayModeAddOverlay(renderer, soft_aa, 0, RS_letterboxDrawSoftAntialiased);
    RS_displayModeSetAspect(renderer, soft_aa, (float)LETTERBOX_HEIGHT / HEIGHT);

    int frontend = RS_displayModeAdd(renderer, "frontend_aa");
    RS_displayModeSetFrame(renderer, frontend, WIDTH, HEIGHT, BORDER_TOP, BORDER_BOTTOM, DISPLAY_ANTIALIASING);
    RS_displayModeAddViewport(renderer, frontend, 0, 0, WIDTH, HEIGHT);

    int hangar = RS_displayModeAdd(renderer, "hangar_aa_2vp");
    RS_displayModeSetFrame(renderer, hangar, WIDTH, HEIGHT, BORDER_TOP, BORDER_BOTTOM, DISPLAY_ANTIALIASING);
    RS_displayModeSetEdge(renderer, hangar, 0.16f);
    RS_displayModeAddViewport(renderer, hangar, 0, 0, WIDTH, HALF_HEIGHT);
    RS_displayModeAddViewport(renderer, hangar, 0, HALF_HEIGHT + SPLIT_BAR_HEIGHT, WIDTH, HALF_HEIGHT);
    RS_displayModeAddOverlay(renderer, hangar, split_bar, RS_splitBarDrawBlack);
}

// Finds out how the picture is sent to the television, and returns its SCREEN_FORMAT_... This is the American version: it stops on a
// European console.
int RS_renderDetectTvFormat()
{
    int tv_format = fn_8002D5EC();
    rendering_state.is_european = tv_format == TV_FORMAT_PAL || tv_format == TV_FORMAT_EURGB60;

    rendering_state.is_standard_mode = true;

    int format = rendering_state.is_european ? SCREEN_FORMAT_PAL : SCREEN_FORMAT_NTSC;
    if (tv_format == TV_FORMAT_EURGB60) {
        rendering_state.is_60hz = true;
        rendering_state.is_standard_mode = false;
        format = SCREEN_FORMAT_PAL_60HZ;
    }

    if (format == SCREEN_FORMAT_NTSC && RS_restartStateGet()->is_progressive && VIGetDTVStatus() && OSGetProgressiveMode() == 1) {
        rendering_state.is_progressive = true;
        rendering_state.is_standard_mode = false;
    }

    if (rendering_state.is_european)
        OSPanic("d:/Projects/gc/Rogue3/prog/src/rendering/rendering.cpp", 1294, "*** RUNNING NTSC SOFTWARE ON PAL HARDWARE ***\n");
    return format;
}

// How many lines the copy of the picture has to have room for.
int RS_renderGetCopyHeight()
{
    return rendering_state.copy_height;
}

// Tells everything that moves by itself in the picture how long the last frame took, and returns that. moves: 0 while the game stands still.
float RS_renderAdvanceTime(int moves)
{
    float frame_time = RS_frameQueueGetFrameTime();
    RS_shadingAdvanceTime(shading_state, moves, frame_time);
    return frame_time;
}

// Works out what the cameras see for the next frame. While the game is paused only the cameras themselves are updated, and all views count as shown.
void RS_camerasUpdateAll(int is_paused)
{
    for (u8 i = 0; i < RS_viewGetCount(); i++) {
        View *view = RS_viewGet(i);
        RS_cameraUpdate(view->camera, view->viewport);
    }

    rendering_state.shown_views = (1 << RS_viewGetCount()) - 1;
    if (!is_paused) {
        rendering_state.shown_views = RS_portalRenderCullViews();
        RS_landscapeUpdateViews(rendering_state.shown_views);
        RS_tilesUpdateViews(rendering_state.shown_views);
        RS_vegetationStartFrame(rendering_state.shown_views);
    }
    shading_state->is_drawing = false;
}

// The first pass: what has to be ready for each view before anything is drawn.
void RS_renderPass0PerViewPrep(int, Viewport *, ViewCamera *)
{
    RS_csServicesDrawCameraPictures(&current_game->cutscenes);
    for (int i = 0; i < RS_viewGetCount(); i++) {
        RS_viewSetCurrent(i);
        RS_lightSetsUpdateDirections(RS_viewGet(i)->camera->view_matrix[0], i);
        RS_shadowsUpdateLight();
        RS_objectDrawAllOfType(GRP_PRE_RENDER, DRAW_PREPARE);
    }
    RS_csServicesDraw(&current_game->cutscenes, 0);
    RS_viewClearCurrent();
    RS_modelShadesDrawTextures();
    RS_modelReflectionsRender();
    RS_portalsUpdateLightmaps();
    RS_landscapeWaterUpdateWaves();
}

// The second pass: gets ready what all views share. It is left out when all of them are hidden.
void RS_renderPass1(int, Viewport *, ViewCamera *)
{
    RS_landscapeMakeVertices();
    RS_vegetationUpdateLight();
    RS_figurePicturesClear();
    RS_asteroidsStartPicture();
}

// The fourth pass: what is drawn over each view.
void RS_renderPass3ViewHud(int view, Viewport *viewport, ViewCamera *)
{
    RS_fxDrawOverlays(view);
    RS_csServicesDrawProjections(&current_game->cutscenes);
    RS_postFxDraw(view);
    if (!RS_csServicesIsPlaying(&current_game->cutscenes))
        RS_targetCompDraw(&target_computer_switch, view);
    RS_renderDrawSorted(main_renderer, view, viewport, 0);
    RS_textImagesDraw(viewport, view, 0, 0, 0);
}

// The last pass: what is drawn over the whole screen.
void RS_renderPass4ScreenHud(int, Viewport *viewport, ViewCamera *)
{
    RS_hudPanels(&game_hud);
    RS_textImagesDraw(viewport, -1, 0, 0, 0);
    RS_pauseDrawFade(viewport);
}

// Draws the picture for the targeting display of a view that shows from above where its bombs would fall.
void RS_renderPreView(int view, View *extra_view)
{
    ViewCamera *camera = extra_view->camera;
    Viewport *viewport = extra_view->viewport;

    RS_cameraUpdate(camera, viewport);
    RS_viewSetCurrent(extra_view->index);
    RS_modelsUseView();
    if (RS_viewportPush(viewport, 0, camera)) {
        int old_fog_flags = RS_layeredFogSetFlags(0);
        RS_shadingBeginView(shading_state, extra_view->index);
        RS_lightsUseGlobalForMatrix(camera->view_matrix[0], (u8)view);
        RS_viewportPushProjection(viewport, camera->projection, PROJECTION_PERSPECTIVE, 1);
        RS_bloomBegin(viewport, 1, 0);
        RS_objectDrawAllOfType(GRP_DRAW_IN_TGT_COMP, DRAW_BOMB_PICTURE);
        RS_bloomEnd(viewport, 1);
        RS_viewportPopProjection(viewport, 1);
        RS_targetDisplayGrabBombPicture(&target_display_switch, view);
        RS_layeredFogSetFlags(old_fog_flags);
        RS_shadingEndView(shading_state, extra_view->index);
    }
    RS_viewportPop(viewport);
    fn_7F227FAC();
    RS_viewClearCurrent();
}

// Draws the bar between the two halves of a split screen.
void RS_splitBarDrawGrey(DisplayModeOverlay *overlay, unsigned char)
{
    Color grey;
    grey.r = 96;
    grey.g = 96;
    grey.b = 96;
    grey.a = 255;
    RS_viewportFill(overlay->viewport, &grey, 0, 1, 0);
}

// Draws the bar between the two halves of a split screen, in the hangar.
void RS_splitBarDrawBlack(DisplayModeOverlay *overlay, unsigned char)
{
    Color black;
    black.r = 0;
    black.g = 0;
    black.b = 0;
    black.a = 255;
    RS_viewportFill(overlay->viewport, &black, 0, 1, 0);
}

// Stretches the low picture of the hard letterbox with antialiasing to its height.
void RS_letterboxDrawHardAntialiased(DisplayModeOverlay *, unsigned char strip)
{
    ScreenMode *mode = RS_screenGet();
    TextureObject *picture = &mode->picture;
    RS_viewportCopyToTexture(RS_viewGet(0)->viewport, picture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);

    Viewport *screen = mode->viewport;
    RS_viewportPush(screen, strip, 0);
    RS_viewportDrawPicture(screen, picture, 0, 1.0f);
    RS_viewportPop(screen);
}

// Draws the low picture of the soft letterbox with antialiasing, stretched to its height between the black lines.
void RS_letterboxDrawSoftAntialiased(DisplayModeOverlay *, unsigned char strip)
{
    ScreenMode *mode = RS_screenGet();
    TextureObject *picture = RS_postFxGetMotionBlurTexture();
    RS_viewportCopyToTexture(RS_viewGet(0)->viewport, picture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);

    Viewport *screen = mode->viewport;
    RS_viewportPush(screen, strip, 0);
    RS_viewportDrawPicture(screen, picture, 0, (float)LETTERBOX_HEIGHT / HEIGHT);
    RS_viewportPop(screen);
}

// Chooses progressive mode, also for the next start of the game.
void RS_videoSetProgressive(int is_on)
{
    rendering_state.is_progressive = is_on;

    int mode;
    if (is_on)
        mode = 1;
    else
        mode = 0;
    OSSetProgressiveMode(mode);
    RS_restartStateGet()->is_progressive = is_on;
}

// Chooses 60 Hz on a European console, also for the next start of the game.
void RS_videoSet60Hz(int is_on)
{
    rendering_state.is_60hz = is_on;

    int mode;
    if (is_on)
        mode = 1;
    else
        mode = 0;
    OSSetEuRgb60Mode(mode);
}

// Returns whether the console is a European one.
int RS_videoIsEuropean()
{
    return rendering_state.is_european != 0;
}

// Returns whether neither progressive mode nor 60 Hz was chosen when the game started.
bool RS_videoIsStandardMode()
{
    return rendering_state.is_standard_mode != 0;
}

}

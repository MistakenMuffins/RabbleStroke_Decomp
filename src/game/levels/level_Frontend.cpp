// The class LEVEL_frontend.

class type_info;
#pragma implementation "LEVEL_frontend"

#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "math/vector.h"
#include "menus/frontend.h"
#include "menus/level_select.h"
#include "models/model.h"
#include "main/main_loop.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "weapons/laser.h"

// The part of the game before a level.
Frontend frontend_menus;

// The settings of the level that shows the menus. Its first part is the main menu, then come those for the choice of a level, the credits and the intro.
void LEVEL_frontend::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    player_count = 1;
    has_players = 0;
    folder = "frontend";
    game_hud.is_hidden = 1;
    uses_near_depth = 0;
    if (part == 0) {
        EffectSettings *effects = &this->effects;
        display_mode = "frontend_aa";
        fifo_size = 300 * 1024;
        frame_memory_size = 100 * 1024;
        flags |= GAME_COPIES_ALL_COLORS;
        models.second_shade_count = 4;
        models.second_picture_count = 4;
        models.first_shade_count = 0;
        models.first_picture_count = 0;
        uses_near_depth = 1;
        texture_counts[0] = 0;
        texture_counts[1] = 0;
        texture_counts[2] = 0;
        texture_counts[3] = 0;
        texture_counts[4] = 0;
        effects->shockwave_count = 1;
        effects->shocksphere_count = 1;
        effects->water_ripple_count = 0;
        effects->water_splash_count = 0;
        effects->contrails.con_trail_count = 0;
        effects->blast_wave_count = 1;
        texture_buffer_size = 1000 * 1024;
        view_angle = 25.0f;
    } else if (part == 1 || part == 2) {
        far_distance = 30.0f;
        view_angle = 25.0f;
        display_mode = "letterboxed_soft_1vp_aa";
        fifo_size = 400 * 1024;
        models.second_shade_count = 4;
        models.first_shade_count = 0;
        models.first_picture_count = 0;
        texture_counts[0] = 0;
        texture_counts[1] = 0;
        texture_counts[2] = 0;
        texture_counts[3] = 0;
        texture_counts[4] = 0;
        bloom.illum_source = 1;
        frame_memory_size = 400 * 1024;
        models.second_picture_count = 4;
        matrix_count = 7000;
        texture_buffer_size = 5500 * 1024;
        bloom.phong_source = 0;
        bloom.gauss_amplify = 20;
        bloom.gauss_tap_scale = 1.1f;
        bloom.is_filled_in = 1;
        bloom.color.r = 215;
        bloom.color.g = 209;
        bloom.color.b = 255;
        bloom.color.a = 111;
    } else if (part == 3) {
        display_mode = "letterboxed_hard_1vp_aa";
    } else if (part == 4) {
        far_distance = 500.0f;
        display_mode = "frontend_aa";
        matrix_count = 4096;
        frame_memory_size = 2000 * 1024;
        vm_page_count = 300;
        fifo_size = 600 * 1024;
        texture_buffer_size = 3000 * 1024;
    }
    RS_memClear(texture_counts, sizeof(texture_counts));
    sound.unk_6 = 0;
}

// LEVEL_frontend::RS_levelStart, when a part of the level has been loaded: starts its menu. The first part is the main menu.
void LEVEL_frontend::RS_levelStart()
{
    RS_levelLoad(this);
    if (part) {
        View *view = RS_viewGet(0);
        RS_cameraSetClip(view->camera, 1.0f, -1.0f);
        view->viewport->z_format = DEPTH_FINER_FAR_2;
    }
    switch (part) {
    case 0:
        current_frontend->RS_setMenu(part, &current_frontend->main_menu);
        break;
    case 1:
        current_frontend->RS_setMenu(part, &current_frontend->coop);
        break;
    case 2:
        current_frontend->RS_setMenu(part, &current_frontend->campaign);
        break;
    case 3:
        current_frontend->RS_setMenu(part, &current_frontend->credits);
        break;
    case 4:
        current_frontend->RS_setMenu(part, &current_frontend->intro);
        break;
    }
    current_frontend->menu_level = this;
    current_frontend->manager->RS_start();
    RS_playerManagerSetPaused(player_manager, 1);
    if (part == 0) {
        Renderer *renderer = main_renderer;
        RS_renderRegisterPass(renderer, 0, 1, 0);
        RS_renderRegisterPass(renderer, 2, 1, RS_mainMenuDraw);
        RS_renderRegisterPass(renderer, 3, 1, 0);
        RS_renderRegisterPass(renderer, 4, 1, 0);
    }
}

// The main menu gets two lights of its own; the first one turns around the background.
void LEVEL_frontend::RS_setLights()
{
    GAME::RS_setLights();
    if (part == 0) {
        LightColor colors[5] = { { 128, 128, 128, 0 }, { 62, 0, 0, 0 }, { 62, 62, 0, 0 }, { 0, 62, 0, 0 }, { 0, 0, 62, 0 } }; // only the first one is used
        Vec3 direction;
        float angle = current_frontend->main_menu.RS_getTime() * 1.2f;
        direction.u.values[0] = sinf(angle);
        direction.u.values[1] = -0.4f;
        direction.u.values[2] = cosf(angle);
        RS_vec3Normalize(&direction);
        RS_lightAddDirectional(current_frontend->main_menu.RS_getLightSet(0), 1, &colors[0], &direction, 255);

        direction.u.values[0] = -1.0f;
        direction.u.values[1] = -1.0f;
        direction.u.values[2] = -1.0f;
        RS_vec3Normalize(&direction);
        RS_lightAddDirectional(current_frontend->main_menu.RS_getLightSet(1), 0, &colors[0], &direction, 255);
    }
}

// Draws the main menu, everything flat, in four layers of depth: the background, the models, what lies flat before them, and the texts and pictures in
// front. While one page changes to the other one, it is drawn twice: first the old page, which is then copied into the picture of the transition, and
// then the new page with that picture over it.
void LEVEL_frontend::RS_drawMainMenu(int view, Viewport *viewport, ViewCamera *camera)
{
    FrontendCoreImpl::FrontendTransition *transition = current_frontend->main_menu.RS_getTransition();
    float projection[4][4];

    RS_mtx44Ortho(projection, 240.0f, -240.0f, -320.0f, 320.0f, 0.0f, 100000.0f);
    unsigned char set = current_frontend->main_menu.RS_getSet();
    if (transition->RS_isRunning())
        current_frontend->main_menu.RS_setSet(set ^ 1);
    for (unsigned int i = 0; i < 2; i++) {
        int current_set = current_frontend->main_menu.RS_getSet();
        int was_visible[FRONTEND_TEXT_COUNT];

        current_frontend->main_menu.RS_drawGlow(viewport);

        RS_viewportSetDepthRange(viewport, 0.9f, 1.0f);
        RS_viewportPushProjection(viewport, projection, 1, 1);
        RS_objectDrawAllOfType(GRP_FX_POST_ORTHOGONAL_RENDER2, 3);
        current_frontend->main_menu.RS_drawBehind(viewport);
        RS_modelsDrawWaiting();
        RS_viewportPopProjection(viewport, 1);

        RS_viewportSetDepthRange(viewport, 0.8f, 0.9f);
        RS_objectDrawAllOfType(GRP_TARGET_CLASS_IMPERIAL_TROOPER, 1);
        RS_modelsDrawWaiting();

        RS_viewportSetDepthRange(viewport, 0.5f, 0.8f);
        RS_viewportPushProjection(viewport, projection, 1, 1);
        RS_objectDrawAllOfType(GRP_FX_POST_ORTHOGONAL_RENDER, 3);
        RS_modelsDrawWaiting();
        RS_viewportPopProjection(viewport, 1);

        RS_viewportSetDepthRange(viewport, 0.0f, 0.5f);
        RS_objectDrawAllOfType(GRP_DRAW_IN_TGT_COMP, 1);
        RS_objectDrawAllOfType(GRP_DRAW_NOT_IN_TGT_COMP, 1);
        RS_modelsDrawWaiting();
        RS_objectDrawAllOfType(GRP_DRAW_IN_TGT_COMP, 2);
        RS_viewportPushProjection(viewport, projection, 1, 1);
        current_frontend->main_menu.RS_drawInFront(viewport);
        RS_modelsDrawWaiting();
        RS_viewportPopProjection(viewport, 1);
        RS_viewportPushProjection(viewport, camera->projection, 0, 1);
        current_frontend->main_menu.RS_drawOverTexts();
        RS_viewportPopProjection(viewport, 1);

        // The texts, without those of the page that isn't drawn now.
        for (unsigned int text = 0; text < FRONTEND_TEXT_COUNT; text++) {
            was_visible[text] = RS_textImageIsVisible(&current_frontend->text_sets[current_set ^ 1][text]);
            RS_textImageSetVisible(&current_frontend->text_sets[current_set ^ 1][text], 0);
        }
        RS_viewportUseFlatProjection(viewport);
        RS_textImagesDraw(viewport, -1, 0, 0, 0);
        RS_viewportSetProjection(viewport);
        for (unsigned int text = 0; text < FRONTEND_TEXT_COUNT; text++)
            RS_textImageSetVisible(&current_frontend->text_sets[current_set ^ 1][text], was_visible[text]);

        if (!transition->RS_isRunning())
            break;
        int half = viewport->last_strip == 2;
        if (i == 0)
            transition->RS_copyPicture(viewport, half);
        else
            transition->RS_draw(viewport);
        current_frontend->main_menu.RS_setSet(current_frontend->main_menu.RS_getSet() ^ 1);
    }
    current_frontend->main_menu.RS_setSet(set);
}

// Constructor of the object with all menus.
Frontend::Frontend() : manager(0)
{
    main_menu.core = this;
    coop.core = this;
    campaign.core = this;
    credits.core = this;
    intro.core = this;
    CHECK(!manager);
    CHECK(next_menu == MENU_MAIN);
    CHECK(main_menu.core == this);
    CHECK(coop.core == this);
    CHECK(campaign.core == this);
    CHECK(credits.core == this);
    CHECK(intro.core == this);
}

void RS_frontendSetLevelWon(int is_set)
{
    Frontend *frontend = &frontend_menus;

    if (is_set)
        frontend->flags |= FRONTEND_LEVEL_WON;
    else
        frontend->flags &= ~FRONTEND_LEVEL_WON;
}

// Whether a picture for the background of the main menu is drawn at the moment (by FrontendCoreImpl::OrthoStateManager::RS_drawGlow).
int LEVEL_frontend::RS_isDrawingPicture()
{
    if (!current_frontend->main_menu.menu || !current_frontend->main_menu.menu->is_drawing_picture)
        return 0;
    return 1;
}

// Which of the two pages of the main menu is set up now.
unsigned char LEVEL_frontend::RS_getSet()
{
    return current_frontend->main_menu.RS_getSet();
}

// Gives the game for several players that was chosen in the main menu.
VersusGame *RS_frontendGetVersusGame()
{
    return &current_frontend->main_menu.versus;
}

int RS_frontendComesAfterLevel()
{
    return current_frontend->main_menu.unk_56 != 0;
}

// Tells the menus how many points a player has got in a level for several players.
void RS_frontendSetPoints(int player, int points)
{
    current_frontend->main_menu.RS_setPoints(player, points);
}

// Gives the level that was chosen last in the menus.
void RS_frontendGetLastLevel(int *level, int *part)
{
    *level = current_frontend->last_level;
    *part = current_frontend->last_part;
}

// The time of the main menu, which the light of its background turns with.
float RS_frontendGetTime()
{
    return current_frontend->main_menu.RS_getTime();
}

// Starts a timer of the level with the time limit of its rules; for the scripts of the levels.
void RS_frontendStartTimeLimit(int timer)
{
    current_frontend->main_menu.RS_startTimeLimit(timer);
}

// Sets a number of the level to the target score of its rules; for the scripts of the levels.
void RS_frontendStartTargetScore(int counter)
{
    current_frontend->main_menu.RS_startTargetScore(counter);
}

// Returns whether the hangar comes between the menus and the level that was chosen in them.
int RS_frontendGetHangar(int *hangar)
{
    if (current_frontend->flags & FRONTEND_TO_HANGAR) {
        current_frontend->flags &= ~FRONTEND_TO_HANGAR;
        if (RS_buildHangar(current_frontend->last_level, hangar, 0) && !(current_frontend->flags & FRONTEND_SKIPS_HANGAR))
            return 1;
    }
    return 0;
}

// Constructor of the level that shows the menus.
LEVEL_frontend::LEVEL_frontend()
{
}

LEVEL_frontend::~LEVEL_frontend()
{
}

// Takes back what a menu has set up in its level, and ends the level.
void LEVEL_frontend::RS_free()
{
    if (part)
        RS_viewGet(0)->viewport->z_format = DEPTH_FINER_FAR_3;
    if (part == 0) {
        Renderer *renderer = main_renderer;
        RS_renderUnregisterPass(renderer, 0);
        RS_renderUnregisterPass(renderer, 2);
        RS_renderUnregisterPass(renderer, 3);
        RS_renderUnregisterPass(renderer, 4);
    }
    RS_playerManagerSetPaused(player_manager, 0);
    current_frontend->manager->RS_end();
    current_frontend->menu_level = 0;
    GAMElevel::RS_free();
}

// LEVEL_frontend::RS_getNextStep: what comes after a menu.
int LEVEL_frontend::RS_getNextStep()
{
    int next;

    switch (end_state) {
    case LEVEL_END_CHOSEN:
        next = NEXT_STEP_LEVEL;
        break;
    case LEVEL_END_2:
        next = NEXT_STEP_SAME_LEVEL;
        break;
    case LEVEL_END_WON:
    case LEVEL_END_LOST:
        next = NEXT_STEP_PART;
        break;
    case LEVEL_END_4:
        next = NEXT_STEP_RESTART;
        break;
    default:
        next = NEXT_STEP_LEVEL;
        RS_debugPrint("Dean you missed one case %d\n", end_state);
        break;
    }
    return next;
}

// Runs the menu that is on. When it is done, either the next menu comes, or this level ends.
void LEVEL_frontend::RS_update(float seconds, int is_paused)
{
    if (!is_paused) {
        current_frontend->manager->RS_update(seconds);
        GAMElevel::RS_update(seconds, 0);
        Frontend *frontend = current_frontend;
        if (frontend->flags & FRONTEND_DONE && !RS_gamehubWasEndRequested()) {
            if (frontend->RS_isLevelChosen()) {
                end_state = LEVEL_END_CHOSEN;
                current_frontend->last_level = frontend->level;
                current_frontend->last_part = frontend->level_part;
                if (!(current_frontend->flags & FRONTEND_REPLAYS_LEVEL))
                    current_frontend->flags |= FRONTEND_TO_HANGAR;
            } else {
                end_state = LEVEL_END_WON;
                current_frontend->last_level = 7;
                next_part = current_frontend->last_part = frontend->next_menu;
            }
            RS_gamehubRequestEnd((frontend->flags & FRONTEND_KEEPS_BRIGHTNESS) != 0);
        }
    }
}

// Moves the camera for the menu that is on. Those of the other parts are not moved here.
void LEVEL_frontend::RS_updateCameras(float)
{
    switch (part) {
    case 0:
        current_frontend->main_menu.RS_placeCamera();
        break;
    case 1:
    case 2:
        FElevelSelectAnimCamera::RS_getCamera()->RS_applyToViews();
        break;
    }
}

// Draws the main menu, as a pass of the renderer. After the last view it also ends the picture.
void RS_mainMenuDraw(int view, Viewport *viewport, ViewCamera *camera)
{
    frontend_level->RS_drawMainMenu(view, viewport, camera);
    if (main_renderer->RS_isLastView()) {
        RS_laserShotsDraw(1);
        PDLManager::RS_draw(0, 1);
        RS_debugTextStartFrame();
    }
}

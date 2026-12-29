// The classes FElevelSelect, FElevelSelectCampaign and FElevelSelectCoop.

class type_info;
#pragma implementation "FElevelSelect"
#pragma implementation "FElevelSelectCampaign"
#pragma implementation "FElevelSelectCoop"

#include "audio/audio.h"
#include "audio/events.h"
#include "audio/narrator.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/captions.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "math_asm.h"
#include "menus/level_select.h"
#include "menus/tween.h"
#include "movie/video.h"
#include "shading/tev.h"
#include "system/pad.h"
#include "weapons/laser.h"

// How long a direction has to be held until it counts again, in seconds: the first time, and each time after that.
struct RepeatTimes {
    float first;
    float next;
};

extern "C" {

void RS_levelSelectDrawGlow(int view, Viewport *viewport, ViewCamera *);
void RS_levelSelectDrawMedalsAndArrows(int, Viewport *viewport, ViewCamera *);
void RS_levelSelectDrawScene(int, Viewport *viewport, ViewCamera *camera);

}

// Makes everything that the menus with the levels for one and for two players share, and starts to fade it in.
void FElevelSelect::RS_init(const char *movie_name)
{
    active_level_select = this;
    can_buy = 0;
    went_back = 0;
    is_closed = 0;
    is_closing = 0;
    buy_state = BUY_NOT_ASKED;
    is_choosing_craft = 0;
    skips_hangar = 0;
    speech_delay = 4.0f;
    table_handle = -1;
    ring_handles[0] = -1;

    RS_levelSelectLoadButtons();
    controls = new MenuControls;
    RS_menuControlsInit(controls);
    light = new LightFade;
    RS_lightFadeSet(light, &briefing_first_ambient_color, &briefing_first_light_color, &briefing_first_light_angles);
    RS_lightFadeStart(light, &briefing_ambient_color, &briefing_light_color, &briefing_light_angles, 2.0f, 1.0f);
    video = RS_vidManagerOpen(movie_name, 0, 0, 0, VIDEO_LOOPED | VIDEO_WITHOUT_PICTURE_POOL, 10);

    projector = new FElevelSelectProjector;
    projector->RS_init(video);
    RS_tweenStart(projector, 0.0f, 1.0f, 0.75f, 1.5f);
    RS_makeMap();
    names = new LevelNames;
    RS_levelNamesInit(names);
    RS_tweenStart(names, 0.0f, 1.0f, 0.75f, 1.5f);
    help = new LevelSelectHelp;
    RS_levelSelectHelpInit(help);
    RS_tweenStart(help, 0.0f, 1.0f, 0.75f, 1.0f);
    price = new LevelPrice;
    RS_levelPriceInit(price);
    pilots = new FElevelSelectFade;
    RS_levelSelectPilotsInit(pilots);
    crafts = new FElevelSelectCrafts;
    crafts->RS_init();

    RS_tweenGoTo(&RS_getTable()->RS_tween(), 1.0f, 1.5f, 1.0f);
    for (int i = 0; i < ANIM_RING_COUNT; i++) {
        FElevelSelectAnimRing *ring = RS_getAnimRing(i);

        if (!ring)
            break;
        RS_tweenGoTo(&ring->RS_tween(), 1.0f, 1.5f, i * 0.1f + 1.0f);
    }
    RS_levelNamesShow(names, RS_getLevel(), projector->RS_getWays(0) & (WAY_LEFT | WAY_RIGHT), 1);
    can_buy = RS_levelPriceShow(price, RS_getLevel(), 1);

    RS_renderRegisterPass(main_renderer, 2, 0, RS_levelSelectDrawGlow);
    RS_renderRegisterPass(main_renderer, 3, 0, RS_levelSelectDrawScene);
    RS_renderRegisterPass(main_renderer, 4, 0, RS_levelSelectDrawMedalsAndArrows);
    RS_captionsInit(&caption_queue);
    RS_musicSetFrontendState(FRONTEND_MUSIC_NONE);
    RS_musicSetFrontendState(FRONTEND_MUSIC_MISSION_SELECT);
    RS_eventTurnOn("briefing_room_atmo");
}

// Removes everything that the menu with the levels has made.
void FElevelSelect::RS_end()
{
    RS_renderUnregisterPass(main_renderer, 4);
    RS_renderUnregisterPass(main_renderer, 3);
    RS_renderUnregisterPass(main_renderer, 2);
    RS_captionsFree(&caption_queue);
    crafts->RS_free();
    RS_levelSelectPilotsFree(pilots);
    RS_levelSelectHelpFree(help);
    RS_levelPriceFree(price);
    RS_levelNamesFree(names);
    if (projector) {
        FElevelSelectProjector__RS_free(projector);
        delete projector;
    }
    delete controls;
    delete light;
    delete names;
    delete help;
    delete price;
    delete pilots;
    delete crafts;
    RS_levelSelectFreeButtons();
    RS_eventTurnOff("briefing_room_atmo");
}

// Updates the menu with the levels for one frame. Returns whether it is over: then everything has faded out and the movie is closed.
int FElevelSelect::RS_update(float seconds)
{
    RS_menuControlsUpdate(controls, seconds);
    FElevelSelectAnimCamera::RS_getCamera()->RS_update();
    RS_control(seconds);
    RS_updateBuying(seconds);
    RS_lightFadeUpdate(light, seconds);
    RS_levelNamesUpdate(names, seconds);
    RS_levelSelectHelpUpdate(help, seconds);
    RS_levelPriceUpdate(price, seconds);
    RS_levelSelectPilotsUpdate(pilots, seconds);
    crafts->RS_update(seconds);
    if (RS_gamehubWasEndRequested() && !is_closing)
        RS_close();
    if (is_closing && RS_tweenGetValue(projector) <= 0.0f && video != -1) {
        FElevelSelectProjector__RS_forgetVideo(projector);
        RS_vidManagerClose(video);
        video = -1;
    }
    RS_captionsUpdate(&caption_queue, seconds);
    if (video != -1)
        RS_vidManagerUpdate(video, seconds);
    RS_vidManagerRemoveClosed();
    if (is_closing && !is_closed && RS_vidManagerIsEmpty() && RS_tweenGetValue(crafts) <= 0.0f) {
        is_closed = 1;
        return 1;
    }
    return 0;
}

// Does what the player wants in the menu with the levels: he goes to another level, chooses it and then looks at the crafts for it, or goes
// back. If he does nothing for a while, the narrator describes the level; the C-stick asks for that at once.
void FElevelSelect::RS_control(float seconds)
{
    if (is_closing)
        return;

    int columns;
    int rows;

    if (controls->direction == MENU_RIGHT)
        columns = 1;
    else
        columns = controls->direction == MENU_LEFT ? -1 : 0;
    if (controls->direction == MENU_DOWN)
        rows = 1;
    else
        rows = controls->direction == MENU_UP ? -1 : 0;

    int ways = projector->RS_getWays(1);

    columns = (columns >= 0 || ways & WAY_LEFT) && (columns <= 0 || ways & WAY_RIGHT) ? columns : 0;
    rows = (rows >= 0 || ways & WAY_UP) && (rows <= 0 || ways & WAY_DOWN) ? rows : 0;
    if (buy_state == BUY_NOT_ASKED && !is_choosing_craft) {
        if (RS_menuControlsBackPressed(controls)) {
            RS_eventPlay("frontend_back");
            went_back = 1;
            RS_close();
            return;
        }
    } else {
        rows = 0;
        columns = 0;
    }
    if ((columns || rows) && projector->RS_moveBy(columns, rows)) {
        RS_eventPlay("briefing_room_projection_change");
        RS_levelNamesShow(names, RS_getLevel(), projector->RS_getWays(1), 1);
        can_buy = RS_levelPriceShow(price, RS_getLevel(), 1);
        RS_speakDescription(-1);
        speech_delay = 2.7f;
    }
    if (buy_state == BUY_NOT_ASKED && !is_choosing_craft) {
        if (RS_menuControlsCStickMoved(controls)) {
            if (!RS_speechIsPlaying())
                speech_delay = seconds * 0.5f; // it is over in this frame
            else
                RS_eventPlay("frontend_no");
        }
        if (!RS_speechIsPlaying() && speech_delay > 0.0f) {
            speech_delay -= seconds;
            if (speech_delay <= 0.0f) {
                RS_speakDescription(RS_getLevel());
                speech_delay = 30.0f;
            }
        }
    }
    if (!can_buy && projector->RS_canPlayLevel(RS_getLevel())) {
        int is_done = 0;

        switch (is_choosing_craft) {
        case 0:
            if (RS_menuControlsChoosePressed(controls)) {
                if (crafts->RS_show(RS_getLevel())) {
                    RS_eventPlay("frontend_select");
                    RS_tweenGoTo(help, 0.0f, 0.5f, 0.0f);
                    RS_tweenGoTo(projector, 0.5f, 0.5f, 0.0f);
                    RS_levelNamesHideArrows(names, 1);
                    is_choosing_craft = 1;
                } else {
                    is_done = 1;
                }
            }
            break;
        case 1:
            if (RS_menuControlsChoosePressed(controls)) {
                is_done = 1;
            } else if (RS_menuControlsBackPressed(controls)) {
                RS_eventPlay("frontend_back");
                crafts->RS_fadeOut();
                RS_tweenGoTo(help, 1.0f, 0.5f, 0.0f);
                RS_tweenGoTo(projector, 1.0f, 0.5f, 0.0f);
                RS_levelNamesHideArrows(names, 0);
                is_choosing_craft = 0;
            }
            break;
        }
        if (is_done) {
            went_back = 0;
            RS_close();
            RS_eventPlay("frontend_yes");
            RS_musicKeepZone();
        }
    }
}

// Asks the player whether he wants to buy a bonus level, and buys it. "No" is chosen at first.
void FElevelSelect::RS_updateBuying(float)
{
    if (!can_buy) {
        buy_state = BUY_NOT_ASKED;
        return;
    }

    switch (buy_state) {
    case BUY_NOT_ASKED:
        if (RS_menuControlsBuyPressed(controls)) {
            RS_levelPriceAsk(price, 0);
            buy_state = BUY_NO;
        }
        break;
    case BUY_NO:
        if (controls->direction == MENU_LEFT) {
            RS_levelPriceAsk(price, 1);
            buy_state = BUY_YES;
            RS_eventPlay("briefing_room_projection_change");
        } else if (RS_menuControlsBuyPressed(controls) || RS_menuControlsBackPressed(controls)) {
            buy_state = BUY_NOT_ASKED;
            can_buy = RS_levelPriceShow(price, projector->RS_getLevel(1), 1);
            RS_eventPlay("briefing_room_projection_change");
        }
        break;
    case BUY_YES:
        if (controls->direction == MENU_RIGHT) {
            RS_levelPriceAsk(price, 0);
            buy_state = BUY_NO;
            break;
        }
        if (RS_menuControlsBackPressed(controls)) {
            buy_state = BUY_NOT_ASKED;
            can_buy = RS_levelPriceShow(price, projector->RS_getLevel(1), 1);
            RS_eventPlay("briefing_room_projection_change");
        }
        if (RS_menuControlsBuyPressed(controls)) {
            buy_state = BUY_NOT_ASKED;
            int points = current_saved_game.RS_getProfile().medal_points;

            points -= RS_levelGetPrice(projector->RS_getLevel(1));
            current_saved_game.RS_getProfile().medal_points = points;
            current_saved_game.is_changed = 1;
            current_saved_game.RS_unlockLevel(projector->RS_getLevel(1));
            can_buy = RS_levelPriceShow(price, projector->RS_getLevel(1), 1);
            RS_eventPlay("briefing_room_buy");
        }
        break;
    }
}

// The table of the briefing room. Its handle is looked up the first time.
FElevelSelectAnimTable *FElevelSelect::RS_getTable()
{
    if (table_handle == -1)
        table_handle = RS_recordObjectIterFirst(RS_l3dFromHandle(RS_l3dFindByClass(L3D_CLASS_LEVEL_SELECT_TABLE, 0)), 0);
    return dynamic_cast<FElevelSelectAnimTable *>(RS_handleToObject(table_handle));
}

// One of the rings that move in the briefing room, or 0. Their handles are looked up the first time.
FElevelSelectAnimRing *FElevelSelect::RS_getAnimRing(int ring)
{
    if (ring_handles[0] == -1) {
        unsigned int l3d_handle = RS_l3dFindByClass(L3D_CLASS_LEVEL_SELECT_RING, 0);
        int count = 0;

        do {
            L3Dobject *l3d_obj = RS_l3dFromHandle(l3d_handle);

            if (!l3d_obj)
                break;
            ring_handles[count++] = RS_recordObjectIterFirst(l3d_obj, 0);
            l3d_handle = RS_l3dFindByClass(L3D_CLASS_LEVEL_SELECT_RING, l3d_handle);
        } while (count < ANIM_RING_COUNT);
        for (; count < ANIM_RING_COUNT; count++)
            ring_handles[count] = -1;
    }
    if (ring_handles[ring] == -1)
        return 0;
    return dynamic_cast<FElevelSelectAnimRing *>(RS_handleToObject(ring_handles[ring]));
}

extern "C" {

// Makes the glow of the menu with the levels, before the scene is drawn: the rooms, the objects and the crafts are drawn once more, without their
// colors. RS_bloomEnd makes the glow of what they leave in the alpha of the picture. The crafts glow as much as they can be seen. Then all is black
// again for the scene. This starts when the light of the menu has come half of its way, and gets stronger from there.
void RS_levelSelectDrawGlow(int view, Viewport *viewport, ViewCamera *)
{
    if (active_level_select->light->position > 0.5f) {
        current_bloom->settings->color.a = (unsigned char)((active_level_select->light->position - 0.5f) * 111.0f * 2.0f);

        int pixel_format = viewport->pixel_format;

        RS_viewportSetPixelFormat(viewport, PIXELS_RGBA6_DEPTH_24);
        RS_viewportSetWritesColor(viewport, false);
        RS_viewportPush(viewport, 0, 0);
        RS_bloomBegin(viewport, 0, 0);
        RS_portalsDrawRooms(view);
        RS_objectDrawAllOfType(GRP_DRAW_IN_TGT_COMP, DRAW_NORMAL);
        RS_viewportSetWritesAlpha(viewport, true);

        bool has_fixed_alpha = viewport->RS_hasFixedAlpha();

        RS_viewportSetFixedAlpha(viewport, true, (unsigned char)(RS_tweenGetValue(active_level_select->crafts) * 255.0f));
        active_level_select->crafts->RS_draw(viewport);
        RS_viewportSetFixedAlpha(viewport, has_fixed_alpha, 255);
        RS_viewportSetWritesAlpha(viewport, false);
        RS_bloomEnd(viewport, 0);
        RS_viewportSetPixelFormat(viewport, pixel_format);
        RS_viewportSetWritesColor(viewport, true);
        RS_viewportPop(viewport);
        RS_viewportUseFlatProjection(viewport);
        RS_viewportFill(viewport, &glow_clear_color, 0, 1, 0);
        RS_viewportSetProjection(viewport);
    }
}

}

// Puts the levels for one player on the map of the projector. RS_start replaces it by the maps of the three rings.
void FElevelSelectCampaign::RS_makeMap()
{
    projector->RS_setMapSize(7, 5);
    projector->RS_setMapLevel(0, 2, LEVEL_NUMBER_TRAINING, 0);
    projector->RS_setMapLevel(1, 1, LEVEL_NUMBER_W_01_BAKURA, 0);
    projector->RS_setMapLevel(2, 1, LEVEL_NUMBER_W_02_EP2, 0);
    projector->RS_setMapLevel(3, 1, LEVEL_NUMBER_W_03_OMEGA3AND4, 0);
    projector->RS_setMapLevel(4, 1, LEVEL_NUMBER_W_04_OMEGA4, 0);
    projector->RS_setMapLevel(5, 1, LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS, 0);
    projector->RS_setMapLevel(1, 2, LEVEL_NUMBER_L_01_YAVIN, 0);
    projector->RS_setMapLevel(1, 3, LEVEL_NUMBER_L_02_DANTOOINE, 0);
    projector->RS_setMapLevel(2, 3, LEVEL_NUMBER_L_03_RALLTIIR, 0);
    projector->RS_setMapLevel(3, 3, LEVEL_NUMBER_L_04_RALLTIIR_PART2, 0);
    projector->RS_setMapLevel(4, 3, LEVEL_NUMBER_L_06_HOTH, 0);
    projector->RS_setMapLevel(5, 2, LEVEL_NUMBER_E_01_LUKE, 0);
    projector->RS_setMapLevel(6, 2, LEVEL_NUMBER_E_02_HAN, 0);
    projector->RS_setMapLevel(2, 2, LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE, 0);
    projector->RS_setMapLevel(1, 0, LEVEL_NUMBER_B_02_HOTH, 0);
    projector->RS_setMapLevel(2, 0, LEVEL_NUMBER_B_03_BESPIN, 0);
    projector->RS_setMapLevel(3, 4, LEVEL_NUMBER_B_04_DAGOBAH, 0);
    projector->RS_setMapLevel(5, 0, LEVEL_NUMBER_B_06_EXECUTOR, 0);
    projector->RS_showLevel(LEVEL_NUMBER_L_01_YAVIN);
}

// Starts the menu with the levels for one player. The levels are on the maps of three rings, a column or two on each.
void FElevelSelectCampaign::RS_start()
{
    int i;
    int level;
    int column;
    int row;

    level_mode.is_coop = 0;
    RS_init("/Rogue3/RSFrontendVideos.vid");
    // What is not used here: the projector in the middle, as each ring has its own, and the table, which stays as it is at first.
    FElevelSelectProjector__RS_free(projector);
    delete projector;
    RS_tweenGoTo(&RS_getTable()->RS_tween(), 0.0f, 0.0f, 0.0f);
    for (i = 0; i < MAP_RING_COUNT; i++) {
        FElevelSelectPrRing *new_ring = new FElevelSelectPrRing(15);

        new_ring->RS_init(video);
        map_ring_handles[i] = new_ring->handle;
    }

    FElevelSelectProjector *map = &RS_getRing(0)->RS_projector();

    map->RS_setMapSize(2, 8);
    map->RS_setMapLevel(1, 1, LEVEL_NUMBER_B_05_SARLACC_PIT, 7);
    map->RS_setMapLevel(1, 2, LEVEL_NUMBER_B_04_DAGOBAH, 18);
    map->RS_setMapLevel(1, 3, LEVEL_NUMBER_L_06_HOTH, 16);
    map->RS_setMapLevel(1, 4, LEVEL_NUMBER_L_04_RALLTIIR_PART2, 12);
    map->RS_setMapLevel(1, 5, LEVEL_NUMBER_L_03_RALLTIIR, 8);
    map->RS_setMapLevel(1, 6, LEVEL_NUMBER_L_02_DANTOOINE, 4);
    map->RS_setMapLevel(0, 3, LEVEL_NUMBER_B_02_HOTH, 10);
    FElevelSelectProjector__RS_showAt(map, 1, 6);

    map = &RS_getRing(1)->RS_projector();
    map->RS_setMapSize(1, 8);
    map->RS_setMapLevel(0, 0, LEVEL_NUMBER_B_07_ENDURANCE, 15);
    map->RS_setMapLevel(0, 1, LEVEL_NUMBER_B_06_EXECUTOR, 11);
    map->RS_setMapLevel(0, 2, LEVEL_NUMBER_E_02_HAN, 3);
    map->RS_setMapLevel(0, 3, LEVEL_NUMBER_E_01_LUKE, 2);
    map->RS_setMapLevel(0, 5, LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE, 6);
    map->RS_setMapLevel(0, 6, LEVEL_NUMBER_L_01_YAVIN, 0);
    map->RS_setMapLevel(0, 7, LEVEL_NUMBER_TRAINING, 19);
    FElevelSelectProjector__RS_showAt(map, 0, 6);

    map = &RS_getRing(2)->RS_projector();
    map->RS_setMapSize(2, 8);
    map->RS_setMapLevel(0, 2, LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS, 17);
    map->RS_setMapLevel(0, 3, LEVEL_NUMBER_W_04_OMEGA4, 13);
    map->RS_setMapLevel(0, 4, LEVEL_NUMBER_W_03_OMEGA3AND4, 9);
    map->RS_setMapLevel(0, 5, LEVEL_NUMBER_W_02_EP2, 5);
    map->RS_setMapLevel(0, 6, LEVEL_NUMBER_W_01_BAKURA, 1);
    map->RS_setMapLevel(1, 4, LEVEL_NUMBER_B_03_BESPIN, 14);
    FElevelSelectProjector__RS_showAt(map, 0, 6);

    // The level after the last one if he has won it, else that one.
    if (was_level_won) {
        switch (current_saved_game.profiles[current_saved_game.profile].campaign_level) {
        case LEVEL_NUMBER_L_01_YAVIN:
            level = LEVEL_NUMBER_L_02_DANTOOINE;
            break;
        case LEVEL_NUMBER_L_02_DANTOOINE:
            level = LEVEL_NUMBER_L_03_RALLTIIR;
            break;
        case LEVEL_NUMBER_L_03_RALLTIIR:
            level = LEVEL_NUMBER_L_04_RALLTIIR_PART2;
            break;
        case LEVEL_NUMBER_L_04_RALLTIIR_PART2:
            level = LEVEL_NUMBER_L_06_HOTH;
            break;
        case LEVEL_NUMBER_B_04_DAGOBAH:
            level = LEVEL_NUMBER_B_05_SARLACC_PIT;
            break;
        case LEVEL_NUMBER_W_01_BAKURA:
            level = LEVEL_NUMBER_W_02_EP2;
            break;
        case LEVEL_NUMBER_W_02_EP2:
            level = LEVEL_NUMBER_W_03_OMEGA3AND4;
            break;
        case LEVEL_NUMBER_W_03_OMEGA3AND4:
            level = LEVEL_NUMBER_W_04_OMEGA4;
            break;
        case LEVEL_NUMBER_W_04_OMEGA4:
            level = LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS;
            break;
        case LEVEL_NUMBER_L_06_HOTH:
            level = LEVEL_NUMBER_E_01_LUKE;
            break;
        case LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS:
            level = LEVEL_NUMBER_E_01_LUKE;
            break;
        case LEVEL_NUMBER_E_01_LUKE:
            level = LEVEL_NUMBER_E_02_HAN;
            break;
        case LEVEL_NUMBER_E_02_HAN:
            level = LEVEL_NUMBER_E_02_HAN;
            break;
        default:
            level = current_saved_game.profiles[current_saved_game.profile].campaign_level;
            break;
        }
    } else {
        level = current_saved_game.profiles[current_saved_game.profile].campaign_level;
        if (level == LEVEL_NUMBER_TRAINING)
            level = LEVEL_NUMBER_L_01_YAVIN;
    }
    if (level < 0)
        level = LEVEL_NUMBER_TRAINING;
    if (RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level)) {
        level = current_saved_game.profiles[current_saved_game.profile].campaign_level;
        if (RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level))
            level = LEVEL_NUMBER_L_01_YAVIN;
    }

    for (i = 0; i < MAP_RING_COUNT; i++) {
        if (RS_getRing(i)->RS_projector().RS_findLevel(level, &column, &row))
            break;
    }
    if (i < MAP_RING_COUNT) {
        ring = i;
        FElevelSelectProjector__RS_showAt(&RS_getRing(0)->RS_projector(), 1, (unsigned char)row);
        FElevelSelectProjector__RS_showAt(&RS_getRing(1)->RS_projector(), 0, (unsigned char)row);
        FElevelSelectProjector__RS_showAt(&RS_getRing(2)->RS_projector(), 0, (unsigned char)row);
        FElevelSelectProjector__RS_showAt(&RS_getRing(ring)->RS_projector(), (unsigned char)column, (unsigned char)row);
    } else {
        ring = 1;
    }
    chosen_ring = ring;
    turn = 1.0f;
    projector = RS_getRing(ring);

    int ways = RS_addRingWays(projector->RS_getWays(1));

    RS_levelNamesShow(names, RS_getRingLevel(), ways, 1);
    can_buy = RS_levelPriceShow(price, RS_getRingLevel(), 1);
    RS_tweenStart(&tween, 0.0f, 1.0f, 2.0f, 0.75f);
}

// Updates the menu with the levels for one player for one frame. Seen from the camera, the three rings stand behind the middle of the room, 40 degrees apart. When
// another one is chosen, that one comes nearer and grows, and the last one goes back and shrinks. At first all three come down from above. Returns whether the menu
// is over.
int FElevelSelectCampaign::RS_update(float seconds)
{
    int i;

    if (is_closing && RS_tweenGetValue(projector) <= 0.0f && video != -1) {
        for (i = 0; i < MAP_RING_COUNT; i++)
            RS_getRing(i)->RS_forgetVideo();
    }

    int is_done = FElevelSelect::RS_update(seconds);

    RS_tweenUpdate(&tween, seconds);
    if (turn < 1.0f) {
        turn += seconds * 2.0f;
        if (turn >= 1.0f) {
            ring = chosen_ring;
            projector = RS_getRing(ring);
        }
    }

    FElevelSelectAnimCamera *camera = FElevelSelectAnimCamera::RS_getCamera();
    Vec3 end;
    Vec3 forward;
    Vec3 start;
    Transform transform;
    LightAngles angles;

    // The way from the middle of the room to the camera.
    start.RS_clear();
    PSMTXMultVec(&end, camera->camera_matrix, &start);
    forward.RS_setDifference(end, start);
    forward.u.values[1] = 0.0f;
    RS_transformReset(&transform);
    if (RS_vec3Normalize(&forward) != 0.0f) {
        transform.rotation[2] = forward;
        RS_transformStraighten(&transform);
    }
    transform.position.u.values[1] = (1.0f - RS_sin(RS_tweenGetValue(&tween) * (3.14159265f / 2.0f))) * 4.0f + 1.5f;
    // The light turns with the camera.
    angles.x = current_game->light_angles.x;
    angles.y = RS_toDegrees(RS_acos(transform.rotation[2].u.values[2]));
    if (transform.rotation[2].u.values[0] > 0.0f)
        angles.y = -angles.y;
    angles.y = -120.0f - angles.y;

    float progress = (1.0f - RS_cos(turn * 3.14159265f)) * 0.5f;

    float left_angle = 40.0f; // of the left ring

    for (i = 0; i < MAP_RING_COUNT; i++) {
        float nearness = i - (ring + (chosen_ring - ring) * progress); // first how far it is from the front

        if (RS_abs(nearness) >= 1.0f)
            nearness = 1.0f;
        nearness = 1.0f - RS_abs(nearness);

        FElevelSelectPrRing *map_ring = RS_getRing(i);
        Transform &place = map_ring->RS_changeTransform();

        place = transform;
        RS_mtxRotateLocalAxisDeg(&place, 1, i * -40.0f + left_angle);
        place.position.RS_addScaled(place.rotation[2], -3.0f + nearness);
        place.scale = nearness * 0.5f + 0.75f;
        map_ring->RS_applyTransform();
        if (!is_closing)
            RS_tweenGoTo(&map_ring->RS_projector(), nearness * 0.5f + 0.5f, 0.0f, 0.0f);
        map_ring->RS_setLightDirection(angles.x, angles.y);
        RS_modelInstanceForgetSphere(map_ring->model_handle);
    }
    return is_done;
}

// Does what the player wants in the menu with the levels for one player: he goes to another level, on the same ring or on the next one,
// chooses it and then looks at the crafts for it, or goes back. With L and R held, A starts the level at once, without the crafts and the hangar. If he does
// nothing for a while, the narrator describes the level; the C-stick asks for that at once.
void FElevelSelectCampaign::RS_control(float seconds)
{
    if (is_closing)
        return;

    int columns;
    int rows;

    if (controls->direction == MENU_RIGHT)
        columns = 1;
    else
        columns = controls->direction == MENU_LEFT ? -1 : 0;
    if (controls->direction == MENU_DOWN)
        rows = 1;
    else
        rows = controls->direction == MENU_UP ? -1 : 0;

    if (buy_state == BUY_NOT_ASKED && !is_choosing_craft) {
        if (RS_menuControlsBackPressed(controls)) {
            went_back = 1;
            RS_close();
            RS_eventPlay("frontend_back");
            return;
        }
    } else {
        rows = 0;
        columns = 0;
    }

    int ways = RS_getRing(chosen_ring)->RS_projector().RS_getWays(1);

    if (columns || rows) {
        int can_move = 0;
        int can_turn = 0;

        if (columns < 0) {
            if (ways & WAY_LEFT) {
                can_move = 1;
            } else if (chosen_ring > 0) {
                int level = RS_getRing(chosen_ring - 1)->RS_projector().RS_getLevel(1);

                if (level >= 0 && RS_getRing(chosen_ring - 1)->RS_projector().RS_canGoToLevel(level))
                    can_turn = 1;
            }
        }
        if (columns > 0) {
            if (ways & WAY_RIGHT) {
                can_move = 1;
            } else if (chosen_ring < MAP_RING_COUNT - 1) {
                int level = RS_getRing(chosen_ring + 1)->RS_projector().RS_getLevel(1);

                if (level >= 0 && RS_getRing(chosen_ring + 1)->RS_projector().RS_canGoToLevel(level))
                    can_turn = 1;
            }
        }
        if (rows < 0 && ways & WAY_UP)
            can_move = 1;
        if (rows > 0 && ways & WAY_DOWN)
            can_move = 1;

        if (can_move) {
            if (rows) {
                int column;
                int row;

                RS_getRing(chosen_ring)->RS_projector().RS_getPlace(&column, &row, 1);
                for (int i = 0; i < MAP_RING_COUNT; i++)
                    RS_getRing(i)->RS_projector().RS_moveTo(-1, row + rows);
            } else {
                projector->RS_moveBy(columns, 0);
            }
            ways = RS_addRingWays(projector->RS_getWays(1));
            RS_levelNamesShow(names, RS_getRingLevel(), ways, chosen_ring);
            can_buy = RS_levelPriceShow(price, RS_getRingLevel(), chosen_ring);
            RS_describe(-1);
            speech_delay = 2.7f;
            RS_eventPlay("briefing_room_projection_change");
        } else if (can_turn) {
            int next_ring = chosen_ring + columns;

            RS_eventPlay("briefing_room_projection_change");
            ring = chosen_ring;
            chosen_ring = next_ring;
            turn = 0.0f;
            ways = RS_addRingWays(RS_getRing(next_ring)->RS_projector().RS_getWays(1));
            RS_levelNamesShow(names, RS_getRingLevel(), ways, chosen_ring);
            can_buy = RS_levelPriceShow(price, RS_getRingLevel(), chosen_ring);
            RS_describe(-1);
            speech_delay = 2.7f;
        }
    }

    if (buy_state == BUY_NOT_ASKED && !is_choosing_craft) {
        if (RS_menuControlsCStickMoved(controls)) {
            if (!RS_speechIsPlaying())
                speech_delay = seconds * 0.5f; // it is over in this frame
            else
                RS_eventPlay("frontend_no");
        }
        if (!RS_speechIsPlaying() && speech_delay > 0.0f) {
            speech_delay -= seconds;
            if (speech_delay <= 0.0f) {
                RS_describe(RS_getRingLevel());
                speech_delay = 30.0f;
            }
        }
    }

    if (!can_buy && projector->RS_canPlayLevel(RS_getRingLevel())) {
        int is_done = 0;

        switch (is_choosing_craft) {
        case 0:
            if (RS_menuControlsChoosePressed(controls)) {
                if (RS_menuControlsBothTriggersHeld(controls)) {
                    skips_hangar = 1;
                    is_done = 1;
                } else if (crafts->RS_show(RS_getRingLevel())) {
                    RS_eventPlay("frontend_select");
                    RS_tweenGoTo(help, 0.0f, 0.5f, 0.0f);
                    RS_tweenGoTo(projector, 0.5f, 0.5f, 0.0f);
                    RS_levelNamesHideArrows(names, 1);
                    is_choosing_craft = 1;
                } else {
                    is_done = 1;
                }
            }
            break;
        case 1:
            if (RS_menuControlsChoosePressed(controls)) {
                is_done = 1;
            } else if (RS_menuControlsBackPressed(controls)) {
                RS_eventPlay("frontend_back");
                crafts->RS_fadeOut();
                RS_tweenGoTo(help, 1.0f, 0.5f, 0.0f);
                RS_tweenGoTo(projector, 1.0f, 0.5f, 0.0f);
                RS_levelNamesHideArrows(names, 0);
                is_choosing_craft = 0;
            }
            break;
        }
        if (is_done) {
            RS_eventPlay("frontend_yes");
            RS_musicKeepZone();
            went_back = 0;
            RS_close();
        }
    }
}

// Starts to close the menu with the levels for one player: everything fades out, with the three rings.
void FElevelSelectCampaign::RS_close()
{
    RS_fadeOut();
    for (int i = 0; i < MAP_RING_COUNT; i++)
        RS_tweenGoTo(&RS_getRing(i)->RS_projector(), 0.0f, 0.5f, 0.0f);
}

// Draws the rings with their projectors, and then the crafts, in the menu for one player. The ring in front comes last. For the depth see FElevelSelect::RS_draw.
void FElevelSelectCampaign::RS_draw(Viewport *viewport, ViewCamera *camera)
{
    RS_viewportPushProjection(viewport, camera->projection, 0, 1);
    RS_viewportSetDepthRange(viewport, 0.0f, 0.1f);
    for (int i = 0; i < MAP_RING_COUNT; i++) {
        RS_getPrRing(map_ring_handles[(ring + i + 1) % MAP_RING_COUNT])->RS_draw(DRAW_NORMAL);
        RS_getPrRing(map_ring_handles[(ring + i + 1) % MAP_RING_COUNT])->RS_projector().RS_draw();
    }
    RS_viewportSetDepthRange(viewport, 0.0f, 1.0f);
    RS_viewportPopProjection(viewport, 1);
    crafts->RS_draw(viewport);
}

// Puts the levels for two players on the map of the projector, and shows the one that they will probably play next: the level after the last
// one if they have won a mission, else the last one. If it is still locked, the last one; if that is locked too, the first level.
void FElevelSelectCoop::RS_makeMap()
{
    int level;

    projector->RS_setMapSize(10, 2);
    projector->RS_setMapLevel(0, 1, LEVEL_NUMBER_COOP_01_DS1, 1);
    projector->RS_setMapLevel(1, 1, LEVEL_NUMBER_COOP_02_ISON, 2);
    projector->RS_setMapLevel(2, 1, LEVEL_NUMBER_COOP_03_HOTH, 3);
    projector->RS_setMapLevel(3, 1, LEVEL_NUMBER_COOP_04_MAW, 4);
    projector->RS_setMapLevel(4, 1, LEVEL_NUMBER_COOP_05_RAZOR, 5);
    projector->RS_setMapLevel(5, 1, LEVEL_NUMBER_COOP_06_KOTHLIS, 6);
    projector->RS_setMapLevel(6, 1, LEVEL_NUMBER_COOP_07_ACADEMY, 7);
    projector->RS_setMapLevel(7, 1, LEVEL_NUMBER_COOP_08_BESPIN, 8);
    projector->RS_setMapLevel(8, 1, LEVEL_NUMBER_COOP_09_ENDOR, 9);
    projector->RS_setMapLevel(9, 1, LEVEL_NUMBER_COOP_10_DS2, 10);
    projector->RS_setMapLevel(0, 0, LEVEL_NUMBER_COOP_11_FALCON_GUNNER, 11);
    projector->RS_setMapLevel(3, 0, LEVEL_NUMBER_COOP_12_ASTEROIDS, 12);
    projector->RS_setMapLevel(9, 0, LEVEL_NUMBER_COOP_15_ENDURANCE, 15);

    level = RS_getStartLevel();
    if (level < 0)
        level = LEVEL_NUMBER_COOP_01_DS1;
    if (RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level)) {
        level = current_saved_game.profiles[current_saved_game.profile].coop_level;
        if (RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level))
            level = LEVEL_NUMBER_COOP_01_DS1;
    }
    projector->RS_showLevel(level);
}

// Updates the controls of the menu with the levels for one frame. A direction counts when it begins to be held, and then again every half
// second. The cross and the stick count the same; up and down go before left and right. Two opposite directions count as none.
void RS_menuControlsUpdate(MenuControls *controls, float seconds)
{
    const RepeatTimes times = { 0.5f, 0.5f };
    int direction = 0;
    float x;
    float y;

    RS_padGetAxis(controls->controller, &x, PAD_STICK_X);
    RS_padGetAxis(controls->controller, &y, PAD_STICK_Y);
    if (x < -0.4f || RS_padGet(controls->controller)->buttons & PAD_BUTTON_LEFT)
        direction = MENU_LEFT;
    if (x > 0.4f || RS_padGet(controls->controller)->buttons & PAD_BUTTON_RIGHT)
        direction = direction == MENU_LEFT ? 0 : MENU_RIGHT;
    if (y < -0.4f || RS_padGet(controls->controller)->buttons & PAD_BUTTON_UP)
        direction = MENU_UP;
    if (y > 0.4f || RS_padGet(controls->controller)->buttons & PAD_BUTTON_DOWN)
        direction = direction == MENU_UP ? 0 : MENU_DOWN;
    if (direction != controls->held_direction) {
        controls->held_direction = direction;
        controls->repeat_time = times.first;
        controls->direction = direction;
    } else if (direction) {
        controls->repeat_time -= seconds;
        if (controls->repeat_time <= 0.0f) {
            controls->repeat_time = times.next;
            controls->direction = direction;
        } else {
            controls->direction = 0;
        }
    }
    if (RS_menuControlsAreOff(controls))
        controls->direction = 0;
}

// The names of the levels in the menu with the levels are not needed any more: their pictures and texts free themselves.
LevelNames::~LevelNames()
{
}

// The names of the levels in the menu with the levels. RS_levelNamesInit gives them their first values.
LevelNames::LevelNames()
{
}

// The menu in which a level is chosen. RS_init gives it its first values.
FElevelSelect::FElevelSelect()
{
}

// The menu in which a level is chosen is not needed any more. RS_end has removed what it had.
FElevelSelect::~FElevelSelect()
{
}

// What the player has chosen in the menu with the levels: a level and its part, which is always 0. Returns 0 if he went back.
int FElevelSelect::RS_getChoice(int &level, int &level_part)
{
    if (went_back != 0) {
        level = LEVEL_NUMBER_FRONTEND;
        level_part = 0;
        return 0;
    }
    level = RS_getLevel();
    level_part = 0;
    return 1;
}

// The level that the menu shows.
int FElevelSelect::RS_getLevel()
{
    return projector->RS_getLevel(1);
}

// Lets the narrator describe a level, and returns whether he has something to say. What he said before stops, also if there is no such level (-1).
int FElevelSelect::RS_speakDescription(int level)
{
    const char *speech = RS_getSpeech(level);

    RS_speechQueueClear();
    RS_speechStop();
    if (speech) {
        RS_speechQueueAdd(speech, SND_PAN_CENTER, 0, 255, 0.0f);
        return 1;
    }
    return 0;
}

// The name of the sound in which the narrator describes a level, or 0.
const char *FElevelSelect::RS_getSpeech(int level)
{
    const struct {
        int level;
        const char *name;
    } speeches[] = {
        { LEVEL_NUMBER_TRAINING, "NAR11002" },
        { LEVEL_NUMBER_L_01_YAVIN, "NARL1001" },
        { LEVEL_NUMBER_E_01_LUKE, "NARE1007" },
        { LEVEL_NUMBER_E_02_HAN, "NARE1010" },
        { LEVEL_NUMBER_L_02_DANTOOINE, "NARL2002" },
        { LEVEL_NUMBER_L_03_RALLTIIR, "NARL3010" },
        { LEVEL_NUMBER_L_04_RALLTIIR_PART2, "NARL3002" },
        { LEVEL_NUMBER_L_06_HOTH, "NARL6001" },
        { LEVEL_NUMBER_W_01_BAKURA, "NARW1002" },
        { LEVEL_NUMBER_W_02_EP2, "NARW2005" },
        { LEVEL_NUMBER_W_03_OMEGA3AND4, "NARW3001" },
        { LEVEL_NUMBER_W_04_OMEGA4, "NARW4002" },
        { LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS, "NARW5002" },
        { LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE, "NARED002" },
        { LEVEL_NUMBER_B_02_HOTH, "NARBH003" },
        { LEVEL_NUMBER_B_03_BESPIN, "NAREB009" },
        { LEVEL_NUMBER_B_04_DAGOBAH, "NARBD002" },
        { LEVEL_NUMBER_B_05_SARLACC_PIT, "NARBS003" },
        { LEVEL_NUMBER_B_06_EXECUTOR, "NARBE001" },
        { LEVEL_NUMBER_B_07_ENDURANCE, "NARBT014" },
        { LEVEL_NUMBER_COOP_01_DS1, "NAR01001" },
        { LEVEL_NUMBER_COOP_02_ISON, "NAR02001" },
        { LEVEL_NUMBER_COOP_03_HOTH, "NAR03001" },
        { LEVEL_NUMBER_COOP_04_MAW, "NAR04001" },
        { LEVEL_NUMBER_COOP_05_RAZOR, "NAR05001" },
        { LEVEL_NUMBER_COOP_06_KOTHLIS, "NAR06002" },
        { LEVEL_NUMBER_COOP_07_ACADEMY, "NAR07004" },
        { LEVEL_NUMBER_COOP_08_BESPIN, "NAR18013" },
        { LEVEL_NUMBER_COOP_09_ENDOR, "NAR09001" },
        { LEVEL_NUMBER_COOP_10_DS2, "NAR10003" },
        { LEVEL_NUMBER_COOP_11_FALCON_GUNNER, "NAR14001" },
        { LEVEL_NUMBER_COOP_12_ASTEROIDS, "NAR18012" },
        { LEVEL_NUMBER_COOP_15_ENDURANCE, "NAR12020" },
        { LEVEL_NUMBER_COUNT, 0 },
    };

    for (int i = 0; speeches[i].name; i++) {
        if (speeches[i].level == level)
            return speeches[i].name;
    }
    return 0;
}

// Starts to close the menu with the levels: everything fades out.
void FElevelSelect::RS_close()
{
    if (!is_closing) {
        is_closing = 1;
        RS_tweenGoTo(projector, 0.0f, 0.5f, 0.0f);
        RS_tweenGoTo(&RS_getTable()->RS_tween(), 0.0f, 1.0f, 0.0f);
        RS_tweenGoTo(crafts, 0.0f, 0.5f, 0.0f);
        RS_timeOfDayInit();
    }
}

extern "C" {

// Draws the projector and the crafts of the menu with the levels. The renderer calls it for each view.
void RS_levelSelectDrawScene(int, Viewport *viewport, ViewCamera *camera)
{
    active_level_select->RS_draw(viewport, camera);
}

// Draws the medals and the arrows of the menu with the levels. The renderer calls it for each view.
void RS_levelSelectDrawMedalsAndArrows(int, Viewport *viewport, ViewCamera *)
{
    RS_levelNamesDrawMedalsAndArrows(active_level_select->names, viewport);
}

}

// Draws the projector and then the crafts of the menu with the levels. The projector only gets the first tenth of the depths, so that the room doesn't hide it.
// The crafts are drawn without looking at the depth.
void FElevelSelect::RS_draw(Viewport *viewport, ViewCamera *camera)
{
    RS_viewportPushProjection(viewport, camera->projection, 0, 1);
    RS_viewportSetDepthRange(viewport, 0.0f, 0.1f);
    projector->RS_draw();
    RS_viewportSetDepthRange(viewport, 0.0f, 1.0f);
    RS_viewportPopProjection(viewport, 1);
    crafts->RS_draw(viewport);
}

// Closes the menu with the levels for one player. Its projector belongs to one of the rings, so it is not deleted here.
void FElevelSelectCampaign::RS_end()
{
    projector = 0;
    FElevelSelect::RS_end();
}

// One of the rings in the menu for one player.
FElevelSelectPrRing *FElevelSelectCampaign::RS_getRing(int ring)
{
    R3Object *object = RS_handleToObject(map_ring_handles[ring]);

    if (object)
        return (FElevelSelectPrRing *)object;
    return 0;
}

// The level that the chosen ring shows in the menu for one player.
int FElevelSelectCampaign::RS_getRingLevel()
{
    return RS_getPrRing(map_ring_handles[chosen_ring])->RS_projector().RS_getLevel(1);
}

// Starts the menu with the levels for two players.
void FElevelSelectCoop::RS_start()
{
    level_mode.is_coop = 1;
    RS_init("/Rogue3/coopLevel.vid");
}

// Updates the menu with the levels for two players for one frame. Returns whether something was chosen.
int FElevelSelectCoop::RS_update(float seconds)
{
    projector->RS_update(seconds);
    return FElevelSelect::RS_update(seconds);
}

// Lets a number of the menus change from one value to another.
void RS_tweenStart(FElevelSelectFade *tween, float from, float to, float duration, float delay)
{
    tween->from = tween->to = from;
    tween->position = 0.0f;
    RS_tweenGoTo(tween, to, duration, delay);
}

// Lets a number of the menus change from the value that it has now to another one.
void RS_tweenGoTo(FElevelSelectFade *tween, float to, float duration, float delay)
{
    tween->from = RS_tweenGetValue(tween);
    tween->to = to;
    tween->position = 0.0f;
    tween->speed = 1.0f / duration;
    tween->delay = delay;
}

// Moves a number towards its last value for one frame, once its delay is over.
void RS_tweenUpdate(FElevelSelectFade *tween, float seconds)
{
    tween->delay -= seconds;
    if (tween->delay < 0.0f) { // below 0 it is the time that is left for moving
        tween->position = RS_min(tween->position - tween->speed * tween->delay, 1.0f);
        tween->delay = 0.0f;
    }
}

// The value that a number of the menus has now.
float RS_tweenGetValue(const FElevelSelectFade *tween)
{
    return tween->from + (tween->to - tween->from) * tween->position;
}

// Sets the light of the menus' 3D scene at once. ambient_color: the light that comes from everywhere; light_color and angles: the one with a direction.
void RS_lightFadeSet(LightFade *fade, const Color *ambient_color, const Color *light_color, const LightAngles *angles)
{
    for (unsigned int i = 0; i < 2; i++) {
        fade->ambient_colors[i] = *ambient_color;
        fade->light_colors[i] = *light_color;
        fade->angles[i] = *angles;
    }
    fade->position = 1.0f;
    fade->speed = 0.0f;
    fade->delay = 0.0f;
    current_game->uses_ambient_color = 1;
    RS_lightFadeGetValues(fade, &current_game->ambient_color, &current_game->light_color, &current_game->light_angles);
}

// Starts to change the light of the menus' 3D scene from what it is now.
void RS_lightFadeStart(LightFade *fade, const Color *ambient_color, const Color *light_color, const LightAngles *angles, float duration, float delay)
{
    RS_lightFadeGetValues(fade, &fade->ambient_colors[0], &fade->light_colors[0], &fade->angles[0]);
    fade->ambient_colors[1] = *ambient_color;
    fade->light_colors[1] = *light_color;
    fade->angles[1] = *angles;
    fade->position = 0.0f;
    fade->speed = 1.0f / duration;
    fade->delay = delay;
}

// Fades the light of the menus' 3D scene for one frame, once its delay is over.
void RS_lightFadeUpdate(LightFade *fade, float seconds)
{
    fade->delay -= seconds;
    if (fade->delay < 0.0f) {
        fade->position = RS_min(fade->position - fade->speed * fade->delay, 1.0f);
        fade->delay = 0.0f;
    }
    RS_lightFadeGetValues(fade, &current_game->ambient_color, &current_game->light_color, &current_game->light_angles);
}

// Mixes the light of the menus' 3D scene from the two that it changes between.
void RS_lightFadeGetValues(const LightFade *fade, Color *ambient_color, Color *light_color, LightAngles *angles)
{
    float rest = 1.0f - fade->position;

    RS_colorLerp(ambient_color, &fade->ambient_colors[1], &fade->ambient_colors[0], fade->position);
    RS_colorLerp(light_color, &fade->light_colors[1], &fade->light_colors[0], fade->position);
    // BUG: the angles are exchanged here, compared with the colors. So the light jumps to the new ones at the start of a fade
    // and comes back to the old ones. The two pairs that the game uses are the same.
    angles->x = fade->angles[0].x * fade->position + fade->angles[1].x * rest;
    angles->y = fade->angles[0].y * fade->position + fade->angles[1].y * rest;
}

// Sets up the controls of the menu with the levels, for the first controller.
void RS_menuControlsInit(MenuControls *controls)
{
    controls->controller = 0;
    controls->held_direction = 0;
    controls->direction = 0;
    controls->repeat_time = 0.0f;
    controls->is_c_stick_held = 0;
}

// Whether the button A was pressed in this frame, in the menu with the levels.
bool RS_menuControlsBuyPressed(MenuControls *controls)
{
    if (RS_menuControlsAreOff(controls))
        return false;
    return RS_padGet(controls->controller)->new_buttons & PAD_BUTTON_A;
}

// Whether the button B was pressed in this frame, in the menu with the levels.
bool RS_menuControlsBackPressed(MenuControls *controls)
{
    if (RS_menuControlsAreOff(controls))
        return false;
    return RS_padGet(controls->controller)->new_buttons & PAD_BUTTON_B;
}

// Whether the button A was pressed in this frame, in the menu with the levels.
bool RS_menuControlsChoosePressed(MenuControls *controls)
{
    if (RS_menuControlsAreOff(controls))
        return false;
    return RS_padGet(controls->controller)->new_buttons & PAD_BUTTON_A;
}

// Whether the triggers L and R are both down, in the menu with the levels.
bool RS_menuControlsBothTriggersHeld(MenuControls *controls)
{
    if (RS_menuControlsAreOff(controls))
        return false;
    return RS_padGet(controls->controller)->buttons & PAD_TRIGGER_L && RS_padGet(controls->controller)->buttons & PAD_TRIGGER_R;
}

// Whether the C-stick has just been moved to its edge, in the menu with the levels.
bool RS_menuControlsCStickMoved(MenuControls *controls)
{
    float x;
    float y;

    RS_padGetAxis(controls->controller, &x, PAD_C_STICK_X);
    RS_padGetAxis(controls->controller, &y, PAD_C_STICK_Y);
    if (RS_abs(x) > RS_abs(y) ? RS_abs(x) >= 0.75f : RS_abs(y) >= 0.75f) {
        if (!controls->is_c_stick_held) {
            controls->is_c_stick_held = 1;
            return !RS_menuControlsAreOff(controls);
        }
    } else {
        controls->is_c_stick_held = 0;
    }
    return false;
}

// Always false: nothing turns the controls of the menu off.
bool RS_menuControlsAreOff(MenuControls *)
{
    return false;
}

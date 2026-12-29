#include "arcade/arcade.h"
#include "audio/audio.h"
#include "audio/events.h"
#include "audio/narrator.h"
#include "cutscene/cutscene.h"
#include "data/texture_streamer.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/pause_memory.h"
#include "levels/level.h"
#include "main/game_state.h"
#include "main/license_screen.h"
#include "main/message_box.h"
#include "main/saved_game.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "shading/layered_fog.h"
#include "shading/movie_screen.h"
#include "shading/scattering.h"
#include "shading/tev.h"
#include "shading/text_images.h"
#include "shading/texts.h"
#include "stdlib.h"
#include "system/memory_heap.h"
#include "system/pad.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// For each PauseScreen::model_color: the wide lines have a color between the first two, the narrow ones the third.
static const Color line_colors[3][3] = {
    {{80, 80, 255, 255}, {10, 10, 100, 255}, {210, 210, 250, 255}},
    {{255, 143, 32, 255}, {233, 164, 32, 255}, {250, 210, 210, 255}},
    {{80, 255, 80, 255}, {10, 100, 10, 255}, {210, 250, 210, 255}},
};

// The pause screen, also used for the movies that a script shows. Only its two marks for objectives have a constructor.
PauseScreen pause_screen;

// Shows one of the texts of the pause screen's menus.
TextImage *RS_pauseShowItem(int item)
{
    if (!pause_items[item].image) {
        char name[256];

        RS_gsysStrcpy(name, "PauseMenu/");
        RS_gsysStrcat(name, pause_items[item].name);

        TextImage *image = RS_textImageCreateAt(RS_textFind(name), pause_items[item].x, pause_items[item].y, TEXT_IMAGE_CENTER);

        pause_items[item].image = image;
        RS_textImageSetColor(image, 0, pause_items[item].color->r, pause_items[item].color->g, pause_items[item].color->b,
            pause_items[item].color->a);
        RS_textImageSetShadow(image, 1, 3.0f, 2.0f, 0.5f);
    }
    return pause_items[item].image;
}

inline int RS_isSettingOff(int setting) { return (current_saved_game.settings & setting) == 0; }

// Which of the texts of a line of the pause screen's menu is shown now: 0 is the first one.
int RS_pauseGetShownItem(int line)
{
    switch (pause_screen.menu[line].items[0]) {
    case PAUSE_ITEM_RUMBLE_ON:
        return RS_isSettingOff(GAME_SETTING_RUMBLE);
    case PAUSE_ITEM_COCKPIT_ON:
        return RS_isSettingOff(GAME_SETTING_COCKPIT);
    case PAUSE_ITEM_ENEMY_CAMERA_ON:
        return RS_isSettingOff(GAME_SETTING_ENEMY_CAMERA);
    case PAUSE_ITEM_AUTO_ROLL_ON:
        return RS_isSettingOff(GAME_SETTING_AUTO_ROLL);
    case PAUSE_ITEM_AUTO_LEVEL_ON:
        return RS_isSettingOff(GAME_SETTING_AUTO_LEVEL);
    case PAUSE_ITEM_CROSSHAIR_ON:
        return RS_isSettingOff(GAME_SETTING_CROSSHAIR);
    case PAUSE_ITEM_MONO:
    case PAUSE_ITEM_ARCADE_MONO:
        switch (current_saved_game.sound.is_stereo) {
        case 0:
            return 0;
        case 1:
            return 1;
        }
        break;
    case PAUSE_ITEM_ABORT:
    case PAUSE_ITEM_SURE_ABORT:
        if (current_game->flags & GAME_IS_ARCADE)
            return 2;
        return RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_TRAINING;
    }
    return 0;
}

// Changes the setting that a line of the pause screen's menu stands for, if it is one that is on or off. Returns whether it is.
int RS_pauseToggleSetting(int line, int)
{
    switch (pause_screen.menu[line].items[0]) {
    case PAUSE_ITEM_RUMBLE_ON: {
        bool is_on = current_saved_game.settings & GAME_SETTING_RUMBLE;
        RS_saveSetGameSetting(&current_saved_game, !is_on, GAME_SETTING_RUMBLE);
        return 1;
    }
    case PAUSE_ITEM_COCKPIT_ON: {
        bool is_on = current_saved_game.settings & GAME_SETTING_COCKPIT;
        RS_saveSetGameSetting(&current_saved_game, !is_on, GAME_SETTING_COCKPIT);
        return 1;
    }
    case PAUSE_ITEM_ENEMY_CAMERA_ON: {
        bool is_on = current_saved_game.settings & GAME_SETTING_ENEMY_CAMERA;
        RS_saveSetGameSetting(&current_saved_game, !is_on, GAME_SETTING_ENEMY_CAMERA);
        return 1;
    }
    case PAUSE_ITEM_AUTO_ROLL_ON: {
        bool is_on = current_saved_game.settings & GAME_SETTING_AUTO_ROLL;
        RS_saveSetGameSetting(&current_saved_game, !is_on, GAME_SETTING_AUTO_ROLL);
        return 1;
    }
    case PAUSE_ITEM_AUTO_LEVEL_ON: {
        bool is_on = current_saved_game.settings & GAME_SETTING_AUTO_LEVEL;
        RS_saveSetGameSetting(&current_saved_game, !is_on, GAME_SETTING_AUTO_LEVEL);
        return 1;
    }
    case PAUSE_ITEM_CROSSHAIR_ON: {
        bool is_on = current_saved_game.settings & GAME_SETTING_CROSSHAIR;
        RS_saveSetGameSetting(&current_saved_game, !is_on, GAME_SETTING_CROSSHAIR);
        return 1;
    }
    case PAUSE_ITEM_MONO:
    case PAUSE_ITEM_ARCADE_MONO: {
        if (!current_saved_game.sound.is_stereo) {
            RS_saveSetStereo(&current_saved_game, 1);
            return 1;
        }
        RS_saveSetStereo(&current_saved_game, 0);
        return 1;
    }
    }
    return 0;
}

// Moves the cursor in the menu of the pause screen to the last line before it that can be chosen (-1) or to the next one (1), and shows the texts that
// belong to the settings now. 0: the cursor goes to the line of PauseScreen::item, whose text blinks from then on.
void RS_pauseMoveCursor(int direction)
{
    int i;
    int other; // an item of the line, then the line before that with the cursor

    if (pause_screen.cursor_blink) {
        RS_textAnimationStopById(pause_screen.cursor_blink, 0);
        pause_screen.cursor_blink = 0;
    }

    for (i = 0; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++) {
        int shown_item = RS_pauseGetShownItem(i);

        for (other = 0; other <= pause_screen.menu[i].last_item; other++) {
            if (other == shown_item) {
                if (!pause_items[pause_screen.menu[i].items[other]].image)
                    RS_pauseShowItem(pause_screen.menu[i].items[other]);
            } else {
                RS_hidePauseItem(pause_screen.menu[i].items[other]);
            }
        }
    }

    if (direction == 0) {
        for (i = 0; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++) {
            if (pause_screen.menu[i].items[0] == pause_screen.item)
                break;
        }
        pause_screen.line = i;
    } else {
        other = pause_screen.line;
        for (i = 0; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++) {
            if (pause_screen.menu[i].can_be_chosen && pause_screen.menu[i].items[0] != pause_screen.item)
                other = i;
            if (pause_screen.menu[i].items[0] == pause_screen.item)
                break;
        }
        if (direction < 0) {
            pause_screen.item = pause_screen.menu[other].items[0];
            RS_pauseMoveCursor(0);
            return;
        }
        for (; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++) {
            if (pause_screen.menu[i].items[0] != pause_screen.item && pause_screen.menu[i].can_be_chosen) {
                pause_screen.item = pause_screen.menu[i].items[0];
                RS_pauseMoveCursor(0);
                return;
            }
        }
    }

    for (i = 0; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++) {
        if (pause_screen.menu[i].can_be_chosen) {
            TextImage *image = pause_items[pause_screen.menu[i].items[RS_pauseGetShownItem(i)]].image;

            if (image)
                RS_textImageSetColor(image, 0, pause_line_color.r, pause_line_color.g, pause_line_color.b, pause_line_color.a);
        }
    }
    pause_screen.cursor_blink = RS_textImageStartColorAnimation(
        pause_items[pause_screen.menu[pause_screen.line].items[RS_pauseGetShownItem(pause_screen.line)]].image, 0, &pause_cursor_blink_start, &pause_cursor_blink_end,
        1, 0.5f);
}

// Opens a menu of the pause screen, with the cursor on an item, or closes the open one with 0. The arcade games have a first menu of
// their own.
void RS_pauseOpenMenu(const PauseMenuLine *menu, int item)
{
    int i;

    if (pause_screen.menu) {
        if (pause_screen.cursor_blink)
            RS_textAnimationStopById(pause_screen.cursor_blink, 0);
        for (i = 0; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++) {
            for (int j = 0; j <= pause_screen.menu[i].last_item; j++)
                RS_hidePauseItem(pause_screen.menu[i].items[j]);
        }
        pause_screen.cursor_blink = 0;
        pause_screen.menu = 0;
    }

    if (menu == pause_main_menu && (current_game->flags & GAME_IS_ARCADE)) {
        menu = pause_arcade_menu;
        if (item == PAUSE_ITEM_ABORT)
            item = PAUSE_ITEM_ARCADE_END;
        if (item == PAUSE_ITEM_SOUND_SETTINGS)
            item = PAUSE_ITEM_ARCADE_SOUND;
    }

    if (menu) {
        pause_screen.line = 0;
        pause_screen.item = item;
        pause_screen.menu = menu;
        for (i = 0; pause_screen.menu[i].items[0] != PAUSE_ITEM_COUNT; i++)
            RS_pauseShowItem(pause_screen.menu[i].items[RS_pauseGetShownItem(i)]);
        RS_pauseMoveCursor(0);
    }
    pause_screen.volume_shown = 0.0f;
}

// Resets the pause screen at the start of a level. It can't be opened until RS_pauseSetForbidden allows it.
void RS_pauseReset()
{
    int i;

    pause_screen.is_forbidden = 1;
    pause_screen.is_open = 0;
    pause_screen.is_opening = 0;
    pause_screen.has_picture = 0;
    pause_screen.is_leaving = 0;
    pause_screen.is_closing = 0;
    pause_screen.is_script_movie = 0;
    pause_screen.is_next_waiting = 0;
    pause_screen.movie_count = 0;
    for (i = 0; i < PAUSE_ITEM_COUNT; i++)
        pause_items[i].image = 0;
    for (i = 0; i < PAUSE_OBJECTIVE_COUNT; i++)
        pause_screen.objective_images[i] = 0;
    pause_screen.hidden_objectives = 0;
    pause_screen.done_objectives = 0;
    pause_screen.has_movie = 0;
    pause_screen.unk_1c = 0;
    pause_screen.model = 0;
    pause_screen.is_fade_black = 0;
}

// The movie of the pause screen goes away.
inline void RS_closeMovie()
{
    RS_movieShadersStopMovie();
    RS_movieShadersSetMemoryFunctions(0, 0, 0);
    pause_screen.has_movie = 0;
}

// Opens and closes the pause screen. While the screen appears or goes away, the time in the game gets slower or faster and what is
// drawn over the picture fades. Returns whether the screen is open.
//
// To open it, is_opening is set. Then the game fades within a quarter of a second, RS_pauseDrawFade makes room in memory, and in the next frame the
// screen is loaded. To close it, is_leaving is set. As soon as the movie is gone everything is freed, and the game appears again.
int RS_pauseScreenRun()
{
    int is_start_pressed = RS_pauseIsStartPressed(0.0f);
    float seconds = 1.0f;

    RS_gamehubApplyTimeScale(&seconds);
    seconds = seconds > 0.0f ? frame_seconds / seconds : 0.0f;

    if (is_start_pressed && !pause_screen.is_forbidden && !pause_screen.is_closing && !RS_pauseIsForbiddenInMode() && !RS_gameFlagsTest(GAME_FLAGS_STOPPED)
        && !RS_gamehubWasEndRequested() && !RS_csServicesIsPlaying(&current_game->cutscenes)) {
        if (!pause_screen.is_open) {
            if (!pause_screen.is_opening)
                RS_pauseStartOpening();
        } else if (!pause_screen.is_leaving && pause_screen.menu_shown == 1.0f) {
            pause_screen.menu_shown = -1.0f;
            RS_closeMovie();
        }
    }

    if (pause_screen.RS_isOpening()) {
        if (!pause_screen.has_picture && pause_screen.is_script_movie) { // no fade and no picture of the game
            RS_pausePoolsInit();
            pause_screen.picture_height = 0;
            pause_screen.has_picture = 1;
            pause_screen.picture_width = 0;
            pause_screen.picture_pixels = 0;
        }

        if (pause_screen.RS_isOpening()) {
            if (!pause_screen.has_picture) {
                if (RS_csServicesIsPlaying(&current_game->cutscenes) || RS_pauseIsForbiddenInMode()) { // a cutscene has begun meanwhile: no pause
                    pause_screen.is_opening = 0;
                    RS_gamehubSetTimeScale(1.0f);
                    return 0;
                }

                pause_screen.fade += seconds * 4.0f;
                if (pause_screen.fade > 1.0f)
                    pause_screen.fade = 1.0f;
                RS_inputClearPressed(&rumble_manager);
                RS_gamehubSetTimeScale(RS_max(1.0f - pause_screen.fade, 0.001f));
                game_hud.fade[0] = game_hud.fade[1] = 1.0f - RS_abs(pause_screen.fade);
                return 0;
            }

            RS_frameQueueWaitForLastPicture();
            RS_messageBoxSetMode(MESSAGE_BOX_IN_PAUSE);
            if (!pause_screen.is_script_movie && pause_screen.wants_picture) { // see RS_pauseDrawFade
                ScreenMode *mode = RS_screenGet();
                unsigned short width = mode->width;
                unsigned short height = mode->frame_height;
                void *frame = RS_frameQueueGetShownFrame();

                if (frame) {
                    pause_screen.picture_width = width;
                    pause_screen.picture_height = height;
                    pause_screen.picture_pixels = RS_pAllocMalloc(GXGetTexBufferSize(width, height, GX_TF_RGB565, 0, 0));
                    RS_frameCopierMakeTexture(frame_copier, pause_screen.picture_pixels, frame, width, height, (height + 3) & ~3);
                    fn_7F63999C(&pause_screen.picture, pause_screen.picture_pixels, pause_screen.picture_width,
                        pause_screen.picture_height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
                } else {
                    pause_screen.picture_pixels = 0;
                }
            }

            RS_pauseLoad();
            pause_screen.is_open = 1;
            pause_screen.is_opening = 0;
            pause_screen.has_picture = 0;
            // Until the screen closes, the fog, the scattered light, the ground, the tiles and the vegetation of the level are off, and its players are paused.
            pause_screen.saved_fog_flags = RS_layeredFogSetFlags(0);
            pause_screen.was_scattering_on = RS_scatteringSetOn(0);
            RS_landscapeSetViewportVisible(0, 0);
            RS_tilesSetViewportVisible(0, 0);
            RS_vegetationSetViewportVisible(0, 0);
            if (player_manager)
                RS_playerManagerSetPaused(player_manager, 1);
            RS_movieShadersSetMemoryFunctions(RS_pauseMovieAlloc, RS_pauseMovieFree, 0);

            char path[128]; // not used: RS_pauseUpdate makes it again when it starts the movie

            if (pause_screen.is_script_movie) {
                pause_screen.wants_movie = 1;
                sprintf(path, "Rogue3/%s", pause_screen.movies[0].name);
            } else {
                pause_screen.wants_movie = 1;
                RS_gsysStrcpy(pause_screen.movies[0].name, RS_gamehubNextMovieFile());
            }
            pause_screen.has_movie = 1;

            LightSetOptions options;

            RS_memClear(&options, sizeof(options));
            options.flags = 0;
            options.ambient_color = pause_ambient_color;
            pause_screen.light_set = RS_lightSetCreate("pause_light", &options);

            Renderer *renderer = main_renderer;

            RS_renderPushDisplayMode(renderer, pause_screen.is_script_movie ? "game_nrm_1vp" : "frontend_aa", -1.0f, -1.0f, 0, 0);
            // What the level draws in these passes is left out.
            RS_renderRegisterPass(renderer, 0, 1, 0);
            RS_renderRegisterPass(renderer, 1, 1, 0);
            RS_renderRegisterPass(renderer, 2, 1, RS_pauseDrawBackground);
            RS_renderRegisterPass(renderer, 3, 1, 0);
            RS_renderRegisterPass(renderer, 4, 1, RS_pauseDrawForeground);
            pause_screen.saved_brightness = RS_gamehubGetBrightness();
            RS_gamehubSetMaxBrightness(1.0f);
            RS_gamehubSetTimeScale(1.0f);
            return 1;
        }
    }

    if (pause_screen.is_open && pause_screen.is_leaving && !RS_gameFlagsTest(GAME_FLAGS_STOPPED) && RS_movieShadersShutdownComplete()) {
        RS_frameQueueWaitForLastPicture();
        RS_lightSetFree(pause_screen.light_set);

        Renderer *renderer = main_renderer;

        RS_renderUnregisterPass(renderer, 0);
        RS_renderUnregisterPass(renderer, 1);
        RS_renderUnregisterPass(renderer, 2);
        RS_renderUnregisterPass(renderer, 3);
        RS_renderUnregisterPass(renderer, 4);
        RS_renderPopDisplayMode(renderer);
        RS_pauseFree();
        if (pause_screen.picture_pixels)
            RS_pAllocFree(pause_screen.picture_pixels);
        RS_pausePoolsFree();
        RS_textureStreamingGiveBackBuffer();
        RS_textureStreamingSetPaused(0);
        RS_messageBoxSetMode(MESSAGE_BOX_IN_LEVEL);
        RS_layeredFogSetFlags(pause_screen.saved_fog_flags);
        RS_scatteringSetOn(pause_screen.was_scattering_on != 0);
        RS_landscapeSetViewportVisible(0, 1);
        RS_tilesSetViewportVisible(0, 1);
        RS_vegetationSetViewportVisible(0, 1);
        if (player_manager)
            RS_playerManagerSetPaused(player_manager, 0);
        if (pause_screen.is_script_movie && pause_screen.movies[0].end_script)
            RS_scriptRun(pause_screen.movies[0].end_script, 1, 0, 0);
        RS_gamehubSetMaxBrightness(pause_screen.saved_brightness);

        pause_screen.is_open = 0;
        pause_screen.is_opening = 0;
        pause_screen.has_picture = 0;
        pause_screen.is_leaving = 0;
        pause_screen.is_closing = 1;
        pause_screen.fade = 1.0f;
        pause_screen.is_fade_black = pause_screen.is_script_movie;
        pause_screen.is_script_movie = 0;
        RS_movieShadersResumePushedMovie();
        RS_gamehubSetTimeScale(0.001f);
        game_hud.fade[0] = game_hud.fade[1] = 1.0f - RS_abs(pause_screen.fade);
        return 0;
    }

    if (pause_screen.is_closing) { // the game appears again; during a cutscene it is there at once
        if (RS_csServicesIsPlaying(&current_game->cutscenes) || RS_pauseIsForbiddenInMode()) {
            pause_screen.is_opening = 0;
            pause_screen.is_closing = 0;
            RS_gamehubSetTimeScale(1.0f);
            game_hud.fade[0] = game_hud.fade[1] = 1.0f;
            if (current_game->flags & GAME_IS_ARCADE)
                RS_arcadeResume();
            return 0;
        }

        pause_screen.fade -= seconds * 4.0f;
        if (pause_screen.fade <= 0.0f) {
            pause_screen.fade = 0.0f;
            pause_screen.is_closing = 0;
            RS_gamehubSetTimeScale(1.0f);
            game_hud.fade[0] = game_hud.fade[1] = 1.0f;
            if (current_game->flags & GAME_IS_ARCADE)
                RS_arcadeResume();
            return 0;
        }

        RS_gamehubSetTimeScale(RS_max(1.0f - pause_screen.fade, 0.001f));
        game_hud.fade[0] = game_hud.fade[1] = 1.0f - RS_abs(pause_screen.fade);
        return 0;
    }

    return pause_screen.is_open;
}

// Shows a movie on the whole screen, for a script. While another one plays that one is ended, and the new movie comes after it and those that wait
// already. Does nothing while the game is paused.
void RS_pauseShowMovie(const char *name, void *start_script, void *end_script)
{
    int is_open = pause_screen.is_open;

    if (is_open) {
        if (pause_screen.is_script_movie) {
            for (int i = 0; i < pause_screen.movie_count; i++)
                pause_screen.movies[i] = pause_screen.movies[i + 1];
            pause_screen.movie_count--;
            RS_gsysStrcpy(pause_screen.movies[pause_screen.movie_count].name, name);
            pause_screen.movies[pause_screen.movie_count].start_script = start_script;
            pause_screen.movies[pause_screen.movie_count].end_script = end_script;
            pause_screen.movie_count++;
            pause_screen.is_next_waiting = 1;
            pause_screen.has_movie = 0;
            RS_movieShadersStopMovie();
        }
        return;
    }

    pause_screen.fade = 1.0f;
    pause_screen.is_opening = 1;
    pause_screen.is_fade_black = 1;
    pause_screen.is_script_movie = 1;
    pause_screen.unk_1c = is_open;
    pause_screen.is_movie_new = !RS_saveIsMovieSeen(&current_saved_game, name);
    RS_gsysStrcpy(pause_screen.movies[pause_screen.movie_count].name, name);
    pause_screen.movies[pause_screen.movie_count].start_script = start_script;
    pause_screen.movies[pause_screen.movie_count].end_script = end_script;
    pause_screen.time = 0.0f;
    pause_screen.movie_count++;
    if (start_script)
        RS_scriptRun(start_script, 1, 0, 0);
    RS_textureStreamingSetPaused(1);
    RS_pausableSoundsSetPaused(1);
    RS_musicSetPaused(1);
    if (!RS_commentaryIsOn()) {
        RS_speechQueueClear();
        RS_speechStop();
    }
    pause_screen.is_effect_volume_heard = is_open;
    pause_screen.is_speech_volume_heard = is_open;
}

// Starts to open the pause screen: the controllers stop rumbling, and music, sounds and speech stop.
void RS_pauseStartOpening()
{
    rumble_manager.RS_setPaused(1);
    pause_screen.is_opening = 1;
    pause_screen.fade = 0.0f;
    pause_screen.time = 0.0f;
    pause_screen.is_script_movie = 0;
    pause_screen.is_fade_black = 0;
    RS_textureStreamingSetPaused(1);
    RS_musicSetPaused(1);
    RS_pausableSoundsSetPaused(1);
    if (!RS_commentaryIsOn()) {
        RS_speechQueueClear();
        RS_speechStop();
    }
    pause_screen.is_effect_volume_heard = 0;
    pause_screen.is_speech_volume_heard = 0;
    pause_screen.unk_1c = 0;
    if (current_game->flags & GAME_IS_ARCADE)
        RS_arcadePause();
}

// Ends the pause screen: its movie and its music stop. Music, sounds and speech of the level go on, unless the level ends.
void RS_pauseEndScreen()
{
    RS_closeMovie();
    pause_screen.is_leaving = 1;
    pause_screen.is_closing = 0;
    RS_speechStopSpeaker(3); // what is said in cutscenes
    rumble_manager.is_paused = 0;
    if (!pause_screen.is_script_movie) {
        if (RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_ARCADE)
            RS_eventTurnOff("mus_pause_arcade");
        else if (current_saved_game.upgrade_set == 1)
            RS_eventTurnOff("mus_pause_coop");
        else
            RS_eventTurnOff("mus_pause");
    }
    if (RS_gamehubWasEndRequested()) {
        RS_musicInterludeStop();
        RS_musicThemeStop(0);
    } else {
        RS_pausableSoundsSetPaused(0);
        if (!RS_commentaryIsOn())
            RS_speechSetMuted(0, 0);
        RS_musicSetPaused(0);
    }
}

// The bar for a volume appears, or goes away again.
inline void RS_toggleVolume()
{
    pause_screen.volume_shown = pause_screen.volume_shown == 0.0f ? 0.01f : -1.0f;
    RS_eventPlay("frontend_select");
}

// Which volume a line changes: VOLUME_...
inline int RS_getVolumeKind(int item)
{
    return item == PAUSE_ITEM_MUSIC_VOLUME || item == PAUSE_ITEM_ARCADE_VOLUME ? VOLUME_MUSIC
        : item == PAUSE_ITEM_EFFECT_VOLUME ? VOLUME_EFFECTS : VOLUME_SPEECH;
}

inline int RS_limitVolume(int volume) { return volume < 0 ? 0 : volume > SND_VOLUME_MAX ? SND_VOLUME_MAX : volume; }

// Goes back to the first menu, with the cursor on an item.
inline void RS_goBack(int item)
{
    RS_pauseOpenMenu(pause_main_menu, item);
    RS_eventPlay("frontend_back");
}

// Goes back from the settings, which are saved if there is something new.
inline void RS_leaveSettings(int item)
{
    RS_goBack(item);
    if (current_saved_game.is_changed)
        RS_saveWrite(&current_saved_game);
}

// Changes the setting of the line that the cursor is on, if it is one that is on or off.
inline void RS_changeSetting(int direction)
{
    if (RS_pauseToggleSetting(pause_screen.line, direction)) {
        RS_pauseMoveCursor(0);
        RS_eventPlay("frontend_select");
    }
}

// Runs the pause screen for a frame: the movies of a script, or the menu with its cursor and the controllers. A movie of a script can be skipped with A
// after one second, if it was seen before.
int RS_pauseUpdate(float seconds)
{
    int is_moving = 0;
    int i;

    pause_screen.time += seconds;

    float value = pause_screen.time * 0.6f; // the angle of the lamp, then how far the volume changes
    Vec3 direction;

    direction.RS_set(sinf(value), -0.4f, cosf(value));
    RS_vec3Normalize(&direction);

    if (!pause_screen.is_script_movie) {
        Matrix34 matrix;

        RS_mtxIdentity(matrix); // it is not used
    }
    RS_camerasUpdateAll(1);
    RS_lightAddDirectional(pause_screen.light_set, 1, &pause_lamp_color, &direction, 255);

    if (pause_screen.wants_movie && !RS_textureStreamingIsReading() && RS_movieShadersIsReady()) {
        char path[128];

        RS_frameQueueWaitForLastPicture();
        RS_pausePoolsAddTextureMemory();
        sprintf(path, "Rogue3/%s", pause_screen.movies[0].name);
        pause_screen.is_movie_new = pause_screen.is_script_movie ? !RS_saveIsMovieSeen(&current_saved_game, pause_screen.movies[0].name) : 0;
        pause_screen.movie_time = 0.0f;
        RS_movieShadersStartMovie(path, pause_screen.is_script_movie ? MOVIE_OWN_MEMORY | MOVIE_RETURN | MOVIE_WITHOUT_PICTURE_POOL
                                                      : MOVIE_LOOPED | MOVIE_OWN_MEMORY | MOVIE_RETURN | MOVIE_WITHOUT_PICTURE_POOL);
        pause_screen.wants_movie = 0;
        if (!pause_screen.is_script_movie) {
            if (RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_ARCADE)
                RS_eventTurnOn("mus_pause_arcade");
            else if (current_saved_game.upgrade_set == 1)
                RS_eventTurnOn("mus_pause_coop");
            else
                RS_eventTurnOn("mus_pause");
        }
    }

    if (pause_screen.is_script_movie) {
        int is_skipped = 0;

        if (!pause_screen.is_next_waiting) {
            if (!pause_screen.is_leaving && pause_screen.has_movie) {
                if (RS_pauseIsAPressed(seconds))
                    is_skipped = 1;
                if (pause_screen.is_movie_new)
                    is_skipped = 0;
                pause_screen.movie_time += seconds;
                if (pause_screen.movie_time < 1.0f)
                    is_skipped = 0;
                if (!pause_screen.wants_movie && (is_skipped || current_movie_screen->is_over)) {
                    RS_saveSetMovieSeen(&current_saved_game, pause_screen.movies[0].name);
                    if (current_saved_game.is_changed)
                        RS_saveWrite(&current_saved_game);
                    pause_screen.movie_count--;
                    if (pause_screen.movie_count > 0) {
                        for (i = 0; i < pause_screen.movie_count; i++)
                            pause_screen.movies[i] = pause_screen.movies[i + 1];
                        pause_screen.is_next_waiting = 1;
                        pause_screen.has_movie = 0;
                        RS_movieShadersStopMovie();
                    } else if (RS_gamehubWasEndRequested()) {
                        RS_closeMovie();
                        if (RS_gameIsCutsceneRequested())
                            RS_pauseEndScreen();
                        else
                            RS_gamehubSetBrightness(-1.0f);
                    } else {
                        RS_pauseEndScreen();
                    }
                } else {
                    RS_gamehubSetBrightness(1.0f);
                }
            }
        }
        if (pause_screen.is_next_waiting && RS_movieShadersShutdownComplete()) {
            char path[128];

            sprintf(path, "Rogue3/%s", pause_screen.movies[0].name);
            RS_movieShadersStartMovie(path, MOVIE_OWN_MEMORY | MOVIE_RETURN | MOVIE_WITHOUT_PICTURE_POOL);
            pause_screen.is_next_waiting = 0;
            pause_screen.has_movie = 1;
        }
        return 0;
    }

    int is_effect_volume_heard = 0;
    int is_speech_volume_heard = 0;

    RS_gamehubSetMaxBrightness(1.0f);
    if (pause_screen.menu_shown >= 0.0f && pause_screen.menu_shown < 1.0f) {
        pause_screen.menu_shown += seconds * 2.0f;
        if (pause_screen.menu_shown > 1.0f)
            pause_screen.menu_shown = 1.0f;
        is_moving = 1;
    } else if (pause_screen.menu_shown < 0.0f) {
        pause_screen.menu_shown += seconds * 2.0f;
        if (pause_screen.menu_shown >= 0.0f) {
            if (RS_gamehubWasEndRequested() && !RS_movieShadersShutdownComplete()) {
                pause_screen.menu_shown = -0.0001f; // waits until the movie is gone
                return 0;
            }
            pause_screen.menu_shown = 0.0f;
            RS_pauseEndScreen();
            RS_statsOnPauseEnd(&level_stats);
            return 0;
        }
        is_moving = 1;
    }

    if (is_moving) {
        pause_screen.opacity = RS_sin(RS_abs(pause_screen.menu_shown) * 1.57079633f);
        pause_screen.opacity = pause_screen.opacity > 1.0f ? 1.0f
            : pause_screen.opacity < 0.0f ? 0.0f : pause_screen.opacity;
        for (i = 0; i < PAUSE_ITEM_COUNT; i++) {
            if (pause_items[i].image)
                RS_textImageSetOpacity(pause_items[i].image, pause_screen.opacity);
        }
        for (i = 0; i < PAUSE_OBJECTIVE_COUNT; i++) {
            if (pause_screen.objective_images[i])
                RS_textImageSetOpacity(pause_screen.objective_images[i], pause_screen.opacity);
        }
    } else {
        pause_screen.opacity = 1.0f;
    }

    if (pause_screen.menu_shown != 1.0f)
        return 0;

    if (pause_screen.volume_shown == 0.0f && RS_pauseCursorGoesDown(seconds)) {
        RS_pauseMoveCursor(1);
        RS_eventPlay("frontend_move");
    } else if (pause_screen.volume_shown == 0.0f && RS_pauseCursorGoesUp(seconds)) {
        RS_pauseMoveCursor(-1);
        RS_eventPlay("frontend_move");
    } else if (pause_screen.volume_shown == 0.0f && RS_pauseCursorGoesLeft(seconds)) {
        if (pause_screen.menu[pause_screen.line].items[0] == PAUSE_ITEM_NO) {
            RS_pauseMoveCursor(-1);
            RS_eventPlay("frontend_move");
        } else {
            RS_changeSetting(-1);
        }
    } else if (pause_screen.volume_shown == 0.0f && RS_pauseCursorGoesRight(seconds)) {
        if (pause_screen.menu[pause_screen.line].items[0] == PAUSE_ITEM_YES) {
            RS_pauseMoveCursor(1);
            RS_eventPlay("frontend_move");
        } else {
            RS_changeSetting(1);
        }
    } else {
        if (pause_screen.volume_shown != 0.0f && (value = RS_pauseGetStickX(), RS_abs(value) > 0.25f)) {
            int kind = RS_getVolumeKind(pause_screen.item);

            RS_saveSetVolume(&current_saved_game, kind, RS_limitVolume(current_saved_game.sound.volumes[kind] + (int)(value * 2.0f)));
            switch (kind) {
            case VOLUME_EFFECTS:
                is_effect_volume_heard = 1;
                break;
            case VOLUME_SPEECH:
                is_speech_volume_heard = 1;
                break;
            }
        } else if (pause_screen.volume_shown == 0.0f && RS_pauseIsBPressed(seconds)) {
            if (pause_screen.menu == pause_game_menu)
                RS_leaveSettings(PAUSE_ITEM_GAME_SETTINGS);
            else if (pause_screen.menu == pause_sound_menu || pause_screen.menu == pause_arcade_sound_menu)
                RS_leaveSettings(PAUSE_ITEM_SOUND_SETTINGS);
            else if (pause_screen.menu == pause_abort_menu)
                RS_goBack(PAUSE_ITEM_ABORT);
            else
                RS_goBack(PAUSE_ITEM_CONTINUE);
        } else if (RS_pauseIsStartPressed(seconds)) {
            RS_eventPlay("frontend_select");
            pause_screen.menu_shown = -1.0f;
            RS_closeMovie();
        } else if (RS_pauseIsAPressed(seconds)) {
            switch (pause_screen.menu[pause_screen.line].items[0]) {
            case PAUSE_ITEM_CONTINUE:
                RS_eventPlay("frontend_select");
                pause_screen.menu_shown = -1.0f;
                RS_closeMovie();
                break;
            case PAUSE_ITEM_ABORT:
            case PAUSE_ITEM_ARCADE_END:
                RS_pauseOpenMenu(pause_abort_menu, PAUSE_ITEM_NO);
                RS_eventPlay("frontend_select");
                break;
            case PAUSE_ITEM_GAME_SETTINGS:
                RS_pauseOpenMenu(pause_game_menu, PAUSE_ITEM_GAME_BACK);
                RS_eventPlay("frontend_select");
                break;
            case PAUSE_ITEM_GAME_BACK:
                RS_leaveSettings(PAUSE_ITEM_GAME_SETTINGS);
                break;
            case PAUSE_ITEM_SOUND_SETTINGS:
                RS_pauseOpenMenu(pause_sound_menu, PAUSE_ITEM_SOUND_BACK);
                RS_eventPlay("frontend_select");
                break;
            case PAUSE_ITEM_ARCADE_SOUND:
                RS_pauseOpenMenu(pause_arcade_sound_menu, PAUSE_ITEM_ARCADE_SOUND_BACK);
                RS_eventPlay("frontend_select");
                break;
            case PAUSE_ITEM_YES:
                RS_eventPlay("frontend_yes");
                current_level->RS_setResult(0, 0);
                RS_gamehubRequestEnd(1);
                RS_closeMovie();
                RS_musicKeepPauseMenu();
                RS_musicSetFrontendState(FRONTEND_MUSIC_FADED);
                RS_frontendGetVersusGame()->result = VERSUS_GIVEN_UP;
                break;
            case PAUSE_ITEM_NO:
                RS_pauseOpenMenu(pause_main_menu, PAUSE_ITEM_ABORT);
                RS_eventPlay("frontend_no");
                break;
            case PAUSE_ITEM_SOUND_BACK:
            case PAUSE_ITEM_ARCADE_SOUND_BACK:
                RS_leaveSettings(PAUSE_ITEM_SOUND_SETTINGS);
                break;
            case PAUSE_ITEM_MUSIC_VOLUME:
            case PAUSE_ITEM_EFFECT_VOLUME:
            case PAUSE_ITEM_SPEECH_VOLUME:
            case PAUSE_ITEM_ARCADE_VOLUME:
                RS_toggleVolume();
                break;
            default:
                RS_changeSetting(1);
                break;
            }
        }
    }

    if (RS_pauseIsBPressed(seconds) && pause_screen.volume_shown > 0.0f)
        RS_toggleVolume();
    if (!is_effect_volume_heard && pause_screen.is_effect_volume_heard)
        RS_audioTestEffectVolume(1);
    if (!is_speech_volume_heard && pause_screen.is_speech_volume_heard)
        RS_audioTestSpeechVolume(1);
    pause_screen.is_effect_volume_heard = is_effect_volume_heard;
    pause_screen.is_speech_volume_heard = is_speech_volume_heard;

    if (pause_screen.volume_shown != 0.0f) {
        if (pause_screen.volume_shown > 0.0f) {
            pause_screen.volume_shown += seconds * 2.0f;
            if (pause_screen.volume_shown > 1.0f)
                pause_screen.volume_shown = 1.0f;
        } else if (pause_screen.volume_shown < 0.0f) {
            pause_screen.volume_shown += seconds * 2.0f;
            if (pause_screen.volume_shown > 0.0f)
                pause_screen.volume_shown = 0.0f;
        }

        // The text of the line fades while the bar appears.
        TextImage *image = pause_items[pause_screen.menu[pause_screen.line].items[0]].image;

        if (image)
            RS_textImageSetOpacity(image, 1.0f - RS_abs(pause_screen.volume_shown));
    }
    return 0;
}

// Draws the pause screen without the texts of the whole screen: the picture of the game, as bright as the game was, and in front of it the symbol of the
// Rebels, which swings slowly and comes from far away when the screen opens. In the arcade games that draw lines it is another symbol, in lines, too.
void RS_pauseDrawBackground(int view, Viewport *viewport, ViewCamera *camera)
{
    if (pause_screen.is_script_movie || pause_screen.unk_1c)
        return;

    float projection[4][4];
    Matrix34 matrix;
    Vec3 position;

    RS_viewportPushFog(viewport, 0, 0.0f, 0.0f, 0);
    if (pause_screen.picture_pixels) {
        Color color;

        color.r = color.g = color.b = (unsigned char)(pause_screen.saved_brightness * 255.0f);
        color.a = 255;
        RS_viewportUseFlatProjection(viewport);
        RS_viewportDrawPicture(viewport, &pause_screen.picture, &color, 1.0f);
        RS_viewportSetProjection(viewport);
    }

    float time = pause_screen.time;

    const Vec3 *forward = &camera->forward[0];
    position.RS_setScaled(*forward, (1.0f - RS_sin(RS_abs(pause_screen.menu_shown) * 1.57079637f)) * 100.0f + 15.75f);
    RS_mtxFromRotX(matrix, sinf(time * 0.31f) * 4.0f - 2.0f);
    RS_mtxRotY(matrix, (1.0f - RS_sin(RS_abs(pause_screen.menu_shown) * 1.57079637f)) * 180.0f + (cosf(time * 0.33f) * 6.0f - 3.0f));
    PSMTXConcat(matrix, matrix, camera->facing_matrix[0]);

    RS_makePerspective(projection, 55.0f, RS_viewportAspect(viewport), 0.15f, 1000.0f);
    RS_viewportPushProjection(viewport, projection, 0, 1);
    if (pause_screen.model) {
        if (!pause_screen.is_line_model) {
            RS_lightSetUse(pause_screen.light_set);
            if (pause_screen.menu_shown <= 0.0f)
                RS_modelInstanceSetOpacity(pause_screen.model, (unsigned char)(pause_screen.opacity * 255.0f));
            else
                RS_modelInstanceSetOpacity(pause_screen.model, 255);
            RS_modelInstanceDrawAt(pause_screen.model, 0, matrix, &position, INSTANCE_FLAG_IN_VIEW);
            RS_lightSetUse(LIGHT_SET_FIRST);
        } else {
            Color color;

            RS_mtxFromScale(matrix, 0.275f);
            RS_mtxRotX(matrix, sinf(time * 0.31f) * 4.0f - 2.0f);
            RS_mtxRotY(matrix, (1.0f - RS_sin(RS_abs(pause_screen.menu_shown) * 1.57079637f)) * 180.0f + (cosf(time * 0.33f) * 6.0f - 3.0f));
            RS_mtxTranslate(matrix, &position);
            PSMTXConcat(matrix, matrix, camera->facing_matrix[0]);

            int number = pause_screen.model_color;
            float part = RS_randRange(0.4f, 0.6f);

            RS_colorLerp(&color, &line_colors[number][0], &line_colors[number][1], part);
            color.a = (unsigned char)(pause_screen.opacity * 191.25f);
            RS_modelInstanceSetColor(pause_screen.model, color.r, color.g, color.b, color.a);
            RS_modelInstanceDrawWireframe(pause_screen.model, matrix, 30, 0, 0);
            RS_modelInstanceSetColor(pause_screen.model, line_colors[number][2].r, line_colors[number][2].g,
                line_colors[number][2].b, (unsigned char)(pause_screen.opacity * 255.0f));
            RS_modelInstanceDrawWireframe(pause_screen.model, matrix, 9, 0, 0);
        }
    }
    RS_viewportPopProjection(viewport, 1);
    RS_textImagesDraw(viewport, view, 0, 0, 0);
    RS_viewportPopFog(viewport);
}

// The size of a texture with 16 bits for each pixel, in blocks of 4 x 4.
static inline unsigned int RS_textureSize(unsigned short width, unsigned short height)
{
    return ((width + 3) & ~3) * ((height + 3) & ~3) * 2;
}

// The color of the fade: black, and more and more opaque. Unless it is for a movie, the game can still be seen at the end, but darker.
static inline void RS_setPauseFade(Color &color)
{
    float alpha = RS_abs(pause_screen.fade) * 255.0f;

    color.r = color.g = color.b = 0;
    unsigned char a = !pause_screen.is_fade_black ? (unsigned char)(alpha * pause_fade_opacity) : (unsigned char)alpha;
    color.a = a;
}

// Draws the fade between the game and the pause screen. When it is complete, it makes room in memory and keeps a picture of the game, which is shown
// behind the screen. If the picture is drawn in two halves it can't be copied here: RS_pauseScreenRun takes it from the frame that is shown.
void RS_pauseDrawFade(Viewport *viewport)
{
    Color color;

    if (pause_screen.is_closing) {
        // The same as RS_setPauseFade
        float alpha = RS_abs(pause_screen.fade) * 255.0f;

        color.r = color.g = color.b = 0;
        unsigned char a = !pause_screen.is_fade_black ? (unsigned char)(alpha * pause_fade_opacity) : (unsigned char)alpha;
        color.a = a;
        RS_viewportDrawColor(viewport, &color, 1);
    } else if (pause_screen.is_opening) {
        RS_setPauseFade(color);
        RS_viewportDrawColor(viewport, &color, 1);
        if (pause_screen.fade >= 1.0f && !pause_screen.has_picture) {
            RS_pausePoolsInit();
            pause_screen.picture_width = pause_screen.picture_height = 0;
            pause_screen.picture_pixels = 0;
            if (!pause_screen.is_script_movie) {
                pause_screen.wants_picture = main_renderer->has_strips != 0;
                if (!pause_screen.wants_picture) {
                    pause_screen.picture_width = pause_screen.picture_height = 0;
                    pause_screen.picture_pixels = 0;
                    pause_screen.picture_width = viewport->RS_getWidth();
                    pause_screen.picture_height = viewport->RS_getHeight();
                    pause_screen.picture_pixels = RS_pAllocMalloc(RS_textureSize(pause_screen.picture_width, pause_screen.picture_height));
                    fn_7F63999C(&pause_screen.picture, pause_screen.picture_pixels, pause_screen.picture_width,
                                pause_screen.picture_height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
                    RS_viewportCopyToTexture(viewport, &pause_screen.picture, 0, COPY_FORMAT_OF_TEXTURE, 0);
                }
            }
            pause_screen.has_picture = 1;
        }
    }
}

// Hides one of the objectives in the pause screen, shows it, or marks it as done. Scripts use it.
void RS_pauseSetObjectiveState(unsigned int objective, int state)
{
    if (objective >= PAUSE_OBJECTIVE_COUNT || state < OBJECTIVE_HIDDEN || state > OBJECTIVE_DONE)
        return;

    switch (state) {
    case OBJECTIVE_HIDDEN:
        pause_screen.hidden_objectives |= 1 << objective;
        pause_screen.done_objectives &= ~(1 << objective);
        break;
    case OBJECTIVE_OPEN:
        pause_screen.hidden_objectives &= ~(1 << objective);
        pause_screen.done_objectives &= ~(1 << objective);
        break;
    case OBJECTIVE_DONE:
        pause_screen.hidden_objectives &= ~(1 << objective);
        pause_screen.done_objectives |= 1 << objective;
        break;
    }
}

// Draws the bar of the volume that the cursor is on, just above the place of its text: in the middle of the screen, with a frame of one pixel around
// the part that shows how high the volume is.
void RS_pauseDrawVolumeBar()
{
    float pixel_width = 1.0f / 640.0f;
    float pixel_height = 1.0f / 480.0f;
    float volume = 0.5f;
    float x = (1.0f - volume_bar_width) * 0.5f;
    float y = pause_items[pause_screen.item].y - volume_bar_distance;

    Color color;

    switch (pause_screen.item) {
    case PAUSE_ITEM_MUSIC_VOLUME:
        volume = current_saved_game.sound.music_volume * (1.0f / SND_VOLUME_MAX);
        break;
    case PAUSE_ITEM_ARCADE_VOLUME:
        volume = current_saved_game.sound.music_volume * (1.0f / SND_VOLUME_MAX);
        break;
    case PAUSE_ITEM_EFFECT_VOLUME:
        volume = current_saved_game.sound.effect_volume * (1.0f / SND_VOLUME_MAX);
        break;
    case PAUSE_ITEM_SPEECH_VOLUME:
        volume = current_saved_game.sound.speech_volume * (1.0f / SND_VOLUME_MAX);
        break;
    }

    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    GXSetNumChans(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
    setTevColor(0, GX_CC_ZERO, GX_CC_RASC, GX_CC_ONE, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetLineWidth(6, LINE_TEXTURE_SAME);

    // First below the bar, as wide as the volume; its color is as opaque as the bar and the screen are now.
    color.r = volume_bar_under_color.r;
    color.g = volume_bar_under_color.g;
    color.b = volume_bar_under_color.b;
    color.a = (unsigned char)(volume_bar_under_color.a * RS_abs(pause_screen.volume_shown) * pause_screen.opacity);
    GXSetChanMatColor(CHANNEL_BOTH_0, color);
    setTevRegister(GX_TEVREG0, color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(x + pixel_width, y + pixel_height);
    RS_writeFlatPosition(x + pixel_width + (volume_bar_width - pixel_width * 2.0f) * volume, y + pixel_height);
    RS_writeFlatPosition(x + pixel_width + (volume_bar_width - pixel_width * 2.0f) * volume,
                         y + pixel_height + volume_bar_height - pixel_height * 2.0f);
    RS_writeFlatPosition(x + pixel_width, y + pixel_height + volume_bar_height - pixel_height * 2.0f);

    // The whole bar.
    color.r = volume_bar_back_color.r;
    color.g = volume_bar_back_color.g;
    color.b = volume_bar_back_color.b;
    color.a = (unsigned char)(volume_bar_back_color.a * RS_abs(pause_screen.volume_shown) * pause_screen.opacity);
    GXSetChanMatColor(CHANNEL_BOTH_0, color);
    setTevRegister(GX_TEVREG0, color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(x, y);
    RS_writeFlatPosition(x + volume_bar_width, y);
    RS_writeFlatPosition(x + volume_bar_width, y + volume_bar_height);
    RS_writeFlatPosition(x, y + volume_bar_height);

    // The volume.
    color.r = volume_bar_color.r;
    color.g = volume_bar_color.g;
    color.b = volume_bar_color.b;
    color.a = (unsigned char)(volume_bar_color.a * RS_abs(pause_screen.volume_shown) * pause_screen.opacity);
    GXSetChanMatColor(CHANNEL_BOTH_0, color);
    setTevRegister(GX_TEVREG0, color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(x + pixel_width, y + pixel_height);
    RS_writeFlatPosition(x + pixel_width + (volume_bar_width - pixel_width * 2.0f) * volume, y + pixel_height);
    RS_writeFlatPosition(x + pixel_width + (volume_bar_width - pixel_width * 2.0f) * volume,
                         y + pixel_height + volume_bar_height - pixel_height * 2.0f);
    RS_writeFlatPosition(x + pixel_width, y + pixel_height + volume_bar_height - pixel_height * 2.0f);
}

// Loads what the pause screen needs: its files, the fonts, the marks of the objectives and the model that turns behind the menu, with
// the pictures that it reflects. Then it opens the first menu and shows the objectives.
void RS_pauseLoad()
{
    if (pause_screen.is_script_movie)
        return;

    char name[64];
    TextureFile *pictures[6];
    unsigned int packed_size;
    unsigned int size;

    RS_packageGetSizes("pauseMenu", &packed_size, &size);
    pause_screen.files = RS_pAllocMalloc(size + 128);
    RS_streamOpen(pause_screen.files, "pauseMenu", "pauseMenu", 1, 0, 0);

    if (RS_gamehubGetLanguage(SETTING_LANGUAGE) == LANGUAGE_JAPANESE) {
        objective_text_size = 0.6f;
    } else {
        pause_screen.title_font = RS_fontFind("FranklinGotCdITC_24_400_N");
        FontFile *info = (FontFile *)RS_packagesFindFile("FranklinGothicNo2_12_400_N/info", 0);
        TextureFile *map = RS_packagesFindFile("FranklinGothicNo2_12_400_N/map", 0);
        pause_screen.font = RS_fontLoadByFamily("FranklinGothicNo2", 12, 400, 0, info, map);
    }

    pause_screen.open_mark.RS_init("imPBullet", 1);
    pause_screen.done_mark.RS_init("imPCheck", 1);

    if (RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_ARCADE && arcade_game != ARCADE_JEDI) // the arcade games that draw lines
        pause_screen.is_line_model = 1;
    else
        pause_screen.is_line_model = 0;
    if (!pause_screen.is_line_model) {
        pause_screen.model = RS_modelInstanceCreate("RebelsymbolPausemenu", 0, 0, 0);
    } else {
        pause_screen.model = RS_modelInstanceCreate("LandingSymbol", 0, 0, 0);
        RS_modelInstanceUseDisplayList(pause_screen.model);
        pause_screen.model_color = RS_randIntMax(2);
    }
    pause_screen.menu_shown = 0.0f;
    RS_modelInstanceChangeFlags(pause_screen.model, INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, 0);
    RS_modelInstanceUpdatePose(pause_screen.model);

    pause_screen.menu = 0;
    pause_screen.cursor_blink = 0;
    pause_screen.line = 0;
    RS_pauseOpenMenu(pause_main_menu, PAUSE_ITEM_CONTINUE);
    RS_pauseShowLevelObjectives();

    // The pictures that the model reflects, one for each side
    for (int i = 0; i < 6; i++) {
        sprintf(name, "eMapGold/%s", pause_reflection_names[i]);
        pictures[i] = RS_packagesFindFile(name, 0);
    }
    RS_environmentMapPush(shading_state->environment, pictures);
}

// Frees what the pause screen has loaded: its texts, its pictures, the model behind the menu and the font.
void RS_pauseFree()
{
    if (pause_screen.is_script_movie)
        return;

    RS_pauseOpenMenu(0, 1);
    int i;
    for (i = 0; i < PAUSE_ITEM_COUNT; i++)
        RS_hidePauseItem(i);
    for (i = 0; i < PAUSE_OBJECTIVE_COUNT; i++) {
        if (pause_screen.objective_images[i]) {
            delete pause_screen.objective_images[i];
            pause_screen.objective_images[i] = 0;
        }
    }
    RS_modelInstanceRemove(pause_screen.model);
    pause_screen.model = 0;
    RS_imageFree(&pause_screen.open_mark);
    RS_imageFree(&pause_screen.done_mark);
    if (RS_gamehubGetLanguage(SETTING_LANGUAGE) != LANGUAGE_JAPANESE)
        RS_fontRelease(pause_screen.font);
    RS_packageFree("pauseMenu");
    RS_pAllocFree(pause_screen.files);
    RS_environmentMapPop(shading_state->environment);
}

// Shows the objectives of a level in the pause screen, one below the other, with room for a mark in front of each. Each has a text of
// its own, PauseMenu/Objectives/<name>/<number>; one that is hidden or has no text is left out.
void RS_pauseShowObjectives(const char *name)
{
    if (current_game->flags & GAME_IS_ARCADE)
        return;

    RS_gsysStrcpy(pause_screen.objectives_name, name);

    TextImage *image;
    int i;
    int text_count = 0; // the objectives so far that have a text, also the hidden ones: their texts are numbered from 1
    float widest = 0.0f;

    for (i = 0; i < PAUSE_OBJECTIVE_COUNT; i++) {
        char path[128];

        sprintf(path, "PauseMenu/Objectives/%s/%d", name, text_count + 1);

        int number = RS_textFindNumber(path);
        const Text *text = RS_textGetByNumber(number);

        if (pause_screen.hidden_objectives & 1 << i || number < 0) {
            delete pause_screen.objective_images[i];
            pause_screen.objective_images[i] = 0;
            pause_screen.objective_heights[i] = 0.0f;
            if (number >= 0)
                text_count++;
        } else {
            image = pause_screen.objective_images[i];

            if (!image)
                image = pause_screen.objective_images[i] = new TextImage(-1, 1);
            RS_textImageSetFont(image, RS_textGetLoadedFont(text));
            RS_textImageSetPosition(image, 0.0f, 0.0f);
            RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
            if (!(pause_screen.done_objectives & 1 << i))
                RS_textImageSetColor(image, 0, pause_line_color.r, pause_line_color.g, pause_line_color.b, pause_line_color.a);
            else
                RS_textImageSetColor(image, 0, done_objective_color.r, done_objective_color.g, done_objective_color.b, done_objective_color.a);
            RS_textImageSetShadow(image, 1, 3.0f, 2.0f, 0.5f);
            RS_textImageSetSize(image, objective_text_size);
            RS_textImageSetSpacing(image, 0.0f, objective_line_space);
            RS_textImageSetWrap(image, 1, objective_line_width);
            RS_textImageSetText(image, text->text);

            float low_x;
            float high_x;
            float low_y;
            float high_y;

            RS_textImageMeasure(image, &low_x, &high_x, &low_y, &high_y);
            pause_screen.objective_heights[i] = high_y - low_y;
            if (pause_screen.objective_heights[i] < objective_least_height)
                pause_screen.objective_heights[i] = objective_least_height;
            pause_screen.objective_tops[i] = low_y;
            if (high_x > widest)
                widest = high_x;
            text_count++;
        }
    }

    float mark_width = objective_mark_width * objective_mark_scale;

    widest += objective_mark_gap + mark_width;
    pause_screen.objectives_x = 0.5f - widest * 0.5f;
    pause_screen.objectives_y = 0.229f;
    objective_text_x = pause_screen.objectives_x + mark_width;

    float y = pause_screen.objectives_y;

    for (i = 0; i < PAUSE_OBJECTIVE_COUNT; i++) {
        image = pause_screen.objective_images[i];

        if (image) {
            RS_textImageSetPosition(image, objective_text_x, y - pause_screen.objective_tops[i]);
            y += pause_screen.objective_heights[i] + objective_gap;
        }
    }
    RS_pauseShowItem(PAUSE_ITEM_OBJECTIVES);
}

// Shows the objectives of the level that is played in the pause screen. The name of its folder is used if there are texts for it. The levels for two
// players have other names here, and for all others the texts of l01 are used.
void RS_pauseShowLevelObjectives()
{
    char name[256];
    int part;

    sprintf(name, "PauseMenu/Objectives/%s/1", current_level->folder);
    if (RS_textFindNumber(name) >= 0) {
        RS_pauseShowObjectives(current_level->folder);
    } else {
        switch (RS_levelHistoryGet(&part, 0)) {
        case LEVEL_NUMBER_COOP_01_DS1:
            RS_pauseShowObjectives("l01");
            break;
        case LEVEL_NUMBER_COOP_02_ISON:
            RS_pauseShowObjectives("l02");
            break;
        case LEVEL_NUMBER_COOP_03_HOTH:
            RS_pauseShowObjectives("l03");
            break;
        case LEVEL_NUMBER_COOP_04_MAW:
            RS_pauseShowObjectives("l04");
            break;
        case LEVEL_NUMBER_COOP_05_RAZOR:
            RS_pauseShowObjectives("l05");
            break;
        case LEVEL_NUMBER_COOP_06_KOTHLIS:
            RS_pauseShowObjectives("l06");
            break;
        case LEVEL_NUMBER_COOP_07_ACADEMY:
            RS_pauseShowObjectives("l07");
            break;
        case LEVEL_NUMBER_COOP_08_BESPIN:
            RS_pauseShowObjectives(part == 0 ? "l08.1" : "l08.2");
            break;
        case LEVEL_NUMBER_COOP_09_ENDOR:
            RS_pauseShowObjectives("l09");
            break;
        case LEVEL_NUMBER_COOP_10_DS2:
            RS_pauseShowObjectives("l10");
            break;
        case LEVEL_NUMBER_COOP_11_FALCON_GUNNER:
            RS_pauseShowObjectives("b01");
            break;
        case LEVEL_NUMBER_COOP_12_ASTEROIDS:
            RS_pauseShowObjectives("b02");
            break;
        case LEVEL_NUMBER_COOP_15_ENDURANCE:
            RS_pauseShowObjectives("b05");
            break;
        default:
            RS_pauseShowObjectives("l01");
            break;
        }
    }
}

static inline void RS_fadeColor(Color &result, const Color &color, float opacity)
{
    result = color;
    result.a = (unsigned char)((float)color.a * opacity);
}

// Draws the marks in front of the objectives in the pause screen: a check for those that are done, else a bullet. Each has a shadow.
void RS_pauseDrawObjectiveMarks()
{
    float opacity = pause_screen.opacity;
    Color open_color;
    Color shadow_color;
    Color done_color;
    RS_fadeColor(open_color, pause_line_color, opacity);
    RS_fadeColor(shadow_color, objective_shadow_color, opacity);
    RS_fadeColor(done_color, done_objective_color, opacity);
    float y = pause_screen.objectives_y - 0.0042f;

    for (int i = 0; i < PAUSE_OBJECTIVE_COUNT; i++) {
        if (pause_screen.objective_images[i]) {
            if (!(pause_screen.done_objectives & 1 << i)) {
                RS_imageDraw(&pause_screen.open_mark, pause_screen.objectives_x + objective_mark_width * 0.1f, y + objective_mark_height * 0.1f,
                    objective_mark_width * objective_mark_scale, -objective_mark_height * objective_mark_scale, 0, &shadow_color, 0);
                RS_imageDraw(&pause_screen.open_mark, pause_screen.objectives_x, y, objective_mark_width * objective_mark_scale,
                    -objective_mark_height * objective_mark_scale, 0, &open_color, 0);
            } else {
                RS_imageDraw(&pause_screen.done_mark, pause_screen.objectives_x + objective_mark_width * 0.1f, y + objective_mark_height * 0.1f,
                    objective_mark_width * objective_mark_scale, -objective_mark_height * objective_mark_scale, 0, &shadow_color, 0);
                RS_imageDraw(&pause_screen.done_mark, pause_screen.objectives_x, y, objective_mark_width * objective_mark_scale,
                    -objective_mark_height * objective_mark_scale, 0, &done_color, 0);
            }
            y += pause_screen.objective_heights[i] + objective_gap;
        }
    }
}

// Whether the cursor of a menu of the pause screen goes down now: at once when a button or stick is pushed, again after a second, then four times a
// second. A stick that is only pushed halfway takes longer.
//
// This and the next functions look at all controllers up to the last one that may be used here.
int RS_pauseCursorGoesDown(float seconds)
{
    int is_moved = 0;
    float speed = 0.0f;
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        float stick;

        RS_padGetAxis(i, &stick, PAD_STICK_Y);
        if (RS_padGet(i)->buttons & PAD_BUTTON_DOWN) {
            speed = 1.0f;
        } else if (stick > 0.25f) {
            speed = RS_abs(stick);
        } else {
            pause_down_delays[i] = -1.0f;
            speed = 0.0f;
        }

        if (speed != 0.0f) {
            if (pause_down_delays[i] < 0.0f) {
                pause_down_delays[i] = 1.0f;
                is_moved = 1;
            }
            if ((pause_down_delays[i] -= speed * seconds) <= 0.0f) {
                pause_down_delays[i] = 0.25f;
                is_moved = 1;
            }
        }
    }
    return is_moved;
}

// Whether the cursor of a menu of the pause screen goes up now.
int RS_pauseCursorGoesUp(float seconds)
{
    int is_moved = 0;
    float speed = 0.0f;
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        float stick;

        RS_padGetAxis(i, &stick, PAD_STICK_Y);
        if (RS_padGet(i)->buttons & PAD_BUTTON_UP) {
            speed = 1.0f;
        } else if (stick < -0.25f) {
            speed = RS_abs(stick);
        } else {
            pause_up_delays[i] = -1.0f;
            speed = 0.0f;
        }

        if (speed != 0.0f) {
            if (pause_up_delays[i] < 0.0f) {
                pause_up_delays[i] = 1.0f;
                is_moved = 1;
            }
            if ((pause_up_delays[i] -= speed * seconds) <= 0.0f) {
                pause_up_delays[i] = 0.25f;
                is_moved = 1;
            }
        }
    }
    return is_moved;
}

// Whether the cursor of a menu of the pause screen goes left now.
int RS_pauseCursorGoesLeft(float seconds)
{
    int is_moved = 0;
    float speed = 0.0f;
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        float stick;

        RS_padGetAxis(i, &stick, PAD_STICK_X);
        if (RS_padGet(i)->buttons & PAD_BUTTON_LEFT) {
            speed = 1.0f;
        } else if (stick < -0.25f) {
            speed = RS_abs(stick);
        } else {
            pause_left_delays[i] = -1.0f;
            speed = 0.0f;
        }

        if (speed != 0.0f) {
            if (pause_left_delays[i] < 0.0f) {
                pause_left_delays[i] = 1.0f;
                is_moved = 1;
            }
            if ((pause_left_delays[i] -= speed * seconds) <= 0.0f) {
                pause_left_delays[i] = 0.25f;
                is_moved = 1;
            }
        }
    }
    return is_moved;
}

// Whether the cursor of a menu of the pause screen goes right now.
int RS_pauseCursorGoesRight(float seconds)
{
    int is_moved = 0;
    float speed = 0.0f;
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        float stick;

        RS_padGetAxis(i, &stick, PAD_STICK_X);
        if (RS_padGet(i)->buttons & PAD_BUTTON_RIGHT) {
            speed = 1.0f;
        } else if (stick > 0.25f) {
            speed = RS_abs(stick);
        } else {
            pause_right_delays[i] = -1.0f;
            speed = 0.0f;
        }

        if (speed != 0.0f) {
            if (pause_right_delays[i] < 0.0f) {
                pause_right_delays[i] = 1.0f;
                is_moved = 1;
            }
            if ((pause_right_delays[i] -= speed * seconds) <= 0.0f) {
                pause_right_delays[i] = 0.25f;
                is_moved = 1;
            }
        }
    }
    return is_moved;
}

// Divides more of a pool of the pause screen into blocks: saves what is there and adds a free block, or makes the last one larger if
// that is free. Returns 0 if the pool is too small.
int RS_pausePoolGrow(PausePool *pool, unsigned int size)
{
    PauseBlock *last;

    size = (size + 63) & ~31; // with room for a PauseBlock
    last = 0;
    if (pool->used_size) {
        last = pool->blocks;
        while (!last->is_last)
            last = last->next;
        if (last->is_free)
            size -= last->size;
    }
    if (pool->used_size + size > pool->size)
        return 0;

    SavedMemory *saved = (SavedMemory *)RS_memAlloc(size + 16, MEMORY_FLAG_UNUSED_1);

    saved->next = pool->saved;
    if (saved->next)
        saved->next->previous = saved;
    saved->previous = 0;
    pool->saved = saved;
    saved->size = size;
    saved->place = pool->memory + pool->used_size;
    RS_memCopy(saved->data, saved->place, size);
    pool->used_size += size;

    if (!last) {
        last = pool->blocks;
        last->previous = last->next = 0;
        last->is_last = last->is_free = 1;
        last->size = 0;
    } else if (!last->is_free) {
        PauseBlock *block = (PauseBlock *)&last->bytes[last->size];

        last->is_last = 0;
        block->is_last = block->is_free = 1;
        block->size = 0;
        block->previous = last;
        block->next = 0;
        last->next = block;
        last = block;
    }
    last->size += size;
    return 1;
}

// Turns on a pool; nothing of it is divided into blocks yet.
inline void RS_initPool(PausePools *pools, int index, void *memory, unsigned int size)
{
    PausePool *pool = &pools->pools[index];

    pool->used_size = 0;
    pool->memory = (unsigned char *)memory;
    pool->size = size;
    pool->saved = 0;
    pool->is_on = 1;
}

// Makes room for the pause screen: takes all but 128 KB of the buffer for the commands of the graphics chip, or half of it if it is smaller, and the
// memory of two textures of the level. What is in these is saved when it is needed, see RS_pausePoolGrow. RS_pausePoolsAddTextureMemory adds pool 0.
void RS_pausePoolsInit()
{
    char name[64];
    unsigned int size;

    pause_pools.pools[0].is_on = 0;
    pause_pools.pools[1].is_on = 0;
    pause_pools.pools[2].is_on = 0;
    pause_pools.pools[3].is_on = 0;
    RS_targetDisplaysFreePictures(&target_display_switch);

    unsigned int room = RS_gfxFifoGetSize();

    if (room > 0x20000)
        room -= 0x20000;
    else
        room >>= 1;

    void *memory = RS_gfxFifoTakeMemory(room);

    pause_pools.pixels = memory;
    RS_initPool(&pause_pools, 1, memory, room);
    // All of this one is a free block at once: nothing in it has to be saved.
    pause_pools.pools[1].used_size = pause_pools.pools[1].size;
    pause_pools.pools[1].blocks->previous = pause_pools.pools[1].blocks->next = 0;
    pause_pools.pools[1].blocks->is_free = 1;
    pause_pools.pools[1].blocks->is_last = 1;
    pause_pools.pools[1].blocks->size = pause_pools.pools[1].size;

    void *texture = RS_textureFind("tpool00_tpd", &size);
    if (texture)
        RS_initPool(&pause_pools, 2, texture, size);
    sprintf(name, "tpool%02ld_tpd", RS_levelGetPart(current_level) + 1);
    void *other_texture = RS_textureFind(name, &size);
    if (other_texture)
        RS_initPool(&pause_pools, 3, other_texture, size);
}

// Takes a free block, or the first part of one.
inline void *RS_takeBlock(PausePool *pool, unsigned int size)
{
    if (!pool->used_size)
        return 0;

    PauseBlock *block = pool->blocks;

    while (block) {
        unsigned int whole_size = size + sizeof(PauseBlock);

        if (block->is_free && block->size - sizeof(PauseBlock) >= size) {
            unsigned int rest = block->size - whole_size;

            if (rest > 64) {
                unsigned char *place = &block->bytes[block->size];

                place -= rest;

                PauseBlock *other = (PauseBlock *)place;

                other->is_free = 1;
                other->size = rest;
                other->is_last = block->is_last;
                other->previous = block;
                other->next = block->next;
                if (other->next)
                    other->next->previous = other;
                block->next = other;
                block->size -= rest;
                block->is_last = 0;
            }
            block->is_free = 0;
            return block + 1;
        }
        if (block->is_last)
            break;
        block = block->next;
    }
    return 0;
}

// Gives memory of the pause screen, from the first pool that has room; if need be more of a pool is divided into blocks. If that isn't enough either, it
// comes from the memory of the game.
void *RS_pAllocMalloc(unsigned int size)
{
    int i;

    size = (size + 31) & ~31;
    for (i = 0; i < PAUSE_POOL_COUNT; i++) {
        if (pause_pools.pools[i].is_on) {
            void *memory = RS_takeBlock(&pause_pools.pools[i], size);

            if (memory)
                return memory;
        }
    }
    for (i = 0; i < PAUSE_POOL_COUNT; i++) {
        if (pause_pools.pools[i].is_on && RS_pausePoolGrow(&pause_pools.pools[i], size)) {
            void *memory = RS_takeBlock(&pause_pools.pools[i], size);

            if (memory)
                return memory;
        }
    }
    RS_debugPrint("_pAllocMalloc(%d) - emergency alloc\n", size);
    return RS_memAlloc(size, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
}

// Gives back memory of the pause screen. Free blocks next to it become one with it.
void RS_pAllocFree(void *memory)
{
    if (!memory)
        return;

    unsigned int i;

    for (i = 0; i < PAUSE_POOL_COUNT; i++) {
        unsigned char *start = pause_pools.pools[i].memory;
        unsigned char *end = start + pause_pools.pools[i].used_size;

        if (memory >= start && memory < end)
            break;
    }
    if (i >= PAUSE_POOL_COUNT) {
        RS_memFree(memory);
        return;
    }

    PauseBlock *block = (PauseBlock *)memory - 1;
    PauseBlock *other = block->next;

    if (other && other->is_free) {
        block->next = other->next;
        if (block->next)
            block->next->previous = block;
        block->size += other->size;
        block->is_last = other->is_last;
    }
    other = block->previous;
    if (other && other->is_free) {
        other->next = block->next;
        if (other->next)
            other->next->previous = other;
        other->size += block->size;
        other->is_last = block->is_last;
        block = other;
    }
    block->is_free = 1;
}

// Forbids to open the pause screen, or allows it.
void RS_pauseSetForbidden(int is_forbidden)
{
    pause_screen.is_forbidden = is_forbidden;
}

// Whether the pause screen is open or about to open.
int RS_pauseIsOpenOrOpening()
{
    if (pause_screen.is_opening || pause_screen.is_open)
        return 1;
    return 0;
}

// Closes the pause screen at once if it is still open: the level is over.
void RS_pauseCloseNow()
{
    if (!pause_screen.is_open)
        return;
    pause_screen.menu_shown = 0.0f;
    RS_pauseEndScreen();
    RS_pauseScreenRun();
    RS_textureStreamingSetPaused(1);
}

// Draws the last pass of the pause screen: the texts, the marks of the objectives and the bar for a volume. For the movies of a script it is
// the movie and the texts.
void RS_pauseDrawForeground(int, Viewport *viewport, ViewCamera *)
{
    if (pause_screen.is_script_movie || pause_screen.unk_1c) {
        if (pause_screen.has_movie)
            RS_movieShadersDraw(viewport);
        RS_textImagesDraw(viewport, -1, 0, 0, 0);
    } else {
        float projection[4][4];

        RS_textImagesDraw(viewport, -1, 0, 0, 0);
        RS_mtx44Ortho(projection, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
        RS_viewportPushProjection(viewport, projection, 1, 1);
        RS_shadingResetMaterial(shading_state);
        RS_pauseDrawObjectiveMarks();
        if (pause_screen.volume_shown != 0.0f)
            RS_pauseDrawVolumeBar();
        RS_viewportPopProjection(viewport, 1);
    }
}

// The movies of the pause screen get their memory from this.
void *RS_pauseMovieAlloc(unsigned int size)
{
    return RS_pAllocMalloc(size);
}

// The movies of the pause screen give back their memory with this.
void RS_pauseMovieFree(void *memory)
{
    RS_pAllocFree(memory);
}

// Whether START was pressed on one of the controllers in use, while Z is not held.
int RS_pauseIsStartPressed(float)
{
    int is_pressed = 0;
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        if (RS_pauseNeedsZ()) {
            if ((RS_padGet(i)->new_buttons & PAD_BUTTON_START) && (RS_padGet(i)->buttons & PAD_TRIGGER_Z))
                is_pressed = 1;
        } else {
            if ((RS_padGet(i)->new_buttons & PAD_BUTTON_START) && !(RS_padGet(i)->buttons & PAD_TRIGGER_Z))
                is_pressed = 1;
        }
    }
    return is_pressed;
}

// Whether A was pressed on one of the controllers in use.
int RS_pauseIsAPressed(float)
{
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        if (RS_padGet(i)->new_buttons & PAD_BUTTON_A)
            return 1;
    }
    return 0;
}

// Whether B was pressed on one of the controllers in use.
int RS_pauseIsBPressed(float)
{
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        if (RS_padGet(i)->new_buttons & PAD_BUTTON_B)
            return 1;
    }
    return 0;
}

// How far the sticks of all these controllers are to the right, added up.
float RS_pauseGetStickX()
{
    float sum = 0.0f;
    unsigned int controllers = current_game->controllers;

    for (int i = 0; controllers; i++, controllers >>= 1) {
        float value;

        RS_padGetAxis(i, &value, PAD_STICK_X);
        sum += value;
    }
    return sum;
}

// Whether the picture is drawn in a display mode in which the game can't be paused.
int RS_pauseIsForbiddenInMode()
{
    const char *name = main_renderer->display_modes[main_renderer->display_mode].name;

    if (!RS_stringCompareNoCase(name, "game_nrm_1vp"))
        return 0;
    if (!RS_stringCompareNoCase(name, "game_nrm_2vp"))
        return 0;
    if (!RS_stringCompareNoCase(name, "frontend_aa"))
        return 0;
    return 1;
}

// Lets the pause screen use the buffer of the texture streaming, too, if that can give it away.
void RS_pausePoolsAddTextureMemory()
{
    unsigned char *memory;
    unsigned int size;

    if (!RS_textureStreamingStealBuffer(&memory, &size))
        return;

    PausePool *pool = &pause_pools.pools[0];

    pool->memory = memory;
    pool->used_size = pool->size = size;
    pool->saved = 0;
    pool->is_on = 1;
    pool->blocks->previous = pool->blocks->next = 0;
    pool->blocks->is_free = 1;
    pool->blocks->is_last = 1;
    pool->blocks->size = pool->size;
}

// Gives back the memory that the pause screen has used, and puts back what was saved of it.
void RS_pausePoolsFree()
{
    for (int i = 0; i < PAUSE_POOL_COUNT; i++) {
        if (!pause_pools.pools[i].is_on)
            continue;

        PausePool *pool = &pause_pools.pools[i];

        if (pool->used_size) {
            SavedMemory *saved = pool->saved;

            while (saved) {
                SavedMemory *next = saved->next;

                RS_memCopy(saved->place, saved->data, saved->size);
                RS_memFree(saved);
                saved = next;
            }
            pool->used_size = 0;
            pool->saved = 0;
        }
        pause_pools.pools[i].is_on = 0;
    }
    RS_gfxFifoGiveBackMemory(pause_pools.pixels);
}

#include "asteroids/asteroid_field.h"
#include "asteroids/asteroids.h"
#include "audio/audio.h"
#include "audio/events.h"
#include "audio/level_audio.h"
#include "cutscene/cutscene.h"
#include "data/data_manager.h"
#include "graphics/view.h"
#include "hud/captions.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "levels/level_versus.h"
#include "main/game_state.h"
#include "main/license_screen.h"
#include "main/main_loop.h"
#include "main/message_box.h"
#include "main/program_settings.h"
#include "main/saved_game.h"
#include "menus/frontend.h"
#include "models/model.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "shading/text_images.h"
#include "shading/texts.h"
#include "shading/texture_priority.h"
#include "stdlib.h"
#include "system/array_code.h"
#include "system/debug_text.h"
#include "system/package_start.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"
#include "weapons/weapon_frame.h"

extern "C" {

// The game itself: gets everything ready, loads what stays in memory, then plays one level after another. It never returns.
void RS_gameMain()
{
    RS_randResetSeed();
    RS_debugTextInit();
    RS_debugTextSetOn(false);
    RS_debugTextSetDistances(1.2f, 0.5f, 5.0f, 50.0f, 1000.0f);
    RS_renderInit();

    int read[2]; // the two numbers of a DiscThreadSettings

    RS_programGetSetting(SETTING_DISC_THREAD, read, sizeof(read));

    DiscThreadSettings settings;

    settings.slot_count = read[0];
    settings.memory_size = read[1];
    RS_gsysstreamInit(&settings);
    RS_streamPrioritiesInit();
    RS_gamehubInit();
    RS_dataManInit();
    RS_textsLoad();
    RS_messageBoxInit();
    RS_licenseScreenInit();
    RS_licenseScreenCreate();
    RS_messageBoxAllowVideoQuestion();
    RS_gsysInitResources(resource_list, sizeof(resource_list));

    packages_loading = 6;
    RS_gsysRegisterResource("lvl01", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl02", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl03", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl04", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl05", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl06", RS_gamePackageLoaded);
    RS_licenseScreenWait(&packages_loading, 0, 0);
    packages_loading = 7;
    RS_gsysRegisterResource("lvl07", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl08", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl09", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl10", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl11", RS_gamePackageLoaded);
    RS_gsysRegisterResource("lvl12", RS_gamePackageLoaded);
    RS_gsysRegisterResource("main", RS_gamePackageLoaded);
    RS_licenseScreenWait(&packages_loading, 0, 0);

    RS_levelFoldersInit();
    RS_modelsInit();
    texture_manager = new TextureManager;
    texture_priorities = new TexturePriorities(1.15f, 0.975f, 0.1f);

    char file[80];
    char name[80];

    // this one is there for each language; if not, the English one is taken
    sprintf(file, "staticGame/%s", RS_gamehubGetLanguageCode(SETTING_LANGUAGE));
    sprintf(name, "staticGame_%s", RS_gamehubGetLanguageCode(SETTING_LANGUAGE));
    if (RS_gsysProbeResource(file, 0) != 1) {
        RS_gsysStrcpy(file, "staticGame/us");
        RS_gsysStrcpy(name, "staticGame_us");
    }
    RS_packageLoad(file, name, PACKAGE_REGISTER | PACKAGE_DONT_WAIT, 0, 0);
    RS_packageLoad("levelInfo", "level_info", PACKAGE_DONT_WAIT, 0, 0);
    RS_packageLoad("frontend_lvl/00", "frontend.00", PACKAGE_REGISTER | PACKAGE_DONT_WAIT, 0, 0);
    RS_packageLoad("frontend_lvl/05", "frontend.05", PACKAGE_REGISTER | PACKAGE_DONT_WAIT, 0, 0);
    RS_levelSetNext(LEVEL_NUMBER_FRONTEND, 4); // the menus' part 4 is the intro
    RS_licenseScreenWait(0, 0, true);
    RS_eventManagerCreate();
    RS_audioInit(-1);
    RS_gameInitPermanent();
    RS_licenseScreenRun();
    RS_saveLoad(&current_saved_game);

    unsigned int memory = RS_memGetFreePhysical();

    fn_80004F1C();
    RS_debugPrint("initial available memory: %ldk\n", memory / 1024);

    for (;;) {
        current_game = (Global_800A0908 *)RS_levelCreateNext();
        current_level = dynamic_cast<GAMElevel *>(RS_getGame());
        frontend_level = dynamic_cast<LEVEL_frontend *>(RS_getGame());
        versus_level = dynamic_cast<LEVELversus *>(RS_getGame());
        RS_livesReset(&player_lives);
        RS_livesSet(&player_lives, 0, 2);
        RS_livesSet(&player_lives, 1, 2);

        int next_step; // NEXT_STEP_...

        do { // one part of the level
            RS_setFrameState(FRAME_NONE);
            RS_gameSettingsInit(RS_getGame());
            RS_getGame()->RS_overrideDefaults();
            RS_getGame()->RS_loadFiles();
            RS_dataManSetPaused(false);
            RS_loadingShowPicture();
            RS_bundlesFreeKept(&bundle_manager);
            RS_getGame()->RS_levelStart();
            RS_messageBoxSetMode(MESSAGE_BOX_IN_LEVEL);
            RS_cutsceneWaitForPicture();
            while (!RS_gamehubWasEndRequested() || !RS_gamehubIsEndPossible())
                RS_gameRunFrame(RS_getGame());
            RS_messageBoxSetMode(MESSAGE_BOX_NO_LEVEL);
            RS_setFrameState(FRAME_LEVEL_OVER);
            RS_pauseCloseNow();
            RS_frameQueueWaitForLastPicture();
            if (RS_getGame()->RS_isPlaying())
                RS_csServicesStop(RS_getGame()->RS_getCutscenes(), 0);
            RS_getGame()->RS_free();
            RS_getGame()->RS_freeFiles();
            RS_getGame()->RS_end();
            RS_memFreeAllDelayed();
            next_step = RS_getGame()->RS_getNextStep();
        } while (next_step == NEXT_STEP_PART);
        if (next_step == NEXT_STEP_RESTART)
            RS_consoleReset(0, 0);

        int next_level;
        int next_part;

        if (RS_gameChooseNextLevel(current_level, next_step, &next_level, &next_part))
            RS_levelSetNext(next_level, next_part);
        delete RS_getGame();
        current_game = 0;
        RS_memFreeAllDelayed();
    }
}

// Runs the game for one frame: reads the controllers, updates everything, and draws it. While the pause screen or a message box is open, only
// that is updated.
void RS_gameRunFrame(GAME *game)
{
    float real_seconds; // these two: how long the last frame took, without and with the time scale
    float seconds;

    game->frame_state = FRAME_INPUT;
    RS_memFreeDue();
    RS_consoleResetUpdate();
    RS_padRead();
    RS_objectPurgeTypeLists();
    game->frame_state = FRAME_UPDATE;
    if (RS_pauseScreenRun()) {
        real_seconds = RS_renderAdvanceTime(0);
        seconds = real_seconds;

        game->RS_updateCameras(0.0f);
        if (!RS_messageBoxUpdate(seconds)) {
            RS_gamehubApplyTimeScale(&seconds);
            if (!RS_pauseUpdate(real_seconds)) {
                RS_captionsUpdate(&caption_queue, seconds);
                RS_eventManagerUpdate(event_manager, seconds);
                RS_audioUpdate(seconds);
                RS_textImagesUpdateAnimations(seconds);
            }
            RS_gamehubUpdate(real_seconds);
        }
    } else {
        RS_csServicesTick(game->RS_getCutscenes());

        int is_running = RS_gameFlagsTest(GAME_FLAGS_STOPPED) ^ 1;

        real_seconds = RS_renderAdvanceTime(is_running);
        seconds = real_seconds;
        if (RS_messageBoxUpdate(seconds))
            is_running = false;
        RS_gamehubApplyTimeScale(&seconds);
        if (seconds <= 0.0f)
            is_running = false;
        if (is_running)
            RS_aiLevelUpdate(seconds);
        RS_csServicesUpdate(game->RS_getCutscenes(), is_running ? seconds : 0.0f);
        game->RS_update(seconds, is_running ^ 1);
        RS_eventManagerUpdate(event_manager, seconds);
        RS_audioUpdate(seconds);
        if (is_running) {
            RS_laserHitsSendMessages();
            RS_objectUpdateAllOfType(GRP_AI, seconds);
            RS_objectUpdateAllOfType(GRP_CRAFT_SWITCH, seconds);
            RS_objectUpdateAllOfType(GRP_SKY, seconds);
            RS_objectUpdateAllOfType(GRP_TOWCABLE, seconds);
            RS_objectUpdateAllOfType(GRP_HARMLESS, seconds);
            RS_weaponSystemUpdate(seconds);
            RS_objectUpdateAllOfType(GRP_PARTICLE_EMITTERS, seconds);
            RS_asteroidsUpdate(seconds);
            RS_asteroidDustUpdate(seconds);
            RS_asteroidStreamsUpdate(seconds);
        } else {
            seconds = 0.0f;
            RS_laserHitsClear();
        }
        RS_scriptRunOnceScripts();
        RS_objectUpdateNew(seconds);
        RS_tilesUpdate(seconds);
        RS_landscapeUpdate(seconds);
        RS_vegetationUpdateSway(seconds);
        RS_vegTypesUpdate(seconds);
        RS_portalsUpdate(seconds);
        RS_gamehubUpdate(real_seconds);
        game->RS_updateCameras(seconds);
        RS_csServicesMoveCameras(game->RS_getCutscenes());
        RS_camerasUpdateAll(false);
        game->frame_state = FRAME_LIGHTS;
        if (game->RS_isPlaying())
            RS_csServicesSetLights(game->RS_getCutscenes());
        else
            game->RS_setLights();
        RS_objectDrawAllOfType(GRP_ADD_LIGHTS, DRAW_LIGHTS);
        RS_laserShotsUpdate(seconds);
        RS_fxUpdate(seconds);
    }
    game->frame_state = FRAME_DRAW;
    RS_renderFrame(game->is_picture_hidden);
    game->frame_state = FRAME_END;
    RS_fxClearFrameLists();
    RS_dataManGetProgress();
    RS_textureStreamingUpdate();
}

// Chooses which level comes after one that is over, and with which of its parts it starts. next_step: what GAME::RS_getNextStep has said. Returns 0 if the
// same level starts again. The parts of the menus are: 0 the main menu, 1 the levels for two players, 2 the levels for one player.
int RS_gameChooseNextLevel(GAMElevel *level, int next_step, int *next_level, int *next_part)
{
    int is_new = false;

    *next_level = RS_levelHistoryGet(0, 0);
    if (*next_level == LEVEL_NUMBER_HANGAR_IMPERIAL) { // where the arcade games stand
        if (level->end_state == LEVEL_END_WON) {
            *next_level = LEVEL_NUMBER_ARCADE;
            *next_part = 0;
            is_new = true;
        } else if (next_step != NEXT_STEP_SAME_LEVEL) {
            RS_frontendSetLevelWon(true);
            *next_level = LEVEL_NUMBER_FRONTEND;
            *next_part = 0;
            is_new = true;
        }
    } else if (*next_level == LEVEL_NUMBER_ARCADE) {
        if (next_step != NEXT_STEP_SAME_LEVEL) {
            RS_buildHangar(LEVEL_NUMBER_ARCADE, next_level, 0);
            *next_part = 0;
            is_new = true;
        }
    } else if (*next_level == LEVEL_NUMBER_HANGAR_CALAMARI || *next_level == LEVEL_NUMBER_HANGAR_HOTH || *next_level == LEVEL_NUMBER_HANGAR_YAVIN) {
        if (level->end_state == LEVEL_END_WON) {
            RS_frontendGetLastLevel(next_level, next_part);
            is_new = true;
        } else if (next_step != NEXT_STEP_SAME_LEVEL) {
            *next_level = LEVEL_NUMBER_FRONTEND;
            switch (RS_frontendGetVersusGame()->type) {
            case VERSUS_TYPE_COOP:
                *next_part = 1;
                break;
            case VERSUS_TYPE_CAMPAIGN:
                *next_part = 2;
                break;
            }
            RS_frontendSetLevelWon(false);
            is_new = true;
        }
    } else if (next_step == NEXT_STEP_MENUS) {
        *next_level = LEVEL_NUMBER_FRONTEND;
        if (RS_frontendGetVersusGame()->result == VERSUS_GIVEN_UP) { // the player has given up in the pause menu
            *next_part = 0;
            RS_frontendSetLevelWon(false);
        } else {
            *next_part = 0;
            RS_frontendSetLevelWon(level->end_state == LEVEL_END_WON);
        }
        is_new = true;
    } else if (next_step != NEXT_STEP_SAME_LEVEL) {
        *next_part = 0;
        is_new = true;
        if (!RS_frontendGetHangar(next_level))
            RS_frontendGetLastLevel(next_level, next_part);
    }
    return is_new;
}

// Gives an array of items of 4 bytes room for another number of items, as Array::RS_resize does: with keep the old items stay (as many as fit), else the
// array ends up empty.
inline void RS_resizeItems(Array4 *array, unsigned int new_capacity, int keep)
{
    if (new_capacity == array->capacity)
        return;

    if (new_capacity == 0) {
        if (array->items) {
            __builtin_vec_delete(array->items);
            array->items = 0;
        }
        array->count = 0;
        array->capacity = 0;
    } else if (array->items == 0) {
        array->items = (Item4 *)__builtin_vec_new(new_capacity * sizeof(Item4));
        array->capacity = new_capacity;
        array->count = 0;
    } else {
        unsigned int new_count = 0;
        Item4 *new_items = (Item4 *)__builtin_vec_new(new_capacity * sizeof(Item4));

        if (keep) {
            new_count = new_capacity;
            if (array->count < new_capacity)
                new_count = array->count;
            for (unsigned int i = 0; i < new_count; i++)
                new_items[i] = array->items[i];
            if (array->items)
                __builtin_vec_delete(array->items);
        } else {
            if (array->items)
                __builtin_vec_delete(array->items);
        }
        array->items = new_items;
        array->count = new_count;
        array->capacity = new_capacity;
    }
}

// Array::RS_resize for items of 4 bytes.
void RS_arrayResize(Array4 *array, unsigned int new_capacity, int keep)
{
    RS_resizeItems(array, new_capacity, keep);
}

// The same for CAMERAmanager::transitions.
void RS_resize__t5Array1ZP20CAMERAzoneTransitionUii(Array4 *array, unsigned int new_capacity, int keep)
{
    RS_resizeItems(array, new_capacity, keep);
}

// One more of the packages that the game loads when it starts is there.
void RS_gamePackageLoaded(int)
{
    packages_loading--;
}

// Before a cutscene that was requested: while the TV is still kept black, draws frames with nothing but the box for messages, until it shows them.
void RS_cutsceneWaitForPicture()
{
    if (!RS_gameIsCutsceneRequested())
        return;
    if (RS_renderCanChangeDisplayMode(main_renderer, "cutscene"))
        return;

    int is_over;

    do {
        is_over = false;
        if (RS_renderCanChangeDisplayMode(main_renderer, "cutscene"))
            is_over = true;
        RS_messageBoxUpdate(RS_frameCopierStartFrame(frame_copier));
        RS_frameCopierDrawFrame(frame_copier, RS_messageBoxDraw);
    } while (!is_over);
}

}

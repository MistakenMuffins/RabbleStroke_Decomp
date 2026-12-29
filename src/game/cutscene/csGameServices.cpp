#include "audio/audio.h"
#include "cutscene/cs_game.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "landscape/landscape.h"
#include "objects/object_table.h"
#include "shading/layered_fog.h"

// Takes the scenes of a level from the level data. They have the same numbers as the level's movies.
void CSGame::RS_load()
{
    RS_csScenesClear();
    unsigned int handle = RS_l3dFindByClass(L3D_CLASS_MOVIE_SCRIPTS, 0);
    L3DmovieScripts *scripts = (L3DmovieScripts *)RS_l3dFromHandle(handle);
    if (scripts) {
        const L3DmovieScripts::Movie *movies = scripts->movies;
        for (unsigned int i = 0; i < MOVIE_COUNT; i++) {
            const char *name = (const char *)scripts->RS_getAddress(movies[i].name);
            if (*name)
                RS_csScenesSet(i, name, scripts->RS_getScript(movies[i].start_script), scripts->RS_getScript(movies[i].end_script), scripts);
        }
    }
}

// Starts the scene that was asked for, or the first one of the queue when no other is played.
void RS_csServicesTick(CSGame *cutscenes)
{
    if (cutscenes->is_requested && !RS_renderCanChangeDisplayMode(main_renderer, "cutscene"))
        return;

    int is_first = 1; // no other scene was played just before it
    if (!RS_csServicesIsPlaying(cutscenes) && !cutscenes->is_requested && cutscenes->queue_first != cutscenes->queue_end) {
        cutscenes->scene = cutscenes->queue[cutscenes->queue_first];
        cutscenes->is_requested = 1;
        RS_gameSetCutsceneRequested(1);
        cutscenes->queue_first = (cutscenes->queue_first + 1) % CS_QUEUE_LENGTH;
    }

    if (cutscenes->is_requested) {
        cutscenes->is_requested = 0;
        if (cutscenes->queue_first == cutscenes->queue_end)
            RS_gameSetCutsceneRequested(0);
        if (RS_csScenesHas(cutscenes->scene)) {
            if (!current_game->cutscenes.RS_hasRunsOnlyScripts() || cutscenes->scene == CS_SCENE_NEXT) {
                RS_gamehubSetBrightness(1.0f);
                RS_frameQueueWaitForLastPicture();
                if (cutscenes->player) {
                    if (dynamic_cast<CSPlayer *>(cutscenes->player) && (cutscenes->scene < -3 || cutscenes->scene > -1))
                        is_first = 0;
                    RS_csServicesStop(cutscenes, is_first);
                }
                switch (cutscenes->scene) {
                case CS_SCENE_HANGAR: {
                    CSHangarPlayer *player = RS_csHangarPlayerNew();
                    cutscenes->player = player;
                    RS_csHangarPlayerStart(player);
                    break;
                }
                case CS_SCENE_NEXT:
                    if (cutscenes->queue_first == cutscenes->queue_end)
                        break;
                    cutscenes->scene = cutscenes->queue[cutscenes->queue_first];
                    cutscenes->queue_first = (cutscenes->queue_first + 1) % CS_QUEUE_LENGTH;
                    // and starts that
                default: {
                    RS_layeredFogPushConfig();
                    RS_cameraSaveEffects(RS_viewGet(0)->camera);
                    CSPlayer *player = RS_csPlayerNew();
                    cutscenes->player = player;
                    player->RS_setScene(cutscenes->scene);
                    RS_landscapeCacheBreakOffJump();
                    if (is_first) {
                        const char *display_mode = RS_csPlayerGetDisplayMode(player);
                        cutscenes->unk_34 = 0;
                        RS_renderPushDisplayMode(main_renderer, display_mode, -1.0f, -1.0f, 0, 0);
                    }
                    RS_csPlayerLoadScene(player, cutscenes->scene);
                    RS_audioSetStartDelay(1);
                    cutscenes->loaded_scene = cutscenes->scene;
                }
                }
            } else {
                RS_csPlayerRunScripts(cutscenes->scene);
                cutscenes->scene = CS_SCENE_NEXT;
                cutscenes->loaded_scene = -1;
            }
        }
    }

    if (RS_gameIsCutsceneRequested() && !cutscenes->is_requested && cutscenes->queue_first == cutscenes->queue_end)
        RS_gameSetCutsceneRequested(0);
}

// Constructor of what plays the cutscenes of a level.
CSGame::CSGame()
{
    player = 0;
    scene = 0;
    loaded_scene = 0;
    is_requested = 0;
    runs_only_scripts = 0;
    is_cutscene_skipped = 0;
    queue_first = 0;
    queue_end = 0;
    unk_34 = 0;
    RS_memClear(&start, sizeof(start));
}

// Destructor of the cutscenes of a level: nothing to clean up. The destructors of all levels call it.
CSGame::~CSGame()
{
}

// Puts a scene at the end of the queue, unless that is full.
void RS_csServicesQueue(CSGame *cutscenes, int cutscene)
{
    int next = (cutscenes->queue_end + 1) % CS_QUEUE_LENGTH;
    if (next != cutscenes->queue_first) {
        cutscenes->queue[cutscenes->queue_end] = cutscene;
        cutscenes->queue_end = next;
        RS_gameSetCutsceneRequested(1);
    }
}

// Asks for a scene, unless another one was asked for already.
void RS_csServicesPlayNow(CSGame *cutscenes, int cutscene)
{
    if (!cutscenes->is_requested) {
        cutscenes->scene = cutscene;
        cutscenes->is_requested = 1;
        RS_gameSetCutsceneRequested(1);
    }
}

// Tells whether a scene waits for its start.
int RS_csServicesIsRequested(const CSGame *cutscenes)
{
    return cutscenes->is_requested ? 1 : 0;
}

// Sets whether the players may skip the scene that is played with a button (see CSServices::RS_canSkip); 0: they may not. Only RS_csPlayerUpdate asks for that,
// so it changes nothing in the scenes of the hangar.
void RS_csServicesSkipCurrent(CSGame *cutscenes, int can_skip)
{
    if (cutscenes->player)
        cutscenes->player->RS_setCanSkip(can_skip);
}

// Removes the player of a scene and gives the camera, the fog and maybe the display mode back to the level.
void RS_csServicesStop(CSGame *cutscenes, int is_last)
{
    CSPlayer *player = dynamic_cast<CSPlayer *>(cutscenes->player);
    if (player) {
        RS_layeredFogPopConfig();
        RS_cameraRestoreEffects(RS_viewGet(0)->camera);
        if (is_last)
            RS_renderPopDisplayMode(main_renderer);
    }
    delete cutscenes->player;
    cutscenes->player = 0;
    cutscenes->loaded_scene = -1;
}

// Hides an object during the scene that is played, or shows it: see CSServices::listed.
void RS_csServicesBindObject(CSGame *cutscenes, int is_hidden, L3Dobject *l3d_obj)
{
    if (cutscenes->player)
        RS_csServicesListObject(cutscenes->player, l3d_obj, is_hidden);
}

// Hides all objects during the scene that is played, or none.
void RS_csServicesReleaseObject(CSGame *cutscenes, int is_hidden)
{
    if (cutscenes->player)
        RS_csServicesResetObjectList(cutscenes->player, is_hidden);
}

// Plays the scene on. When it is over, RS_csServicesTick is asked for the next one of the queue.
void RS_csServicesUpdate(CSGame *cutscenes, float seconds)
{
    if (cutscenes->player && !cutscenes->player->RS_update(seconds) && cutscenes->player->RS_canStartNext()) {
        cutscenes->scene = CS_SCENE_NEXT;
        cutscenes->is_requested = 1;
    }
}

// Lets the player of a scene draw.
void RS_csServicesDraw(CSGame *cutscenes, int mode)
{
    if (cutscenes->player)
        cutscenes->player->RS_draw(mode);
}

// Lets the player of a scene set the cameras.
void RS_csServicesMoveCameras(CSGame *cutscenes)
{
    if (cutscenes->player)
        cutscenes->player->RS_moveCameras();
}

// Lets the player of a scene set the lights.
void RS_csServicesSetLights(CSGame *cutscenes)
{
    if (cutscenes->player)
        cutscenes->player->RS_setLights();
}

// Tells whether a scene is played.
int RS_csServicesIsPlaying(const CSGame *cutscenes)
{
    return cutscenes->player ? 1 : 0;
}

// Tells whether the scene that is played has come to its end and the next one of the queue is waited for.
int RS_csServicesIsFinished(const CSGame *cutscenes)
{
    return cutscenes->is_requested && cutscenes->scene == CS_SCENE_NEXT;
}

// Returns how long the scene is played already, in frames; 0 without one, or in the hangar.
float RS_csServicesGetTime(const CSGame *cutscenes)
{
    if (cutscenes->player) {
        CSPlayer *player = dynamic_cast<CSPlayer *>(cutscenes->player);
        if (player)
            return RS_csPlayerGetFrame(player);
    }
    return 0.0f;
}

// Lets the player of a scene prepare the picture of a view.
void RS_csServicesDrawCameraPictures(CSGame *cutscenes)
{
    if (cutscenes->player)
        cutscenes->player->RS_drawCameraPictures();
}

// Lets the player of a scene draw something of its own. While one waits for its start, sets a value of the screen mode back instead.
void RS_csServicesDrawBeforeWorld(CSGame *cutscenes)
{
    if (cutscenes->is_requested)
        RS_screenSetBrightness(RS_screenGet(), 0.0f);
    else if (cutscenes->player)
        cutscenes->player->RS_drawBeforeWorld();
}

// Lets the player of a scene draw what lies over the picture.
void RS_csServicesDrawProjections(CSGame *cutscenes)
{
    if (cutscenes->player)
        cutscenes->player->RS_drawProjections();
}

// Forgets all that was asked for.
void CSGame::RS_reset()
{
    player = 0;
    is_requested = 0;
    queue_end = 0;
    queue_first = 0;
    is_cutscene_skipped = 0;
    loaded_scene = -1;
    scene = CS_SCENE_NEXT;
    RS_csHangarForgetPlaces();
    runs_only_scripts = 0;
}

// Whether the ambient sounds of the level go on: what the player of the scene says, or 1 without one.
int RS_csServicesHasAmbience(const CSGame *cutscenes)
{
    return cutscenes->player ? cutscenes->player->RS_hasAmbience() : 1;
}

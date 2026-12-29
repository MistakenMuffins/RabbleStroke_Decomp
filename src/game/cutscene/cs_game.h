#ifndef CS_GAME_H
#define CS_GAME_H

#include "common.h"
#include "math/vector.h"

struct CSServices;
struct L3Dobject;

// CSGame::scene. The scenes of the level itself count from 0 on.
enum {
    CS_SCENE_HANGAR = -4, // for CSHangarPlayer
    CS_SCENE_NEXT = -1 // the first one of the queue; without any the cutscenes are over
};

enum { CS_QUEUE_LENGTH = 8 };

// What a cutscene that isn't one of the level's list starts with.
struct CSStart {
    const void *data;
    Vec3 position;
};

// The cutscenes of a level.
struct CSGame;
extern "C" int RS_csServicesIsPlaying(const CSGame *cutscenes); // whether one is played

struct CSGame {
    CSServices *player; // plays the scene, or 0
    int scene; // the one that was asked for last, or CS_SCENE_...
    int loaded_scene; // that player has, or -1
    unsigned char is_requested; // scene starts as soon as it can
    unsigned char runs_only_scripts; // scenes are not shown, only their scripts run
    unsigned char is_cutscene_skipped; // a condition of the scripts asks for it (RS_scriptRun)
    unsigned char queue_first;
    unsigned char queue_end;
    unsigned char unk_11[0x14 - 0x11];
    int queue[CS_QUEUE_LENGTH]; // scenes that play later
    unsigned char unk_34;
    unsigned char unk_35[0x38 - 0x35];
    CSStart start; // for the scenes -2 and -3

    CSGame() NAMED(CSGame__ctor);
    ~CSGame();
    void RS_reset() NAMED(CSGame__RS_reset); // at the start of a level
    void RS_load() NAMED(CSGame__RS_load); // when everything else of a part of a level is loaded

    CSGame *RS_getCutscenes() { return this; } // for the classes of levels, which are based on this.
    int RS_hasRunsOnlyScripts() const { return runs_only_scripts ? 1 : 0; }
    int RS_isPlaying() const { return RS_csServicesIsPlaying(this); }
};

// A scene of the level that is loaded (L3DmovieScripts).
struct CSSceneEntry {
    const char *name; // 0: there is none with this number
    const void *start_script; // these two can be 0
    const void *end_script;
    L3Dobject *sender; // for both: the L3DmovieScripts
};

enum { CS_SCENE_COUNT = 32 };

extern "C" {

extern CSSceneEntry cutscene_scenes[CS_SCENE_COUNT];

void RS_gameSetCutsceneRequested(int is_requested);

// All of these are for the cutscenes of the level that is played.
void RS_csServicesTick(CSGame *cutscenes); // for one frame: starts what was asked for
void RS_csServicesStop(CSGame *cutscenes, int is_last); // is_last: the display mode of before comes back, too
void RS_csServicesUpdate(CSGame *cutscenes, float seconds); // plays on
int RS_csServicesIsRequested(const CSGame *cutscenes); // returns is_requested
int RS_csServicesIsFinished(const CSGame *cutscenes); // whether the one that is played has come to its end, and no other was asked for by its number
float RS_csServicesGetTime(const CSGame *cutscenes); // how long it plays already, or 0
int RS_csServicesHasAmbience(const CSGame *cutscenes); // see CSServices::RS_hasAmbience; 1 while none is played
// Sets whether the players may skip the scene that is played (see CSServices::RS_canSkip); 0: they may not.
void RS_csServicesSkipCurrent(CSGame *cutscenes, int can_skip);
void RS_csServicesQueue(CSGame *cutscenes, int cutscene); // plays it when the others are over
void RS_csServicesPlayNow(CSGame *cutscenes, int cutscene); // asks for its start, also while one is played; does nothing if one waits for its start already
void RS_csServicesReleaseObject(CSGame *cutscenes, int is_hidden); // forgets the list of RS_csServicesBindObject; hides all objects or none
void RS_csServicesBindObject(CSGame *cutscenes, int is_hidden, L3Dobject *l3d_obj); // hides objects in a cutscene, or shows them
// For the steps of drawing a frame, see CSServices.
void RS_csServicesDraw(CSGame *cutscenes, int mode);
void RS_csServicesMoveCameras(CSGame *cutscenes);
void RS_csServicesSetLights(CSGame *cutscenes);
void RS_csServicesDrawCameraPictures(CSGame *cutscenes);
void RS_csServicesDrawBeforeWorld(CSGame *cutscenes);
void RS_csServicesDrawProjections(CSGame *cutscenes);

int RS_csScenesHas(int scene); // whether there is this scene
void RS_csScenesClear(); // forgets all scenes
void RS_csScenesSet(int scene, const char *name, const void *start_script, const void *end_script, L3Dobject *sender); // sets one

}

#endif

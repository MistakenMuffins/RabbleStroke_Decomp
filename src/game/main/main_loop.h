#ifndef MAIN_LOOP_H
#define MAIN_LOOP_H

#include "data/bundle_manager.h"
#include "data/data_manager.h"
#include "audio/events.h"
#include "levels/level.h"
#include "audio/level_audio.h"
#include "main/license_screen.h"
#include "main/message_box.h"
#include "player/player.h"

// What only the main loop calls.

// Where the main loop is in a frame: GAME::frame_state.
enum { FRAME_NONE = 0, FRAME_INPUT = 1, FRAME_UPDATE = 2, FRAME_LIGHTS = 3, FRAME_DRAW = 4, FRAME_END = 5, FRAME_LEVEL_OVER = 6 };

// What comes after a part of a level: GAME::RS_getNextStep.
enum {
    NEXT_STEP_PART = 0, // another part of the same level
    NEXT_STEP_SAME_LEVEL = 1, // the level starts again
    NEXT_STEP_MENUS = 3,
    NEXT_STEP_RESTART = 4, // the whole game starts again
    NEXT_STEP_LEVEL = 5 // another level
};

extern "C" {

int RS_gameChooseNextLevel(GAMElevel *level, int next_step, int *next_level, int *next_part); // chooses which level comes after one that is over
void RS_gameRunFrame(GAME *game); // runs the game for one frame

extern int packages_loading; // how many of the packages are still being loaded
void RS_gamePackageLoaded(int result); // one more is loaded
void RS_cutsceneWaitForPicture(); // before a cutscene that was requested: draws frames until the TV is not kept black any more

// The start of the game.
extern unsigned char resource_list[896]; // what is in resource.inf
void RS_renderInit(); // sets up the graphics
void RS_gamehubInit(); // which version of the game this is, its movies and its language
void RS_levelFoldersInit(); // makes the list of the level folders
void RS_modelsInit(); // sets up the models
void RS_eventManagerCreate(); // makes the manager of events
void RS_gameInitPermanent(); // what the game keeps from its start to its end
int fn_80004F1C(); // does nothing
void RS_livesReset(PlayerLives *lives); // takes all lives from both players
void RS_memFreeAllDelayed(); // frees all that RS_memFreeLater still keeps

int RS_padRead(); // reads the controllers
void RS_memFreeDue(); // once for each frame: frees what RS_memFreeLater got long enough ago
void RS_objectPurgeTypeLists(); // takes the removed objects out of the lists of all types
float RS_renderAdvanceTime(int is_running); // tells what moves in the picture how long the last frame took, and returns that
void RS_eventManagerUpdate(AUD::EVENTmanager *events, float seconds); // does nothing
void RS_aiLevelUpdate(float seconds); // what all computer-controlled objects share
void RS_laserHitsSendMessages(); // tells the objects that lasers have hit
void RS_laserHitsClear(); // forgets these hits
void RS_objectUpdateNew(float seconds); // updates the new objects
void RS_landscapeUpdate(float seconds); // the ground, its water and the clouds
void RS_vegetationUpdateSway(float seconds); // the ferns move in the wind
void RS_vegTypesUpdate(float seconds); // does nothing
void RS_portalsUpdate(float seconds); // the effects of the rooms
void RS_fxUpdate(float seconds); // the effects
void RS_fxClearFrameLists(); // forgets the flashes, glows and beams that were collected for this frame
void RS_renderFrame(int is_hidden); // draws the frame
void RS_textureStreamingUpdate(); // updates the streaming of textures

}

// Says where the main loop is in this frame, FRAME_...
inline void RS_setFrameState(int state) { RS_getGame()->frame_state = state; }

#endif

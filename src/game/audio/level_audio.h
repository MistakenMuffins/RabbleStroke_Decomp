#ifndef LEVEL_AUDIO_H
#define LEVEL_AUDIO_H

// The level as the sounds see it.

#include "audio/audio.h"
#include "globals.h"
#include "levels/level.h"

// current_game is the level that is played, like current_level; Global_800A0908 only knows some of its data. This is the class that it starts with.
inline AUD::GAMEAudioBase *RS_getLevelAudio()
{
    return (AUD::GAMEAudioBase *)current_game;
}

// The same level as the class that its dynamic_casts start from.
inline GAME *RS_getGame()
{
    return (GAME *)current_game;
}

extern "C" {

extern int level_craft_types[]; // what the next function returns
int RS_craftSelectGetTypeOfClass(unsigned short number); // the PLAYER_TYPE of a craft from its number in the files "..._info", or PLAYER_TYPE_COUNT
const int *RS_levelGetCraftTypes(GAMElevel *level, int part); // the PLAYER_TYPEs of all other craft in this part, PLAYER_TYPE_COUNT at the end; 0: the level has no file "..._info"

}

#endif

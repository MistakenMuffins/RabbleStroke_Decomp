#ifndef PLAYER_MODELS_H
#define PLAYER_MODELS_H

// The models of the craft and characters that the players are. They are not part of a level: each player has memory for what he is, and the files are
// loaded into it when he gets another craft.

#include "hud/pause.h"
#include "player/player.h"

// The files of one craft or character.
struct PlayerModels {
    int type; // a PLAYER::PLAYER_TYPE; PLAYER_TYPE_COUNT after the last one
    const char *name; // of the files: plCraft/<name>_base and plCraft/<name>_anim
    const char *model; // from outside
    const char *cockpit; // from inside, or 0
    const char *pilot; // who sits on it, or 0
    int hangars; // the hangars that it can be chosen in: IN_HANGAR_...
};

// The hangars by the numbers of their levels.
enum { IN_HANGAR_14 = 1, IN_HANGAR_11 = 2, IN_HANGAR_12 = 4, IN_HANGAR_13 = 8, IN_ANY_HANGAR = 15 };

enum { PLAYER_FILE_NAME_LENGTH = 128 };
enum {
    PLAYER_MODELS_LOADING = 255, // in player_model_use_counts: their loading has begun, but nobody uses them yet
    PLAYER_MODELS_NO_BUFFER = 255 // in player_model_buffers
};

extern "C" {

extern const PlayerModels player_models[];
extern int player_model_types[2]; // what each player is
extern void *player_base_buffers[2]; // the memory for the _base files, one for each player
extern unsigned int player_base_buffer_sizes[2]; // its size
extern void *player_anim_buffers[2]; // the same for the _anim files, or 0
extern unsigned int player_anim_buffer_sizes[2];
extern unsigned char player_model_use_counts[PLAYER::PLAYER_TYPE_COUNT]; // how many players use the models of a type, or PLAYER_MODELS_LOADING
extern unsigned char player_model_buffers[PLAYER::PLAYER_TYPE_COUNT]; // which memory they are in: 0 or 1, or PLAYER_MODELS_NO_BUFFER

int RS_playerModelsFind(int type); // which entry of player_models this type has
const char *RS_playerModelsGetName(int type); // the name of the model of this type of player from outside
const char *RS_playerModelsGetCockpitName(int type); // the name of the cockpit that belongs to this type of player, or 0
void RS_playerModelsFree(int player); // a player is removed: frees his models if nobody else uses them

void RS_packageRegister(const char *name); // registers the textures and models of a package that was loaded without that

}

inline int RS_findPlayerModels(int type)
{
    int index = 0;

    while (player_models[index].type != PLAYER::PLAYER_TYPE_COUNT && player_models[index].type != type)
        index++;
    return index;
}

#endif

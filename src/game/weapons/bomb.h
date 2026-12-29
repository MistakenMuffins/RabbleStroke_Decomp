#ifndef BOMB_H
#define BOMB_H

// What all bombs share.

#include "common.h"
#include "shading/texture_priority.h"

enum { BOMB_KINDS = 2 }; // see BombParams::kind

extern "C" {

extern const int bomb_object_types[BOMB_KINDS]; // their object types
extern const char *const bomb_texture_names[BOMB_KINDS]; // the names of their textures
extern LoadedTexture bomb_textures[BOMB_KINDS];
extern Color bomb_color; // the color of the bombs; its opacity is set for each light of the trail
extern float last_big_bomb_times[2]; // for each player: when the last bomb with a big explosion was made
extern int bombs_are_prepared; // whether the graphics chip is prepared for the bombs
extern int bomb_texture_in_use; // whose texture it uses; BOMB_KINDS: none

void RS_bombsLoadTextures(); // loads the textures

}

#endif

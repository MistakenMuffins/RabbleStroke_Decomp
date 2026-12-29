#ifndef MENU_DRAWING_H
#define MENU_DRAWING_H

// Two helpers that only the drawing functions of the main menu use.

#include "shading/tev.h"

// What is drawn from now on uses this texture, as number texture_map.
inline void RS_useTexture(LoadedTexture &texture, int texture_map)
{
    fn_7F63A210(&texture.texture, texture_map);
}

// Texture coordinates with two bytes each, for one vertex.
inline void RS_writeShortTexCoord(u16 s, u16 t)
{
    GXWGFifo[0].as_u16 = s;
    GXWGFifo[0].as_u16 = t;
}

#endif

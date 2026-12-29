#ifndef LASER_DRAW_H
#define LASER_DRAW_H

// What the functions that draw lasers do to set up the graphics chip.

#include "graphics_library.h"
#include "shading/tev.h"
#include "graphics/view.h"

// One stage that multiplies the texture with a color: input is 3 for a color register, 11 for the color of the light channel.
inline void RS_setLaserStage(int input)
{
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, input, 8, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
}

// They are added to the picture, and hide nothing.
inline void RS_setLaserBlending()
{
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 1, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
}

// A vertex has a place in floats and two texture coordinates of this type.
inline void RS_setLaserVertex(int chans, int texture_type, int texture_bits)
{
    GXSetNumChans(chans);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, texture_type, texture_bits);
}

#endif

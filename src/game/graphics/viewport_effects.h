#ifndef VIEWPORT_EFFECTS_H
#define VIEWPORT_EFFECTS_H

// Effects over a whole viewport: each one draws a single large square with a texture or a color, without a depth test. Only RS_viewportCombineAlpha
// uses the viewport itself.

#include "graphics/image.h"
#include "graphics_numbers.h"
#include "shading/tev.h"
#include "graphics/view.h"
#include "graphics/viewport.h"

enum { SQUARE_DEPTH = -100 }; // where it is in the camera's space

extern "C" {

// Sets up the vertices for the square, and draws it if draws is set.
void RS_viewportSetupSquare(int has_texture, int draws);
// Adds all lines of the texture to each other, each times alpha.
void RS_viewportAddTextureLines(Viewport *viewport, TextureObject *texture, u8 alpha);
// Draws the texture. alpha: 255 for its own, less for the same everywhere. uses_swap: with the second one of the channel swap tables.
void RS_viewportDrawTexture(Viewport *viewport, TextureObject *texture, u8 alpha, int uses_swap);
void RS_viewportDrawTextureBrightParts(Viewport *viewport, TextureObject *texture); // its fourth power: only what is bright stays
void RS_viewportDrawTextureAlpha(Viewport *viewport, TextureObject *texture); // its alpha as a color
void RS_viewportDrawTextureBrighter(Viewport *viewport, TextureObject *texture); // 16 times as bright
void RS_viewportCombineAlpha(Viewport *viewport, int logic_op, u8 alpha); // changes only the alpha of the picture, with one of LOGIC_...
void RS_viewportAddTexture(Viewport *viewport, TextureObject *texture, int is_turned, int uses_alpha); // adds it; uses_alpha: its alpha instead of its colors
void RS_viewportDarkenByTexture(Viewport *viewport, TextureObject *texture, u8 alpha); // makes the picture darker by the alpha of the texture
void RS_viewportSubtractColor(Viewport *viewport, const Color *color); // takes a color away from all of it
void RS_viewportDrawTextureWithMinimum(Viewport *viewport, TextureObject *texture, const Color *color); // the texture, but no channel darker than in the color

}

// How the square is blended with the picture; it is drawn whatever the depth and its alpha are.
inline void RS_setUpSquare(int blend_type, int source_factor, int destination_factor, int logic_op)
{
    GXSetBlendMode(blend_type, source_factor, destination_factor, logic_op);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_ONE, PASSES_ALWAYS, 0);
}

// Sends a place with whole numbers to the graphics chip.
inline void RS_writeBytePosition(signed char x, signed char y, signed char z)
{
    GXWGFifo[0].as_s8 = x;
    GXWGFifo[0].as_s8 = y;
    GXWGFifo[0].as_s8 = z;
}

// Send a corner of the square, without or with a place in its texture.
inline void RS_sendSquareCorner(int x, int y)
{
    RS_writeBytePosition(x, y, SQUARE_DEPTH);
}

inline void RS_sendSquareCorner(int x, int y, signed char u, signed char v)
{
    RS_sendSquareCorner(x, y);
    RS_writeSignedTexCoord(u, v);
}

// A corner of a square over the whole picture, with a texture. It is 1 before the camera.
inline void RS_writeScreenCorner(int x, int y, signed char s, signed char t)
{
    RS_writeBytePosition(x, y, -1);
    RS_writeSignedTexCoord(s, t);
}

#endif

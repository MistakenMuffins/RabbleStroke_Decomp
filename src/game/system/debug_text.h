#ifndef DEBUG_TEXT_H
#define DEBUG_TEXT_H

#include "shading/texture_priority.h"

// The text for the developers on the screen. The functions that take a text do nothing, and nothing draws one: only the settings are kept.

enum { DEBUG_LINE_COUNT = 100, DEBUG_FONT_SIZE = 8320, DEBUG_FONT_COLUMNS = 16, DEBUG_FONT_ROWS = 8 };

struct DebugLine {
    float time; // -1: it isn't used
    unsigned char unk_4[0xa8 - 0x4];
};

struct DebugText {
    unsigned char unk_0[0xc00];
    DebugLine lines[DEBUG_LINE_COUNT];
    unsigned char unk_4da0[0x8000];
    int count; // of what is to be drawn in this frame
    unsigned short left; // where the text begins on the screen
    unsigned short top;
    unsigned short x; // where the next letter comes
    unsigned short y;
    int unk_cdb4;
    int char_width; // from one letter to the next
    int char_height;
    int cell_width; // of a letter in the picture with the font
    int cell_height;
    float scale;
    unsigned char unk_cdc4[0xcde4 - 0xcdc4];
    unsigned char is_on;
    unsigned char alpha;
    float near_scale; // the size of a text that is in the level, near the camera and far away; these are given to RS_debugTextSetDistances
    float far_scale;
    float near;
    float far;
    float farthest;
    int newest_line;
    void *font;
};

extern "C" {

extern DebugText debug_text;
extern TextureObject debug_font; // its font
extern unsigned char debug_font_pixels[DEBUG_FONT_SIZE]; // the picture of the font

void RS_debugTextInit(); // gets it ready
void RS_debugTextSetOn(unsigned char is_on);
void RS_debugTextSetDistances(float far_scale, float near_scale, float near, float far, float farthest);

}

#endif

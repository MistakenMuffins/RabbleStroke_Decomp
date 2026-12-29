#ifndef ARCADE_PICTURE_H
#define ARCADE_PICTURE_H

// What the game and the emulator of the three old arcade games tell each other.

#include "common.h"

// A corner of the line that the beam of the old screen draws. A black one only moves the beam.
typedef struct ArcadeCorner {
    float x;
    float y;
    u8 r;
    u8 g;
    u8 b;
} ArcadeCorner;

enum { ARCADE_FILE_COUNT = 16, ARCADE_MEMORY_SIZE = 256 };

// One of the old games, as the library sees it that plays the part of its electronics.
typedef struct ArcadeMachine {
    void *(*allocate)(unsigned int size); // these two are for the library
    void (*release)(void *memory);
    const void *files[ARCADE_FILE_COUNT]; // the program and the data of the old game
    u8 stick_x; // 0 to 255, 128 is the middle
    u8 stick_y;
    u8 buttons[4]; // whether they are down. Which is which: see RS_arcadeReadStarWarsPad
    unsigned char unk_4e[0x50 - 0x4e];
    int sample_rate;
    s16 *left_samples; // what the game sounds like in this frame
    s16 *right_samples;
    unsigned int sample_count;
    void (*play_sound)(int number); // for sounds that this game has as its own
    float picture_width; // the width that the picture is to have
    float picture_height; // the height
    ArcadeCorner *corners;
    unsigned int corner_capacity;
    unsigned int corner_count;
    void *pixels; // for a game with a usual screen
    unsigned int row_size; // from four lines to the next four, in pixels: they are stored in blocks of 4 x 4
    int has_no_memory; // the third game then begins with its own first values
    u8 memory[ARCADE_MEMORY_SIZE]; // what the third game keeps while it is off
} ArcadeMachine;

enum { ARCADE_NO_MEMORY = 1 }; // what the functions that start a game return if they fail, else 0

// SW, ESB and JEDI: start the game, play a frame (a sixtieth or a thirtieth of a second), and end it.
EXTERN_C int fn_7F61628C(ArcadeMachine *machine);
EXTERN_C void fn_7F616498(ArcadeMachine *machine);
EXTERN_C void fn_7F6167DC(ArcadeMachine *machine);
EXTERN_C int fn_7F6178AC(ArcadeMachine *machine);
EXTERN_C void fn_7F617AE0(ArcadeMachine *machine);
EXTERN_C void fn_7F617E24(ArcadeMachine *machine);
EXTERN_C int fn_7F619070(ArcadeMachine *machine);
EXTERN_C void fn_7F619378(ArcadeMachine *machine);
EXTERN_C void fn_7F619620(ArcadeMachine *machine);

#endif

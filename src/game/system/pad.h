#ifndef PAD_H
#define PAD_H

#include "controller_library.h"

// The controllers as they are plugged in, without the settings of a player (see input.h).

// A stick that is pushed this far counts as a button, too, in Pad::buttons and Pad::new_buttons.
enum { PAD_C_STICK_LEFT = 0x10000, PAD_C_STICK_RIGHT = 0x20000, PAD_C_STICK_UP = 0x40000, PAD_C_STICK_DOWN = 0x80000, PAD_STICK_LEFT = 0x100000,
    PAD_STICK_RIGHT = 0x200000, PAD_STICK_UP = 0x400000, PAD_STICK_DOWN = 0x800000 };
#define PAD_STICK_IS_BUTTON 0.5f

struct Pad {
    float stick_x; // -1 to 1, from left to right
    float stick_y; // from top to bottom
    float c_stick_x;
    float c_stick_y;
    float trigger_left; // 0 to 1
    float trigger_right;
    unsigned int buttons; // that are down
    unsigned int new_buttons; // that are down since this frame
    unsigned char is_connected;
    unsigned char is_status_valid; // whether it answered in this frame; also set if there is no controller
    unsigned char unk_22[0x24 - 0x22];
};

extern "C" Pad *RS_padGet(int index); // one of the four
extern "C" void RS_padSetRaw(int is_raw); // whether the sticks are given as they are, without the PADClamp of the SDK

inline int RS_isPadConnected(int index)
{
    Pad *pad = RS_padGet(index);

    return pad && pad->is_connected;
}

inline int RS_canPadRumble(int index)
{
    Pad *pad = RS_padGet(index);

    return pad && pad->is_status_valid;
}

extern "C" int RS_pauseNeedsZ(); // always 0: START counts only while Z is not held; with 1 it would count only while Z is held

struct Pads {
    PADStatus statuses[PAD_COUNT];
    Pad pads[PAD_COUNT];
};

enum { PAD_STICK_X = 0, PAD_STICK_Y = 1, PAD_C_STICK_X = 2, PAD_C_STICK_Y = 3, PAD_AXIS_TRIGGER_LEFT = 4, PAD_AXIS_TRIGGER_RIGHT = 5 }; // of RS_padGetAxis

extern "C" Pads pad_system;
extern "C" void RS_consoleResetCheckButtons(PADStatus *status); // looks for the buttons that reset the console when they are held; status: of all four
extern "C" const unsigned int pad_masks[PAD_COUNT]; // the bit that stands for each controller in the SDK's functions
extern "C" int pads_are_raw; // whether RS_padReadRaw reads the controllers, else RS_padReadClamped
extern "C" int RS_padReadClamped(); // reads the controllers
extern "C" int RS_padReadRaw(); // the same without PADClamp
extern "C" void VIWaitForRetrace(); // waits until the TV begins with the next picture
extern "C" void RS_padGetAxis(int player, float *value, int axis); // how far a stick or a trigger is moved. axis: PAD_STICK_X and those after it

#endif

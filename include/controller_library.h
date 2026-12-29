#ifndef CONTROLLER_LIBRARY_H
#define CONTROLLER_LIBRARY_H

// What the game calls for the controllers, and for a Game Boy Advance that is plugged in instead of one.

#include "common.h"

typedef struct PADStatus {
    unsigned short button; // PAD_BUTTON_, PAD_TRIGGER_
    signed char stickX;
    signed char stickY;
    signed char substickX;
    signed char substickY;
    unsigned char triggerLeft;
    unsigned char triggerRight;
    unsigned char unk_8[2];
    signed char err; // 0: there is a controller
} PADStatus;

enum { PAD_COUNT = 4 };
enum { PAD_ERR_NONE = 0, PAD_ERR_NO_CONTROLLER = -1 };

enum { PAD_BUTTON_LEFT = 0x1, PAD_BUTTON_RIGHT = 0x2, PAD_BUTTON_DOWN = 0x4, PAD_BUTTON_UP = 0x8, PAD_TRIGGER_Z = 0x10,
    PAD_TRIGGER_R = 0x20, PAD_TRIGGER_L = 0x40,
    PAD_BUTTON_A = 0x100, PAD_BUTTON_B = 0x200, PAD_BUTTON_X = 0x400, PAD_BUTTON_Y = 0x800, PAD_BUTTON_START = 0x1000 };

enum { PAD_MOTOR_STOP = 0, PAD_MOTOR_RUMBLE = 1, PAD_MOTOR_STOP_HARD = 2 };

enum { SI_GBA = 0x00040000 }; // from SIProbe: a Game Boy Advance

// What the functions for the Game Boy Advance return and give to the callbacks
enum { GBA_READY = 0, GBA_NOT_READY = 1, GBA_BUSY = 2 };

// Its status
enum {
    GBA_JSTAT_RECV = 0x02, // it has not read the last message yet
    GBA_JSTAT_SEND = 0x08 // it has one for us
};

typedef void (*GBACallback)(s32 chan, s32 result);

extern "C" {

u32 PADRead(PADStatus *status);
void PADClamp(PADStatus *status); // takes away what is left of the middle and of the edge of the sticks
s32 fn_8002E3B0(u32 mask); // looks for the controllers again; mask: a bit of pad_masks for each
void fn_8002EA74(s32 chan, u32 command); // PAD_MOTOR_
void fn_80035EB0(u32 msec); // how often the controllers are read
u32 SIProbe(s32 chan); // which device is plugged in, or an error if that is below 0x100

void GBAInit(void);
s32 GBAGetStatus(s32 chan, u8 *status);
s32 GBAGetStatusAsync(s32 chan, u8 *status, GBACallback callback);
s32 GBAReadAsync(s32 chan, u8 *data, u8 *status, GBACallback callback); // these two: 4 bytes
s32 GBAWriteAsync(s32 chan, u8 *data, u8 *status, GBACallback callback);
// Sends it a program and starts that. palette_color, palette_speed: of the logo that it shows meanwhile
s32 GBAJoyBootAsync(s32 chan, s32 palette_color, s32 palette_speed, u8 *program, s32 length, u8 *status, GBACallback callback);
s32 GBAGetProcessStatus(s32 chan, u8 *percent); // how much of that is done

}

#endif

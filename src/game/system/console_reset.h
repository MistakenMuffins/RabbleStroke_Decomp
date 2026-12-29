#ifndef CONSOLE_RESET_H
#define CONSOLE_RESET_H

// How the game is started again: with the reset button, or with B, X and START held on a controller.

#include "console.h"
#include "system/memory_heap.h"
#include "main/message_box.h"
#include "system/pad.h"
#include "graphics/rendering.h"

enum { RESET_BUTTONS = PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_START };
enum { RESET_HOLD_TIME = 500 }; // milliseconds
enum { RESET_RELEASE_COUNT = 10 }; // so often the buttons have to be found up before they count again

#define RESTART_TEXT "--= Rebel Strike Reset Data =--"

// How a restart is done: only the program again, or the whole console. After the first kind fn_8002471C returns OS_RESETCODE_RESTART.
enum { OS_RESET_RESTART = 0, OS_RESET_HOTRESET = 1 };

extern "C" {

extern unsigned char is_reset_wanted; // the button or the buttons have asked for it; RS_consoleResetUpdate does it as soon as that is possible
extern unsigned char is_reset_started; // RS_consoleResetUpdate has begun with that
extern int reset_release_count; // counts down from RESET_RELEASE_COUNT
extern unsigned char is_reset_button_down; // the reset button is down
extern unsigned char is_graphics_started; // the graphics chip has been started
extern int (*reset_question)(); // is asked before that, if it is not 0; nothing sets it
extern unsigned char are_reset_buttons_held; // the buttons are held...
extern unsigned int reset_hold_tick; // ... since then (OSGetTick)

void RS_consoleResetInit(); // when the game starts
unsigned int RS_restartStateGetChecksum(const RestartState *state); // its checksum

int fn_80024AD8(void); // whether the reset button is held down
void fn_80024464(int kind, unsigned int code, int forces_menu); // starts the console or the program again

}

// Sets one of the flags above.
inline void RS_setFlag(unsigned char &flag, bool is_set) { flag = is_set; }

// Whether the console was turned on or reset as a whole, and not only the game started again.
inline bool RS_isFirstStart() { return fn_8002471C() != OS_RESETCODE_RESTART; }

// Whether what was kept has changed since.
inline bool RS_isRestartStateBroken(const RestartState *state) { return state->checksum != RS_restartStateGetChecksum(state); }

#endif

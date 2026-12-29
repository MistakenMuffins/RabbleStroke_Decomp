#include "graphics/frame_queue.h"
#include "hud/hud.h"
#include "main/license_screen.h"
#include "console.h"
#include "shading/renderer_init.h"
#include "sound_hardware.h"
#include "system/console_reset.h"

extern "C" {

// Looks for B, X and START held on one controller for half a second, which asks for a reset. After a start they first have to be up for a few calls, in case
// they are still held from the last reset.
void RS_consoleResetCheckButtons(PADStatus *status)
{
    int is_held = false;
    int is_released = false;
    int is_connected = false;

    for (int i = 0; i < PAD_COUNT; i++, status++) {
        if (status->err == PAD_ERR_NONE) {
            is_connected = true;
            if ((status->button & RESET_BUTTONS) == RESET_BUTTONS)
                is_held = true;
        }
    }
    if (!is_held) {
        if (is_connected)
            is_released = true;
    } else {
        if (!reset_release_count) {
            unsigned int now = OSGetTick();

            if (are_reset_buttons_held) {
                if (OSTicksToMilliseconds(now - reset_hold_tick) >= RESET_HOLD_TIME)
                    is_reset_wanted = true;
            } else {
                reset_hold_tick = now;
                are_reset_buttons_held = true;
            }
        } else {
            reset_release_count = RESET_RELEASE_COUNT;
        }
        return;
    }
    if (is_released && reset_release_count)
        reset_release_count--;
    are_reset_buttons_held = false;
}

// Sets up the reset when the game starts, and what is kept over it: that starts empty, unless the game was only started again and it is still whole.
void RS_consoleResetInit()
{
    RS_setFlag(is_graphics_started, false);
    reset_question = 0;
    RS_setFlag(are_reset_buttons_held, false);
    RS_setFlag(is_reset_started, false);
    RS_setFlag(is_reset_button_down, false);
    RS_setFlag(is_reset_wanted, false);
    reset_release_count = RESET_RELEASE_COUNT;

    RestartState *state = RS_restartStateGet();

    if (RS_isFirstStart() || RS_isRestartStateBroken(state)) {
        RS_memClear(state, sizeof(RestartState));
        RS_gsysStrcpy(state->text, RESTART_TEXT);
    } else {
        state->is_language_set = true;
    }
}

// The graphics chip has been started: a reset has to stop it.
void RS_consoleResetOnGraphicsStarted()
{
    is_graphics_started = true;
}

// Starts the game again when the reset button was pressed and let go, or the buttons were held, but not while the memory card is at work or after a fatal error
// of the disc drive.
void RS_consoleResetUpdate()
{
    int is_down = fn_80024AD8();

    if (is_down) {
        is_reset_button_down = true;
    } else {
        if (is_reset_button_down)
            is_reset_wanted = true;
        is_reset_button_down = is_down;
    }
    if (DVDGetDriveStatus() != DVD_STATE_FATAL_ERROR && RS_memCardGetResult() != CARD_RESULT_BUSY && is_reset_wanted && !is_reset_started) {
        is_reset_started = true;
        if (reset_question) {
            if (reset_question())
                RS_consoleReset(false, false);
        } else {
            RS_consoleReset(false, false);
        }
    }
}

// Stops the picture, the sound, the motors of the controllers and the graphics chip, and resets the console. is_reset: the whole console, and with to_menu into
// its own menu; otherwise only the game starts again, and finds what is in RestartState.
void RS_consoleReset(int is_reset, int to_menu)
{
    RS_frameQueueWaitForLastPicture();

    bool were_enabled = RS_disableInterrupts();
    if (!is_reset)
        to_menu = false;
    fn_8002D470(true);
    fn_8002D2D4();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VISetPostRetraceCallback(0);
    VISetPreRetraceCallback(0);
    AIRegisterDMACallback(0);
    AIStopDMA();
    AISetStreamVolLeft(0);
    fn_800321A4(0);
    fn_8002EA74(0, PAD_MOTOR_STOP);
    fn_8002EA74(1, PAD_MOTOR_STOP);
    fn_8002EA74(2, PAD_MOTOR_STOP);
    fn_8002EA74(3, PAD_MOTOR_STOP);
    if (is_graphics_started)
        fn_7F6379F8();
    LCQueueWait(0);
    LCDisable();
    OSRestoreInterrupts(were_enabled);

    RestartState *state = RS_restartStateGet();

    if (is_reset)
        state->is_progressive = false;
    state->checksum = RS_restartStateGetChecksum(state);
    RS_restartMemorySave();
    int kind = OS_RESET_RESTART;
    if (is_reset)
        kind = OS_RESET_HOTRESET;
    fn_80024464(kind, 0, to_menu);
}

// What is kept when the console is reset
RestartState *RS_restartStateGet()
{
    unsigned int size;

    return (RestartState *)RS_restartMemoryGet(&size);
}

// The checksum of what is kept over a reset: of all that is behind the checksum itself
unsigned int RS_restartStateGetChecksum(const RestartState *state)
{
    const unsigned char *bytes = (const unsigned char *)state;
    unsigned int sum = 0;

    for (unsigned int i = sizeof(state->checksum); i < sizeof(RestartState); i++) {
        sum += bytes[i] * (i + 1);
        sum ^= bytes[i] << (i & 15);
    }
    return sum;
}

}

#include "hud/pause.h"
#include "hud/target_computer.h"
#include "main/saved_game.h"
#include "player/player.h"
#include "system/pad.h"

extern int rumble_manager_started; // whether this has been called

// The rumble of the controllers.
InputManager rumble_manager;

// Starts to rumble. Returns a handle for RS_rumbleManagerStopEffect, or -1 if it is off. If the motor is on already, it stays on.
int RS_rumbleManagerStart(InputManager *input, int index, const RumbleEffect *effect)
{
    if (RS_isRumbleOff(input) || input->is_paused)
        return -1;
    if (RS_canPadRumble(index)) {
        input->controllers[index].RS_start(effect);
        input->controllers[index].handle = input->next_handle;
        input->next_handle++;
        if (input->next_handle == -1)
            input->next_handle = 0;
    } else {
        input->controllers[index].RS_reset();
    }
    return input->controllers[index].handle;
}

// Lets the controllers rumble for one frame. The effect of each one tells for how long its motor stays on and off; both change along the way.
// A controller that has not answered for a few frames stops.
void RS_rumbleManagerUpdate(InputManager *input, float seconds)
{
    if (input->is_paused)
        return;
    if (input->is_waiting)
        RS_rumbleManagerCheckTouch(input);
    if (game_settings[0] & GAME_SETTING_RUMBLE) {
        if (RS_isRumbleOff(input))
            input->is_off = 0;
    } else if (!RS_isRumbleOff(input)) {
        input->is_off = 1;
        RS_rumbleManagerStopAll(input);
    }
    if (RS_isRumbleOff(input))
        return;
    for (unsigned int i = 0; i < RUMBLE_CONTROLLER_COUNT; i++) {
        if (RS_isPadConnected(i)) {
            if (!RS_canPadRumble(i) && input->RS_isActive(i))
                input->RS_loseFrame(i);
            else
                input->RS_findFrame(i);
            if (input->RS_getLostFrames(i) > RUMBLE_LOST_FRAMES) {
                if (RS_isPadConnected(i))
                    fn_8002EA74(i, PAD_MOTOR_STOP_HARD);
                input->controllers[i].is_motor_on = 0;
                input->controllers[i].is_active = 0;
                input->controllers[i].handle = -1;
            } else if (input->RS_getLostFrames(i)) {
                continue;
            }
        }
        if (input->controllers[i].is_active) {
            RumbleController *controller = &input->controllers[i];
            const RumbleEffect *effect = controller->effect;

            if (controller->time < effect->length) {
                float place = controller->time / effect->length * (float)effect->count;
                int last = effect->count - 1;
                int step = (int)place;
                float part = place - step;

                if (step >= last) {
                    controller->on_time = effect->on_times[last];
                    controller->off_time = effect->off_times[last];
                } else {
                    controller->on_time = effect->on_times[step] * (1.0f - part) + effect->on_times[step + 1] * part;
                    controller->off_time = effect->off_times[step] * (1.0f - part) + effect->off_times[step + 1] * part;
                }
                input->RS_addTime(i, seconds);
            } else {
                controller->is_active = 0;
                controller->handle = -1;
                controller->is_motor_on = 0;
                if (RS_canPadRumble(i))
                    fn_8002EA74(i, PAD_MOTOR_STOP);
            }
        }
        if (RS_canPadRumble(i) && input->controllers[i].is_active) {
            RumbleController *controller = &input->controllers[i];

            if (controller->time_left <= 0.0f) {
                if (controller->flags & RUMBLE_IS_NEW) {
                    controller->flags &= ~RUMBLE_IS_NEW;
                    if (controller->is_motor_on)
                        goto motor_is_on;
                }
                if (!controller->is_motor_on) {
                    fn_8002EA74(i, PAD_MOTOR_RUMBLE);
                motor_is_on:
                    input->RS_setMotorOn(i);
                } else {
                    fn_8002EA74(i, PAD_MOTOR_STOP);
                    controller->is_motor_on = 0;
                    controller->time_left = controller->off_time;
                }
            }
            input->RS_takeTimeLeft(i, seconds);
        }
    }
}

// Lets the controllers rumble again when a player has touched his less than ten minutes ago, by the time in his controls.
void RS_rumbleManagerCheckTouch(InputManager *input)
{
    if (!input->is_waiting || !player_manager)
        return;
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        PLAYER *player = player_manager->RS_getPlayer(i);

        if (player && player->RS_getInput()->idle_time < 600.0f)
            input->is_waiting = 0;
    }
}

// Whether nothing rumbles because no player has touched his controller yet.
int RS_rumbleManagerIsWaiting(const InputManager *input)
{
    return input->is_waiting;
}

// Switches the rumble on: nothing rumbles until a player has touched his controller. Always returns 1.
int RS_rumbleManagerInit(InputManager *input)
{
    rumble_manager_started = 1;
    input->is_off = 0;
    input->is_paused = 0;
    RS_inputClearPressed(input);
    return 1;
}

// Switches the rumble off.
void RS_rumbleManagerSwitchOff(InputManager *input)
{
    input->is_off = 1;
    RS_rumbleManagerStopAll(input);
    RS_inputClearPressed(input);
}

// Stops the rumble of all controllers, until a player touches his again.
void RS_rumbleManagerStopAll(InputManager *input)
{
    for (unsigned int i = 0; i < RUMBLE_CONTROLLER_COUNT; i++)
        RS_rumbleManagerStop(input, i);
    input->is_waiting = 1;
}

// Stops the rumble of all controllers and forgets their effects, until a player touches his controller.
void RS_inputClearPressed(InputManager *input)
{
    input->RS_stopAll();
    input->next_handle = 0;
    for (int i = 0; i < RUMBLE_CONTROLLER_COUNT; i++)
        input->controllers[i].RS_reset();
    input->is_waiting = 1;
}

// Stops the rumble of a controller.
void RS_rumbleManagerStop(InputManager *input, int index)
{
    if (RS_isPadConnected(index))
        fn_8002EA74(index, PAD_MOTOR_STOP_HARD);
    input->controllers[index].is_motor_on = 0;
    input->controllers[index].is_active = 0;
    input->controllers[index].handle = -1;
}

// Stops the rumble of a controller, but only if the effect with this handle is still on.
void RS_rumbleManagerStopEffect(InputManager *input, int index, int handle)
{
    if (handle != -1 && input->controllers[index].is_active && input->controllers[index].handle == handle) {
        if (RS_isPadConnected(index))
            fn_8002EA74(index, PAD_MOTOR_STOP_HARD);
        input->controllers[index].is_motor_on = 0;
        input->controllers[index].is_active = 0;
        input->controllers[index].handle = -1;
    }
}

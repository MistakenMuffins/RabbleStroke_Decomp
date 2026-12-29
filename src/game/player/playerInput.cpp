#include "animation/curve.h"
#include "math_asm.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "system/pad.h"

Input player_inputs[INPUT_COUNT];

// Lets go of all buttons and axes. all: also switches on again what is switched off.
void Input::RS_releaseAll(int all)
{
    buttons = 0;
    other_buttons = 0;
    pad_buttons = 0;
    unreleased_buttons = 0;
    held_buttons = 0;
    for (unsigned int i = 0; i < 16; i++)
        button_times[i] = 0.0f;
    for (int i = 0; i < INPUT_PAD_AXIS_COUNT; i++) {
        axes[i] = 0.0f;
        round_axes[i] = 0.0f;
        smooth_axes[i] = 0.0f;
        old_axes[i] = 0.0f;
        axis_averages[i] = 0.0f;
        axis_times[i] = 0.0f;
        move_times[i] = 0.0f;
        side_times[i] = 0.0f;
        axis_rest_times[i] = 1e37f;
    }
    for (int i = 0; i < INPUT_BUTTON_COUNT; i++) {
        if (all)
            button_off[i] = 0;
        button_up_times[i] = 1e37f;
    }
    for (int i = 0; i < INPUT_AXIS_COUNT; i++) {
        if (all)
            axis_off[i] = 0;
    }
    ignored_buttons = 0;
    idle_time = 10000.0f;
}

// Gives a player's controls the settings that they have at first: which button and which axis does what, and how the main stick is smoothed.
void Input::RS_setDefaults()
{
    smoothing_time = 0.1f;
    filter.RS_reset();
    filter.times[0] = 0.01f;
    filter.times[1] = 0.1f;
    filter.times[2] = 0.2f;
    filter.times[3] = 1.5f;
    filter.times[4] = 2.0f;
    filter.times[5] = 5.0f;
    axis_step_min = 0.05f;
    axis_step_max = 0.4f;
    for (int i = 0; i < INPUT_AXIS_COUNT; i++) {
        is_axis_round[i] = 0;
        is_axis_smooth[i] = 0;
    }
    for (int i = 0; i < INPUT_BUTTON_COUNT; i++) {
        button_masks[i] = 0;
        button_off[i] = 0;
        use_other_buttons[i] = 0;
    }
    for (int i = 0; i < INPUT_AXIS_COUNT; i++) {
        RS_setAxisIndex(i, INPUT_NO_AXIS);
        RS_setAxisOff(i, 0);
    }

    RS_setAxisIndex(AXIS_STICK_Y, PAD_STICK_Y);
    RS_setAxisIndex(AXIS_STICK_X, PAD_STICK_X);
    RS_setAxisInverted(PAD_STICK_X, 0);
    RS_setAxisInverted(PAD_STICK_Y, 1);
    RS_setAxisIndex(AXIS_SLOWER, PAD_AXIS_TRIGGER_LEFT);
    RS_setAxisIndex(AXIS_FASTER, PAD_AXIS_TRIGGER_RIGHT);
    RS_setMask(BUTTON_L, PAD_TRIGGER_L);
    RS_setMask(BUTTON_FIRE, PAD_BUTTON_A);
    RS_setMask(BUTTON_SECOND_WEAPON, PAD_BUTTON_B);
    RS_setMask(BUTTON_COCKPIT, PAD_BUTTON_X);
    RS_setMask(BUTTON_R, PAD_TRIGGER_R);
    RS_setMask(BUTTON_SPIN, PAD_TRIGGER_Z);
    RS_setUseOtherButtons(BUTTON_COCKPIT, 1);
    RS_setAxisIndex(AXIS_LOOK_Y, PAD_C_STICK_Y);
    RS_setAxisIndex(AXIS_LOOK_X, PAD_C_STICK_X);
    RS_setAxisInverted(PAD_C_STICK_Y, 1);
    RS_setAxisIndex(AXIS_C_STICK_Y, PAD_C_STICK_Y);
    RS_setAxisIndex(AXIS_C_STICK_X, PAD_C_STICK_X);
    RS_setMask(BUTTON_SPECIAL, PAD_TRIGGER_R);
    RS_setUseOtherButtons(BUTTON_SPECIAL, 1);
    RS_setMask(BUTTON_ANY_WEAPON, PAD_BUTTON_A | PAD_BUTTON_B | PAD_TRIGGER_R);
    RS_setUseOtherButtons(BUTTON_ANY_WEAPON, 1);
    RS_setMask(BUTTON_TARGETING, PAD_BUTTON_Y);
    RS_setUseOtherButtons(BUTTON_TARGETING, 1);
}

inline float RS_getSide(float value)
{
    return value < 0.0f ? -1.0f : 1.0f;
}

inline int Input::RS_isAxisMoving(int index)
{
    if (index == INPUT_NO_AXIS)
        return 0;

    float change = RS_abs(RS_abs(old_axes[index]) - RS_abs(axes[index]));
    if (change > axis_step_min && change < axis_step_max)
        return 1;
    return 0;
}

// Reads a player's controller for one frame: which buttons are down and have just been pressed, where the axes are, and for how long each of
// them has been used or left alone.
void Input::RS_update(float seconds)
{
    int is_used = 0;

    for (unsigned int i = 0; i < INPUT_PAD_AXIS_COUNT; i++) {
        old_axes[i] = axes[i];
        RS_padGetAxis(controller, &axes[i], i);
        axes[i] = RS_responseCurve(RESPONSE_LINEAR, axes[i], 0.001f, 0.995f, 0);
        if (RS_abs(axes[i]) > 0.0f)
            is_used = 1;
        if (RS_isNearZero(axes[i], 0.05f) || RS_getSide(old_axes[i]) != RS_getSide(axes[i]))
            side_times[i] = 0.0f;
        else
            side_times[i] += seconds;
    }

    for (int i = 0; i < INPUT_PAD_AXIS_COUNT; i++) {
        if (RS_isPadAxisInverted(i))
            axes[i] = -axes[i];
        round_axes[i] = axes[i];
        axis_averages[i] = (axis_averages[i] + axes[i]) * 0.5f;
        if (RS_isAxisMoving(i)) {
            move_times[i] += seconds;
        } else {
            move_times[i] -= seconds;
            if (move_times[i] < 0.0f)
                move_times[i] = 0.0f;
        }
        smooth_axes[i] = axes[i];
    }
    RS_stickCorrectOctagon(&round_axes[0], &round_axes[1]);
    RS_stickCorrectOctagon(&round_axes[2], &round_axes[3]);

    // The main stick, smoothed. It gets back to the middle sooner than the filter alone would let it.
    Vec3 stick;
    stick.u.values[0] = axes[0];
    stick.u.values[1] = axes[1];
    stick.u.values[2] = 0.0f;
    Vec3 raw_stick = stick;
    if (smoothing_time < 0.0f)
        smoothing_time = 0.0f;
    filter.RS_addInput(seconds, stick);
    filter.RS_getAverage(smoothing_time, stick);
    if (RS_isNearZero(raw_stick, 0.05f) && RS_isNearZero(stick, 0.3f))
        filter.RS_getAverage(RS_minPlain(0.1f, smoothing_time * 0.5f), stick);
    stick.u.values[0] = RS_clamp(stick.u.values[0], -1.0f, 1.0f);
    stick.u.values[1] = RS_clamp(stick.u.values[1], -1.0f, 1.0f);
    stick.u.values[2] = RS_clamp(stick.u.values[2], -1.0f, 1.0f);
    if (RS_isNearZero(stick.u.values[0], 0.05f))
        stick.u.values[0] = 0.0f;
    if (RS_isNearZero(stick.u.values[2], 0.05f))
        stick.u.values[2] = 0.0f;
    if (RS_isNearZero(stick.u.values[1], 0.05f))
        stick.u.values[1] = 0.0f;
    smooth_axes[0] = stick.u.values[0];
    smooth_axes[1] = stick.u.values[1];

    unsigned int down = RS_padGet(controller)->buttons;
    if (down)
        is_used = 1;
    unsigned int pressed = ~(ignored_buttons | unreleased_buttons) & down;
    buttons = pressed;
    unreleased_buttons &= down;
    pressed &= ~old_pad_buttons;
    pad_buttons = pressed;
    other_buttons = pressed;
    old_pad_buttons = down;
    held_buttons = down;

    for (int i = 0; i < INPUT_PAD_AXIS_COUNT; i++) {
        if (axes[i] != 0.0f) {
            axis_times[i] += seconds;
            axis_rest_times[i] = 0.0f;
        } else {
            axis_times[i] = 0.0f;
            axis_rest_times[i] += seconds;
        }
    }
    for (int i = 0; i < 16; i++) {
        if (down & 1 << i)
            button_times[i] += seconds;
        else
            button_times[i] = 0.0f;
    }
    for (unsigned int i = 0; i < INPUT_BUTTON_COUNT; i++) {
        if (RS_getButton(i) != 0.0f)
            button_up_times[i] = 0.0f;
        else
            button_up_times[i] += seconds;
    }

    if (!is_used)
        idle_time += seconds;
    else
        idle_time = 0.0f;
}

Input *RS_playerInputGet(int player)
{
    return &player_inputs[player];
}

// Sets a player's controls up: nothing is pressed, and everything works as at first.
void Input::RS_init()
{
    RS_releaseAll(1);
    RS_setDefaults();
    controller = 0;
}

// Lets go of a player's controls. Buttons that are down at this moment count as up until he lets go of them.
void Input::RS_ignoreHeldButtons()
{
    RS_releaseAll(0);

    unsigned int down = RS_padGet(controller)->buttons;
    unreleased_buttons = down;
    old_pad_buttons = down;
}

// Gives the number of a button from its bit. With more than one bit set, bits 0 to 15 come first, counted upwards; only without any of them it goes down from bit 31.
int Input::RS_getButtonBit(unsigned int mask)
{
    int bit;

    if (mask & 0xffff) {
        bit = 0;
        while (!(mask & 1)) {
            mask >>= 1;
            bit++;
        }
    } else {
        // BUG: for a mask of 0 it does not end.
        bit = 31;
        while (!(mask & 0x80000000)) {
            mask <<= 1;
            bit--;
        }
    }
    return bit;
}

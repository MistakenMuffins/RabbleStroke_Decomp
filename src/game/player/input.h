#ifndef INPUT_H
#define INPUT_H

#include "common.h"
#include "math/vector.h"
#include "system/pad.h"

struct Input;

struct PLAYER;

enum { FILTER_AVERAGE_COUNT = 6 };

// Smooths a value: six averages follow it, each at a speed of its own. So the filter also tells roughly what the value was up to some time
// ago.
struct mmlFilter {
    float times[FILTER_AVERAGE_COUNT]; // rising: after so many seconds a tenth of a change is left; 1 at first
    float old_shares[FILTER_AVERAGE_COUNT]; // how much of each average stays in this step

    virtual ~mmlFilter() {}
    virtual void RS_reset() = 0; // gives it its first values
    virtual void RS_setStep(float seconds) NAMED(mmlFilter__RS_setStep); // works out old_shares for a step of this length
    virtual void RS_update(float seconds) = 0; // moves the averages towards the input, by old_shares
};

// From a (t = 0) to b (t = 1).
inline float RS_interpolate(float a, float b, float t) { return a + t * (b - a); }

struct mmlFilterVector : mmlFilter {
    Vec3 input; // the last one
    Vec3 averages[FILTER_AVERAGE_COUNT];

    virtual void RS_reset() NAMED(mmlFilterVector__RS_reset);
    virtual void RS_update(float seconds) NAMED(mmlFilterVector__RS_update);
    virtual void RS_addInput(float seconds, const Vec3 &new_input) NAMED(mmlFilterVector__RS_addInput); // the value after a step
    virtual void RS_getAverage(float time, Vec3 &result) NAMED(mmlFilterVector__RS_getAverage); // over about so many seconds
};

// The same for one number.
struct mmlFilterScalar : mmlFilter {
    float input;
    float averages[FILTER_AVERAGE_COUNT];

    virtual void RS_reset() NAMED(mmlFilterScalar__RS_reset);
    virtual void RS_update(float seconds) NAMED(mmlFilterScalar__RS_update);
    virtual void RS_addInput(float seconds, const float &new_input) NAMED(mmlFilterScalar__RS_addInput);
    virtual void RS_getAverage(float time, float &result) NAMED(mmlFilterScalar__RS_getAverage);
};

enum { INPUT_PAD_AXIS_COUNT = 6, INPUT_BUTTON_COUNT = 32, INPUT_AXIS_COUNT = 19 };
enum { INPUT_NO_AXIS = 0xffff }; // in Input::axis_indices

// The buttons of the game. Input::button_masks says which ones of the controller they are; Input::RS_setDefaults and RS_initControls of the players
// set it. A button without one of the controller is never down.
enum InputButton {
    BUTTON_CAMERA = 1,
    BUTTON_COCKPIT = 5, // changes between the views from inside and outside
    BUTTON_SLOWER = 8, // these two are always used together with AXIS_SLOWER and AXIS_FASTER, and no button of the controller is set for them
    BUTTON_FASTER = 9,
    BUTTON_FIRE = 10,
    BUTTON_SECOND_WEAPON = 11,
    BUTTON_SABER = 12, // either of these two strikes with the light saber
    BUTTON_OTHER_SABER = 13,
    BUTTON_SPIN = 15, // a craft leans over to the side of the stick without turning there
    BUTTON_L = 16, // the left trigger, pressed to its end
    BUTTON_SPECIAL = 17, // the wings, the speed-up; a walker changes its way of walking; gets off a tauntaun
    BUTTON_TARGETING = 22, // the targeting computer
    BUTTON_ANY_WEAPON = 23, // any one of those that fire or are special
    BUTTON_R = 24, // the right trigger, pressed to its end
    BUTTON_CHANGE_WEAPON = 25, // from here on for players on foot
    BUTTON_CROUCH = 26,
    BUTTON_ROLL = 27,
    BUTTON_AIM = 28,
    BUTTON_BLOCK = 29, // with the light saber
    BUTTON_LOCK = 30, // on to a target
    BUTTON_JUMP = 31
};

// The axes of the game, see Input::axis_indices.
enum InputAxis {
    AXIS_STICK_Y = 0,
    AXIS_STICK_X = 1,
    AXIS_FASTER = 2, // the right trigger
    AXIS_SLOWER = 3, // the left trigger
    AXIS_LOOK_Y = 4, // the C-stick looks around in a cockpit
    AXIS_LOOK_X = 5,
    AXIS_C_STICK_Y = 6,
    AXIS_C_STICK_X = 7,
    AXIS_FIRE = 8, // from here on: axes that do the same as the buttons with these names; most players have none for them
    AXIS_OTHER_FIRE = 9,
    AXIS_BOMB = 10,
    AXIS_OTHER_BOMB = 11,
    AXIS_SECOND_WEAPON = 12,
    AXIS_OTHER_SECOND_WEAPON = 13,
    AXIS_JUMP = 14,
    AXIS_CROUCH = 15,
    AXIS_ROLL = 16,
    AXIS_AIM = 17,
    AXIS_OTHER_AIM = 18
};

struct Input;

// The controls of a player: what his controller does now, and which buttons and axes of it stand for those of the game. The arrays with
// INPUT_PAD_AXIS_COUNT are by the axes of the controller (see RS_padGetAxis), those with INPUT_BUTTON_COUNT and INPUT_AXIS_COUNT by those of the game.
struct Input {
    int controller; // the number of the controller
    unsigned int buttons; // that are down, without unreleased_buttons and ignored_buttons
    float axes[INPUT_PAD_AXIS_COUNT];
    float old_axes[INPUT_PAD_AXIS_COUNT]; // of the frame before
    float move_times[INPUT_PAD_AXIS_COUNT]; // gets larger while an axis moves at a medium speed (see axis_step_min), and smaller again after that
    float axis_averages[INPUT_PAD_AXIS_COUNT]; // each frame half of the way to axes
    float round_axes[INPUT_PAD_AXIS_COUNT]; // axes after RS_stickCorrectOctagon
    float smooth_axes[INPUT_PAD_AXIS_COUNT]; // axes, but the main stick comes from the filter
    float side_times[INPUT_PAD_AXIS_COUNT]; // for how many seconds the axis has been on the same side
    float axis_step_min; // these two: how much an axis changes in a frame when it counts as moving, for move_times
    float axis_step_max;
    unsigned int button_masks[INPUT_BUTTON_COUNT]; // PAD_...
    int axis_indices[INPUT_AXIS_COUNT]; // which axis of the controller it is, or INPUT_NO_AXIS
    float button_times[16]; // for how many seconds each button of the controller has been down, by the number of its bit (Input::RS_update)
    float axis_times[INPUT_PAD_AXIS_COUNT]; // for how many seconds the axis has been moved
    unsigned int old_pad_buttons; // that are down, all of them; for the next frame
    unsigned char unk_1e0[0x1f8 - 0x1e0];
    unsigned int pad_buttons; // PAD_...: the buttons that have just been pressed, as they are on the controller
    unsigned int other_buttons; // the same
    unsigned int held_buttons; // all buttons that are down
    unsigned int unreleased_buttons; // buttons that count as up until he lets go of them, see Input::RS_ignoreHeldButtons
    int axis_inverted[INPUT_PAD_AXIS_COUNT];
    int button_off[INPUT_BUTTON_COUNT]; // the button counts as up, see RS_inputIsButtonOff
    int axis_off[INPUT_AXIS_COUNT]; // the axis counts as 0, see Input::RS_isAxisOff
    int is_axis_round[INPUT_AXIS_COUNT]; // the axis is read from round_axes, see Input::RS_isAxisRound
    int is_axis_smooth[INPUT_AXIS_COUNT]; // the axis is read from smooth_axes, see Input::RS_isAxisSmooth
    float smoothing_time; // over how many seconds the filter smooths the main stick; 0.1 for the Falcon's small gun
    mmlFilterVector filter; // for the main stick
    unsigned int ignored_buttons; // these never count as down; the hangar sets A and B here
    int use_other_buttons[INPUT_BUTTON_COUNT]; // the button only counts in the moment when it is pressed
    float axis_rest_times[INPUT_PAD_AXIS_COUNT]; // for how many seconds the axis has not been moved
    float button_up_times[INPUT_BUTTON_COUNT]; // for how many seconds the button of the game has been up
    float idle_time; // for how many seconds he has touched nothing

    Input() { Input::RS_init(); }
    void RS_setAxisIndex(int axis, int index) { axis_indices[axis] = index; }
    float RS_getButton(int button);
    float RS_getHeldButtons(int button);
    float RS_getAxis(int axis);
    int RS_isAxisInverted(int axis);
    float RS_getAxisValue(int axis);
    float RS_getButtonAndAxis(int button, int axis);
    float RS_getButtonTime(int button) { return button_times[Input::RS_getButtonBit(button_masks[button])]; }
    int RS_isPadPressed(unsigned int mask) { return pad_buttons & mask ? 1 : 0; }
    unsigned int RS_getMask(int button) { return button_masks[button]; }
    void RS_setMask(int button, unsigned int mask) { button_masks[button] = mask; }
    void RS_setAxisInverted(int axis, int is_inverted) { axis_inverted[axis] = is_inverted; }
    void RS_setAxisOff(int axis, int is_off) { axis_off[axis] = is_off; }
    void RS_setIsAxisSmooth(int axis, int value) { is_axis_smooth[axis] = value; }
    void RS_setButtonOff(int button, int is_off) { button_off[button] = is_off; }
    void RS_setUseOtherButtons(int button, int is_used) { use_other_buttons[button] = is_used; }
    // Whether an axis of the controller moves at a medium speed.
    int RS_isAxisMoving(int index);
    // Whether an axis of the controller counts the other way around.
    int RS_isPadAxisInverted(int index)
    {
        if (index == INPUT_NO_AXIS)
            return 0;
        return axis_inverted[index];
    }

    float RS_getFirstTrigger() NAMED(Input__RS_getFirstTrigger);
    float RS_getRoundAxis(int index) NAMED(Input__RS_getRoundAxis); // The same from round_axes and from smooth_axes. INPUT_NO_AXIS gives 0.
    float RS_getSmoothAxis(int index) NAMED(Input__RS_getSmoothAxis);
    int RS_isAxisOff(int axis) NAMED(Input__RS_isAxisOff); // the axis counts as 0
    int RS_isAxisRound(int axis) NAMED(Input__RS_isAxisRound); // read the axis with Input::RS_getRoundAxis
    int RS_isAxisSmooth(int axis) NAMED(Input__RS_isAxisSmooth); // read the axis with Input::RS_getSmoothAxis
    float RS_getSecondTrigger() NAMED(Input__RS_getSecondTrigger); // how far button 10 or axis 8 or 9 is used, whichever is most
    void RS_releaseAll(int all) NAMED(Input__RS_releaseAll); // lets go of everything; all: also what is switched off
    void RS_setDefaults() NAMED(Input__RS_setDefaults); // the usual settings
    void RS_update(float seconds) NAMED(Input__RS_update); // updates them for one frame
    void RS_init() NAMED(Input__RS_init); // they work as at first again
    void RS_ignoreHeldButtons() NAMED(Input__RS_ignoreHeldButtons); // the buttons that are down now count as up until he lets go of them
    // Finds a set bit in mask and returns its number: the lowest, if any of bits 0 to 15 is set, else the highest.
    int RS_getButtonBit(unsigned int mask) NAMED(Input__RS_getButtonBit);
};

// A step of how far the stick is moved: walking slowly, walking, running and so on.
struct StickStep {
    float limit; // up to this length
    int step;
    float low; // the value at the lower end of the step
    float high; // and at the upper one
};

enum { STICK_TABLE_COUNT = 2 };

// Belongs to a player's controls. The player's Millennium Falcon has one, a player on foot two.
struct PLAYERcontrollerInfo {
    PLAYER *owner;
    Input *input; // his controls
    int view; // the number of his picture
    int stick_index; // 0 or 1: which of the two sticks this one is for
    Vec3 stick; // where the stick points: x and z of length stick_length together, y is 0
    float stick_length; // how far it is moved, from 0 to 1
    float stick_angle; // where it points, in degrees: 0 for up, below 0 for the left half
    float stick_full_angle; // the same from 0 to 360
    signed char stick_sector; // the same in steps of 45 degrees; -1 in the middle
    int step_kind; // which of two tables says what steps are (RS_updateSteps)
    int old_step_kind;
    Vec3 stick_direction; // where the stick points in the world; 0 long in the middle.
    // The next arrays have one entry for each table of a kind; there is only one now.
    int steps[STICK_TABLE_COUNT]; // which step stick_length is in. On foot: how fast he goes with it, one of the speeds of PLAYERactor::RS_getStepSpeed
    int old_steps[STICK_TABLE_COUNT];
    float step_values[STICK_TABLE_COUNT]; // the value of the step, from its low to its high
    float step_parts[STICK_TABLE_COUNT]; // where in the step it is, from 0 to 1: how far it is on the way to the next speed
    float unk_60;
    float unk_64;
    float step_lengths[STICK_TABLE_COUNT]; // stick_length, but it stays when the stick only slips back a little
    int is_second_trigger_used; // whether one of the buttons for Input::RS_getSecondTrigger is used
    int is_fire_down; // button 10 is down
    // While the picture goes over from one camera to another, up on the stick goes on to mean the old one until he lets it go, or moves it somewhere else.
    int is_blending;
    Transform stick_view; // what the stick's directions are seen from
    Transform camera_view; // the camera now
    Transform old_view; // the one before
    float blend_time; // in seconds
    RotationBlend view_blend;
    Vec3 blend_stick; // stick when it began
    mmlFilterVector filter;
    int is_stick_slow;
    Vec3 raw_stick; // before it is smoothed
    int unk_204;
    float smoothing_time;
    int has_length_smoothing;
    float length_smoothing_time;
    float smoothing_scale; // 1 or 2 for a player on foot, see PLAYERactor::RS_updateControls
    int is_inverted; // up and down

    PLAYERcontrollerInfo(PLAYER *owner) NAMED(RS_playerControllerInfoInit);
    virtual ~PLAYERcontrollerInfo();
    virtual void RS_reset() NAMED(RS_playerControllerInfoReset); // resets it
    virtual void RS_resetFilter() NAMED(PLAYERcontrollerInfo__RS_resetFilter);
    virtual void RS_init(int new_stick_index) NAMED(PLAYERcontrollerInfo__RS_init); // resets it and takes over what it needs from its owner
    virtual void RS_getCameraTransform(Transform *result) NAMED(PLAYERcontrollerInfo__RS_getCameraTransform); // where the camera is that he looks through
    virtual void RS_updateView(float seconds) NAMED(PLAYERcontrollerInfo__RS_updateView); // works out stick_view
    virtual void RS_updateStick(float seconds) NAMED(PLAYERcontrollerInfo__RS_updateStick); // reads the stick
    virtual void RS_updateButtons(float seconds) NAMED(PLAYERcontrollerInfo__RS_updateButtons); // reads the two buttons
    virtual void RS_update(float seconds) NAMED(PLAYERcontrollerInfo__RS_update); // all three for one frame
    // Works out stick_direction, along a surface that faces up. place, the one of the camera, is not used. Returns 0.
    virtual int RS_updateStickDirection(const Vec3 *place, const Vec3 *up) NAMED(PLAYERcontrollerInfo__RS_updateStickDirection);
    virtual void RS_updateSteps(const Transform *transform, int unk_r5) NAMED(PLAYERcontrollerInfo__RS_updateSteps); // works out the steps; transform, the one of the player, and unk_r5 are not used
};

extern "C" {

// For all players: how RS_updateView goes over from one camera to another.
extern float stick_blend_duration; // for how many seconds
extern float stick_blend_free_angle; // it goes faster when the stick is moved by more than this, in degrees
extern float stick_blend_end_angle; // it is over when the stick is moved by more than this
extern float stick_blend_max_haste; // how many times as fast, at most
extern float stick_blend_haste_angle; // so many degrees more, and it is as fast as that

}

extern "C" const StickStep stick_steps[]; // the steps of a stick, for the two kinds of tables
extern "C" const StickStep other_stick_steps[];
extern "C" void RS_stickCorrectOctagon(float *x, float *y); // the two axes of a stick: makes the octagon that it can move in rounder
extern "C" int RS_inputIsButtonOff(Input *input, int button);
enum { INPUT_COUNT = 4 };
extern "C" Input player_inputs[INPUT_COUNT]; // the controls of all players

// 1 while the button is down, else 0. RS_inputIsButtonOff reads a per-button flag that makes the button count as up.
inline float Input::RS_getButton(int button)
{
    if (RS_inputIsButtonOff(this, button))
        return 0.0f;
    if (use_other_buttons[button])
        return (other_buttons & RS_getMask(button)) ? 1.0f : 0.0f;
    return (buttons & RS_getMask(button)) ? 1.0f : 0.0f;
}

inline float Input::RS_getAxis(int axis)
{
    int index = axis_indices[axis];
    if (index == INPUT_NO_AXIS)
        return 0.0f;
    return axes[index];
}

// Whether the axis of the controller that this one stands for now counts the other way around.
inline int Input::RS_isAxisInverted(int axis)
{
    int index = axis_indices[axis];
    if (index == INPUT_NO_AXIS)
        return 0;
    return axis_inverted[index];
}

// Like RS_getAxis, but obeys the three flags of the axis.
inline float Input::RS_getAxisValue(int axis)
{
    if (Input::RS_isAxisOff(axis))
        return 0.0f;
    if (Input::RS_isAxisRound(axis))
        return Input::RS_getRoundAxis(axis_indices[axis]);
    if (Input::RS_isAxisSmooth(axis))
        return Input::RS_getSmoothAxis(axis_indices[axis]);
    return RS_getAxis(axis);
}

// The sum of a button and an axis.
inline float Input::RS_getButtonAndAxis(int button, int axis)
{
    return RS_getButton(button) + RS_getAxis(axis);
}

#endif

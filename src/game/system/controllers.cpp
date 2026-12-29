#include "math_asm.h"
#include "objects/object_table.h"
#include "system/pad.h"
#include "system/random.h"

// How far the sticks and the triggers go at most when PADClamp has limited them.
#define PAD_STICK_RANGE 72.0f
#define PAD_C_STICK_RANGE 59.0f
#define PAD_TRIGGER_RANGE 150.0f

// What RS_padReadRaw takes for the whole way of the sticks and the triggers. They can go further.
#define PAD_RAW_STICK_RANGE 102.0f
#define PAD_RAW_C_STICK_RANGE 92.0f
#define PAD_RAW_TRIGGER_RANGE 200.0f

// For RS_randMixSeeds
enum { MIX_ROUNDS = 4 };

static const unsigned int first_keys[MIX_ROUNDS] = { 0xbaa96887, 0x1e17d32c, 0x03bcdc3c, 0x0f33d1b2 };
static const unsigned int second_keys[MIX_ROUNDS] = { 0x4b0f3b58, 0xe874f0c3, 0x6955c5a6, 0x55a7ca46 };

extern "C" {

// Reads the controllers: sticks and triggers as numbers up to 1, and the buttons, with the directions of the sticks among them. Up is negative for both sticks.
// Returns 1.
//
// PADClamp limits the sticks and triggers first to what every controller reaches, and takes off a part in the middle where they count as not moved.
// RS_padReadRaw does the same without it; pads_are_raw decides which one runs, in RS_padRead.
//
// Where no controller is plugged in, all values are 0, and the library looks for one again. If one is there but could not be read this time, it keeps its last
// values, without new buttons.
int RS_padReadClamped()
{
    PADRead(pad_system.statuses);
    RS_consoleResetCheckButtons(pad_system.statuses);
    PADClamp(pad_system.statuses);
    for (int i = 0; i < PAD_COUNT; i++) {
        if (pad_system.statuses[i].err == PAD_ERR_NONE) {
            pad_system.pads[i].is_connected = true;
            pad_system.pads[i].is_status_valid = true;
            pad_system.pads[i].stick_x = (float)pad_system.statuses[i].stickX * (1.0f / PAD_STICK_RANGE);
            pad_system.pads[i].stick_y = (float)-pad_system.statuses[i].stickY * (1.0f / PAD_STICK_RANGE);
            pad_system.pads[i].c_stick_x = (float)pad_system.statuses[i].substickX * (1.0f / PAD_C_STICK_RANGE);
            pad_system.pads[i].c_stick_y = (float)-pad_system.statuses[i].substickY * (1.0f / PAD_C_STICK_RANGE);
            pad_system.pads[i].trigger_left = (float)(int)pad_system.statuses[i].triggerLeft * (1.0f / PAD_TRIGGER_RANGE);
            pad_system.pads[i].trigger_right = (float)(int)pad_system.statuses[i].triggerRight * (1.0f / PAD_TRIGGER_RANGE);

            unsigned int buttons = pad_system.statuses[i].button;

            if (pad_system.pads[i].stick_x < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_LEFT;
            if (pad_system.pads[i].stick_x > PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_RIGHT;
            if (pad_system.pads[i].stick_y < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_UP;
            if (pad_system.pads[i].stick_y > PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_DOWN;
            if (pad_system.pads[i].c_stick_x < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_LEFT;
            if (pad_system.pads[i].c_stick_x > PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_RIGHT;
            if (pad_system.pads[i].c_stick_y < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_UP;
            if (pad_system.pads[i].c_stick_y > PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_DOWN;

            pad_system.pads[i].new_buttons = buttons & ~pad_system.pads[i].buttons;
            pad_system.pads[i].buttons = buttons;
        } else {
            pad_system.pads[i].is_status_valid = false;
            if (pad_system.statuses[i].err == PAD_ERR_NO_CONTROLLER) {
                pad_system.pads[i].is_connected = false;
                pad_system.pads[i].is_status_valid = true;
                pad_system.pads[i].stick_x = pad_system.pads[i].stick_y = pad_system.pads[i].c_stick_x = pad_system.pads[i].c_stick_y =
                    pad_system.pads[i].trigger_left = pad_system.pads[i].trigger_right = 0.0f;
                pad_system.pads[i].buttons = pad_system.pads[i].new_buttons = 0;
                fn_8002E3B0(pad_masks[i]);
            } else {
                pad_system.pads[i].new_buttons = 0;
            }
        }
    }
    return true;
}

// Reads the controllers like RS_padReadClamped, but without PADClamp: it only keeps sticks and triggers between -1 and 1. So a stick that nobody touches
// doesn't have to be exactly 0.
int RS_padReadRaw()
{
    PADRead(pad_system.statuses);
    RS_consoleResetCheckButtons(pad_system.statuses);
    for (int i = 0; i < PAD_COUNT; i++) {
        if (pad_system.statuses[i].err == PAD_ERR_NONE) {
            pad_system.pads[i].is_connected = true;
            pad_system.pads[i].is_status_valid = true;
            pad_system.pads[i].stick_x = (float)pad_system.statuses[i].stickX * (1.0f / PAD_RAW_STICK_RANGE);
            pad_system.pads[i].stick_x = RS_clamp(pad_system.pads[i].stick_x, -1.0f, 1.0f);
            pad_system.pads[i].stick_y = (float)-pad_system.statuses[i].stickY * (1.0f / PAD_RAW_STICK_RANGE);
            pad_system.pads[i].stick_y = RS_clamp(pad_system.pads[i].stick_y, -1.0f, 1.0f);
            pad_system.pads[i].c_stick_x = (float)pad_system.statuses[i].substickX * (1.0f / PAD_RAW_C_STICK_RANGE);
            pad_system.pads[i].c_stick_x = RS_clamp(pad_system.pads[i].c_stick_x, -1.0f, 1.0f);
            pad_system.pads[i].c_stick_y = (float)-pad_system.statuses[i].substickY * (1.0f / PAD_RAW_C_STICK_RANGE);
            pad_system.pads[i].c_stick_y = RS_clamp(pad_system.pads[i].c_stick_y, -1.0f, 1.0f);
            pad_system.pads[i].trigger_left = (float)(int)pad_system.statuses[i].triggerLeft * (1.0f / PAD_RAW_TRIGGER_RANGE);
            pad_system.pads[i].trigger_left = RS_clamp(pad_system.pads[i].trigger_left, -1.0f, 1.0f);
            pad_system.pads[i].trigger_right = (float)(int)pad_system.statuses[i].triggerRight * (1.0f / PAD_RAW_TRIGGER_RANGE);
            pad_system.pads[i].trigger_right = RS_clamp(pad_system.pads[i].trigger_right, -1.0f, 1.0f);

            unsigned int buttons = pad_system.statuses[i].button;

            if (pad_system.pads[i].stick_x < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_LEFT;
            if (pad_system.pads[i].stick_x > PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_RIGHT;
            if (pad_system.pads[i].stick_y < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_UP;
            if (pad_system.pads[i].stick_y > PAD_STICK_IS_BUTTON)
                buttons |= PAD_STICK_DOWN;
            if (pad_system.pads[i].c_stick_x < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_LEFT;
            if (pad_system.pads[i].c_stick_x > PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_RIGHT;
            if (pad_system.pads[i].c_stick_y < -PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_UP;
            if (pad_system.pads[i].c_stick_y > PAD_STICK_IS_BUTTON)
                buttons |= PAD_C_STICK_DOWN;

            pad_system.pads[i].new_buttons = buttons & ~pad_system.pads[i].buttons;
            pad_system.pads[i].buttons = buttons;
        } else {
            pad_system.pads[i].is_status_valid = false;
            if (pad_system.statuses[i].err == PAD_ERR_NO_CONTROLLER) {
                pad_system.pads[i].is_connected = false;
                pad_system.pads[i].is_status_valid = true;
                pad_system.pads[i].stick_x = pad_system.pads[i].stick_y = pad_system.pads[i].c_stick_x = pad_system.pads[i].c_stick_y =
                    pad_system.pads[i].trigger_left = pad_system.pads[i].trigger_right = 0.0f;
                pad_system.pads[i].buttons = pad_system.pads[i].new_buttons = 0;
                fn_8002E3B0(pad_masks[i]);
            } else {
                pad_system.pads[i].new_buttons = 0;
            }
        }
    }
    return true;
}

// Sets up the controllers when the game starts.
void RS_padInit()
{
    RS_memSet(&pad_system, 0, sizeof(Pads));
    pads_are_raw = false;
    fn_8002E3B0(0xf0000000); // all four
    fn_80035EB0(8); // milliseconds
}

// Reads the controllers, with the function that pads_are_raw chooses.
int RS_padRead()
{
    if (!pads_are_raw)
        return RS_padReadClamped();
    return RS_padReadRaw();
}

// Sets whether the sticks and triggers of the controllers are given as they are, without PADClamp.
void RS_padSetRaw(int is_raw)
{
    pads_are_raw = is_raw;
}

// Returns a controller.
Pad *RS_padGet(int index)
{
    return &pad_system.pads[index];
}

// How far a stick or a trigger of a controller is moved. axis: PAD_STICK_X and those after it.
void RS_padGetAxis(int player, float *value, int axis)
{
    switch (axis) {
    case PAD_STICK_X:
        *value = pad_system.pads[player].stick_x;
        break;
    case PAD_STICK_Y:
        *value = pad_system.pads[player].stick_y;
        break;
    case PAD_C_STICK_X:
        *value = pad_system.pads[player].c_stick_x;
        break;
    case PAD_C_STICK_Y:
        *value = pad_system.pads[player].c_stick_y;
        break;
    case PAD_AXIS_TRIGGER_LEFT:
        *value = pad_system.pads[player].trigger_left;
        break;
    case PAD_AXIS_TRIGGER_RIGHT:
        *value = pad_system.pads[player].trigger_right;
        break;
    }
}

// Returns the last random number, which the next one is made from (see random.h).
int RS_randGetSeed()
{
    return rand_seed;
}

// Sets the random number that the next one is made from, so that the same ones come again.
void RS_randSetSeed(int seed)
{
    rand_seed = seed;
}

// Sets the random numbers back to a fixed start.
void RS_randResetSeed()
{
    rand_seed = 123459876; // any number from 1 to 2^31 - 2 will do. With 0 all that follow would be 0, too
}

// A random number from 1 to 2^31 - 2.
int RS_randInt()
{
    return RS_getNextRandom();
}

// A random number from 0 to highest, which can come up, too.
int RS_randIntMax(int highest)
{
    return RS_getNextRandom() % (highest + 1);
}

// A random number from low to high. Both can come up.
int RS_randIntRange(int low, int high)
{
    high -= low;
    return low + RS_getNextRandom() % (high + 1);
}

// A random number from 0 to 1.
float RS_randFloat()
{
    return RS_getRandomPart();
}

// A random number from 0 to range.
float RS_randFloatMax(float range)
{
    return RS_getRandomPart() * range;
}

// A random number from low to high.
float RS_randRange(float low, float high)
{
    high -= low;
    return low + RS_getRandomPart() * high;
}

// A random number from -range to range.
float RS_randFloatAroundZero(float range)
{
    float width = range + range;

    return RS_getRandomPart() * width - range;
}

// Makes two new random numbers from two others by mixing their bits thoroughly: the generator "psdes" of the book Numerical Recipes, which is
// built like the cipher DES.
void RS_randMixSeeds(unsigned int *seed_a, unsigned int *seed_b)
{
    for (int i = 0; i < MIX_ROUNDS; i++) {
        unsigned int old = *seed_b;
        unsigned int mixed = old ^ first_keys[i];
        unsigned int low = mixed & 0xffff;
        unsigned int high = mixed >> 16;
        unsigned int sum = low * low + ~(high * high);

        mixed = (sum >> 16) | (sum << 16);
        *seed_b = *seed_a ^ ((mixed ^ second_keys[i]) + low * high);
        *seed_a = old;
    }
}

}

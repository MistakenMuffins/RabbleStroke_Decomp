// The class PLAYERrumble.

class type_info;
#pragma implementation "PLAYERrumble"

#include "hud/pause.h"
#include "player/player.h"

extern const float rumble_lengths[RUMBLE_EFFECT_COUNT]; // how long each one takes, in milliseconds
extern const float rumble_on_parts[RUMBLE_EFFECT_COUNT]; // which part of the time the motor is on at the start
extern const float rumble_step_counts[RUMBLE_EFFECT_COUNT]; // how many steps it has
extern float rumble_on_times[RUMBLE_EFFECT_COUNT][RUMBLE_STEP_COUNT]; // the times that the motor is on
extern float rumble_off_times[RUMBLE_EFFECT_COUNT][RUMBLE_STEP_COUNT]; // and off
extern int rumble_effects_filled; // whether they are filled

// Fills the tables of the ways to rumble, once. Every effect starts strong and gets weaker with each step.
void RS_rumbleInitEffects()
{
    if (rumble_effects_filled)
        return;
    rumble_manager.RS_stopAll();
    for (unsigned int i = 0; i < RUMBLE_EFFECT_COUNT; i++) {
        rumble_effects[i].length = rumble_lengths[i] * 0.001f;
        rumble_effects[i].count = (unsigned short)rumble_step_counts[i];
        rumble_effects[i].on_times = rumble_on_times[i];
        rumble_effects[i].off_times = rumble_off_times[i];
        for (unsigned int j = 0; j < (unsigned int)rumble_step_counts[i]; j++) {
            float step_length = rumble_lengths[i] * 0.001f / rumble_step_counts[i];
            float on_part = rumble_on_parts[i] * (1.0f - j / (rumble_step_counts[i] - 1.0f));

            rumble_on_times[i][j] = step_length * on_part;
            rumble_off_times[i][j] = step_length * (1.0f - on_part);
        }
    }
    rumble_effects_filled = 1;
}

PLAYERrumble::PLAYERrumble(PLAYER *owner)
{
    this->owner = owner;
    RS_rumbleInitEffects();
    player = owner->player;
    effect = no_rumble;
    effect_number = 0;
}

PLAYERrumble::~PLAYERrumble()
{
    RS_rumbleStop(this);
}

// Shakes the controller of a player for a hit, by what has hit him and how bad that is.
void RS_rumbleStartForHit(PLAYERrumble *rumble, const Message *message)
{
    int step = RS_playerFindHealthStep(rumble->owner, message->damage);

    switch (message->type) {
    case MESSAGE_LASER_HIT:
    case MESSAGE_ION_HIT:
    case MESSAGE_ROCKET_HIT:
        RS_rumbleStart(rumble, RUMBLE_SHOT);
        break;
    case MESSAGE_FLAK:
        if (step <= 1)
            RS_rumbleStart(rumble, RUMBLE_CRASH_SMALL);
        else if (step <= 4)
            RS_rumbleStart(rumble, RUMBLE_CRASH_MEDIUM);
        else
            RS_rumbleStart(rumble, RUMBLE_CRASH_BIG);
        break;
    default:
        RS_rumbleStart(rumble, RUMBLE_CRASH_MEDIUM);
        break;
    }
}

// Starts one of the ways to shake the controller of a player, unless a stronger one is on.
void RS_rumbleStart(PLAYERrumble *rumble, int effect)
{
    if (rumble->effect_number > effect && rumble_manager.controllers[rumble->player].is_active)
        return;
    if (rumble->effect != no_rumble)
        RS_rumbleManagerStopEffect(&rumble_manager, rumble->player, rumble->effect);
    rumble->effect = RS_rumbleManagerStart(&rumble_manager, rumble->player, &rumble_effects[effect]);
    if (rumble->effect != no_rumble)
        rumble->effect_number = effect;
}

// Stops the rumble of a player's controller.
void RS_rumbleStop(PLAYERrumble *rumble)
{
    RS_rumbleManagerStop(&rumble_manager, rumble->player);
    if (rumble->effect != no_rumble) {
        rumble->effect = no_rumble;
        rumble->effect_number = 0;
    }
}

// The same as RS_rumbleStop.
void RS_rumbleReset(PLAYERrumble *rumble)
{
    RS_rumbleManagerStop(&rumble_manager, rumble->player);
    if (rumble->effect != no_rumble) {
        rumble->effect = no_rumble;
        rumble->effect_number = 0;
    }
}

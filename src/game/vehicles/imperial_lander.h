// The landers of the Empire: one brings objects, the other one a box with an AT-ST.

#ifndef IMPERIAL_LANDER_H
#define IMPERIAL_LANDER_H

#include "characters/character.h"
#include "level_data/level_data.h"
#include "scripts/script.h"

// Gives the lander the settings for its flight. new_drop_event and new_leave_flag: handles; has_box: it brings an AT-ST.
inline void AIMOVElander::RS_setUp(int braking_seconds, unsigned int new_drop_event, float new_drop_pitch, float new_leave_pitch,
    float new_drop_pitch_time, float new_leave_pitch_time, float new_level_time, unsigned int new_leave_flag, int has_box)
{
    ramp_position = 1.0f;
    drop_event = new_drop_event;
    if (control == 0) {
        drop_place = RS_pathDistanceOfLink(path, new_drop_event);
        braking_time = braking_seconds;
        leave_flag = RS_getFlagNumber(new_leave_flag);
        drop_pitch = new_drop_pitch;
        leave_pitch = new_leave_pitch;
        drop_pitch_time = new_drop_pitch_time;
        leave_pitch_time = new_leave_pitch_time;
        level_time = new_level_time;
    } else
        braking_time = 0.0f;

    if (braking_time < 0.0f) {
        state = LANDER_WAITS;
        ramp_position = 0.0f;
        way_speed = path->speed;
        RS_pathSetSpeedTarget(path, 0.0f, 0.0f, 0);
    } else
        state = LANDER_COMES;

    if (has_box) {
        keeps_moving = 1;
        ramp_part = 0;
    } else {
        keeps_moving = 0;
        ramp_part = 0;
    }
    RS_setRamp(ramp_part, ramp_position);
}

// Moves the ramp from 1 to 0, in two seconds.
inline void AIMOVElander::RS_openRamp(float seconds)
{
    if (ramp_position > 0.0f) {
        ramp_position -= seconds * 0.5f;
        if (ramp_position < 0.0f)
            ramp_position = 0.0f;
        RS_setRamp(ramp_part, ramp_position);
    }
}

extern "C" {

void RS_landerBoxRelease(AIimperialLanderBox *box);
void RS_landerBoxSetDoorAnim(AIimperialLanderBox *ai, int part, float position);
void RS_landerBoxImpactFx(AIimperialLanderBox *box);

}

#endif

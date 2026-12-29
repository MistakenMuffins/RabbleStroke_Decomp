// The classes PLAYERconfigEntryHan and PLAYERconfigEntryHanEmpire.

class type_info;
#pragma implementation "PLAYERconfigEntryHan"
#pragma implementation "PLAYERconfigEntryHanEmpire"

#include "math/vector.h"
#include "player/player_config.h"
#include "player_craft/craft_config.h"

// Sets the values that all kinds of Han as a player on foot have.
void PLAYERconfigEntryHan::RS_setCommonDefaults()
{
    PLAYERconfigEntryActor::RS_setDefaults();
    RS_setConfigName(this, "hanCharacter");

    float lowest_speed = RS_metresPerSecond(-4.0f);
    float usual_speed = 0.0f;
    float highest_speed = 6.3f;
    min_speed = speed_scale * lowest_speed;
    idle_speed = usual_speed;
    max_speed = speed_scale * highest_speed;
    accel = max_speed * 0.1f;
    max_accel = max_speed * 0.1f;
    brake_rate = -max_speed * 0.1f;
    max_brake_rate = -max_speed * 0.1f;
    idle_accel = -brake_rate;
    yaw_speed = 3600.0f;
    pitch_speed = 0.0f;
    min_pitch = 0.0f;
    max_pitch = 0.0f;
    roll_speed = 0.0f;
    min_roll = 0.0f;
    max_roll = 0.0f;
    agility = 1.4f;
    roll_agility = 1.8f;
    track_count = 4;
    heal_time = 100.0f;
    health = RS_craftHealth(150.0f);
    cam_dist = 8.0f;
    look_around_pitch_min = -40.0f;
    look_around_pitch_max = 40.0f;
    look_around_turn_min = -40.0f;
    look_around_turn_max = 40.0f;
    unk_a0 = 100.0f;
    unk_a4 = 100.0f;
    tight_turn_roll_scale = 2.2f;
    tight_turn_yaw_scale = 2.2f;
    co_friction = -0.2f;
    co_reflectance = 0.0f;
    min_walking_speed = 0.4f;
    speed_step_1 = 0.2f;
    stand_speed = 0.2f;
    speed_step_3 = 1.8f;
    speed_step_4 = 3.0f;
    back_speed_step_2 = 0.4f;
    back_speed_step_1 = 0.2f;
    back_speed_step_3 = 1.0f;
    back_speed_step_4 = 2.2f;
    unk_f8 = 2.0f;
    side_walk_speed = 2.8f;
    side_run_speed = 3.8f;
}

PLAYERconfigEntryHan::PLAYERconfigEntryHan()
{
    RS_setDefaults();
}

PLAYERconfigEntryHan::~PLAYERconfigEntryHan()
{
}

// The settings of Han as a player on foot.
void PLAYERconfigEntryHan::RS_setDefaults()
{
    RS_setCommonDefaults();
    RS_loadSettings();
}

PLAYERconfigEntryHanEmpire::PLAYERconfigEntryHanEmpire()
{
    RS_setDefaults();
}

// The settings of Han with the clothes of the Empire as a player on foot: he has a name of his own and another speed.
void PLAYERconfigEntryHanEmpire::RS_setDefaults()
{
    RS_setCommonDefaults();
    max_speed = speed_scale * (23.0f * 1000.0f / 60.0f / 60.0f);
    RS_gsysStrncpy(name, "hanEmpire", sizeof(name));
    name[sizeof(name) - 1] = 0;
    RS_loadSettings();
}

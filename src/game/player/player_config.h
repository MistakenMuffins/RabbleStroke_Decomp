#ifndef PLAYER_CONFIG_H
#define PLAYER_CONFIG_H

#include "common.h"

extern "C" char *RS_gsysStrncpy(char *to, const char *from, int size);

// How a player's craft or character handles. The names in quotes are those of the settings in the registry, which RS_loadSettings reads.

struct PLAYERconfigEntry {
    float speed_scale; // a factor for the speeds below
    // It is a walker, or he is on foot: water does not count as ground for him. The names of this one and of slides are from the registry, like those
    // in quotes below.
    bool walks;
    bool slides;
    float min_speed; // "minSpeed", its lowest speed
    float max_speed; // "maxSpeed", its highest speed
    float idle_speed; // "idleSpeed"
    float min_walking_speed; // "minWalkingSpeed"
    float accel; // "accel"
    float max_accel; // "maxAccel"
    float idle_accel; // "idleAccel"
    float brake_rate; // "brakeRate"
    float max_brake_rate; // "maxBrakeRate"
    int slows_to_idle; // not 0: it also comes back to idle_speed from a higher speed while he presses nothing
    float yaw_speed; // "yawSpeed"
    unsigned char unk_38[0x3c - 0x38];
    float pitch_speed; // "pitchSpeed"
    float min_pitch;
    float max_pitch;
    float roll_speed; // "rollSpeed"
    float min_roll; // "minRoll"
    float max_roll; // "maxRoll"
    float tight_turn_roll_scale; // "tightTurnRollScale"
    float tight_turn_yaw_scale; // "tightTurnYawScale"
    float tight_turn_pitch_scale;
    float agility; // "agility"
    float roll_agility; // "rollAgility"
    float yaw_scale; // these two: scales for how fast the stick turns him, to the side and up or down
    float pitch_scale;
    float unk_70;
    float co_reflectance; // "CoReflectance". This one and the next are for what he flies or runs into, see CLSNhandler
    float co_friction; // "CoFriction"
    float health; // "maxHealth": the most that the player can have
    float heal_time; // "shieldsRechargeTime": so many seconds of standing still give a player on foot all of it back
    float ion_off_time; // how long an ion weapon switches his ship off, in seconds
    int unk_88;
    float cam_dist; // "camDist"
    float look_around_pitch_min; // "lookAroundPitchMin"
    float look_around_pitch_max; // "lookAroundPitchMax"
    float look_around_turn_min; // "lookAroundTurnMin"
    float look_around_turn_max; // "lookAroundTurnMax"
    float unk_a0;
    float unk_a4;
    char name[0x20];
    int track_count; // how many animations its model can play at the same time
    int has_grenades; // whether a player on foot has grenades
    int shows_start;

    PLAYERconfigEntry() { RS_setDefaults(); }
    void RS_setName(const char *new_name)
    {
        RS_gsysStrncpy(name, new_name, sizeof(name));
        name[sizeof(name) - 1] = 0;
    }
    virtual ~PLAYERconfigEntry();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntry__RS_setDefaults); // sets every value
    virtual void RS_loadSettings() NAMED(PLAYERconfigEntry__RS_loadSettings); // reads the values that the registry has for it
    virtual void RS_copySpeeds(const PLAYERconfigEntry *other) NAMED(PLAYERconfigEntry__RS_copySpeeds); // takes over the speeds of another one, also of another kind
    virtual void RS_copyTurnSpeeds(const PLAYERconfigEntry *other) NAMED(PLAYERconfigEntry__RS_copyTurnSpeeds); // and how fast it turns
};

// PLAYERconfigEntryCraft::RS_loadSettings reads these from the registry (autoPitchSpeed and so on). Angles are in degrees, times in seconds.
struct PLAYERconfigEntryCraft : PLAYERconfigEntry {
    float no_yaw_angle;
    float unk_dc;
    float yaw_scale_special; // these two instead of yaw_scale and pitch_scale, with PLAYERS_ONE_START_SHOT
    float pitch_scale_special;
    float yaw_scale_with_cable; // and these with the tow cable of the snow speeder out
    float pitch_scale_with_cable;
    int hovers; // it stays near the ground
    int keeps_to_ground; // it is held at hover_height over the ground, however high it is; without hovers it is also put upright and onto the ground when it starts
    float hover_height;
    float hover_upper_height;
    float hover_k_spring;
    float hover_k_damping;
    float hover_speed_blend_scale;
    float hover_gravity;
    float hover_ceiling;
    float hover_ceiling_soft;
    float hover_ceiling_extra; // how much higher hover_ceiling is while a bike speeds up. For the snow speeder: times hover_extra_part
    float unk_11c;
    float hover_push_down_time;
    int avoids_ground; // 1 at first; see PLAYERcraft::RS_avoidsGround
    float ground_range_part; // heights of the ground ahead that differ by more than this don't count, as a share of the room between the ground and the ceiling
    float bob_x_magnitude;
    float bob_y_magnitude;
    float bob_x_speed;
    float bob_y_speed;
    float bob_k_spring;
    float bob_k_damping;
    float bob_ease_in_time;
    float sliding_damp;
    float sliding_damp_accel;
    float sliding_accel_max_time;
    int has_boost; // it can speed up
    float boost_time; // how long a speed-up takes
    float boost_recharge_time; // from one to the next, at least
    // How much faster the ship is while it speeds up, or, if it has wings, while they are not in the place for fighting: 0.5 for half as much again.
    // Meanwhile agility is multiplied by boost_agility_scale.
    float boost_speed_scale;
    float boost_agility_scale;
    float auto_pitch_speed;
    float auto_pitch_threshold;
    float auto_pitch_min_threshold;
    float auto_roll_speed;
    float auto_roll_threshold;
    float auto_roll_min_threshold;
    float auto_align_delay;
    int auto_align_check_all_input;
    float auto_align_angle_speed;
    float auto_align_min_angle;
    float craft_switch_time; // how many seconds he takes to fly to another craft that he changes to
    int has_droid; // it has R2 in it
    int recharges_shields; // also without him
    float r2_dead_ratio; // with less of its health than this, R2 is destroyed
    float repair_ratio; // so many parts of its health R2 can repair
    float fatal_collision_angle;
    float fatal_object_collision_angle;
    float max_ramming_damage;
    unsigned int collision_upper_damage;
    unsigned int collision_lower_damage;
    unsigned int collision_object_upper_damage;
    unsigned int collision_object_lower_damage;
    float inner_chase_dist; // from here on for the camera that chases an object, see CameraTargetFinder
    float outer_chase_dist;
    float inner_chase_angle;
    float outer_chase_angle;
    float chase_delay;
    float chase_min_time;
    float cockpit_pitch_scale;
    float cockpit_turn_scale;

    PLAYERconfigEntryCraft() NAMED(PLAYERconfigEntryCraft__ctor);
    virtual ~PLAYERconfigEntryCraft();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryCraft__RS_setDefaults); // the general defaults
    virtual void RS_loadSettings() NAMED(PLAYERconfigEntryCraft__RS_loadSettings);
};

// For a player on foot.
struct PLAYERconfigEntryActor : PLAYERconfigEntry {
    float speed_step_1; // The speeds that the steps of the stick stand for, see PLAYERactor::RS_getStepSpeed; the second one is min_walking_speed. The ones for back and to the side choose the animation.
    float back_speed_step_1;
    float back_speed_step_2;
    float speed_step_3;
    float back_speed_step_3;
    float speed_step_4;
    float back_speed_step_4;
    float stand_speed; // below this he stands
    float unk_f8;
    float side_walk_speed;
    float side_run_speed;
    // How far he can turn his head or his aim away from ahead, in degrees (PLAYERrider::RS_aimInLocalDirection). The first two are also how far his body may turn away from where
    // he goes, see PLAYERactor::RS_getBodyDirection.
    float minus_x_yaw; // to the other side,
    float x_yaw; // up
    float up_pitch; // and down
    float down_pitch;
    float unk_114;
    float unk_118;
    float unk_11c;
    float unk_120;
    float unk_124;
    int walks_all_ways; // he can walk sideways and backwards while he looks at a target; else he turns around first
    int can_jump_twice; // he can jump again in the air
    float target_range; // how far away his targets can be
    float close_target_range; // the same as long as he cannot aim well (PLAYERactor::aim_range_part is 0)
    int loses_weapons; // see PLAYERactor::RS_removeExtraGuns
    int takes_pickups; // whether he takes weapons that lie on the ground: 1 at first, 0 for the Jedi

    PLAYERconfigEntryActor() NAMED(PLAYERconfigEntryActor__ctor);
    virtual ~PLAYERconfigEntryActor();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryActor__RS_setDefaults);
};

struct PLAYERconfigEntryHan : PLAYERconfigEntryActor {
    PLAYERconfigEntryHan() NAMED(PLAYERconfigEntryHan__ctor);
    virtual ~PLAYERconfigEntryHan();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryHan__RS_setDefaults); // sets every value
    virtual void RS_setCommonDefaults() NAMED(PLAYERconfigEntryHan__RS_setCommonDefaults); // the values that all kinds of Han have
};

// Han with the clothes of the Empire.
struct PLAYERconfigEntryHanEmpire : PLAYERconfigEntryHan {
    PLAYERconfigEntryHanEmpire() NAMED(PLAYERconfigEntryHanEmpire__ctor);
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryHanEmpire__RS_setDefaults); // sets every value, starting with the name
};

struct PLAYERconfigEntrySpeederBike : PLAYERconfigEntryCraft {
    PLAYERconfigEntrySpeederBike(const char *name) NAMED(PLAYERconfigEntrySpeederBike__ctor);
    virtual ~PLAYERconfigEntrySpeederBike();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntrySpeederBike__RS_setDefaults); // sets every value but the name
};

struct PLAYERconfigEntryXWing : PLAYERconfigEntryCraft {
    PLAYERconfigEntryXWing() NAMED(PLAYERconfigEntryXWing__ctor);
    virtual ~PLAYERconfigEntryXWing();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryXWing__RS_setDefaults); // sets every value, starting with the name "xwing"
};

// These only set other values in RS_setDefaults, starting with the name.
struct PLAYERconfigEntryAWing : PLAYERconfigEntryCraft {
    PLAYERconfigEntryAWing() NAMED(PLAYERconfigEntryAWing__ctor);
    virtual ~PLAYERconfigEntryAWing();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryAWing__RS_setDefaults);
};

struct PLAYERconfigEntryBWing : PLAYERconfigEntryCraft {
    PLAYERconfigEntryBWing() NAMED(PLAYERconfigEntryBWing__ctor);
    virtual ~PLAYERconfigEntryBWing();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryBWing__RS_setDefaults);
};

struct PLAYERconfigEntryCloudCar : PLAYERconfigEntryCraft {
    PLAYERconfigEntryCloudCar() NAMED(PLAYERconfigEntryCloudCar__ctor);
    virtual ~PLAYERconfigEntryCloudCar();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryCloudCar__RS_setDefaults);
};

struct PLAYERconfigEntryImperialShuttle : PLAYERconfigEntryCraft {
    PLAYERconfigEntryImperialShuttle() NAMED(PLAYERconfigEntryImperialShuttle__ctor);
    virtual ~PLAYERconfigEntryImperialShuttle();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryImperialShuttle__RS_setDefaults);
};

struct PLAYERconfigEntryImperialShuttleGun : PLAYERconfigEntryCraft {
    PLAYERconfigEntryImperialShuttleGun() NAMED(PLAYERconfigEntryImperialShuttleGun__ctor);
    virtual ~PLAYERconfigEntryImperialShuttleGun();
    virtual void RS_setDefaults() NAMED(RS_shuttleGunInit);
};

struct PLAYERconfigEntryImperialTripodGun : PLAYERconfigEntryCraft {
    PLAYERconfigEntryImperialTripodGun() NAMED(PLAYERconfigEntryImperialTripodGun__ctor);
    virtual ~PLAYERconfigEntryImperialTripodGun();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryImperialTripodGun__RS_setDefaults);
};

struct PLAYERconfigEntryMilleniumFalcon : PLAYERconfigEntryCraft {
    PLAYERconfigEntryMilleniumFalcon() NAMED(PLAYERconfigEntryMilleniumFalcon__ctor);
    virtual ~PLAYERconfigEntryMilleniumFalcon();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryMilleniumFalcon__RS_setDefaults);
};

struct PLAYERconfigEntryMilleniumFalconGun : PLAYERconfigEntryCraft {
    PLAYERconfigEntryMilleniumFalconGun() NAMED(PLAYERconfigEntryMilleniumFalconGun__ctor);
    virtual ~PLAYERconfigEntryMilleniumFalconGun();
    virtual void RS_setDefaults() NAMED(RS_falconGunInit);
};

struct PLAYERconfigEntryMilleniumFalconMiniGun : PLAYERconfigEntryCraft {
    PLAYERconfigEntryMilleniumFalconMiniGun() NAMED(PLAYERconfigEntryMilleniumFalconMiniGun__ctor);
    virtual ~PLAYERconfigEntryMilleniumFalconMiniGun();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryMilleniumFalconMiniGun__RS_setDefaults);
};

struct PLAYERconfigEntryNSF : PLAYERconfigEntryCraft {
    PLAYERconfigEntryNSF() NAMED(PLAYERconfigEntryNSF__ctor);
    virtual ~PLAYERconfigEntryNSF();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryNSF__RS_setDefaults);
};

struct PLAYERconfigEntrySkyHopper : PLAYERconfigEntryCraft {
    PLAYERconfigEntrySkyHopper() NAMED(PLAYERconfigEntrySkyHopper__ctor);
    virtual ~PLAYERconfigEntrySkyHopper();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntrySkyHopper__RS_setDefaults);
};

struct PLAYERconfigEntrySlave : PLAYERconfigEntryCraft {
    PLAYERconfigEntrySlave() NAMED(PLAYERconfigEntrySlave__ctor);
    virtual ~PLAYERconfigEntrySlave();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntrySlave__RS_setDefaults);
};

struct PLAYERconfigEntryYWing : PLAYERconfigEntryCraft {
    PLAYERconfigEntryYWing() NAMED(PLAYERconfigEntryYWing__ctor);
    virtual ~PLAYERconfigEntryYWing();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryYWing__RS_setDefaults);
};

struct PLAYERconfigEntryTieInterceptor : PLAYERconfigEntryCraft {
    PLAYERconfigEntryTieInterceptor() NAMED(PLAYERconfigEntryTieInterceptor__ctor);
    virtual ~PLAYERconfigEntryTieInterceptor();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryTieInterceptor__RS_setDefaults);
};

struct PLAYERconfigEntryTieBomber : PLAYERconfigEntryCraft {
    PLAYERconfigEntryTieBomber() NAMED(PLAYERconfigEntryTieBomber__ctor);
    virtual ~PLAYERconfigEntryTieBomber();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryTieBomber__RS_setDefaults);
};

struct PLAYERconfigEntryTieHunter : PLAYERconfigEntryCraft {
    PLAYERconfigEntryTieHunter() NAMED(PLAYERconfigEntryTieHunter__ctor);
    virtual ~PLAYERconfigEntryTieHunter();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryTieHunter__RS_setDefaults);
};

struct PLAYERconfigEntryTieFighter : PLAYERconfigEntryCraft {
    PLAYERconfigEntryTieFighter() NAMED(PLAYERconfigEntryTieFighter__ctor);
    virtual ~PLAYERconfigEntryTieFighter();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryTieFighter__RS_setDefaults);
};

struct PLAYERconfigEntryTieVader : PLAYERconfigEntryCraft {
    PLAYERconfigEntryTieVader() NAMED(PLAYERconfigEntryTieVader__ctor);
    virtual ~PLAYERconfigEntryTieVader();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryTieVader__RS_setDefaults);
};

struct PLAYERconfigEntryATATGun : PLAYERconfigEntryCraft {
    PLAYERconfigEntryATATGun() NAMED(PLAYERconfigEntryATATGun__ctor);
    virtual ~PLAYERconfigEntryATATGun();
    virtual void RS_setDefaults() NAMED(RS_atatGunInit);
};

struct PLAYERconfigEntryATST : PLAYERconfigEntryCraft {
    PLAYERconfigEntryATST() NAMED(PLAYERconfigEntryATST__ctor);
    virtual ~PLAYERconfigEntryATST();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryATST__RS_setDefaults);
};

struct PLAYERconfigEntryATPT : PLAYERconfigEntryCraft {
    PLAYERconfigEntryATPT() NAMED(PLAYERconfigEntryATPT__ctor);
    virtual ~PLAYERconfigEntryATPT();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryATPT__RS_setDefaults);
};

struct PLAYERconfigEntrySnowSpeeder : PLAYERconfigEntryCraft {
    PLAYERconfigEntrySnowSpeeder() NAMED(PLAYERconfigEntrySnowSpeeder__ctor);
    virtual ~PLAYERconfigEntrySnowSpeeder();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntrySnowSpeeder__RS_setDefaults);
};

struct PLAYERconfigEntryJSF : PLAYERconfigEntryCraft {
    PLAYERconfigEntryJSF() NAMED(PLAYERconfigEntryJSF__ctor);
    virtual ~PLAYERconfigEntryJSF();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryJSF__RS_setDefaults);
};

struct PLAYERconfigEntryLandSpeeder : PLAYERconfigEntryCraft {
    PLAYERconfigEntryLandSpeeder() NAMED(PLAYERconfigEntryLandSpeeder__ctor);
    virtual ~PLAYERconfigEntryLandSpeeder();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryLandSpeeder__RS_setDefaults);
};

struct PLAYERconfigEntryRudi : PLAYERconfigEntryCraft {
    PLAYERconfigEntryRudi() NAMED(PLAYERconfigEntryRudi__ctor);
    virtual ~PLAYERconfigEntryRudi();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryRudi__RS_setDefaults);
};

struct PLAYERconfigEntryDarthVader : PLAYERconfigEntryActor {
    PLAYERconfigEntryDarthVader() NAMED(PLAYERconfigEntryDarthVader__ctor);
    virtual ~PLAYERconfigEntryDarthVader();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryDarthVader__RS_setDefaults);
};

struct PLAYERconfigEntryLuke : PLAYERconfigEntryActor {
    PLAYERconfigEntryLuke() NAMED(PLAYERconfigEntryLuke__ctor);
    virtual ~PLAYERconfigEntryLuke();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryLuke__RS_setDefaults);
};

struct PLAYERconfigEntryLeia : PLAYERconfigEntryActor {
    PLAYERconfigEntryLeia() NAMED(PLAYERconfigEntryLeia__ctor);
    virtual ~PLAYERconfigEntryLeia();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryLeia__RS_setDefaults);
};

struct PLAYERconfigEntryTaunTaun : PLAYERconfigEntryActor {
    PLAYERconfigEntryTaunTaun() NAMED(PLAYERconfigEntryTaunTaun__ctor);
    virtual ~PLAYERconfigEntryTaunTaun();
    virtual void RS_setDefaults() NAMED(PLAYERconfigEntryTaunTaun__RS_setDefaults);
};

// The settings of all craft and characters.
struct PlayerConfigs {
    unsigned int count;
    PLAYERconfigEntry **entries; // one for each PLAYER::PLAYER_TYPE

    PlayerConfigs()
    {
        entries = 0;
        count = 0;
    }
};

extern "C" {
void RS_lukeConfigSetAbilities(int type, PLAYERconfigEntryActor *config); // sets what differs between the kinds of Luke; type: a PLAYER::PLAYER_TYPE

extern PlayerConfigs player_configs;
void RS_playerConfigsCreate(PlayerConfigs *configs); // makes them
void RS_playerConfigsFree(PlayerConfigs *configs); // deletes them
void RS_playerConfigCopyNames(); // copies the names of all into a table
char *RS_gsysStrrchr(const char *text, int letter);

}

#endif

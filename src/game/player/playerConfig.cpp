// The classes PLAYERconfigEntry, PLAYERconfigEntryCraft and PLAYERconfigEntryActor.

class type_info;
#pragma implementation "PLAYERconfigEntry"
#pragma implementation "PLAYERconfigEntryCraft"
#pragma implementation "PLAYERconfigEntryActor"

#include "math/vector.h"
#include "player/config_registry.h"
#include "player/player.h"
#include "player/player_config.h"

// The settings of all craft and characters, none yet.
PlayerConfigs player_configs;

// Sets every value of the settings that crafts and characters have in common to what it is if nobody else sets it: no speed at all, a health of 100.
void PLAYERconfigEntry::RS_setDefaults()
{
    speed_scale = 0.9f;
    walks = 0;
    slides = 0;
    min_speed = 0.0f;
    max_speed = 0.0f;
    idle_speed = 0.0f;
    min_walking_speed = 0.0f;
    accel = 0.0f;
    max_accel = 0.0f;
    idle_accel = 0.0f;
    brake_rate = 0.0f;
    max_brake_rate = 0.0f;
    slows_to_idle = 0;
    yaw_speed = 0.0f;
    pitch_speed = 0.0f;
    min_pitch = 0.0f;
    max_pitch = 0.0f;
    roll_speed = 0.0f;
    min_roll = 0.0f;
    max_roll = 0.0f;
    agility = 1.6f;
    roll_agility = 1.75f;
    health = 100.0f;
    heal_time = 100.0f;
    yaw_scale = 0.7f;
    pitch_scale = 0.75f;
    unk_88 = 2;
    cam_dist = RS_units(1.5f);
    look_around_pitch_min = -25.0f;
    look_around_pitch_max = 20.0f;
    look_around_turn_min = -75.0f;
    look_around_turn_max = 75.0f;
    unk_a4 = unk_a0 = 100.0f;
    tight_turn_pitch_scale = tight_turn_yaw_scale = tight_turn_roll_scale = 1.15f;
    unk_70 = 1000.0f;
    co_reflectance = 0.0f;
    co_friction = -0.2f;
    ion_off_time = 5.0f;
    shows_start = 0;
}

// Reads what the registry has for the settings of a craft or character, from the folder with its name. What isn't there stays as it was.
void PLAYERconfigEntry::RS_loadSettings()
{
    char path[64];

    // always true: name is an array
    if (name) {
        RegistryKey *key = RS_findConfigKey(level_registry, path, name);
        if (key) {
            RS_regGetFloat(key, "minSpeed", &min_speed);
            RS_regGetFloat(key, "maxSpeed", &max_speed);
            RS_regGetFloat(key, "idleSpeed", &idle_speed);
            RS_regGetFloat(key, "minWalkingSpeed", &min_walking_speed);
            RS_regGetFloat(key, "accel", &accel);
            RS_regGetFloat(key, "maxAccel", &max_accel);
            RS_regGetFloat(key, "idleAccel", &idle_accel);
            RS_regGetFloat(key, "brakeRate", &brake_rate);
            RS_regGetFloat(key, "maxBrakeRate", &max_brake_rate);
            RS_regGetFloat(key, "yawSpeed", &yaw_speed);
            RS_regGetFloat(key, "pitchSpeed", &pitch_speed);
            RS_regGetFloat(key, "rollSpeed", &roll_speed);
            RS_regGetFloat(key, "minRoll", &min_roll);
            RS_regGetFloat(key, "maxRoll", &max_roll);
            RS_regGetFloat(key, "tightTurnRollScale", &tight_turn_roll_scale);
            RS_regGetFloat(key, "tightTurnYawScale", &tight_turn_yaw_scale);
            RS_regGetFloat(key, "agility", &agility);
            RS_regGetFloat(key, "rollAgility", &roll_agility);
            RS_regGetFloat(key, "maxHealth", &health);
            RS_regGetFloat(key, "shieldsRechargeTime", &heal_time);
            RS_regGetFloat(key, "camDist", &cam_dist);
            RS_regGetFloat(key, "lookAroundPitchMin", &look_around_pitch_min);
            RS_regGetFloat(key, "lookAroundPitchMax", &look_around_pitch_max);
            RS_regGetFloat(key, "lookAroundTurnMin", &look_around_turn_min);
            RS_regGetFloat(key, "lookAroundTurnMax", &look_around_turn_max);
            RS_regGetBool(key, "slides", (int *)&slides);
            RS_regGetBool(key, "walks", (int *)&walks);
            RS_regGetFloat(key, "CoFriction", &co_friction);
            RS_regGetFloat(key, "CoReflectance", &co_reflectance);
        }
    }
}

// Reads what the registry has for the settings of a craft: first those that all have, then its own.
void PLAYERconfigEntryCraft::RS_loadSettings()
{
    char path[64];

    // always true: name is an array
    if (name) {
        PLAYERconfigEntry::RS_loadSettings();
        RegistryKey *key = RS_findConfigKey(level_registry, path, name);
        if (key) {
            RS_regGetFloat(key, "noYawAngle", &no_yaw_angle);
            RS_regGetFloat(key, "autoPitchSpeed", &auto_pitch_speed);
            RS_regGetFloat(key, "autoPitchThreshold", &auto_pitch_threshold);
            RS_regGetFloat(key, "autoPitchMinThreshold", &auto_pitch_min_threshold);
            RS_regGetFloat(key, "autoRollSpeed", &auto_roll_speed);
            RS_regGetFloat(key, "autoRollThreshold", &auto_roll_threshold);
            RS_regGetFloat(key, "autoRollMinThreshold", &auto_roll_min_threshold);
            RS_regGetFloat(key, "fatalCollisionAngle", &fatal_collision_angle);
            RS_regGetFloat(key, "maxRammingDamage", &max_ramming_damage);
            RS_regGetFloat(key, "cockpitPitchScale", &cockpit_pitch_scale);
            RS_regGetFloat(key, "cockpitTurnScale", &cockpit_turn_scale);
            RS_regGetFloat(key, "autoAlignDelay", &auto_align_delay);
            RS_regGetBool(key, "autoAlignCheckAllInput", &auto_align_check_all_input);
            RS_regGetFloat(key, "autoAlignAngleSpeed", &auto_align_angle_speed);
            RS_regGetFloat(key, "autoAlignMinAngle", &auto_align_min_angle);
            RS_regGetFloat(key, "hoverHeight", &hover_height);
            RS_regGetFloat(key, "hoverUpperHeight", &hover_upper_height);
            RS_regGetFloat(key, "hoverKSpring", &hover_k_spring);
            RS_regGetFloat(key, "hoverKDamping", &hover_k_damping);
            RS_regGetFloat(key, "hoverSpeedBlendScale", &hover_speed_blend_scale);
            RS_regGetFloat(key, "hoverGravity", &hover_gravity);
            RS_regGetFloat(key, "hoverCeiling", &hover_ceiling);
            RS_regGetFloat(key, "hoverCeilingSoft", &hover_ceiling_soft);
            RS_regGetFloat(key, "hoverPushDownTime", &hover_push_down_time);
            RS_regGetFloat(key, "bobXMagnitude", &bob_x_magnitude);
            RS_regGetFloat(key, "bobYMagnitude", &bob_y_magnitude);
            RS_regGetFloat(key, "bobXSpeed", &bob_x_speed);
            RS_regGetFloat(key, "bobYSpeed", &bob_y_speed);
            RS_regGetFloat(key, "bobKSpring", &bob_k_spring);
            RS_regGetFloat(key, "bobKDamping", &bob_k_damping);
            RS_regGetFloat(key, "slidingDamp", &sliding_damp);
            RS_regGetFloat(key, "slidingDampAccel", &sliding_damp_accel);
            RS_regGetFloat(key, "slidingAccelMaxTime", &sliding_accel_max_time);
            RS_regGetFloat(key, "fatalObjectCollisionAngle", &fatal_object_collision_angle);
            RS_regGetU32(key, "collisionUpperDamage", &collision_upper_damage);
            RS_regGetU32(key, "collisionLowerDamage", &collision_lower_damage);
            RS_regGetU32(key, "collisionObjectUpperDamage", &collision_object_upper_damage);
            RS_regGetU32(key, "collisionObjectLowerDamage", &collision_object_lower_damage);
            RS_regGetFloat(key, "innerChaseDist", &inner_chase_dist);
            RS_regGetFloat(key, "outerChaseDist", &outer_chase_dist);
            RS_regGetFloat(key, "innerChaseAngle", &inner_chase_angle);
            RS_regGetFloat(key, "outerChaseAngle", &outer_chase_angle);
            RS_regGetFloat(key, "chaseDelay", &chase_delay);
            RS_regGetFloat(key, "chaseMinTime", &chase_min_time);
            RS_regGetFloat(key, "r2DeadRatio", &r2_dead_ratio);
            RS_regGetFloat(key, "boostTime", &boost_time);
            RS_regGetFloat(key, "boostRechargeTime", &boost_recharge_time);
            RS_regGetFloat(key, "boostSpeedScale", &boost_speed_scale);
            RS_regGetFloat(key, "boostAgilityScale", &boost_agility_scale);
        }
    }
}

// Takes over the speeds of another craft or character: the first three times its own factor, which then becomes that of the other one, too.
void PLAYERconfigEntry::RS_copySpeeds(const PLAYERconfigEntry *other)
{
    if (!other)
        return;

    min_speed = other->min_speed * speed_scale;
    max_speed = other->max_speed * speed_scale;
    idle_speed = other->idle_speed * speed_scale;
    accel = other->accel;
    max_accel = other->max_accel;
    idle_accel = other->idle_accel;
    brake_rate = other->brake_rate;
    max_brake_rate = other->max_brake_rate;
    speed_scale = other->speed_scale;
}

// Takes over how fast another craft or character turns.
void PLAYERconfigEntry::RS_copyTurnSpeeds(const PLAYERconfigEntry *other)
{
    if (!other)
        return;

    yaw_speed = other->yaw_speed;
    pitch_speed = other->pitch_speed;
    min_pitch = other->min_pitch;
    max_pitch = other->max_pitch;
    roll_speed = other->roll_speed;
    min_roll = other->min_roll;
    max_roll = other->max_roll;
    agility = other->agility;
    roll_agility = other->roll_agility;
}

// Sets the general defaults of all craft: first those that characters have, too. Each craft sets its own values after this.
void PLAYERconfigEntryCraft::RS_setDefaults()
{
    PLAYERconfigEntry::RS_setDefaults();

    has_droid = 0;
    recharges_shields = 0;
    repair_ratio = 10.0f;
    yaw_scale_special = 0.6f;
    pitch_scale_special = 0.65f;
    yaw_scale_with_cable = 1.9f;
    pitch_scale_with_cable = 0.6f;
    hovers = 0;
    keeps_to_ground = 0;
    hover_height = 9.0f;
    hover_upper_height = 18.0f;
    hover_k_spring = 65.0f;
    hover_k_damping = 20.0f;
    hover_speed_blend_scale = 20.0f;
    hover_gravity = -20.0f;
    hover_ceiling = 120.0f;
    hover_ceiling_soft = 20.0f;
    hover_ceiling_extra = 50.0f;
    unk_11c = 3.0f;
    hover_push_down_time = 2.0f;
    avoids_ground = 1;
    ground_range_part = 1.2f;
    bob_x_magnitude = 0.0f;
    bob_y_magnitude = 4.0f;
    bob_x_speed = 0.0f;
    bob_y_speed = 3.0f;
    bob_k_spring = 20.0f;
    bob_k_damping = 1.0f;
    bob_ease_in_time = 2.0f;
    sliding_damp = 0.09f;
    sliding_damp_accel = 0.11f;
    sliding_accel_max_time = 20.0f;
    has_boost = 0;
    boost_time = 1.0f;
    boost_recharge_time = 10.0f;
    boost_speed_scale = 0.5f;
    boost_agility_scale = 0.75f;
    no_yaw_angle = 60.0f;
    unk_dc = 45.0f;
    auto_pitch_speed = 0.75f;
    auto_pitch_threshold = 60.0f;
    auto_pitch_min_threshold = 0.05f;
    auto_roll_speed = 2.0f;
    auto_roll_threshold = 75.0f;
    auto_roll_min_threshold = 0.05f;
    auto_align_delay = 0.0f;
    auto_align_check_all_input = 1;
    auto_align_angle_speed = 100.0f;
    auto_align_min_angle = 15.0f;
    craft_switch_time = 3.0f;
    cockpit_pitch_scale = 0.85f;
    cockpit_turn_scale = 0.85f;
    fatal_collision_angle = 15.0f;
    fatal_object_collision_angle = 5.0f;
    max_ramming_damage = 310.0f;
    collision_upper_damage = 5;
    collision_lower_damage = 1;
    collision_object_upper_damage = 5;
    collision_object_lower_damage = 1;
    inner_chase_dist = 110.0f;
    outer_chase_dist = 210.0f;
    inner_chase_angle = 60.0f;
    outer_chase_angle = 60.0f;
    chase_delay = 0.5f;
    chase_min_time = 2.0f;
    r2_dead_ratio = 0.25f;
}

// Sets the general defaults of everyone who is on foot. Each kind of character sets its own values after this.
void PLAYERconfigEntryActor::RS_setDefaults()
{
    PLAYERconfigEntry::RS_setDefaults();

    walks = 1;
    walks_all_ways = 1;
    can_jump_twice = 0;
    min_walking_speed = 0.0f;
    speed_step_1 = 0.0f;
    speed_step_3 = 0.0f;
    speed_step_4 = 0.0f;
    back_speed_step_2 = 0.0f;
    back_speed_step_1 = 0.0f;
    back_speed_step_3 = 0.0f;
    back_speed_step_4 = 0.0f;
    stand_speed = 0.0f;
    unk_f8 = 0.0f;
    side_walk_speed = 0.0f;
    side_run_speed = 0.0f;
    minus_x_yaw = 85.0f;
    x_yaw = 70.0f;
    up_pitch = 30.0f;
    down_pitch = 30.0f;
    unk_114 = 35.0f;
    unk_118 = 80.0f;
    unk_11c = 40.0f;
    unk_120 = unk_114 * 3.0f;
    unk_124 = 80.0f;
    target_range = 10.0f;
    close_target_range = 0.5f;
    has_grenades = 0;
    loses_weapons = 1;
    takes_pickups = 1;
    heal_time = 400.0f;
}

// Makes the settings of all craft and characters that a player can be, one for each PLAYER::PLAYER_TYPE. Those that are nearly the same as
// others get the settings of these with another name; the registry can then have values of its own for them.
void RS_playerConfigsCreate(PlayerConfigs *configs)
{
    if (configs->entries)
        RS_playerConfigsFree(configs);

    configs->entries = new PLAYERconfigEntry *[PLAYER::PLAYER_TYPE_COUNT];
    for (int i = 0; i < PLAYER::PLAYER_TYPE_COUNT; i++)
        configs->entries[i] = 0;

    configs->entries[PLAYER::PLAYER_TYPE_ATAT_GUN] = new PLAYERconfigEntryATATGun();
    configs->entries[PLAYER::PLAYER_TYPE_ATST] = new PLAYERconfigEntryATST();
    configs->entries[PLAYER::PLAYER_TYPE_ATPT] = new PLAYERconfigEntryATPT();
    configs->entries[PLAYER::PLAYER_TYPE_AWING] = new PLAYERconfigEntryAWing();
    configs->entries[PLAYER::PLAYER_TYPE_BWING] = new PLAYERconfigEntryBWing();
    configs->entries[PLAYER::PLAYER_TYPE_CLOUD_CAR] = new PLAYERconfigEntryCloudCar();
    configs->entries[PLAYER::PLAYER_TYPE_FALCON] = new PLAYERconfigEntryMilleniumFalcon();
    configs->entries[PLAYER::PLAYER_TYPE_FALCON_SMALL] = new PLAYERconfigEntryMilleniumFalcon();
    configs->entries[PLAYER::PLAYER_TYPE_FALCON_SMALL]->RS_setName("falconSmall");
    configs->entries[PLAYER::PLAYER_TYPE_FALCON_GUN] = new PLAYERconfigEntryMilleniumFalconGun();
    configs->entries[PLAYER::PLAYER_TYPE_FALCON_MINI_GUN] = new PLAYERconfigEntryMilleniumFalconMiniGun();
    configs->entries[PLAYER::PLAYER_TYPE_HAN_ENDOR] = new PLAYERconfigEntryHan();
    configs->entries[PLAYER::PLAYER_TYPE_HAN_EMPIRE] = new PLAYERconfigEntryHanEmpire();
    configs->entries[PLAYER::PLAYER_TYPE_JSF] = new PLAYERconfigEntryJSF();
    configs->entries[PLAYER::PLAYER_TYPE_LAND_SPEEDER] = new PLAYERconfigEntryLandSpeeder();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER]->RS_setName("snowspeederLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_ENDOR] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_ENDOR]->RS_setName("endorLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_ENDOR, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_ENDOR]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI]->RS_setName("endorJediLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER]->RS_setName("stormTrooperLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH]->RS_setName("stormTrooperNHLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_FARMBOY] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_FARMBOY]->RS_setName("farmBoyLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_FARMBOY, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_FARMBOY]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT]->RS_setName("farmBoyLukeRegBelt");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_YAVIN] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_YAVIN]->RS_setName("yavinLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_YAVIN, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_YAVIN]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_DANTOOINE] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_DANTOOINE]->RS_setName("dantooineLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_DANTOOINE, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_DANTOOINE]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_DAGOBAH] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_DAGOBAH]->RS_setName("dagobahLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_DAGOBAH, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_DAGOBAH]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_JEDI] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_JEDI]->RS_setName("jediLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_JEDI, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_JEDI]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_RALLTIIR] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_RALLTIIR]->RS_setName("ralltiirLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_RALLTIIR, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_RALLTIIR]));
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_PILOT] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_LUKE_PILOT]->RS_setName("pilotLuke");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_LUKE_PILOT, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_LUKE_PILOT]));
    configs->entries[PLAYER::PLAYER_TYPE_WEDGE] = new PLAYERconfigEntryLuke();
    configs->entries[PLAYER::PLAYER_TYPE_WEDGE]->RS_setName("wedge");
    RS_lukeConfigSetAbilities(PLAYER::PLAYER_TYPE_WEDGE, dynamic_cast<PLAYERconfigEntryActor *>(configs->entries[PLAYER::PLAYER_TYPE_WEDGE]));
    configs->entries[PLAYER::PLAYER_TYPE_LEIA_BESPIN] = new PLAYERconfigEntryLeia();
    configs->entries[PLAYER::PLAYER_TYPE_DARTH_VADER] = new PLAYERconfigEntryDarthVader();
    configs->entries[PLAYER::PLAYER_TYPE_NSF] = new PLAYERconfigEntryNSF();
    configs->entries[PLAYER::PLAYER_TYPE_RUDI] = new PLAYERconfigEntryRudi();
    configs->entries[PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE] = new PLAYERconfigEntryImperialShuttle();
    configs->entries[PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE_GUN] = new PLAYERconfigEntryImperialShuttleGun();
    configs->entries[PLAYER::PLAYER_TYPE_SKY_HOPPER] = new PLAYERconfigEntrySkyHopper();
    configs->entries[PLAYER::PLAYER_TYPE_SLAVE] = new PLAYERconfigEntrySlave();
    configs->entries[PLAYER::PLAYER_TYPE_SLAVE_EP2] = new PLAYERconfigEntrySlave();
    configs->entries[PLAYER::PLAYER_TYPE_SLAVE_EP2]->RS_setName("slaveEp2");
    configs->entries[PLAYER::PLAYER_TYPE_SNOW_SPEEDER] = new PLAYERconfigEntrySnowSpeeder();
    configs->entries[PLAYER::PLAYER_TYPE_SPEEDER_BIKE] = new PLAYERconfigEntrySpeederBike("speederBike");
    configs->entries[PLAYER::PLAYER_TYPE_DANTOOINE_BIKE] = new PLAYERconfigEntrySpeederBike("bikeDatooine");
    configs->entries[PLAYER::PLAYER_TYPE_SWOOP_BIKE] = new PLAYERconfigEntrySpeederBike("swoopBike");
    configs->entries[PLAYER::PLAYER_TYPE_TAUNTAUN] = new PLAYERconfigEntryTaunTaun();
    configs->entries[PLAYER::PLAYER_TYPE_TIE_BOMBER] = new PLAYERconfigEntryTieBomber();
    configs->entries[PLAYER::PLAYER_TYPE_TIE_FIGHTER] = new PLAYERconfigEntryTieFighter();
    configs->entries[PLAYER::PLAYER_TYPE_TIE_HUNTER] = new PLAYERconfigEntryTieHunter();
    configs->entries[PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR] = new PLAYERconfigEntryTieInterceptor();
    configs->entries[PLAYER::PLAYER_TYPE_TIE_VADER] = new PLAYERconfigEntryTieVader();
    configs->entries[PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN] = new PLAYERconfigEntryImperialTripodGun();
    configs->entries[PLAYER::PLAYER_TYPE_XWING] = new PLAYERconfigEntryXWing();
    configs->entries[PLAYER::PLAYER_TYPE_YWING] = new PLAYERconfigEntryYWing();

    configs->count = PLAYER::PLAYER_TYPE_COUNT;
}

PLAYERconfigEntry::~PLAYERconfigEntry()
{
}

PLAYERconfigEntryCraft::PLAYERconfigEntryCraft()
{
    RS_setDefaults();
}

PLAYERconfigEntryCraft::~PLAYERconfigEntryCraft()
{
}

PLAYERconfigEntryActor::PLAYERconfigEntryActor()
{
    RS_setDefaults();
}

PLAYERconfigEntryActor::~PLAYERconfigEntryActor()
{
}

// Deletes the settings of all craft and characters.
void RS_playerConfigsFree(PlayerConfigs *configs)
{
    for (unsigned int i = 0; i < configs->count; i++)
        delete configs->entries[i];
    delete[] configs->entries;
    configs->entries = 0;
    configs->count = 0;
}

#include "audio/events.h"
#include "audio/level_audio.h"
#include "audio/narrator.h"
#include "characters/character.h"
#include "globals.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "menus/frontend.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "portals/portals.h"
#include "scripts/script.h"
#include "shading/layered_fog.h"
#include "sound_library.h"
#include "system/array.h"
#include "system/array_code.h"

template void Array<L3Dobject *>::RS_add(L3Dobject *const &item);

struct MedalCondition {
    unsigned char type;
    unsigned char size;
    unsigned char requirement; // which one: 0: time, 1: kills, 2: accuracy, 3: saves, 4: lives, 5: tgt_comp
    unsigned char medal; // 0 to 2
};

struct SetRadarColorCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char color; // see L3D_RADAR_...; else: the radar does not show them
};

struct ShowCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char is_shown;
};

struct StatCondition {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char kind; // what he should do
};

struct FirstPlayerNumberCondition {
    unsigned char type;
    unsigned char size;
    unsigned char number; // 0: shots of the secondary weapon, 1: lives
    unsigned char comparison; // see COMPARE_...
    int value;
};

enum {
    SPECIAL_ACADEMY_ALARM = 1,
    SPECIAL_VOLUME = 2,
    SPECIAL_ION_HINT = 3, // see RS_hintsShowIonCharge
    SPECIAL_END_CUTSCENE = 4,
    SPECIAL_HANGAR = 5,
    SPECIAL_6 = 6, // does nothing
    SPECIAL_CAPTURE_FLAG = 7
};

struct SpecialCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    unsigned int kind; // SPECIAL_...
    int volume; // in percent
    float seconds;
};

struct AskCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id; // 0: nobody
    int question; // without an object: 1: the time of the day
    int value; // see TIME_...
    float number;
};

// The types of the conditions.
enum {
    CONDITION_WAYPOINT_RESERVED = 0,
    CONDITION_VERSUS_WINGMEN_CRAFT = 1,
    CONDITION_TRAP_READY = 2,
    CONDITION_CONTROL_4 = 3,
    CONDITION_CONTROL_NOT_5 = 4,
    CONDITION_VERSUS_FLAG = 5,
    CONDITION_KILLS = 6,
    CONDITION_DESTROYED_BY = 7,
    CONDITION_PLAYER_NUMBER = 8,
    CONDITION_DOOR = 9,
    CONDITION_ASK_OBJECT = 10,
    CONDITION_FIRST_PLAYER_NUMBER = 11,
    CONDITION_STATISTICS = 12,
    CONDITION_CRAFT_IS = 13,
    CONDITION_CRAFT = 14,
    CONDITION_ANY_CRAFT_IS = 15,
    CONDITION_ANY_CRAFT = 16,
    CONDITION_NARRATOR_SPEAKS = 17,
    CONDITION_CUTSCENE_18 = 18,
    CONDITION_MEDAL = 19,
    CONDITION_HAS_MEDAL = 20,
    CONDITION_TARGETING_COMPUTER = 21,
    CONDITION_RANDOM = 22,
    CONDITION_TARGET_LOCKED = 23,
    CONDITION_LAST_ORDER = 24,
    CONDITION_RADAR_GOAL = 25,
    CONDITION_DESTROYED = 26,
    CONDITION_DISABLED = 27,
    CONDITION_DISTANCE = 28,
    CONDITION_SEES = 29,
    CONDITION_ROAMING = 30,
    CONDITION_WAYPOINT_DISTANCE = 31,
    CONDITION_FLOCK_32 = 32,
    CONDITION_SENDER = 33,
    CONDITION_HEALTH = 34,
    CONDITION_OR = 35, // not a condition: those before it count, or those behind it
    CONDITION_TIMER = 36,
    CONDITION_COUNTERS = 37,
    CONDITION_COUNTER = 38,
    CONDITION_FLAG = 39
};

struct FlagCondition {
    unsigned char type;
    unsigned char size;
    unsigned char flag; // and 0x80
    unsigned char is_set;
};

struct CounterCondition {
    unsigned char type;
    unsigned char size;
    unsigned char counter;
    unsigned char comparison; // see COMPARE_...
    int value;
};

struct TimerCondition {
    unsigned char type;
    unsigned char size;
    unsigned char timer;
    unsigned char is_over;
};

struct DestroyedCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char is_destroyed;
};

struct SenderCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
};

struct RandomCondition {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char percent;
};

// For conditions that only are true or false.
struct SwitchCondition {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char is_on;
};

struct ObjectCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char is_true;
};

struct DestroyedByCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char killer;
};

struct KillsCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id; // counts all objects of its class
    int count;
    unsigned char player; // see COMPARE_PLAYER_1
    unsigned char comparison; // see COMPARE_EQUAL
};

struct VersusFlagCondition {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char kind;
};

struct NotCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id; // or a waypoint
    unsigned char is_not; // 1: it must not be so
};

struct RoamingCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char is_not;
    unsigned char kind; // see AIMOVEfreeRoaming::RS_isDoing
};

// The types of the commands.
enum {
    COMMAND_GET_KILLS = 0,
    COMMAND_BOT_REMOVE_COMMAND = 1,
    COMMAND_SET_STATS_FLAG = 2,
    COMMAND_PROJECTOR_OFF = 3,
    COMMAND_PROJECTOR_ON = 4,
    COMMAND_SET_COVER_LIST = 5,
    COMMAND_FOLLOW_LINE_NEAR_PLAYER = 6,
    COMMAND_SET_GOAL_WAYPOINT = 7,
    COMMAND_ADD_COVER = 8,
    COMMAND_BOT_SET_COVER = 9,
    COMMAND_SET_LIGHT_ANGLES = 10,
    COMMAND_CAMERA_SHOT = 11,
    COMMAND_INSIDE_VIEW = 12,
    COMMAND_PLAYERS_13 = 13,
    COMMAND_BOT_CHANGE_COUNTER = 14,
    COMMAND_SHAKE = 15,
    COMMAND_SET_GRENADES = 16,
    COMMAND_GIVE_GRENADES = 17,
    COMMAND_BOT_FACE_OBJECT = 18,
    COMMAND_SPEED_UP_READY = 19,
    COMMAND_END_SPEED_UP = 20,
    COMMAND_SET_AREAS = 21,
    COMMAND_SET_PLAYER_AREAS = 22,
    COMMAND_LEAVE_FLOCK_PATH = 23,
    COMMAND_DOUBLE_JUMP = 24,
    COMMAND_SHARED_25 = 25,
    COMMAND_ATTACK_WAYPOINTS = 26,
    COMMAND_BOT_FOLLOW_OBJECT = 27,
    COMMAND_GO_TO_PLACE = 28,
    COMMAND_BOT_WAIT = 29,
    COMMAND_BOT_SETTING = 30,
    COMMAND_BOT_SET_NUMBER = 31,
    COMMAND_SET_BOT_MOVE_LIMITS = 32,
    COMMAND_BOT_SET_FLAG = 33,
    COMMAND_BOT_SET_CROUCHING = 34,
    COMMAND_VERSUS_POINTS = 35,
    COMMAND_RACE_GOAL = 36,
    COMMAND_MENU_COUNTER = 37,
    COMMAND_MENU_TIMER = 38,
    COMMAND_MENU_POINTS = 40,
    COMMAND_SHARED_41 = 41,
    COMMAND_PUT_AT_WAYPOINT = 42,
    COMMAND_ASSIGN_TO_TRAP = 43,
    COMMAND_JUMP = 44,
    COMMAND_CHANGE_TARGETS = 45,
    COMMAND_LET_GO = 46,
    COMMAND_TURN_STATION = 47,
    COMMAND_FOLLOW_LINE = 48,
    COMMAND_BOT_RUN_MESSAGE = 49,
    COMMAND_BOT_REMOVE_BY_DISTANCE = 50,
    COMMAND_STOP_ATTACK_WAVE = 51,
    COMMAND_CHANGE_ATTACK_WAVE = 52,
    COMMAND_BOT_STAND_AT_WAYPOINT = 53,
    COMMAND_BOT_GO_TO_WAYPOINT = 54,
    COMMAND_BOT_REMOVE_BY_COUNTER = 55,
    COMMAND_BOT_REMOVE_BY_FLAG = 56,
    COMMAND_BOT_WAIT_FOREVER = 57,
    COMMAND_BOT_FOLLOW_ROUTE = 58,
    COMMAND_BOT_FOLLOW_PATH = 59,
    COMMAND_BOT_GROUP_ORDER = 60,
    COMMAND_SQUAD_TARGET = 61,
    COMMAND_BOT_REMOVE_ALL = 62,
    COMMAND_BOT_WANDER = 63,
    COMMAND_BOT_GUARD = 64,
    COMMAND_BOT_FOLLOW_PLAYER = 65,
    COMMAND_SET_RADAR = 66,
    COMMAND_SET_LIVES = 67,
    COMMAND_SHARE_LIVES = 68,
    COMMAND_DOOR = 69,
    COMMAND_USER_EVENT = 70,
    COMMAND_SPECIAL = 71,
    COMMAND_STATS_TIME = 72,
    COMMAND_STATS_COUNTER = 73,
    COMMAND_SET_HUD_KIND = 74,
    COMMAND_SHOW_TEXT = 75,
    COMMAND_SHOW_COUNTER = 76,
    COMMAND_SHOW_TIMER = 77,
    COMMAND_SHIELD_STATION = 78,
    COMMAND_START_EFFECT = 79,
    COMMAND_BLEND_FOG = 80,
    COMMAND_SPACE_STUFF = 81,
    COMMAND_PLAYER_DAMAGE_EFFECT = 82,
    COMMAND_DAMAGE_EFFECT = 83,
    COMMAND_EXTRA_LIFE = 84,
    COMMAND_EXTRA_LIFE_PLAYER_1 = 85,
    COMMAND_86 = 86, // does nothing
    COMMAND_87 = 87, // does nothing
    COMMAND_PLAYER_88 = 88,
    COMMAND_PLAYER_89 = 89,
    COMMAND_CAMERA_HEIGHT_LATER = 90,
    COMMAND_CAMERA_HEIGHT = 91,
    COMMAND_CAMERA_FOV = 92,
    COMMAND_CAMERA_DISTANCE = 93,
    COMMAND_PLAYER_BUTTON = 94,
    COMMAND_PLAYER_COLLISIONS = 95,
    COMMAND_CRAFT_SELECT = 96,
    COMMAND_WATCH_OBJECT = 97,
    COMMAND_KILL_PLAYER = 98,
    COMMAND_PLACE_PLAYER = 99,
    COMMAND_RESTART_PLAYER = 100,
    COMMAND_CHOOSE_RESTART = 101,
    COMMAND_SET_PLAYER_RESTART = 102,
    COMMAND_SET_RESTART = 103,
    COMMAND_SET_PLAYER_START_104 = 104,
    COMMAND_SET_PLAYER_START = 105,
    COMMAND_SET_START_106 = 106,
    COMMAND_SET_START = 107,
    COMMAND_WAIT_ON_PATH = 108,
    COMMAND_SOUND_EVENT = 109,
    COMMAND_110 = 110, // does nothing
    COMMAND_111 = 111, // does nothing
    COMMAND_112 = 112, // does nothing
    COMMAND_113 = 113, // does nothing
    COMMAND_STOP_SPEECH = 114,
    COMMAND_SET_SPEAKER = 115,
    COMMAND_SPEECH_LATER = 116,
    COMMAND_SPEECH = 117,
    COMMAND_LEVEL_MOVIE = 118,
    COMMAND_MOVIE = 119,
    COMMAND_CUTSCENE_120 = 120,
    COMMAND_CUTSCENE_121 = 121,
    COMMAND_122 = 122, // does nothing
    COMMAND_QUEUE_CUTSCENE = 123,
    COMMAND_CUTSCENE = 124,
    COMMAND_FOUND_UPGRADE = 125,
    COMMAND_FIRE_ROCKET = 126,
    COMMAND_OBJECT_127 = 127,
    COMMAND_PLAYER_OBJECT_128 = 128,
    COMMAND_SHOW_OBJECTS = 129,
    COMMAND_RADAR_IS_LIMITED = 130,
    COMMAND_RADAR_COLOR = 131,
    COMMAND_SET_AI_MODE = 132,
    COMMAND_CROSS_IS_GROUND = 133,
    COMMAND_CROSS_IS_BLOCKED = 134,
    COMMAND_CROSS_SPEECHES = 135,
    COMMAND_CROSS_ALLOW = 136,
    COMMAND_CROSS_ALLOW_AIR = 137,
    COMMAND_CROSS_138 = 138,
    COMMAND_ORDER_TARGET = 139,
    COMMAND_CROSS_140 = 140,
    COMMAND_CHANGE_KILLS = 141,
    COMMAND_SHARED_TARGET = 142,
    COMMAND_RADAR_GOAL = 143,
    COMMAND_RADAR_GOAL_ON = 144,
    COMMAND_MISSION_FLAG = 145,
    COMMAND_OBJECTIVE = 146,
    COMMAND_NEXT_PART = 147,
    COMMAND_END_VERSUS = 148,
    COMMAND_PLAYER_CHOICE = 149,
    COMMAND_SPECIAL_ACTION = 150,
    COMMAND_SET_SIDE = 151,
    COMMAND_DESTROY = 152,
    COMMAND_FLOCK_153 = 153,
    COMMAND_CATAPULT_154 = 154,
    COMMAND_TRAP_155 = 155,
    COMMAND_SET_SWAY_LIMIT = 156,
    COMMAND_CATAPULT_157 = 157,
    COMMAND_CATAPULT_158 = 158,
    COMMAND_ATTACK_WAY = 159,
    COMMAND_CHANGE_PATH = 160,
    COMMAND_FOLLOW_PLAYER = 161,
    COMMAND_CHANGE_WINGMAN = 162,
    COMMAND_PATH_SPEED = 163,
    COMMAND_ROAMING_LOW_SPEED = 164,
    COMMAND_ROAMING_HIGH_SPEED = 165,
    COMMAND_MATCH_ALL_SPEEDS = 166,
    COMMAND_SET_ALL_SPEEDS = 167,
    COMMAND_GO_TO_WAYPOINT_KIND = 168,
    COMMAND_GO_TO_WAYPOINT = 169,
    COMMAND_WAYPOINT_PATH = 170,
    COMMAND_FOLLOW_OWN_LINE = 171,
    COMMAND_ATTACK_TARGET = 172,
    COMMAND_SET_TARGETS = 173,
    COMMAND_STAY_NEXT_TO = 174,
    COMMAND_STAY_NEAR = 175,
    COMMAND_JOIN_FLOCK = 176,
    COMMAND_FLOCK_RISE_SOME_LATER = 177,
    COMMAND_FLOCK_RISE_LATER = 178,
    COMMAND_FLOCK_RISE_SOME = 179,
    COMMAND_FLOCK_RISE = 180,
    COMMAND_FLOCK_HIGH_SPEED = 182,
    COMMAND_FLOCK_LOW_SPEED = 183,
    COMMAND_FLOCK_SPEED = 184,
    COMMAND_FLOCK_PATH_SPEED = 185,
    COMMAND_FLOCK_TO_AREA = 186,
    COMMAND_FLOCK_187 = 187,
    COMMAND_FLOCK_188 = 188,
    COMMAND_ATTACK_FROM_PATH = 189,
    COMMAND_FIRE = 190,
    COMMAND_191 = 191, // does nothing
    COMMAND_GROUP_TARGET = 192,
    COMMAND_ADD_TARGETS = 193,
    COMMAND_CLEAR_TARGETS = 194,
    COMMAND_SPAWN = 195,
    COMMAND_OBJECT_FLAGS = 196,
    COMMAND_EXPLOSION = 197,
    COMMAND_CHANGE_HEALTH = 198,
    COMMAND_REPEAT = 203,
    COMMAND_LOAD_TIMER = 204,
    COMMAND_KEEP_TIMER = 205,
    COMMAND_STOP_TIMER = 206,
    COMMAND_START_TIMER = 207,
    COMMAND_LOAD_COUNTER = 208,
    COMMAND_KEEP_COUNTER = 209,
    COMMAND_ADD_COUNTER = 210,
    COMMAND_COPY_COUNTER = 211,
    COMMAND_SET_COUNTER = 212,
    COMMAND_CHANGE_COUNTER = 213,
    COMMAND_LOAD_FLAG = 214,
    COMMAND_KEEP_FLAG = 215,
    COMMAND_SET_FLAG = 216
};

struct SetFlagCommand {
    unsigned char type;
    unsigned char size;
    unsigned char is_set;
    unsigned char flag;
};

// Keeps the flag for later levels.
struct KeepCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char number;
};

struct LoadFlagCommand {
    unsigned char type;
    unsigned char size;
    unsigned char flag;
    unsigned char is_set; // if no level before has kept it
};

struct SetCounterCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char counter;
    int value;
};

struct ChangeCounterCommand {
    unsigned char type;
    unsigned char size;
    u16 amount;
    unsigned char is_subtracted;
    unsigned char counter;
};

struct CopyCounterCommand {
    unsigned char type;
    unsigned char size;
    unsigned char from;
    unsigned char to;
};

struct AddCounterCommand {
    unsigned char type;
    unsigned char size;
    unsigned char is_subtracted;
    unsigned char from;
    unsigned char to;
};

struct SetTimerCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char timer;
    float seconds;
};

struct SpawnCommand {
    unsigned char type;
    unsigned char size;
    u16 spawner;
    unsigned char entry; // which of its kinds of objects, from 1 on; 0: any
};

// For commands with an object and one more byte.
struct ObjectValueCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char value;
};

// For commands with an object and one or two numbers.
struct ObjectSpeedCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float speed;
    float seconds; // how long it takes to get there; not all commands have it
};

struct ObjectCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
};

struct FlockRiseSomeCommand {
    unsigned char type;
    unsigned char size;
    u16 count; // of its members
    u16 object_id;
};

struct FlockRiseLaterCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float delay;
};

struct FlockRiseSomeLaterCommand {
    unsigned char type;
    unsigned char size;
    u16 count; // of its members
    float delay;
    u16 object_id;
};

struct ObjectWaypointCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 waypoint;
};

struct TurnStationCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float speed;
    float seconds;
    unsigned char part;
};

struct ChangeTargetsCommand {
    unsigned char type;
    unsigned char size;
    u16 target_id;
    unsigned char unk_4[0x8 - 0x4];
    u16 object_id;
    unsigned char unk_a;
};

struct AssignToTrapCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 trap_id;
};

struct PutAtWaypointCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 waypoint;
    u16 target; // another waypoint
};

struct WaypointPathCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 path;
    unsigned char mode;
};

struct ChangeWingmanCommand {
    unsigned char type;
    unsigned char size;
    u16 l3d_handle;
    unsigned char wingman;
};

struct DestroyCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char way;
};

struct ValueCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float value;
};

struct BotMoveLimitsCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    BotMoveLimits limits;
};

struct Shared25Command {
    unsigned char type;
    unsigned char size;
    u16 unk_2;
    unsigned int unk_4;
    unsigned char unk_8;
    unsigned char unk_9;
};

struct BotPlaceCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    signed char place;
    signed char is_once;
};

struct BotWaitCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float seconds;
    signed char place;
    signed char is_once;
};

struct BotGuardCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 other_id;
    signed char place;
    signed char is_once;
};

struct BotStandAtWaypointCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 waypoint;
    u16 look_at; // another waypoint
    signed char place;
    signed char is_once;
};

struct BotFollowObjectCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float side;
    float ahead;
    u16 other_id;
    signed char place;
    signed char is_once;
};

struct BotFaceObjectCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 other_id;
    signed char place;
    unsigned char unk_7;
    signed char is_once;
};

struct BotWaypointCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 waypoint;
    signed char place;
    signed char is_once;
};

struct BotFollowPathCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 path;
    signed char place;
    signed char mode;
    signed char is_once;
};

struct BotSetCoverCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    signed char place;
    signed char list; // a CoverList
    unsigned char flag;
    unsigned char is_set;
    signed char is_once;
};

struct AddCoverCommand {
    unsigned char type;
    unsigned char size;
    u16 waypoint;
    signed char list;
    unsigned char number; // its place there, the first one is 1
};

struct SetCoverListCommand {
    unsigned char type;
    unsigned char size;
    unsigned char list;
    unsigned char max_losses;
    float recovery;
};

struct GoalWaypointCommand {
    unsigned char type;
    unsigned char size;
    u16 waypoint;
};

struct BotGroupOrderCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    int priority;
    signed char place;
    unsigned char action;
    unsigned char group;
    signed char is_once;
};

struct BotRemoveByFlagCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char unk_4[0x7 - 0x4];
    signed char command_id;
    signed char place;
    unsigned char flag;
    unsigned char is_set;
    signed char is_once;
};

struct BotRemoveByCounterCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char unk_4[0x7 - 0x4];
    signed char command_id;
    unsigned char unk_8[0xb - 0x8];
    unsigned char value;
    signed char place;
    unsigned char counter;
    unsigned char comparison; // see COMPARE_...
    signed char is_once;
};

struct BotRemoveCommandCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    signed char number; // its place on the list, from 1 on
    u16 object_id;
};

struct BotRemoveByDistanceCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char unk_4[0x7 - 0x4];
    signed char command_id;
    short distance;
    signed char place;
    unsigned char counter;
    signed char is_once;
};

struct BotRunMessageCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    signed char place;
    unsigned char message;
    signed char is_once;
};

struct BotSetCrouchingCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    signed char place;
    unsigned char crouching;
    signed char is_once;
};

struct BotSetFlagCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    signed char place;
    unsigned char is_cleared;
    unsigned char flag;
    signed char is_once;
};

struct BotSetNumberCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float value;
    signed char place;
    unsigned char number;
    signed char is_once;
};

struct BotChangeCounterCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    short amount;
    signed char place;
    unsigned char is_subtracted;
    unsigned char counter;
    signed char is_once;
};

struct BotSettingCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char setting;
    float value;
};

struct MenuCounterCommand {
    unsigned char type;
    unsigned char size;
    unsigned char counter;
};

struct VersusPointsCommand {
    unsigned char type;
    unsigned char size;
    unsigned char kind; // only for the last one
    unsigned char points; // for whom, or what for
};

struct SpeechCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    int speech;
};

struct SpeechLaterCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    int speech;
    float delay;
};

struct SetSpeakerCommand {
    unsigned char type;
    unsigned char size;
    u16 name;
    unsigned char speaker;
};

struct NameCommand {
    unsigned char type;
    unsigned char size;
    u16 name;
};

struct CrossObjectCommand {
    unsigned char type;
    unsigned char size;
    u16 handle;
};

struct CrossAllowCommand {
    unsigned char type;
    unsigned char size;
    unsigned char is_allowed;
    unsigned char number; // of the order
    unsigned char is_ground;
    unsigned char player; // 4: all players
};

// What is said when an order is given with the command cross.
struct CrossSpeechesCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char is_ground;
    int speeches[9];
};

struct CrossBlockCommand {
    unsigned char type;
    unsigned char size;
    unsigned char is_blocked;
};

struct NextPartCommand {
    unsigned char type;
    unsigned char size;
    unsigned char part;
    unsigned char keeps_craft;
    unsigned char craft; // see RS_scriptGetPlayerType
};

struct PlayerObjectCommand {
    unsigned char type;
    unsigned char size;
    u16 unk_2;
};

struct Object127Command {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 unk_4;
};

struct ChangeKillsCommand {
    unsigned char type;
    unsigned char size;
    signed char change;
    unsigned char is_shared;
    unsigned char player; // from 1 on
};

struct ObjectiveCommand {
    unsigned char type;
    unsigned char size;
    unsigned char objective;
    unsigned char state;
};

struct RadarGoalCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char player; // 4: all players
};

struct Player88Command {
    unsigned char type;
    unsigned char size;
    unsigned char player;
    unsigned char unk_3;
};

struct TwoValuesCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float value;
    float second_value;
};

struct PlayerAreasCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float corner[3];
    float other_corner[3];
};

struct SetGrenadesCommand {
    unsigned char type;
    unsigned char size;
    short count;
    unsigned char player;
};

struct Players13Command {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float unk_4;
    float unk_8;
    float unk_c;
};

struct SetLivesCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char player; // 3: both
    int count;
};

struct SetRadarCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char center;
    float reach;
    float start;
    float end;
};

struct SpaceStuffCommand {
    unsigned char type;
    unsigned char size;
    unsigned char is_on;
    unsigned char player;
};

struct ProjectorCommand {
    unsigned char type;
    unsigned char size;
    u16 projector;
    float seconds;
};

struct ShowNumberCommand {
    unsigned char type;
    unsigned char size;
    u16 text;
    unsigned char is_on;
    unsigned char variable;
};

struct ShowTextCommand {
    unsigned char type;
    unsigned char size;
    u16 text;
    float time;
    unsigned char is_on;
};

struct StatsCounterCommand {
    unsigned char type;
    unsigned char size;
    unsigned char kind;
    unsigned char counter;
};

struct StatsTimeCommand {
    unsigned char type;
    unsigned char size;
    unsigned char kind;
    unsigned char timer;
    float start; // what the timer was set to
};

struct SetStatsFlagCommand {
    unsigned char type;
    unsigned char size;
    unsigned char stats_flag;
    unsigned char flag; // of the level
};

struct UserEventCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned int event;
    int unk_8;
    float value;
};

struct MenuPointsCommand {
    unsigned char type;
    unsigned char size;
    unsigned char counter;
    unsigned char player;
};

struct SetLightAnglesCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    LightAngles angles;
};

struct SetPathSpeedCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float speed;
    float time; // how long it takes to get there
};

struct MatchSpeedCommand {
    unsigned char type;
    unsigned char size;
    u16 target_id;
    float acceleration;
};

// Script condition: whether the first player still has what it takes for a medal in one respect.
int RS_scriptCondMedalRequirement(const MedalCondition *condition)
{
    int level = RS_levelHistoryGet(0, 0);
    int kills;
    int shared_kills;
    RS_statsGetKillPercent(&level_stats, 0, 0, &kills);
    RS_statsGetSharedTargetsLeftPercent(&level_stats, 0, 0, &shared_kills);

    int medal;
    switch (condition->medal) {
    case 0:
        medal = 0;
        break;
    case 1:
        medal = 1;
        break;
    case 2:
        medal = 2;
        break;
    default:
        medal = 0;
        break;
    }
    MedalRequirements requirements;
    RS_medalLoadRequirements(&requirements, level, medal, 0);

    switch (condition->requirement) {
    case 0:
        return RS_statsGetPlayTime(&level_stats, 0) <= requirements.seconds;
    case 1:
        return kills >= requirements.kills;
    case 2:
        return (unsigned int)RS_statsGetHitPercent(&level_stats, 0, 0, 0) >= requirements.accuracy;
    case 3:
        return shared_kills <= requirements.saves;
    case 4:
        return RS_statsGetLivesLost(&level_stats, 0) <= requirements.lives;
    case 5:
        return RS_statsGetTargetingScore(&level_stats, 0, 0, 0) >= requirements.tgt_comp;
    }
    return 0;
}

// Script command: sets in which color the radar shows objects, also those that are made later.
int RS_scriptSetRadarColor(const SetRadarColorCommand *command, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
    for (int i = 0; i < count; i++) {
        L3DaiModePart *part = l3d_objects[i]->RS_getAiModePart();
        if (part) {
            switch (command->color) {
            case L3D_RADAR_RED:
                part->radar_color = L3D_RADAR_RED;
                break;
            case L3D_RADAR_GREEN:
                part->radar_color = L3D_RADAR_GREEN;
                break;
            case L3D_RADAR_BLUE:
                part->radar_color = L3D_RADAR_BLUE;
                break;
            case L3D_RADAR_SPECIAL:
                part->radar_color = L3D_RADAR_SPECIAL;
                break;
            case 4:
            default:
                part->radar_color = 4;
                break;
            }
        }
        RecordObjectIterator iterator;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
            int group;
            switch (command->color) {
            case L3D_RADAR_RED:
                group = 0;
                break;
            case L3D_RADAR_GREEN:
                group = 1;
                break;
            case L3D_RADAR_BLUE:
                group = 2;
                break;
            case L3D_RADAR_SPECIAL:
                group = 3;
                break;
            case 4:
            default:
                group = 4;
                break;
            }
            RS_objectSetRadarColor(handle, group);
        }
    }
    return 0;
}

// Script command: hides objects or shows them, also those that are made later. A cutscene has its own list of them.
int RS_scriptShowObjects(const ShowCommand *command, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_objects[20];
    int count;
    int i;
    if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
        count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
        for (i = 0; i < count; i++)
            RS_csServicesBindObject(&current_game->cutscenes, command->is_shown == 0, l3d_objects[i]);
        return 0;
    }
    count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
    for (i = 0; i < count; i++) {
        RS_l3dSetHidden(l3d_objects[i], command->is_shown == 0);
        RecordObjectIterator iterator;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                if (command->is_shown == 0) {
                    if (!object->RS_isHidden())
                        object->RS_hide(1);
                } else {
                    if (object->RS_isHidden())
                        object->RS_hide(0);
                }
            }
        }
    }
    return 0;
}

// Script condition: whether the first player does something now. What each of these functions looks at is in stats.h.
int RS_scriptStatCondition(const StatCondition *condition)
{
    switch (condition->kind) {
    case 0:
        return RS_statsHasJustShotSecondary(&level_stats, 0);
    case 1:
        return RS_statsHasJustShotCharged(&level_stats, 0);
    case 2:
        return RS_statsHasJustShotFirst(&level_stats, 0);
    case 3:
        return RS_statsHasJustShot(&level_stats, 0);
    case 11:
        return RS_statsHasUsedFullCharge(&level_stats, 0);
    case 4:
        return RS_statsIsRolling(&level_stats, 0);
    case 5:
        return player_manager->entries[0].player->RS_isInCockpitView() && !RS_targetDisplayIsOn(&target_display_switch, 0);
    case 6:
        return RS_statsIsSpeedingUpHalf(&level_stats, 0);
    case 7:
        return RS_statsIsBrakingHalf(&level_stats, 0);
    case 8:
        return RS_statsIsSpeedingUpFully(&level_stats, 0);
    case 9:
        return RS_statsIsBrakingFully(&level_stats, 0);
    case 10:
        return RS_statsIsLookingAround(&level_stats, 0);
    case 14:
        return RS_statsIsWalking(&level_stats, 0);
    case 12:
        return RS_statsIsCrouching(&level_stats, 0);
    case 16:
        return RS_statsIsRollingFromCrouch(&level_stats, 0);
    case 13:
        return RS_statsHasTargetLock(&level_stats, 0);
    case 15:
        return RS_statsWasJustPaused(&level_stats);
    case 17:
        return RS_statsHasHitWithSaber(&level_stats, 0);
    }
    return 0;
}

// Script condition: compares the lives of the first player, or the shots of his secondary weapon.
int RS_scriptCondFirstPlayerNumber(const FirstPlayerNumberCondition *condition)
{
    int number;
    switch (condition->number) {
    case 0:
        number = RS_livesCountSecondaryShots(&player_lives, 0);
        break;
    case 1:
        number = RS_livesGet(&player_lives, 0);
        break;
    default:
        return 0;
    }
    int other = condition->value;
    switch (condition->comparison) {
    case COMPARE_EQUAL:
        return number == other;
    case COMPARE_NOT_EQUAL:
        return number != other;
    case COMPARE_LESS:
        return number < other;
    case COMPARE_NOT_MORE:
        return number <= other;
    case COMPARE_MORE:
        return number > other;
    case COMPARE_NOT_LESS:
        return number >= other;
    }
    return 0;
}

// Script command: things that only certain levels need.
int RS_scriptRunUserEvent(const SpecialCommand *command, L3Dobject *, L3Dobject *)
{
    switch (command->kind) {
    case SPECIAL_ACADEMY_ALARM: {
        Transform place;
        RS_transformReset(&place);
        place.position.u.values[0] = 4600.77f;
        place.position.u.values[1] = 193.7f;
        place.position.u.values[2] = 6757.79f;
        RS_eventTurnOnAtPlace(&place, "academy_alarm");
        break;
    }
    case SPECIAL_VOLUME:
        RS_rainSetStrength(command->volume * 0.01f, command->seconds);
        if (dagobah_rain_voice != -1) {
            // From 0 to 1 again, but it rises fast at first.
            float volume = command->volume * 0.01f;
            volume = (1.0 - exp(volume * -5.0f)) / (1.0 - exp(-5.0));
            if (volume > 1.0f)
                volume = 1.0f;
            sndFXCtrl(dagobah_rain_voice, 7, (u8)(volume * 80.0f));
        }
        break;
    case SPECIAL_ION_HINT:
        RS_hintsShowIonCharge(&hints_switch, 0);
        break;
    case SPECIAL_END_CUTSCENE:
        RS_csServicesSkipCurrent(&current_game->cutscenes, 0);
        break;
    case SPECIAL_HANGAR: {
        LEVEL_Hangar_Imperial *hangar = dynamic_cast<LEVEL_Hangar_Imperial *>(RS_getGame());
        if (hangar)
            RS_imperialHangarChange(hangar);
        break;
    }
    case SPECIAL_6:
        break;
    case SPECIAL_CAPTURE_FLAG:
        RS_eventPlay("player_craft_capture_flag");
        break;
    }
    return 0;
}

// Script condition: whether it is morning, day, evening or night by the clock of the console; or something that only an object knows.
int RS_scriptCondAskObject(const AskCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    if (condition->object_id == 0) {
        if (condition->question == 1) {
            switch (condition->value) {
            case 0:
                return time_of_day == TIME_MORNING;
            case 1:
                return time_of_day == TIME_DAY;
            case 2:
                return time_of_day == TIME_EVENING;
            case 3:
                return time_of_day == TIME_NIGHT;
            }
        }
        return 0;
    }
    int handle;
    R3Object *object;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, owner) != 1 || !(object = RS_handleToObject(handle)))
        return 0;
    return object->RS_answerCondition(condition->question, condition->value, condition->number);
}

// The conditions. All start with the two bytes of a ScriptItem.

// Whether the flag is set, if the number has 0x80 as well.
static inline int RS_isCheckedFlagSet(unsigned char flag)
{
    if (flag & 0x80)
        return level_script_flags.RS_isSet(flag);
    return 0;
}

// What a condition gives, when it can also ask for the opposite.
static inline int RS_orNot(int is_true, int is_wanted)
{
    if (is_wanted == 0)
        is_true ^= 1;
    return is_true;
}

static inline int RS_isFlag(const FlagCondition *condition)
{
    return RS_orNot(RS_isCheckedFlagSet(condition->flag), condition->is_set);
}

static inline int RS_compareCounter(const CounterCondition *condition)
{
    const int &number = level_counters[condition->counter & 127];
    int value = condition->value;
    switch (condition->comparison) {
    case COMPARE_EQUAL:
        return number == value;
    case COMPARE_NOT_EQUAL:
        return number != value;
    case COMPARE_LESS:
        return number < value;
    case COMPARE_NOT_MORE:
        return number <= value;
    case COMPARE_MORE:
        return number > value;
    case COMPARE_NOT_LESS:
        return number >= value;
    }
    return 0;
}

static inline int RS_isTimerOver(const TimerCondition *condition)
{
    unsigned int timer = condition->timer;
    if (timer > 63)
        return 0;
    if (condition->is_over) {
        unsigned long long is_over = finished_script_timers >> timer & 1;
        return is_over;
    }
    return !(finished_script_timers >> timer & 1);
}

static inline int RS_isObjectDestroyed(const DestroyedCondition *condition, L3Dobject *sender)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, sender) == 0)
        return condition->is_destroyed == 0;
    L3Dcommon *common = l3d_obj->RS_getCommon();
    int is_destroyed = common ? (common->flags & L3D_COMMON_IS_DESTROYED) != 0 : 0;
    if (condition->is_destroyed == 0)
        is_destroyed ^= 1;
    return is_destroyed;
}

static inline int RS_isSender(const SenderCondition *condition, L3Dobject *sender)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, condition->object_id, sender);
    if (count <= 0)
        return 0;
    while (--count >= 0) {
        if (l3d_objects[count] == sender)
            return 1;
    }
    return 0;
}

static inline int RS_isLucky(const RandomCondition *condition) { return RS_randIntMax(100) < condition->percent; }

static inline int RS_isTargetingComputerOn(const SwitchCondition *condition)
{
    if (RS_targetDisplayIsOn(&target_display_switch, 0))
        return condition->is_on == 1;
    return condition->is_on == 0;
}

static inline int RS_isRadarGoal(const ObjectCondition *condition)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, 0) != 1)
        return 0;
    if (l3d_obj->object_class != L3D_CLASS_RADAR_GOAL)
        return 0;
    int is_off = RS_radarGoalIsShown((L3DradarGoal *)l3d_obj, -1) ^ 1;
    if (is_off && condition->is_true == 0)
        return 1;
    if (!is_off && condition->is_true != 0)
        return 1;
    return 0;
}

static inline int RS_isCutscene18(const SwitchCondition *condition)
{
    int is_on = current_game->RS_isCutsceneSkipped();
    return is_on == (condition->is_on == 1);
}

static inline int RS_isNarratorSpeaking()
{
    int is_speaking = 0;
    if (RS_speechIsSpeakerPlaying(0) || RS_speechQueueHasSpeaker(0))
        is_speaking = 1;
    return is_speaking;
}

static inline int RS_isDestroyedBy(const DestroyedByCondition *condition, L3Dobject *sender)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, sender) == 0)
        return 0;
    int killer = RS_l3dGetKiller(l3d_obj);
    switch (condition->killer) {
    case 0:
        return killer == 0;
    case 1:
        return killer == 1;
    case 2:
        return killer == 2;
    case 3:
        return killer == 3;
    case 4:
        return killer == 4;
    case 5:
        return killer == 5;
    case 6:
        return killer == 6;
    case 7:
        return killer == 7;
    }
    return 0;
}

static inline int RS_compareKills(const KillsCondition *condition, L3Dobject *sender)
{
    L3Dobject *l3d_obj;
    int kills[2];
    if (RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, sender) == 0)
        return 0;
    unsigned int player;
    for (player = 0; player < player_manager->RS_getCount(); player++)
        kills[player] = RS_destroyedCountsGet(l3d_obj->object_class, player);
    return RS_scriptComparePlayerNumbers(kills, player, condition->count, condition->comparison, condition->player);
}

static inline int RS_isVersusFlagSet(const VersusFlagCondition *condition)
{
    const VersusSettings *settings = RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0));
    switch (condition->kind) {
    case 1:
        if (settings->flags & VERSUS_FLAG_KEEPS_POINTS)
            return 1;
        break;
    case 0:
        if (settings->flags & VERSUS_FLAG_WINGMEN_KILLS)
            return 1;
        break;
    case 2:
        if (settings->flags & VERSUS_FLAG_WINGMEN)
            return 1;
        break;
    case 3:
        if (settings->flags & VERSUS_FLAG_POWER_UPS)
            return 1;
        break;
    }
    return 0;
}

static inline int RS_isFlock32(const ObjectCondition *condition, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    int is_true = fn_7F288DC8(flock);
    if (condition->is_true)
        is_true ^= 1;
    return is_true;
}

static inline int RS_isTrapReady(const NotCondition *condition, L3Dobject *sender)
{
    int handle;
    int is_ready = 0;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, sender) == 1) {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            EndorTrap *trap = dynamic_cast<EndorTrap *>(object);
            if (trap) {
                is_ready = trap->RS_canGoAgain() == 0;
                if (condition->is_not == 1)
                    is_ready ^= 1;
            }
        }
    }
    return is_ready;
}

static inline int RS_isWaypointReserved(const NotCondition *condition)
{
    int is_reserved = !(RS_waypointGetFlags(condition->object_id) & WAYPOINT_FREE);
    if (condition->is_not == 1)
        is_reserved ^= 1;
    return is_reserved;
}

static inline int RS_isObjectRoaming(int handle, const RoamingCondition *condition)
{
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(object);
        if (move && move->free_roaming)
            return move->free_roaming->RS_isDoing(condition->kind);
    }
    return 0;
}

static inline int RS_isRoaming(const RoamingCondition *condition, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, sender) != 1)
        return 0;
    int is_roaming = RS_isObjectRoaming(handle, condition);
    if (condition->is_not)
        is_roaming ^= 1;
    return is_roaming;
}

static inline int RS_isObjectControlNot5(int handle)
{
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(object);
        if (move && move->control != 5)
            return 1;
    }
    return 0;
}

static inline int RS_isControlNot5(const NotCondition *condition, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, sender) != 1)
        return 0;
    int is_true = RS_isObjectControlNot5(handle);
    if (condition->is_not == 1)
        is_true ^= 1;
    return is_true;
}

static inline int RS_isObjectControl4(int handle)
{
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(object);
        if (move)
            return move->control == 4;
    }
    return 0;
}

static inline int RS_isControl4(const NotCondition *condition, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, sender) != 1)
        return 0;
    int is_true = RS_isObjectControl4(handle);
    if (condition->is_not == 1)
        is_true ^= 1;
    return is_true;
}

static inline int RS_isVersusFlag80()
{
    if (RS_saveGetVersusRules(&current_saved_game, RS_levelHistoryGet(0, 0))->flags & VERSUS_FLAG_KEEPS_POINTS)
        return 1;
    return 0;
}

// The commands. All start with the two bytes of a ScriptItem, too.

static inline void RS_setLevelFlag(int flag, int is_set)
{
    if (is_set)
        level_script_flags.words[flag >> 5 & 3] |= 1 << (flag & 31);
    else
        level_script_flags.words[flag >> 5 & 3] &= ~(1 << (flag & 31));
}

static inline int RS_runSetFlag(const SetFlagCommand *command)
{
    RS_setLevelFlag(command->flag & 127, command->is_set);
    return 0;
}

static inline int RS_runKeepFlag(const KeepCommand *command)
{
    int flag = command->number & 127;
    if (flag > 0)
        RS_persistFlagSet(flag, RS_isFlagSet(flag));
    return 0;
}

static inline int RS_runLoadFlag(const LoadFlagCommand *command)
{
    int is_set;
    int flag = command->flag & 127;
    if (flag > 0) {
        if (!RS_persistFlagGet(flag, &is_set))
            is_set = command->is_set ? 1 : 0;
        RS_setLevelFlag(flag, is_set);
    }
    return 0;
}

static inline int RS_runSetCounter(const SetCounterCommand *command)
{
    level_counters[command->counter & 127] = command->value;
    return 0;
}

static inline int RS_runChangeCounter(const ChangeCounterCommand *command)
{
    if (command->is_subtracted == 0)
        level_counters[command->counter & 127] += command->amount;
    else
        level_counters[command->counter & 127] -= command->amount;
    return 0;
}

static inline int RS_runCopyCounter(const CopyCounterCommand *command)
{
    level_counters[command->to & 127] = level_counters[command->from & 127];
    return 0;
}

static inline int RS_runAddCounter(const AddCounterCommand *command)
{
    if (command->is_subtracted == 0)
        level_counters[command->to & 127] += level_counters[command->from & 127];
    else
        level_counters[command->to & 127] -= level_counters[command->from & 127];
    return 0;
}

static inline int RS_runKeepCounter(const KeepCommand *command)
{
    int counter = command->number & 127;
    if (counter)
        RS_persistCounterSet(counter, level_counters[counter]);
    return 0;
}

static inline int RS_runLoadCounter(const SetCounterCommand *command)
{
    int value;
    int counter = command->counter & 127;
    if (counter) {
        if (!RS_persistCounterGet(counter, &value))
            value = command->value;
        level_counters[command->counter & 127] = value;
    }
    return 0;
}

static inline int RS_runStartTimer(const SetTimerCommand *command)
{
    if (command->timer <= 63) {
        script_timers[command->timer] = command->seconds;
        running_script_timers |= 1ULL << command->timer;
        finished_script_timers &= ~(1ULL << command->timer);
    }
    return 0;
}

static inline int RS_runStopTimer(const KeepCommand *command)
{
    if (command->number <= 63) {
        running_script_timers &= ~(1ULL << command->number);
        finished_script_timers &= ~(1ULL << command->number);
    }
    return 0;
}

static inline int RS_runKeepTimer(const KeepCommand *command)
{
    int timer = command->number & 127;
    if (timer)
        RS_persistTimerSet(timer, script_timers[timer]);
    return 0;
}

static inline int RS_runLoadTimer(const SetTimerCommand *command)
{
    float seconds;
    int timer = command->timer & 127;
    if (timer) {
        if (!RS_persistTimerGet(timer, &seconds))
            seconds = command->seconds;
        script_timers[command->timer & 127] = seconds;
        running_script_timers |= 1ULL << command->timer;
        finished_script_timers &= ~(1ULL << command->timer);
    }
    return 0;
}

static inline int RS_runSpawn(const SpawnCommand *command)
{
    L3Dspawner *spawner = static_cast<L3Dspawner *>(RS_l3dFromHandle(command->spawner));
    if (!spawner)
        return 0;
    RS_spawnerSpawn(spawner, command->entry - 1);
    return 0;
}

static inline int RS_runStopAttackWave(const SpawnCommand *command)
{
    L3Dspawner *spawner = static_cast<L3Dspawner *>(RS_l3dFromHandle(command->spawner));
    if (spawner) {
        AttackWave *wave = RS_attackWaveFind(spawner);
        if (wave)
            wave->is_off = 1;
    }
    return 0;
}

static inline int RS_runFlock188(const ObjectValueCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockSetFormation(flock, command->value);
    return 0;
}

static inline int RS_runFlock187(const ObjectValueCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockOpenOrCloseWings(flock, command->value);
    return 0;
}

static inline int RS_runFlockPathSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockSetPathSpeed(flock, command->speed, command->seconds);
    return 0;
}

static inline int RS_runFlockSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockSetSpeed(flock, command->speed);
    RS_flockSetPathSpeed(flock, command->speed, 2.0f);
    return 0;
}

static inline int RS_runFlockLowSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockSetLowSpeed(flock, command->speed);
    return 0;
}

static inline int RS_runFlockHighSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockSetHighSpeed(flock, command->speed);
    return 0;
}

static inline int RS_runFlockRise(const ObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    flock->free_roaming->RS_startRise(0.0f);
    return 0;
}

static inline int RS_runFlockRiseSome(const FlockRiseSomeCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    static_cast<AIMOVEfreeRoamingFlock *>(flock->free_roaming)->RS_startRiseSome(command->count, 0.0f);
    return 0;
}

static inline int RS_runFlockRiseLater(const FlockRiseLaterCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    flock->free_roaming->RS_startRise(command->delay);
    return 0;
}

static inline int RS_runFlockRiseSomeLater(const FlockRiseSomeLaterCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    static_cast<AIMOVEfreeRoamingFlock *>(flock->free_roaming)->RS_startRiseSome(command->count, command->delay);
    return 0;
}

// Lets free_roaming control the object from now on.
static inline void RS_startRoaming(AIMOVE *move, int is_roaming)
{
    if (!move->free_roaming)
        RS_aiMoveWake(move, is_roaming);
    else
        move->control = 1;
}

static inline int RS_runRoaming23(const ObjectWaypointCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            RS_startRoaming(move, 1);
            if (move->free_roaming)
                move->free_roaming->RS_startEnterHyperspace(command->waypoint);
        }
    }
    return 0;
}

static inline int RS_runRoamingHighSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move && move->free_roaming)
        RS_roamSetLowSpeed(move->free_roaming, command->speed, command->seconds);
    return 0;
}

static inline int RS_runRoamingLowSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move && move->free_roaming)
        RS_roamSetHighSpeed(move->free_roaming, command->speed, command->seconds);
    return 0;
}

static inline int RS_runPathSpeed(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move && move->path)
        RS_pathSetSpeedTarget(move->path, command->speed, command->seconds, 0);
    return 0;
}

static inline int RS_runTurnStation(const TurnStationCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    BakaraSpaceStationAI *station = dynamic_cast<BakaraSpaceStationAI *>(RS_handleResolve(handle));
    if (!station)
        return 0;
    RS_spaceStationTurnPart(station, command->part, command->speed, command->seconds);
    return 0;
}

static inline int RS_runLetGo(const ObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move)
        RS_aiMoveLeaveCarrier(move);
    return 0;
}

static inline int RS_runChangeTargets(const ChangeTargetsCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AI *ai = dynamic_cast<AI *>(RS_handleResolve(handle));
    if (!ai || RS_scriptResolveId(&handle, 1, command->target_id, sender) != 1)
        return 0;
    ai->RS_pickUpObject(handle, command->unk_a);
    return 0;
}

static inline int RS_runCatapult158(const ObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        OBJendorCatapult *catapult = dynamic_cast<OBJendorCatapult *>(object);
        if (catapult) {
            catapult->throws = true;
            catapult->is_off = false;
        }
    }
    return 0;
}

static inline int RS_runCatapult157(const ObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        OBJendorCatapult *catapult = dynamic_cast<OBJendorCatapult *>(object);
        if (catapult) {
            catapult->is_off = true;
            catapult->throws = false;
        }
    }
    return 0;
}

static inline int RS_runSwayLimit(const ObjectSpeedCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(object);
        if (move && move->free_roaming)
            move->free_roaming->sway_limit = command->speed;
    }
    return 0;
}

static inline int RS_runAssignToTrap(const AssignToTrapCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->trap_id, sender) != 1)
        return 0;
    R3Object *trap_object = RS_handleToObject(handle);
    if (!trap_object)
        return 0;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (!object)
        return 0;
    EndorTrap *trap = dynamic_cast<EndorTrap *>(trap_object);
    if (trap)
        RS_aiAssignToTrap(trap, object);
    return 0;
}

static inline int RS_runTrap155(const ObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        EndorTrap *trap = dynamic_cast<EndorTrap *>(object);
        if (trap)
            RS_trapSwitchOn(trap);
    }
    return 0;
}

static inline int RS_runCatapult154(const ObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        OBJendorCatapult *catapult = dynamic_cast<OBJendorCatapult *>(object);
        if (catapult)
            catapult->reload_time = 0.0f;
    }
    return 0;
}

static inline int RS_runAttackWay(const ObjectValueCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            RS_startRoaming(move, 0);
            if (move->free_roaming)
                move->free_roaming->RS_setAttackWay(command->value);
        }
    }
    return 0;
}

static inline int RS_runGoToWaypoint(const ObjectWaypointCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        RS_startRoaming(move, 1);
        if (move->free_roaming)
            move->free_roaming->RS_startGoToWaypoint(command->waypoint);
    }
    return 0;
}

static inline int RS_runPutAtWaypoint(const PutAtWaypointCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (!move)
        return 0;
    move->RS_putAtWaypoint(command->waypoint, command->target);
    return 0;
}

static inline int RS_runWaypointPath(const WaypointPathCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        RS_startRoaming(move, 1);
        if (move->free_roaming)
            move->free_roaming->RS_startWaypointPath(command->path, command->mode);
    }
    return 0;
}

static inline int RS_runChangeWingman(const ChangeWingmanCommand *command)
{
    RS_wingmanReplaceByNumber(&ai_shared, command->l3d_handle, command->wingman);
    return 0;
}

static inline int RS_runFlock153(const ObjectValueCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    RS_flockSetWaitFlag(flock, command->value);
    return 0;
}

static inline int RS_runDestroy(const DestroyCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (!object)
        return 0;
    Message message;
    RS_messageInit(&message);
    message.shot_handle = -1;
    message.sender_handle = -1;
    message.side = 0;
    if (command->way == 1)
        message.type = 9;
    else if (command->way == 2)
        message.type = MESSAGE_FROM_SCRIPT;
    else
        message.type = MESSAGE_SELF_DESTRUCT;
    message.hit = 0;
    message.direction = 0;
    RS_objectSendMessage(&message, object);
    return 0;
}

static inline int RS_runPlayerChoice(const KeepCommand *command)
{
    ai_shared.player_choice = command->number;
    return 0;
}

static inline int RS_runShared41(const ValueCommand *command)
{
    ai_shared.chaser_gap = command->value;
    return 0;
}

static inline int RS_runSetBotMoveLimits(const BotMoveLimitsCommand *command)
{
    BotMoveLimits limits;
    limits.distance = command->limits.distance;
    limits.max_count = command->limits.max_count;
    limits.time = command->limits.time;
    ai_shared.RS_setMoveLimits(limits);
    return 0;
}

static inline int RS_runShared25(const Shared25Command *command)
{
    RS_aiSetEnemyBehindChance(&ai_shared, command->unk_8, command->unk_9, command->unk_4, command->unk_2);
    return 0;
}

static inline int RS_runClearTargets(const ObjectCommand *command, L3Dobject *sender)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, sender);
    for (int i = 0; i < count; i++) {
        RecordObjectIterator iterator;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                AI *ai = dynamic_cast<AI *>(object);
                if (ai)
                    ai->RS_setTargetObject(0, -1);
            }
        }
    }
    return 0;
}

static inline int RS_runBotWaitForever(const BotPlaceCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddWaitCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, 0.0f);
        return 0;
    }
    return 0;
}

static inline int RS_runBotWait(const BotWaitCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddWaitCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->seconds);
        return 0;
    }
    return 0;
}

static inline int RS_runBotGuard(const BotGuardCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddGuardCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->other_id);
        return 0;
    }
    return 0;
}

static inline int RS_runBotStandAtWaypoint(const BotStandAtWaypointCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddStandAtWaypointCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->waypoint, command->look_at);
        return 0;
    }
    return 0;
}

static inline int RS_runBotFollowObject(const BotFollowObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddFollowObjectCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->other_id, command->side,
                                     command->ahead);
        return 0;
    }
    return 0;
}

static inline int RS_runBotFaceObject(const BotFaceObjectCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddFaceObjectCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->other_id, command->unk_7);
        return 0;
    }
    return 0;
}

static inline int RS_runBotWander(const BotPlaceCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddWanderCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once);
        return 0;
    }
    return 0;
}

static inline int RS_runBotFollowRoute(const BotWaypointCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddFollowRouteCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->waypoint);
        return 0;
    }
    return 0;
}

static inline int RS_runBotGoToWaypoint(const BotWaypointCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddGoToWaypointCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->waypoint);
        return 0;
    }
    return 0;
}

static inline int RS_runBotFollowPath(const BotFollowPathCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddFollowPathCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->path, command->mode);
        return 0;
    }
    return 0;
}

// The leader of the squad of an object, or 0 if that is no bot.
static inline AIbot *RS_findLeader(u16 id, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, id, sender) != 1)
        return 0;
    AIMOVE *move;
    if (!RS_handleResolve(handle) || !(move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle))) || !move->bot)
        return 0;
    return RS_botGetSquadLeader(move->bot);
}

static inline int RS_runBotSetCover(const BotSetCoverCommand *command, L3Dobject *sender)
{
    AIbot *bot = RS_findLeader(command->object_id, sender);
    if (bot)
        RS_botAddSetCoverCommand(bot, command->place, command->is_once, command->list, command->flag, command->is_set);
    return 0;
}

static inline int RS_runAddCover(const AddCoverCommand *command)
{
    RS_coverSetWaypoint(command->waypoint, command->list, command->number);
    return 0;
}

static inline int RS_runSetCoverList(const SetCoverListCommand *command)
{
    RS_coverSetLimits(command->list, command->max_losses, command->recovery);
    return 0;
}

static inline int RS_runSetGoalWaypoint(const GoalWaypointCommand *command)
{
    ai_shared.goal_waypoint = command->waypoint;
    return 0;
}

static inline int RS_runBotRemoveAll(const BotPlaceCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddRemoveTargetsCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once);
        return 0;
    }
    return 0;
}

static inline int RS_runBotGroupOrder(const BotGroupOrderCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddTargetGroupCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->action, command->group,
                                    command->priority);
        return 0;
    }
    return 0;
}

static inline int RS_runBotRemoveByFlag(const BotRemoveByFlagCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddRemoveByFlagCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->command_id, command->flag,
                                     command->is_set);
        return 0;
    }
    return 0;
}

static inline int RS_runBotRemoveByCounter(const BotRemoveByCounterCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddRemoveByCounterCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->command_id, command->counter,
                                        command->comparison, command->value);
        return 0;
    }
    return 0;
}

static inline int RS_runBotRemoveCommand(const BotRemoveCommandCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botRemoveCommandByNumber(RS_botGetSquadLeader(move->bot), command->number);
        return 0;
    }
    return 0;
}

static inline int RS_runBotRemoveByDistance(const BotRemoveByDistanceCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddWatchPlayerCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->command_id, command->counter,
                                    command->distance);
        return 0;
    }
    return 0;
}

static inline int RS_runBotRunMessage(const BotRunMessageCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddSendMessageCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->message);
        return 0;
    }
    return 0;
}

static inline int RS_runBotSetCrouching(const BotSetCrouchingCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddSetCrouchingCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->crouching);
        return 0;
    }
    return 0;
}

static inline int RS_runBotSetFlag(const BotSetFlagCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddSetFlagCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->is_cleared, command->flag);
        return 0;
    }
    return 0;
}

static inline int RS_runBotSetNumber(const BotSetNumberCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddSetNumberCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->number, command->value);
        return 0;
    }
    return 0;
}

static inline int RS_runBotChangeCounter(const BotChangeCounterCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (!move || !move->bot)
            return 0;
        RS_botAddChangeCounterCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->is_subtracted, command->amount,
                                      command->counter);
        return 0;
    }
    return 0;
}

static inline int RS_runBotSetting(const BotSettingCommand *command)
{
    switch (command->setting) {
    case 0:
        ai_shared.max_dead_count = (int)command->value;
        break;
    case 1:
        RS_botsSetStandOutOfView(&ai_shared, 1);
        break;
    case 2:
        RS_botsSetStandOutOfView(&ai_shared, 0);
        break;
    case 3:
        RS_botsAllowMoveNearPlayer(&ai_shared, 1);
        break;
    case 4:
        RS_botsAllowMoveNearPlayer(&ai_shared, 0);
        break;
    }
    return 0;
}

static inline int RS_runObjectFlags(const ObjectValueCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        switch (command->value) {
        case 0:
            object->object_flags |= OBJECT_NO_LOCK_ON;
            break;
        case 1:
            object->object_flags &= ~OBJECT_NO_LOCK_ON;
            break;
        case 2:
            object->object_flags |= OBJECT_UNK_20000;
            break;
        }
    }
    return 0;
}

static inline int RS_runMenuTimer(const KeepCommand *command)
{
    RS_frontendStartTimeLimit(command->number);
    return 0;
}

static inline int RS_runMenuCounter(const MenuCounterCommand *command)
{
    RS_frontendStartTargetScore(command->counter);
    return 0;
}

static inline int RS_runRaceGoal(const ObjectCommand *command)
{
    L3Dobject *goal = RS_l3dFromHandle(command->object_id);
    if (goal)
        RS_hintsShowRaceGoal(&hints_switch, goal);
    return 0;
}

static inline int RS_runVersusPoints(const VersusPointsCommand *command, L3Dobject *area, L3Dobject *sender)
{
    OBJplayerVsModeSettings *settings = RS_versusModeGet();
    int kind;
    switch (command->kind) {
    case 1:
        kind = 1;
        break;
    case 2:
        kind = 2;
        break;
    case 0:
        kind = 0;
        break;
    default:
        kind = 0;
        break;
    }
    if (settings) {
        switch (command->points) {
        case 4:
            RS_versusModeGivePointsForKill(settings, area, sender, kind);
            break;
        case 0:
            RS_versusModeGivePoints(settings, 0, kind);
            break;
        case 1:
            RS_versusModeGivePoints(settings, 1, kind);
            break;
        case 2:
            RS_versusModeGivePoints(settings, 2, kind);
            break;
        case 3:
            RS_versusModeGivePoints(settings, 3, kind);
            break;
        }
    }
    return 0;
}

static inline int RS_runFire(const ObjectValueCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AI *ai = dynamic_cast<AI *>(object);
        if (!ai)
            return 0;
        ai->RS_fireLaserOrMissile(command->value == 0);
        return 0;
    }
    return 0;
}

static inline int RS_runSpeech(const SpeechCommand *command)
{
    if (!command->speech)
        return 0;
    RS_startSpeech(RS_getScriptText(command, command->speech), 0.0f);
    return 0;
}

static inline int RS_runSpeechLater(const SpeechLaterCommand *command)
{
    if (!command->speech)
        return 0;
    RS_startSpeech(RS_getScriptText(command, command->speech), command->delay);
    return 0;
}

static inline int RS_runSetSpeaker(const SetSpeakerCommand *command)
{
    if (command->name) {
        const char *name = RS_getScriptText(command, command->name);
        int version; // which recording is used
        switch (command->speaker) {
        case 1:
            version = 0;
            break;
        case 2:
            version = 2;
            break;
        case 3:
            version = 1;
            break;
        default:
            version = 255;
            break;
        }
        RS_speechSetVersion(name, version);
    }
    return 0;
}

static inline int RS_runStopSpeech()
{
    RS_speechQueueRemoveSpeaker(0);
    RS_speechStopSpeaker(0);
    return 0;
}

static inline int RS_runSoundEvent(const NameCommand *command)
{
    RS_eventPlay(RS_getScriptText(command, command->name));
    return 0;
}

static inline int RS_runCross138(const CrossObjectCommand *command)
{
    RS_commandCrossesAddGroundGroup(&command_cross_switch, command->handle, -1);
    return 0;
}

static inline int RS_runCross140()
{
    RS_commandCrossesReset(&command_cross_switch, -1);
    return 0;
}

static inline int RS_runCrossAllowAir(const CrossAllowCommand *command)
{
    RS_commandCrossesAllowOrder(&command_cross_switch, command->number, command->is_allowed ? 1 : 0, -1, 0);
    return 0;
}

static inline int RS_runCrossAllow(const CrossAllowCommand *command)
{
    int player = command->player != 4 ? command->player : -1;
    RS_commandCrossesAllowOrder(&command_cross_switch, command->number, command->is_allowed ? 1 : 0, player, command->is_ground == 1);
    return 0;
}

static inline int RS_runCrossSpeeches(const CrossSpeechesCommand *command)
{
    const char *speeches[9];
    speeches[0] = RS_getScriptText(command, command->speeches[0]);
    speeches[1] = RS_getScriptText(command, command->speeches[1]);
    speeches[2] = RS_getScriptText(command, command->speeches[2]);
    speeches[3] = RS_getScriptText(command, command->speeches[3]);
    speeches[4] = RS_getScriptText(command, command->speeches[4]);
    speeches[5] = RS_getScriptText(command, command->speeches[5]);
    speeches[6] = RS_getScriptText(command, command->speeches[6]);
    speeches[7] = RS_getScriptText(command, command->speeches[7]);
    speeches[8] = RS_getScriptText(command, command->speeches[8]);
    if (command->is_ground == 0)
        RS_commandCrossesSetSpeeches(&command_cross_switch, 0, speeches, -1);
    else
        RS_commandCrossesSetSpeeches(&command_cross_switch, 1, speeches, -1);
    return 0;
}

static inline int RS_runCrossIsGround(const KeepCommand *command)
{
    RS_commandCrossesOpenOrders(&command_cross_switch, command->number ? 1 : 0, -1);
    return 0;
}

static inline int RS_runCrossIsBlocked(const CrossBlockCommand *command)
{
    RS_commandCrossesSetBlocked(&command_cross_switch, command->is_blocked == 1, -1);
    return 0;
}

static inline int RS_runRadarIsLimited(const KeepCommand *command)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++)
        RS_radarsSetNoisy(&radars_switch, i, command->number == 1 ? 0 : 1);
    return 0;
}

static inline int RS_runNextPart(const NextPartCommand *command)
{
    if (!RS_gamehubWasEndRequested()) {
        if (command->keeps_craft == 0)
            RS_levelSetPlayerType(current_level, 0, RS_scriptGetPlayerType(command->craft));
        RS_levelGoToPart(current_level, command->part, 1);
    }
    return 0;
}

static inline int RS_runPlayerObject128(const PlayerObjectCommand *command)
{
    if (RS_playerStateGet(&player_manager->entries[0].player->player_state))
        return 0;
    RS_scriptFireLaserAt(player_manager->entries[0].object, command->unk_2);
    return 0;
}

static inline int RS_runObject127(const Object127Command *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender)) {
        R3Object *object = RS_handleToObject(handle);
        if (object)
            RS_scriptFireLaserAt(object, command->unk_4);
    }
    return 0;
}

static inline int RS_runSharedTarget(const ObjectCommand *command, L3Dobject *sender)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, sender);
    if (count <= 0)
        return 0;
    while (--count >= 0)
        RS_statsMarkSharedTarget(&level_stats, l3d_objects[count]);
    return 0;
}

static inline int RS_runChangeKills(const ChangeKillsCommand *command)
{
    RS_statsChangeKills(&level_stats, command->player - 1, command->change, command->is_shared == 1);
    return 0;
}

static inline int RS_runObjective(const ObjectiveCommand *command)
{
    int state;
    switch (command->state) {
    case 1:
        state = OBJECTIVE_OPEN;
        break;
    case 2:
        state = OBJECTIVE_DONE;
        break;
    case 0:
        state = OBJECTIVE_HIDDEN;
        break;
    default:
        state = OBJECTIVE_HIDDEN;
        break;
    }
    RS_pauseSetObjectiveState(command->objective, state);
    return 0;
}

static inline int RS_runMissionFlag(const KeepCommand *command)
{
    switch (command->number) {
    case 0:
        current_saved_game.RS_setFoundFlag(1);
        break;
    case 1:
        current_saved_game.RS_setFoundFlag(2);
        break;
    case 2:
        current_saved_game.RS_setFoundFlag(0x40);
        break;
    }
    return 0;
}

static inline int RS_runRadarGoalOn(const ObjectValueCommand *command)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, 0);
    if (count <= 0)
        return 0;
    while (--count >= 0) {
        if (l3d_objects[count]->object_class == L3D_CLASS_RADAR_GOAL)
            ((L3DradarGoal *)l3d_objects[count])->is_off = command->value == 0;
    }
    return 0;
}

static inline int RS_runRadarGoal(const RadarGoalCommand *command)
{
    L3Dobject *goal;
    if (RS_scriptResolveIdList(&goal, 1, command->object_id, 0) <= 0)
        goal = 0;
    int player = command->player;
    if (player == 4) {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_radarsSetOnlyGoal(&radars_switch, i, (L3DradarGoal *)goal);
    } else
        RS_radarsSetOnlyGoal(&radars_switch, player, (L3DradarGoal *)goal);
    return 0;
}

static inline int RS_runRestartPlayer(const SwitchCondition *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_scriptRestartPlayer(player, command->is_on == 1);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_scriptRestartPlayer(i, command->is_on == 1);
    }
    return 0;
}

static inline int RS_runPlayer88(const Player88Command *command)
{
    int player = command->player;
    int unk_3 = command->unk_3;
    if (player_manager->RS_getInfo(player))
        player_manager->RS_setUnusedValue(player, unk_3);
    return 0;
}

static inline void RS_giveExtraLife(int player)
{
    RS_livesAdd(&player_lives, player);
    RS_healthDisplayShowLives(&health_display_switch, player, RS_livesGet(&player_lives, player));
}

static inline int RS_runExtraLifePlayer1()
{
    RS_giveExtraLife(0);
    return 0;
}

static inline int RS_runExtraLife(const KeepCommand *command)
{
    RS_giveExtraLife(command->number);
    return 0;
}

static inline int RS_runCameraHeight(const ValueCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_scriptSetCameraHeight(player, command->value);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_scriptSetCameraHeight(i, command->value);
    }
    return 0;
}

static inline int RS_runCameraHeightLater(const TwoValuesCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_scriptMoveCameraHeight(player, command->value, command->second_value);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_scriptMoveCameraHeight(i, command->value, command->second_value);
    }
    return 0;
}

static inline int RS_runSetPlayerAreas(const PlayerAreasCommand *command)
{
    PLAYERmanager *players = player_manager;
    if (!players)
        return 0;
    Vec3 corner;
    Vec3 other_corner;
    corner.RS_set(command->corner[0], command->corner[1], command->corner[2]);
    other_corner.RS_set(command->other_corner[0], command->other_corner[1], command->other_corner[2]);
    RS_playerManagerSetAreaCorners(players, corner, other_corner, zero_vector, zero_vector);
    return 0;
}

static inline int RS_runSpeedUpReady(const KeepCommand *command)
{
    PLAYERcraft *craft = player_manager->RS_getInfo(command->number)->player_craft;
    if (craft)
        craft->RS_endSpeedup();
    return 0;
}

static inline int RS_runSetGrenades(const SetGrenadesCommand *command)
{
    int player = command->player;
    int count = command->count;
    player_grenade_counts[player] = count;
    PLAYERactor *actor = player_manager->RS_getInfo(player)->player_actor;
    if (actor)
        actor->RS_setGrenadeCount(count);
    return 0;
}

static inline int RS_runPlayers13(const Players13Command *command)
{
    player_manager->RS_playerManagerFadePicture(-1, command->unk_4, command->unk_8, command->unk_c);
    return 0;
}

static inline int RS_runCameraShot(const KeepCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_scriptSetCameraShot(player, command->number ? 1 : 0);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_scriptSetCameraShot(i, command->number ? 1 : 0);
    }
    return 0;
}

static inline int RS_runShareLives(const KeepCommand *command)
{
    player_lives.is_shared = command->number == 1;
    return 0;
}

static inline int RS_runSetLives(const SetLivesCommand *command)
{
    RS_livesSet(&player_lives, command->player, command->count);
    return 0;
}

static inline int RS_runSetRadar(const SetRadarCommand *command)
{
    switch (command->center) {
    case 0:
        RS_radarsSetCenterKind(&radars_switch, 0, 0.0f);
        break;
    case 1:
        RS_radarsSetCenterKind(&radars_switch, 1, 0.0f);
        break;
    default:
        RS_radarsSetCenterKind(&radars_switch, 2, 0.0f);
        break;
    }
    RS_radarsSetRange(&radars_switch, command->reach);
    RS_radarsSetGoalFade(&radars_switch, command->start, command->end);
    RS_radarsRemakeLens(&radars_switch);
    return 0;
}

static inline int RS_runSpaceStuff(const SpaceStuffCommand *command, L3Dobject *sender)
{
    int handle;
    int player = -1;
    if (RS_scriptResolveId(&handle, 1, 0, sender) > 0) {
        R3Object *object = RS_handleToObject(handle);
        if (object)
            player = RS_objOwnerPlayerIndex(object);
    }
    switch (command->player) {
    case 0:
        player = 0;
        break;
    case 1:
        player = 1;
        break;
    case 3:
        player = -1;
        break;
    }
    if (command->is_on)
        RS_fxSpaceStuffSetStrength(player, 1.0f);
    else
        RS_fxSpaceStuffSetStrength(player, 0.0f);
    return 0;
}

static inline int RS_runBlendFog(const TwoValuesCommand *command)
{
    RS_layeredFogStartBlend(command->value, command->second_value);
    return 0;
}

static inline int RS_runStartEffect(const ObjectCommand *command, L3Dobject *sender)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, command->object_id, sender))
        RS_fxTriggerCPunch(l3d_obj, 1);
    return 0;
}

static inline int RS_runShieldStation(const ObjectValueCommand *command, L3Dobject *sender)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, command->object_id, sender))
        RS_fondorShieldStationSetSparks(l3d_obj, command->value == 0);
    return 0;
}

static inline int RS_runProjectorOn(const ProjectorCommand *command)
{
    if (current_portals && current_portals->data->projectors)
        current_portals->data->projectors->RS_fadeOne(static_cast<const L3Dprojector *>(RS_l3dFromHandle(command->projector)), 1.0f,
                                                      command->seconds);
    return 0;
}

static inline int RS_runProjectorOff(const ProjectorCommand *command)
{
    if (current_portals && current_portals->data->projectors)
        current_portals->data->projectors->RS_fadeOne(static_cast<const L3Dprojector *>(RS_l3dFromHandle(command->projector)), 0.0f,
                                                      command->seconds);
    return 0;
}

static inline int RS_runCutscene(const KeepCommand *command)
{
    if (RS_csServicesIsPlaying(&current_game->cutscenes))
        return 0;
    RS_csServicesPlayNow(&current_game->cutscenes, command->number);
    return 0;
}

static inline int RS_runQueueCutscene(const KeepCommand *command)
{
    RS_csServicesQueue(&current_game->cutscenes, command->number);
    return 0;
}

static inline int RS_runCutscene120()
{
    RS_csServicesReleaseObject(&current_game->cutscenes, 1);
    return 0;
}

static inline int RS_runMovie(const NameCommand *command)
{
    RS_pauseShowMovie(RS_getScriptText(command, command->name), 0, 0);
    return 0;
}

static inline int RS_runShowTimer(const ShowNumberCommand *command)
{
    RS_hudTimersShowTimer(&hud_timers, RS_getScriptText(command, command->text), command->variable, command->is_on == 1, next_hud_timer_kind);
    next_hud_timer_kind = HUD_TIMER_ALL_PLAYERS;
    return 0;
}

static inline int RS_runShowCounter(const ShowNumberCommand *command)
{
    RS_hudTimersShowCounter(&hud_timers, RS_getScriptText(command, command->text), command->variable, command->is_on == 1, next_hud_timer_kind);
    next_hud_timer_kind = HUD_TIMER_ALL_PLAYERS;
    return 0;
}

static inline int RS_runShowText(const ShowTextCommand *command)
{
    RS_hudTimersShowText(&hud_timers, RS_getScriptText(command, command->text), command->time, command->is_on == 1, next_hud_timer_kind);
    next_hud_timer_kind = HUD_TIMER_ALL_PLAYERS;
    return 0;
}

static inline int RS_runSetHudKind(const KeepCommand *command)
{
    int kind = command->number;
    switch (kind) {
    case 0:
        kind = 0;
        break;
    case 1:
        kind = 1;
        break;
    case 3:
        kind = 3;
        break;
    case 4:
        kind = 4;
        break;
    case HUD_TIMER_TRAINING:
        kind = HUD_TIMER_TRAINING;
        break;
    default:
        kind = HUD_TIMER_ALL_PLAYERS;
        break;
    }
    next_hud_timer_kind = kind;
    return 0;
}

static inline int RS_runStatsCounter(const StatsCounterCommand *command)
{
    int number = RS_getCounter(command->counter);
    switch (command->kind) {
    case 0:
        RS_statsSetScriptNumber(&level_stats, 0, number);
        break;
    case 1:
        RS_statsSetScriptNumber(&level_stats, 1, number);
        break;
    case 2:
        RS_statsSetScriptNumber(&level_stats, 2, number);
        break;
    case 3:
        RS_statsSetScriptNumber(&level_stats, 3, number);
        break;
    }
    return 0;
}

static inline int RS_runStatsTime(const StatsTimeCommand *command)
{
    float seconds = script_timers[command->timer & 63];
    seconds = command->start - seconds;
    if (seconds < 0.0f)
        seconds = 0.0f;
    switch (command->kind) {
    case 0:
        RS_statsSetScriptTime(&level_stats, 0, seconds);
        break;
    case 2:
        RS_statsSetScriptTime(&level_stats, 1, seconds);
        break;
    case 1:
        RS_statsSetScriptTime(&level_stats, 2, seconds);
        break;
    case 3:
        RS_statsSetScriptTime(&level_stats, 3, seconds);
        break;
    }
    return 0;
}

static inline int RS_runSetStatsFlag(const SetStatsFlagCommand *command)
{
    int is_set = RS_isCheckedFlagSet(command->flag);
    RS_statsSetScriptFlag(&level_stats, command->stats_flag, is_set);
    return 0;
}

static inline int RS_runUserEvent(const UserEventCommand *command, L3Dobject *sender)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, sender) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (!object)
        return 0;
    object->RS_userEvent(command->event, command->unk_8, command->value);
    return 0;
}

static inline int RS_runMenuPoints(const MenuPointsCommand *command)
{
    RS_frontendSetPoints(command->player, RS_getCounter(command->counter));
    return 0;
}

static inline int RS_runGetKills(const SetCounterCommand *command)
{
    int kills;
    RS_statsGetKillPercent(&level_stats, 0, 0, &kills);
    level_counters[command->counter & 127] = kills;
    return 0;
}

static inline int RS_runSetLightAngles(const SetLightAnglesCommand *command)
{
    current_game->light_angles.x = command->angles.x;
    current_game->light_angles.y = command->angles.y;
    return 0;
}

// Runs a script of the level: a list of blocks, each with conditions and commands. A block whose conditions are all true runs its commands and is
// off from then on, unless is_repeated is set or one of its commands asks for another run. Most of the short conditions and commands stand here,
// the longer ones have functions of their own.
int RS_scriptRun(const void *script, int is_repeated, L3Dobject *area, L3Dobject *sender)
{
    ScriptBlock *block = (ScriptBlock *)script;
    while (block->condition_count || block->command_count) {
        if (block->is_on) {
            const ScriptItem *item = block->items;
            int is_true = 1;
            int i;
            for (i = block->condition_count; i > 0; i--) {
                if (is_true || item->type == CONDITION_OR) {
                    switch (item->type) {
                    case CONDITION_FLAG:
                        is_true = RS_isFlag((const FlagCondition *)item);
                        break;
                    case CONDITION_COUNTER:
                        is_true = RS_compareCounter((const CounterCondition *)item);
                        break;
                    case CONDITION_COUNTERS:
                        is_true = RS_scriptCondCounterCompare((const CountersCondition *)item);
                        break;
                    case CONDITION_TIMER:
                        is_true = RS_isTimerOver((const TimerCondition *)item);
                        break;
                    case CONDITION_SEES:
                        is_true = RS_scriptCondSees((const SeesCondition *)item, area, sender);
                        break;
                    case CONDITION_DISTANCE:
                        is_true = RS_scriptCondDistance((const DistanceCondition *)item, area, sender);
                        break;
                    case CONDITION_HEALTH:
                        is_true = RS_scriptCondHealth((const HealthCondition *)item, area, sender);
                        break;
                    case CONDITION_DISABLED:
                        is_true = RS_scriptCondIonDisabled((const DisabledCondition *)item, area, sender);
                        break;
                    case CONDITION_DESTROYED:
                        is_true = RS_isObjectDestroyed((const DestroyedCondition *)item, sender);
                        break;
                    case CONDITION_SENDER:
                        is_true = RS_isSender((const SenderCondition *)item, sender);
                        break;
                    case CONDITION_RANDOM:
                        is_true = RS_isLucky((const RandomCondition *)item);
                        break;
                    case CONDITION_LAST_ORDER:
                        is_true = RS_scriptCondLastOrder((const LastOrderCondition *)item);
                        break;
                    case CONDITION_TARGETING_COMPUTER:
                        is_true = RS_isTargetingComputerOn((const SwitchCondition *)item);
                        break;
                    case CONDITION_HAS_MEDAL:
                        is_true = RS_scriptCondHasMedal((const HasMedalCondition *)item);
                        break;
                    case CONDITION_MEDAL:
                        is_true = RS_scriptCondMedalRequirement((const MedalCondition *)item);
                        break;
                    case CONDITION_TARGET_LOCKED:
                        is_true = RS_scriptCondTargetLockedByPlayer((const TargetLockedCondition *)item, area, sender);
                        break;
                    case CONDITION_RADAR_GOAL:
                        is_true = RS_isRadarGoal((const ObjectCondition *)item);
                        break;
                    case CONDITION_CUTSCENE_18:
                        is_true = RS_isCutscene18((const SwitchCondition *)item);
                        break;
                    case CONDITION_DOOR:
                        is_true = RS_scriptCondDoor((const DoorCondition *)item, area, sender);
                        break;
                    case CONDITION_NARRATOR_SPEAKS:
                        is_true = RS_isNarratorSpeaking();
                        if (((const SwitchCondition *)item)->is_on == 0)
                            is_true ^= 1;
                        break;
                    case CONDITION_ANY_CRAFT:
                        is_true = RS_scriptCondAnyPlayerHasCraft((const AnyCraftCondition *)item);
                        break;
                    case CONDITION_ANY_CRAFT_IS:
                        is_true = RS_scriptCondAnyPlayerCraftIs((const AnyCraftCondition *)item);
                        break;
                    case CONDITION_CRAFT:
                        is_true = RS_scriptCondPlayerHasCraft((const CraftCondition *)item);
                        break;
                    case CONDITION_CRAFT_IS:
                        is_true = RS_scriptCondPlayerCraftIs((const CraftIsCondition *)item);
                        break;
                    case CONDITION_STATISTICS:
                        is_true = RS_scriptStatCondition((const StatCondition *)item);
                        break;
                    case CONDITION_FIRST_PLAYER_NUMBER:
                        is_true = RS_scriptCondFirstPlayerNumber((const FirstPlayerNumberCondition *)item);
                        break;
                    case CONDITION_PLAYER_NUMBER:
                        is_true = RS_scriptCondPlayerNumber((const PlayerNumberCondition *)item);
                        break;
                    case CONDITION_DESTROYED_BY:
                        is_true = RS_isDestroyedBy((const DestroyedByCondition *)item, sender);
                        break;
                    case CONDITION_KILLS:
                        is_true = RS_compareKills((const KillsCondition *)item, sender);
                        break;
                    case CONDITION_VERSUS_FLAG:
                        is_true = RS_isVersusFlagSet((const VersusFlagCondition *)item);
                        break;
                    case CONDITION_FLOCK_32:
                        is_true = RS_isFlock32((const ObjectCondition *)item, sender);
                        break;
                    case CONDITION_TRAP_READY:
                        is_true = RS_isTrapReady((const NotCondition *)item, sender);
                        break;
                    case CONDITION_WAYPOINT_RESERVED:
                        is_true = RS_isWaypointReserved((const NotCondition *)item);
                        break;
                    case CONDITION_WAYPOINT_DISTANCE:
                        is_true = RS_scriptCondWaypointDistance((const WaypointDistanceCondition *)item, area, sender);
                        break;
                    case CONDITION_ROAMING:
                        is_true = RS_isRoaming((const RoamingCondition *)item, sender);
                        break;
                    case CONDITION_CONTROL_NOT_5:
                        is_true = RS_isControlNot5((const NotCondition *)item, sender);
                        break;
                    case CONDITION_CONTROL_4:
                        is_true = RS_isControl4((const NotCondition *)item, sender);
                        break;
                    case CONDITION_ASK_OBJECT:
                        is_true = RS_scriptCondAskObject((const AskCondition *)item, area, sender);
                        break;
                    case CONDITION_VERSUS_WINGMEN_CRAFT:
                        is_true = RS_isVersusFlag80();
                        break;
                    case CONDITION_OR:
                        if (is_true) {
                            // The rest is left out.
                            while (i > 1) {
                                item += item->size;
                                i--;
                            }
                        } else
                            is_true = i > 1;
                        break;
                    default:
                        is_true = 0;
                        break;
                    }
                }
                item += item->size;
            }
            if (is_true) {
                lbl_800A2154 = 0.0f;
                block->is_on = is_repeated;
                for (i = block->command_count; i > 0; i--) {
                    int is_repeated_now;
                    switch (item->type) {
                    case COMMAND_SET_FLAG:
                        is_repeated_now = RS_runSetFlag((const SetFlagCommand *)item);
                        break;
                    case COMMAND_KEEP_FLAG:
                        is_repeated_now = RS_runKeepFlag((const KeepCommand *)item);
                        break;
                    case COMMAND_LOAD_FLAG:
                        is_repeated_now = RS_runLoadFlag((const LoadFlagCommand *)item);
                        break;
                    case COMMAND_SET_COUNTER:
                        is_repeated_now = RS_runSetCounter((const SetCounterCommand *)item);
                        break;
                    case COMMAND_CHANGE_COUNTER:
                        is_repeated_now = RS_runChangeCounter((const ChangeCounterCommand *)item);
                        break;
                    case COMMAND_COPY_COUNTER:
                        is_repeated_now = RS_runCopyCounter((const CopyCounterCommand *)item);
                        break;
                    case COMMAND_ADD_COUNTER:
                        is_repeated_now = RS_runAddCounter((const AddCounterCommand *)item);
                        break;
                    case COMMAND_KEEP_COUNTER:
                        is_repeated_now = RS_runKeepCounter((const KeepCommand *)item);
                        break;
                    case COMMAND_LOAD_COUNTER:
                        is_repeated_now = RS_runLoadCounter((const SetCounterCommand *)item);
                        break;
                    case COMMAND_START_TIMER:
                        is_repeated_now = RS_runStartTimer((const SetTimerCommand *)item);
                        break;
                    case COMMAND_STOP_TIMER:
                        is_repeated_now = RS_runStopTimer((const KeepCommand *)item);
                        break;
                    case COMMAND_KEEP_TIMER:
                        is_repeated_now = RS_runKeepTimer((const KeepCommand *)item);
                        break;
                    case COMMAND_LOAD_TIMER:
                        is_repeated_now = RS_runLoadTimer((const SetTimerCommand *)item);
                        break;
                    case COMMAND_CHANGE_HEALTH:
                        is_repeated_now = RS_scriptChangeHealth((const ChangeHealthCommand *)item, area, sender);
                        break;
                    case COMMAND_EXPLOSION:
                        is_repeated_now = RS_scriptDamageArea((const ExplosionCommand *)item, area, sender);
                        break;
                    case COMMAND_SPAWN:
                        is_repeated_now = RS_runSpawn((const SpawnCommand *)item);
                        break;
                    case COMMAND_STOP_ATTACK_WAVE:
                        is_repeated_now = RS_runStopAttackWave((const SpawnCommand *)item);
                        break;
                    case COMMAND_ATTACK_FROM_PATH:
                        is_repeated_now = RS_scriptAttackFromPath((const AttackFromPathCommand *)item, area, sender);
                        break;
                    case COMMAND_FLOCK_188:
                        is_repeated_now = RS_runFlock188((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_187:
                        is_repeated_now = RS_runFlock187((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_TO_AREA:
                        is_repeated_now = RS_scriptFlockGoToArea((const FlockToAreaCommand *)item, area, sender);
                        break;
                    case COMMAND_FLOCK_PATH_SPEED:
                        is_repeated_now = RS_runFlockPathSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_SPEED:
                        is_repeated_now = RS_runFlockSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_LOW_SPEED:
                        is_repeated_now = RS_runFlockLowSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_HIGH_SPEED:
                        is_repeated_now = RS_runFlockHighSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_RISE:
                        is_repeated_now = RS_runFlockRise((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_RISE_SOME:
                        is_repeated_now = RS_runFlockRiseSome((const FlockRiseSomeCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_RISE_LATER:
                        is_repeated_now = RS_runFlockRiseLater((const FlockRiseLaterCommand *)item, sender);
                        break;
                    case COMMAND_FLOCK_RISE_SOME_LATER:
                        is_repeated_now = RS_runFlockRiseSomeLater((const FlockRiseSomeLaterCommand *)item, sender);
                        break;
                    case COMMAND_JOIN_FLOCK:
                        is_repeated_now = RS_scriptJoinFlock((const JoinFlockCommand *)item, area, sender);
                        break;
                    case COMMAND_STAY_NEAR:
                        is_repeated_now = RS_scriptStartSpeederBikeChase((const StayNearCommand *)item, area, sender);
                        break;
                    case COMMAND_STAY_NEXT_TO:
                        is_repeated_now = RS_scriptStartEscort((const StayNearCommand *)item, area, sender);
                        break;
                    case COMMAND_LEAVE_FLOCK_PATH:
                        is_repeated_now = RS_runRoaming23((const ObjectWaypointCommand *)item, sender);
                        break;
                    case COMMAND_SET_TARGETS:
                        is_repeated_now = RS_scriptSetTargets((const SetTargetsCommand *)item, area, sender);
                        break;
                    case COMMAND_ATTACK_TARGET:
                        is_repeated_now = RS_scriptStartAttack((const AttackCommand *)item, area, sender);
                        break;
                    case COMMAND_FOLLOW_OWN_LINE:
                        is_repeated_now = RS_scriptFollowOwnLine((const FollowOwnLineCommand *)item, area, sender);
                        break;
                    case COMMAND_FOLLOW_LINE:
                        is_repeated_now = RS_scriptFollowLineNearFirstPlayer((const FollowLineCommand *)item, area, sender);
                        break;
                    case COMMAND_FOLLOW_LINE_NEAR_PLAYER:
                        is_repeated_now = RS_scriptFollowLineNearPlayer((const FollowLineNearPlayerCommand *)item, area, sender);
                        break;
                    case COMMAND_ROAMING_HIGH_SPEED:
                        is_repeated_now = RS_runRoamingHighSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_ROAMING_LOW_SPEED:
                        is_repeated_now = RS_runRoamingLowSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_PATH_SPEED:
                        is_repeated_now = RS_runPathSpeed((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_TURN_STATION:
                        is_repeated_now = RS_runTurnStation((const TurnStationCommand *)item, sender);
                        break;
                    case COMMAND_LET_GO:
                        is_repeated_now = RS_runLetGo((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_CHANGE_TARGETS:
                        is_repeated_now = RS_runChangeTargets((const ChangeTargetsCommand *)item, sender);
                        break;
                    case COMMAND_GO_TO_PLACE:
                        is_repeated_now = RS_scriptDoAirDrop((const GoToPlaceCommand *)item, area, sender);
                        break;
                    case COMMAND_JUMP:
                        is_repeated_now = RS_scriptJump((const JumpCommand *)item, area, sender);
                        break;
                    case COMMAND_CATAPULT_158:
                        is_repeated_now = RS_runCatapult158((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_CATAPULT_157:
                        is_repeated_now = RS_runCatapult157((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_SET_SWAY_LIMIT:
                        is_repeated_now = RS_runSwayLimit((const ObjectSpeedCommand *)item, sender);
                        break;
                    case COMMAND_ASSIGN_TO_TRAP:
                        is_repeated_now = RS_runAssignToTrap((const AssignToTrapCommand *)item, sender);
                        break;
                    case COMMAND_TRAP_155:
                        is_repeated_now = RS_runTrap155((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_CATAPULT_154:
                        is_repeated_now = RS_runCatapult154((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_CHANGE_PATH:
                        is_repeated_now = RS_scriptChangePath((const ChangePathCommand *)item, area, sender);
                        break;
                    case COMMAND_ATTACK_WAY:
                        is_repeated_now = RS_runAttackWay((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_GO_TO_WAYPOINT:
                        is_repeated_now = RS_runGoToWaypoint((const ObjectWaypointCommand *)item, sender);
                        break;
                    case COMMAND_GO_TO_WAYPOINT_KIND:
                        is_repeated_now = RS_scriptGoToNearestWaypoint((const GoToWaypointCommand *)item, area, sender);
                        break;
                    case COMMAND_PUT_AT_WAYPOINT:
                        is_repeated_now = RS_runPutAtWaypoint((const PutAtWaypointCommand *)item, sender);
                        break;
                    case COMMAND_WAYPOINT_PATH:
                        is_repeated_now = RS_runWaypointPath((const WaypointPathCommand *)item, sender);
                        break;
                    case COMMAND_SET_ALL_SPEEDS:
                        RS_scriptRunForAllObjects((ScriptObjectFunction)RS_scriptSetPathSpeed, item, sender);
                        is_repeated_now = 0;
                        break;
                    case COMMAND_MATCH_ALL_SPEEDS:
                        RS_scriptRunForAllObjects((ScriptObjectFunction)RS_scriptMatchSpeed, item, sender);
                        is_repeated_now = 0;
                        break;
                    case COMMAND_CHANGE_WINGMAN:
                        is_repeated_now = RS_runChangeWingman((const ChangeWingmanCommand *)item);
                        break;
                    case COMMAND_FOLLOW_PLAYER:
                        is_repeated_now = RS_scriptFollowPlayer((const FollowPlayerCommand *)item, area, sender);
                        break;
                    case COMMAND_FLOCK_153:
                        is_repeated_now = RS_runFlock153((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_DESTROY:
                        is_repeated_now = RS_runDestroy((const DestroyCommand *)item, sender);
                        break;
                    case COMMAND_SET_SIDE:
                        is_repeated_now = RS_scriptSetSide((const SetSideCommand *)item, area, sender);
                        break;
                    case COMMAND_SPECIAL_ACTION:
                        is_repeated_now = RS_scriptAiObjectSpecialAction((const SpecialActionCommand *)item, area, sender);
                        break;
                    case COMMAND_PLAYER_CHOICE:
                        is_repeated_now = RS_runPlayerChoice((const KeepCommand *)item);
                        break;
                    case COMMAND_SHARED_41:
                        is_repeated_now = RS_runShared41((const ValueCommand *)item);
                        break;
                    case COMMAND_SET_BOT_MOVE_LIMITS:
                        is_repeated_now = RS_runSetBotMoveLimits((const BotMoveLimitsCommand *)item);
                        break;
                    case COMMAND_SHARED_25:
                        is_repeated_now = RS_runShared25((const Shared25Command *)item);
                        break;
                    case COMMAND_CLEAR_TARGETS:
                        is_repeated_now = RS_runClearTargets((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_ADD_TARGETS:
                        is_repeated_now = RS_scriptSetTargetKind((const AddTargetsCommand *)item, area, sender);
                        break;
                    case COMMAND_GROUP_TARGET:
                        is_repeated_now = RS_scriptGroupAlsoTarget((const GroupTargetCommand *)item, area, sender);
                        break;
                    case COMMAND_BOT_FOLLOW_PLAYER:
                        is_repeated_now = RS_scriptBotFollowPlayer((const BotFollowPlayerCommand *)item, area, sender);
                        break;
                    case COMMAND_BOT_WAIT_FOREVER:
                        is_repeated_now = RS_runBotWaitForever((const BotPlaceCommand *)item, sender);
                        break;
                    case COMMAND_BOT_WAIT:
                        is_repeated_now = RS_runBotWait((const BotWaitCommand *)item, sender);
                        break;
                    case COMMAND_BOT_GUARD:
                        is_repeated_now = RS_runBotGuard((const BotGuardCommand *)item, sender);
                        break;
                    case COMMAND_BOT_STAND_AT_WAYPOINT:
                        is_repeated_now = RS_runBotStandAtWaypoint((const BotStandAtWaypointCommand *)item, sender);
                        break;
                    case COMMAND_BOT_FOLLOW_OBJECT:
                        is_repeated_now = RS_runBotFollowObject((const BotFollowObjectCommand *)item, sender);
                        break;
                    case COMMAND_BOT_FACE_OBJECT:
                        is_repeated_now = RS_runBotFaceObject((const BotFaceObjectCommand *)item, sender);
                        break;
                    case COMMAND_BOT_WANDER:
                        is_repeated_now = RS_runBotWander((const BotPlaceCommand *)item, sender);
                        break;
                    case COMMAND_BOT_FOLLOW_ROUTE:
                        is_repeated_now = RS_runBotFollowRoute((const BotWaypointCommand *)item, sender);
                        break;
                    case COMMAND_BOT_GO_TO_WAYPOINT:
                        is_repeated_now = RS_runBotGoToWaypoint((const BotWaypointCommand *)item, sender);
                        break;
                    case COMMAND_BOT_FOLLOW_PATH:
                        is_repeated_now = RS_runBotFollowPath((const BotFollowPathCommand *)item, sender);
                        break;
                    case COMMAND_BOT_SET_COVER:
                        is_repeated_now = RS_runBotSetCover((const BotSetCoverCommand *)item, sender);
                        break;
                    case COMMAND_ADD_COVER:
                        is_repeated_now = RS_runAddCover((const AddCoverCommand *)item);
                        break;
                    case COMMAND_SET_COVER_LIST:
                        is_repeated_now = RS_runSetCoverList((const SetCoverListCommand *)item);
                        break;
                    case COMMAND_SET_GOAL_WAYPOINT:
                        is_repeated_now = RS_runSetGoalWaypoint((const GoalWaypointCommand *)item);
                        break;
                    case COMMAND_BOT_REMOVE_ALL:
                        is_repeated_now = RS_runBotRemoveAll((const BotPlaceCommand *)item, sender);
                        break;
                    case COMMAND_BOT_GROUP_ORDER:
                        is_repeated_now = RS_runBotGroupOrder((const BotGroupOrderCommand *)item, sender);
                        break;
                    case COMMAND_SQUAD_TARGET:
                        is_repeated_now = RS_scriptBotChangeTargets((const SquadTargetCommand *)item, area, sender);
                        break;
                    case COMMAND_BOT_REMOVE_BY_FLAG:
                        is_repeated_now = RS_runBotRemoveByFlag((const BotRemoveByFlagCommand *)item, sender);
                        break;
                    case COMMAND_BOT_REMOVE_BY_COUNTER:
                        is_repeated_now = RS_runBotRemoveByCounter((const BotRemoveByCounterCommand *)item, sender);
                        break;
                    case COMMAND_BOT_REMOVE_COMMAND:
                        is_repeated_now = RS_runBotRemoveCommand((const BotRemoveCommandCommand *)item, sender);
                        break;
                    case COMMAND_CHANGE_ATTACK_WAVE:
                        is_repeated_now = RS_scriptChangeAttackWave((const AttackWaveCommand *)item, area, sender);
                        break;
                    case COMMAND_BOT_REMOVE_BY_DISTANCE:
                        is_repeated_now = RS_runBotRemoveByDistance((const BotRemoveByDistanceCommand *)item, sender);
                        break;
                    case COMMAND_BOT_RUN_MESSAGE:
                        is_repeated_now = RS_runBotRunMessage((const BotRunMessageCommand *)item, sender);
                        break;
                    case COMMAND_BOT_SET_CROUCHING:
                        is_repeated_now = RS_runBotSetCrouching((const BotSetCrouchingCommand *)item, sender);
                        break;
                    case COMMAND_BOT_SET_FLAG:
                        is_repeated_now = RS_runBotSetFlag((const BotSetFlagCommand *)item, sender);
                        break;
                    case COMMAND_BOT_SET_NUMBER:
                        is_repeated_now = RS_runBotSetNumber((const BotSetNumberCommand *)item, sender);
                        break;
                    case COMMAND_BOT_CHANGE_COUNTER:
                        is_repeated_now = RS_runBotChangeCounter((const BotChangeCounterCommand *)item, sender);
                        break;
                    case COMMAND_ATTACK_WAYPOINTS:
                        is_repeated_now = RS_scriptBotSetAttackWaypoints((const AttackWaypointsCommand *)item, area, sender);
                        break;
                    case COMMAND_BOT_SETTING:
                        is_repeated_now = RS_runBotSetting((const BotSettingCommand *)item);
                        break;
                    case COMMAND_OBJECT_FLAGS:
                        is_repeated_now = RS_runObjectFlags((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_MENU_TIMER:
                        is_repeated_now = RS_runMenuTimer((const KeepCommand *)item);
                        break;
                    case COMMAND_MENU_COUNTER:
                        is_repeated_now = RS_runMenuCounter((const MenuCounterCommand *)item);
                        break;
                    case COMMAND_RACE_GOAL:
                        is_repeated_now = RS_runRaceGoal((const ObjectCommand *)item);
                        break;
                    case COMMAND_VERSUS_POINTS:
                        is_repeated_now = RS_runVersusPoints((const VersusPointsCommand *)item, area, sender);
                        break;
                    case COMMAND_DOOR:
                        is_repeated_now = RS_scriptChangeDoor((const DoorCommand *)item, area, sender);
                        break;
                    case COMMAND_FIRE:
                        is_repeated_now = RS_runFire((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_SPEECH:
                        is_repeated_now = RS_runSpeech((const SpeechCommand *)item);
                        break;
                    case COMMAND_SPEECH_LATER:
                        is_repeated_now = RS_runSpeechLater((const SpeechLaterCommand *)item);
                        break;
                    case COMMAND_SET_SPEAKER:
                        is_repeated_now = RS_runSetSpeaker((const SetSpeakerCommand *)item);
                        break;
                    case COMMAND_STOP_SPEECH:
                        is_repeated_now = RS_runStopSpeech();
                        break;
                    case COMMAND_SOUND_EVENT:
                        is_repeated_now = RS_runSoundEvent((const NameCommand *)item);
                        break;
                    case COMMAND_ORDER_TARGET:
                        is_repeated_now = RS_scriptAddOrderTarget((const OrderTargetCommand *)item);
                        break;
                    case COMMAND_CROSS_138:
                        is_repeated_now = RS_runCross138((const CrossObjectCommand *)item);
                        break;
                    case COMMAND_CROSS_140:
                        is_repeated_now = RS_runCross140();
                        break;
                    case COMMAND_CROSS_ALLOW_AIR:
                        is_repeated_now = RS_runCrossAllowAir((const CrossAllowCommand *)item);
                        break;
                    case COMMAND_CROSS_ALLOW:
                        is_repeated_now = RS_runCrossAllow((const CrossAllowCommand *)item);
                        break;
                    case COMMAND_CROSS_SPEECHES:
                        is_repeated_now = RS_runCrossSpeeches((const CrossSpeechesCommand *)item);
                        break;
                    case COMMAND_CROSS_IS_GROUND:
                        is_repeated_now = RS_runCrossIsGround((const KeepCommand *)item);
                        break;
                    case COMMAND_CROSS_IS_BLOCKED:
                        is_repeated_now = RS_runCrossIsBlocked((const CrossBlockCommand *)item);
                        break;
                    case COMMAND_SET_AI_MODE:
                        is_repeated_now = RS_scriptSetAiMode((const SetModeCommand *)item, area, sender);
                        break;
                    case COMMAND_RADAR_COLOR:
                        is_repeated_now = RS_scriptSetRadarColor((const SetRadarColorCommand *)item, area, sender);
                        break;
                    case COMMAND_RADAR_IS_LIMITED:
                        is_repeated_now = RS_runRadarIsLimited((const KeepCommand *)item);
                        break;
                    case COMMAND_SHOW_OBJECTS:
                        is_repeated_now = RS_scriptShowObjects((const ShowCommand *)item, area, sender);
                        break;
                    case COMMAND_END_VERSUS:
                        is_repeated_now = RS_scriptEndVersus((const EndVersusCommand *)item);
                        break;
                    case COMMAND_NEXT_PART:
                        is_repeated_now = RS_runNextPart((const NextPartCommand *)item);
                        break;
                    case COMMAND_PLAYER_OBJECT_128:
                        is_repeated_now = RS_runPlayerObject128((const PlayerObjectCommand *)item);
                        break;
                    case COMMAND_OBJECT_127:
                        is_repeated_now = RS_runObject127((const Object127Command *)item, sender);
                        break;
                    case COMMAND_FIRE_ROCKET:
                        is_repeated_now = RS_scriptFireUnfairMissile((const FireRocketCommand *)item, area, sender);
                        break;
                    case COMMAND_SHARED_TARGET:
                        is_repeated_now = RS_runSharedTarget((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_CHANGE_KILLS:
                        is_repeated_now = RS_runChangeKills((const ChangeKillsCommand *)item);
                        break;
                    case COMMAND_OBJECTIVE:
                        is_repeated_now = RS_runObjective((const ObjectiveCommand *)item);
                        break;
                    case COMMAND_MISSION_FLAG:
                        is_repeated_now = RS_runMissionFlag((const KeepCommand *)item);
                        break;
                    case COMMAND_RADAR_GOAL_ON:
                        is_repeated_now = RS_runRadarGoalOn((const ObjectValueCommand *)item);
                        break;
                    case COMMAND_RADAR_GOAL:
                        is_repeated_now = RS_runRadarGoal((const RadarGoalCommand *)item);
                        break;
                    case COMMAND_FOUND_UPGRADE:
                        is_repeated_now = RS_scriptCollectTechItem((const FoundUpgradeCommand *)item);
                        break;
                    case COMMAND_WAIT_ON_PATH:
                        is_repeated_now = RS_scriptWaitOnPath((const WaitOnPathCommand *)item, area, sender);
                        break;
                    case COMMAND_SET_RESTART:
                        is_repeated_now = RS_scriptSetNextRestart((const SetRestartCommand *)item, area, sender);
                        break;
                    case COMMAND_SET_PLAYER_RESTART:
                        is_repeated_now = RS_scriptSetPlayerNextRestart((const SetRestartCommand *)item);
                        break;
                    case COMMAND_CHOOSE_RESTART:
                        is_repeated_now = RS_scriptChooseRestart((const ChooseRestartCommand *)item);
                        break;
                    case COMMAND_RESTART_PLAYER:
                        is_repeated_now = RS_runRestartPlayer((const SwitchCondition *)item, area, sender);
                        break;
                    case COMMAND_PLACE_PLAYER:
                        is_repeated_now = RS_scriptPlacePlayer((const PlacePlayerCommand *)item);
                        break;
                    case COMMAND_KILL_PLAYER:
                        is_repeated_now = RS_scriptKillPlayer((const KillPlayerCommand *)item);
                        break;
                    case COMMAND_SET_START:
                        is_repeated_now = RS_scriptSetAlignTarget((const PlayerLineCommand *)item, area, sender);
                        break;
                    case COMMAND_SET_START_106:
                        is_repeated_now = RS_scriptSetAlignTargetWithRadius((const PlayerLineTimeCommand *)item, area, sender);
                        break;
                    case COMMAND_SET_PLAYER_START:
                        is_repeated_now = RS_scriptSetPlayerAlignTarget((const OnePlayerLineCommand *)item);
                        break;
                    case COMMAND_SET_PLAYER_START_104:
                        is_repeated_now = RS_scriptSetPlayerAlignTargetWithRadius((const OnePlayerLineTimeCommand *)item);
                        break;
                    case COMMAND_WATCH_OBJECT:
                        is_repeated_now = RS_scriptAddWatchedObject((const WatchObjectCommand *)item);
                        break;
                    case COMMAND_CRAFT_SELECT:
                        is_repeated_now = RS_scriptChangeCraftSelect((const CraftSelectCommand *)item);
                        break;
                    case COMMAND_PLAYER_COLLISIONS:
                        is_repeated_now = RS_scriptSetPlayerCollisions((const PlayerSwitchCommand *)item, area, sender);
                        break;
                    case COMMAND_DOUBLE_JUMP:
                        is_repeated_now = RS_scriptSetDoubleJump((const PlayerSwitchCommand *)item, area, sender);
                        break;
                    case COMMAND_PLAYER_BUTTON:
                        is_repeated_now = RS_scriptSetAutoLevel((const PlayerSwitchCommand *)item, area, sender);
                        break;
                    case COMMAND_PLAYER_89:
                        is_repeated_now = RS_scriptSetUnusedPlayerValue((const PlayerSwitchCommand *)item, area, sender);
                        break;
                    case COMMAND_PLAYER_88:
                        is_repeated_now = RS_runPlayer88((const Player88Command *)item);
                        break;
                    case COMMAND_EXTRA_LIFE_PLAYER_1:
                        is_repeated_now = RS_runExtraLifePlayer1();
                        break;
                    case COMMAND_EXTRA_LIFE:
                        is_repeated_now = RS_runExtraLife((const KeepCommand *)item);
                        break;
                    case COMMAND_CAMERA_DISTANCE:
                        is_repeated_now = RS_scriptSetCameraDistance((const PlayerValueCommand *)item, area, sender);
                        break;
                    case COMMAND_CAMERA_FOV:
                        is_repeated_now = RS_scriptSetCameraFov((const PlayerValueCommand *)item, area, sender);
                        break;
                    case COMMAND_CAMERA_HEIGHT:
                        is_repeated_now = RS_runCameraHeight((const ValueCommand *)item, area, sender);
                        break;
                    case COMMAND_CAMERA_HEIGHT_LATER:
                        is_repeated_now = RS_runCameraHeightLater((const TwoValuesCommand *)item, area, sender);
                        break;
                    case COMMAND_DAMAGE_EFFECT:
                        is_repeated_now = RS_scriptSetSparks((const DamageEffectCommand *)item, area, sender);
                        break;
                    case COMMAND_PLAYER_DAMAGE_EFFECT:
                        is_repeated_now = RS_scriptSetPlayerSparks((const PlayerDamageEffectCommand *)item);
                        break;
                    case COMMAND_SET_PLAYER_AREAS:
                        is_repeated_now = RS_runSetPlayerAreas((const PlayerAreasCommand *)item);
                        break;
                    case COMMAND_SET_AREAS:
                        is_repeated_now = RS_scriptSetFlightAreas((const SetAreasCommand *)item);
                        break;
                    case COMMAND_END_SPEED_UP:
                        is_repeated_now = RS_scriptEndSpeedUp(item, area, sender);
                        break;
                    case COMMAND_SPEED_UP_READY:
                        is_repeated_now = RS_runSpeedUpReady((const KeepCommand *)item);
                        break;
                    case COMMAND_GIVE_GRENADES:
                        is_repeated_now = RS_scriptGiveGrenades((const GiveGrenadesCommand *)item, area, sender);
                        break;
                    case COMMAND_SET_GRENADES:
                        is_repeated_now = RS_runSetGrenades((const SetGrenadesCommand *)item);
                        break;
                    case COMMAND_SHAKE:
                        is_repeated_now = RS_scriptShakeView((const ShakeCommand *)item);
                        break;
                    case COMMAND_PLAYERS_13:
                        is_repeated_now = RS_runPlayers13((const Players13Command *)item);
                        break;
                    case COMMAND_INSIDE_VIEW:
                        is_repeated_now = RS_scriptAllowInsideView((const PlayerSwitchCommand *)item, area, sender);
                        break;
                    case COMMAND_CAMERA_SHOT:
                        is_repeated_now = RS_runCameraShot((const KeepCommand *)item, area, sender);
                        break;
                    case COMMAND_SHARE_LIVES:
                        is_repeated_now = RS_runShareLives((const KeepCommand *)item);
                        break;
                    case COMMAND_SET_LIVES:
                        is_repeated_now = RS_runSetLives((const SetLivesCommand *)item);
                        break;
                    case COMMAND_SET_RADAR:
                        is_repeated_now = RS_runSetRadar((const SetRadarCommand *)item);
                        break;
                    case COMMAND_SPACE_STUFF:
                        is_repeated_now = RS_runSpaceStuff((const SpaceStuffCommand *)item, sender);
                        break;
                    case COMMAND_BLEND_FOG:
                        is_repeated_now = RS_runBlendFog((const TwoValuesCommand *)item);
                        break;
                    case COMMAND_START_EFFECT:
                        is_repeated_now = RS_runStartEffect((const ObjectCommand *)item, sender);
                        break;
                    case COMMAND_SHIELD_STATION:
                        is_repeated_now = RS_runShieldStation((const ObjectValueCommand *)item, sender);
                        break;
                    case COMMAND_PROJECTOR_ON:
                        is_repeated_now = RS_runProjectorOn((const ProjectorCommand *)item);
                        break;
                    case COMMAND_PROJECTOR_OFF:
                        is_repeated_now = RS_runProjectorOff((const ProjectorCommand *)item);
                        break;
                    case COMMAND_CUTSCENE:
                        is_repeated_now = RS_runCutscene((const KeepCommand *)item);
                        break;
                    case COMMAND_QUEUE_CUTSCENE:
                        is_repeated_now = RS_runQueueCutscene((const KeepCommand *)item);
                        break;
                    case COMMAND_CUTSCENE_121:
                        is_repeated_now = RS_scriptCutsceneEnableSpecialDestruct((const LoadObjectsCommand *)item, area, sender);
                        break;
                    case COMMAND_CUTSCENE_120:
                        is_repeated_now = RS_runCutscene120();
                        break;
                    case COMMAND_MOVIE:
                        is_repeated_now = RS_runMovie((const NameCommand *)item);
                        break;
                    case COMMAND_LEVEL_MOVIE:
                        is_repeated_now = RS_scriptPlayMovieWithScripts((const ShowMovieCommand *)item);
                        break;
                    case COMMAND_SHOW_TIMER:
                        is_repeated_now = RS_runShowTimer((const ShowNumberCommand *)item);
                        break;
                    case COMMAND_SHOW_COUNTER:
                        is_repeated_now = RS_runShowCounter((const ShowNumberCommand *)item);
                        break;
                    case COMMAND_SHOW_TEXT:
                        is_repeated_now = RS_runShowText((const ShowTextCommand *)item);
                        break;
                    case COMMAND_SET_HUD_KIND:
                        is_repeated_now = RS_runSetHudKind((const KeepCommand *)item);
                        break;
                    case COMMAND_STATS_COUNTER:
                        is_repeated_now = RS_runStatsCounter((const StatsCounterCommand *)item);
                        break;
                    case COMMAND_STATS_TIME:
                        is_repeated_now = RS_runStatsTime((const StatsTimeCommand *)item);
                        break;
                    case COMMAND_SET_STATS_FLAG:
                        is_repeated_now = RS_runSetStatsFlag((const SetStatsFlagCommand *)item);
                        break;
                    case COMMAND_SPECIAL:
                        is_repeated_now = RS_scriptRunUserEvent((const SpecialCommand *)item, area, sender);
                        break;
                    case COMMAND_USER_EVENT:
                        is_repeated_now = RS_runUserEvent((const UserEventCommand *)item, sender);
                        break;
                    case COMMAND_MENU_POINTS:
                        is_repeated_now = RS_runMenuPoints((const MenuPointsCommand *)item);
                        break;
                    case COMMAND_GET_KILLS:
                        is_repeated_now = RS_runGetKills((const SetCounterCommand *)item);
                        break;
                    case COMMAND_SET_LIGHT_ANGLES:
                        is_repeated_now = RS_runSetLightAngles((const SetLightAnglesCommand *)item);
                        break;
                    case COMMAND_REPEAT:
                        is_repeated_now = 1;
                        break;
                    case COMMAND_86:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_87:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_110:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_111:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_112:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_113:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_122:
                        is_repeated_now = 0;
                        break;
                    case COMMAND_191:
                        is_repeated_now = 0;
                        break;
                    default:
                        is_repeated_now = 0;
                        break;
                    }
                    if (is_repeated_now)
                        block->is_on = 1;
                    item += item->size;
                }
            }
        }
        block = block->RS_getNext();
    }
    return 1;
}

// Runs a script of the level, with the object that has caused it given by its handle.
void RS_scriptRunByHandle(const void *script, int is_repeated, L3Dobject *l3d_obj, int sender_handle)
{
    R3Object *object = RS_handleToObject(sender_handle);
    L3Dobject *sender = 0;
    if (object) {
        if (RS_objOwnerPlayerIndex(object) >= 0) {
            if (!player_manager->RS_getOwner(object)->RS_getL3dObject())
                sender = player_manager->RS_getOwner(object)->RS_getOtherL3dObject();
            else
                sender = player_manager->RS_getOwner(object)->RS_getL3dObject();
        } else {
            AI *ai = dynamic_cast<AI *>(object);
            if (ai && ai->l3d_obj)
                sender = ai->l3d_obj;
        }
    }
    RS_scriptRun(script, is_repeated, l3d_obj, sender);
}

// Script command: makes an object that follows a path go faster or slower. RS_scriptRunForAllObjects calls it for every object.
void RS_scriptSetPathSpeed(int handle, const SetPathSpeedCommand *command)
{
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move && move->path)
        RS_pathSetSpeedTarget(move->path, command->speed, command->time, 0);
}

// Script command: makes an object that follows a path take over the speed of another object. RS_scriptRunForAllObjects calls it for
// every object.
void RS_scriptMatchSpeed(int handle, const MatchSpeedCommand *command, L3Dobject *owner)
{
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move && move->path) {
        if (!move->free_roaming)
            RS_aiMoveWake(move, 1);
        else
            move->control = 1;
        if (move->free_roaming) {
            int target_handle;
            if (RS_scriptResolveId(&target_handle, 1, command->target_id, owner) == 1)
                move->free_roaming->RS_matchSpeed(target_handle, command->acceleration);
        }
    }
}

// Remembers a script of the level that has to run every frame, for example one of an area that an object is in. Returns 0 if there are 32
// already.
int RS_scriptAddLevelScript(const void *script, int is_repeated, L3Dobject *l3d_obj)
{
    if (level_script_count >= MAX_FRAME_SCRIPTS)
        return 0;

    level_scripts[level_script_count].l3d_obj = l3d_obj;
    level_scripts[level_script_count].script = script;
    level_scripts[level_script_count].is_repeated = is_repeated ? 1 : 0;
    level_script_count++;
    return 1;
}

// Runs the scripts of RS_scriptAddLevelScript.
void RS_scriptRunLevelScripts()
{
    for (unsigned int i = 0; i < level_script_count; i++)
        RS_scriptRun(level_scripts[i].script, level_scripts[i].is_repeated, level_scripts[i].l3d_obj, level_scripts[i].l3d_obj);
}

// Forgets all scripts of RS_scriptAddLevelScript and RS_scriptAddRunOnceScript.
void RS_scriptForgetAll()
{
    level_script_count = 0;
    run_once_script_count = 0;
}

// Remembers a script that has to run once, later in the same frame. Returns 0 if there are 128 already.
int RS_scriptAddRunOnceScript(const void *script, unsigned char is_repeated, L3Dobject *l3d_obj, L3Dobject *sender)
{
    if (run_once_script_count >= MAX_LATE_SCRIPTS)
        return 0;

    run_once_scripts[run_once_script_count].script = script;
    run_once_scripts[run_once_script_count].is_repeated = is_repeated;
    run_once_scripts[run_once_script_count].l3d_obj = l3d_obj;
    run_once_scripts[run_once_script_count].sender = sender;
    run_once_script_count++;
    return 1;
}

// Runs the scripts of RS_scriptAddRunOnceScript and forgets them.
void RS_scriptRunOnceScripts()
{
    for (unsigned int i = 0; i < run_once_script_count; i++)
        RS_scriptRun(run_once_scripts[i].script, run_once_scripts[i].is_repeated ? 1 : 0, run_once_scripts[i].l3d_obj, run_once_scripts[i].sender);
    run_once_script_count = 0;
}

// Finds the objects that an id of a script stands for. If there is no such object, it is the owner of the script.
int RS_scriptResolveId(int *handles, int max_count, u16 id, const L3Dobject *owner)
{
    if (!RS_l3dFromHandle(id)) {
        if (!owner)
            return 0;
        id = owner->number;
    }
    return RS_l3dAddObjectHandles(handles, max_count, id, 0);
}

// Like RS_scriptResolveId, but gives the level data of the objects.
int RS_scriptResolveIdList(L3Dobject **l3d_objects, int max_count, u16 id, const L3Dobject *owner)
{
    if (!RS_l3dFromHandle(id)) {
        if (!owner)
            return 0;
        id = owner->number;
    }
    return RS_l3dAddToList(l3d_objects, max_count, id, 0);
}

// Adds the level data of a handle to a list. count: how many there are already; returns the new count.
int RS_l3dAddToList(L3Dobject **l3d_objects, int max_count, int handle, int count)
{
    L3Dobject *l3d_obj;

    if (count >= max_count || !(l3d_obj = RS_l3dFromHandle(handle)))
        return count;
    l3d_objects[count] = l3d_obj;
    return count + 1;
}

// Adds the handles of all objects to a list that belong to the level data of a handle. count: how many there are already; returns the new
// count.
int RS_l3dAddObjectHandles(int *handles, int max_count, int handle, int count)
{
    if (count < max_count) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);

        if (l3d_obj) {
            RecordObjectIterator iterator;
            int object = RS_recordObjectIterFirst(l3d_obj, &iterator);

            while (object != -1 && count < max_count) {
                handles[count++] = object;
                object = RS_recordObjectIterNext(&iterator);
            }
        }
    }
    return count;
}

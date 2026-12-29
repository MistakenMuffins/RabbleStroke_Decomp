#ifndef GLOBALS_H
#define GLOBALS_H

#include "effects/contrail_conditions.h"
#include "cutscene/cs_game.h"
#include "console.h"
#include "math/vector.h"
#include "shading/light_scattering.h"
#include "tiles/tile_settings.h"

// In flags of a Global_800A0908: the models of the players are drawn bigger the farther away they are, see player_counter_scale.
enum { PLAYERS_GROW_FAR_AWAY = 0x40 };
enum { TIES_KEEP_SIZE = 1 }; // else RS_modelInstanceSetCounterScale gets 6 for the models of the computer-controlled TIEs

// In flags of a Global_800A0908: the same for their wingmen, see wingman_counter_scale.
enum { WINGMEN_GROW_FAR_AWAY = 0x100 };

// In time_of_day.
enum {
    TIME_MORNING = 0, // from 6 o'clock on
    TIME_DAY = 1, // from 10
    TIME_EVENING = 2, // from 16
    TIME_NIGHT = 3 // from 20
};

struct LandscapeSettings;

// In flags of a Global_800A0908: all shadows get SHADOW_NO_GROUND_SEARCH (RS_objectApplyDrawFlags).
enum { ALL_SHADOWS_400 = 0x10000 };

struct RainSettings;

// The ferns of the level stay between two heights if is_on is not 0. All that is known of it.
struct HeightLimits {
    unsigned char unk_0[0xc];
    int is_on;
    unsigned char unk_10[0x48 - 0x10];
    float lowest;
    float highest;
};

struct Global_800A0908 {
    int unk_0;
    CSGame cutscenes; // its cutscenes: the CSGame that GAME has
    unsigned char unk_4c[0xc4 - 0x4c];
    Color ambient_color;
    int uses_ambient_color;
    LightAngles light_angles; // these three belong to one light: ambient_color, uses_ambient_color and this
    unsigned char unk_d4[0xec - 0xd4];
    Color light_color; // fades together with the fog
    unsigned char unk_f0[0xfc - 0xf0];
    float laser_light_size; // how far the light of a laser shot reaches
    unsigned int max_blinking_lights; // that are drawn in one frame, of each color
    unsigned char light_set; // GAME::light_set
    unsigned char unk_105[0x108 - 0x105];
    int player_count; // that the level is made for: 1 or 2 (GAME::player_count)
    float far_distance; // nothing further away is drawn
    unsigned char unk_110[0x118 - 0x110];
    unsigned char uses_near_depth; // the world is drawn with the near half of the depth buffer
    unsigned char unk_119[0x11c - 0x119];
    int viewport_fog_type; // these four are for RS_viewportPushFog
    Color viewport_fog_color;
    float viewport_fog_start;
    float viewport_fog_end;
    unsigned char unk_12c[0x2a8 - 0x12c];
    Color glare_color; // added to the picture when the player looks into the sun (sun_glare.h)
    Color shade_color; // taken away from it around that
    float glare_angle; // how wide both are, in degrees; 0: off
    float shade_angle;
    unsigned char unk_2b8[0x2d4 - 0x2b8];
    LandscapeSettings *landscape; // or 0
    unsigned char unk_2d8[0x3a0 - 0x2d8];
    TileSettings tiles;
    HeightLimits *height_limits; // or 0
    const RainSettings *rain; // as in GAME
    unsigned char unk_404[0x4a4 - 0x404];
    LightScattering light_scattering;
    unsigned char unk_538[0x598 - 0x538];
    ContrailConditions contrails; // as in EffectSettings
    unsigned char unk_5bc[0x5d4 - 0x5bc];
    int has_dirt_color; // these two are as in EffectSettings (level.h)
    Color dirt_color;
    unsigned char unk_5dc[0x5e8 - 0x5dc];
    int tie_bomber_bomb_damage;
    float tie_bomber_bomb_radius; // of the explosion
    unsigned int max_rocket_count; // how many of ai_rocket_count there may be
    float rocket_accurate_time; // for so many seconds a rocket that no player fired flies exactly at its target
    float rocket_drift_time; // and after so many more it is as far off as it gets; 0: it stays exact
    unsigned char bloke_plane_count; // how many AIshared has
    unsigned char unk_5fd;
    unsigned char has_simple_saber_strikes; // light sabers always strike at the front and downwards (RS_saberFindStrikeSide)
    unsigned char bots_never_run_away; // 1: all have BOT_NEVER_RUNS_AWAY
    unsigned char has_ground_objects; // the ground is not only a landscape: RS_groundGetHeight always looks for objects to stand on first
    unsigned char unk_601[0x60c - 0x601];
    int portal_flags; // PORTALS_... (portals.h); with 2, lightmaps, there are no lights that stay where they are (point_lights.h)
    unsigned char unk_610[0x61c - 0x610];
    unsigned char ground_kind; // what it is made of, for the sounds of hits (RS_hitPlaySound): 1: metal, 4: wood, 7: water, the others up to 8: earth
    unsigned char surface; // what its ground is where nothing else says so, a SURFACE_...: for the sounds of steps, and of grenades that bounce
    unsigned char unk_61e; // some of its sounds get SND_EMITTER_UNK_100 with it
    unsigned char unk_61f[0x65c - 0x61f];
    int has_reverb; // its sounds get the controller for it
    float reverb_pre_delay; // these six: see SND_AUX_REVERBHI in sound_library.h
    float reverb_time;
    float reverb_coloration;
    float reverb_crosstalk;
    float reverb_mix;
    float reverb_damping;
    int has_speech_reverb; // not 0: characters speak with reverb, as they do with has_reverb
    unsigned char unk_67c[0x688 - 0x67c];
    int has_trooper_speech; // these two: the soldiers near the player say something now and then: the enemies, and those on his side
    int has_rebel_speech;
    int has_other_enemy_speech; // the enemies have other things to say with it
    int flags; // flags; 0x2000: one of the old arcade games runs; see ALL_SHADOWS_400
    int is_cutscene_preroll; // a cutscene has begun, but what it shows only starts later. Then RS_laserShotsUpdate makes no display lists of lasers
    int sky_draw_mode; // a cutscene sets it. 1: of the sky only the dome is drawn
    int frame;
    unsigned char unk_6a4[0x6a8 - 0x6a4];
    float time; // in seconds
    int has_no_landscape;
    int in_space; // whether it is played in space, by OBJcraftDebris__RS_init
    int has_gravity; // pieces of debris fall only with it
    int is_on_speeder_bike; // the level is played on a speeder bike: effects are chosen for that, and the probe droid has some of its own
    float player_counter_scale; // the scale that RS_modelInstanceSetCounterScale gets for the models of the players if flags has PLAYERS_GROW_FAR_AWAY; 4 at first
    float wingman_counter_scale; // the same for their wingmen, with WINGMEN_GROW_FAR_AWAY
    unsigned char unk_6c4[0x6cc - 0x6c4];
    unsigned char controllers; // that can be used in the pause screen, one bit for each

    int RS_isCutsceneSkipped() { return cutscenes.is_cutscene_skipped ? 1 : 0; }

    // These return a copy.
    Color RS_getAmbientColor() const { return ambient_color; }
    Color RS_getLightColor() const { return light_color; }
};

extern "C" {

extern Global_800A0908 *current_game;
extern int frame_number; // counts the frames
extern float frame_seconds; // how long this frame lasts
extern float lbl_800A2B14; // UNUSED: nothing sets it, so it is 0
extern float game_frame_rate; // how many frames the picture has in a second, 50 or 59.94; set by videoSetFrameRate

extern float retrace_seconds; // how many seconds a frame of the picture takes, 1 / game_frame_rate

int RS_randInt();

// The registry: settings by name, from files of the level.
struct Registry;
struct RegistryKey;
extern Registry *level_registry;
int RS_regGetU32(RegistryKey *key, const char *name, unsigned int *result); // reads a number; returns whether it is there
RegistryKey *RS_regFind(Registry *registry, const char *path); // or 0
int RS_regGetFloat(RegistryKey *key, const char *name, float *result); // returns whether it is there; else result stays as it was
int RS_regGetBool(RegistryKey *key, const char *name, int *result);
void RS_randResetSeed(); // sets the random numbers back to a fixed start
int RS_randGetSeed(); // the seed of the random numbers
void RS_randSetSeed(int seed); // sets it
int RS_randIntRange(int low, int high);
float RS_randFloatMax(float range); // a random number from 0 to range
float RS_randRange(float low, float high); // a random number from low to high
int RS_gamehubGetFrame(); // the number of the frame, for what is worked out once in each
int RS_randIntMax(int highest); // a random number from 0 to highest
float RS_randFloat(); // a random number from 0 to 1
float RS_floatFraction(float value); // what is behind the point of a number
float RS_randFloatAroundZero(float range); // a random number from -range to range
Color *RS_colourLerp(Color *result, const Color *a, const Color *b, float t); // from a (t = 0) to b (t = 1); returns result

// 0 to 255.
inline float RS_randByte() { return RS_randInt() & 0xff; }

struct AIMOVE;
struct PLAYER;
struct R3Object;
struct L3Dobject;
struct L3DframeScript;
struct OBJcharacter;
struct OBJcraftSelectAI;

// In cover_step of AIplayerInfo: whether one of his wingmen gets behind an enemy who follows the player (RS_wingmenUpdateCover).
enum {
    WINGMEN_REST = 0, // not for a while
    WINGMEN_WATCH = 1, // as soon as there is an enemy behind him
    WINGMEN_COVER = 2 // one of them does it now
};

// In chaser_counts of AIplayerInfo.
enum {
    CHASER_BEHIND = 0,
    CHASER_RAMS = 1,
    CHASER_AHEAD = 2
};

// What the computer-controlled objects know about a player.
struct AIplayerInfo {
    unsigned char player;
    unsigned char has_pressed; // button 16 in this frame, the one that gives orders to his wingmen; see RS_aiPlayerInfoUpdate
    unsigned char is_pressed; // it is down
    unsigned char is_followed; // an object flies behind him already, at the distance that it wants
    unsigned char chaser_counts[3]; // how many objects chase him along a line, see CHASER_...; RS_playerAddChaser counts them
    unsigned char unk_7;
    u16 attacker_count; // how many objects have chosen him as their target (RS_choosePlayerToAttack)
    int rammer_handle; // the object that chases him and may ram him, or -1: only one at a time does (RS_playerSetRammer)
    u16 side_1_waypoint; // the nearest one for objects of side 1 (RS_aiPlayerInfoFindWaypoints)
    u16 side_2_waypoint; // the same for side 2
    float target_time; // seconds until target_handle is found anew
    float cover_time; // in seconds, for cover_step
    unsigned char wingman_count;
    unsigned char cover_wingman; // which of the two that is
    unsigned char cover_step; // see WINGMEN_...
    unsigned char unk_1f; // 7 at first; with any other value his wingmen neither fire nor cover him on their own (RS_wingmenFireAndCover)
    AIMOVE *wingmen[2]; // or 0
    L3Dobject *wingman_l3d_obj; // the level data that his last wingman was made from, for another one
    int target_handle; // the enemy in front of him, or -1 (RS_wingmenFireAndCover)
    OBJcraftSelectAI *craft_select; // where he has changed to another craft

    void RS_init(unsigned char number); // for the player with this number

    // Which of the two this is: 0 or 1, or -1 if he is another player's wingman or none at all.
    int RS_findWingman(const AIMOVE *move) const
    {
        if (wingmen[0] == move)
            return 0;
        if (wingmen[1] == move)
            return 1;
        return -1;
    }

    // Returns 0 if another object follows him already.
    int RS_follow()
    {
        if (is_followed)
            return 0;
        is_followed = 1;
        return 1;
    }
};

// A flat ground for small figures and characters on an object, for example on the deck of the sail barge. An error text of the game calls it
// "bloke plane".
struct BlokePlane {
    Vec3 position; // a point on it
    Vec3 normal;
    int object_handle; // the object that it is on, or -1
};

enum {
    CHARACTERS_IN_BLOCK = 20
};

// A part of a list of characters. The first empty place ends it.
struct CharacterBlock {
    OBJcharacter *characters[CHARACTERS_IN_BLOCK]; // or 0
    CharacterBlock *next; // or 0
};

// Something in the level that runs a script in every frame.
struct LevelScript {
    L3DframeScript *l3d_obj;
    unsigned char is_on; // it starts as soon as the level data allows it
};

extern "C" int has_crash_turns; // see RS_hasCrashTurns; RS_aiLevelStart sets it to 1

// How often bots that are out of view may be moved.
struct BotMoveLimits {
    float distance; // so far ahead of the player they are put, or up to 100 farther (RS_roamChaseTarget); 500 at first
    int max_count; // at most so many
    int time; // in this many seconds
};

// What RS_aiSharedCutsceneBegin has to say about the distances of AIshared while a cutscene plays.
enum {
    SHARED_DISTANCES_LARGE = 0, // they are large enough
    SHARED_DISTANCES_CHANGED = 1, // it made them larger: RS_aiSharedCutsceneEnd has to set them back
    SHARED_DISTANCES_SMALL = 2 // picture_max_distance_squared is small, they stay as they are
};

// What all computer-controlled objects share.
struct AIshared {
    u16 figure_count; // small figures (OBJbloke)
    u16 max_figure_count;
    // The way to the right in the picture that is drawn now, on flat ground (RS_aiSharedFindViewRight).
    float view_right_x; // x; 1 at first
    float view_right_z; // z
    float unk_c;
    unsigned char player_choice; // for objects with 2 as theirs
    unsigned char unk_11[0x14 - 0x11];
    int object_at_player; // the roaming object that is very near to a player, a handle, or -1: the others stop then (L3DroamingPart::start_range)
    BlokePlane *bloke_planes; // the level says how many
    AIplayerInfo *players[2]; // 0: there is no such player
    unsigned char bots_miss_frames; // as long as it is not 0 bots miss their targets again and again (RS_botFireAtTarget). A number of frames: RS_aiOnPlayerHit sets it to 2
    unsigned char unk_25[0x28 - 0x25];
    // Distances (RS_setDistances), smaller when two players share the screen (RS_aiSharedInit). They are for the small figures (OBJbloke::RS_draw).
    float model_max_distance; // so far away they still have a model
    float model_fade_distance; // and from here on it fades out
    float picture_full_distance; // from here on they are only flat pictures
    float picture_min_distance; // which fade in from here on
    float picture_scale; // 0.37, or 0.65 of that
    float picture_max_distance_squared; // the square of a distance: 3000 or 1000
    float player_time; // seconds until RS_aiPlayerInfoUpdateEveryHalfSecond looks at the players again
    float update_time; // how many seconds the last round took in which each object had its turn, see next_update (RS_aiSharedUpdate)
    float round_time; // how long this one has taken until now
    float grenade_wait; // seconds until a character may throw another grenade; 0: one may now
    float chaser_gap; // how much farther away from a player each further object that chases him stays (RS_roamChaseTarget); set by a script command
    // Bots that are out of view may be moved to a place near the player, but only a few of them at a time (RS_botMoveNearPlayer, RS_aiMayMoveNearPlayer).
    BotMoveLimits move_limits;
    float move_timer; // how many of them are over
    short move_count; // how many have been moved in that time

    void RS_setMoveLimits(const BotMoveLimits &limits) { move_limits = limits; }

    unsigned char unk_66[0x68 - 0x66];
    AIMOVE *next_update; // the objects take turns with something; this one is next
    int unk_6c;
    int max_dead_count; // when there are more dead characters, some are removed (RS_aiSharedUpdate)
    CharacterBlock *dead_characters; // the dead ones, whose unk_1f8 is 8 (RS_characterSetAction); 0: none yet
    unsigned char next_crash_turn; // which turn the next new object gets
    unsigned char crash_turn; // whose turn it is in this frame
    unsigned char crash_turn_count; // how many turns there are
    float crash_turn_time; // seconds until all have had their turn
    float crash_turn_timer; // the seconds of this round until now
    // A chance that comes again and again while the first player does not look out of his cockpit and no enemy is behind him (RS_aiSharedUpdate).
    float enemy_behind_gap; // seconds from one chance to the next
    float enemy_behind_extra_gap; // and up to so many more
    float enemy_behind_wait; // seconds until the next one
    unsigned char enemy_behind_chance; // how likely it is, in percent; 0: never
    unsigned char enemy_behind_turns_fast;
    unsigned char is_enemy_behind_wanted; // it has happened
    unsigned char unk_93;
    int is_enemy_behind; // whether one is behind the first player
    u16 goal_waypoint; // where the player has to go; bots that are out of view are put on the way there (RS_botMoveNearPlayer); 0xffff: none
    LevelScript *frame_scripts;
    unsigned char frame_script_count;
    float time; // seconds since the level has started; after 10 days it begins at 0 again
    unsigned char is_cutscene; // 1 while a cutscene plays: the animations of the small figures then move on in every frame, however far away they are (OBJbloke__RS_update)

    // Whether they take turns; else all look in every frame.
    int RS_hasCrashTurns() { return has_crash_turns; }

    int RS_isPlayerReached() { return object_at_player != -1; }
    void RS_leavePlayer(int handle)
    {
        if (object_at_player == handle)
            object_at_player = -1;
    }

    int RS_doBotsMiss() const { return bots_miss_frames ? 1 : 0; }
    // How far ahead of a player an object is put that was far behind him (RS_roamChaseTarget), without his distance to the camera.
    float RS_getMoveDistance() const { return move_limits.distance + RS_randFloatMax(100.0f); }
    int RS_isEnemyBehindWanted() const { return is_enemy_behind_wanted ? 1 : 0; }

    AIplayerInfo *RS_getPlayer(int player) { return players[player]; }

    // The first distance; the next two are nearer by step, and the last one by two steps.
    void RS_setDistances(float distance, float step)
    {
        model_max_distance = distance;
        model_fade_distance = model_max_distance - step;
        picture_full_distance = model_fade_distance;
        picture_min_distance = picture_full_distance - step;
    }
};

extern AIshared ai_shared;
int RS_playerIndexFromHandle(AIshared *unk_r3, int handle); // -1 if it is not a player's object; unk_r3 is not used
inline int RS_isPlayer(int handle) { return RS_playerIndexFromHandle(&ai_shared, handle) != -1 ? 1 : 0; }
void RS_aiRemoveActiveBloke(AIshared *shared); // one small figure less
void RS_aiSharedCutsceneBegin(AIshared *shared, int *distances_kind); // a cutscene starts
void RS_aiSharedCutsceneEnd(AIshared *shared, int distances_kind); // it is over; distances_kind: what RS_aiSharedCutsceneBegin gave
int RS_playerAddChaser(AIshared *shared, int handle, int kind); // counts one more that chases the player with this object; returns how many there were. kind: see CHASER_...
void RS_playerRenewWingman(AIshared *shared, int player); // gives a player who has no wingman left another one
int RS_playerSetRammer(AIshared *shared, int handle); // this object wants to ram the first player; returns whether it may, because no other one does
void RS_aiSharedInit(AIshared *shared); // when a level starts
void RS_wingmenFireAndCover(AIplayerInfo *info); // what his wingmen do in this frame: their weapons, and RS_wingmenUpdateCover
void RS_wingmenShareOutPlaces(AIplayerInfo *info); // instead of it when current_game->has_no_landscape is 0: his companions share out the places next to him
void RS_aiPlayerInfoUpdate(AIplayerInfo *info); // what is new about a player in this frame
void RS_aiPlayerInfoUpdateEveryHalfSecond(AIplayerInfo *info); // the same for what does not have to be up to date: RS_aiPlayerInfoFindWaypoints, and whether the enemies hear him
void RS_aiSharedUpdate(AIshared *shared, float seconds); // in each frame
int RS_aiAddActiveBloke(AIshared *shared); // one more, if there may be one; returns whether there may
int RS_aiSharedIsSphereInAnyView(AIshared *unk_r3, const Sphere *sphere); // whether the sphere is in any view; unk_r3 is not used
void RS_aiSharedRemoveMove(AIshared *shared, const AIMOVE *move); // an AIMOVE is gone: if it is next_update, the one after it is that now
void RS_deadCharacterRemove(AIshared *shared, OBJcharacter *character); // takes a character out of dead_characters
void RS_deadCharacterAdd(AIshared *shared, OBJcharacter *character); // adds one
// Chooses the player with the fewest attackers, for count more of them, and returns his number, or -1. choice: 0 none, 1 do it, 2 as
// the level says.
int RS_choosePlayerToAttack(AIshared *shared, int choice, int count);
void RS_blokePlaneSet(AIshared *shared, int plane, const Vec3 *a, const Vec3 *b, const Vec3 *c, int object_handle); // sets a bloke plane by three points
void RS_blokePlaneGet(AIshared *shared, int plane, Vec3 *position, Vec3 *normal); // gives a bloke plane, or the plane y = 0 if there is no such one
void RS_aiPlayerInfoFindWaypoints(AIplayerInfo *info); // finds the waypoints that are nearest to the player
int RS_isEnemyBehindPlayer(AIplayerInfo *info); // whether an enemy is right behind the player
void RS_wingmenUpdateCover(AIplayerInfo *info); // decides whether a wingman gets behind that enemy
void RS_wingmanReplace(AIplayerInfo *info, int l3d_handle, int wingman); // makes one of his wingmen anew, from other level data
void RS_playerSetCraftSelect(AIshared *shared, OBJcraftSelectAI *craft_select, int player); // the player changes his craft there
void RS_wingmenChangeCraft(AIshared *shared, int player); // his wingmen change theirs too
void RS_wingmanReplaceByNumber(AIshared *shared, int l3d_handle, int wingman); // changes one wingman: 0 and 1 of the first player, 2 and 3 of the second
void RS_wingmanInit(AIplayerInfo *info, AIMOVE *move); // makes an object a wingman of the player and puts it behind him
void RS_playerInitWingman(AIshared *shared, AIMOVE *move, int player); // makes the object a wingman of the player, if there is one: RS_wingmanInit
int RS_wingmenGetHandles(const AIshared *shared, int max_count, int *handles); // gives the wingmen of both players, but misses the last one; returns how many
void RS_wingmenFormUp(AIshared *shared, int player); // these four give an order to the wingmen of a player: follow him
void RS_wingmenFlee(AIshared *shared, int player); // flee
void RS_wingmenAttack(AIshared *shared, int player, int object_type); // attack all objects of this type
void RS_wingmenStay(AIshared *shared, int player); // stay
int RS_wingmanGetPlayer(AIshared *shared, int handle); // whose wingman the object is; -1: nobody's
int RS_playerAddPursuer(AIshared *shared, int handle); // sets is_followed for the player with this object; 0 if it was set already

int RS_aiMayThrowGrenade(AIshared *shared); // whether a character may throw a grenade now; if so, the others have to wait for a while
int RS_aiMayMoveNearPlayer(AIshared *shared); // whether one more bot may be moved now; if so it is counted
void RS_botsSetStandOutOfView(AIshared *shared, int is_held); // gives all bots the flag BOT_HELD_OUT_OF_VIEW, also those that are made later, or takes it away
// For a script: sets enemy_behind_gap to enemy_behind_turns_fast.
void RS_aiSetEnemyBehindChance(AIshared *shared, int percent, int turns_fast, float time, float extra_time);
void RS_botsAllowMoveNearPlayer(AIshared *unk_r3, int is_allowed); // whether bots may be moved like that at all; the first parameter is not used
void RS_aiOnPlayerHit(AIshared *shared, R3Object *object); // bots_miss_frames becomes 2; the object is not used. A player calls it when something hits him
void RS_aiSetPlayerGrenadeGap(AIshared *unk_r3, const PLAYER *player); // sets the gap between two grenades for this player; the first parameter is not used
int RS_aiNextCrashTurn(AIshared *shared); // gives a new object its crash_turn
void RS_wingmenCreate(); // makes the players' wingmen of the level
void RS_wingmenRemove(); // removes them

int RS_timeOfDayInit(); // works out the next one, and returns it
extern int time_of_day; // what time of the day it is by the clock of the console, see TIME_... (RS_timeOfDayInit)

}

#endif

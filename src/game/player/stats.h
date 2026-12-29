#ifndef STATS_H
#define STATS_H

#include "common.h"

// What the game counts about each player, for the results and for the conditions of scripts (RS_scriptStatCondition). A
// flag "in this frame" is set by the player's code and cleared by RS_statsUpdate.
struct PlayerStats {
    int ignores_lost_lives; // while it is set, the lives that he loses are not counted
    unsigned int shots;
    int secondary_shots;
    int unk_c;
    unsigned int hits;
    int targets; // that have appeared
    int kills;
    int shared_targets; // these count for all players
    int shared_kills;
    int lives_lost;
    float play_time; // in seconds, like the others
    unsigned int targeting_count; // how often he turned on his targeting computer
    float targeting_time; // how long it was on
    float roll_time; // how long he has been rolling
    int is_rolling; // in this frame: to the side on foot, or he flies a craft that is tilted by more than 60 degrees
    int full_charge_used; // the laser's charge was full in the last frame and is less now
    int unk_40;
    float look_time; // counts down; gets a second more for each frame in which he turns his view in the cockpit by more than 15 degrees
    float throttle; // his triggers, from -1 to 1: above 0 for more speed, below for less
    int is_walking; // in this frame; on foot, also while he jumps
    float walk_time; // how long he has been walking
    int is_crouching; // in this frame
    float crouch_time; // how long he has been crouching
    float no_crouch_time; // how long he has not been crouching
    int unk_60; // in this frame
    float unk_64; // how long unk_60 has been set
    int is_target_locked; // in this frame the player has a target locked on
    float target_lock_time; // how long is_target_locked has been set
    float pause_over_time; // counts down from half a second after the pause screen
    int has_hit_with_saber;
    int shot_frame; // of the last shot
    int secondary_shot_frame;
    float charge; // of the laser in the last frame
    int shot_kind; // see SHOT_KIND_...
    // What the scripts of a level count, only for the first player. The training shows numbers 1 (of 29) and 3 (of 7), time 0 and the first nine
    // flags; the results of levels 37 and 68 show number 2 in the place of shared_kills.
    int script_numbers[4];
    float script_times[4]; // in seconds
    u16 script_flags; // a bit for each
};

// In shot_kind.
enum {
    SHOT_KIND_NORMAL = 0,
    SHOT_KIND_FIRST = 1, // the first one after a pause
    SHOT_KIND_CHARGED = 2
};

// What a player needs for a medal, from the registry (mReq_<level>/seconds and so on).
struct MedalRequirements {
    unsigned int seconds; // at most
    unsigned int kills;
    unsigned int accuracy; // in percent
    unsigned int saves; // at most so many of those who are to be saved may be lost
    unsigned int lives; // at most so many may be lost
    unsigned int tgt_comp; // points for not using the targeting computer (RS_statsGetTargetingScore): at least
};

struct R3Object;
struct L3Dobject;
struct Message;

extern "C" PlayerStats player_stats[4]; // those of the players: Stats::players points to them

struct Stats {
    PlayerStats *players[4];
    int frame;

    Stats()
    {
        for (unsigned int i = 0; i < 4; i++)
            players[i] = &player_stats[i];
    }
};

extern "C" {

extern Stats level_stats;

void RS_statsReset(Stats *stats); // clears them, for a new level
void RS_statsOnLevelStart(Stats *stats); // does nothing
void RS_statsOnNextPart(Stats *stats); // does nothing
void RS_statsOnObjectSpawned(Stats *stats, R3Object *object, L3Dobject *l3d_obj); // a target may have appeared
void RS_statsAddHit(Stats *stats, int player); // the player has hit something
// An object is destroyed: the player who has done it gets the kill if it is an enemy.
void RS_statsOnObjectKilled(Stats *stats, R3Object *object, L3Dobject *l3d_obj, const Message *message);
void RS_statsAddShot(Stats *stats, int player);
void RS_statsAddSecondaryShot(Stats *stats, int player);
void RS_statsSetCause(Stats *stats, int player, int shot_kind); // sets shot_kind
void RS_statsCountLostLife(Stats *stats, int player); // counts in lives_lost
void RS_statsChangeKills(Stats *stats, unsigned int player, int change, int is_shared); // a script changes kills or shared_kills
void RS_statsMarkSharedTarget(Stats *stats, L3Dobject *l3d_obj); // the object is a shared target from now on
// What a player does, told by his own code in each frame.
void RS_statsSetRolling(Stats *stats, int player); // rolls
void RS_statsAddLookTime(Stats *stats, int player, float seconds); // looks around in his cockpit: that counts for so long
void RS_statsSetThrottle(Stats *stats, int player, float throttle);
void RS_statsSetWalking(Stats *stats, int player); // walks
void RS_statsSetCrouching(Stats *stats, int player); // crouches
void RS_statsOnSaberHit(Stats *stats, int player); // has hit something with his light saber
void RS_statsOnPauseEnd(Stats *stats); // the pause screen is over: sets pause_over_time
void RS_statsSetTargetLocked(Stats *stats, int player);
void RS_statsCountTargeting(Stats *stats, int player); // counts in targeting_count
void RS_statsAddTargetingTime(Stats *stats, int player); // the targeting computer is on in this frame
// These three return a share in percent. The numbers behind it go to the pointers that are not 0.
float RS_statsGetHitPercent(Stats *stats, int player, int *shots, int *hits); // how many of his shots have hit
float RS_statsGetKillPercent(Stats *stats, int player, int *targets, int *kills);
float RS_statsGetSharedTargetsLeftPercent(Stats *stats, int player, int *shared_targets, int *shared_kills); // the share of the shared targets that is not lost
// How little he used his targeting computer: 100 if he never did.
float RS_statsGetTargetingScore(Stats *stats, int player, int *targeting_count, float *targeting_time);
int RS_statsGetLivesLost(Stats *stats, int player);
// medal: 0 to 3: bronze, silver, gold, ace. Those for ace are in the saved game, unless is_ace_from_registry is set.
void RS_medalLoadRequirements(MedalRequirements *requirements, int level, int medal, int is_ace_from_registry);
extern const char *medal_key_names[4];
float RS_statsGetPlayTime(Stats *stats, int player);
void RS_statsIgnoreLostLives(Stats *stats, int player); // the lives that he loses are not counted from now on
// Whether a player does something: conditions of scripts (RS_scriptStatCondition).
int RS_statsHasJustShot(Stats *stats, int player); // fires
int RS_statsHasJustShotFirst(Stats *stats, int player); // the shot was SHOT_KIND_FIRST
int RS_statsHasJustShotCharged(Stats *stats, int player); // the shot was SHOT_KIND_CHARGED
int RS_statsHasJustShotSecondary(Stats *stats, int player); // fires his secondary weapon
int RS_statsIsLookingAround(Stats *stats, int player); // looks around in his cockpit, or has just done so
int RS_statsIsRolling(Stats *stats, int player); // rolls
int RS_statsIsWalking(Stats *stats, int player); // walks
int RS_statsIsCrouching(Stats *stats, int player); // crouches
int RS_statsIsRollingFromCrouch(Stats *stats, int player); // rolls out of a crouch
int RS_statsHasTargetLock(Stats *stats, int player);
int RS_statsHasHitWithSaber(Stats *stats, int player);
int RS_statsWasJustPaused(Stats *stats); // the pause screen was open just now
int RS_statsHasUsedFullCharge(Stats *stats, int player);
int RS_statsIsBrakingHalf(Stats *stats, int player); // slows down, about halfway
int RS_statsIsBrakingFully(Stats *stats, int player); // slows down as much as he can
int RS_statsIsSpeedingUpHalf(Stats *stats, int player); // wants more speed, about halfway
int RS_statsIsSpeedingUpFully(Stats *stats, int player); // wants as much speed as there is
// The numbers, times and flags of the level's scripts.
int RS_statsGetScriptNumber(Stats *stats, int index);
int RS_statsSetScriptNumber(Stats *stats, int index, int number); // returns the number
float RS_statsGetScriptTime(Stats *stats, int index);
void RS_statsSetScriptTime(Stats *stats, int index, float seconds);
int RS_statsGetScriptFlag(Stats *stats, int flag);
void RS_statsSetScriptFlag(Stats *stats, int flag, int is_set);
void RS_statsUpdate(Stats *stats, float seconds);

}

#endif

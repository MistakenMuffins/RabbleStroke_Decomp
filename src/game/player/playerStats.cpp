#include "globals.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/stats.h"

Stats level_stats;

PlayerStats player_stats[4];

// Sets all statistics to 0, for a new level.
void RS_statsReset(Stats *stats)
{
    for (unsigned int i = 0; i < 4; i++) {
        stats->players[i]->ignores_lost_lives = 0;
        stats->players[i]->shots = 0;
        stats->players[i]->secondary_shots = 0;
        stats->players[i]->unk_c = 0;
        stats->players[i]->hits = 0;
        stats->players[i]->targets = 0;
        stats->players[i]->kills = 0;
        stats->players[i]->shared_targets = 0;
        stats->players[i]->shared_kills = 0;
        stats->players[i]->play_time = 0.0f;
        stats->players[i]->lives_lost = 0;
        stats->players[i]->targeting_count = 0;
        stats->players[i]->targeting_time = 0.0f;
        stats->players[i]->shot_kind = 0;
        stats->players[i]->roll_time = 0.0f;
        stats->players[i]->is_rolling = 0;
        stats->players[i]->look_time = 0.0f;
        stats->players[i]->throttle = 0.0f;
        stats->players[i]->shot_frame = 0;
        stats->players[i]->secondary_shot_frame = 0;
        stats->players[i]->full_charge_used = 0;
        stats->players[i]->charge = 0.0f;
        stats->players[i]->unk_40 = 0;
        stats->players[i]->is_walking = 0;
        stats->players[i]->walk_time = 0.0f;
        stats->players[i]->is_crouching = 0;
        stats->players[i]->crouch_time = 0.0f;
        stats->players[i]->no_crouch_time = 0.0f;
        stats->players[i]->unk_60 = 0;
        stats->players[i]->unk_64 = 0.0f;
        stats->players[i]->is_target_locked = 0;
        stats->players[i]->target_lock_time = 0.0f;
        stats->players[i]->pause_over_time = 0.0f;
        stats->players[i]->has_hit_with_saber = 0;
        stats->players[i]->script_flags = 0;

        for (int j = 0; j < 4; j++)
            stats->players[i]->script_numbers[j] = 0;
        for (int j = 0; j < 4; j++)
            stats->players[i]->script_times[j] = 0.0f;
    }
    stats->frame = 2;
}

// Updates what the game counts about each player for one frame, mostly how long something has been going on.
void RS_statsUpdate(Stats *stats, float seconds)
{
    if (!player_manager)
        return;

    unsigned int count = player_manager->RS_getCount();
    if (!count)
        return;

    for (unsigned int i = 0; i < count; i++) {
        stats->players[i]->play_time += seconds;

        stats->players[i]->roll_time = stats->players[i]->is_rolling ? stats->players[i]->roll_time + seconds : 0.0f;
        stats->players[i]->is_rolling = false;

        stats->players[i]->walk_time = stats->players[i]->is_walking ? stats->players[i]->walk_time + seconds : 0.0f;
        stats->players[i]->is_walking = false;

        stats->players[i]->crouch_time = stats->players[i]->is_crouching ? stats->players[i]->crouch_time + seconds : 0.0f;

        PlayerStats *player = stats->players[i];
        float unset_time;

        if (player->is_crouching)
            unset_time = 0.0f;
        else
            unset_time = player->no_crouch_time + seconds;
        player->no_crouch_time = unset_time;

        stats->players[i]->is_crouching = false;

        stats->players[i]->unk_64 = stats->players[i]->unk_60 ? stats->players[i]->unk_64 + seconds : 0.0f;
        stats->players[i]->unk_60 = false;

        stats->players[i]->target_lock_time = stats->players[i]->is_target_locked ? stats->players[i]->target_lock_time + seconds : 0.0f;
        stats->players[i]->is_target_locked = false;

        stats->players[i]->pause_over_time = RS_max(stats->players[i]->pause_over_time - seconds, 0.0f);

        stats->players[i]->full_charge_used
            = RS_crosshairsGetCharge(&crosshairs_switch, i) < stats->players[i]->charge && stats->players[i]->charge == 1.0f;
        stats->players[i]->charge = RS_crosshairsGetCharge(&crosshairs_switch, i);

        if (stats->players[i]->look_time > 0.0f) {
            if ((stats->players[i]->look_time -= seconds) < 0.0f)
                stats->players[i]->look_time = 0.0f;
        }
    }
    stats->frame++;
}

// An object is destroyed. If it is a shared target, that counts for all players; else the player who has done it gets the kill, but not for one of
// his own side or a neutral one. An object counts only once.
void RS_statsOnObjectKilled(Stats *stats, R3Object *object, L3Dobject *l3d_obj, const Message *message)
{
    R3Object *killer = message ? RS_handleToObject(message->sender_handle) : 0;
    int is_shared = 0;

    if (!player_manager || object->object_flags & OBJECT_IS_COUNTED)
        return;

    int player = killer ? RS_objOwnerPlayerIndex(killer) : -1;

    if (l3d_obj) {
        L3Dcommon *common = l3d_obj->RS_getCommon();

        if (common && common->flags & L3D_COMMON_IS_SHARED_TARGET) {
            for (player = player_manager->count - 1; player >= 0; player--)
                stats->players[player]->shared_kills++;
            is_shared = 1;
        }
    }
    if (player >= 0 && !is_shared) {
        int side = player_manager->RS_getPlayer(player)->RS_getObject()->affiliation;

        if (side != object->affiliation && object->affiliation != SIDE_NEUTRAL)
            stats->players[player]->kills++;
    }
}

// Counts an object that has appeared as a target of each player: a shared target counts for all, others only for players of the other side of the war.
void RS_statsOnObjectSpawned(Stats *stats, R3Object *object, L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (!player_manager)
        return;
    for (int i = player_manager->count - 1; i >= 0; i--) {
        if (common && common->flags & L3D_COMMON_IS_SHARED_TARGET) {
            stats->players[i]->shared_targets++;
        } else {
            int side = player_manager->entries[i].player->RS_getObject()->affiliation;

            if ((side == SIDE_REBEL && object->affiliation == SIDE_IMPERIAL) || (side == SIDE_IMPERIAL && object->affiliation == SIDE_REBEL))
                stats->players[i]->targets++;
        }
    }
}

void RS_statsOnLevelStart(Stats *)
{
}

void RS_statsOnNextPart(Stats *)
{
}

// The lives that this player loses are no longer counted.
void RS_statsIgnoreLostLives(Stats *stats, int player)
{
    stats->players[player]->ignores_lost_lives = 1;
}

// How many of his shots have hit, in percent. The numbers behind it go to the pointers that are not 0.
float RS_statsGetHitPercent(Stats *stats, int player, int *shots, int *hits)
{
    if (shots)
        *shots = stats->players[player]->shots + stats->players[player]->secondary_shots;
    if (hits)
        *hits = stats->players[player]->hits;
    if (!stats->players[player]->shots)
        return 100.0f;
    return (float)stats->players[player]->hits / (float)(stats->players[player]->shots + stats->players[player]->secondary_shots) * 100.0f;
}

// How many of the targets he has destroyed, in percent. The numbers behind it go to the pointers that are not 0.
float RS_statsGetKillPercent(Stats *stats, int player, int *targets, int *kills)
{
    if (targets)
        *targets = stats->players[player]->targets;
    if (kills)
        *kills = stats->players[player]->kills;
    if (!stats->players[player]->targets)
        return 100.0f;
    return (float)stats->players[player]->kills / (float)stats->players[player]->targets * 100.0f;
}

// How many of the shared targets are not lost, in percent. The numbers behind it go to the pointers that are not 0.
float RS_statsGetSharedTargetsLeftPercent(Stats *stats, int player, int *shared_targets, int *shared_kills)
{
    if (shared_targets)
        *shared_targets = stats->players[player]->shared_targets;
    if (shared_kills)
        *shared_kills = stats->players[player]->shared_kills;
    if (!stats->players[player]->shared_targets)
        return 100.0f;
    return 100.0f - (float)stats->players[player]->shared_kills / (float)stats->players[player]->shared_targets * 100.0f;
}

// Points for not using the targeting computer: 100 if he never did, less for each time and each second.
float RS_statsGetTargetingScore(Stats *stats, int player, int *targeting_count, float *targeting_time)
{
    float score = 100.0f;
    score -= (float)stats->players[player]->targeting_count * 0.5f;
    score -= stats->players[player]->targeting_time * 1.6666667f;
    if (targeting_count)
        *targeting_count = stats->players[player]->targeting_count;
    if (targeting_time)
        *targeting_time = stats->players[player]->targeting_time;
    if (score < 0.0f)
        score = 0.0f;
    return score;
}

// A script changes how many targets a player has shot down, or how many of those that count for all players are lost.
void RS_statsChangeKills(Stats *stats, unsigned int player, int change, int is_shared)
{
    if (player >= 4)
        return;

    if (is_shared) {
        if ((stats->players[player]->shared_kills += change) < 0)
            stats->players[player]->shared_kills = 0;
    } else {
        if ((stats->players[player]->kills += change) < 0)
            stats->players[player]->kills = 0;
    }
}

// Condition of scripts: whether the player has fired a shot in this frame or the one before.
int RS_statsHasJustShot(Stats *stats, int player)
{
    return (unsigned int)(stats->frame - stats->players[player]->shot_frame) <= 1;
}

// Condition of scripts: whether the player has fired the first shot after a pause, in this frame or the one before.
int RS_statsHasJustShotFirst(Stats *stats, int player)
{
    if ((unsigned int)(stats->frame - stats->players[player]->shot_frame) > 1 || stats->players[player]->shot_kind != SHOT_KIND_FIRST)
        return 0;
    return 1;
}

// Condition of scripts: whether the player has fired a charged shot in this frame or the one before.
int RS_statsHasJustShotCharged(Stats *stats, int player)
{
    if ((unsigned int)(stats->frame - stats->players[player]->shot_frame) > 1 || stats->players[player]->shot_kind != SHOT_KIND_CHARGED)
        return 0;
    return 1;
}

// Condition of scripts: whether the player has fired his secondary weapon in this frame or the one before.
int RS_statsHasJustShotSecondary(Stats *stats, int player)
{
    return (unsigned int)(stats->frame - stats->players[player]->secondary_shot_frame) <= 1;
}

// Condition of scripts: whether the player looks around in his cockpit. It stays true for a while after that, because look_time has a
// second for each frame in which he did.
int RS_statsIsLookingAround(Stats *stats, int player)
{
    return stats->players[player]->look_time >= 0.9f;
}

// Condition of scripts: whether the player has been rolling for half a second.
int RS_statsIsRolling(Stats *stats, int player)
{
    return stats->players[player]->roll_time >= 0.5f;
}

// Condition of scripts: whether the player has been walking for half a second.
int RS_statsIsWalking(Stats *stats, int player)
{
    return stats->players[player]->walk_time >= 0.5f;
}

// Condition of scripts: whether the player has been crouching for half a second.
int RS_statsIsCrouching(Stats *stats, int player)
{
    return stats->players[player]->crouch_time >= 0.5f;
}

// Condition of scripts: whether the player has been rolling for half a second and began while he crouched.
int RS_statsIsRollingFromCrouch(Stats *stats, int player)
{
    return stats->players[player]->roll_time >= 0.5f && stats->players[player]->no_crouch_time < 0.6f;
}

// Condition of scripts: whether the player has had a target locked on for half a second.
int RS_statsHasTargetLock(Stats *stats, int player)
{
    return stats->players[player]->target_lock_time >= 0.5f;
}

// Condition of scripts: whether the player has hit something with his light saber.
int RS_statsHasHitWithSaber(Stats *stats, int player)
{
    return stats->players[player]->has_hit_with_saber;
}

// Condition of scripts: whether the pause screen was open less than half a second ago.
int RS_statsWasJustPaused(Stats *stats)
{
    return stats->players[0]->pause_over_time > 0.0f;
}

// Counts a shot of a player.
void RS_statsAddShot(Stats *stats, int player)
{
    stats->players[player]->shots++;
    stats->players[player]->shot_frame = stats->frame;
}

// Counts a shot of a player with his secondary weapon: a rocket, a bomb or a grenade.
void RS_statsAddSecondaryShot(Stats *stats, int player)
{
    stats->players[player]->secondary_shots++;
    stats->players[player]->secondary_shot_frame = stats->frame;
}

// Remembers what kind of shot a player has fired.
void RS_statsSetCause(Stats *stats, int player, int shot_kind)
{
    stats->players[player]->shot_kind = shot_kind;
}

// Counts a hit of a player.
void RS_statsAddHit(Stats *stats, int player)
{
    stats->players[player]->hits++;
}

// Counts a life that a player has lost, unless that is switched off.
void RS_statsCountLostLife(Stats *stats, int player)
{
    if (!stats->players[player]->ignores_lost_lives)
        stats->players[player]->lives_lost++;
}

// The player is rolling in this frame.
void RS_statsSetRolling(Stats *stats, int player)
{
    stats->players[player]->is_rolling = true;
}

// The player looks around in his cockpit in this frame, which then counts for so many seconds more. The only caller gives 1.
void RS_statsAddLookTime(Stats *stats, int player, float seconds)
{
    stats->players[player]->look_time += seconds;
}

// Remembers what a player does with the triggers for his speed.
void RS_statsSetThrottle(Stats *stats, int player, float throttle)
{
    stats->players[player]->throttle = throttle;
}

// The player is walking in this frame.
void RS_statsSetWalking(Stats *stats, int player)
{
    stats->players[player]->is_walking = true;
}

// The player is crouching in this frame.
void RS_statsSetCrouching(Stats *stats, int player)
{
    stats->players[player]->is_crouching = true;
}

// The player has a target locked on in this frame.
void RS_statsSetTargetLocked(Stats *stats, int player)
{
    stats->players[player]->is_target_locked = true;
}

// The pause screen is over: a script can ask for that for half a second.
void RS_statsOnPauseEnd(Stats *stats)
{
    stats->players[0]->pause_over_time = 0.5f;
}

// The player has hit something with his light saber.
void RS_statsOnSaberHit(Stats *stats, int player)
{
    stats->players[player]->has_hit_with_saber = true;
}

// Counts how often a player has turned on his targeting computer.
void RS_statsCountTargeting(Stats *stats, int player)
{
    stats->players[player]->targeting_count++;
}

// Measures how long a player has looked at his targeting computer.
void RS_statsAddTargetingTime(Stats *stats, int player)
{
    stats->players[player]->targeting_time += frame_seconds;
}

// A script makes an object one of those that count for all players when it is destroyed.
void RS_statsMarkSharedTarget(Stats *, L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common)
        common->flags |= L3D_COMMON_IS_SHARED_TARGET;
}

float RS_statsGetPlayTime(Stats *stats, int player)
{
    return stats->players[player]->play_time;
}

int RS_statsGetLivesLost(Stats *stats, int player)
{
    return stats->players[player]->lives_lost;
}

// Condition of scripts: whether the player has just fired with a full charge.
int RS_statsHasUsedFullCharge(Stats *stats, int player)
{
    return stats->players[player]->full_charge_used;
}

// Condition of scripts: whether the player holds the trigger that slows him down about halfway.
int RS_statsIsBrakingHalf(Stats *stats, int player)
{
    return stats->players[player]->throttle >= -0.8f && stats->players[player]->throttle <= -0.4f;
}

// Condition of scripts: whether the player holds the trigger that slows him down all the way.
int RS_statsIsBrakingFully(Stats *stats, int player)
{
    return stats->players[player]->throttle < -0.9f;
}

// Condition of scripts: whether the player holds the trigger for more speed about halfway.
int RS_statsIsSpeedingUpHalf(Stats *stats, int player)
{
    return stats->players[player]->throttle >= 0.4f && stats->players[player]->throttle <= 0.8f;
}

// Condition of scripts: whether the player holds the trigger for more speed all the way.
int RS_statsIsSpeedingUpFully(Stats *stats, int player)
{
    return stats->players[player]->throttle > 0.9f;
}

// Reads a number that the scripts of a level count.
int RS_statsGetScriptNumber(Stats *stats, int index)
{
    return stats->players[0]->script_numbers[index];
}

// A script sets one of the numbers that it counts.
int RS_statsSetScriptNumber(Stats *stats, int index, int number)
{
    stats->players[0]->script_numbers[index] = number;
    return stats->players[0]->script_numbers[index];
}

// Reads a time that the scripts of a level have measured, in seconds.
float RS_statsGetScriptTime(Stats *stats, int index)
{
    return stats->players[0]->script_times[index];
}

// A script sets one of the times that it measures, in seconds.
void RS_statsSetScriptTime(Stats *stats, int index, float seconds)
{
    stats->players[0]->script_times[index] = seconds;
}

// Whether a flag is set that the scripts of a level use for what the player has done, such as the exercises of the training.
int RS_statsGetScriptFlag(Stats *stats, int flag)
{
    return (stats->players[0]->script_flags >> flag) & 1;
}

// A script sets one of these flags, or clears it.
void RS_statsSetScriptFlag(Stats *stats, int flag, int is_set)
{
    if (is_set)
        stats->players[0]->script_flags |= 1 << flag;
    else
        stats->players[0]->script_flags &= ~(1 << flag);
}

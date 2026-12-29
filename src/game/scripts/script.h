#ifndef SCRIPT_H
#define SCRIPT_H

#include "common.h"
#include "level_data/level_data.h"

// A script is a list of blocks. RS_scriptRun goes through them: where all conditions of a block are true, it runs the commands. The last block
// has neither.

// A condition or a command: what comes behind these two bytes depends on the type. Its size is a multiple of this one.
struct ScriptItem {
    unsigned char type; // see CONDITION_... and COMMAND_...
    unsigned char size; // how many ScriptItems it is long
    u16 id; // of an object, in most of them
};

struct ScriptBlock {
    unsigned char is_on; // 0: it is left out
    unsigned char condition_count;
    unsigned char command_count;
    unsigned char unk_3;
    u16 size; // how many items the conditions and commands take together
    u16 unk_6;
    ScriptItem items[0]; // first the conditions, then the commands

    // The next one stands behind the items; size counts only them.
    ScriptBlock *RS_getNext() { return &((ScriptBlock *)&((ScriptItem *)this)[size])[1]; }
};

// The texts of a command stand behind it. The number for one says how many bytes behind that number itself its text starts. So number has to be
// the member of the command that holds it, not a copy.
template <class T>
inline const char *RS_getScriptText(const void *command, const T &number)
{
    int end = (int)(&number + 1) - (int)command;
    return (const char *)(number + (int)command) + end;
}

// Commands and conditions that more than one function runs. The first two bytes are those of the ScriptItem.

struct SetRestartCommand {
    unsigned char type;
    unsigned char size;
    u16 restart; // the handle of the place's level data
    unsigned char player; // only used by RS_scriptSetPlayerNextRestart
};

// In kind of ChooseRestartCommand.
enum {
    RESTART_ANY = 0, // but not the last one again
    RESTART_NEAREST = 1,
    RESTART_FURTHEST_FROM_OTHERS = 2 // from all other players together
};

struct ChooseRestartCommand {
    unsigned char type;
    unsigned char size;
    unsigned char player;
    unsigned char kind; // see RESTART_...
};

// In action of CraftSelectCommand.
enum {
    CRAFT_SELECT_OFF = 0,
    CRAFT_SELECT_ON = 1,
    CRAFT_SELECT_COLORS_0 = 2, // these three set symbol_colors of the OBJcraftSelectAI
    CRAFT_SELECT_COLORS_2 = 3,
    CRAFT_SELECT_COLORS_1 = 4
};

struct CraftSelectCommand {
    unsigned char type;
    unsigned char size;
    u16 craft_select; // the handle of its level data
    unsigned char action; // see CRAFT_SELECT_...
};

// In smoke of FireRocketCommand: the color of a missile's trail.
enum {
    ROCKET_SMOKE_RED = 1,
    ROCKET_SMOKE_BLUE = 3,
    ROCKET_SMOKE_WHITE = 4 // with any other value it is green
};

struct FireRocketCommand {
    unsigned char type;
    unsigned char size;
    u16 launcher; // the object that fires it, an id for RS_scriptResolveId
    u16 damage;
    unsigned char kind; // when there is no such object: 1: a proton torpedo, 0 and 2: a concussion missile
    unsigned char smoke; // see ROCKET_SMOKE_...
};

extern int last_random_restart; // the number of the restart place that RESTART_ANY has chosen last

struct PlayerSwitchCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused;
    unsigned char is_on; // 1: on
};

struct PlayerValueCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float value;
};

// Whether any player has a certain craft.
struct AnyCraftCondition {
    unsigned char type;
    unsigned char size;
    unsigned char is_other; // 0: has this craft, else: has another one; only used by RS_scriptCondAnyPlayerCraftIs
    unsigned char craft; // see RS_scriptGetPlayerType
};

struct CraftCondition {
    unsigned char type;
    unsigned char size;
    unsigned char player;
    unsigned char craft; // see RS_scriptGetPlayerType
};

// The same with one byte more.
struct CraftIsCondition {
    unsigned char type;
    unsigned char size;
    unsigned char player;
    unsigned char is_other; // 0: has this craft, 1: has another one
    unsigned char craft; // see RS_scriptGetPlayerType
};

struct StayNearCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float distance;
    u16 other_id;
    unsigned char way; // see AIMOVEfreeRoaming::RS_startSpeederBikeChase
};

// Whether the object of the level data was destroyed.
inline bool RS_isDestroyed(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();
    return common ? (common->flags & L3D_COMMON_IS_DESTROYED) != 0 : 0;
}

// The arguments of RS_scriptRun for a script that has to run later.
struct FrameScript {
    const void *script;
    L3Dobject *l3d_obj; // also the sender
    int is_repeated; // 0 or 1
};

struct LateScript {
    const void *script;
    L3Dobject *sender;
    L3Dobject *l3d_obj;
    unsigned char is_repeated; // 0 or 1
};

enum { MAX_FRAME_SCRIPTS = 32, MAX_LATE_SCRIPTS = 128 };

struct R3Object;

// 128 flags, one bit each.
struct LevelFlags {
    int words[4];

    // Whether a flag is set.
    int RS_isSet(unsigned char flag) const
    {
        int word = words[flag >> 5 & 3];
        int mask = 1 << (flag & 31);
        return (word & mask) != 0;
    }

    int RS_isSet(unsigned int flag) const
    {
        int word = words[flag >> 5 & 3];
        int mask = 1 << (flag & 31);
        return (word & mask) != 0;
    }
};

extern "C" {

// What the scripts of a level remember, and other things look at: 128 flags and 128 numbers. RS_levelStart clears both.
extern LevelFlags level_script_flags;
extern int level_counters[128];
// The timers of a level: a bit for each one that is on, and for each one whose time is over. Their times are in script_timers.
extern unsigned long long running_script_timers;
extern unsigned long long finished_script_timers;
extern float lbl_800A2154; // RS_scriptRun sets it to 0 for each block that it runs

extern FrameScript level_scripts[MAX_FRAME_SCRIPTS];
extern unsigned char level_script_count; // how many of them
extern LateScript run_once_scripts[MAX_LATE_SCRIPTS];
extern unsigned char run_once_script_count; // how many of them

// The handles of the objects that an id of a script stands for. Returns how many there are, at most max_count.
int RS_scriptResolveId(int *handles, int max_count, u16 id, const L3Dobject *owner);
// The same, but gives the level data of the objects.
int RS_scriptResolveIdList(L3Dobject **l3d_objects, int max_count, u16 id, const L3Dobject *owner);
// Does that for one handle, from the entry count on, and returns the new count. RS_l3dAddObjectHandles in level_data.h does it for handles.
int RS_l3dAddToList(L3Dobject **l3d_objects, int max_count, int handle, int count);

// Runs a command for all objects that have health. These two are such commands.
struct SetPathSpeedCommand;
struct MatchSpeedCommand;
typedef void (*ScriptObjectFunction)(int handle, const ScriptItem *command, L3Dobject *sender);
void RS_scriptRunForAllObjects(ScriptObjectFunction run, const ScriptItem *command, L3Dobject *sender);
void RS_scriptSetPathSpeed(int handle, const SetPathSpeedCommand *command);
void RS_scriptMatchSpeed(int handle, const MatchSpeedCommand *command, L3Dobject *sender);

int RS_scriptAddLevelScript(const void *script, int is_repeated, L3Dobject *l3d_obj); // remembers a script that has to run every frame
void RS_scriptRunLevelScripts(); // runs them
void RS_scriptForgetAll(); // forgets them, and the next ones too
int RS_scriptAddRunOnceScript(const void *script, unsigned char is_repeated, L3Dobject *l3d_obj, L3Dobject *sender); // remembers a script that has to run once
void RS_scriptRunOnceScripts(); // runs them and forgets them

// Whether numbers, one for each player, compare with other as a condition wants it (COMPARE_...); player: see COMPARE_PLAYER_...
int RS_scriptComparePlayerNumbers(const int *numbers, unsigned int count, int other, int comparison, int player);
int RS_scriptGetPlayerType(int craft); // the PLAYER_TYPE of the craft that a script command names

}

// How the condition of a script compares a number of the level with another one.
enum {
    COMPARE_EQUAL = 0,
    COMPARE_NOT_EQUAL = 1,
    COMPARE_LESS = 2,
    COMPARE_NOT_MORE = 3,
    COMPARE_MORE = 4,
    COMPARE_NOT_LESS = 5
};

// Whether a flag from 128 on is set.
inline int RS_isHighFlagSet(int number)
{
    return level_script_flags.words[number >> 5 & 3] & 1 << (number & 31);
}

// Whose number a condition compares.
enum {
    COMPARE_PLAYER_1 = 0,
    COMPARE_PLAYER_2 = 1, // the first player if there is only one
    COMPARE_ANY_PLAYER = 2,
    COMPARE_ALL_PLAYERS = 3
};

// Whether a flag of the level is set; there is no flag 0.
inline int RS_isLevelFlagSet(unsigned char flag)
{
    int is_set;
    if ((flag & 0x80) || (flag >= 1 && flag <= 127))
        is_set = level_script_flags.RS_isSet(flag);
    else
        is_set = 0;
    return is_set;
}

// The same for a flag that is kept as an int.
inline int RS_isLevelFlagNumberSet(int flag)
{
    int is_set;
    if ((flag & 0x80) || (flag >= 1 && flag <= 127)) {
        int word = level_script_flags.words[flag >> 5 & 3];
        int mask = 1 << (flag & 31);
        is_set = (word & mask) != 0;
    } else
        is_set = 0;
    return is_set;
}

// The same for the number of a flag that a handle gives: only 1 to 127.
inline int RS_isFlagSet(unsigned int number)
{
    if (number - 1 <= 126)
        return level_script_flags.RS_isSet(number);
    return 0;
}

// The player who started the script by flying into an area, or -1.
inline int RS_getAreaPlayer(L3Dobject *area, L3Dobject *sender)
{
    if (!area || !sender)
        return -1;
    int player = -1;
    if ((area->shape == L3D_SHAPE_BOX || area->shape == L3D_SHAPE_ROUND) && sender->object_class == L3D_CLASS_PLAYER_START)
        player = static_cast<L3DplayerStart *>(sender)->player;
    return player;
}

inline int RS_getCounter(int number) { return level_counters[number & 127]; }

// Adds something to the counter that a handle stands for, if it does.
inline void RS_changeCounter(unsigned int handle, int amount)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff || (handle >> 16 & 0xff) != HANDLE_COUNTER)
        return;
    level_counters[number] += amount;
}

// The same for a flag; change: see FLAG_...
inline void RS_changeFlag(unsigned int handle, unsigned int change)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff || (handle >> 16 & 0xff) != HANDLE_FLAG)
        return;
    switch (change) {
    case FLAG_CLEAR:
        level_script_flags.words[number >> 5 & 3] &= ~(1 << (number & 31));
        break;
    case FLAG_SET:
        level_script_flags.words[number >> 5 & 3] |= 1 << (number & 31);
        break;
    case FLAG_TOGGLE:
        level_script_flags.words[number >> 5 & 3] ^= 1 << (number & 31);
        break;
    }
}

struct PlayerNumberCondition;
struct DoorCondition;
struct WaypointDistanceCondition;
struct SeesCondition;
struct HealthCondition;
struct DisabledCondition;
struct LastOrderCondition;
struct HasMedalCondition;
struct MedalCondition;
struct FirstPlayerNumberCondition;
struct AskCondition;
struct CountersCondition;
struct DistanceCondition;
struct TargetLockedCondition;
struct StatCondition;
struct LoadObjectsCommand;
struct ShowMovieCommand;
struct PlayerLineCommand;
struct OnePlayerLineCommand;
struct PlayerLineTimeCommand;
struct OnePlayerLineTimeCommand;
struct PlacePlayerCommand;
struct KillPlayerCommand;
struct WatchObjectCommand;
struct DamageEffectCommand;
struct PlayerDamageEffectCommand;
struct SetAreasCommand;
struct GiveGrenadesCommand;
struct ShakeCommand;
struct DoorCommand;
struct AttackFromPathCommand;
struct FlockToAreaCommand;
struct FollowLineCommand;
struct FollowLineNearPlayerCommand;
struct GoToPlaceCommand;
struct JumpCommand;
struct FollowPlayerCommand;
struct ChangePathCommand;
struct GoToWaypointCommand;
struct SetSideCommand;
struct ChangeHealthCommand;
struct ExplosionCommand;
struct AddTargetsCommand;
struct SpecialActionCommand;
struct BotFollowPlayerCommand;
struct SquadTargetCommand;
struct AttackWaveCommand;
struct AttackWaypointsCommand;
struct WaitOnPathCommand;
struct OrderTargetCommand;
struct EndVersusCommand;
struct FoundUpgradeCommand;
struct SetRadarColorCommand;
struct ShowCommand;
struct SpecialCommand;
struct FollowOwnLineCommand;
struct AttackCommand;
struct JoinFlockCommand;
struct GroupTargetCommand;
struct SetModeCommand;
struct SetTargetsCommand;

extern "C" {

// The conditions that RS_scriptRun does not test itself. area: whose script it is; sender: the object that has caused it, or 0.
int RS_scriptCondAnyPlayerHasCraft(const AnyCraftCondition *condition);
int RS_scriptCondAnyPlayerCraftIs(const AnyCraftCondition *condition);
int RS_scriptCondPlayerHasCraft(const CraftCondition *condition);
int RS_scriptCondPlayerCraftIs(const CraftIsCondition *condition);
int RS_scriptCondPlayerNumber(const PlayerNumberCondition *condition);
int RS_scriptCondDoor(const DoorCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondWaypointDistance(const WaypointDistanceCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondSees(const SeesCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondHealth(const HealthCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondIonDisabled(const DisabledCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondLastOrder(const LastOrderCondition *condition);
int RS_scriptCondHasMedal(const HasMedalCondition *condition);
int RS_scriptCondMedalRequirement(const MedalCondition *condition);
int RS_scriptCondFirstPlayerNumber(const FirstPlayerNumberCondition *condition);
int RS_scriptCondAskObject(const AskCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondCounterCompare(const CountersCondition *condition);
int RS_scriptCondDistance(const DistanceCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptCondTargetLockedByPlayer(const TargetLockedCondition *condition, L3Dobject *area, L3Dobject *sender);
int RS_scriptStatCondition(const StatCondition *condition);
// The commands that it does not run itself. They return 0: a 1 would let the block run again.
int RS_scriptCutsceneEnableSpecialDestruct(const LoadObjectsCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptPlayMovieWithScripts(const ShowMovieCommand *command);
int RS_scriptSetAlignTarget(const PlayerLineCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetPlayerAlignTarget(const OnePlayerLineCommand *command);
int RS_scriptSetAlignTargetWithRadius(const PlayerLineTimeCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetPlayerAlignTargetWithRadius(const OnePlayerLineTimeCommand *command);
int RS_scriptSetNextRestart(const SetRestartCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetPlayerNextRestart(const SetRestartCommand *command);
int RS_scriptChooseRestart(const ChooseRestartCommand *command);
int RS_scriptPlacePlayer(const PlacePlayerCommand *command);
int RS_scriptKillPlayer(const KillPlayerCommand *command);
int RS_scriptSetPlayerCollisions(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetAutoLevel(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetDoubleJump(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetCameraDistance(const PlayerValueCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetCameraFov(const PlayerValueCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetUnusedPlayerValue(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptAddWatchedObject(const WatchObjectCommand *command);
int RS_scriptChangeCraftSelect(const CraftSelectCommand *command);
int RS_scriptSetSparks(const DamageEffectCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetPlayerSparks(const PlayerDamageEffectCommand *command);
int RS_scriptSetFlightAreas(const SetAreasCommand *command);
int RS_scriptEndSpeedUp(const void *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptGiveGrenades(const GiveGrenadesCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptShakeView(const ShakeCommand *command);
int RS_scriptAllowInsideView(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptChangeDoor(const DoorCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptAttackFromPath(const AttackFromPathCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptFlockGoToArea(const FlockToAreaCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptFollowLineNearFirstPlayer(const FollowLineCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptFollowLineNearPlayer(const FollowLineNearPlayerCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptDoAirDrop(const GoToPlaceCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptJump(const JumpCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptFollowPlayer(const FollowPlayerCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptChangePath(const ChangePathCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptGoToNearestWaypoint(const GoToWaypointCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetSide(const SetSideCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptChangeHealth(const ChangeHealthCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptDamageArea(const ExplosionCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetTargetKind(const AddTargetsCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptAiObjectSpecialAction(const SpecialActionCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptBotFollowPlayer(const BotFollowPlayerCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptBotChangeTargets(const SquadTargetCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptChangeAttackWave(const AttackWaveCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptBotSetAttackWaypoints(const AttackWaypointsCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptWaitOnPath(const WaitOnPathCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptAddOrderTarget(const OrderTargetCommand *command);
int RS_scriptEndVersus(const EndVersusCommand *command);
int RS_scriptFireUnfairMissile(const FireRocketCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptCollectTechItem(const FoundUpgradeCommand *command);
int RS_scriptSetRadarColor(const SetRadarColorCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptShowObjects(const ShowCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptRunUserEvent(const SpecialCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptFollowOwnLine(const FollowOwnLineCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptStartAttack(const AttackCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptStartEscort(const StayNearCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptStartSpeederBikeChase(const StayNearCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptJoinFlock(const JoinFlockCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptGroupAlsoTarget(const GroupTargetCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetAiMode(const SetModeCommand *command, L3Dobject *area, L3Dobject *sender);
int RS_scriptSetTargets(const SetTargetsCommand *command, L3Dobject *area, L3Dobject *sender);

// These do the work of a command.
void RS_scriptRestartPlayer(int player, int place);
void RS_scriptSetCameraHeight(int player, float unk_f1);
void RS_scriptMoveCameraHeight(int player, float unk_f1, float unk_f2);
void RS_scriptSetCameraShot(int player, int is_on);
void RS_scriptFireLaserAt(R3Object *object, int unk_r4);
void RS_fxSpaceStuffSetStrength(int view, float strength); // fades the particles of space of a view, or of all views with -1, to that strength; makes them if need be
void RS_fondorShieldStationSetSparks(L3Dobject *l3d_obj, int is_on); // tells a shield station over Fondor
void RS_fxTriggerCPunch(L3Dobject *l3d_obj, int is_triggered); // starts the effect that the level data describes. is_triggered: by a script
}

#endif

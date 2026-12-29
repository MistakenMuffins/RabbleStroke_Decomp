#include "characters/character.h"
#include "globals.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "levels/level_numbers.h"
#include "math/angle.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "scripts/script.h"

struct PlayerNumberCondition {
    unsigned char type;
    unsigned char size;
    unsigned char number; // 0: shots of the secondary weapon, 1: lives, 2: orders with the command cross
    unsigned char player; // see COMPARE_PLAYER_...
    int value;
    unsigned char comparison; // see COMPARE_...
};

struct DoorCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char unk_4;
    unsigned char state; // 0: open, 1: closed, 2: opening, 3: closing, 4: locked
};

struct DoorCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char action; // 0: open, 1: close, 2: lock, 3: unlock
};

struct AttackFromPathCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 target_id; // may stand for up to 20 objects, or for none
};

struct FlockToAreaCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 area; // the handle of its level data, or 0
};

struct JoinFlockCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 other_id;
};

struct SetTargetsCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 target_id; // may stand for up to 20 objects
};

struct AttackCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 target_id; // may stand for up to 20 objects
    unsigned char player_choice; // see AIMOVEfreeRoaming
};

struct FollowOwnLineCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 line; // the handle of its level data
};

struct FollowLineCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    int distance; // where on the line it starts
    u16 line; // the handle of its level data
};

struct FollowLineNearPlayerCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    int distance; // how far ahead of the player it stays; below 0: behind him
    u16 line; // the handle of its level data
    unsigned char player;
};

struct GoToPlaceCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float x; // the place, seen from the other object
    float y;
    float z;
    float distance; // how near it has to get
    u16 other_id;
};

struct JumpCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float gravity; // 0: the usual one
    u16 place; // the handle of its level data
};

struct FollowPlayerCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 player_id;
    unsigned char unk_6; // see AIMOVEfreeRoaming::RS_setAttackWay
};

struct ChangePathCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 line; // the handle of its level data
};

struct GoToWaypointCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char unk_4;
    unsigned char kind; // 1: to attack, 2: to leave the fight, 3: one with the flag 0x4; else none
    unsigned char other_kind; // the same
};

struct WaypointDistanceCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned int distance;
    u16 waypoint;
};

struct SeesCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 other_id;
    unsigned char is_seen; // 0: it must not see it
};

struct DistanceCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float distance;
    u16 other_id;
    unsigned char is_near; // 0: they have to be further apart, or gone
};

struct SetSideCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char side; // see L3D_SIDE_...
};

struct HealthCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char kind; // 0: health, at least so much, 1: less; 2 and 3: the same with ion weapons
    unsigned char percent;
};

// In change of the command.
enum { CHANGE_DAMAGE = 0, CHANGE_HEAL = 1, CHANGE_ION_DAMAGE = 2, CHANGE_ION_HEAL = 3 };

struct ChangeHealthCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 amount;
    unsigned char change; // see CHANGE_...
    unsigned char is_new_value; // amount is what they have afterwards, not the difference
    unsigned char is_percent; // amount is a part of the most that they can have
};

struct ExplosionCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    float radius;
    float height; // so far up and down
    int damage;
    unsigned char is_even; // 0: the damage falls with the distance
    unsigned char hits_players; // 1: also players and their wingmen
};

struct AddTargetsCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id; // of whoever gets them; or a list
    unsigned char kind; // which targets, 1 to 9
};

struct GroupTargetCommand {
    unsigned char type;
    unsigned char size;
    u16 target_id;
    u16 group_id;
};

struct DisabledCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char is_disabled; // 0: it has to work, or be gone
    unsigned char counts_destroyed; // 1: it is also enough that the object was destroyed
};

struct SpecialActionCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char action; // 0: a walker attacks by itself, 1: it does not; 2: hovers where it is; 3 and 4: set flags
};

struct BotFollowPlayerCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 player_id; // 0: no certain one
    signed char place; // where the command goes on the bot's list: see BOT_COMMAND_...
    unsigned char order; // see BOT_ORDER_...
    signed char is_once;
};

struct SquadTargetCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    int priority;
    u16 target_id;
    signed char place; // where the command goes on the bot's list: see BOT_COMMAND_...
    unsigned char action; // see BOT_TARGETS_...
    signed char is_once;
};

// The command in the script.
struct AttackWaveCommand {
    unsigned char type;
    unsigned char item_size;
    u16 wave; // the handle of a spawner, or the wave's number
    int size; // these: see AttackWave; -1: stays as it is
    int max_losses;
    int max_time; // in seconds
};

// Whether two numbers compare as a condition wants it (COMPARE_...).
static inline int RS_compare(int value, int comparison, int other)
{
    switch (comparison) {
    case COMPARE_EQUAL:
        return value == other;
    case COMPARE_NOT_EQUAL:
        return value != other;
    case COMPARE_LESS:
        return value < other;
    case COMPARE_NOT_MORE:
        return value <= other;
    case COMPARE_MORE:
        return value > other;
    case COMPARE_NOT_LESS:
        return value >= other;
    }
    return 0;
}

// Whether a number of one player, of any or of all players compares with another one as a script condition wants it.
int RS_scriptComparePlayerNumbers(const int *numbers, unsigned int count, int other, int comparison, int player)
{
    switch (player) {
    case COMPARE_PLAYER_1:
        return RS_compare(numbers[0], comparison, other);
    case COMPARE_PLAYER_2:
        return RS_compare(count <= 1 ? numbers[0] : numbers[1], comparison, other);
    case COMPARE_ANY_PLAYER: {
        for (unsigned int i = 0; i < count; i++) {
            if (RS_compare(numbers[i], comparison, other))
                return 1;
        }
        return 0;
    }
    case COMPARE_ALL_PLAYERS: {
        for (unsigned int i = 0; i < count; i++) {
            if (!RS_compare(numbers[i], comparison, other))
                return 0;
        }
        return 1;
    }
    }
    return 0;
}

// Script condition: compares the lives of the players, the shots of their secondary weapons or the orders that they can still give.
int RS_scriptCondPlayerNumber(const PlayerNumberCondition *condition)
{
    int numbers[2];
    unsigned int count;
    switch (condition->number) {
    case 0:
        for (count = 0; count < player_manager->RS_getCount(); count++)
            numbers[count] = RS_livesCountSecondaryShots(&player_lives, count);
        break;
    case 1:
        for (count = 0; count < player_manager->RS_getCount(); count++)
            numbers[count] = RS_livesGet(&player_lives, count);
        break;
    case 2:
        for (count = 0; count < player_manager->RS_getCount(); count++)
            numbers[count] = RS_commandCrossesGetWeaponCount(&command_cross_switch, count);
        break;
    default:
        return 0;
    }
    return RS_scriptComparePlayerNumbers(numbers, count, condition->value, condition->comparison, condition->player);
}

// Script condition: whether a door is open, closed, opening, closing or locked.
int RS_scriptCondDoor(const DoorCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, owner) == 1) {
        int handle;
        R3Object *object;
        OBJdoor *door;
        float openness;
        int is_locked;
        int is_closing;
        if (RS_scriptResolveId(&handle, 1, condition->object_id, owner) != 1 || !(object = RS_handleToObject(handle))
            || !(door = dynamic_cast<OBJdoor *>(object))) {
            openness = RS_l3dDoorIsClosed(static_cast<L3Ddoor *>(l3d_obj)) ? 0.0f : 1.0f;
            is_locked = RS_l3dDoorIsLocked(static_cast<L3Ddoor *>(l3d_obj));
            is_closing = 0;
        } else {
            openness = door->openness;
            is_locked = door->is_locked ? 1 : 0;
            is_closing = door->state == DOOR_CLOSING;
        }
        switch (condition->state) {
        case 0:
            return openness >= 1.0f;
        case 1:
            return openness <= 0.0f;
        case 2:
            return openness > 0.0f && openness < 1.0f && !is_closing;
        case 3:
            return openness > 0.0f && openness < 1.0f && is_closing;
        case 4:
            return is_locked;
        }
    }
    return 0;
}

// Script command: opens, closes, locks or unlocks a door.
int RS_scriptChangeDoor(const DoorCommand *command, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, command->object_id, owner) == 1) {
        int handle;
        R3Object *object;
        OBJdoor *door;
        if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1 || !(object = RS_handleToObject(handle))
            || !(door = dynamic_cast<OBJdoor *>(object))) {
            switch (command->action) {
            case 0:
                RS_l3dDoorOpen(static_cast<L3Ddoor *>(l3d_obj));
                break;
            case 1:
                RS_l3dDoorClose(static_cast<L3Ddoor *>(l3d_obj));
                break;
            case 2:
                RS_l3dDoorSetLocked(static_cast<L3Ddoor *>(l3d_obj), 1);
                break;
            case 3:
                RS_l3dDoorSetLocked(static_cast<L3Ddoor *>(l3d_obj), 0);
                break;
            }
        } else {
            switch (command->action) {
            case 0:
                door->RS_open();
                break;
            case 1:
                door->RS_close();
                break;
            case 2:
                RS_doorSetLocked(door, 1);
                break;
            case 3:
                RS_doorSetLocked(door, 0);
                break;
            }
        }
    }
    return 0;
}

// Script command: lets an object attack these other objects and nothing else, from its path if it follows one; without any a flock goes back to its path.
int RS_scriptAttackFromPath(const AttackFromPathCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            int targets[20];
            int count = RS_scriptResolveId(targets, 20, command->target_id, 0);
            if (count <= 0) {
                OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
                if (flock) {
                    RS_flockReturnToPath(flock);
                    L3Dobject *l3d_obj;
                    RS_scriptResolveIdList(&l3d_obj, 1, command->object_id, owner); // nothing is done with it
                }
            } else {
                for (int i = 0; i < count; i++)
                    move->RS_setTargetObject(i != 0, targets[i]);
                if (move->free_roaming)
                    move->free_roaming->RS_startAttack();
            }
        }
    }
    return 0;
}

// Script command: lets a flock go to a place in an area.
int RS_scriptFlockGoToArea(const FlockToAreaCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (!flock)
        return 0;
    if (command->area)
        RS_flockGoToArea(flock, RS_l3dFromHandle(command->area));
    return 0;
}

// Script command: a flock joins another one, and is gone then.
int RS_scriptJoinFlock(const JoinFlockCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    OBJflock *flock = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
    if (flock) {
        if (RS_scriptResolveId(&handle, 1, command->other_id, owner) != 1)
            return 0;
        OBJflock *other = dynamic_cast<OBJflock *>(RS_handleResolve(handle));
        if (!other)
            return 0;
        RS_flockMergeInto(flock, other);
    }
    return 0;
}

// Script command: lets an object chase another one, usually a player, like a speeder bike.
int RS_scriptStartSpeederBikeChase(const StayNearCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            int other;
            if (RS_scriptResolveId(&other, 1, command->other_id, 0) > 0) {
                if (!move->free_roaming)
                    RS_aiMoveWake(move, 1);
                else
                    move->control = 1;
                if (move->free_roaming)
                    move->free_roaming->RS_startSpeederBikeChase(other, command->way, command->distance);
            }
        }
    }
    return 0;
}

// Script command: lets an object stay next to another one.
int RS_scriptStartEscort(const StayNearCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            int other;
            if (RS_scriptResolveId(&other, 1, command->other_id, 0) > 0) {
                if (!move->free_roaming)
                    RS_aiMoveWake(move, 1);
                else
                    move->control = 1;
                if (move->free_roaming)
                    move->free_roaming->RS_startEscort(other, command->way, command->distance);
            }
        }
    }
    return 0;
}

// Script command: lets an object attack these other objects and nothing else.
int RS_scriptSetTargets(const SetTargetsCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            int targets[20];
            int count = RS_scriptResolveId(targets, 20, command->target_id, 0);
            if (count > 0) {
                if (!move->free_roaming)
                    RS_aiMoveWake(move, 1);
                else
                    move->control = 1;
                for (int i = 0; i < count; i++)
                    move->RS_setTargetObject(i != 0, targets[i]);
                if (move->free_roaming)
                    move->free_roaming->RS_startAttack();
            }
        }
    }
    return 0;
}

// Script command: like RS_scriptSetTargets, and says which of the players it attacks.
int RS_scriptStartAttack(const AttackCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            int targets[20];
            int count = RS_scriptResolveId(targets, 20, command->target_id, 0);
            if (count > 0) {
                if (!move->free_roaming)
                    RS_aiMoveWake(move, 1);
                else
                    move->control = 1;
                for (int i = 0; i < count; i++)
                    move->RS_setTargetObject(i != 0, targets[i]);
                if (move->free_roaming) {
                    move->free_roaming->RS_startAttack();
                    move->free_roaming->RS_setPlayerChoice(command->player_choice);
                }
            }
        }
    }
    return 0;
}

// Script command: lets an object go along a line of its own; a flock goes back to its path.
int RS_scriptFollowOwnLine(const FollowOwnLineCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        L3Dline *l3d_line = RS_l3dLineFromHandle(command->line);
        if (l3d_line && move->l3d_obj->RS_getLinePart()) {
            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            else
                move->control = 1;
            if (move->free_roaming)
                move->free_roaming->RS_startFollowLine(l3d_line);
        }
    }
    return 0;
}

// Script command: lets an object go along a line of its own.
int RS_scriptFollowLineNearFirstPlayer(const FollowLineCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        L3Dline *l3d_line = RS_l3dLineFromHandle(command->line);
        if (l3d_line && move->l3d_obj->RS_getLinePart()) {
            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            else
                move->control = 1;
            if (move->free_roaming)
                move->free_roaming->RS_roamStartFollowLineNearPlayer(l3d_line, command->distance, 0);
        }
    }
    return 0;
}

// Script command: lets an object go along a line of its own and stay near a player.
int RS_scriptFollowLineNearPlayer(const FollowLineNearPlayerCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        L3Dline *l3d_line = RS_l3dLineFromHandle(command->line);
        if (l3d_line && move->l3d_obj->RS_getLinePart()) {
            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            else
                move->control = 1;
            if (move->free_roaming)
                move->free_roaming->RS_roamStartFollowLineNearPlayer(l3d_line, command->distance, command->player);
        }
    }
    return 0;
}

// Script command: lets an object go to a place next to another object.
int RS_scriptDoAirDrop(const GoToPlaceCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        if (RS_scriptResolveId(&handle, 1, command->other_id, owner) == 1) {
            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            else
                move->control = 1;
            if (move->free_roaming)
                move->free_roaming->RS_startAirDrop(handle, command->x, command->y, command->z, command->distance);
        }
    }
    return 0;
}

// Script command: lets an object, a tauntaun, jump to a place of the level data.
int RS_scriptJump(const JumpCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        L3Dobject *place = RS_l3dFromHandle(command->place);
        if (place)
            move->RS_jumpToPlace(&place->position, command->gravity);
    }
    return 0;
}

// Script command: makes an object the companion of a player, or of whoever else player_id stands for.
int RS_scriptFollowPlayer(const FollowPlayerCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move) {
            int player_handle;
            if (RS_scriptResolveId(&player_handle, 1, command->player_id, 0) <= 0)
                player_handle = -1;
            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            else
                move->control = 1;
            if (move->free_roaming)
                move->free_roaming->RS_startFollowPlayer(player_handle, command->unk_6);
        }
    }
    return 0;
}

// Script command: lets an object follow another line as its path.
int RS_scriptChangePath(const ChangePathCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    AI *ai = dynamic_cast<AI *>(RS_handleResolve(handle));
    if (ai) {
        L3Dline *l3d_line = RS_l3dLineFromHandle(command->line);
        if (l3d_line) {
            L3DlinePart *part = ai->l3d_obj->RS_getLinePart();
            if (part) {
                L3DspeedPart *speed_part = ai->l3d_obj->RS_getSpeedPart();
                float speed = speed_part ? speed_part->speed : 30.0f;
                AIMOVE *move = dynamic_cast<AIMOVE *>(ai);
                if (move && move->path)
                    RS_pathSetLine(move->path, l3d_line, speed, part->start, part->line_start, part->unk_14, 75.0f, 1.0f);
            }
        }
    }
    return 0;
}

// Script command: lets an object go to the nearest waypoint of a kind.
int RS_scriptGoToNearestWaypoint(const GoToWaypointCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    int flags = 0;
    for (int i = 0; i < 2; i++) {
        switch (i == 0 ? command->kind : command->other_kind) {
        case 1:
            flags |= WAYPOINT_OFFENSE;
            break;
        case 2:
            flags |= WAYPOINT_DEFENCE;
            break;
        case 3:
            flags |= WAYPOINT_THIRD_KIND;
            break;
        }
    }

    AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
    if (move) {
        if (!move->free_roaming)
            RS_aiMoveWake(move, 1);
        else
            move->control = 1;
        if (move->free_roaming)
            move->free_roaming->RS_goToNearestWaypoint(flags);
    }
    return 0;
}

// Script condition: whether an object is near a waypoint.
int RS_scriptCondWaypointDistance(const WaypointDistanceCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, owner) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(object);
        float distance;
        if (move && move->free_roaming)
            distance = move->free_roaming->RS_waypointDistance(condition->waypoint);
        else
            distance = RS_waypointDistance(&object->transform.position, condition->waypoint);
        return distance < condition->distance;
    }
    return 0;
}

// Script condition: whether an object sees another one, or does not. How far it sees is in the level data.
int RS_scriptCondSees(const SeesCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_obj;
    int handle;
    R3Object *object;
    R3Object *other;
    if (RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, owner) != 1 || (handle = RS_recordObjectIterFirst(l3d_obj, 0)) == -1
        || !(object = RS_handleToObject(handle)) || RS_scriptResolveId(&handle, 1, condition->other_id, owner) != 1
        || !(other = RS_handleToObject(handle)))
        return condition->is_seen == 0;

    float angle;
    float range;
    L3DtargetPart *part = l3d_obj->RS_getTargetPart();
    if (part) {
        range = part->range;
        angle = part->angle;
    } else {
        L3DtargetPart *view_part = l3d_obj->RS_getViewPart();
        if (!view_part)
            return condition->is_seen == 0;
        range = view_part->range;
        angle = view_part->angle;
    }

    Vec3 way;
    object->transform.RS_getWayTo(way, other->transform.position);
    float value = RS_vec3Normalize(&way); // the distance
    if (value <= 0.0f || value >= range)
        return condition->is_seen == 0;
    value = object->transform.rotation[2].RS_dot(way); // the cosine of the angle
    if (value < cosf(RS_toRadians(angle)))
        return condition->is_seen == 0;
    return condition->is_seen ? 1 : 0;
}

// Script condition: whether two objects are near each other, or are not.
int RS_scriptCondDistance(const DistanceCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    R3Object *object;
    R3Object *other;
    if (RS_scriptResolveId(&handle, 1, condition->object_id, owner) != 1 || !(object = RS_handleToObject(handle))
        || RS_scriptResolveId(&handle, 1, condition->other_id, owner) != 1 || !(other = RS_handleToObject(handle)))
        return condition->is_near == 0;

    AI *ai = dynamic_cast<AI *>(object);
    if (ai && ai->is_object_destroyed)
        return condition->is_near == 0;

    Vec3 way;
    object->transform.RS_getWayTo(way, other->transform.position);
    if (!(RS_vec3Length(&way) <= condition->distance))
        return condition->is_near == 0;
    return condition->is_near ? 1 : 0;
}

// Script command: puts objects on another side, also those that are made later.
int RS_scriptSetSide(const SetSideCommand *command, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
    for (int i = 0; i < count; i++) {
        L3DaiModePart *part = l3d_objects[i]->RS_getAiModePart();
        if (part) {
            switch (command->side) {
            case L3D_SIDE_IMPERIAL:
                part->side = L3D_SIDE_IMPERIAL;
                break;
            case L3D_SIDE_REBEL:
                part->side = L3D_SIDE_REBEL;
                break;
            case L3D_SIDE_NEUTRAL:
                part->side = L3D_SIDE_NEUTRAL;
                break;
            case L3D_SIDE_TEAM_1:
                part->side = L3D_SIDE_TEAM_1;
                break;
            case L3D_SIDE_TEAM_2:
                part->side = L3D_SIDE_TEAM_2;
                break;
            case L3D_SIDE_TEAM_3:
                part->side = L3D_SIDE_TEAM_3;
                break;
            case L3D_SIDE_TEAM_4:
                part->side = L3D_SIDE_TEAM_4;
                break;
            case L3D_SIDE_8:
                part->side = L3D_SIDE_8;
                break;
            default:
                part->side = L3D_SIDE_NEUTRAL;
                break;
            }
        }
        RecordObjectIterator iterator;
        R3Object *object;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1 && (object = RS_handleToObject(handle));
             handle = RS_recordObjectIterNext(&iterator)) {
            switch (command->side) {
            case L3D_SIDE_IMPERIAL:
                RS_objectChangeSide(handle, SIDE_IMPERIAL);
                break;
            case L3D_SIDE_REBEL:
                RS_objectChangeSide(handle, SIDE_REBEL);
                break;
            case L3D_SIDE_NEUTRAL:
                RS_objectChangeSide(handle, SIDE_NEUTRAL);
                break;
            case L3D_SIDE_TEAM_1:
                RS_objectChangeSide(handle, SIDE_TEAM_1);
                RS_objectSetAiMode(object, 8);
                break;
            case L3D_SIDE_TEAM_2:
                RS_objectChangeSide(handle, SIDE_TEAM_2);
                RS_objectSetAiMode(object, 9);
                break;
            case L3D_SIDE_TEAM_3:
                RS_objectChangeSide(handle, SIDE_TEAM_3);
                RS_objectSetAiMode(object, 10);
                break;
            case L3D_SIDE_TEAM_4:
                RS_objectChangeSide(handle, SIDE_TEAM_4);
                RS_objectSetAiMode(object, 11);
                break;
            case L3D_SIDE_8:
                RS_objectChangeSide(handle, SIDE_8);
                RS_objectSetAiMode(object, 12);
                break;
            default:
                RS_objectChangeSide(handle, SIDE_NEUTRAL);
                break;
            }
        }
    }
    return 0;
}

// How much of its health an object still has, 0 to 1.
static inline float RS_getHealthShare(R3Object *object)
{
    if (object->max_health > 0)
        return (float)object->health / (float)object->max_health;
    return 1.0f;
}

static inline float RS_getIonShare(R3Object *object)
{
    if (object->max_ion_health > 0)
        return (float)object->ion_health / (float)object->max_ion_health;
    return 1.0f;
}

// Script condition: whether the health of an object, or what it stands of ion weapons, is below a share in percent, or is not.
int RS_scriptCondHealth(const HealthCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    int is_below;
    int is_ion;
    switch (condition->kind) {
    default:
        is_below = 0;
        is_ion = 0;
        break;
    case 1:
        is_below = 1;
        is_ion = 0;
        break;
    case 2:
        is_below = 0;
        is_ion = 1;
        break;
    case 3:
        is_below = 1;
        is_ion = 1;
        break;
    }

    L3Dobject *l3d_obj;
    if (!RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, owner))
        return 0;
    int percent;
    R3Object *object;
    int handle = RS_recordObjectIterFirst(l3d_obj, 0);
    if (handle != -1 && (object = RS_handleToObject(handle))) {
        float share;
        if (!is_ion)
            share = RS_getHealthShare(object);
        else
            share = RS_getIonShare(object);
        percent = (int)(share * 100.0f);
    } else {
        percent = !RS_isDestroyed(l3d_obj); // an object that is not made yet has all of its health
        if (is_below)
            return percent > 0 ? 0 : 1;
        return percent > 0 ? 1 : 0;
    }
    if (is_below == 0)
        return percent >= condition->percent;
    else
        return percent < condition->percent;
}

// Script command: takes health from objects or gives it back, or how much they stand of ion weapons.
int RS_scriptChangeHealth(const ChangeHealthCommand *command, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
    for (int i = 0; i < count; i++) {
        RecordObjectIterator iterator;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                int amount;
                if (command->change <= CHANGE_HEAL) {
                    if (command->is_percent) {
                        int most = object->max_health;
                        amount = most * command->amount / 100;
                    } else
                        amount = command->amount;
                } else {
                    if (command->is_percent) {
                        int most = object->max_ion_health;
                        amount = most * command->amount / 100;
                    } else
                        amount = command->amount;
                }
                if (command->change == CHANGE_DAMAGE) {
                    if (command->is_new_value)
                        amount = object->health - amount;
                    if (amount > 0)
                        RS_objectDamageByHandle(handle, amount, -1, 0);
                } else if (command->change == CHANGE_HEAL) {
                    if (command->is_new_value)
                        amount -= object->health;
                    if (amount > 0)
                        RS_objectChangeHealth(object, amount, 0);
                } else if (command->change == CHANGE_ION_DAMAGE) {
                    if (command->is_new_value)
                        amount = object->ion_health - amount;
                    if (amount > 0)
                        RS_objectDamageByHandle(handle, amount, -1, 1);
                } else if (command->change == CHANGE_ION_HEAL) {
                    if (command->is_new_value)
                        amount -= object->health; // BUG (probably): this should be ion_health
                    if (amount > 0)
                        RS_objectChangeHealth(object, amount, 1);
                }
            }
        }
    }
    return 0;
}

// Script command: an explosion at the place of an object, that only does damage.
int RS_scriptDamageArea(const ExplosionCommand *command, L3Dobject *area, L3Dobject *owner)
{
    // In part 1 of the first level on Ralltiir nothing withstands the explosion.
    int part;
    int destroys_all = 0;
    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_L_03_RALLTIIR)
        destroys_all = part == 1;

    L3Dobject *l3d_obj;
    if (RS_scriptResolveIdList(&l3d_obj, 1, command->object_id, owner) > 0) {
        RecordObjectIterator iterator;
        const Vec3 *place;
        R3Object *object;
        int handle = RS_recordObjectIterFirst(l3d_obj, &iterator);
        if (handle != -1 && (object = RS_handleToObject(handle)))
            place = &object->transform.position;
        else
            place = &l3d_obj->position;
        if (destroys_all)
            RS_damageArea(place, command->radius, command->height, -1, command->hits_players == 1, command->is_even == 0, handle, 0, -1);
        else
            RS_damageArea(place, command->radius, command->height, command->damage, command->hits_players == 1, command->is_even == 0, handle, 0, -1);
    }
    return 0;
}

// Script command: adds a kind of target to those that the AIs of some objects attack.
int RS_scriptSetTargetKind(const AddTargetsCommand *command, L3Dobject *, L3Dobject *sender)
{
    int kind;
    switch (command->kind) {
    case 1:
        kind = 1;
        break;
    case 2:
        kind = 2;
        break;
    case 3:
        kind = 3;
        break;
    case 4:
        kind = 4;
        break;
    case 5:
        kind = 5;
        break;
    case 6:
        kind = 6;
        break;
    case 7:
        kind = 7;
        break;
    case 8:
        kind = 8;
        break;
    case 9:
        kind = 9;
        break;
    default:
        kind = 0;
        break;
    }

    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, sender);
    for (int i = 0; i < count; i++) {
        RecordObjectIterator position;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &position); handle != -1; handle = RS_recordObjectIterNext(&position)) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                AI *ai = dynamic_cast<AI *>(object);
                if (ai)
                    ai->RS_setTargetKind(0, kind);
            }
        }
    }
    return 0;
}

// Script command: lets all objects made from some level data attack one more object.
int RS_scriptGroupAlsoTarget(const GroupTargetCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int target;
    if (RS_scriptResolveId(&target, 1, command->target_id, 0) > 0) {
        L3Dobject *l3d_objects[20];
        int count = RS_scriptResolveIdList(l3d_objects, 20, command->group_id, owner);
        for (int i = 0; i < count; i++) {
            RecordObjectIterator iterator;
            for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
                R3Object *object = RS_handleToObject(handle);
                if (object) {
                    AI *ai = dynamic_cast<AI *>(object);
                    if (ai)
                        ai->RS_setTargetObject(1, target);
                }
            }
        }
    }
    return 0;
}

// Script condition: whether an ion weapon has switched off an object, or has not.
int RS_scriptCondIonDisabled(const DisabledCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    L3Dobject *l3d_obj;
    if (!RS_scriptResolveIdList(&l3d_obj, 1, condition->object_id, owner))
        return condition->is_disabled == 0;
    if (condition->counts_destroyed == 1 && RS_isDestroyed(l3d_obj))
        return condition->is_disabled == 1;

    int handle = RS_recordObjectIterFirst(l3d_obj, 0);
    if (handle != -1) {
        R3Object *object = RS_handleToObject(handle);
        if (object && (object->object_flags & OBJECT_ION_DISABLED))
            return condition->is_disabled == 1;
    }
    return condition->is_disabled == 0;
}

// Script command: special things that only some objects can do.
int RS_scriptAiObjectSpecialAction(const SpecialActionCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        switch (command->action) {
        case 0:
        case 1: {
            AIMOVEwalker *walker = dynamic_cast<AIMOVEwalker *>(object);
            if (walker)
                walker->RS_setAttacking(command->action == 0);
            break;
        }
        case 2: {
            AIMOVE *move = dynamic_cast<AIMOVE *>(object);
            if (move) {
            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            else
                move->control = 1;
            if (move->free_roaming)
                if (move->free_roaming)
                    move->free_roaming->RS_startHover();
            }
            break;
        }
        case 3: {
            AIMOVE *move = dynamic_cast<AIMOVE *>(object);
            if (move) {
                NearbyEntry *nearby = move->RS_getNearby();
                if (nearby)
                    nearby->touch_flags |= NEARBY_STAYS;
            }
            break;
        }
        case 4: {
            AI *ai = dynamic_cast<AI *>(object);
            if (ai)
                RS_aiSetFlags(ai, 2);
            break;
        }
        }
    }
    return 0;
}

// Script command: lets a bot follow a player.
int RS_scriptBotFollowPlayer(const BotFollowPlayerCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move && move->bot) {
            int player_handle;
            if (!command->player_id || !RS_scriptResolveId(&player_handle, 1, command->player_id, 0))
                player_handle = -1;
            RS_botAddFollowPlayerCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once,
                RS_playerIndexFromHandle(&ai_shared, player_handle), command->order);
        }
    }
    return 0;
}

// Script command: changes whether the squad of a bot attacks an object.
int RS_scriptBotChangeTargets(const SquadTargetCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move && move->bot) {
            int target;
            if (RS_scriptResolveId(&target, 1, command->target_id, owner) == 1)
                RS_botAddTargetObjectCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->action, target,
                                             command->priority);
        }
    }
    return 0;
}

// A command of the level's scripts: says how an attack wave works, by its number or by its spawner. Makes the wave if there is none yet.
int RS_scriptChangeAttackWave(const AttackWaveCommand *command, L3Dobject *area, L3Dobject *sender)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(command->wave);
    if (l3d_obj && l3d_obj->object_class == L3D_CLASS_SPAWNER) {
        L3Dspawner *spawner = (L3Dspawner *)l3d_obj;
        AttackWave *wave = RS_attackWaveFind(spawner);
        if (!wave)
            wave = RS_attackWaveCreate(spawner);
        if (wave)
            RS_attackWaveChange(wave, command->size, command->max_losses, command->max_time);
    } else
        RS_attackWaveChange(RS_attackWaveFromNumber(command->wave), command->size, command->max_losses, command->max_time);
    return 0;
}

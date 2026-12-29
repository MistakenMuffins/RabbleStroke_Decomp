#include "player/player.h"
#include "scripts/script.h"

struct PlacePlayerCommand {
    unsigned char type;
    unsigned char size;
    u16 place; // the handle of its level data
    unsigned char player;
    unsigned char craft; // see RS_scriptGetPlayerType
};

struct KillPlayerCommand {
    unsigned char type;
    unsigned char size;
    unsigned char player;
    unsigned char how; // 0 to 2
};

// Script command: puts a player to another place. If he does not have the craft that the command names, he gets it.
int RS_scriptPlacePlayer(const PlacePlayerCommand *command)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(command->place);
    if (l3d_obj) {
        Transform place;
        RS_l3dGetTransform(&place, l3d_obj);
        PLAYER *player = player_manager->RS_getPlayer(command->player);
        if (player && player->RS_getType() == RS_scriptGetPlayerType(command->craft))
            RS_playerManagerMovePlayer(player_manager, command->player, &place, 1, 1);
        else
            RS_playerManagerSwapCraft(player_manager, command->player, RS_scriptGetPlayerType(command->craft), &place, 0);
    }
    return 0;
}

// Script command: destroys the craft of a player.
int RS_scriptKillPlayer(const KillPlayerCommand *command)
{
    PLAYER *player = player_manager->RS_getPlayer(command->player);
    switch (command->how) {
    case 0:
        player->RS_playerHandleMessage(0, 3, 1);
        break;
    case 2:
        player->RS_playerHandleMessage(0, 3, 4);
        break;
    case 1:
        player->RS_playerHandleMessage(0, 3, 2);
        break;
    }
    return 0;
}

static inline void RS_setHasCollision(int player, int is_on)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info)
        info->has_no_collision = !is_on;
}

// Script command: sets whether the player can hit things: the one who flew into the area, or all.
int RS_scriptSetPlayerCollisions(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setHasCollision(player, command->is_on == 1);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setHasCollision(i, command->is_on == 1);
    }
    return 0;
}

static inline void RS_setHasAutoLevel(int player, int is_on)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info)
        info->no_auto_level = !is_on;
}

// Script command: sets whether a certain button of his ship works, for the player who flew into the area, or for all.
int RS_scriptSetAutoLevel(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setHasAutoLevel(player, command->is_on == 1);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setHasAutoLevel(i, command->is_on == 1);
    }
    return 0;
}

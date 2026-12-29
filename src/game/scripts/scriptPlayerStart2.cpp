#include "player/player.h"
#include "scripts/script.h"

struct PlayerLineTimeCommand {
    unsigned char type;
    unsigned char size;
    u16 start; // the handle of its level data
    float unk_4; // what the player gets with it
};

struct OnePlayerLineTimeCommand {
    unsigned char type;
    unsigned char size;
    u16 start; // the handle of its level data
    float unk_4; // what the player gets with it
    unsigned char player;
};

// Script command: as RS_scriptSetAlignTarget, with a value for PLAYER::RS_setAlignTarget.
int RS_scriptSetAlignTargetWithRadius(const PlayerLineTimeCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    L3Dobject *start = RS_l3dFromHandle(command->start);
    if (player >= 0)
        player_manager->RS_setPlayerStart(player, start, command->unk_4);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            player_manager->RS_setPlayerStart(i, start, command->unk_4);
    }
    return 0;
}

// Script command: as RS_scriptSetPlayerAlignTarget, with a value for PLAYER::RS_setAlignTarget.
int RS_scriptSetPlayerAlignTargetWithRadius(const OnePlayerLineTimeCommand *command)
{
    L3Dobject *start = RS_l3dFromHandle(command->start);
    player_manager->RS_setPlayerStart(command->player, start, command->unk_4);
    return 0;
}

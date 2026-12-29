#include "player/player.h"
#include "scripts/script.h"

// Script command: sets where the player starts again after he was shot down, of the player who flew into the area, or of all.
int RS_scriptSetNextRestart(const SetRestartCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    L3Dobject *restart = RS_l3dFromHandle(command->restart);
    if (player >= 0) {
        PLAYERinfo *info = player_manager->RS_getInfo(player);
        if (info)
            info->RS_setRestart(restart);
    } else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            PLAYERinfo *info = player_manager->RS_getInfo(i);
            if (info)
                info->RS_setRestart(restart);
        }
    }
    return 0;
}

// Script command: sets where one player starts again after he was shot down. RS_scriptSetNextRestart is the same for the player who started the script.
int RS_scriptSetPlayerNextRestart(const SetRestartCommand *command)
{
    L3Dobject *restart = RS_l3dFromHandle(command->restart);
    PLAYERinfo *info = player_manager->RS_getInfo(command->player);
    if (info)
        info->RS_setRestart(restart);
    return 0;
}

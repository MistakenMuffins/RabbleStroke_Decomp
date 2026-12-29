#include "player/player.h"
#include "scripts/script.h"

// Script condition: whether any player has a certain craft, or has another one.
int RS_scriptCondAnyPlayerCraftIs(const AnyCraftCondition *condition)
{
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        if (condition->is_other == 0) {
            PLAYER *player = player_manager->RS_getPlayer(i);
            if (player && player->RS_getCraftType() == RS_scriptGetPlayerType(condition->craft))
                return 1;
        } else {
            PLAYER *player = player_manager->RS_getPlayer(i);
            if (player && player->RS_getCraftType() != RS_scriptGetPlayerType(condition->craft))
                return 1;
        }
    }
    return 0;
}

// Script condition: whether a player has a certain craft.
int RS_scriptCondPlayerHasCraft(const CraftCondition *condition)
{
    PLAYER *player = player_manager->RS_getPlayer(condition->player);
    if (!player)
        return 0;
    return player->RS_getCraftType() == RS_scriptGetPlayerType(condition->craft);
}

// Script condition: whether a player has a certain craft, or has another one.
int RS_scriptCondPlayerCraftIs(const CraftIsCondition *condition)
{
    PLAYER *player = player_manager->RS_getPlayer(condition->player);
    if (!player)
        return 0;
    if (player->RS_getCraftType() == RS_scriptGetPlayerType(condition->craft))
        return condition->is_other == 0;
    return condition->is_other == 1;
}

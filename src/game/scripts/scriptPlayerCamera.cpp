#include "player/player.h"
#include "scripts/script.h"

struct WatchObjectCommand {
    unsigned char type;
    unsigned char size;
    u16 object; // the handle of its level data
};

static inline void RS_setCanJumpTwice(int player_number, int is_on)
{
    PLAYER *player = player_manager->RS_getInfo(player_number)->player;
    if (player)
        player->RS_getActorConfig()->can_jump_twice = is_on;
}

// Script command: sets whether the player on foot can jump again in the air: the one who flew into the area, or all.
int RS_scriptSetDoubleJump(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setCanJumpTwice(player, command->is_on == 1);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setCanJumpTwice(i, command->is_on == 1);
    }
    return 0;
}

static inline void RS_setCameraDistance(int player, float distance)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info)
        info->player->RS_getCameraManager()->RS_setDistance(distance);
}

// Script command: sets the distance of the camera that follows the player: the one who flew into the area, or all.
int RS_scriptSetCameraDistance(const PlayerValueCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setCameraDistance(player, command->value);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setCameraDistance(i, command->value);
    }
    return 0;
}

static inline void RS_setCameraFov(int player, float fov)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info)
        info->player->RS_getCameraManager()->RS_setFov(fov);
}

// Script command: sets the angle of view of the camera that follows the player: the one who flew into the area, or all.
int RS_scriptSetCameraFov(const PlayerValueCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setCameraFov(player, command->value);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setCameraFov(i, command->value);
    }
    return 0;
}

// For a script command: puts the follow_offset of the player's camera at another height at once.
void RS_scriptSetCameraHeight(int player, float height)
{
    if (player_manager->entries[player].player) {
        Vec3 place = *player_manager->entries[player].player->RS_getCameraManager()->RS_getFollowOffset();
        place.u.values[1] = height;
        player_manager->entries[player].player->RS_getCameraManager()->RS_setFollowOffset(&place, 0.0f);
    }
}

// For a script command: brings the follow_offset of the player's camera to another height within so many seconds.
void RS_scriptMoveCameraHeight(int player, float height, float seconds)
{
    if (player_manager->entries[player].player) {
        Vec3 place = *player_manager->entries[player].player->RS_getCameraManager()->RS_getFollowOffset();
        place.u.values[1] = height;
        player_manager->entries[player].player->RS_getCameraManager()->RS_setFollowOffset(&place, seconds);
    }
}

static inline void RS_setUnusedValue(int player, int is_on)
{
    if (player_manager->RS_getInfo(player))
        player_manager->RS_setUnusedValue(player, is_on);
}

// Script command: RS_setUnusedValue for the player who flew into the area, or for all.
int RS_scriptSetUnusedPlayerValue(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setUnusedValue(player, command->is_on);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setUnusedValue(i, command->is_on);
    }
    return 0;
}

// Script command: adds an object of the level data to those that a player can be asked to look at.
int RS_scriptAddWatchedObject(const WatchObjectCommand *command)
{
    L3Dobject *l3d_obj = RS_l3dObjectFromHandle(command->object);
    player_manager->watched_l3d_objects.RS_add(l3d_obj);
    return 0;
}

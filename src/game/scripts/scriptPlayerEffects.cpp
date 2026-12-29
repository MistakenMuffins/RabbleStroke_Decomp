#include "player/player.h"
#include "scripts/script.h"

struct GiveGrenadesCommand {
    unsigned char type;
    unsigned char size;
    short count; // -1: as many as he can carry
};

struct ShakeCommand {
    unsigned char type;
    unsigned char item_size;
    u16 place; // the handle of its level data; 0: everywhere
    float radius;
    unsigned char size; // 0: small, 2: large
};

static inline void RS_giveGrenades(int player, int count)
{
    player_grenade_counts[player] = count;
    PLAYERactor *actor = player_manager->RS_getInfo(player)->player_actor;
    if (actor)
        actor->RS_setGrenadeCount(count);
}

// Script command: gives grenades to the player who walked into the area, or to all.
int RS_scriptGiveGrenades(const GiveGrenadesCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_giveGrenades(player, command->count);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_giveGrenades(i, command->count);
    }
    return 0;
}

// Script command: shakes the picture of the players near a place, or of all.
int RS_scriptShakeView(const ShakeCommand *command)
{
    int size;
    switch (command->size) {
    case 0:
        size = 0;
        break;
    case 2:
        size = 2;
        break;
    case 1:
    default:
        size = 1;
        break;
    }

    L3Dobject *l3d_obj = RS_l3dFromHandle(command->place);
    const Vec3 *position = 0;
    Transform place;
    if (l3d_obj) {
        RS_l3dGetTransform(&place, l3d_obj);
        position = &place.position;
    }
    RS_playerManagerShake(player_manager, -1, size, position, command->radius);
    return 0;
}

static inline void RS_setHasInsideView(int player, int is_on)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info)
        info->has_no_inside_view = !is_on;
}

// Script command: sets whether the player can change to the view from inside: the one who flew into the area, or all.
int RS_scriptAllowInsideView(const PlayerSwitchCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setHasInsideView(player, command->is_on == 1);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setHasInsideView(i, command->is_on == 1);
    }
    return 0;
}

// For a script command: starts the special camera shot of kind 1 for a player on foot, or ends it.
void RS_scriptSetCameraShot(int player, int is_on)
{
    PLAYERactor *actor = player_manager->RS_getActor(player);
    if (actor) {
        if (is_on)
            actor->RS_startCameraShot(1, -1, 0.0f, 0);
        else
            actor->RS_endCameraShot();
    }
}

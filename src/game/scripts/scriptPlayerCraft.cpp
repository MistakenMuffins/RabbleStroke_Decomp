#include "player/player.h"
#include "scripts/script.h"

struct DamageEffectCommand {
    unsigned char type;
    unsigned char size;
    unsigned char place; // see PLAYER::RS_startIonSparks
    unsigned char is_on;
};

struct PlayerDamageEffectCommand {
    unsigned char type;
    unsigned char size;
    unsigned char place; // see PLAYER::RS_startIonSparks
    unsigned char is_on;
    unsigned char player;
};

struct SetAreasCommand {
    unsigned char type;
    unsigned char size;
    unsigned char unused[2];
    float corners[4][3];
};

static inline void RS_setDamageEffect(int index, int place, int is_on)
{
    PLAYER *player = player_manager->RS_getPlayer(index);
    if (player) {
        if (is_on)
            player->RS_startIonSparks(place);
        else
            player->RS_removeIonSparks(place);
    }
}

// Script command: makes a ship burn or smoke, or ends it: that of the player who flew into the area, or of all players.
int RS_scriptSetSparks(const DamageEffectCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0)
        RS_setDamageEffect(player, command->place, command->is_on ? 1 : 0);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            RS_setDamageEffect(i, command->place, command->is_on ? 1 : 0);
    }
    return 0;
}

// Script command: makes the ship of a player burn or smoke, or ends it.
int RS_scriptSetPlayerSparks(const PlayerDamageEffectCommand *command)
{
    int is_on = 1;
    int index = command->player;
    int place = command->place;
    if (!command->is_on)
        is_on = 0;
    PLAYER *player = player_manager->RS_getPlayer(index);
    if (player) {
        if (is_on)
            player->RS_startIonSparks(place);
        else
            player->RS_removeIonSparks(place);
    }
    return 0;
}

// Script command: sets the corners of the two areas that RS_playerManagerSetAreaCorners keeps: the one that the players may fly in and the larger one around it.
int RS_scriptSetFlightAreas(const SetAreasCommand *command)
{
    if (player_manager) {
        Vec3 corner_1;
        Vec3 corner_2;
        Vec3 corner_3;
        Vec3 corner_4;
        corner_1.RS_set(command->corners[0][0], command->corners[0][1], command->corners[0][2]);
        corner_2.RS_set(command->corners[1][0], command->corners[1][1], command->corners[1][2]);
        corner_3.RS_set(command->corners[2][0], command->corners[2][1], command->corners[2][2]);
        corner_4.RS_set(command->corners[3][0], command->corners[3][1], command->corners[3][2]);
        RS_playerManagerSetAreaCorners(player_manager, corner_1, corner_2, corner_3, corner_4);
    }
    return 0;
}

// Script command: ends the speed-up of the player who flew into the area, or of all.
int RS_scriptEndSpeedUp(const void *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    if (player >= 0) {
        PLAYERcraft *craft = player_manager->RS_getCraft(player);
        if (craft)
            craft->RS_endSpeedup();
    } else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            PLAYERcraft *craft = player_manager->RS_getCraft(i);
            if (craft)
                craft->RS_endSpeedup();
        }
    }
    return 0;
}

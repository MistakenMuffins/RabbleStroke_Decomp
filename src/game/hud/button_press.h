#ifndef BUTTON_PRESS_H
#define BUTTON_PRESS_H

// Whether a player has just pressed one of the PAD_BUTTON_...; the hints of the HUD use it.

#include "player/input.h"
#include "player/player.h"

// 1 if the player has just pressed a button, else 0.
inline float RS_getPressed(Input *input, unsigned int button)
{
    return (input->other_buttons & button) ? 1.0f : 0.0f;
}

// Whether a player has just pressed a button. index: his number, 0 or 1; false if there is no such player.
inline bool RS_isPressed(int index, unsigned int button)
{
    PLAYER *player = player_manager->RS_getPlayer(index);

    if (!player)
        return false;
    return RS_getPressed(player->RS_getInput(), button) != 0.0f;
}

#endif

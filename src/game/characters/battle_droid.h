#ifndef BATTLE_DROID_H
#define BATTLE_DROID_H

// What the functions of the battle droid share.

#include "characters/character.h"
#include "globals.h"

// The animation that a battle droid dies with. It is chosen once, at random: in 30 of 101 cases there is none (-1), and he breaks apart at once.
inline int RS_getDroidDeathAnimation(OBJbattleDroidCharacter *droid)
{
    if (droid->is_death_chosen == -1) {
        int number = RS_randIntMax(100);

        if (number < 30)
            droid->death_animation = -1;
        else
            droid->death_animation = number <= 65 ? DROID_ANIMATION_DEATH_1 : DROID_ANIMATION_DEATH_2;
        droid->is_death_chosen = 1;
    }
    return droid->death_animation;
}

// The work of a battle droid for one frame. While he dies, model_distance_factor goes down to 0 within 0.2 seconds, so that his model is shown however
// far away he is, not a picture. When his animation is over, it goes back to 1 within a second.
inline void RS_updateBattleDroid(OBJbattleDroidCharacter *droid)
{
    if (droid->action == CHARACTER_IS_DEAD) {
        if (droid->character_flags & CHARACTER_FLAG_DEATH_OVER) {
            if (droid->model_distance_factor < 1.0f) {
                droid->model_distance_factor += frame_seconds;
                if (droid->model_distance_factor > 1.0f)
                    droid->model_distance_factor = 1.0f;
            }
        } else if (droid->model_distance_factor > 0.0f) {
            droid->model_distance_factor -= frame_seconds * 5.0f;
            if (droid->model_distance_factor < 0.0f)
                droid->model_distance_factor = 0.0f;
        }
    }
    droid->OBJcharacter::RS_update();
    RS_weaponsUpdate(*droid);
}

#endif

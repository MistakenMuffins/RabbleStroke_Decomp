#ifndef TAUNTAUN_H
#define TAUNTAUN_H

// What the source of Luke on his tauntaun needs. The class OBJtaunTaunLukeCharacter is in character.h.

#include "characters/character.h"

// The parts of his model that turn Luke's right arm and his head, by their places in tauntaun_luke_node_names.
enum {
    TAUNTAUN_PART_ARM_TURN = 3,
    TAUNTAUN_PART_ARM_TILT = 4,
    TAUNTAUN_PART_HEAD_TURN = 5,
    TAUNTAUN_PART_HEAD_TILT = 6
};

// His animations as a player. For the computer all from TAUNTAUN_ANIMATION_TURN on are the one for standing, and TAUNTAUN_ANIMATION_TROT is a gallop, too.
enum {
    TAUNTAUN_ANIMATION_STAND = 0,
    TAUNTAUN_ANIMATION_WALK = 1,
    TAUNTAUN_ANIMATION_TROT = 2,
    TAUNTAUN_ANIMATION_GALLOP = 3,
    TAUNTAUN_ANIMATION_TURN = 4,
    TAUNTAUN_ANIMATION_AIM = 5,
    TAUNTAUN_ANIMATION_DEATH = 7
};

// One frame of him, however he is controlled: where his arm and his head turn, his animations and his weapons.
// Both only turn as far as the animation for aiming is blended in.
inline void RS_tauntaunLukeUpdate(OBJtaunTaunLukeCharacter &character)
{
    if (!character.has_no_aim) {
        float amount = RS_astGetBlend(character);
        float yaw = character.gun_yaw * amount;
        float pitch = character.gun_pitch * amount;

        RS_astSetPartValue(character, TAUNTAUN_PART_ARM_TURN, yaw);
        RS_astSetPartValue(character, TAUNTAUN_PART_ARM_TILT, -pitch);
        yaw = character.head_yaw * amount;
        pitch = character.head_pitch * amount;
        RS_astSetPartValue(character, TAUNTAUN_PART_HEAD_TURN, yaw);
        RS_astSetPartValue(character, TAUNTAUN_PART_HEAD_TILT, pitch);
    }
    character.OBJcharacter::RS_update();
    RS_weaponsUpdate(character);
}

extern "C" void RS_taunTaunLukeOnStep(AnimEvent *event); // a step of the tauntaun: RS_initWithAnimations gives this to its animations

#endif

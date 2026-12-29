#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "player/player.h"

extern "C" {

// ROAMING_FOLLOW_PLAYER, for one frame: the object goes to a place right next to its player. Less than 3 away from him it is as fast as he is, and
// less than 2 away it stops.
void RS_roamUpdateFollowPlayer(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    R3Object *player = player_manager->RS_getObject(roaming->wingman->player);
    Transform &player_transform = player->transform;

    Vec3 offset;
    offset.u.values[0] = 1.0f;
    offset.u.values[1] = 0.0f;
    offset.u.values[2] = 1.0f;
    Matrix34 matrix;
    Mtx43ToMtxScaled(&player_transform, matrix);
    PSMTXMultVec(&offset, matrix, &offset);
    Vec3 place;
    place.u.values[0] = offset.u.values[0];
    place.u.values[1] = offset.u.values[1];
    place.u.values[2] = offset.u.values[2];

    float distance = RS_vec3Distance(&transform.position, &player_transform.position);
    float speed;
    if (distance < 2.0) {
        speed = 0.0f;
    } else {
        float ahead;
        int is_avoiding;
        unsigned char obstacle;
        RS_roamSteerTowards(roaming, &transform, &place, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, &obstacle, 0, 0.0f, 0);
        if (distance < 3.0f)
            speed = player_transform.speed == 0.0f ? 1.0f : player_transform.speed;
        else
            speed = roaming->high_speed;
    }
    RS_roamApproachSpeedDefault(roaming, &transform, speed);
}

// Makes a roaming object the companion of a player: it stays right next to him from now on, and is never faster than 7 per second. The player counts it as
// one of his wingmen. If it is a wingman already it keeps its player and its speeds.
void RS_roamStartFollowPlayer(AIMOVEfreeRoaming *roaming, int player_handle)
{
    if (!roaming->wingman) {
        roaming->wingman = new RoamingWingman;
        int player = RS_playerIndexFromHandle(&ai_shared, player_handle);
        RS_playerAddWingman(&ai_shared, roaming->move, player);
        roaming->wingman->player = player;
        roaming->turn_speed = 1.0f / game_frame_rate * (150.0f * 0.017453292f);
        roaming->low_speed = 0.0f;
        roaming->high_speed = 7.0f;
        roaming->acceleration = 3.0f;
    }
    RS_roamChangeState(roaming, ROAMING_FOLLOW_PLAYER);
}

}

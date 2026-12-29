#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "player/player.h"

extern "C" {

// ROAMING_WINGMAN, for one frame: the wingman flies to his place next to the player, further to the side and further back while the player turns,
// and opens or closes his wings like him. When he covers the player (RS_wingmenUpdateCover) he falls back, right behind him, and the pauses between his bursts
// are at most half as long.
void RS_roamUpdateWingman(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    PLAYERinfo &entry = player_manager->entries[roaming->wingman->player];
    PLAYER *player = entry.player;
    if (!entry.object || !player)
        return;
    PLAYERcraft *craft = entry.player_craft;
    const Transform &player_transform = entry.object->transform;

    if (craft && craft->wings) {
        WINGbase *player_wings = craft->wings;
        WINGbase *wings = roaming->move->RS_getWings();
        if (wings) {
            if (player_wings->RS_areWingsOpening())
                RS_wingmanSetWings(roaming, 0);
            else if (player_wings->RS_areWingsClosing())
                RS_wingmanSetWings(roaming, 1);
            if (roaming->state_data.wingman.wings_time > 0.0f) {
                roaming->state_data.wingman.wings_time -= frame_seconds;
                if (roaming->state_data.wingman.wings_time <= 0.0f) {
                    if (!roaming->state_data.wingman.is_closing)
                        wings->RS_openWings();
                    else
                        wings->RS_closeWings();
                }
            }
        }
    }

    Vec3 target;
    Matrix34 matrix;
    Vec3 place;
    RS_transformGetHeading(&transform); // the result is not used
    Mtx43ToMtxScaled(&player_transform, matrix);
    const Vec3 *player_turn = player->RS_getTurn();
    float turn = RS_abs(player_turn->u.values[1]);
    float roll = RS_abs(player_turn->u.values[2]);
    if (roll > turn)
        turn = roll;
    if (turn > 2.0f)
        turn = 2.0f;
    place.u.values[2] = roaming->wingman->place.u.values[2] - turn * 5.0f;
    if (roaming->wingman->place.u.values[0] < 0.0f)
        turn = -turn;
    place.u.values[0] = roaming->wingman->place.u.values[0];
    if (player->type == PLAYER::PLAYER_TYPE_SNOW_SPEEDER)
        place.u.values[0] += turn * 2.0f;
    else
        place.u.values[0] += turn * 4.0f;
    place.u.values[1] = roaming->wingman->place.u.values[1];

    if (roaming->state_data.wingman.is_covering == 1) {
        // He falls back by 130, 20 lower than his place, and comes up again there. ahead_change stays as it is after that: the next time his place is
        // there at once.
        if (roaming->wingman->ahead_change > -130.0f) {
            roaming->wingman->ahead_change -= frame_seconds * 40.0f;
            if (roaming->wingman->ahead_change < -130.0f)
                roaming->wingman->ahead_change = -130.0f;
            if (roaming->wingman->height_change > -20.0f) {
                roaming->wingman->height_change -= frame_seconds * 40.0f;
                if (roaming->wingman->height_change < -20.0f)
                    roaming->wingman->height_change = -20.0f;
            }
        } else {
            if (roaming->wingman->side_factor != 0.0f) {
                roaming->wingman->side_factor -= frame_seconds;
                if (roaming->wingman->side_factor < 0.0f)
                    roaming->wingman->side_factor = 0.0f;
            }
            if (roaming->wingman->height_change < 0.0f) {
                roaming->wingman->height_change += frame_seconds * 40.0f;
                if (roaming->wingman->height_change > 0.0f)
                    roaming->wingman->height_change = 0.0f;
            }
        }
        place.u.values[0] *= roaming->wingman->side_factor;
        place.u.values[1] += roaming->wingman->height_change;
        place.u.values[2] += roaming->wingman->ahead_change;
        AIfire *weapon = roaming->move->RS_getMainWeapon();
        float gap = weapon->burst_gap * 0.5f;
        if (weapon->wait_time > gap)
            weapon->wait_time = gap;
    }

    int is_dead = RS_playerStateGet(&player->player_state) == PLAYER_FALLS; // then the wingman flies on towards -z
    if (!is_dead) {
        PSMTXMultVec(&place, matrix, &place);
        target.u.values[0] = place.u.values[0];
        target.u.values[1] = place.u.values[1];
        target.u.values[2] = place.u.values[2];
    } else {
        target.u.values[0] = transform.position.u.values[0];
        target.u.values[1] = transform.position.u.values[1];
        target.u.values[2] = transform.position.u.values[2] - 100.0f;
    }
    if (craft && craft->RS_isTowCableOut()) { // he climbs, until he is 70 higher than the player
        if (transform.position.u.values[1] < player_transform.position.u.values[1] + 70.0f)
            target.u.values[1] = transform.position.u.values[1] + 10.0f;
    }

    float unused;
    int is_avoiding;
    unsigned char obstacle;
    float distance = RS_roamSteerTowards(roaming, &transform, &target, &unused, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, &obstacle, 0, 0.0f, 0);
    if (obstacle == HIT_KIND_LANDSCAPE)
        is_avoiding = 0;
    distance += roaming->sway_velocity.u.values[2] * 200.0f;
    float faster = distance - 60.0f; // with his place 60 ahead of him he is as fast as the player
    if (faster < -20.0f)
        faster = -20.0f;
    else if (faster > 20.0f)
        faster = 20.0f;
    float speed = player_transform.speed + faster * 2.0f;
    if (is_avoiding)
        roaming->state_data.wingman.slow_time = 1.0f;
    if (roaming->state_data.wingman.slow_time != 0.0f) {
        roaming->state_data.wingman.slow_time -= frame_seconds;
        if (roaming->state_data.wingman.slow_time < 0.0f)
            roaming->state_data.wingman.slow_time = 0.0f;
        if (distance < 70.0f)
            speed -= 20.0f;
    }
    if (is_dead)
        speed = 150.0f;
    if (is_avoiding)
        speed -= 50.0f;
    float lowest = 60.0f;
    if (player_transform.speed - 5.0f < lowest) {
        lowest = player_transform.speed - 5.0f;
        if (lowest < 0.0f)
            lowest = 0.0f;
    }
    if (speed < lowest)
        speed = lowest;
    Vec3 offset;
    offset.RS_setDifference(player_transform.position, transform.position);
    if (RS_vec3Length(&offset) < 3.0f) // inside of the player's craft
        speed = 300.0f;
    RS_roamApproachSpeedDefault(roaming, &transform, speed);
}

// A wingman takes his place next to the player.
void RS_roamStartWingman(AIMOVEfreeRoaming *roaming)
{
    RS_roamChangeState(roaming, ROAMING_WINGMAN);
    roaming->state_data.wingman.slow_time = 0.0f;
    roaming->state_data.wingman.wings_time = 0.0f;
    roaming->state_data.wingman.is_closing = 2;
    roaming->state_data.wingman.is_covering = 0;
}

// Lets a wingman open or close his wings, because the player did: not at once, but a random moment later.
void RS_wingmanSetWings(AIMOVEfreeRoaming *roaming, int is_closing)
{
    if (roaming->state_data.wingman.is_closing != is_closing) {
        roaming->state_data.wingman.is_closing = is_closing;
        roaming->state_data.wingman.wings_time = RS_randRange(0.05f, 0.5f);
    }
}

}

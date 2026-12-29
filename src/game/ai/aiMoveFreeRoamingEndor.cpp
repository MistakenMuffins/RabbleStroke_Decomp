#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "vehicles/speeder_bike.h"

extern "C" {

extern const int speeder_chase_obstacle_types[1]; // the types of objects that it can fly into

// A roaming object, usually on a speeder bike, starts to chase another one along a line of the level: ROAMING_FOLLOW_LINE. way, which the level scripts
// give: 0 behind it (CHASE_BEHIND), 1 ahead of it (CHASE_AHEAD), 2 ahead of it without ever ramming it (CHASE_AHEAD_2), 3 not along a line, but past it
// again and again (RS_startPassObject), 4 next to it to ram it (CHASE_RAM_FROM_START). distance: how far from it, at least 10; for way 2 only on
// Dantooine, else 100 to 150 at random.
void RS_roamStartSpeederBikeChase(AIMOVEfreeRoaming *roaming, int object_handle, int way, float distance)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    if (way == 3) {
        roaming->RS_startPassObject();
        return;
    }

    RS_roamChangeState(roaming, ROAMING_FOLLOW_LINE);
    roaming->state_data.follow_line.object_handle = object_handle;
    roaming->state_data.follow_line.time_left = 0.0f;
    roaming->flags |= ROAMING_IGNORES_PLAYERS | ROAMING_AVOIDS_OBSTACLES;
    roaming->state_data.follow_line.line = new PathLine;
    RS_pathLineInitFromObject(roaming->state_data.follow_line.line, roaming->move->l3d_obj);
    roaming->state_data.follow_line.speed = roaming->move->object->transform.speed;
    roaming->state_data.follow_line.brake_time = 0.0f;
    roaming->state_data.follow_line.object_speed = 0.0f;
    if (distance < 10.0f)
        distance = 10.0f;
    roaming->state_data.follow_line.distance = distance;
    roaming->state_data.follow_line.is_player_gone = 0;
    roaming->state_data.follow_line.side_push = 0.0f;
    roaming->state_data.follow_line.ram_roll = 0.0f;
    roaming->state_data.follow_line.ram_wait = 0.0f;
    roaming->state_data.follow_line.ram_count = 0;
    roaming->state_data.follow_line.distance_change = 0.0f;
    roaming->state_data.follow_line.object_side = 10000.0f;
    roaming->state_data.follow_line.side = 255;
    roaming->state_data.follow_line.sway_angle = RS_randFloatAroundZero(3.1415927f);
    roaming->avoid_way = AVOID_NOTHING;
    roaming->state_data.follow_line.step_time_left = 0.0f;
    roaming->state_data.follow_line.ram_side = 0.0f;
    roaming->state_data.follow_line.speedup_time = 0.0f;
    roaming->state_data.follow_line.line->distance = RS_pathLineFindDistance(roaming->state_data.follow_line.line,
        &roaming->move->object->transform.position);
    RS_pathLineAdvance(roaming->state_data.follow_line.line, 30.0f, 0.0f);

    const L3DspeederBike *l3d_bike = static_cast<const L3DspeederBike *>(roaming->move->l3d_obj);
    if (way == 0) {
        roaming->state_data.follow_line.way = CHASE_BEHIND;
        roaming->state_data.follow_line.time_left = l3d_bike->behind_time + RS_randFloatMax(l3d_bike->behind_extra_time);
    } else if (way == 1) {
        roaming->state_data.follow_line.way = CHASE_AHEAD;
        roaming->state_data.follow_line.time_left = l3d_bike->ahead_time + RS_randFloatMax(l3d_bike->ahead_extra_time);
    } else if (way == 4) {
        roaming->state_data.follow_line.way = CHASE_RAM_FROM_START;
        roaming->state_data.follow_line.ram_step = RAM_READY;
        roaming->state_data.follow_line.side_push = 0.0f;
        roaming->turn_speed = 1.0f / game_frame_rate * 0.5235988f; // 30 degrees per second
        roaming->acceleration = 1.0f / game_frame_rate * 200.0f;
        roaming->state_data.follow_line.step_time_left = RS_randRange(2.0f, 4.0f);
        roaming->state_data.follow_line.ram_side = 0.0f;
        R3Object *object = RS_handleToObject(object_handle);
        if (object) {
            LukeSpeederBikePlayer *player = dynamic_cast<LukeSpeederBikePlayer *>(object);
            if (player)
                player->RS_setChaser(roaming->move->object->handle);
        }
    } else {
        roaming->state_data.follow_line.way = CHASE_AHEAD_2;
        if (RS_levelHistoryGet(0, 0) != LEVEL_NUMBER_L_02_DANTOOINE)
            roaming->state_data.follow_line.distance = RS_randFloatMax(50.0f) + 100.0f;
        roaming->state_data.follow_line.line->distance = RS_pathLineFindDistance(roaming->state_data.follow_line.line,
            &roaming->move->object->transform.position);
        RS_pathLineAdvance(roaming->state_data.follow_line.line, 30.0f, 0.0f);
    }

    roaming->high_speed = 400.0f;
    roaming->acceleration = 1.0f / game_frame_rate * 600.0f;
    R3Object *object = RS_handleToObject(roaming->state_data.follow_line.object_handle);
    if (object)
        roaming->state_data.follow_line.object_speed = object->transform.speed;
}

// ROAMING_FOLLOW_LINE, for one frame: an object, usually an enemy on a speeder bike, chases another one, usually the player's, along a line of the level.
// It flies behind it or ahead of it, at a distance that depends on how many others do the same, and may come next to it and ram it from the side.
void RS_roamUpdateSpeederBikeChase(AIMOVEfreeRoaming *roaming)
{
    R3Object *own_object = roaming->move->object;
    Transform &transform = own_object->RS_changeTransform();
    R3Object *object = RS_handleToObject(roaming->state_data.follow_line.object_handle);
    Vec3 place; // where it flies
    Vec3 way;
    float ahead = 0.0f; // how far ahead of the object it should be
    if (!object) {
        RS_debugPrint("Error Speederbike chase has no target!\n");
        place.u.values[0] = ahead;
        place.u.values[1] = ahead;
        place.u.values[2] = ahead;
        return;
    }

    const Transform &object_transform = object->transform;
    float usual_speed = object_transform.speed; // at which it stays at the same distance
    if (roaming->state_data.follow_line.is_player_gone) {
        // He was destroyed in the last frame: it starts again near him.
        roaming->state_data.follow_line.is_player_gone = 0;
        switch (roaming->state_data.follow_line.way) {
        case CHASE_RAM:
        case CHASE_RAM_FROM_START:
            ahead = roaming->state_data.follow_line.distance;
            ahead += 20.0f;
            ahead = -ahead;
            break;
        case CHASE_BEHIND:
            ahead = roaming->state_data.follow_line.distance;
            ahead += RS_playerAddChaser(&ai_shared, roaming->state_data.follow_line.object_handle, CHASER_BEHIND) * 10.0f;
            ahead = -ahead;
            break;
        case CHASE_AHEAD:
        case CHASE_AHEAD_2:
            ahead = 50.0f;
            ahead += RS_playerAddChaser(&ai_shared, roaming->state_data.follow_line.object_handle,
                                        CHASER_AHEAD) * roaming->state_data.follow_line.distance;
            break;
        }
        way.RS_setAlong(object_transform.position, object_transform.rotation[2], ahead);
        roaming->state_data.follow_line.speed = object_transform.speed;
        roaming->state_data.follow_line.line->distance = RS_pathLineFindDistance(roaming->state_data.follow_line.line, &way);
        RS_pathLineAdvance(roaming->state_data.follow_line.line, 0.0f, roaming->state_data.follow_line.speed);
        RS_pathLineGetPosition(roaming->state_data.follow_line.line, &way);
        transform.rotation[2] = object_transform.rotation[2];
        transform.rotation[0] = object_transform.rotation[0];
        transform.rotation[1] = object_transform.rotation[1];
        transform.speed = object_transform.speed;
        roaming->state_data.follow_line.object_speed = object_transform.speed;
        transform.position.RS_setAlong(way, transform.rotation[2], -30.0f);
    }

    int player_index = RS_playerIndexFromHandle(&ai_shared, object->handle);
    if (player_index != -1) {
        PLAYER *player = player_manager->RS_getPlayer(player_index);
        if (player && RS_playerStateGet(&player->player_state) == PLAYER_IS_DESTROYED)
            roaming->state_data.follow_line.is_player_gone = 1;
    }

    if (roaming->state_data.follow_line.object_speed - usual_speed > frame_seconds * 15.0f)
        roaming->state_data.follow_line.brake_time += frame_seconds;
    else
        roaming->state_data.follow_line.brake_time = 0.0f;

    float roll = 0.0f; // how far it should lean to the side
    switch (roaming->state_data.follow_line.way) {
    case CHASE_BEHIND: {
        place = object_transform.position;
        ahead = roaming->state_data.follow_line.distance;
        ahead += RS_playerAddChaser(&ai_shared, roaming->state_data.follow_line.object_handle, CHASER_BEHIND) * 10.0f;
        int starts_to_ram = 0;
        roaming->state_data.follow_line.time_left -= frame_seconds;
        if (roaming->state_data.follow_line.time_left < 0.0f) {
            const L3DspeederBike *l3d_bike = static_cast<const L3DspeederBike *>(roaming->move->l3d_obj);
            roaming->state_data.follow_line.time_left = l3d_bike->behind_time + RS_randFloatMax(l3d_bike->behind_extra_time);
            if (RS_randInt() % 100 < l3d_bike->behind_ram_chance)
                starts_to_ram = 1;
        }
        // It also starts to ram when the object has been slowing down for half a second.
        if (starts_to_ram || roaming->state_data.follow_line.brake_time > 0.5f) {
            if (RS_playerSetRammer(&ai_shared, own_object->handle)) {
                RS_roamChaseStartRam(roaming);
                RS_eventPlayAtPlace(&transform, "player_speederbike_sharp_corner_ext");
            }
        }
        // The place on its line stays about 50 ahead of it.
        RS_pathLineGetPosition(roaming->state_data.follow_line.line, &way);
        float x = transform.position.u.values[0] - way.u.values[0];
        float z = transform.position.u.values[2] - way.u.values[2];
        float speed;
        if (RS_sqrt(x * x + z * z) < 50.0f)
            speed = transform.speed + 10.0f;
        else
            speed = transform.speed - 10.0f;
        if (speed < 0.0f)
            speed = 0.0f;
        roaming->state_data.follow_line.speed = speed;
        RS_pathLineAdvance(roaming->state_data.follow_line.line, speed * frame_seconds, speed);
        break;
    }

    case CHASE_RAM:
    case CHASE_RAM_FROM_START: {
        Vec3 last_position; // of the object
        AIfire *weapon = roaming->move->RS_getMainWeapon();
        if (weapon)
            weapon->wait_time = weapon->burst_gap; // it does not shoot
        if (roaming->state_data.follow_line.ram_wait > 0.0f) {
            roaming->state_data.follow_line.ram_wait -= frame_seconds;
            if (roaming->state_data.follow_line.ram_wait < 0.0f)
                roaming->state_data.follow_line.ram_wait = 0.0f;
        }

        if (roaming->state_data.follow_line.ram_step == RAM_READY) {
            if (roaming->state_data.follow_line.way == CHASE_RAM_FROM_START) {
                // As soon as it is next to where the object was in the last frame, neither ahead of that nor behind it.
                RS_vec3Distance(&transform.position, &object_transform.position); // the result is not used
                way.RS_setDifference(transform.position, object_transform.position);
                if (RS_abs(way.RS_dot(object_transform.rotation[2]) + object_transform.speed * frame_seconds) < 0.1f) {
                    roaming->state_data.follow_line.ram_step = RAM_COMES_CLOSER;
                    last_position.RS_setAlong(object_transform.position, object_transform.rotation[2],
                                              -1.0f * object_transform.speed * frame_seconds);
                    roaming->state_data.follow_line.ram_direction.RS_setDifference(transform.position, last_position);
                    roaming->state_data.follow_line.object_distance = RS_vec3Normalize(&roaming->state_data.follow_line.ram_direction);
                }
            } else {
                roaming->state_data.follow_line.step_time_left -= frame_seconds;
                if (roaming->state_data.follow_line.step_time_left < 0.0f) {
                    roaming->state_data.follow_line.step_time_left = 0.0f;
                    roaming->state_data.follow_line.ram_step = RAM_SWERVES;
                    if (roaming->state_data.follow_line.side == 1)
                        roaming->state_data.follow_line.ram_side = 1.0f;
                    else
                        roaming->state_data.follow_line.ram_side = -1.0f;
                }
            }
        } else if (roaming->state_data.follow_line.ram_step == RAM_TOUCHES) {
            roaming->state_data.follow_line.step_time_left -= frame_seconds;
            if (roaming->state_data.follow_line.step_time_left < 0.0f) {
                roaming->state_data.follow_line.step_time_left = RS_randRange(2.0f, 4.0f);
                roaming->state_data.follow_line.ram_side = 0.0f;
                roaming->state_data.follow_line.ram_step = RAM_READY;
            }
        } else if (roaming->state_data.follow_line.ram_step == RAM_SWERVES) {
            if (roaming->state_data.follow_line.side != 1)
                roll = 0.5235988f; // 30 degrees
            else
                roll = -0.5235988f;
        }

        if (roaming->state_data.follow_line.ram_step == RAM_COMES_CLOSER) {
            if (roaming->state_data.follow_line.object_distance > 0.6f) {
                roaming->state_data.follow_line.object_distance -= frame_seconds * 2.0f;
                if (roaming->state_data.follow_line.object_distance < 0.6f)
                    roaming->state_data.follow_line.object_distance = 0.6f;
            }
            transform.position.RS_setAlong(object_transform.position, roaming->state_data.follow_line.ram_direction,
                roaming->state_data.follow_line.object_distance);
        }
        RS_playerAddChaser(&ai_shared, roaming->state_data.follow_line.object_handle, CHASER_RAMS);

        // The place on its line moves on: as fast as the object when it is 50 ahead of this one, up to high_speed when it is only 30 ahead, and slower
        // when it is farther ahead.
        Vec3 way_to_line;
        Transform line_transform;
        RS_pathLineGetPosition(roaming->state_data.follow_line.line, &way);
        RS_pathLineGetLocalTransform(roaming->state_data.follow_line.line, &line_transform);
        way_to_line.RS_setDifference(way, transform.position);
        float line_ahead = way_to_line.RS_dot(line_transform.rotation[2]);
        float slow = usual_speed - 40.0f;
        if (slow < roaming->low_speed)
            slow = roaming->low_speed;
        float wanted = (usual_speed + transform.speed) * frame_seconds + line_ahead;
        if (wanted > 70.0f)
            wanted = 70.0f;
        else if (wanted < 30.0f)
            wanted = 30.0f;
        // BUG: the first case counts from 30 as well, not from 50, so the speed jumps there.
        if (wanted > 50.0f)
            wanted = (slow - usual_speed) * ((wanted - 30.0f) / (50.0f - 30.0f)) + usual_speed;
        else
            wanted = (roaming->high_speed - usual_speed) * ((50.0f - wanted) / (50.0f - 30.0f)) + usual_speed;
        if (wanted > roaming->state_data.follow_line.speed) {
            roaming->state_data.follow_line.speed += roaming->acceleration * frame_seconds * (game_frame_rate * 2.0f);
            if (roaming->state_data.follow_line.speed > wanted)
                roaming->state_data.follow_line.speed = wanted;
        } else {
            roaming->state_data.follow_line.speed -= roaming->acceleration * frame_seconds * (game_frame_rate * 2.0f);
            if (roaming->state_data.follow_line.speed < wanted)
                roaming->state_data.follow_line.speed = wanted;
        }
        wanted = roaming->state_data.follow_line.speed;
        RS_pathLineAdvance(roaming->state_data.follow_line.line, wanted * frame_seconds, wanted);
        RS_pathLineGetPosition(roaming->state_data.follow_line.line, &place);
        place.u.values[1] = object_transform.position.u.values[1];

        // It keeps to one side of the object.
        Vec3 offset;
        Vec3 side_axis;
        float side; // where it flies, seen from the line
        side_axis.u.values[0] = object_transform.rotation[0].u.values[0];
        side_axis.u.values[2] = object_transform.rotation[0].u.values[2];
        side_axis.u.values[1] = 0.0f;
        if (RS_vec3Normalize(&side_axis) < 0.0001f)
            side_axis = object_transform.rotation[1];
        int is_too_near = 0;
        offset.RS_setDifference(object_transform.position, way);
        float line_side = offset.RS_dot(side_axis);
        offset.RS_setDifference(object_transform.position, transform.position);
        float object_side = offset.RS_dot(side_axis);
        float wanted_side = line_side;
        if (roaming->state_data.follow_line.side > 1) {
            if (object_side >= 0.0f) {
                roaming->state_data.follow_line.side = 1;
                wanted_side -= 1.5f;
            } else {
                roaming->state_data.follow_line.side = 0;
                wanted_side -= -1.5f;
            }
        } else if (roaming->state_data.follow_line.way != CHASE_RAM_FROM_START || roaming->state_data.follow_line.ram_step != RAM_COMES_CLOSER) {
            float nearest;
            if (roaming->state_data.follow_line.ram_step == RAM_SWERVES)
                nearest = 0.6f;
            else
                nearest = 0.8f;
            if (roaming->state_data.follow_line.side == 1) {
                if (object_side < nearest) {
                    is_too_near = 1;
                    transform.position.RS_setAlong(transform.position, side_axis, object_side - nearest);
                }
                wanted_side = line_side - 1.5f;
            } else {
                nearest = -nearest;
                if (object_side > nearest) {
                    is_too_near = 1;
                    transform.position.RS_setAlong(transform.position, side_axis, object_side - nearest);
                }
                wanted_side = line_side - -1.5f;
            }
        }

        if (is_too_near && roaming->state_data.follow_line.ram_step == RAM_SWERVES) {
            roaming->state_data.follow_line.ram_step = RAM_TOUCHES;
            roaming->state_data.follow_line.step_time_left = 0.15f;
            PLAYERcraftBikeBase *bike = dynamic_cast<PLAYERcraftBikeBase *>(object);
            if (bike && bike->RS_getRamTime() <= 0.0f)
                bike->RS_onRammed(own_object->handle);
        }

        roaming->state_data.follow_line.object_side = object_side;
        side = wanted_side + roaming->state_data.follow_line.side_push;
        if (roaming->state_data.follow_line.side_push != 0.0f) {
            side += roaming->state_data.follow_line.side_push; // BUG (probably): it is added a second time
            if (roaming->state_data.follow_line.side_push > 0.0f) {
                roaming->state_data.follow_line.side_push -= frame_seconds * 0.5f;
                if (roaming->state_data.follow_line.side_push < 0.0f)
                    roaming->state_data.follow_line.side_push = 0.0f;
            } else {
                roaming->state_data.follow_line.side_push += frame_seconds * 0.5f;
                if (roaming->state_data.follow_line.side_push > 0.0f)
                    roaming->state_data.follow_line.side_push = 0.0f;
            }
        }
        if (roaming->state_data.follow_line.ram_step == RAM_SWERVES || roaming->state_data.follow_line.ram_step == RAM_TOUCHES)
            side += roaming->state_data.follow_line.ram_side;
        place.RS_setAlong(place, side_axis, side);

        if (RS_abs(object_transform.position.u.values[1] - transform.position.u.values[1]) < 4.0f)
            place.u.values[1] = (object_transform.position.u.values[1] - transform.position.u.values[1]) * 3.0f + transform.position.u.values[1];
        else
            place.u.values[1] = object_transform.position.u.values[1];

        Vec3 way_from_object;
        way_from_object.RS_setDifference(place, object_transform.position);
        ahead = way_from_object.RS_dot(object_transform.rotation[2]);
        switch (roaming->state_data.follow_line.ram_step) {
        case RAM_READY:
            break;
        case RAM_HIT:
            roaming->state_data.follow_line.time_left -= frame_seconds;
            if (roaming->state_data.follow_line.time_left <= 0.0f)
                roaming->state_data.follow_line.ram_step = RAM_DONE;
            break;
        case RAM_DONE:
            roaming->state_data.follow_line.ram_step = RAM_READY;
            roaming->state_data.follow_line.side_push = 0.0f;
            break;
        }
        break;
    }

    case CHASE_AHEAD:
        roaming->state_data.follow_line.time_left -= frame_seconds;
        if (roaming->state_data.follow_line.time_left < 0.0f) {
            const L3DspeederBike *l3d_bike = static_cast<const L3DspeederBike *>(roaming->move->l3d_obj);
            roaming->state_data.follow_line.time_left = l3d_bike->ahead_time + RS_randFloatMax(l3d_bike->ahead_extra_time);
            if (RS_randInt() % 100 < l3d_bike->ahead_ram_chance && RS_playerSetRammer(&ai_shared, own_object->handle))
                RS_roamChaseStartRam(roaming);
        }
        // and on as below
    case CHASE_AHEAD_2:
        if (RS_levelHistoryGet(0, 0) == LEVEL_NUMBER_L_02_DANTOOINE) {
            ahead = 50.0f;
            way.RS_setDifference(transform.position, object_transform.position);
            float distance = RS_vec3DistanceFlat(&transform.position, &object_transform.position);
            float nearest = 0.0f;
            if (way.RS_dot(transform.rotation[2]) < nearest)
                distance = -distance;
            float near_distance = 20.0f;
            float far_distance = near_distance * 2.0f;
            float real_distance = distance;
            distance -= RS_playerAddChaser(&ai_shared, roaming->state_data.follow_line.object_handle,
                                           CHASER_AHEAD) * roaming->state_data.follow_line.distance;
            if (real_distance > 10.0f) {
                PLAYER *player = player_manager->RS_getPlayer(0);
                // While the player does a speed-up, and for 3 seconds after it, it counts as farther ahead than it is: it gets slower, and he can catch up.
                if (roaming->state_data.follow_line.speedup_time != 0.0f || (player && player->RS_getSpeedFactor() > 1.0f)) {
                    distance = real_distance + ahead;
                    if (player && player->RS_getSpeedFactor() > 1.0f)
                        roaming->state_data.follow_line.speedup_time = 3.0f;
                }
            }
            distance += roaming->state_data.follow_line.distance_change;
            float slow = usual_speed - 50.0f;
            if (slow < roaming->low_speed)
                slow = roaming->low_speed;
            float speed;
            if (distance > far_distance)
                speed = slow;
            else if (distance > near_distance)
                speed = (usual_speed - slow) * ((far_distance - distance) / (far_distance - near_distance)) + slow;
            else if (distance > nearest)
                speed = (roaming->high_speed - usual_speed) * ((near_distance - distance) / (near_distance - nearest)) + usual_speed;
            else
                speed = roaming->high_speed;
            float change = frame_seconds * roaming->acceleration;
            float frames = game_frame_rate * 0.8f;
            float step = change * frames;
            if (speed > roaming->state_data.follow_line.speed) {
                roaming->state_data.follow_line.speed += step;
                if (roaming->state_data.follow_line.speed > speed)
                    roaming->state_data.follow_line.speed = speed;
            } else {
                roaming->state_data.follow_line.speed -= step;
                if (roaming->state_data.follow_line.speed < speed)
                    roaming->state_data.follow_line.speed = speed;
            }
            speed = roaming->state_data.follow_line.speed;
            RS_pathLineAdvance(roaming->state_data.follow_line.line, speed * frame_seconds, speed);
            usual_speed = speed;
            RS_pathLineGetPosition(roaming->state_data.follow_line.line, &place);
        } else {
            ahead = 50.0f;
            way.RS_setDifference(transform.position, object_transform.position);
            float real_distance = way.RS_dot(transform.rotation[2]);
            float distance = real_distance;
            distance -= RS_playerAddChaser(&ai_shared, roaming->state_data.follow_line.object_handle,
                                           CHASER_AHEAD) * roaming->state_data.follow_line.distance;
            if (real_distance > 10.0f) {
                PLAYER *player = player_manager->RS_getPlayer(0);
                // While the player does a speed-up, and for 3 seconds after it, it counts as farther ahead than it is: it gets slower, and he can catch up.
                if (roaming->state_data.follow_line.speedup_time != 0.0f || (player && player->RS_getSpeedFactor() > 1.0f)) {
                    distance = real_distance + ahead;
                    if (player && player->RS_getSpeedFactor() > 1.0f)
                        roaming->state_data.follow_line.speedup_time = 3.0f;
                }
            }
            distance += roaming->state_data.follow_line.distance_change;
            if (real_distance > 20.0f)
                distance += RS_sin(roaming->state_data.follow_line.sway_angle) * 25.0f;
            if (real_distance < 10.0f)
                distance = 0.0f;
            float slow = usual_speed - 50.0f;
            if (slow < roaming->low_speed)
                slow = roaming->low_speed;
            float speed;
            if (distance > 150.0f)
                speed = slow;
            else if (distance > 50.0f)
                speed = (usual_speed - slow) * ((150.0f - distance) / (150.0f - 50.0f)) + slow;
            else if (distance > 10.0f)
                speed = (roaming->high_speed - usual_speed) * ((50.0f - distance) / (50.0f - 10.0f)) + usual_speed;
            else
                speed = roaming->high_speed;
            float change = frame_seconds * roaming->acceleration;
            float frames = game_frame_rate * 0.8f;
            float step = change * frames;
            if (speed > roaming->state_data.follow_line.speed) {
                roaming->state_data.follow_line.speed += step;
                if (roaming->state_data.follow_line.speed > speed)
                    roaming->state_data.follow_line.speed = speed;
            } else {
                roaming->state_data.follow_line.speed -= step;
                if (roaming->state_data.follow_line.speed < speed)
                    roaming->state_data.follow_line.speed = speed;
            }
            speed = roaming->state_data.follow_line.speed;
            RS_pathLineAdvance(roaming->state_data.follow_line.line, speed * frame_seconds, speed);
            usual_speed = speed;
            RS_pathLineGetPosition(roaming->state_data.follow_line.line, &place);
        }
        break;
    }

    // How fast it flies depends on how far ahead of it the place is; that should be ahead.
    way.RS_setDifference(place, transform.position);
    float distance;
    float lowest;
    float highest;
    float slow_distance = 5.0f; // when it is so much too far ahead it is as slow as it can be
    if (roaming->state_data.follow_line.way != CHASE_RAM && roaming->state_data.follow_line.way != CHASE_RAM_FROM_START) {
        distance = way.RS_dot(transform.rotation[2]);
        lowest = roaming->low_speed;
        highest = roaming->high_speed;
    } else {
        distance = way.RS_dot(object_transform.rotation[2]) - usual_speed * frame_seconds;
        lowest = usual_speed - 60.0f;
        highest = usual_speed + 10.0f;
        if (RS_abs(distance - ahead) > 5.0f)
            roaming->state_data.follow_line.object_side = 10000.0f;
    }
    float wanted;
    if (distance < ahead - slow_distance)
        wanted = lowest;
    else if (distance < ahead)
        wanted = (lowest - usual_speed) * ((ahead - distance) / slow_distance) + usual_speed;
    else {
        float difference = transform.speed - usual_speed;
        float change = roaming->acceleration * 0.8f;
        float per_second = change * game_frame_rate;
        float time = difference / per_second;
        if (time < 0.0f)
            time = -time;
        wanted = highest;
        float half_time = time * 0.5f;
        if (distance < usual_speed * time + per_second * half_time * time)
            wanted = usual_speed;
    }

    if (roaming->state_data.follow_line.ram_roll > roll) {
        roaming->state_data.follow_line.ram_roll -= frame_seconds * 3.4906585f; // 200 degrees per second
        if (roaming->state_data.follow_line.ram_roll < roll)
            roaming->state_data.follow_line.ram_roll = roll;
    } else if (roaming->state_data.follow_line.ram_roll < roll) {
        roaming->state_data.follow_line.ram_roll += frame_seconds * 3.4906585f;
        if (roaming->state_data.follow_line.ram_roll > roll)
            roaming->state_data.follow_line.ram_roll = roll;
    }

    if (roaming->state_data.follow_line.way == CHASE_BEHIND && distance < 30.0f)
        place.RS_setAlong(place, object_transform.rotation[2], 20.0f);
    place.u.values[1] = (place.u.values[1] - transform.position.u.values[1]) * 0.2f + transform.position.u.values[1];
    float unused;
    int is_avoiding;
    RS_roamSteerTowards(roaming, &transform, &place, &unused, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, roaming->state_data.follow_line.ram_roll, 0);
    float lowest_height = RS_groundGetHeight(transform.position.u.values[0], transform.position.u.values[1], transform.position.u.values[2], 0,
                                             roaming->bloke_plane, roaming->move->room, -1, 0, 0, 0) + 0.8f;
    if (transform.position.u.values[1] < lowest_height)
        transform.position.u.values[1] = lowest_height;

    if (roaming->state_data.follow_line.way == CHASE_RAM_FROM_START && roaming->state_data.follow_line.ram_step == RAM_COMES_CLOSER) {
        transform.speed = 0.0f;
        transform.velocity.u.values[0] = 0.0f;
        transform.velocity.u.values[1] = 0.0f;
        transform.velocity.u.values[2] = 0.0f;
    } else
        RS_roamApproachSpeedDefault(roaming, &transform, wanted);

    roaming->speed = frame_seconds * 50.0f; // BUG (probably): its usual speed is lost, only this frame's step of distance_change is meant
    if (roaming->state_data.follow_line.distance_change < 0.0f) {
        roaming->state_data.follow_line.distance_change += roaming->speed;
        if (roaming->state_data.follow_line.distance_change > 0.0f)
            roaming->state_data.follow_line.distance_change = 0.0f;
    } else if (roaming->state_data.follow_line.distance_change > 0.0f) {
        roaming->state_data.follow_line.distance_change -= roaming->speed;
        if (roaming->state_data.follow_line.distance_change < 0.0f)
            roaming->state_data.follow_line.distance_change = 0.0f;
    }
    roaming->state_data.follow_line.object_speed = object_transform.speed;
    roaming->state_data.follow_line.sway_angle += frame_seconds;
    if (roaming->state_data.follow_line.sway_angle >= 6.2831855f)
        roaming->state_data.follow_line.sway_angle -= 6.2831855f;
    if (roaming->state_data.follow_line.speedup_time != 0.0f) {
        roaming->state_data.follow_line.speedup_time -= frame_seconds;
        if (roaming->state_data.follow_line.speedup_time < 0.0f)
            roaming->state_data.follow_line.speedup_time = 0.0f;
    }
}

// Looks whether a roaming object that chases another one, and may ram it, flies into something in this frame. If that is the object that it is after, it
// rams it (RS_roamChaseOnRam); with anything else it damages itself, and the first player gets the credit for that.
void RS_roamChaseCheckCrash(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    GroundHit hit;
    BoundingBox box;
    Message message;

    if (roaming->state_data.follow_line.way != CHASE_RAM || roaming->state_data.follow_line.ram_step == RAM_SWERVES)
        return;

    R3Object *object = roaming->move->object;
    RS_modelInstanceGetBox(object->model_handle, &box);
    int handle = object->handle;
    float length = transform->speed * frame_seconds;
    if (length <= 0.001f)
        length = 0.001f;
    if (!RS_collideSweep(&transform->position, &transform->rotation[2], length, box.maximum.u.values[0] + 0.5f, RAY_USUAL, &hit,
                         speeder_chase_obstacle_types, 1, &handle, 1))
        return;
    const GroundHit *found = &hit;
    if (found->kind != HIT_KIND_OBJECT)
        return;
    if (found->object_handle != roaming->state_data.follow_line.object_handle) {
        if (roaming->state_data.follow_line.ram_wait == 0.0f) {
            message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, 10, 0, found);
            int sender_handle = NO_HANDLE;
            const R3Object *player_object = player_manager->RS_getObject(0);
            if (player_object)
                sender_handle = player_object->handle;
            message.sender_handle = sender_handle;
            RS_objectSendMessage(&message, object);
        }
    } else
        RS_roamChaseOnRam(roaming, transform, found->object_handle);
}

// A roaming object has flown into another one. If that is the one that it may ram, it gets pushed to the side that the other one flies to: the faster that
// one flies sideways, the further, and further each time, up to the fourth. RS_roamUpdateSpeederBikeChase adds the push to where it flies.
void RS_roamChaseOnRam(AIMOVEfreeRoaming *roaming, Transform *transform, int object_handle)
{
    if (roaming->state != ROAMING_FOLLOW_LINE || roaming->state_data.follow_line.way != CHASE_RAM
        || object_handle != roaming->state_data.follow_line.object_handle)
        return;
    R3Object *object = RS_handleToObject(object_handle);
    if (!object || roaming->state_data.follow_line.ram_step == RAM_HIT)
        return;

    float side = transform->rotation[0].RS_dot(object->transform.velocity);
    float most;
    if (roaming->state_data.follow_line.ram_count == 0)
        most = 2.0f;
    else if (roaming->state_data.follow_line.ram_count == 1)
        most = 3.0f;
    else
        most = 5.0f;
    if (side > most)
        side = most;
    else if (side < -most)
        side = -most;
    float force = (roaming->state_data.follow_line.ram_count * 0.33333334f + 1.0f) * 0.2f;
    roaming->state_data.follow_line.last_push = side * force;
    roaming->state_data.follow_line.ram_roll = 0.0f;
    roaming->state_data.follow_line.side_push += roaming->state_data.follow_line.last_push;
    roaming->state_data.follow_line.ram_step = RAM_HIT;
    roaming->state_data.follow_line.time_left = 2.0f;
    if (roaming->state_data.follow_line.ram_count <= 2)
        roaming->state_data.follow_line.ram_count++;
    // BUG (probably): ram_roll is always 0 here, so this turns it by 0 degrees and has no effect. Probably the hit was meant to roll it to the side.
    RS_mtxRotateLocalAxisDeg(transform, 2, RS_toDegrees(roaming->state_data.follow_line.ram_roll));
}

// ROAMING_PASS_OBJECT, for one frame: the object flies past another one again and again, probably a player on foot: just
// before it is there, the hint for the lightsaber is shown.
void RS_roamUpdatePassObject(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = RS_handleToObject(roaming->state_data.pass.object_handle);
    if (!object)
        return;

    R3Object *own_object = roaming->move->object;
    Transform &transform = own_object->RS_changeTransform();
    Vec3 place;
    Vec3 way;
    Vec3 forward;
    float speed;
    float height = 4.0f; // in the level, not above the ground
    switch (roaming->state_data.pass.step) {
    case PASS_FLY_THERE: {
        place = object->transform.position;
        place.u.values[1] = height;
        roaming->turn_speed = 1.0f / game_frame_rate * 0.5235988f; // 30 degrees per second
        speed = roaming->state_data.pass.speed;
        way.RS_setDifference(own_object->transform.position, object->transform.position);
        float past = way.RS_dot(own_object->transform.rotation[2]); // how far it is past the object; below 0: it still flies to it
        if (!roaming->state_data.pass.was_behind) {
            if (past < 0.0f)
                roaming->state_data.pass.was_behind++;
        } else {
            float distance = RS_vec3Length(&way);
            float time = transform.speed != 0.0f ? distance / transform.speed : 10000.0f;
            if (past > 0.0f || time < 0.2)
                RS_hintsHideSaber(&hints_switch, 0);
            else if (time < 1.0f && distance < 40.0)
                RS_hintsShowSaber(&hints_switch, 0, 2.0f);
            if (past > 0.0f)
                roaming->state_data.pass.step = PASS_FLY_ON;
        }
        break;
    }
    case PASS_FLY_ON:
        place.u.values[0] = transform.position.u.values[0] + transform.rotation[2].u.values[0];
        place.u.values[1] = height;
        place.u.values[2] = transform.position.u.values[2] + transform.rotation[2].u.values[2];
        speed = 200.0f;
        roaming->turn_speed = 1.0f / game_frame_rate * 0.5235988f;
        if (RS_vec3DistanceFlat(&own_object->transform.position, &object->transform.position) > 100.0f)
            roaming->state_data.pass.step = PASS_FLY_BACK;
        break;
    case PASS_FLY_BACK: {
        roaming->turn_speed = 1.0f / game_frame_rate * 2.268928f; // 130 degrees per second
        speed = 200.0f;
        View *view = RS_viewGet(0);
        forward.u.values[0] = view->camera->forward[0].u.values[0];
        forward.u.values[1] = 0.0f;
        forward.u.values[2] = view->camera->forward[0].u.values[2];
        RS_vec3Normalize(&forward);
        place.RS_setAlong(view->camera->draw_position, forward, 400.0f);
        place.u.values[1] = height;
        way.RS_setDifference(own_object->transform.position, view->camera->draw_position);
        if (way.RS_dot(forward) > 70.0f) {
            roaming->state_data.pass.step = PASS_FLY_THERE;
            roaming->state_data.pass.was_behind = 0;
        }
        break;
    }
    default:
        return;
    }
    RS_roamSteerTowards(roaming, &transform, &place, 0, 0, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
    RS_roamApproachSpeedDefault(roaming, &transform, speed);
}

// The way to look for obstacles of AVOID_NOTHING: it never finds any.
int RS_roamAvoidNothing(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle)
{
    return 0;
}

// A roaming object flies past another one again and again (RS_roamUpdatePassObject).
void RS_roamStartPassObject(AIMOVEfreeRoaming *roaming, int object_handle)
{
    RS_roamChangeState(roaming, ROAMING_PASS_OBJECT);
    roaming->state_data.pass.step = PASS_FLY_THERE;
    roaming->state_data.pass.was_behind = 0;
    roaming->state_data.pass.object_handle = object_handle;
    roaming->state_data.pass.speed = roaming->speed;
    roaming->acceleration = 1.0f / game_frame_rate * 250.0f;
    roaming->high_speed = 150.0f;
    roaming->low_speed = 30.0f;
    roaming->turn_speed = 1.0f / game_frame_rate * 1.0471976f; // 60 degrees per second
    roaming->sway_strength = 0.0f;
    roaming->sway.u.values[0] = 0.0f;
    roaming->sway.u.values[1] = 0.0f;
    roaming->sway.u.values[2] = 0.0f;
}

// From now on, a roaming object that chases another one along a line may ram it.
void RS_roamChaseStartRam(AIMOVEfreeRoaming *roaming)
{
    roaming->state_data.follow_line.way = CHASE_RAM;
    roaming->state_data.follow_line.ram_step = RAM_READY;
    roaming->state_data.follow_line.side_push = 0.0f;
    roaming->turn_speed = 1.0f / game_frame_rate * 0.5235988f; // 30 degrees per second
    roaming->acceleration = 1.0f / game_frame_rate * 105.0f;
    roaming->state_data.follow_line.step_time_left = RS_randRange(2.0f, 4.0f);
    roaming->state_data.follow_line.ram_side = 0.0f;
}

// Whether a roaming object that may ram the one that it chases is in one of the last two steps of that.
int RS_roamChaseIsRamming(const AIMOVEfreeRoaming *roaming)
{
    return roaming->state_data.follow_line.way == CHASE_RAM
        && (roaming->state_data.follow_line.ram_step == RAM_SWERVES || roaming->state_data.follow_line.ram_step == RAM_TOUCHES);
}

}

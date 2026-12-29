// The class AIMOVEfreeRoaming.

class type_info;
#pragma implementation "AIMOVEfreeRoaming"

#include "ai/homing.h"
#include "ai/roaming.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/flock.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "scripts/script.h"
#include "tiles/tile_map.h"

#define RADIANS(degrees) ((degrees) * 0.017453292f) // for numbers; RS_toRadians is for variables

static const float launch_speed = 80.0f;

// Sets one of the slopes from an angle in degrees. Near 90 degrees it takes 89, so that the tangent does not get too large.
inline void RS_setStopSlope(L3Dcommon *common, int index, float degrees)
{
    if (degrees < 89.0f || degrees > 90.1f)
        common->stop_slopes[index] = tanf(RS_toRadians(degrees));
    else
        common->stop_slopes[index] = tanf(RADIANS(89.0f));
}

// Constructor of what controls an object that roams: its first values, from the level data where that says something about them. Speeds stay per second,
// as in the level data; angles become radians, and the turn speeds and the acceleration become per frame.
AIMOVEfreeRoaming::AIMOVEfreeRoaming(AIMOVE *move) : move(move), flock(0), state(0)
{
    flags = move->RS_getRoamingFlags();
    sway_time = 0.0f;
    sway_limit = -1.0f;
    sway.u.values[0] = 0.0f;
    sway.u.values[1] = 0.0f;
    sway.u.values[2] = 0.0f;
    sway_velocity.u.values[0] = 0.0f;
    sway_velocity.u.values[1] = 0.0f;
    sway_velocity.u.values[2] = 0.0f;
    state_data.attack.target.point = 0;
    state_data.attack.circling_time = 0.0f;
    lean_factor = 1.0f;
    drift_rate = 1.0f;
    drift = 0.0f;
    wingman = 0;
    saved_state = 0;
    spin = 0.0f;
    reaction_time_left = 0.0f;
    axes_time = 0.0f;
    state_data.attack.target.object_handle = NO_HANDLE;
    crash_turn = RS_aiNextCrashTurn(&ai_shared);
    player_choice = 2;
    waypoint = NO_WAYPOINT;
    nearest_player_distance = 1000000.0f;
    courage = 100.0f;
    crash_time = 0.0f;
    low_speed_change.time_left = 0.0f;
    high_speed_change.time_left = 0.0f;
    target_players = 0;
    move_time_left = 0.0f;
    has_left = 0;
    start_time_left = 0.0f;
    sway_strength = 0.0f;
    wave = 0;
    attacks_any_craft = 0;

    int parts = 0; // which ones the level data has: 1: L3DspeedPart, 2: L3DroamingPart
    L3Dobject *l3d_obj = this->move->l3d_obj;
    l3d_part = 0;
    if (l3d_obj) {
        L3DspeedPart *speeds = l3d_obj->RS_getSpeedPart();
        if (speeds) {
            parts |= 1;
            float frame_time = 1.0f / game_frame_rate;
            turn_speed = speeds->turn_speed * RS_toRadians(frame_time);
            lean = RS_toRadians(speeds->max_lean);
            speed = speeds->speed;
            low_speed = speeds->low_speed;
            high_speed = speeds->high_speed;
            acceleration = speeds->acceleration * frame_time;
        }
        L3DroamingPart *part = l3d_obj->RS_getRoamingPart();
        L3Dcommon *common = l3d_obj->RS_getCommon();
        if (part) {
            parts |= 2;
            l3d_part = part;
            if (!(flags & ROAMING_NO_SWAY))
                sway_strength = part->sway_strength;
            float turn_factor = RS_toRadians(1.0f / game_frame_rate);
            reaction_time = part->reaction_time;
            attack_turn_speed = part->attack_turn_speed * turn_factor;
            follow_turn_speed = part->follow_turn_speed * turn_factor;
            avoid_turn_factor = part->avoid_turn_factor;
            avoid_way = part->avoid_way;
            evade_chance = part->evade_chance;
            bloke_plane = part->bloke_plane;
            area = RS_l3dFromHandle(part->area);
            axes_time = part->axes_time;
            if (part->moves_on_ground) {
                flags |= ROAMING_ON_GROUND;
                this->move->RS_setHoverHeight(RS_randRange(part->min_height, part->max_height));
            }
            if (part->is_roaming)
                flags |= ROAMING_CAN_RISE;
            if (part->never_dives)
                flags |= ROAMING_NO_DIVE;
            if (part->looks_far == 1)
                flags |= ROAMING_LOOKS_FAR;
            if (part->stands_to_turn)
                flags |= ROAMING_STANDS_TO_TURN;
            if (part->leaves_to_place)
                part->leave_way = L3D_LEAVE_PLACE;
            else if (part->is_leave_place_relative)
                part->leave_way = L3D_LEAVE_FAR;
            if (part->leave_speed == 0.0f)
                part->leave_speed = high_speed;
            if (part->move_time != 0.0f)
                move_time_left = RS_randFloatMax(part->move_time + part->move_time_variation);
            attack_way = part->attack_way;
            if (common) {
                RS_setStopSlope(common, 0, part->stand_angle);
                RS_setStopSlope(common, 1, part->attack_stand_angle);
            }
            courage = part->max_courage;
            wave = RS_attackWaveFromNumber(part->attack_wave);
            attacks_any_craft = part->attacks_any_craft;
        }
    }
    if ((parts & 1) == 0) {
        turn_speed = 10.0f / game_frame_rate;
        lean = 0.0f;
        speed = 1.0f;
        low_speed = 0.0f;
        high_speed = 4.0f;
        acceleration = 1.0f;
    }
    if ((parts & 2) == 0) {
        reaction_time = 0.0f;
        attack_turn_speed = turn_speed;
        follow_turn_speed = turn_speed;
        avoid_turn_factor = 1.0f;
        avoid_way = AVOID_WITH_BALL;
        evade_chance = 64;
        bloke_plane = -1;
        area = 0;
        attack_way = 0;
    }
    RS_objUpdateNearestPlayerDist(this, &this->move->object->transform);
    if (l3d_part && nearest_player_distance < l3d_part->near_range)
        near_state = 0.0f; // as if near_script had run a while ago, see RS_roamUpdate
    else
        near_state = 2.0f; // the same with far_script
    target_heading_rate = 0.0f;
    target_pitch_rate = 0.0f;
}

// Ends what a roaming object is doing and deletes what controls it. Its flock and the others that know it are told.
void RS_roamEnd(AIMOVEfreeRoaming *roaming)
{
    if (roaming->flock)
        RS_flockRemoveMember(roaming->flock, roaming->move);
    if (roaming->wingman) {
        RS_playerLoseWingman(&ai_shared, roaming->move, roaming->wingman->player);
        delete roaming->wingman;
    }
    if (roaming->wave) {
        RS_attackWaveMemberGone(roaming->wave);
        roaming->wave = 0;
    }
    if (roaming->saved_state) {
        roaming->state = roaming->saved_state->state;
        RS_roamDropSavedState(roaming);
    }
    if (roaming->state == ROAMING_FOLLOW_LINE) {
        if (roaming->state_data.follow_line.line)
            delete roaming->state_data.follow_line.line;
    } else if (roaming->state == ROAMING_WAYPOINT || (roaming->state == ROAMING_ROUTE && roaming->state_data.target_route.step)) {
        RS_waypointReserve(roaming->state_data.waypoint.waypoint, 1);
    } else if (roaming->state == ROAMING_LINE_1) {
        delete roaming->state_data.line;
    } else if (roaming->state == ROAMING_LINE_2) {
        delete roaming->state_data.line;
    } else if (roaming->state == ROAMING_HOVER) {
        if (roaming->state_data.hover.waypoint != NO_WAYPOINT)
            RS_waypointReserve(roaming->state_data.hover.waypoint, 1);
    }
    RS_aiForgetHandle(&ai_shared, roaming);
    delete roaming;
}

// Whether a counter is what the level data asks for.
inline int RS_compareCounter(const int &counter, int comparison, int value)
{
    switch (comparison) {
    case LEAVE_AT_LEAST:
        return counter >= value;
    case LEAVE_AT_MOST:
        return counter <= value;
    }
    return 0;
}

inline float RS_groundHeight(const Transform *transform, Vec3 *normal, int bloke_plane, Room *room)
{
    return RS_groundGetHeight(transform->position.u.values[0], transform->position.u.values[1], transform->position.u.values[2], normal, bloke_plane,
                              room, NO_HANDLE, 0, 0, 0);
}

// share: 1: old_value, 0: new_value.
inline float RS_mix(float new_value, float old_value, float share) { return new_value + (old_value - new_value) * share; }

// One frame of a roaming object: does what its state says, moves it, and looks after the times, scripts and courage from its level data.
void RS_roamUpdate(AIMOVEfreeRoaming *roaming, float seconds)
{
    if (roaming->flags & ROAMING_CAN_RISE) {
        RS_roamUpdateWait(roaming);
        return;
    }
    if ((roaming->flags & (ROAMING_OFF | ROAMING_KEEP_SAVED_STATE)) == ROAMING_KEEP_SAVED_STATE) {
        RS_roamUpdateRise(roaming);
        return;
    }
    // In these states it stays on its path, or does nothing.
    if (roaming->state >= 32 && roaming->state <= 34) {
        (roaming->*roam_state_updates[roaming->state])();
        return;
    }

    if (!roaming->flock && roaming->state != ROAMING_LEAVE && roaming->state != ROAMING_DESTROYED && roaming->l3d_part
        && roaming->l3d_part->leave_counter && RS_compareCounter(level_counters[roaming->l3d_part->leave_counter & 127],
                                                                 roaming->l3d_part->leave_comparison, roaming->l3d_part->leave_value))
        roaming->RS_startLeaving();

    // Its flock must not be in its way.
    OBJflock *flock = roaming->flock;
    int is_flock_hidden;
    if (flock && roaming->state) {
        is_flock_hidden = 1;
        RS_flockHideMembers(flock);
    } else
        is_flock_hidden = 0;
    if (roaming->move->object->object_flags & OBJECT_ION_DISABLED)
        RS_roamUpdateIonDisabled(roaming);
    else if (!(roaming->flags & ROAMING_OFF))
        (roaming->*roam_state_updates[roaming->state])();
    else
        RS_roamUpdateLaunch(roaming);
    if (is_flock_hidden)
        RS_flockShowMembers(flock);

    Transform &transform = roaming->move->object->RS_changeTransform();
    RS_roamUpdateSpin(roaming, &transform);
    // Its axes are made right-angled again, and it looks whether it flies into something, but not in the first axes_time seconds.
    if (roaming->axes_time != 0.0f) {
        roaming->axes_time -= seconds;
        if (roaming->axes_time < 0.0f)
            roaming->axes_time = 0.0f;
    } else if (!(roaming->flags & (ROAMING_KEEPS_AXES | ROAMING_CAN_RISE | ROAMING_KEEP_SAVED_STATE))) {
        if (!(roaming->flags & ROAMING_SKIP_AXES)) {
            RS_transformStraighten(&transform);
            roaming->move->RS_checkCrash(&transform);
        } else
            roaming->flags ^= ROAMING_SKIP_AXES;
    }

    // In state 0 its flock moves it.
    if (roaming->state || roaming->move->object->object_flags & OBJECT_ION_DISABLED || roaming->flags & ROAMING_OFF) {
        if (roaming->flags & ROAMING_ON_GROUND) {
            Vec3 normal;
            transform.position.u.values[1] = RS_groundHeight(&transform, &normal, roaming->bloke_plane, roaming->move->room);
            transform.position.u.values[1] += roaming->move->RS_getHoverHeight();
            RS_roamFollowGround(roaming, &transform, &normal);
        }
        RS_roamMove(roaming, &transform);
    }
    if (roaming->state == ROAMING_DESTROYED)
        return;

    if (roaming->drift > 0.0f) {
        roaming->drift -= frame_seconds;
        if (roaming->drift < 0.0f)
            roaming->drift = 0.0f;
    }
    if (roaming->low_speed_change.time_left != 0.0f) {
        roaming->low_speed_change.time_left -= seconds;
        if (roaming->low_speed_change.time_left <= 0.0f)
            roaming->low_speed_change.time_left = 0.0f;
        roaming->low_speed = RS_mix(roaming->low_speed_change.new_speed, roaming->low_speed_change.old_speed,
            roaming->low_speed_change.time_left / roaming->low_speed_change.duration);
    }
    if (roaming->high_speed_change.time_left != 0.0f) {
        roaming->high_speed_change.time_left -= seconds;
        if (roaming->high_speed_change.time_left <= 0.0f)
            roaming->high_speed_change.time_left = 0.0f;
        roaming->high_speed = RS_mix(roaming->high_speed_change.new_speed, roaming->high_speed_change.old_speed,
            roaming->high_speed_change.time_left / roaming->high_speed_change.duration);
    }
    roaming->flags &= ~ROAMING_STOP;
    if (!roaming->l3d_part)
        return;

    // While it has something to fire at, it moves and stands still in turn.
    if (roaming->l3d_part->move_time != 0.0f) {
        AIfire *weapon = roaming->move->RS_getMainWeapon();
        if (!weapon || weapon->is_firing) {
            if (roaming->move_time_left > 0.0f) {
                roaming->move_time_left -= seconds;
                if (roaming->move_time_left <= 0.0f)
                    roaming->move_time_left = -(roaming->l3d_part->stop_time + RS_randFloatMax(roaming->l3d_part->stop_time_variation));
            } else {
                if (roaming->state != ROAMING_LEAVE && (!roaming->flock || roaming->flock->state != FLOCK_LEAVES))
                    roaming->flags |= ROAMING_STOP;
                if (roaming->move->RS_isStanding()) {
                    roaming->move_time_left += seconds;
                    if (roaming->move_time_left >= 0.0f) {
                        roaming->move_time_left = roaming->l3d_part->move_time + RS_randFloatMax(roaming->l3d_part->move_time_variation);
                        if (!roaming->l3d_part->may_fire_moving) {
                            weapon = roaming->move->RS_getMainWeapon();
                            if (weapon)
                                weapon->wait_time = roaming->move_time_left;
                        }
                    }
                } else if (!roaming->l3d_part->may_fire_moving) {
                    weapon = roaming->move->RS_getMainWeapon();
                    if (weapon)
                        weapon->wait_time = seconds + seconds;
                }
            }
        } else {
            roaming->move_time_left = 1.0f;
            weapon = roaming->move->RS_getMainWeapon();
            if (weapon)
                weapon->wait_time = 1.0f;
        }
    }

    // It waits for a player, and stops when one of all roaming objects has reached a player.
    int has_distance = 0;
    if (roaming->l3d_part->start_range != 0.0f && roaming->state != ROAMING_LEAVE) {
        has_distance = 1;
        roaming->nearest_player_distance = 1000000.0f;
        RS_objUpdateNearestPlayerDist(roaming, &transform);
        if (ai_shared.RS_isPlayerReached()) {
            if (roaming->start_time_left == -1.0f)
                roaming->start_time_left = roaming->l3d_part->stop_delay + RS_randFloatMax(roaming->l3d_part->stop_delay_variation);
            else if (roaming->start_time_left != 0.0f) {
                roaming->start_time_left -= frame_seconds;
                if (roaming->start_time_left <= 0.0f)
                    roaming->start_time_left = 0.0f;
            } else
                roaming->flags |= ROAMING_STOP;
        } else if (roaming->nearest_player_distance < roaming->l3d_part->start_range) {
            if (roaming->start_time_left == 0.0f) {
                roaming->start_time_left = roaming->l3d_part->start_delay + RS_randFloatMax(roaming->l3d_part->start_delay_variation);
                if (roaming->start_time_left == 0.0f)
                    roaming->start_time_left = -1.0f;
            } else if (roaming->start_time_left > 0.0f) {
                roaming->start_time_left -= frame_seconds;
                if (roaming->start_time_left <= 0.0f)
                    roaming->start_time_left = -1.0f;
                roaming->flags |= ROAMING_STOP;
            }
        } else
            roaming->flags |= ROAMING_STOP;
        int handle = roaming->move->object->handle;
        if (roaming->nearest_player_distance < roaming->l3d_part->reach_range)
            ai_shared.object_at_player = handle;
        else
            ai_shared.RS_leavePlayer(handle);
    }

    // The scripts for a player who comes near or goes away again. After each of them it takes a second until the other one can run.
    if (roaming->l3d_part->near_range != 0.0f) {
        if (!has_distance)
            RS_objUpdateNearestPlayerDist(roaming, &transform);
        if (roaming->near_state > 2.0f) {
            roaming->near_state -= seconds;
            if (roaming->near_state < 2.0f)
                roaming->near_state = 2.0f;
        } else if (roaming->near_state > 0.0f && roaming->near_state != 2.0f) {
            roaming->near_state -= seconds;
            if (roaming->near_state < 0.0f)
                roaming->near_state = 0.0f;
        }
        if (roaming->nearest_player_distance < roaming->l3d_part->near_range) {
            if (roaming->near_state == 2.0f) {
                if (roaming->l3d_part->near_script) {
                    L3Dobject *l3d_obj = roaming->move->l3d_obj;
                    RS_scriptRun(l3d_obj->RS_getAddress(roaming->l3d_part->near_script), 1, l3d_obj, l3d_obj);
                }
                roaming->near_state = 1.0f;
            }
        } else if (roaming->near_state == 0.0f) {
            if (roaming->l3d_part->far_script) {
                L3Dobject *l3d_obj = roaming->move->l3d_obj;
                RS_scriptRun(l3d_obj->RS_getAddress(roaming->l3d_part->far_script), 1, l3d_obj, l3d_obj);
            }
            roaming->near_state = 3.0f;
        }
    }

    // Its courage comes back slowly. If it has too little it leaves the fight, or gets low_courage at once.
    if (roaming->l3d_part->low_courage && roaming->courage < roaming->l3d_part->max_courage) {
        roaming->courage += roaming->l3d_part->courage_gain * frame_seconds;
        if (roaming->courage <= roaming->l3d_part->max_courage) {
            if (roaming->courage < roaming->l3d_part->low_courage) {
                if (RS_randIntMax(100) <= roaming->l3d_part->leave_chance)
                    roaming->RS_startLeaving();
                else
                    roaming->courage = roaming->l3d_part->low_courage;
            }
        } else
            roaming->courage = roaming->l3d_part->max_courage;
    }
}

// The part of what a roaming object does that is not needed in every frame. Only two states have one: ROAMING_ROUTE looks for the route to its
// target (RS_roamRefreshTargetRoute), ROAMING_HOVER chooses its next waypoint (RS_roamChooseHoverWaypoint). Returns whether its state has one.
int RS_roamUpdateInTurn(AIMOVEfreeRoaming *roaming)
{
    if (roam_state_turn_updates[roaming->state]) {
        (roaming->*roam_state_turn_updates[roaming->state])();
        return 1;
    }
    return 0;
}

// Gives a random place in an area. An area with a box can be turned; a round one gives a place in a cube that has a corner at its middle
// and is as long as its radius.
void RS_areaRandomPlace(AIMOVEfreeRoaming *, L3Dobject *area, Vec3 *result)
{
    if (area->shape == L3D_SHAPE_BOX) {
        result->u.values[0] = RS_randFloatMax(area->size.u.values[0]);
        result->u.values[1] = RS_randFloatMax(area->size.u.values[1]);
        result->u.values[2] = RS_randFloatMax(area->size.u.values[2]);

        Matrix34 matrix;
        RS_mtxFromRotX(matrix, area->rotation[0]);
        RS_mtxRotY(matrix, area->rotation[1]);
        RS_mtxRotZ(matrix, area->rotation[2]);
        result->RS_setBehind(*result, area->size, 0.5f);
        PSMTXMultVec(result, matrix, result);
        result->RS_setAlong(*result, area->size, 0.5f);
        result->RS_add(area->position);
    } else if (area->shape == L3D_SHAPE_ROUND) {
        result->u.values[0] = RS_randRange(area->position.u.values[0], area->position.u.values[0] + area->radius);
        result->u.values[1] = RS_randRange(area->position.u.values[1], area->position.u.values[1] + area->radius);
        result->u.values[2] = RS_randRange(area->position.u.values[2], area->position.u.values[2] + area->radius);
    }
}

// Lets a roaming object evade, for two to four seconds: it rolls to one side and pulls its nose up, or it turns another way, both at
// random. Then it goes on with what it did before.
void RS_roamEvade(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    if (roaming->flags & (ROAMING_CAN_RISE | ROAMING_KEEP_SAVED_STATE))
        return;

    if (roaming->state < ROAMING_FIRST_SHORT || roaming->state > ROAMING_LAST_SHORT) {
        RS_roamCreateSavedState(roaming);
        RS_roamSetSavedState(roaming, roaming->state);
    }

    if ((RS_randInt() & 0xff) < 128) {
        RS_roamChangeState(roaming, ROAMING_ROLL_AND_PITCH);
        float most = roaming->turn_speed;
        float least = most * 0.7f;
        roaming->saved_state->data.roll_and_pitch.time_left = RS_randRange(2.0f, 4.0f);
        roaming->saved_state->data.roll_and_pitch.pitch_speed = RS_randRange(-most, -least);
        roaming->saved_state->data.roll_and_pitch.roll_speed = RS_randRange(0.4f, 0.5f);
        roaming->saved_state->data.roll_and_pitch.first_roll_speed = 2.0f;
        if (roaming->flags & ROAMING_NO_DIVE)
            roaming->saved_state->data.roll_and_pitch.roll = RS_randRange(0.0f, RADIANS(60.0f));
        else
            roaming->saved_state->data.roll_and_pitch.roll = RS_randRange(RADIANS(50.0f), RADIANS(60.0f));
        if ((RS_randInt() & 0xff) < 128) {
            roaming->saved_state->data.roll_and_pitch.first_roll_speed = -roaming->saved_state->data.roll_and_pitch.first_roll_speed;
            roaming->saved_state->data.roll_and_pitch.roll_speed = -roaming->saved_state->data.roll_and_pitch.roll_speed;
        }
        return;
    }

    RS_roamChangeState(roaming, ROAMING_TURN);
    roaming->saved_state->data.turn.time_left = RS_randRange(2.0f, 4.0f);
    if ((roaming->flags & ROAMING_NO_DIVE) && (RS_randInt() & 0xff) < 64) {
        roaming->saved_state->data.turn.turn_speed = RS_randRange(0.0f, RADIANS(1.3f));
        roaming->saved_state->data.turn.pitch_speed = RS_randRange(RADIANS(0.5f), RADIANS(1.3f));
        if ((RS_randInt() & 0xff) < 128)
            roaming->saved_state->data.turn.turn_speed = -roaming->saved_state->data.turn.turn_speed;
    } else {
        float turn = RS_randRange(RADIANS(0.4f), RADIANS(0.8f));
        if ((RS_randInt() & 0xff) < 128)
            turn = -turn;
        turn += roaming->turn;
        if (turn > roaming->turn_speed)
            turn = roaming->turn_speed;
        else if (turn < -roaming->turn_speed)
            turn = -roaming->turn_speed;
        if (RS_abs(turn) < RADIANS(0.7f)) {
            if (turn < 0.0f)
                turn = RADIANS(-0.7f);
            else
                turn = RADIANS(0.7f);
        }
        roaming->saved_state->data.turn.turn_speed = turn;
        roaming->saved_state->data.turn.pitch_speed = RS_randRange(0.0f, RADIANS(0.1f));
    }
    if ((RS_randInt() & 0xff) < 128)
        roaming->saved_state->data.turn.pitch_speed = -roaming->saved_state->data.turn.pitch_speed;
    if ((RS_randInt() & 0xff) < 128) {
        float roll = RS_randRange(2.0f, 4.0f);
        if ((RS_randInt() & 0xff) < 128)
            roll = -roll;
        roaming->saved_state->data.turn.roll_speed = roll;
    } else
        roaming->saved_state->data.turn.roll_speed = 0.0f;
}

extern "C" {

// Launches a roaming object: for half a second it goes straight on at full speed. If it comes from another object, such as a big
// ship, that object's velocity is added. For a second it drifts a lot, so it takes time to turn away.
void RS_roamLaunch(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    roaming->launch_time = 0.5f;
    roaming->flags |= ROAMING_OFF | ROAMING_KEEP_SAVED_STATE;
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    roaming->flags &= ~ROAMING_STOP;
    transform.speed = launch_speed;
    transform.velocity.RS_setScaled(transform.rotation[2], launch_speed);

    L3Dspawner *spawner;
    if (roaming->flock)
        spawner = roaming->flock->spawner;
    else
        spawner = roaming->move->spawner;
    if (spawner && spawner->carrier_id) {
        R3Object *carrier = 0;
        int handle;
        if (RS_scriptResolveId(&handle, 1, spawner->carrier_id, 0) == 1)
            carrier = RS_handleToObject(handle);
        if (carrier)
            transform.velocity.RS_add(carrier->transform.velocity);
    }
    roaming->drift = 1.0f;
    roaming->drift_rate = 0.01f;
    object->RS_applyTransform();
}

// Lets a roaming object leave the fight (ROAMING_LEAVE). The level data says where it goes: to a place, far away in any direction, to
// a place in an area, or to the nearest waypoint for the defence. If that does not work it goes to a fixed place far away.
void RS_roamStartLeaving(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED || roaming->state == ROAMING_LEAVE)
        return;
    roaming->has_left = 1;
    RS_roamChangeState(roaming, ROAMING_LEAVE);

    L3Dobject *l3d_obj = roaming->move->l3d_obj;
    L3DroamingPart *part = l3d_obj ? l3d_obj->RS_getRoamingPart() : 0;
    roaming->state_data.leave.waypoint = NO_WAYPOINT;
    if (part) {
        switch (part->leave_way) {
        case L3D_LEAVE_PLACE:
            if (roaming->flock && roaming->flock->l3d_obj)
                roaming->state_data.leave.place = roaming->flock->l3d_obj->position;
            else
                roaming->state_data.leave.place = l3d_obj->position;
            return;
        case L3D_LEAVE_FAR: {
            float angle = RS_randFloatMax(6.2831855f);
            roaming->state_data.leave.place.u.values[0] = sinf(angle) * 1000.0f;
            roaming->state_data.leave.place.u.values[2] = cosf(angle) * 1000.0f;
            roaming->state_data.leave.place.u.values[1] = 0.0f;
            return;
        }
        case L3D_LEAVE_AREA: {
            L3Dobject *area = RS_l3dFromHandle(part->leave_area);
            if (area) {
                RS_areaRandomPlace(roaming, area, &roaming->state_data.leave.place);
            } else {
                roaming->state_data.leave.place.u.values[0] = 10000.0f;
                roaming->state_data.leave.place.u.values[1] = 100.0f;
                roaming->state_data.leave.place.u.values[2] = 0.0f;
            }
            return;
        }
        case L3D_LEAVE_WAYPOINT: {
            int flags = RS_roamGetWaypointFlags(roaming);
            int nearest = RS_waypointFindNearest(&roaming->move->object->transform.position, flags, 10000000.0f);
            roaming->state_data.leave.waypoint = RS_waypointFindNearestByRoute(nearest, flags | WAYPOINT_DEFENCE, flags);
            if (roaming->state_data.leave.waypoint != NO_WAYPOINT) {
                RS_roamFindRoute(roaming, roaming->state_data.leave.waypoint, &roaming->state_data.leave.route, 0.0f, 0, 0);
                return;
            }
            RS_debugPrint("\x1b[31mLD Fixable: Error! No defence waypoints reachable from %d!\n", nearest);
            break;
        }
        default:
            return;
        }
    }
    roaming->state_data.leave.place.u.values[0] = 10000.0f;
    roaming->state_data.leave.place.u.values[1] = 100.0f;
    roaming->state_data.leave.place.u.values[2] = 0.0f;
}

// For how many seconds it weaves; it turns another way at once.
inline void RS_setWeaveTime(AIMOVEfreeRoaming *roaming, float time)
{
    roaming->saved_state->data.weave.time_left = time;
    roaming->saved_state->data.weave.change_time = 0.0f;
}

// Something has hit a roaming object. health: how much it has left; -1: it was an ion weapon or somebody of
// its own side. It spins, away from the shot, and may evade. If its health is low by now it leaves the fight. A message from a script removes it.
void RS_roamReactToHit(AIMOVEfreeRoaming *roaming, Message *message, int health)
{
    if (message->type == MESSAGE_FROM_SCRIPT) {
        RS_objectRemove(roaming->move->object);
        return;
    }

    const Vec3 *direction = message->direction;
    if (!health || roaming->state == ROAMING_WAIT)
        return;

    if (health != -1) {
        float spin = roaming->move->RS_getHitSpin();
        if (spin != 0.0f && message->hit && direction) {
            Vec3 axis;
            axis.RS_setDifference(message->hit->position, roaming->move->object->transform.position);
            RS_vec3Normalize(&axis);
            RS_vec3Cross(&axis, &axis, direction);
            RS_vec3Normalize(&axis);
            RS_roamStartSpin(roaming, &axis, spin);
        }
    }

    if ((RS_randInt() & 0xff) < roaming->evade_chance) {
        if ((RS_randInt() & 0xff) < 128) {
            if (roaming->state != ROAMING_UNK_35 && roaming->state != ROAMING_DESTROYED) {
                if (roaming->state < ROAMING_FIRST_SHORT || roaming->state > ROAMING_LAST_SHORT) {
                    RS_roamCreateSavedState(roaming);
                    RS_roamSetSavedState(roaming, roaming->state);
                }
                RS_roamChangeState(roaming, ROAMING_WEAVE);
                RS_setWeaveTime(roaming, RS_randRange(4.0f, 6.0f));
            }
        } else
            RS_roamEvade(roaming);
    }
    RS_roamLeaveFight(roaming);
}

// Whether the object has less health than the one with which it leaves.
inline int RS_isHealthLow(R3Object *object, const L3DroamingPart *part)
{
    int is_low = 0;
    float share;
    if (object->max_health > 0)
        share = (float)object->health / (float)object->max_health;
    else
        share = 1.0f;
    if ((int)(share * 100.0f) < part->leave_health)
        is_low = 1;
    return is_low;
}

// Lets a roaming object leave the fight, and its flock, if it has less health than the level data says. Before that it runs a script.
void RS_roamLeaveFight(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_LEAVE || roaming->has_left)
        return;
    if (roaming->flock && roaming->flock->state == FLOCK_LEAVES)
        return;

    L3DroamingPart *part = roaming->move->l3d_obj ? roaming->move->l3d_obj->RS_getRoamingPart() : 0;
    if (part && RS_isHealthLow(roaming->move->object, part)) {
        RS_roamRunLeaveScript(roaming);
        if (part->leave_way != L3D_LEAVE_NOT) {
            roaming->RS_startLeaving();
            if (roaming->flock) {
                RS_flockRemoveMember(roaming->flock, roaming->move);
                roaming->flock = 0;
            }
        }
    }
}

// Moves one member of a flock that flies, for one frame: to its place in the flock, as fast as the member in front of it. When that place is far behind or to
// the side it only flies slowly, and it catches up when the place is far ahead.
//
// flags: see FLOCK_MOVE_... x, y, z: its place. heading: the way that it points now, in radians. fast_speed: to catch up.
void RS_roamMoveInFlockFlying(AIMOVEfreeRoaming *roaming, int flags, int member, float x, float y, float z, float seconds, float fast_speed,
    float slow_speed, float turn_speed, float acceleration, float heading)
{
    R3Object *object = roaming->move->object;
    Transform *transform = &object->RS_changeTransform();
    RS_roamMove(roaming, transform);
    RS_roamRemoveSway(roaming, transform);
    float spacing = roaming->flock->spacing;
    float width = member == 0 ? roaming->flock->width : 0.0f;
    AIMOVE **members = roaming->flock->members;

    unsigned char is_blocked;
    float away_heading;
    float is_too_near;
    RS_flockCheckNeighbours(roaming->flock, object, member, &is_blocked, &away_heading, &is_too_near);
    float way_x = x - transform->position.u.values[0];
    float way_y = y - transform->position.u.values[1];
    float way_z = z - transform->position.u.values[2];
    float distance = RS_sqrt(way_x * way_x + way_y * way_y + way_z * way_z);
    float way_heading = RS_directionGetHeading(way_x, way_z);
    float wanted_pitch = RS_directionGetPitch(way_x, way_y, way_z);
    float wanted_heading = way_heading;
    float near_distance = spacing * 0.9f;
    if (is_too_near != 0.0f)
        wanted_heading = away_heading;
    float difference = RS_abs(RS_angleDifference(heading, wanted_heading));
    float pitch = RS_transformGetPitch(transform);
    RS_roamSway(roaming, transform, &wanted_heading, &wanted_pitch, heading, pitch);
    RS_roamTurnToHeading(roaming, transform, &roaming->turn, wanted_heading, heading, seconds, turn_speed);
    float climb = RS_roamTurnToPitch(roaming, transform, wanted_pitch, pitch, seconds, turn_speed);
    if (flags & FLOCK_MOVE_AVOIDS_ALL)
        RS_roamAvoidObstacles(roaming, transform, &roaming->turn, &climb, width, 0);
    else if (!(flags & FLOCK_MOVE_AVOIDS_NOTHING))
        RS_roamAvoidPlayersOnly(roaming, transform, &roaming->turn, &climb, 0);
    RS_roamLeanIntoTurnFromTransform(roaming, transform, roaming->turn);

    Transform *ahead = RS_flockGetFrontTransform(roaming->flock, member, roaming->flock->formation, 0);
    float speed;
    if (member != 0) {
        if (ahead)
            speed = ahead->speed;
        else if (members[0]->object)
            speed = members[0]->object->transform.speed;
        else
            speed = roaming->flock->transform.speed;
    } else {
        speed = roaming->flock->transform.speed;
    }
    if (is_blocked) {
        speed = slow_speed;
    } else if (difference > RADIANS(90.0f)) {
        speed = slow_speed;
    } else {
        if (difference > RADIANS(5.0f)) {
            speed *= 0.9f;
            if (speed < slow_speed)
                speed = slow_speed;
        }
        float current_speed = transform->speed;
        float brake = acceleration * game_frame_rate;
        float time = (current_speed - speed) / brake;
        float braking_distance = speed * time + 0.5f * brake * time * time;
        if (distance < near_distance) {
            speed -= (near_distance - distance) / near_distance * (speed - slow_speed);
        } else if (distance >= braking_distance + near_distance) {
            // Farther away: it goes fast until half of its own acceleration is just enough to slow down in time.
            brake = roaming->acceleration * game_frame_rate * 0.5f;
            time = (current_speed - speed) / brake;
            braking_distance = speed * time + 0.5f * brake * time * time;
            if (distance < braking_distance + near_distance)
                acceleration = roaming->acceleration;
            else
                speed = fast_speed;
        }
    }
    RS_roamApproachSpeed(roaming, transform, speed, acceleration);
    RS_transformStraighten(transform);
    object->RS_applyTransform();
}

// Puts a roaming object on the ground, at the height at which it hovers. normal: gets the direction that the ground faces.
inline void RS_putOnGround(AIMOVEfreeRoaming *roaming, Transform *transform, Vec3 *normal)
{
    transform->position.u.values[1] = RS_groundGetHeight(transform->position.u.values[0], transform->position.u.values[1],
        transform->position.u.values[2], normal, roaming->bloke_plane, roaming->move->room, NO_HANDLE, 0, 1, 0);
    transform->position.u.values[1] += roaming->move->RS_getHoverHeight();
}

// Moves one member of a flock that goes along the ground, for one frame. The same as RS_roamMoveInFlockFlying otherwise, but while the leader is blocked the
// others go at their usual speed, and it heads for a point 10 ahead of its place.
//
// flags: see FLOCK_MOVE_... is_leader_blocked: the first member sets it for the others. x, z: its place. heading: the way that it points now, in radians.
// fast_speed: to catch up.
void RS_roamMoveInFlockOnGround(AIMOVEfreeRoaming *roaming, int flags, int member, int *is_leader_blocked, float x, float z, float seconds,
                                float fast_speed, float slow_speed, float turn_speed, float acceleration, float heading)
{
    R3Object *object = roaming->move->object;
    Transform *transform = &object->RS_changeTransform();
    RS_roamMove(roaming, transform);
    Vec3 normal;
    RS_putOnGround(roaming, transform, &normal);
    AIMOVE **members = roaming->flock->members;
    if (member == 0)
        *is_leader_blocked = 0;

    unsigned char is_blocked;
    float away_heading;
    float is_too_near;
    RS_flockCheckNeighbours(roaming->flock, object, member, &is_blocked, &away_heading, &is_too_near);
    float way_x = x - transform->position.u.values[0];
    float way_z = z - transform->position.u.values[2];
    way_x += transform->rotation[2].u.values[0] * 10.0f;
    way_z += transform->rotation[2].u.values[2] * 10.0f;
    float width;
    float distance = RS_sqrt(way_x * way_x + way_z * way_z);
    float wanted_heading = RS_directionGetHeading(way_x, way_z);
    float spacing = roaming->flock->spacing;
    if (member == 0)
        width = roaming->flock->width;
    else
        width = 0.0f;
    float near_distance = spacing * 0.9f;
    if (is_too_near != 0.0f)
        wanted_heading = away_heading;
    float difference = RS_abs(RS_angleDifference(heading, wanted_heading));
    RS_roamTurnToHeading(roaming, transform, &roaming->turn, wanted_heading, heading, seconds, turn_speed);
    float climb = 0.0f;
    if (flags & FLOCK_MOVE_AVOIDS_ALL)
        RS_roamAvoidObstacles(roaming, transform, &roaming->turn, &climb, width, 0);
    else
        RS_roamAvoidPlayersOnly(roaming, transform, &roaming->turn, &climb, 0);
    if (roaming->lean != 0.0f)
        RS_roamLeanIntoTurnFromTransform(roaming, transform, roaming->turn);

    Transform *ahead = RS_flockGetFrontTransform(roaming->flock, member, roaming->flock->formation, 0);
    float speed;
    if (member == 0)
        speed = roaming->flock->transform.speed;
    else if (*is_leader_blocked)
        speed = roaming->speed;
    else if (ahead)
        speed = ahead->speed;
    else
        speed = members[0]->object->transform.speed;
    float least_speed = slow_speed;
    if (roaming->flags & ROAMING_STANDS_TO_TURN)
        slow_speed = 0.0f;
    if (speed < slow_speed)
        speed = slow_speed;
    if (roaming->flags & ROAMING_STANDS_IN_FLOCK) {
        speed = 0.0f;
    } else if (is_blocked) {
        speed = slow_speed;
        if (member == 0)
            *is_leader_blocked = 1;
    } else if (roaming->l3d_part && roaming->l3d_part->stand_angle != 0.0f && difference > RS_toRadians(roaming->l3d_part->stand_angle)) {
        speed = slow_speed;
    } else if (difference > RADIANS(90.0f)) {
        speed = slow_speed;
    } else {
        if (difference > RADIANS(5.0f)) {
            speed *= 0.9f;
            if (speed < slow_speed)
                speed = slow_speed;
        }
        distance -= 10.0f;
        if (distance < near_distance)
            speed -= (near_distance - distance) / (near_distance + 10.0f) * (speed - slow_speed);
        else if (distance < near_distance * 2.0f + 10.0f)
            speed += (distance - near_distance) / (near_distance + 10.0f) * (fast_speed - speed);
        else if (difference <= RADIANS(15.0f))
            speed = fast_speed;
    }
    if (roaming->flags & ROAMING_STANDS_TO_TURN && speed < least_speed)
        speed = 0.0f;
    RS_roamApproachSpeed(roaming, transform, speed, acceleration);
    RS_roamFollowGround(roaming, transform, &normal);
    RS_transformSetLevel(transform);
    object->RS_applyTransform();
}

// The leader of a flock attacks his target if it is near enough for his weapons.
inline void RS_attackInRange(AIMOVEfreeRoaming *leader, float distance)
{
    float range = RS_roamGetAttackDistance(leader->move);
    RS_roamAttackNearTarget(leader, leader->flock->free_roaming, distance, range);
}

// Updates the leader of a flock that attacks, for one frame: he goes to his target and attacks it when it is in range, in the way that his own attack_way
// says. If there is no target the flock goes back to its path, if it has one.
//
// width: of the flock.
void RS_roamLeadFlockAttack(AIMOVEfreeRoaming *roaming, float width)
{
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    if (roaming->state == 0) {
        float distance;
        int has_target = RS_roamChaseTarget(roaming, &transform, width, &distance);
        if (roaming->flags & ROAMING_ON_GROUND) {
            Vec3 normal;
            RS_putOnGround(roaming, &transform, &normal);
            RS_roamFollowGround(roaming, &transform, &normal);
        }
        if (!has_target) {
            if (roaming->flock && roaming->flock->path)
                RS_flockReturnToPath(roaming->flock);
        } else {
            RS_attackInRange(roaming, distance);
        }
        RS_roamMove(roaming, &transform);
        object->RS_applyTransform();
    } else if (roaming->state == 1) { // UNUSED: nothing starts this state
        RS_roamUpdateTurn(roaming, width);
        R3Object *object = roaming->move->object;
        RS_roamMove(roaming, &transform);
        object->RS_applyTransform();
    }
}

// 1 / x, or 1 for 0.
inline float RS_reciprocal(float x)
{
    if (x != 0.0f)
        return 1.0f / x;
    return 1.0f;
}

// Turns a roaming object towards a place for one frame, around obstacles too, and lets it lean into the turn. Returns how far ahead of it the place is.
//
// width: how much room it keeps besides its size, see RS_roamAvoidObstaclesWithBall. has_no_sway: the caller has taken the sway off already. is_attacking:
// which of the two stop_slopes counts. The other parameters are described in character.h.
float RS_roamSteerTowards(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *place, float *distance_aside, int *is_avoiding, float width,
    float turn_speed, int has_no_sway, unsigned char *obstacle, int is_attacking, float roll_change, float *roll)
{
    Matrix34 matrix;
    Quaternion rotation;
    Vec3 way;
    Transform upright; // the same without its lean
    Vec3 seen;
    float seconds = frame_seconds;
    if (!(roaming->flags & ROAMING_ON_GROUND) && !has_no_sway)
        RS_roamRemoveSway(roaming, transform);
    float old_roll;
    float pitch;
    float heading;
    RS_transformGetAngles(transform, &old_roll, &pitch, &heading);
    if (roll)
        *roll = old_roll;

    // The place as the object sees it when it does not lean.
    upright = *transform;
    RS_mtxRotateLocalAxisDeg(&upright, 2, RS_toDegrees(old_roll));
    Mtx43ToMtxScaled(&upright, matrix);
    RS_quatFromMtx(&rotation, matrix);
    rotation.x = -rotation.x;
    rotation.y = -rotation.y;
    rotation.z = -rotation.z;
    way.u.values[0] = place->u.values[0] - transform->position.u.values[0];
    way.u.values[1] = place->u.values[1] - transform->position.u.values[1];
    way.u.values[2] = place->u.values[2] - transform->position.u.values[2];
    RS_vec3RotateByQuat(&seen, &way, &rotation);
    float scale = RS_reciprocal(seen.u.values[2]);

    float distance = 0.0f; // the square of it, first
    float most;
    if (turn_speed != ROAMING_OWN_TURN_SPEED) {
        distance = seen.u.values[0] * seen.u.values[0] + seen.u.values[1] * seen.u.values[1] + seen.u.values[2] * seen.u.values[2];
        if (seen.u.values[2] > 0.0f && distance < 500.0f * 500.0f)
            most = turn_speed;
        else
            most = roaming->turn_speed;
    } else {
        most = roaming->turn_speed;
    }
    if (roaming->flags & ROAMING_TURNS_FAST) {
        PLAYER *player = player_manager->RS_getPlayer(0);
        if (!ai_shared.is_enemy_behind || (player && player->RS_getCameraManager()->RS_isInCockpitView()))
            roaming->flags &= ~ROAMING_TURNS_FAST;
        else
            most = 1.0f / game_frame_rate * RADIANS(200.0f);
    }
    if (roaming->flags & ROAMING_PASSES_PLACE && seen.u.values[2] < 0.0f) {
        // The place is behind it, and nearer than half a circle would be long: it flies straight on until it is farther away.
        if (turn_speed == ROAMING_OWN_TURN_SPEED)
            distance = seen.u.values[0] * seen.u.values[0] + seen.u.values[1] * seen.u.values[1] + seen.u.values[2] * seen.u.values[2];
        distance = RS_sqrt(distance);
        if (distance < transform->speed * (3.1415927f / (roaming->turn_speed * game_frame_rate)))
            most = 0.0f;
    }
    if (roaming->flags & ROAMING_TURNS_BY_SPEED) {
        float share = transform->speed / roaming->speed;
        most *= share * share;
    }
    seen.u.values[0] *= scale;
    seen.u.values[1] *= scale;
    if (distance_aside)
        *distance_aside = RS_sqrt(seen.u.values[0] * seen.u.values[0] + seen.u.values[1] * seen.u.values[1]);

    if (roaming->l3d_part && roaming->l3d_part->stand_angle != 0.0f && roaming->move->l3d_obj) {
        L3Dcommon *common = roaming->move->l3d_obj->RS_getCommon();
        if (common) {
            float slope = RS_abs(seen.u.values[0]);
            if (scale < 0.0f)
                slope = -slope;
            float stop_slope = common->RS_getStopSlope(is_attacking);
            if ((slope >= 0.0f && stop_slope >= 0.0f && stop_slope < slope) || (slope < 0.0f && (stop_slope > 0.0f || stop_slope < slope)))
                roaming->flags |= ROAMING_STOP;
        }
    }

    float turn = seen.u.values[0] * 0.4f;
    if (turn > most)
        turn = most;
    else if (turn < -most)
        turn = -most;
    float climb = -seen.u.values[1] * 0.4f;
    if (seen.u.values[2] < 0.0f) {
        // The place is behind it: it turns as fast as it can and gets level. scale has turned the sign of turn round.
        if (turn > 0.0f)
            turn = -most;
        else
            turn = most;
        climb = pitch * 0.2f;
        if (distance_aside)
            *distance_aside = 100000.0f;
    }
    if (climb > most)
        climb = most;
    else if (climb < -most)
        climb = -most;
    roaming->turn = turn;
    if (!(roaming->flags & ROAMING_ON_GROUND))
        RS_roamSway(roaming, transform, &roaming->turn, &climb, 0.0f, 0.0f);
    RS_transformRotateAxisDeg(transform, &y_vector, RS_toDegrees(roaming->turn * seconds * game_frame_rate));
    RS_transformRotateAxisDeg(transform, &upright.rotation[0], RS_toDegrees(climb * seconds * game_frame_rate));
    if (!(roaming->flags & ROAMING_ON_GROUND))
        RS_transformStraighten(transform);
    else
        RS_transformSetLevel(transform);

    int avoids;
    if ((roaming->flags & (ROAMING_TURNS_FAST | ROAMING_AVOIDS_OBSTACLES)) == ROAMING_AVOIDS_OBSTACLES)
        avoids = RS_roamAvoidObstacles(roaming, transform, &roaming->turn, &climb, width, obstacle);
    else
        avoids = 0;
    if (is_avoiding)
        *is_avoiding = avoids;

    if ((roaming->state == ROAMING_CHASE || (roaming->flock && roaming->flock->state == FLOCK_ATTACKS))
        && roaming->flags & ROAMING_NOTICES_CIRCLES && most != 0.0f) {
        if (seen.u.values[2] < 100.0f && RS_abs(roaming->turn / most) > 0.7f)
            roaming->state_data.attack.circling_time += seconds;
        else
            roaming->state_data.attack.circling_time = 0.0f;
        roaming->state_data.attack.roll = old_roll;
    }
    if (roll_change != 0.0f) {
        old_roll += roll_change;
        if (old_roll < 0.0f)
            old_roll += 6.2831855f;
        else if (old_roll >= 6.2831855f)
            old_roll -= 6.2831855f;
    }
    RS_roamLeanIntoTurn(roaming, transform, roaming->turn, old_roll);
    return seen.u.values[2];
}

// Lets a hovering object lean the way it moves, like a helicopter: to the side and forwards, up to 45 degrees.
void RS_roamHoverLean(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    float roll;
    float pitch;
    float heading;
    RS_transformGetAngles(transform, &roll, &pitch, &heading);
    if (roll > 3.14159265f)
        roll -= 6.28318531f;

    Vec3 way;
    way.u.values[0] = transform->velocity.u.values[0];
    way.u.values[1] = 0.0f;
    way.u.values[2] = transform->velocity.u.values[2];
    Transform upright = *transform;
    RS_transformSetUpright(&upright);

    float wanted = way.RS_dot(upright.rotation[0]) / roaming->speed;
    if (wanted > RADIANS(45.0f))
        wanted = RADIANS(45.0f);
    else if (wanted < -RADIANS(45.0f))
        wanted = -RADIANS(45.0f);
    float change = roll - wanted;
    float most = frame_seconds * RADIANS(90.0f);
    if (change > most)
        change = most;
    else if (change < -most)
        change = -most;
    RS_mtxRotateLocalAxisDeg(transform, 2, RS_toDegrees(change));

    float forward = -way.RS_dot(upright.rotation[2]) / roaming->speed;
    if (forward > RADIANS(45.0f))
        forward = RADIANS(45.0f);
    else if (forward < -RADIANS(45.0f))
        forward = -RADIANS(45.0f);
    change = pitch - forward;
    most = frame_seconds * RADIANS(90.0f);
    if (change > most)
        change = most;
    else if (change < -most)
        change = -most;
    RS_mtxRotateLocalAxisDeg(transform, 0, RS_toDegrees(change));
    RS_transformStraighten(transform);
}

// Turns a hovering object to a place, for one frame: the further away from it the object points, the faster it turns.
void RS_roamHoverTurnTo(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *place)
{
    RS_roamRemoveSway(roaming, transform);

    float most = roaming->turn_speed;
    Matrix34 matrix;
    Quaternion rotation;
    Transform upright;
    Vec3 way;
    Vec3 local; // the way to the place, as the object sees it when it does not lean
    float roll;
    float pitch;
    float heading;
    float climb;
    RS_transformGetAngles(transform, &roll, &pitch, &heading);
    upright = *transform;
    RS_mtxRotateLocalAxisDeg(&upright, 2, RS_toDegrees(roll));
    Mtx43ToMtxScaled(&upright, matrix);
    RS_quatFromMtx(&rotation, matrix);
    // Turned around: from the world to the object.
    rotation.x = -rotation.x;
    rotation.y = -rotation.y;
    rotation.z = -rotation.z;
    way.u.values[0] = place->u.values[0] - transform->position.u.values[0];
    way.u.values[1] = place->u.values[1] - transform->position.u.values[1];
    way.u.values[2] = place->u.values[2] - transform->position.u.values[2];
    RS_vec3RotateByQuat(&local, &way, &rotation);

    float turn = local.u.values[0] * 0.4f;
    if (turn > most)
        turn = most;
    else if (turn < -most)
        turn = -most;
    climb = -local.u.values[1] * 0.4f;
    if (local.u.values[2] < 0.0f) {
        // The place is behind it: it turns as fast as it can and gets level.
        if (turn < 0.0f)
            turn = -most;
        else
            turn = most;
        climb = pitch * 0.2f;
    }
    if (climb > most)
        climb = most;
    else if (climb < -most)
        climb = -most;

    roaming->turn = turn;
    RS_roamSway(roaming, transform, &roaming->turn, &climb, 0.0f, 0.0f);
    RS_transformRotateAxisDeg(transform, &y_vector, RS_toDegrees(roaming->turn * frame_seconds * game_frame_rate));
    RS_transformRotateAxisDeg(transform, &upright.rotation[0], RS_toDegrees(climb * frame_seconds * game_frame_rate));
    RS_roamLeanIntoTurn(roaming, transform, roaming->turn, roll);
    RS_transformStraighten(transform);
}

// The same as RS_roamGetTarget: the target of the first weapon, or the nearest one if that is gone.
inline R3Object *RS_findTarget(AIMOVEfreeRoaming *roaming, WeaponTarget **result)
{
    WeaponTarget found;
    R3Object *object = 0;
    WeaponTarget *target = RS_aiGetWeaponTarget(roaming->move);
    if (!target || !(object = RS_handleToObject(target->object_handle))) {
        target = &found;
        if (RS_aiFindWeaponTarget(roaming->move, target))
            object = RS_handleToObject(found.object_handle);
    }
    if (result)
        *result = target;
    return object;
}

// Lets a roaming object fly at its target until that is in range, and keeps the speed that it needs for that. An object without a target
// chooses one first. One that is far behind a player and out of view may be put far ahead of him, beside what he sees, or right behind him. Returns 0 if
// there is no target.
int RS_roamChaseTarget(AIMOVEfreeRoaming *roaming, Transform *transform, float width, float *distance_result)
{
    Vec3 place;
    Vec3 way;
    Sphere sphere; // around the target; and its center first for a place that the object may be moved to
    Vec3 axis;
    Vec3 to_place;
    GroundHit hit;
    float seconds = frame_seconds;
    R3Object *target = RS_handleToObject(roaming->state_data.attack.target.object_handle);
    if (!target) {
        int point = 0;
        if (roaming->target_players == 3) {
            int count = roaming->flock ? roaming->flock->member_count : 1;
            int player = RS_choosePlayerToAttack(&ai_shared, roaming->player_choice, count);
            if (player != -1)
                target = player_manager->RS_getObject(player);
        }
        if (!target) {
            WeaponTarget *found;
            target = RS_findTarget(roaming, &found);
            if (!target) {
                if (roaming->attacks_any_craft) {
                    // Any object of the other side, the nearest one or one that is less than 500 away.
                    int type = roaming->move->object->affiliation == 2 ? GRP_AI_REBEL_CRAFTS : GRP_AI_IMPERIAL_CRAFTS;
                    float nearest_distance = 10000000.0f;
                    ObjectIterator iterator;
                    int handle = RS_objectIterFirst(type, &iterator);
                    int nearest = handle;
                    for (; handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
                        R3Object *object = RS_handleToObject(handle);
                        if (object) {
                            float distance = RS_vec3Distance(&object->transform.position, &transform->position);
                            if (distance < nearest_distance) {
                                nearest_distance = distance;
                                nearest = handle;
                                if (nearest_distance < 500.0f)
                                    break;
                            }
                        }
                    }
                    roaming->state_data.attack.target.object_handle = nearest;
                    target = RS_handleToObject(nearest);
                }
                if (!target)
                    return 0;
            }
            point = found->point;
        }
        roaming->state_data.attack.target.object_handle = target->handle;
        roaming->state_data.attack.target.point = point;
    }

    RS_roamRemoveSway(roaming, transform);
    const Transform &player_transform = target->RS_seeTransform();
    float angle;
    RS_transformGetAngleTo(transform, &angle, &target->transform.rotation[2], 2);
    float least_distance; // nearer than this it turns away
    if (!(roaming->flags & ROAMING_ON_GROUND)) {
        least_distance = 40.0f;
        if (RS_abs(angle) > 80.0f)
            least_distance += RS_abs(angle);
    } else {
        least_distance = current_game->has_no_landscape ? 20.0f : 2.0f;
    }
    way.RS_setDifference(transform->position, target->transform.position);
    float distance = RS_vec3Length(&way);
    if (distance_result)
        *distance_result = distance;
    float range = RS_roamGetAttackDistance(roaming->move);
    float near_distance = range * 0.8f;

    if (roaming->l3d_part && roaming->l3d_part->may_be_moved && player_manager->RS_isPlayer(roaming->state_data.attack.target.object_handle)) {
        int is_moved = 0;
        if (!RS_playerAddPursuer(&ai_shared, roaming->state_data.attack.target.object_handle)
            && player_transform.rotation[2].RS_dot(way) < -60.0f && !RS_sphereInAnyView(&transform->position,
                5.0f) && RS_aiMayMoveNearPlayer(&ai_shared)) {
            int player = RS_playerIndexFromHandle(&ai_shared, roaming->state_data.attack.target.object_handle);
            int view_count = RS_viewGetCount();
            if (player < view_count) {
                // A place far ahead of the player, just outside the picture.
                ViewCamera *camera = RS_viewGet(player)->camera;
                float slope = camera->view_angle;
                slope = tanf(slope * RADIANS(0.5f)); // of half the angle
                float ahead = ai_shared.RS_getMoveDistance();
                sphere.center.RS_setAlong(player_transform.position, player_transform.rotation[2], ahead);
                ahead += RS_vec3Distance(&player_transform.position, &camera->draw_position) + 10.0f;
                float side = 50.0f;
                side = RS_randRange(-side, side);
                if (side < 0.0f)
                    side -= ahead * slope;
                else
                    side += ahead * slope;
                axis.u.values[0] = player_transform.rotation[0].u.values[0];
                axis.u.values[1] = 0.0f;
                axis.u.values[2] = player_transform.rotation[0].u.values[2];
                if (RS_vec3Normalize(&axis) < 0.001f)
                    axis = player_transform.rotation[0];
                sphere.center.RS_addScaled(axis, side);
                sphere.center.u.values[1] += RS_randRange(-50.0f, 50.0f);
                to_place.RS_setDifference(sphere.center, player_transform.position);
                float length = RS_vec3Normalize(&to_place);
                int target_handle = roaming->state_data.attack.target.object_handle;
                if (!RS_collideSweep(&player_transform.position, &to_place, length, 2.0f, RAY_USUAL, &hit, move_near_player_blocker_types, 1, &target_handle,
                                     1) && !RS_sphereInAnyView(&sphere.center, 5.0f)) {
                    transform->position = sphere.center;
                    transform->rotation[2] = player_transform.rotation[2];
                    transform->rotation[1] = player_transform.rotation[1];
                    transform->rotation[0] = player_transform.rotation[0];
                    float turn = RS_randRange(0.0f, 90.0f);
                    if (side < 0.0f)
                        RS_transformRotateAxisDeg(transform, &transform->rotation[1], turn);
                    else
                        RS_transformRotateAxisDeg(transform, &transform->rotation[1], -turn);
                    is_moved = 1;
                }
            }
        }
        if (!is_moved && ai_shared.RS_isEnemyBehindWanted() && !RS_modelInstanceGetVisibleViews(roaming->move->object->model_handle)) {
            PLAYER *player = player_manager->RS_getPlayer(0);
            if (player && !player->RS_getCameraManager()->RS_isInCockpitView() && !ai_shared.is_enemy_behind) {
                // Right behind the player, and as fast as he is.
                sphere.center.RS_setAlong(player_transform.position, player_transform.rotation[2], -100.0f);
                if (!RS_sphereInAnyView(&sphere.center, 5.0f)) {
                    transform->rotation[2] = player_transform.rotation[2];
                    transform->rotation[1] = player_transform.rotation[1];
                    transform->rotation[0] = player_transform.rotation[0];
                    transform->position = sphere.center;
                    float speed = player_transform.speed;
                    transform->speed = speed;
                    transform->velocity.RS_setScaled(transform->rotation[2], speed);
                    ai_shared.is_enemy_behind_wanted = 0;
                    ai_shared.is_enemy_behind = 1;
                    if (ai_shared.enemy_behind_turns_fast == 1)
                        roaming->flags |= ROAMING_TURNS_FAST;
                }
            }
        }
    } else {
        float room = ai_shared.chaser_gap;
        if (room == 0.0f) {
            if (RS_abs(range - distance) < range * 1.5f) {
                if (!RS_playerAddPursuer(&ai_shared, roaming->state_data.attack.target.object_handle))
                    least_distance += range * 2.0f;
            }
        } else {
            range += RS_playerAddChaser(&ai_shared, roaming->state_data.attack.target.object_handle, 0) * room;
        }
    }

    if (!RS_isPlayer(roaming->state_data.attack.target.object_handle)) {
        if (target->RS_calcSphere(&sphere))
            least_distance += sphere.radius;
    }
    int is_too_near;
    place.RS_setDifference(transform->position, target->transform.position);
    if (RS_vec3Length(&place) < least_distance) {
        is_too_near = 1;
        place.RS_setSum(transform->position, place);
    } else {
        is_too_near = 0;
        if (!target->RS_getAimPoint(roaming->state_data.attack.target.point, &place))
            place = target->transform.position;
        // The same as in RS_roamUpdateFollowTarget: when the target turns in another way than before, the object goes on for reaction_time to where the target
        // would be if it had flown straight ahead. BUG: this never happens, because nothing sets the time that both rates need: it stays 0, and so do they.
        if (roaming->reaction_time != 0.0f) {
            float roll;
            float pitch;
            float heading;
            RS_transformGetAngles(&target->RS_seeTransform(), &roll, &pitch, &heading);
            float heading_rate;
            float pitch_rate;
            float last_seconds = lbl_800A2B14;
            if (last_seconds != 0.0f) {
                heading_rate = RS_angleDifference(heading, roaming->target_heading) / (last_seconds * game_frame_rate);
                pitch_rate = RS_angleDifference(pitch, roaming->target_pitch) / (last_seconds * game_frame_rate);
            } else {
                heading_rate = 0.0f;
                pitch_rate = 0.0f;
            }
            float heading_change = RS_abs(heading_rate - roaming->target_heading_rate);
            float pitch_change = RS_abs(pitch_rate - roaming->target_pitch_rate);
            if (roaming->reaction_time_left == 0.0f) {
                if (heading_change > 0.003f || pitch_change > 0.003f) {
                    roaming->reaction_time_left = roaming->reaction_time;
                    roaming->seen_target = target->RS_seeTransform();
                    roaming->seen_target.position = place;
                }
            } else {
                roaming->seen_target.position.RS_addScaled(roaming->seen_target.velocity, seconds);
                roaming->reaction_time_left -= seconds;
                place = roaming->seen_target.position;
                if (roaming->reaction_time_left <= 0.0f)
                    roaming->reaction_time_left = 0.0f;
            }
            roaming->target_pitch = pitch;
            roaming->target_heading = heading;
            roaming->target_pitch_rate = pitch_rate;
            roaming->target_heading_rate = heading_rate;
        }
    }

    RS_transformGetAngleTo(transform, &angle, &target->transform.rotation[2], 2);
    // While both point about the same way it may turn at another speed.
    float turn_speed = RS_abs(angle) < 45.0f ? roaming->follow_turn_speed : ROAMING_OWN_TURN_SPEED;
    float distance_aside;
    int is_avoiding;
    float ahead = RS_roamSteerTowards(roaming, transform, &place, &distance_aside, &is_avoiding, width, turn_speed, 1, 0, 1, 0.0f, 0);
    if (!is_too_near && roaming->state_data.attack.circling_time >= 3.0f
        && (roaming->flags & (ROAMING_NOTICES_CIRCLES | ROAMING_ON_GROUND)) == ROAMING_NOTICES_CIRCLES) {
        // It has flown in circles for three seconds: it turns the other way for a while.
        RS_roamCreateSavedState(roaming);
        RS_roamSetSavedState(roaming, roaming->state);
        RS_roamChangeState(roaming, ROAMING_TURN);
        float new_turn = RS_randRange(roaming->turn_speed * 0.3f, roaming->turn_speed * 0.8f);
        roaming->saved_state->data.turn.time_left = RS_randRange(2.0f, 4.0f);
        if (roaming->state_data.attack.roll < 3.1415927f)
            new_turn = -new_turn;
        roaming->saved_state->data.turn.turn_speed = new_turn;
        roaming->saved_state->data.turn.pitch_speed = 0.0f;
        roaming->saved_state->data.turn.roll_speed = 0.0f;
    }
    if (!(roaming->flags & ROAMING_ON_GROUND))
        RS_transformStraighten(transform);
    else
        RS_transformSetLevel(transform);

    float fastest = target->RS_seeTransform().speed + 100.0f;
    float acceleration = roaming->acceleration;
    float most;
    if (roaming->flags & ROAMING_TURNS_FAST) {
        most = 400.0f;
        acceleration = 1.0f / game_frame_rate * 1000.0f;
    } else if (roaming->l3d_part && roaming->l3d_part->far_distance != -1.0f && distance >= roaming->l3d_part->far_distance) {
        most = roaming->l3d_part->far_speed;
    } else {
        most = roaming->high_speed;
    }
    if (fastest > most)
        fastest = most;
    float slowest = target->RS_seeTransform().speed - 50.0f;
    if (slowest < roaming->low_speed)
        slowest = roaming->low_speed;
    else if (slowest > fastest)
        slowest = fastest;
    if (is_too_near && slowest < roaming->speed)
        slowest = roaming->speed;
    float target_speed = target->RS_seeTransform().speed;
    float braking_distance = RS_speedChangeDistance(transform->speed, target_speed, acceleration * game_frame_rate);
    float speed;
    if (ahead < 0.0f) {
        speed = roaming->speed;
    } else if (distance < range - near_distance) {
        speed = slowest;
    } else if (distance < range) {
        speed = (slowest - target_speed) * ((range - distance) / near_distance) + target_speed;
    } else {
        speed = fastest;
        if (distance < braking_distance)
            speed = target_speed;
    }
    if (is_avoiding)
        speed *= 0.5f;
    if (speed < slowest)
        speed = slowest;
    else if (speed > most)
        speed = most;
    RS_roamApproachSpeed(roaming, transform, speed, acceleration);
    return 1;
}

// Makes a roaming object fly a little unsteadily: it sways around its real place, and the two turn speeds change with it.
void RS_roamSway(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float, float)
{
    if (roaming->sway_strength == 0.0f)
        return;

    // Each value lies between two, by share.
    float low_time_a;
    float low_time_b;
    float high_time_a;
    float high_time_b;
    float change_a;
    float change_b;
    float speed_a;
    float speed_b;
    float limit_a;
    float limit_b;
    float turn_factor_a;
    float turn_factor_b;
    float share;
    if (roaming->sway_strength < 1.0f) {
        low_time_a = 2.0f;
        high_time_a = 4.0f;
        change_a = 0.004f;
        speed_a = 0.04f;
        limit_a = 0.0f;
        turn_factor_a = 0.1f;
        low_time_b = 2.0f;
        high_time_b = 4.0f;
        change_b = 0.004f;
        speed_b = 0.04f;
        limit_b = 2.0f;
        turn_factor_b = 0.1f;
        share = roaming->sway_strength;
    } else if (roaming->sway_strength <= 2.0f) {
        low_time_a = 2.0f;
        high_time_a = 4.0f;
        change_a = 0.004f;
        speed_a = 0.04f;
        limit_a = 2.0f;
        turn_factor_a = 0.1f;
        low_time_b = 0.0f;
        high_time_b = 0.1f;
        change_b = 0.02f;
        speed_b = 0.2f;
        limit_b = 5.0f;
        turn_factor_b = 1.0f;
        share = roaming->sway_strength - 1.0f;
    } else if (roaming->sway_strength == 100.0f) {
        low_time_b = 0.4f;
        high_time_b = 0.8f;
        change_b = 0.007f;
        speed_b = 0.06f;
        limit_b = 0.7f;
        turn_factor_b = 0.1f;
        low_time_a = 0.4f;
        high_time_a = 0.8f;
        change_a = 0.007f;
        speed_a = 0.06f;
        limit_a = 0.7f;
        turn_factor_a = 0.1f;
        share = 0.0f;
    } else {
        RS_debugPrint("Invalid wobble %f\n", roaming->sway_strength);
        low_time_b = 0.0f;
        high_time_b = 0.1f;
        change_b = 0.02f;
        speed_b = 0.4f;
        limit_b = 5.0f;
        turn_factor_b = 1.0f;
        low_time_a = 0.0f;
        high_time_a = 0.1f;
        change_a = 0.02f;
        speed_a = 0.4f;
        limit_a = 5.0f;
        turn_factor_a = 1.0f;
        share = 0.0f;
    }

    float new_change = change_a + (change_b - change_a) * share;
    float new_speed = speed_a + (speed_b - speed_a) * share;
    float new_limit;
    if (roaming->sway_limit == -1.0f)
        new_limit = limit_a + (limit_b - limit_a) * share;
    else
        new_limit = roaming->sway_limit;
    float new_turn_factor = turn_factor_a + (turn_factor_b - turn_factor_a) * share;

    roaming->sway_time -= frame_seconds;
    if (roaming->sway_time <= 0.0f) {
        roaming->sway_time = RS_randRange(low_time_a + (low_time_b - low_time_a) * share,
            high_time_a + (high_time_b - high_time_a) * share);
        roaming->sway_target.u.values[0] = RS_randRange(-new_limit, new_limit);
        roaming->sway_target.u.values[1] = RS_randRange(-new_limit, new_limit) * 3.0f;
        roaming->sway_target.u.values[2] = RS_randRange(-new_limit, new_limit);
    }
    if (roaming->sway.u.values[0] > new_limit || roaming->sway.u.values[0] < -new_limit)
        roaming->sway_target.u.values[0] = 0.0f;
    if (roaming->sway.u.values[1] > new_limit * 3.0f || roaming->sway.u.values[1] < -new_limit * 3.0f)
        roaming->sway_target.u.values[1] = 0.0f;
    if (roaming->sway.u.values[2] > new_limit || roaming->sway.u.values[2] < -new_limit)
        roaming->sway_target.u.values[2] = 0.0f;

    Vec3 way;
    way.RS_setDifference(roaming->sway_target, roaming->sway);
    float length = RS_vec3Length(&way);
    if (length != 0.0f) {
        way.RS_scale(1.0f / length);
        way.RS_scale(new_change);
        roaming->sway_velocity.RS_scale(1.0f - new_change);
        roaming->sway_velocity.RS_add(way);
    }
    length = RS_vec3Length(&roaming->sway_velocity);
    if (length != 0.0f) {
        roaming->sway_velocity.RS_scale(new_speed / length);
        roaming->sway.RS_add(roaming->sway_velocity);
    }
    transform->position.RS_add(roaming->sway);
    *climb += roaming->sway_velocity.u.values[1] * new_turn_factor;
    *turn += roaming->sway_velocity.u.values[0] * new_turn_factor;
}

// Ends what an object that roams freely is doing, and starts something else.
void RS_roamChangeState(AIMOVEfreeRoaming *roaming, int state)
{
    int reserved_waypoint = NO_WAYPOINT;

    if (roaming->state == ROAMING_FOLLOW_LINE) {
        if (roaming->state_data.follow_line.line)
            delete roaming->state_data.follow_line.line;
    } else if (roaming->state == ROAMING_STAND) {
        if (roaming->move->RS_getCharacter()) {
            AIMOVEcharacter *move = static_cast<AIMOVEcharacter *>(roaming->move);
            move->wanted_head_pitch = move->wanted_head_yaw = 0.0f;
        }
    } else if (roaming->state == ROAMING_LINE_1) {
        delete roaming->state_data.line;
    } else if (roaming->state == ROAMING_LINE_2) {
        delete roaming->state_data.line;
    }

    if (roaming->state == ROAMING_WAYPOINT || (roaming->state == ROAMING_ROUTE && roaming->state_data.target_route.step))
        reserved_waypoint = roaming->state_data.waypoint.waypoint;

    roaming->state = state;
    if (roaming->state < ROAMING_FIRST_SHORT || roaming->state > ROAMING_LAST_SHORT) {
        if (reserved_waypoint != NO_WAYPOINT)
            RS_waypointReserve(reserved_waypoint, 1);
        if (roaming->saved_state && !(roaming->flags & ROAMING_KEEP_SAVED_STATE))
            RS_roamDropSavedState(roaming);
    }
    if (roaming->state != ROAMING_GO_TO_WAYPOINT && roaming->state != ROAMING_WAYPOINT_PATH && roaming->state != ROAMING_ROUTE)
        roaming->waypoint = NO_WAYPOINT;
}

// Lets a roaming object go on with what another one is doing. A flock does this when its leader is gone and another member takes over.
void RS_roamTakeOverFrom(AIMOVEfreeRoaming *roaming, const AIMOVEfreeRoaming *other)
{
    if (roaming->state >= ROAMING_FIRST_SHORT && roaming->state <= ROAMING_LAST_SHORT)
        RS_roamDropSavedState(roaming);
    roaming->state_data = other->state_data;
    if (other->state >= ROAMING_FIRST_SHORT && other->state <= ROAMING_LAST_SHORT)
        roaming->state = other->saved_state->state;
    else
        roaming->state = other->state;
    roaming->area = other->area;
    roaming->waypoint = NO_WAYPOINT;
    roaming->attack_way = other->attack_way;
    if (roaming->state == ROAMING_LINE_2) {
        roaming->state_data.line = new PathLine;
        *roaming->state_data.line = *other->state_data.line;
    }
}

inline float RS_partOfTurn(float from, float to, float share) { return RS_angleDifference(from, to) * share; }

// Lets an object that roams lean into a turn, for one frame: the more the faster it turns, but never farther than 80 degrees. turn: in radians per frame;
// roll: how far it leans now.
void RS_roamLeanIntoTurn(AIMOVEfreeRoaming *roaming, Transform *transform, float turn, float roll)
{
    float seconds = frame_seconds;

    if (roaming->turn_speed != 0.0f) {
        if (roaming->flags & ROAMING_OBJECT_LEANS)
            roll += roaming->move->RS_getLean()->u.values[2];

        float lean;
        if (roaming->lean_factor == 1.0f) {
            lean = turn / roaming->turn_speed * roaming->lean;
        } else {
            lean = turn * roaming->lean_factor / roaming->turn_speed * roaming->lean;
            if (lean > roaming->lean)
                lean = roaming->lean;
            else if (lean < -roaming->lean)
                lean = -roaming->lean;
        }
        if (lean < 0.0f)
            lean += 6.2831855f;
        if (lean > RADIANS(90.0f) && lean < RADIANS(270.0f)) {
            if (lean > 3.1415927f)
                lean = RADIANS(280.0f);
            else
                lean = RADIANS(80.0f);
        }

        AIMOVE *move;
        if (roll > roaming->lean && roll < 6.2831855f - roaming->lean)
            move = roaming->move;
        else
            move = roaming->move;

        float limit = move->RS_getLeanSpeed();
        float change = RS_partOfTurn(lean, roll, 0.05f);
        if (change > limit)
            change = limit;
        else if (change < -limit)
            change = -limit;
        change *= seconds * game_frame_rate;
        RS_mtxRotateLocalAxisDeg(transform, 2, RS_toDegrees(change));
    }
}

// Lets a roaming object turn for some seconds, for one frame. Then it goes on with what it did before.
void RS_roamUpdateTurn(AIMOVEfreeRoaming *roaming, float width)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    transform.position.RS_setDifference(transform.position, roaming->sway);

    float roll;
    float pitch;
    float heading;
    RS_transformGetAngles(&transform, &roll, &pitch, &heading);
    float seconds = frame_seconds;
    float turn = roaming->saved_state->data.turn.turn_speed;
    RS_transformRotateAxisDeg(&transform, &y_vector, RS_toDegrees(turn * seconds) * game_frame_rate);
    float climb;
    if (roaming->saved_state->data.turn.pitch_speed == 0.0f)
        climb = pitch * 0.1f;
    else
        climb = roaming->saved_state->data.turn.pitch_speed;
    RS_roamSway(roaming, &transform, &turn, &climb, heading, pitch);
    RS_mtxRotateLocalAxisDeg(&transform, 0, RS_toDegrees(climb * seconds) * game_frame_rate);
    RS_roamAvoidObstacles(roaming, &transform, &turn, &climb, width, 0);
    if (roaming->saved_state->data.turn.roll_speed != 0.0f)
        RS_mtxRotateLocalAxisDeg(&transform, 2, roaming->saved_state->data.turn.roll_speed * seconds * game_frame_rate);
    else
        RS_roamLeanIntoTurn(roaming, &transform, turn, roll);

    roaming->saved_state->data.turn.time_left -= seconds;
    if (roaming->saved_state->data.turn.time_left <= 0.0f) {
        RS_roamChangeState(roaming, roaming->saved_state->state);
        roaming->state_data.time = 0.0f;
    }
    RS_roamApproachSpeed(roaming, &transform, roaming->speed, roaming->acceleration);
    RS_transformStraighten(&transform);
}

// ROAMING_ROLL_AND_PITCH, for one frame: it rolls to one side, then it pulls its nose up while it rolls on more slowly. After some seconds it goes on with
// what it did before.
void RS_roamUpdateRollAndPitch(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    transform.position.RS_setDifference(transform.position, roaming->sway);

    float roll;
    float pitch;
    float heading;
    RS_transformGetAngles(&transform, &roll, &pitch, &heading);
    float seconds = frame_seconds;
    float turn = 0.0f;
    float climb;
    if (roll > 3.1415927f)
        roll -= 6.2831855f;
    if (RS_abs(roll) > roaming->saved_state->data.roll_and_pitch.roll) {
        climb = roaming->saved_state->data.roll_and_pitch.pitch_speed;
        RS_mtxRotateLocalAxisDeg(&transform, 0, RS_toDegrees(climb * seconds) * game_frame_rate);
        RS_mtxRotateLocalAxisDeg(&transform, 2, roaming->saved_state->data.roll_and_pitch.roll_speed * seconds * game_frame_rate);
    } else {
        climb = 0.0f;
        RS_mtxRotateLocalAxisDeg(&transform, 2, roaming->saved_state->data.roll_and_pitch.first_roll_speed * seconds * game_frame_rate);
    }
    RS_roamSway(roaming, &transform, &turn, &climb, heading, pitch);
    RS_roamAvoidObstacles(roaming, &transform, &turn, &climb, 0.0f, 0);

    roaming->saved_state->data.roll_and_pitch.time_left -= seconds;
    if (roaming->saved_state->data.roll_and_pitch.time_left <= 0.0f) {
        RS_roamChangeState(roaming, roaming->saved_state->state);
        roaming->state_data.time = 0.0f;
    }
    RS_roamApproachSpeed(roaming, &transform, roaming->speed, roaming->acceleration);
    RS_transformStraighten(&transform);
}

// How far it leans to the side, in radians from 0 to 2 pi.
inline float RS_getRoll(const Transform &transform)
{
    float roll;
    if (transform.rotation[0].u.values[0] != 0.0f || transform.rotation[0].u.values[2] != 0.0f) {
        float length = RS_sqrt(transform.rotation[0].u.values[0] * transform.rotation[0].u.values[0]
            + transform.rotation[0].u.values[2] * transform.rotation[0].u.values[2]);
        roll = atan2(-transform.rotation[0].u.values[1], length);
        if (roll < 0.0f)
            roll += 6.28318531f;
    } else if (transform.rotation[0].u.values[1] >= 0.0f)
        roll = RADIANS(90.0f);
    else
        roll = RADIANS(270.0f);
    return roll;
}

// ROAMING_WEAVE, for one frame: it weaves, so that it is hard to hit. It turns and climbs at random speeds, which change every now and then, and rolls half of
// the time. Then it goes on with what it did before.
void RS_roamUpdateWeave(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    transform.position.RS_setDifference(transform.position, roaming->sway);
    Transform upright = transform;
    RS_transformSetUpright(&upright);

    float seconds = frame_seconds;
    roaming->saved_state->data.weave.change_time -= seconds;
    if (roaming->saved_state->data.weave.change_time <= 0.0f) {
        float turn_speed = roaming->turn_speed;
        roaming->saved_state->data.weave.pitch_speed = RS_randRange(0.0f, turn_speed);
        roaming->saved_state->data.weave.turn_speed = RS_randRange(turn_speed - roaming->saved_state->data.weave.pitch_speed, turn_speed);
        if ((RS_randInt() & 0xff) < 128)
            roaming->saved_state->data.weave.pitch_speed = -roaming->saved_state->data.weave.pitch_speed;
        if ((RS_randInt() & 0xff) < 128)
            roaming->saved_state->data.weave.turn_speed = -roaming->saved_state->data.weave.turn_speed;
        if ((RS_randInt() & 0xff) < 128) {
            roaming->saved_state->data.weave.roll_speed = 0.0f;
        } else {
            roaming->saved_state->data.weave.roll_speed = RS_randRange(2.0f, 4.0f);
            if ((RS_randInt() & 0xff) < 128)
                roaming->saved_state->data.weave.roll_speed = -roaming->saved_state->data.weave.roll_speed;
        }
        roaming->saved_state->data.weave.change_time = RS_randRange(0.4f, 0.7f);
    }

    float turn = roaming->saved_state->data.weave.turn_speed;
    float climb = roaming->saved_state->data.weave.pitch_speed;
    RS_transformRotateAxisDeg(&transform, &upright.rotation[0], RS_toDegrees(climb * seconds) * game_frame_rate);
    RS_transformRotateAxisDeg(&transform, &y_vector, RS_toDegrees(turn * seconds) * game_frame_rate);
    RS_roamApproachSpeed(roaming, &transform, (roaming->speed + roaming->high_speed) * 0.5f, roaming->acceleration);
    RS_roamSway(roaming, &transform, &turn, &climb, 0.0f, 0.0f);
    RS_roamAvoidObstacles(roaming, &transform, &turn, &climb, 0.0f, 0);
    if (roaming->saved_state->data.weave.roll_speed != 0.0f)
        RS_mtxRotateLocalAxisDeg(&transform, 2, roaming->saved_state->data.weave.roll_speed * seconds * game_frame_rate);
    else
        RS_roamLeanIntoTurn(roaming, &transform, turn, RS_getRoll(transform));

    roaming->saved_state->data.weave.time_left -= seconds;
    if (roaming->saved_state->data.weave.time_left <= 0.0f) {
        RS_roamChangeState(roaming, roaming->saved_state->state);
        roaming->state_data.time = 0.0f;
    }
    RS_transformStraighten(&transform);
}

// What a roaming object does in ROAMING_LEAVE, for one frame: it goes to its waypoint, and then on to its place. If it is one that can stand, it slows
// down in time, also for a place behind it that is too near for a turn; while it stands it turns to its target.
void RS_roamUpdateLeaving(AIMOVEfreeRoaming *roaming)
{
    Transform *transform = &roaming->move->object->RS_changeTransform();
    float leave_speed;
    if (roaming->l3d_part)
        leave_speed = roaming->l3d_part->leave_speed;
    else
        leave_speed = roaming->high_speed;

    Vec3 place;
    float speed;
    if (roaming->state_data.leave.waypoint == NO_WAYPOINT) {
        int is_relative = 0;
        if (roaming->l3d_part && roaming->l3d_part->is_leave_place_relative) {
            is_relative = 1;
            place.RS_setSum(transform->position, roaming->state_data.leave.place);
        }
        if (!is_relative)
            place = roaming->state_data.leave.place;

        float ahead;
        float distance_aside;
        int is_avoiding;
        if (transform->speed == 0.0f) {
            ahead = 0.0f;
            R3Object *target = RS_findTarget(roaming, 0);
            if (target)
                RS_roamSteerTowards(roaming, transform, &target->transform.position, &distance_aside, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 1, 0.0f, 0);
        } else {
            ahead = RS_roamSteerTowards(roaming, transform, &place, &distance_aside, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
        }

        if ((roaming->flags & ROAMING_STANDS_TO_TURN) || roaming->low_speed == 0.0f) {
            float distance = RS_vec3Distance(&transform->position, &place);
            if (distance > 2.0f) {
                float brake = roaming->acceleration * 0.4f;
                brake *= game_frame_rate;
                float time = transform->speed / brake;
                float needed = 0.5f * brake * time * time;
                if (ahead < 0.0f) {
                    // The width of the circle that it flies in its fastest turn.
                    float circle_time = 6.2831855f / game_frame_rate / roaming->turn_speed;
                    needed = circle_time * leave_speed * 0.15915494f * 2.0f; // the way around it, divided by pi
                }
                speed = leave_speed;
                if (distance < needed)
                    speed = 0.0f;
            } else {
                speed = 0.0f;
            }
        } else {
            speed = leave_speed;
        }
    } else {
        if (RS_roamFollowRoute(roaming, roaming->state_data.leave.waypoint, &roaming->state_data.leave.route)) {
            roaming->state_data.leave.place = RS_waypointGetPosition(roaming->state_data.leave.waypoint);
            roaming->state_data.leave.waypoint = NO_WAYPOINT;
        }
        speed = leave_speed;
    }

    RS_approachSpeed(roaming, transform, speed, roaming->acceleration * 0.5f);
}

// ROAMING_ESCORT, for one frame: it stays next to another object. It may have to go to a place behind that one first, as far away as the object is long: two
// times its radius. It flies up to 40 faster or slower than the other object to stay 60 behind the point that it heads for.
void RS_freeRoamEscort(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    R3Object *object = RS_handleToObject(roaming->state_data.escort.object_handle);
    if (!object) {
        RS_debugTextPrintAt(&transform.position, 0, "NOTHING TO ESCORT");
        return;
    }

    Transform &object_transform = object->transform;
    Matrix34 matrix;
    Mtx43ToMtxScaled(&object_transform, matrix);
    Vec3 place;
    if (!roaming->state_data.escort.is_behind_reached) {
        Sphere sphere;
        float z;
        if (object->RS_calcSphere(&sphere))
            z = -sphere.radius * 2.0f;
        else
            z = -200.0f;
        place.u.values[0] = 0.0f;
        place.u.values[1] = 0.0f;
        place.u.values[2] = z;
    } else {
        place = roaming->state_data.escort.place;
    }
    PSMTXMultVec(&place, matrix, &place);

    float distance_aside;
    int is_avoiding;
    unsigned char obstacle;
    float distance = RS_roamSteerTowards(roaming, &transform, &place, &distance_aside, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, &obstacle, 0, 0.0f, 0);
    if (!roaming->state_data.escort.is_behind_reached) {
        Vec3 way;
        if (way.RS_setDifference(transform.position, place).RS_lengthSquared() < 3600.0f)
            roaming->state_data.escort.is_behind_reached = 1;
    }

    float extra_speed = distance - 60.0f;
    if (extra_speed < -20.0f)
        extra_speed = -20.0f;
    else if (extra_speed > 20.0f)
        extra_speed = 20.0f;
    RS_roamApproachSpeed(roaming, &transform, object_transform.speed + extra_speed * 2.0f, roaming->acceleration);
}

// ROAMING_LINE_1, for one frame: it goes along a line of its own. It heads for a place on the line that moves on as soon as the object gets too near.
void RS_roamUpdateFollowLine(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Vec3 place;
    RS_pathLineGetPosition(roaming->state_data.line, &place);
    Transform &transform = object->RS_changeTransform();
    if (roaming->flags & ROAMING_ON_GROUND)
        place.u.values[1] = transform.position.u.values[1];

    Vec3 way;
    way.RS_setDifference(place, object->transform.position);
    float distance = RS_vec3Length(&way);
    float wanted_distance = transform.speed * roaming->move->RS_getLineLookAhead();
    if (distance < wanted_distance)
        RS_pathLineAdvance(roaming->state_data.line, wanted_distance - distance, 0.0f);

    float distance_aside;
    int is_avoiding;
    unsigned char obstacle;
    RS_roamSteerTowards(roaming, &transform, &place, &distance_aside, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, &obstacle, 0, 0.0f, 0);
    RS_roamApproachSpeed(roaming, &transform, roaming->speed, roaming->acceleration);
}

// ROAMING_LINE_2, for one frame: it goes along a line of its own and stays near a player. It goes slower or faster in time to be at the wanted distance when
// both have the same speed.
void RS_roamUpdateFollowLineNearPlayer(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Vec3 place;
    RS_pathLineGetPosition(roaming->state_data.player_line.line, &place);
    R3Object *player = player_manager->RS_getObject(roaming->state_data.player_line.player);
    if (!object) // BUG: probably meant to ask for player, which can be 0
        return;

    Transform &player_transform = player->transform;
    Transform &transform = object->RS_changeTransform();
    Vec3 way;
    way.RS_setDifference(object->transform.position, player_transform.position);
    float behind = -way.RS_dot(transform.rotation[2]);

    float acceleration;
    if (player_transform.speed < transform.speed)
        acceleration = -roaming->acceleration * game_frame_rate;
    else
        acceleration = roaming->acceleration * game_frame_rate;
    float seconds = (player_transform.speed - transform.speed) / acceleration;
    float object_way = transform.speed * seconds + 0.5f * acceleration * seconds * seconds;
    float gain = object_way - seconds * player_transform.speed;
    float wanted = -roaming->state_data.player_line.distance;
    float speed;
    if (behind < wanted + gain)
        speed = roaming->low_speed;
    else {
        speed = player_transform.speed;
        if (behind >= wanted - gain)
            speed = roaming->high_speed;
    }

    way.RS_setDifference(place, transform.position);
    float ahead = way.RS_dot(transform.rotation[2]);
    if (ahead < 50.0f)
        RS_pathLineAdvance(roaming->state_data.player_line.line, 50.0f - ahead, 0.0f);

    float distance_aside;
    int is_avoiding;
    unsigned char obstacle;
    RS_roamSteerTowards(roaming, &transform, &place, &distance_aside, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, &obstacle, 0, 0.0f, 0);
    RS_roamApproachSpeed(roaming, &transform, speed, roaming->acceleration);
}

// Lets a roaming object rise, for one frame, while its state goes on: after a delay it rises, first faster and then slower, until it no longer moves up.
// It does not fire in that time.
void RS_roamUpdateRise(AIMOVEfreeRoaming *roaming)
{
    AIfire *weapon = roaming->move->RS_getMainWeapon();
    if (weapon)
        weapon->wait_time = weapon->burst_gap;

    if (roaming->flags & ROAMING_OFF)
        return;

    float seconds = frame_seconds;
    if (roaming->saved_state->data.rise.delay > 0.0f) {
        roaming->saved_state->data.rise.delay -= seconds;
        if (roaming->saved_state->data.rise.delay < 0.0f)
            roaming->saved_state->data.rise.delay = 0.0f;
        return;
    }

    Transform &transform = roaming->move->object->RS_changeTransform();
    transform.position.RS_setDifference(transform.position, roaming->sway);
    float turn = 0.0f;
    float climb = 0.0f;
    RS_roamSway(roaming, &transform, &turn, &climb, 0.0f, 0.0f);

    transform.position.u.values[1] += roaming->saved_state->data.rise.speed * seconds;
    roaming->saved_state->data.rise.time_left -= seconds;
    if (roaming->saved_state->data.rise.time_left < 0.0f) {
        if (roaming->saved_state->data.rise.speed > 0.0f) {
            roaming->saved_state->data.rise.speed -= seconds * 100.0f;
        } else {
            roaming->flags &= ~ROAMING_KEEP_SAVED_STATE;
            delete roaming->saved_state;
            roaming->saved_state = 0;
        }
    } else if (roaming->saved_state->data.rise.speed < 20.0f) {
        roaming->saved_state->data.rise.speed += seconds * 50.0f;
    }
}

// ROAMING_GO_TO_TRAP, for one frame: it goes to a trap and sets it off. Then it stands still.
void RS_freeRoamGoToTrap(AIMOVEfreeRoaming *roaming)
{
    R3Object *trap = RS_handleToObject(roaming->state_data.trap_handle);
    if (!trap) {
        RS_debugPrint("LD: Trap gone! Cant go to trap!!\n");
        roaming->RS_stand();
        return;
    }

    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    Vec3 place;
    dynamic_cast<EndorTrap *>(trap)->RS_getPlace(&place);
    RS_roamSteerTowards(roaming, &transform, &place, 0, 0, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
    RS_roamApproachSpeed(roaming, &transform, roaming->speed, roaming->acceleration);
    if (RS_vec3DistanceFlat(&place, &object->transform.position) < 6.0f) {
        roaming->RS_stand();
        RS_trapSetOff(dynamic_cast<EndorTrap *>(trap));
    }
}

// Works out how far a roaming object is from the nearest player.
void RS_objUpdateNearestPlayerDist(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    if (!player_manager)
        return;

    int count = player_manager->count;
    roaming->nearest_player_distance = 10000000.0f;
    for (int i = 0; i < count; i++) {
        R3Object *object = player_manager->RS_getObject(i);
        if (object) {
            float distance = RS_vec3Distance(&object->transform.position, &transform->position);
            if (distance < roaming->nearest_player_distance)
                roaming->nearest_player_distance = distance;
        }
    }
}

// What a roaming object does in one frame while an ion weapon has switched it off: it tumbles, or it only slows down.
void RS_roamUpdateIonDisabled(AIMOVEfreeRoaming *roaming)
{
    if (!(roaming->flags & ROAMING_NO_TUMBLE)) {
        Transform &transform = roaming->move->object->RS_changeTransform();
        RS_mtxRotateLocalAxisDeg(&transform, 2, 1.4f * frame_seconds * game_frame_rate);
        RS_mtxRotateLocalAxisDeg(&transform, 0, 1.4f * frame_seconds * game_frame_rate);
        RS_transformStraighten(&transform);
    } else {
        RS_roamApproachSpeedDefault(roaming, &roaming->move->object->RS_changeTransform(), 0.0f);
    }
}

// A roaming object goes to a random place in an area: a new one, or with 0 the area that it has already.
void RS_roamStartStayInArea(AIMOVEfreeRoaming *roaming, L3Dobject *area)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    if (area)
        roaming->area = area;
    RS_roamChangeState(roaming, ROAMING_AREA);
    roaming->state_data.area.time_left = 0.0f;
    RS_areaRandomPlace(roaming, roaming->area, &roaming->state_data.area.place);
}

// Chooses another random place in an area for a roaming object that is in ROAMING_AREA already: a new one, or with 0 the area that it has.
void RS_roamSetArea(AIMOVEfreeRoaming *roaming, L3Dobject *area)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    if (area)
        roaming->area = area;
    roaming->state_data.area.time_left = 0.0f;
    RS_areaRandomPlace(roaming, roaming->area, &roaming->state_data.area.place);
}

// Lets a roaming object that waits rise: after a delay it does so for one to four seconds, then it slows down. Its state stays the same:
// ROAMING_KEEP_SAVED_STATE says that it rises (RS_roamUpdate).
void RS_roamStartRise(AIMOVEfreeRoaming *roaming, float delay)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED || !(roaming->flags & ROAMING_CAN_RISE))
        return;

    if (roaming->state < ROAMING_FIRST_SHORT || roaming->state > ROAMING_LAST_SHORT) {
        RS_roamCreateSavedState(roaming);
        RS_roamSetSavedState(roaming, roaming->state);
    }
    roaming->saved_state->data.rise.time_left = RS_randFloatMax(3.0f) + 1.0f;
    roaming->saved_state->data.rise.speed = 0.0f;
    roaming->saved_state->data.rise.delay = delay;
    roaming->flags = (roaming->flags & ~ROAMING_CAN_RISE) | ROAMING_KEEP_SAVED_STATE;
}

// A roaming object has no health left: it leaves its flock and does nothing any more.
void RS_roamOnDestroyed(AIMOVEfreeRoaming *roaming)
{
    if (roaming->wave) {
        RS_attackWaveMemberGone(roaming->wave);
        roaming->wave = 0;
    }
    if (roaming->flock) {
        RS_flockRemoveMember(roaming->flock, roaming->move);
        roaming->flock = 0;
    }
    RS_roamChangeState(roaming, ROAMING_DESTROYED);
    roaming->flags &= ~ROAMING_AVOIDS_OBSTACLES;
    roaming->flags |= ROAMING_KEEPS_AXES;
    if (ai_shared.object_at_player == roaming->move->object->handle)
        ai_shared.object_at_player = NO_HANDLE;
}

// A roaming object stops and stands where it is.
void RS_roamStartStand(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    RS_roamChangeState(roaming, ROAMING_STAND);
    if (roaming->move->RS_getCharacter()) {
        roaming->state_data.stand.animation_time = 0.0f;
        roaming->state_data.stand.unk_c = 0;
    }
}

// A roaming object does nothing any more. object_handle: when it looks whether it flies into something, it does not notice this one (RS_roamCheckCrash).
void RS_roamStartDoingNothing(AIMOVEfreeRoaming *roaming, int object_handle)
{
    RS_roamChangeState(roaming, ROAMING_DO_NOTHING);
    roaming->state_data.ignored_handle = object_handle;
}

// A roaming object goes to a trap.
void RS_roamStartGoToTrap(AIMOVEfreeRoaming *roaming, int trap_handle)
{
    RS_roamChangeState(roaming, ROAMING_GO_TO_TRAP);
    roaming->state_data.trap_handle = trap_handle;
}

// A roaming object goes to another object and stays next to it. side: 0: behind it, 1: in front of it, 2: on its left (x goes to the left), 3: on its right.
// distance: how far from it.
void RS_roamStartEscort(AIMOVEfreeRoaming *roaming, int object_handle, int side, float distance)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    RS_roamChangeState(roaming, ROAMING_ESCORT);
    roaming->state_data.escort.object_handle = object_handle;
    roaming->state_data.escort.unk_0 = 0.0f;
    roaming->state_data.escort.place.u.values[0] = 0.0f;
    roaming->state_data.escort.place.u.values[1] = 0.0f;
    roaming->state_data.escort.place.u.values[2] = 60.0f;
    roaming->flags |= ROAMING_AVOIDS_OBSTACLES;
    switch (side) {
    case 0:
        roaming->state_data.escort.place.u.values[2] = -distance;
        roaming->state_data.escort.is_behind_reached = 1;
        break;
    case 1:
        roaming->state_data.escort.place.u.values[2] = distance;
        roaming->state_data.escort.is_behind_reached = 1;
        break;
    case 2:
        roaming->state_data.escort.place.u.values[0] = distance;
        roaming->state_data.escort.is_behind_reached = 0;
        break;
    case 3:
        roaming->state_data.escort.place.u.values[0] = -distance;
        roaming->state_data.escort.is_behind_reached = 0;
        break;
    }
}

// A roaming object goes along a line of its own, from the place on it that is nearest.
void RS_roamStartFollowLine(AIMOVEfreeRoaming *roaming, L3Dline *l3d_line)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    RS_roamChangeState(roaming, ROAMING_LINE_1);
    R3Object *object = roaming->move->object;
    roaming->state_data.line = new PathLine;
    RS_pathLineInit(roaming->state_data.line, l3d_line);
    roaming->state_data.line->distance = RS_pathLineFindDistance(roaming->state_data.line, &object->transform.position);
    RS_pathLineAdvance(roaming->state_data.line, 5.0f, 0.0f);
    roaming->flags |= ROAMING_PASSES_PLACE;
}

// A roaming object goes along a line of its own and stays near a player.
void RS_roamStartFollowLineNearPlayer(AIMOVEfreeRoaming *roaming, L3Dline *l3d_line, float distance, int player)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;

    RS_roamChangeState(roaming, ROAMING_LINE_2);
    R3Object *object = roaming->move->object;
    roaming->state_data.player_line.line = new PathLine;
    RS_pathLineInit(roaming->state_data.player_line.line, l3d_line);
    roaming->state_data.player_line.line->distance = RS_pathLineFindDistance(roaming->state_data.player_line.line, &object->transform.position);
    RS_pathLineAdvance(roaming->state_data.player_line.line, 5.0f, 0.0f);
    roaming->state_data.player_line.distance = distance;
    roaming->state_data.player_line.player = player;
}

// Makes an object that roams freely stay on its path and take over the speed of another object (RS_roamUpdateMatchSpeed). acceleration: per second. BUG: it
// writes its data before RS_roamChangeState ends the old state, which still looks at its own data in the same place.
void RS_roamStartMatchSpeed(AIMOVEfreeRoaming *roaming, int handle, float acceleration)
{
    if (roaming->state != ROAMING_UNK_35 && roaming->state != ROAMING_DESTROYED) {
        roaming->state_data.match_speed.object_handle = handle;
        roaming->acceleration = acceleration;
        roaming->state_data.match_speed.speed = roaming->move->path->speed;
        RS_roamChangeState(roaming, ROAMING_MATCH_SPEED);
    }
}

// Whether a roaming object is doing something of a kind that a script asks for.
int RS_roamIsDoing(AIMOVEfreeRoaming *roaming, int kind)
{
    switch (kind) {
    case ROAMING_KIND_LEAVES:
        return roaming->state == ROAMING_LEAVE;
    case ROAMING_KIND_ATTACKS:
        return roaming->state >= ROAMING_FIRST_ATTACK && roaming->state <= ROAMING_LAST_ATTACK;
    case ROAMING_KIND_GOES_NEAR:
        if (roaming->state == ROAMING_GO_NEAR_OBJECT && roaming->state_data.go_near.step != GO_NEAR_DONE)
            return 1;
        return 0;
    }
    return 0;
}

inline int RS_hasPlaces(const OBJflock *flock) { return flock->places ? 1 : 0; }

// Tells the flock of a roaming object how much health that object has left, if its flock keeps such a list.
void RS_roamTellFlockHealth(AIMOVEfreeRoaming *roaming, int health)
{
    if (roaming->flock && RS_hasPlaces(roaming->flock))
        RS_flockSetMemberHealth(roaming->flock, roaming->move, health);
}

// A roaming object drifts as far as it can: for a while it hardly flies where it points.
void RS_roamStartDrift(AIMOVEfreeRoaming *roaming)
{
    roaming->drift = 3.0f;
    roaming->drift_rate = 0.01f;
}

// Lets a roaming object hover to a place: its velocity comes closer to the one that leads there, whichever way the object points.
void RS_roamHoverTo(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *place, float speed, int is_leaning)
{
    Vec3 way;
    way.RS_setDifference(*place, transform->position);
    RS_vec3Normalize(&way);
    Vec3 wanted;
    wanted.RS_setScaled(way, speed);
    way.RS_setDifference(wanted, transform->velocity);
    float difference = RS_vec3Normalize(&way);
    float step = roaming->acceleration * game_frame_rate * frame_seconds;
    if (difference > step)
        transform->velocity.RS_addScaled(way, step);
    else
        transform->velocity = wanted;
    transform->speed = RS_vec3Length(&transform->velocity);
    if (is_leaning)
        RS_roamHoverLean(roaming, transform);
}

// Changes the speed of an object that hovers, by its acceleration. Unlike RS_roamApproachSpeed it keeps the way that the object moves, which
// may be another one than the object points.
void RS_roamHoverSetSpeed(AIMOVEfreeRoaming *roaming, Transform *transform, float speed)
{
    float acceleration = roaming->acceleration;
    if (transform->speed != speed) {
        if (transform->speed > speed) {
            transform->speed -= acceleration * frame_seconds * game_frame_rate;
            if (transform->speed < speed)
                transform->speed = speed;
        } else if (transform->speed < speed) {
            transform->speed += acceleration * frame_seconds * game_frame_rate;
            if (transform->speed > speed)
                transform->speed = speed;
        }
    }
    // An object that stands gets the way that it points.
    if (RS_vec3Normalize(&transform->velocity) < 0.0001f)
        transform->velocity = transform->rotation[2];
    transform->velocity.RS_scale(transform->speed);
}

// Finds the nearest target. found gets it; returns its object, or 0 if there is none.
inline R3Object *RS_findNearestTarget(AIMOVEfreeRoaming *roaming, WeaponTarget *found)
{
    if (RS_aiFindWeaponTarget(roaming->move, found))
        return RS_handleToObject(found->object_handle);
    return 0;
}

// Finds what a roaming object attacks: the target of its first weapon, or the nearest one if that is gone. result gets the target.
// BUG: if a new one was found, that is the address of a local variable, which is gone when this returns.
R3Object *RS_roamGetTarget(AIMOVEfreeRoaming *roaming, WeaponTarget **result)
{
    WeaponTarget found;
    R3Object *object = 0; // this value is never read
    WeaponTarget *target = RS_aiGetWeaponTarget(roaming->move);
    if (target) {
        object = RS_handleToObject(target->object_handle);
        if (!object) {
            target = &found;
            object = RS_findNearestTarget(roaming, target);
        }
    } else {
        target = &found;
        object = RS_findNearestTarget(roaming, target);
    }
    if (result)
        *result = target;
    return object;
}

// Something has hit a roaming object: it spins around an axis, by this many degrees per frame at first. RS_roamUpdateSpin does the rest.
void RS_roamStartSpin(AIMOVEfreeRoaming *roaming, const Vec3 *axis, float spin)
{
    roaming->spin_axis = *axis;
    roaming->spin = spin;
}

// Spins a roaming object that something has hit, for one frame, and slows that down.
void RS_roamUpdateSpin(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    if (roaming->spin == 0.0f)
        return;

    RS_transformRotateAxisDeg(transform, &roaming->spin_axis, roaming->spin * game_frame_rate * frame_seconds);
    roaming->spin -= game_frame_rate * 0.36f * frame_seconds;
    if (roaming->spin < 0.0f)
        roaming->spin = 0.0f;
    RS_transformStraighten(transform);
}

// Takes the sway off the position of a roaming object, so that it is at its real place again.
void RS_roamRemoveSway(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    transform->position.RS_setDifference(transform->position, roaming->sway);
}

// Sets the state that a roaming object goes back to after a short interruption. It does not go back to ROAMING_RISE, but to state 0.
void RS_roamSetSavedState(AIMOVEfreeRoaming *roaming, int state)
{
    if (state == ROAMING_RISE)
        state = 0;
    roaming->saved_state->state = state;
}

// Takes some of its courage from a roaming object.
void RS_roamLoseCourage(AIMOVEfreeRoaming *roaming, float amount)
{
    roaming->courage -= amount;
}

// Makes the place for the state that a roaming object goes back to after a short interruption.
void RS_roamCreateSavedState(AIMOVEfreeRoaming *roaming)
{
    roaming->saved_state = new RoamingSavedState;
}

// Drops the state that a roaming object would go back to.
void RS_roamDropSavedState(AIMOVEfreeRoaming *roaming)
{
    delete roaming->saved_state;
    roaming->saved_state = 0;
}

// Turns a roaming object to the left or right, towards an angle, and returns how fast it turns, in radians per frame.
//
// heading: where it points now, wanted: where it is to point, most: the most that it turns in a frame.
float RS_roamTurnToHeading(AIMOVEfreeRoaming *, Transform *transform, float *turn, float wanted, float heading, float seconds, float most)
{
    float distance = RS_angleDifference(wanted, heading);
    float angle = distance;
    if (angle > most)
        angle = most;
    else if (angle < -most)
        angle = -most;
    angle *= seconds * game_frame_rate;
    if (RS_abs(angle) > RS_abs(distance))
        angle = distance;

    float cosine;
    float sine = RS_sinCos(&cosine, angle);
    // Turns the three axes around the y axis.
    float x;
    x = transform->rotation[2].u.values[0];
    transform->rotation[2].u.values[0] = x * cosine + transform->rotation[2].u.values[2] * sine;
    transform->rotation[2].u.values[2] = transform->rotation[2].u.values[2] * cosine - x * sine;
    x = transform->rotation[0].u.values[0];
    transform->rotation[0].u.values[0] = x * cosine + transform->rotation[0].u.values[2] * sine;
    transform->rotation[0].u.values[2] = transform->rotation[0].u.values[2] * cosine - x * sine;
    x = transform->rotation[1].u.values[0];
    transform->rotation[1].u.values[0] = x * cosine + transform->rotation[1].u.values[2] * sine;
    transform->rotation[1].u.values[2] = transform->rotation[1].u.values[2] * cosine - x * sine;

    if (seconds * game_frame_rate != 0.0f)
        angle /= seconds * game_frame_rate;
    else
        angle = 0.0f;
    *turn = angle;
    return angle;
}

// Turns a roaming object up or down, towards an angle, and returns how fast it turns, in radians per frame.
//
// pitch: how far it points up now, wanted: how far it is to point up, most: the most that it turns in a frame.
float RS_roamTurnToPitch(AIMOVEfreeRoaming *, Transform *transform, float wanted, float pitch, float seconds, float most)
{
    float turn = RS_angleDifference(RS_angleStep(pitch, wanted, most), pitch);
    Vec3 axis;
    if (transform->rotation[2].u.values[0] != 0.0f || transform->rotation[2].u.values[2] != 0.0f) {
        axis.u.values[0] = transform->rotation[2].u.values[2];
        axis.u.values[1] = 0.0f;
        axis.u.values[2] = -transform->rotation[2].u.values[0];
    } else {
        axis.u.values[0] = transform->rotation[1].u.values[0];
        axis.u.values[1] = 0.0f;
        axis.u.values[2] = transform->rotation[1].u.values[2];
    }
    float angle = turn * seconds * game_frame_rate;
    float distance = RS_angleDifference(wanted, pitch);
    if (RS_abs(angle) > RS_abs(distance))
        angle = distance;
    RS_transformRotateAxisDeg(transform, &axis, RS_toDegrees(angle));
    return turn;
}

// Lets an object that roams lean into a turn, from the way that it leans now.
void RS_roamLeanIntoTurnFromTransform(AIMOVEfreeRoaming *roaming, Transform *transform, float turn)
{
    RS_roamLeanIntoTurn(roaming, transform, turn, RS_getRoll(*transform));
}

// Brings the speed of a roaming object closer to a given one, with its usual acceleration.
void RS_roamApproachSpeedDefault(AIMOVEfreeRoaming *roaming, Transform *transform, float speed)
{
    RS_roamApproachSpeed(roaming, transform, speed, roaming->acceleration);
}

// Turns the velocity of a roaming object up or down so that it goes along the ground, and keeps its speed. normal: stands upright on the
// ground.
void RS_roamFollowGround(AIMOVEfreeRoaming *, Transform *transform, const Vec3 *normal)
{
    Vec3 along;
    along.u.values[0] = transform->velocity.u.values[0];
    along.u.values[2] = transform->velocity.u.values[2];
    if (normal->u.values[1] != 0.0f)
        along.u.values[1] = (-normal->u.values[0] * along.u.values[0] - normal->u.values[2] * along.u.values[2]) / normal->u.values[1];
    else
        along.u.values[1] = 10000.0f;

    float length = RS_vec3Length(&along);
    float scale;
    if (length != 0.0f)
        scale = transform->speed / length;
    else
        scale = 0.0f;
    transform->velocity.RS_setScaled(along, scale);
    transform->speed = RS_vec3Length(&transform->velocity);
}

// Sets the high speed of a roaming object, at once or slowly in some seconds.
void RS_roamSetHighSpeed(AIMOVEfreeRoaming *roaming, float speed, float seconds)
{
    if (seconds <= 0.0f) {
        roaming->high_speed = speed;
    } else {
        roaming->high_speed_change.time_left = seconds;
        roaming->high_speed_change.new_speed = speed;
        roaming->high_speed_change.old_speed = roaming->high_speed;
        roaming->high_speed_change.duration = seconds;
    }
}

// Sets the low speed of a roaming object, at once or slowly in some seconds.
void RS_roamSetLowSpeed(AIMOVEfreeRoaming *roaming, float speed, float seconds)
{
    if (seconds <= 0.0f) {
        roaming->low_speed = speed;
    } else {
        roaming->low_speed_change.time_left = seconds;
        roaming->low_speed_change.new_speed = speed;
        roaming->low_speed_change.old_speed = roaming->low_speed;
        roaming->low_speed_change.duration = seconds;
    }
}

// Moves a roaming object by its velocity, for one frame.
void RS_roamMove(AIMOVEfreeRoaming *, Transform *transform)
{
    transform->position.RS_addScaled(transform->velocity, frame_seconds);
}

// Runs the script of a roaming object that leaves the fight, if it has one and it has not run yet.
void RS_roamRunLeaveScript(AIMOVEfreeRoaming *roaming)
{
    L3DroamingPart *part = roaming->l3d_part;
    if (part->leave_script && !roaming->has_left) {
        roaming->has_left = 1;
        L3Dobject *l3d_obj = roaming->move->l3d_obj;
        RS_scriptRun(l3d_obj->RS_getAddress(part->leave_script), 1, l3d_obj, l3d_obj);
    }
}

// Nothing to do in this state.
void RS_roamUpdateNothing(AIMOVEfreeRoaming *roaming)
{
}

// ROAMING_TURN for one frame. RS_roamLeadFlockAttack would give RS_roamUpdateTurn the width of the flock instead.
void RS_roamUpdateTurnAlone(AIMOVEfreeRoaming *roaming)
{
    RS_roamUpdateTurn(roaming, 0.0f);
}

// ROAMING_STAND, for one frame: it slows down until it stands. If it is a character, its animation changes now and then.
void RS_roamUpdateStand(AIMOVEfreeRoaming *roaming)
{
    RS_roamApproachSpeed(roaming, &roaming->move->object->RS_changeTransform(), 0.0f, roaming->acceleration);
    OBJcharacter *character = roaming->move->RS_getCharacter();
    if (character)
        RS_roamUpdateIdleAnimation(roaming, character);
}

// ROAMING_AREA, for one frame: it goes to a place in its area. If it is to stay there it stops, otherwise it goes to another place now and then.
void RS_roamUpdateStayInArea(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    int is_staying = roaming->RS_isStaying();
    if (!is_staying)
        RS_roamChangeAreaPlace(roaming, 0);

    float distance_aside;
    int is_avoiding;
    float distance = RS_roamSteerTowards(roaming, &transform, &roaming->state_data.area.place, &distance_aside, &is_avoiding, 0.0f,
                                         ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
    float speed = roaming->speed;
    if (is_staying && RS_abs(distance) < 2.0f)
        speed = 0.0f;
    RS_roamApproachSpeed(roaming, &transform, speed, roaming->acceleration);
}

// Brings the speed of a roaming object closer to a given one, and its velocity with it.
void RS_roamApproachSpeed(AIMOVEfreeRoaming *roaming, Transform *transform, float speed, float acceleration)
{
    RS_approachSpeed(roaming, transform, speed, acceleration);
}

// Counts down until a roaming object in an area goes to another place, and then chooses that. area 0: the one that it has.
void RS_roamChangeAreaPlace(AIMOVEfreeRoaming *roaming, L3Dobject *area)
{
    if (!area)
        area = roaming->area;
    roaming->state_data.area.time_left -= frame_seconds;
    if (roaming->state_data.area.time_left <= 0.0f) {
        RS_areaRandomPlace(roaming, area, &roaming->state_data.area.place);
        roaming->state_data.area.time_left = RS_randRange(5.0f, 10.0f);
    }
}

// Sets how a roaming object attacks. If it is attacking already, it starts again.
void RS_roamSetAttackWay(AIMOVEfreeRoaming *roaming, int way)
{
    if (roaming->attack_way == way)
        return;
    roaming->attack_way = way;
    int state = roaming->state;
    if (state < ROAMING_FIRST_ATTACK)
        return;
    if (state <= ROAMING_LAST_ATTACK)
        roaming->RS_startAttack();
}

// While it has ROAMING_CAN_RISE an object waits until its attack wave has room for it, and does not fire. Then it rises, after up to 5 seconds. Without an
// attack wave it waits until something else makes it rise.
void RS_roamUpdateWait(AIMOVEfreeRoaming *roaming)
{
    AIfire *weapon = roaming->move->RS_getMainWeapon();
    if (weapon)
        weapon->wait_time = weapon->burst_gap;
    if (roaming->wave && RS_attackWaveTryJoin(roaming->wave))
        roaming->RS_startRise(RS_randFloatMax(5.0f));
}

// Moves a roaming object that has just been launched, for one frame: straight on. When the time is over it goes on as usual.
void RS_roamUpdateLaunch(AIMOVEfreeRoaming *roaming)
{
    roaming->launch_time -= frame_seconds;
    if (roaming->launch_time <= 0.0f)
        roaming->flags &= ~(ROAMING_OFF | ROAMING_KEEP_SAVED_STATE);
    R3Object *object = roaming->move->object;
    RS_roamUpdateVelocity(roaming, &object->RS_changeTransform());
    object->RS_applyTransform();
}

// Sets the velocity of a roaming object from the direction that it points in and its speed. If it drifts, the velocity only comes
// closer to that.
void RS_roamUpdateVelocity(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    if (roaming->drift == 0.0f) {
        transform->velocity.u.values[0] = transform->rotation[2].u.values[0] * transform->speed;
        transform->velocity.u.values[1] = transform->rotation[2].u.values[1] * transform->speed;
        transform->velocity.u.values[2] = transform->rotation[2].u.values[2] * transform->speed;
    } else {
        float share;
        if (roaming->drift < 1.0f)
            share = (1.0f - roaming->drift) * (0.2f - roaming->drift_rate) + roaming->drift_rate;
        else
            share = roaming->drift_rate;
        share *= frame_seconds * game_frame_rate;
        if (share > 1.0f)
            share = 1.0f;
        float speed = transform->speed;
        float x = transform->velocity.u.values[0];
        float y = transform->velocity.u.values[1];
        float z = transform->velocity.u.values[2];
        transform->velocity.u.values[0] = x + (transform->rotation[2].u.values[0] * speed - x) * share;
        transform->velocity.u.values[1] = y + (transform->rotation[2].u.values[1] * speed - y) * share;
        transform->velocity.u.values[2] = z + (transform->rotation[2].u.values[2] * speed - z) * share;
    }
    transform->speed = RS_vec3Length(&transform->velocity);
}

// ROAMING_MATCH_SPEED: it stays on its path and takes over the speed of another object, for as long as that one exists.
void RS_roamUpdateMatchSpeed(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = RS_handleToObject(roaming->state_data.match_speed.object_handle);
    if (object) {
        float target = object->transform.speed;
        if (roaming->state_data.match_speed.speed < target) {
            roaming->state_data.match_speed.speed += roaming->acceleration * frame_seconds;
            if (roaming->state_data.match_speed.speed > target)
                roaming->state_data.match_speed.speed = target;
        } else if (roaming->state_data.match_speed.speed > target) {
            roaming->state_data.match_speed.speed -= roaming->acceleration * frame_seconds;
            if (roaming->state_data.match_speed.speed < target)
                roaming->state_data.match_speed.speed = target;
        }
        RS_pathSetSpeedTarget(roaming->move->path, roaming->state_data.match_speed.speed, 0.0f, 0);
    }
    roaming->move->RS_followPath(frame_seconds);
}

}

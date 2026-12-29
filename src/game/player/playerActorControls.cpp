#include "audio/events.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player/stats.h"
#include "player_craft/player_gun.h"
#include "system/pad.h"

// Sets up which buttons a player on foot uses. One who only goes where the stick points gets other axes for looking and aiming.
void PLAYERactor::RS_initControls()
{
    PLAYER::RS_initControls();
    int up_axis = PAD_C_STICK_Y;

    RS_getInput()->RS_setAxisInverted(PAD_STICK_Y, 0);
    RS_getInput()->RS_setAxisInverted(up_axis, 0);
    RS_getInput()->RS_setMask(BUTTON_SPIN, 0);
    RS_getInput()->axis_indices[AXIS_C_STICK_X] = INPUT_NO_AXIS;
    RS_getInput()->axis_indices[AXIS_C_STICK_Y] = INPUT_NO_AXIS;
    RS_getInput()->RS_setMask(BUTTON_FIRE, 0);
    RS_getInput()->RS_setMask(BUTTON_COCKPIT, 0);
    RS_getInput()->RS_setMask(BUTTON_SECOND_WEAPON, PAD_BUTTON_B);
    RS_getInput()->RS_setUseOtherButtons(BUTTON_SECOND_WEAPON, 1);
    RS_getInput()->RS_setUseOtherButtons(BUTTON_CHANGE_WEAPON, 1);
    if (RS_movesByStickOnly()) {
        RS_getInput()->axis_indices[AXIS_FIRE] = PAD_C_STICK_X;
        RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = up_axis;
        RS_getInput()->axis_indices[AXIS_AIM] = PAD_C_STICK_X;
        RS_getInput()->axis_indices[AXIS_OTHER_AIM] = up_axis;
        RS_getInput()->is_axis_round[AXIS_FIRE] = 1;
        RS_getInput()->is_axis_round[AXIS_OTHER_FIRE] = 1;
        RS_getInput()->RS_setMask(BUTTON_SABER, PAD_BUTTON_A);
        RS_getInput()->RS_setUseOtherButtons(BUTTON_SABER, 1);
        RS_getInput()->RS_setMask(BUTTON_FIRE, PAD_BUTTON_A);
        RS_getInput()->RS_setMask(BUTTON_AIM, PAD_BUTTON_A);
    } else {
        RS_getInput()->RS_setMask(BUTTON_FIRE, PAD_BUTTON_A);
        RS_getInput()->RS_setMask(BUTTON_AIM, PAD_BUTTON_A);
        RS_getInput()->RS_setMask(BUTTON_SABER, PAD_BUTTON_A);
        RS_getInput()->RS_setUseOtherButtons(BUTTON_SABER, 1);
        RS_getInput()->RS_setMask(BUTTON_LOCK, PAD_TRIGGER_L);
        RS_getInput()->RS_setUseOtherButtons(BUTTON_LOCK, 1);
    }
    RS_getInput()->RS_setMask(BUTTON_JUMP, PAD_BUTTON_X);
    RS_getInput()->axis_indices[AXIS_CROUCH] = PAD_AXIS_TRIGGER_RIGHT;
    RS_getInput()->RS_setMask(BUTTON_ROLL, PAD_TRIGGER_Z);
    RS_getInput()->axis_indices[AXIS_ROLL] = PAD_AXIS_TRIGGER_LEFT;
    RS_getInput()->RS_setMask(BUTTON_BLOCK, PAD_BUTTON_B);
    RS_getFirstController()->RS_init(0);
    RS_getSecondController()->RS_init(1);
    RS_getFirstController()->is_stick_slow = RS_hasSlowStick();
}

// How fast a player on foot goes at a step of the stick: RS_updateControls goes over from one step to the next.
float PLAYERactor::RS_getStepSpeed(int step)
{
    switch ((unsigned int)step) {
    case 0:
        return 0.0f;
    case 1:
        return RS_getActorConfigConst()->speed_step_1;
    case 2:
        return RS_getActorConfigConst()->min_walking_speed;
    case 3:
        return RS_getActorConfigConst()->speed_step_3;
    case 4:
        return RS_getActorConfigConst()->speed_step_4;
    case 5:
    default:
        return RS_getActorConfigConst()->max_speed;
    }
}

// The value, but below 0 if sign is.
inline float RS_withSign(float value, float sign)
{
    if (sign < 0.0f)
        value = -value;
    return value;
}

// A player on foot turns to where he wants to go, for one frame: faster the farther the stick is moved, and slower the faster he walks.
void PLAYERactor::RS_turnToWay(float seconds, const Vec3 *way, float speed, Transform *transform, PLAYERcontrollerInfo *controls)
{
    RS_getWantedTurn()->RS_clear();

    PLAYERcontrollerInfo *info;

    if (controls)
        info = controls;
    else
        info = RS_getFirstController();

    float stick = 1.0f;

    if (controls) {
        if (info->steps[0] == 0 && info->step_values[0] < 0.5f)
            return;
        stick = info->stick_length;
    }

    int is_still = RS_getFirstController()->stick_length == 0.0f;

    if (RS_transformGetAngleTo(transform, &RS_getWantedTurn()->u.values[1], way, 2)) {
        stick *= 1.1f;

        float rate = stick * stick;

        if (is_still) {
            float part = RS_getWantedTurn()->u.values[1] * 0.2f;
            float most_rate = rate * 5.0f;

            rate = RS_clamp(part, 0.0f, 1.0f) * most_rate + 2.0f;
        } else {
            rate = rate * 10.0f + 2.0f;
        }

        float angle = RS_abs(RS_getWantedTurn()->u.values[1]);

        if (angle > 1.0f) {
            float most = speed * seconds;
            float turn;

            if (RS_getActorState() != ACTOR_JUMPS) {
                angle = angle * seconds * rate;

                float part = RS_clamp(transform->speed / RS_getSpeedStep3(), 0.0f, 1.0f);

                angle = RS_lerp(angle, angle * 0.5f, part);
                if (angle > most)
                    angle = most;
                turn = RS_withSign(angle, RS_getWantedTurn()->u.values[1]);
            } else {
                turn = most;
                if (RS_getWantedTurn()->u.values[1] < 0.0f)
                    turn = -turn;
            }
            RS_transformRotateAxisDeg(transform, &transform->rotation[1], turn);
        }
    }
}

// Where a player on foot wants to look: at the target that he has locked on, else where the second stick points, or else where the first one does.
// controls gets the controls of that stick, 0: none of them.
void PLAYERactor::RS_getLookDirection(Vec3 *look, PLAYERcontrollerInfo **controls)
{
    if (!RS_movesByStickOnly()) {
        if (RS_isLocking()) {
            WeaponTarget target;
            int is_found = 0;

            if (RS_getLockedTarget(&target)) {
                R3Object *object = RS_handleToObject(target.object_handle);

                if (object) {
                    Vec3 place;
                    Vec3 way;

                    object->RS_getAimPoint(target.point, &place);
                    way.RS_setDifference(place, RS_getTransform()->position);
                    way.u.values[1] = 0.0f;
                    if (!RS_isNear(way, zero_vector) && (RS_getActorConfig()->walks_all_ways || way.RS_dot(RS_getTransform()->rotation[2]) > 0.0f)) {
                        is_found = 1;
                        RS_vec3Normalize(&way);
                        *look = way;
                    }
                }
            }
            if (!is_found) {
                if (RS_getActorConfig()->walks_all_ways) {
                    *look = RS_getTransform()->rotation[2];
                    *controls = 0;
                } else if (RS_isNearZero(RS_getFirstController()->stick_length)) {
                    *look = RS_getTransform()->rotation[2];
                    *controls = 0;
                } else {
                    *look = RS_getFirstController()->stick_direction;
                    *controls = RS_getFirstController();
                }
            } else {
                if (RS_isNearZero(RS_getFirstController()->stick_length))
                    *controls = 0;
                else
                    *controls = RS_getFirstController();
            }
        } else if (RS_isNearZero(RS_getFirstController()->stick_length)) {
            *look = RS_getTransform()->rotation[2];
            *controls = 0;
        } else {
            *look = RS_getFirstController()->stick_direction;
            *controls = RS_getFirstController();
        }
    } else if (!RS_isNear(RS_getSecondController()->stick_direction, zero_vector)) {
        *look = RS_getSecondController()->stick_direction;
        *controls = RS_getSecondController();
    } else {
        *look = RS_getFirstController()->stick_direction;
        *controls = RS_getFirstController();
    }
}

// Which way the body of a player on foot points: usually where he goes. If he can walk sideways and backwards, it is one of the ways that his
// character has animations for, and otherwise it turns from the way that he goes to the one that he looks in, but only so far.
void PLAYERactor::RS_getBodyDirection(const Vec3 *walk, const Vec3 *look, Vec3 *result)
{
    Vec3 way = *walk;

    if (RS_isNear(*walk, zero_vector)) {
        way = RS_getTransform()->rotation[2];
    } else if (!RS_getActorConfig()->walks_all_ways) {
        *result = *walk;
        return;
    }

    Transform axes;

    RS_transformReset(&axes);
    axes.rotation[2] = way;
    axes.rotation[1] = RS_getTransform()->rotation[1];
    RS_transformStraighten(&axes);

    ActorWay new_way = RS_findWay(RS_getTransform(), walk, look);

    RS_setWay(new_way);
    if (new_way) {
        Matrix34 matrix;

        RS_getWayDirection(new_way, result);
        Mtx43ToMtxScaled(&axes, matrix);
        fn_8003E8E0(result, matrix, result);
    } else {
        float turn = way.RS_dot(*look);
        float most = RS_getActorConfig()->minus_x_yaw;

        if (look->RS_dot(axes.rotation[0]) > 0.1f)
            most = RS_getActorConfig()->x_yaw;
        most = most * 0.9f - 10.0f;

        turn = RS_toDegrees(RS_acos(turn));
        if (RS_abs(turn) < most) {
            *result = way;
        } else {
            Vec3 turned;
            Vec3 axis;

            turn = most;
            RS_vec3Cross(&axis, &way, look);
            RS_rotateAroundAxisDeg(turned, way, axis, turn);
            RS_vec3Normalize(&turned);
            turn = turned.RS_dot(*look);
            RS_acos(turn); // UNUSED: nothing looks at the result
            if (turn >= 0.0f)
                *result = turned;
            else
                *result = *look;
        }
    }
}

// A player on foot: the way that he goes, seen from where he looks. Without a direction to look in it is always forward.
ActorWay PLAYERactor::RS_findWay(const Transform *transform, const Vec3 *walk, const Vec3 *look)
{
    if (RS_isNear(*walk, zero_vector))
        return ACTOR_WAY_NONE;
    if (RS_isNear(*look, zero_vector))
        return ACTOR_WAY_FORWARD;

    Transform axes;
    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 direction;

    RS_transformReset(&axes);
    axes.rotation[2] = *walk;
    RS_transformStraighten(&axes);
    Mtx43ToMtxScaled(&axes, matrix);
    RS_mtxInverse(inverse, matrix);
    fn_8003E8E0(&direction, inverse, look);

    float angle = RS_toDegrees(atan2(direction.u.values[0], direction.u.values[2]));

    if (angle < 0.0f)
        angle += 360.0f;

    int sector = (signed char)(angle / 45.0f);

    if (sector < 0)
        sector = 0;
    else if (sector > 7)
        sector = 0;
    return RS_getWayOfSector(sector);
}

// A player on foot aims his character in a direction. Without a direction he aims straight ahead.
void PLAYERactor::RS_aimInDirection(Vec3 *direction, int unk_r5)
{
    if (RS_isNear(*direction, zero_vector)) {
        RS_playerAimByAngles(0.0f, 0.0f);
    } else {
        Transform place;
        Vec3 point;
        Vec3 unused;

        RS_getMuzzle(&place);
        place.position.u.values[0] = RS_getTransform()->position.u.values[0];
        place.position.u.values[2] = RS_getTransform()->position.u.values[2];
        point.RS_setAlong(place.position, *direction, 1000.0f);
        RS_playerAimAtPoint(point);
    }
}

// A player on foot aims his character in a direction that is in his own axes.
void PLAYERactor::RS_aimInLocalDirection(const Vec3 &direction)
{
    Vec3 world_direction = direction;

    RS_directionToWorld(&world_direction, 0);
    RS_aimInDirection(&world_direction, 0);
}

// The laser that a character holds in his hand gets a target, 0: none.
inline void RS_aimLaserAt(OBJcharacter *character, const WeaponTarget *target)
{
    if (RS_characterGetWeapon(character)) {
        WPNbasic *weapon = dynamic_cast<WPNbasic *>(RS_characterGetWeapon(character));

        if (weapon) {
            WPNCtrlBase *control = weapon->RS_getWeapon(0);

            if (control) {
                WPNCtrlLaser *laser = dynamic_cast<WPNCtrlLaser *>(control);

                if (laser)
                    laser->RS_aimAt(target, target ? 1 : 0);
            }
        }
    }
}

// A player on foot aims, for one frame: at first_point if his line for aiming is shown, else at the target that he has chosen or at the enemy that he
// looks at, or else to where he looks. His shots follow a target only until he really points at it.
void PLAYERactor::RS_updateAim(float seconds, const Vec3 *look)
{
    if (!RS_isAiming() || !RS_canAim()) {
        RS_directionTurnerStart(&aim_turner, RS_getAimTurnSpeed(), &z_vector, &z_vector);
        *RS_getLocalAimDirection() = z_vector;
        return;
    }

    Vec3 direction = *look;
    int has_aim = 0;
    float distance = 1.0f;
    Vec3 place;
    Transform muzzle;

    RS_getMuzzle(&muzzle);
    muzzle.position.u.values[0] = RS_getTransform()->position.u.values[0];
    muzzle.position.u.values[2] = RS_getTransform()->position.u.values[2];

    if (RS_canFire()) {
        if (RS_isAimPointUsed()) {
            RS_tagPointUpdate(&RS_playerGetAimPoint(), seconds, 0);
            if (!RS_tagPointIsValid(&RS_playerGetAimPoint()))
                RS_setLookPointUsed(0);
        }
        if (!RS_isAimPointUsed()) {
            WeaponTarget target;
            float part = RS_clamp(RS_getAimRangePart(), 0.0f, 1.0f);
            float range = RS_getActorConfig()->close_target_range;

            range = RS_lerp(range, RS_getActorConfig()->target_range, part);
            if ((RS_isLocking() && RS_getLockedTarget(&target)) || RS_findTarget(&muzzle.position, look, &target, range, 500.0f)) {
                if (aim_target.object_handle != target.object_handle || aim_target.point != target.point) {
                    aim_target = target;
                    keeps_aim_target = 0;
                    RS_aimLaserAt(RS_getCharacter(), &aim_target);
                }

                R3Object *object = RS_handleToObject(target.object_handle);

                if (object) {
                    object->RS_getAimPoint(target.point, &place);
                    direction.RS_setDifference(place, RS_getTransform()->position);
                    direction.u.values[1] = -direction.u.values[1];
                    if (!RS_isNear(direction, zero_vector))
                        distance = RS_vec3Normalize(&direction);
                    else
                        direction = *look;
                    has_aim = 1;
                } else {
                    keeps_aim_target = 1;
                    aim_target.object_handle = -1;
                }

                if (!keeps_aim_target) {
                    Vec3 way;

                    way.RS_setDifference(place, muzzle.position);

                    float length = RS_vec3Normalize(&way);
                    float cosine = muzzle.rotation[2].RS_dot(way);

                    if (length < 2.0f ? cosine >= 0.9f : cosine >= 0.95f)
                        keeps_aim_target = 1;
                }
            } else {
                RS_aimLaserAt(RS_getCharacter(), 0);
                aim_target.object_handle = -1;
                keeps_aim_target = 1;
            }
            RS_setFireOff(keeps_aim_target ^ 1);
        } else {
            place = RS_playerGetAimPoint().RS_getTransform().position;
            direction.RS_setDifference(place, RS_getTransform()->position);
            direction.u.values[1] = -direction.u.values[1];
            if (!RS_isNear(direction, zero_vector))
                distance = RS_vec3Normalize(&direction);
            else
                direction = *look;
            has_aim = 1;
        }
    }

    Vec3 local = direction;

    RS_directionToLocal(&local, 0);
    if (local.u.values[2] < 0.0f) {
        if (RS_isAimPointUsed() || local.u.values[2] >= -0.08f) {
            if (!RS_isNearZero(local.u.values[0]) && !RS_isNearZero(local.u.values[1])) {
                local.u.values[2] = 0.0f;
                RS_vec3Normalize(&local);
            }
        } else {
            local = z_vector;
        }
    }
    if (local.u.values[2] >= 0.0f) {
        if (RS_getAimTime() == 0.0f)
            RS_directionTurnerStart(&aim_turner, RS_getAimTurnSpeed(), &local, &local);
        else
            RS_directionTurnerSetTarget(&aim_turner, &local);
    }
    RS_directionTurnerUpdate(&aim_turner, seconds);

    Vec3 aim = aim_turner.direction;

    if (aim.u.values[2] < 0.0f)
        aim.u.values[2] = -aim.u.values[2];
    *RS_getLocalAimDirection() = local;

    if (!RS_isNear(aim, zero_vector)) {
        if (!has_aim) {
            RS_vec3Normalize(&aim);
            RS_aimInLocalDirection(aim);
        } else {
            aim.u.values[1] = -aim.u.values[1];
            if (RS_isAtLeast(aim.u.values[1], 0.98f)) {
                aim.u.values[1] = 0.98f;
                aim.u.values[0] = 0.0f;
                aim.u.values[2] = RS_abs(cosf(fn_8003D55C(0.98f)));
            }
            RS_directionToWorld(&aim, 0);
            place.RS_setAlong(RS_getTransform()->position, aim, distance);
            RS_playerAimAtPoint(place);
        }

        float pitch = RS_getCharacter()->gun_pitch;
        float yaw = RS_getCharacter()->gun_yaw;
        Vec3 angles;

        angles.RS_set(pitch, yaw, 0.0f);
        filter.RS_addInput(frame_seconds, angles);

        yaw = filter.averages[0].u.values[1];
        pitch = filter.averages[0].u.values[0];
        RS_setAimYaw(RS_toDegrees(yaw));
        RS_setAimPitch(RS_toDegrees(pitch));
        RS_getCharacter()->gun_yaw = yaw;
        RS_getCharacter()->gun_pitch = pitch;
    }
}

// A player on foot holds his weapon up as long as he aims, holds a weapon that is thrown or has a target, and for a second after he has fired.
// While he holds it up he can fire. For one frame.
void PLAYERactor::RS_updateWeaponRaised(float seconds)
{
    WeaponTarget target;

    RS_setAimTime(RS_getAimTime() + seconds);
    RS_setAimRangePart(1.0f);
    if (RS_actorGetAimButton(RS_getInput()) > 0.0f || RS_isAimPointUsed() || RS_weaponTypeIsLightSaber(RS_getHeldWeaponType())
        || RS_getLockedTarget(&target)) {
        if (!RS_isAiming())
            RS_setAiming(1);
        if (RS_isAiming())
            RS_setAimTimeLeft(1.0f);
    } else {
        RS_setAimTimeLeft(RS_getAimTimeLeft() - seconds);
        if (RS_getAimTimeLeft() < 0.0f)
            RS_setAimTimeLeft(0.0f);
        if (RS_getAimTimeLeft() <= 0.0f && RS_isAiming())
            RS_setAiming(0);
    }
    RS_updateWeaponButtons();
    if ((!RS_canFire() || !RS_isAiming()) && !RS_weaponTypeIsLightSaber(RS_getHeldWeaponType()))
        RS_setFireOff(1);
    else
        RS_setFireOff(0);
}

// A player on foot aims his character at a place, and notes the angles and the direction of that.
void PLAYERactor::RS_lookAtPoint(const Vec3 *point, int unk_r5)
{
    RS_getCharacter()->RS_lookAt(*point);
    RS_getLookAngles()->u.values[0] = RS_toDegrees(RS_getCharacter()->head_pitch);
    RS_getLookAngles()->u.values[1] = RS_toDegrees(RS_getCharacter()->head_yaw);

    Transform transform = *RS_getTransform();
    Vec3 direction;
    Vec3 unused;
    Vec3 unused_2;

    direction.RS_setDifference(*point, transform.position);
    RS_vec3Normalize(&direction);
    RS_directionToLocal(&direction, 0);
    *RS_getLocalLookDirection() = direction;
}

// A player on foot aims at something far away in a direction that is in his own axes.
void PLAYERactor::RS_lookInLocalDirection(const Vec3 &direction)
{
    if (!RS_isNear(direction, zero_vector)) {
        Vec3 world_direction = direction;

        RS_directionToWorld(&world_direction, 0);
        RS_lookInDirection(&world_direction, 0);
    }
}

// A player on foot turns his character's head to what he looks at, for one frame: second_point if it is used, else his target, or else where he aims.
void PLAYERactor::RS_updateLook(float seconds)
{
    if (RS_isLookPointUsed()) {
        RS_tagPointUpdate(&RS_getLookPoint(), seconds, 0);
        if (!RS_tagPointIsValid(&RS_getLookPoint()))
            RS_setLookPointUsed(0);
    }
    RS_getCharacter()->RS_stopLooking();
    if (!RS_isLookPointUsed()) {
        WeaponTarget target;
        R3Object *object;

        if ((RS_getLockedTarget(&target) && (object = RS_handleToObject(target.object_handle)) != 0)
            || (targeting->RS_getTarget(&target) && (object = RS_handleToObject(target.object_handle)) != 0)) {
            Vec3 place;

            object->RS_getAimPoint(target.point, &place);
            RS_lookAtPoint(&place, 0);
            RS_getCharacter()->RS_startLooking();
        } else {
            *RS_getLocalLookDirection() = *RS_getLocalAimDirection();
            RS_lookInLocalDirection(*RS_getLocalLookDirection());
        }
    } else {
        RS_getCharacter()->RS_startLooking();

        Vec3 place = RS_getLookPoint().RS_getTransform().position;

        RS_lookAtPoint(&place, 0);
    }
}

// The controls of a player on foot, for one frame: which buttons count, what the two sticks say, and whether he jumps, crouches or rolls.
void PLAYERactor::RS_updateControls(float seconds)
{
    RS_getInput(); // not used

    if (RS_getObject()->object_flags & OBJECT_ION_DISABLED) {
        RS_getFirstController()->is_stick_slow = 1;
        RS_getFirstController()->smoothing_scale = 2.0f;
    } else {
        RS_getFirstController()->is_stick_slow = RS_hasSlowStick();
        RS_getFirstController()->smoothing_scale = 1.0f;
    }

    if (RS_isAimPointUsed() || RS_getActorState() == ACTOR_CLIMBS || RS_getActorState() == ACTOR_FALLS || RS_getActorState() == ACTOR_JUMPS
        || RS_getActorState() == ACTOR_ROLLS || RS_getCharacter()->RS_isStriking()) {
        RS_getInput()->RS_setButtonOff(BUTTON_COCKPIT, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_TARGETING, 1);
        RS_getInput()->RS_setButtonOff(BUTTON_CHANGE_WEAPON, 1);
    } else {
        RS_getInput()->RS_setButtonOff(BUTTON_COCKPIT, 0);
        RS_getInput()->RS_setButtonOff(BUTTON_TARGETING, 0);
        if (!RS_getCameraManager()->RS_isInCockpitView())
            RS_getInput()->RS_setButtonOff(BUTTON_CHANGE_WEAPON, 0);
    }

    RS_getFirstController()->RS_update(seconds);
    RS_getSecondController()->RS_update(seconds);
    RS_getFirstController()->RS_updateStickDirection(&RS_getUpTransform()->position, &RS_getUpTransform()->rotation[1]);
    RS_getFirstController()->RS_updateSteps(RS_getTransform(), 0);
    RS_getSecondController()->RS_updateStickDirection(&RS_getUpTransform()->position, &RS_getUpTransform()->rotation[1]);
    RS_getSecondController()->RS_updateSteps(RS_getTransform(), 0);
    RS_updateSpecialControls(seconds);
    RS_updateTargetingComputer();

    if (RS_getCharacter()->RS_isStriking() && !RS_getCharacter()->strike_is_on_top)
        RS_setActorState(ACTOR_STRIKES);
    else if (RS_getActorState() == ACTOR_STRIKES)
        RS_setActorState(ACTOR_WALKS);

    // The button for rolling counts as up until he has rolled and it was up.
    if (RS_getActorState() == ACTOR_ROLLS)
        RS_getInput()->RS_setUseOtherButtons(BUTTON_ROLL, 1);
    else if (RS_getInput()->RS_getButton(BUTTON_ROLL) > 0.0f && RS_getInput()->use_other_buttons[BUTTON_ROLL])
        RS_getInput()->use_other_buttons[BUTTON_ROLL] = 0;

    if (RS_canJump() && RS_actorGetJumpButton(RS_getInput()) > 0.0f) {
        if (RS_getCharacter()->RS_isCrouching())
            RS_characterStopCrouch(*RS_getCharacter());

        int kind = 0;

        if (RS_getTransform()->speed > RS_getSpeedStep3()) {
            kind = 2;
            if (RS_getWantedBodyDirection()->RS_dot(*RS_getMoveDirection()) >= 0.0f)
                kind = 1;
        }
        RS_characterJump(*RS_getCharacter(), RS_actorGetJumpButton(RS_getInput()), kind, fall_time < 0.1f && RS_getActorState() == ACTOR_FALLS);
        if (RS_getCharacter()->RS_isInAir())
            RS_setActorState(ACTOR_JUMPS);
    } else if (RS_canCrouch() && RS_actorGetCrouchButton(RS_getInput()) != 0.0f) {
        RS_startCrouch();
    } else if (RS_canRoll()) {
        if (RS_getInput()->RS_getButton(BUTTON_ROLL) > 0.95f) {
            RS_startRoll(0);
        } else if (RS_getActorState() == ACTOR_CROUCHES && RS_getCharacter()->crouch_state == 2
                   && RS_abs(RS_getFirstController()->stick_length) > 0.9f) {
            if (RS_startRoll(1))
                RS_characterStopCrouch(*RS_getCharacter());
        }
    }

    RS_updateGrenades(seconds);
    targeting->RS_update(seconds);
    RS_updateWeaponRaised(seconds);
}

// The buttons of a player on foot are for a weapon that is thrown from now on (12), or for one that shoots (10, 11 and 28).
// He can take the best one of that kind too.
void PLAYERactor::RS_setWeaponButtons(int is_thrown, int takes_weapon)
{
    if (!RS_movesByStickOnly()) {
        if (is_thrown) {
            RS_getInput()->RS_setButtonOff(BUTTON_SABER, 0);
            RS_getInput()->RS_setButtonOff(BUTTON_FIRE, 1);
            RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 1);
            RS_getInput()->RS_setButtonOff(BUTTON_AIM, 1);
            if (takes_weapon) {
                int type = RS_getLightSaberType();

                if (type != ACTOR_NO_WEAPON)
                    RS_selectWeapon(type);
            }
        } else {
            RS_getInput()->RS_setButtonOff(BUTTON_SABER, 1);
            RS_getInput()->RS_setButtonOff(BUTTON_FIRE, 0);
            RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 0);
            RS_getInput()->RS_setButtonOff(BUTTON_AIM, 0);
            if (takes_weapon)
                RS_selectWeapon(RS_getBestGun());
        }
    } else {
        if (is_thrown) {
            RS_getInput()->RS_setButtonOff(BUTTON_SABER, 0);
            RS_getInput()->RS_setButtonOff(BUTTON_FIRE, 1);
            RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 1);
            RS_getInput()->RS_setButtonOff(BUTTON_AIM, 1);
            if (takes_weapon) {
                int type = RS_getLightSaberType();

                if (type != ACTOR_NO_WEAPON)
                    RS_selectWeapon(type);
            }
        } else {
            RS_getInput()->RS_setButtonOff(BUTTON_SABER, 1);
            RS_getInput()->RS_setButtonOff(BUTTON_FIRE, 0);
            RS_getInput()->RS_setButtonOff(BUTTON_SECOND_WEAPON, 0);
            RS_getInput()->RS_setButtonOff(BUTTON_AIM, 0);
            if (takes_weapon)
                RS_selectWeapon(RS_getBestGun());
        }
    }
}

// A player on foot locks on the enemy that he looks at, and on all others within 5 of a place 5 behind it.
void PLAYERactor::RS_findLocks(float range_factor, const Vec3 *direction)
{
    const Vec3 *line = &RS_getTransform()->rotation[2];
    Transform place;

    RS_getMuzzle(&place);
    place.position.u.values[0] = RS_getTransform()->position.u.values[0];
    place.position.u.values[2] = RS_getTransform()->position.u.values[2];
    if (direction)
        line = direction;
    lock_count = 0;
    unk_14a4[0] = -1;
    RS_targetCompClearLocks(&target_computer_switch, player);
    RS_targetCompSetLockMode(&target_computer_switch, player, 1);
    RS_targetCompSetMaxLocks(&target_computer_switch, player, ACTOR_LOCK_COUNT);

    WeaponTarget found;
    if (RS_findTarget(&place.position, line, &found, RS_getActorConfig()->target_range * range_factor, 100.0f)) {
        R3Object *object = RS_handleToObject(found.object_handle);
        const Sphere *sphere = object->RS_getSphere();
        Vec3 middle;
        Vec3 way;
        ObjectIterator iterator;

        way.RS_setDifference(sphere->center, place.position);
        RS_vec3RemoveAxis(&way, &way, &y_vector);
        RS_vec3Normalize(&way);
        middle.RS_setAlong(sphere->center, way, 5.0f);
        main_lock = 0;
        for (int handle = RS_objectIterFirst(GRP_AIMING_AID_TEAM_1, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            object = RS_handleToObject(handle);
            if (object->health > 0 && !(object->object_flags & OBJECT_NO_LOCK_ON)) {
                sphere = object->RS_getSphere();
                if (RS_vec3Distance(&middle, &sphere->center) <= sphere->radius + 5.0f) {
                    WeaponTarget target;

                    target.object_handle = handle;
                    locked_objects[lock_count] = handle;
                    target.point = object->RS_chooseAimPoint(&place.position, line);
                    RS_targetCompAddWaitingLock(&target_computer_switch, player, &target);
                    if (handle == found.object_handle)
                        main_lock = lock_count;
                    lock_count++;
                    if (lock_count >= ACTOR_LOCK_COUNT)
                        break;
                }
            }
        }
        for (unsigned int i = lock_count; i < ACTOR_LOCK_COUNT; i++)
            locked_objects[i] = -1;
        RS_targetCompSetLockKind(&target_computer_switch, player, locked_objects[main_lock], 1);
    }
}

// Gives the object that a player on foot aims at: the one that he has locked on to and chosen, or else the one that he looks at now. Returns 0 if there is none.
// The other parameters are not used any more: targeting has found the target already.
int PLAYERactor::RS_findTarget(const Vec3 *, const Vec3 *, WeaponTarget *target, float, float)
{
    int unused[14];

    return targeting->RS_getTarget(target);
}

// A player on foot locks on to enemies while button 30 is down. This is done once per frame.
void PLAYERactor::RS_updateLocks()
{
    Transform place;

    if (RS_isInCockpitView()) {
        if (lock_count) {
            RS_targetCompClearLocks(&target_computer_switch, player);
            lock_count = 0;
            lock_state = ACTOR_LOCK_WAITS;
            lock_time = 0.0f;
        }
        place = RS_getCameraManager()->RS_getActiveCamera()->transform;
        RS_targetCompSetAimTransform(&target_computer_switch, player, &place);
        return;
    }

    Vec3 direction;
    int is_again;

    place = *RS_getTransform();
    place.position.RS_addScaled(y_vector, 1.4f);
    RS_targetCompSetAimTransform(&target_computer_switch, player, &place);
    if (RS_getFirstController()->stick_direction.RS_lengthSquared() > 0.1f)
        direction = RS_getFirstController()->stick_direction;
    else
        direction = place.rotation[2];
    RS_getInput()->use_other_buttons[BUTTON_LOCK] = 0;
    lock_time += frame_seconds;
    do {
        is_again = 0;
        switch (lock_state) {
        case ACTOR_LOCK_WAITS:
            if (RS_getInput()->RS_getButton(BUTTON_LOCK) != 0.0f) {
                RS_findLocks(1.0f, &direction);
                if (!lock_count)
                    RS_findLocks(2.0f, &direction);
                if (!lock_count) {
                    RS_findLocks(1.0f, &direction);
                    lock_state = ACTOR_LOCK_FAILED;
                } else {
                    lock_state = ACTOR_LOCK_ON;
                }
                lock_time = 0.0f;
            }
            break;
        case ACTOR_LOCK_FAILED:
            if (lock_time >= 0.1f) {
                lock_state = ACTOR_LOCK_WAITS;
                is_again = 1;
            }
            break;
        case ACTOR_LOCK_ON:
            RS_setLocking(1);
            if (RS_getInput()->RS_getButton(BUTTON_LOCK) == 0.0f) {
                lock_state = ACTOR_LOCK_ENDS;
                lock_time = 0.0f;
            } else {
                Vec3 unused;
                WeaponTarget target;

                for (unsigned int i = 0; i < ACTOR_LOCK_COUNT; i++) {
                    if (locked_objects[i] != -1) {
                        R3Object *object = RS_handleToObject(locked_objects[i]);

                        if (object && (object->health <= 0 || (object->object_flags & OBJECT_NO_LOCK_ON))) {
                            RS_targetCompRemoveLocksOn(&target_computer_switch, player, locked_objects[i]);
                            locked_objects[i] = -1;
                        }
                    }
                }
                if (!RS_getLockedTarget(&target)) {
                    RS_findLocks(1.0f, &place.rotation[2]);
                    if (!lock_count) {
                        lock_state = ACTOR_LOCK_NONE;
                        lock_time = 0.0f;
                    }
                } else {
                    RS_statsSetTargetLocked(&level_stats, player);
                }
            }
            break;
        case ACTOR_LOCK_ENDS:
            if (lock_time >= 0.5f || !lock_count) {
                lock_state = ACTOR_LOCK_WAITS;
                RS_targetCompClearLocks(&target_computer_switch, player);
                RS_setLocking(0);
            } else if (RS_getInput()->RS_getButton(BUTTON_LOCK) != 0.0f) {
                lock_state = ACTOR_LOCK_WAITS;
                RS_targetCompClearLocks(&target_computer_switch, player);
            }
            break;
        case ACTOR_LOCK_NONE:
            if (RS_getInput()->RS_getButton(BUTTON_LOCK) == 0.0f) {
                lock_state = ACTOR_LOCK_WAITS;
                lock_time = 0.0f;
                RS_setLocking(0);
            }
            break;
        }
    } while (is_again);
}

// Gives the target that a player on foot has locked on to and has chosen. Returns 0 if there is none.
int PLAYERactor::RS_getLockedTarget(WeaponTarget *target)
{
    int unused[26];

    return targeting->RS_getLockedTarget(target);
}

// How far the player on foot presses button 31 or moves axis 14, whichever is more.
float RS_actorGetJumpButton(Input *input)
{
    float axis = RS_abs(input->RS_getAxisValue(AXIS_JUMP));
    float button = input->RS_getButton(BUTTON_JUMP);

    return button >= axis ? button : axis;
}

// How far the player on foot presses the button for crouching: button 26 or axis 15.
float RS_actorGetCrouchButton(Input *input)
{
    float button = input->RS_getButton(BUTTON_CROUCH);
    float axis = RS_abs(input->RS_getAxisValue(AXIS_CROUCH));

    return axis >= button ? axis : button;
}

// How far the player on foot presses what makes him hold his weapon up: button 28, axis 17 or axis 18.
float RS_actorGetAimButton(Input *input)
{
    float button = input->RS_getButton(BUTTON_AIM);
    float first = RS_abs(input->RS_getAxisValue(AXIS_AIM));
    float second = RS_abs(input->RS_getAxisValue(AXIS_OTHER_AIM));

    if (button > first)
        return second >= button ? second : button;
    return second >= first ? second : first;
}

// Whether a player on foot goes where the stick points and never looks at a target meanwhile (PLAYERactor::RS_getLookDirection). So it is with Luke
// on a tauntaun, and with everybody while PLAYERS_WALK_BY_STICK is set.
int PLAYERactor::RS_movesByStickOnly()
{
    int result = 0;

    if (type == PLAYER_TYPE_TAUNTAUN || player_manager->flags & PLAYERS_WALK_BY_STICK)
        result = 1;
    return result;
}

// A player on foot: whether the speed that he goes with, or the step of the other table, has changed since the last frame.
int PLAYERactor::RS_hasSpeedStepChanged()
{
    if (RS_getFirstControllerConst()->steps[0] != RS_getFirstControllerConst()->old_steps[0]
        || RS_getFirstControllerConst()->steps[1] != RS_getFirstControllerConst()->old_steps[1])
        return 1;
    return 0;
}

// A player on foot wants to go where the stick points. The length of the direction is 1, or 0 if the stick is in the middle.
void PLAYERactor::RS_getWantedDirection(Vec3 *direction)
{
    *direction = RS_getFirstControllerConst()->stick_direction;
    if (RS_isNear(*direction, zero_vector))
        direction->RS_clear();
    else
        RS_vec3Normalize(direction);
}

// A player on foot: the way that he walks for one of the eight directions around him, 45 degrees each.
ActorWay PLAYERactor::RS_getWayOfSector(int sector)
{
    switch (sector) {
    case 0:
    case 1:
    case 6:
    case 7:
    default:
        return ACTOR_WAY_FORWARD;
    case 5:
        return ACTOR_WAY_MINUS_X;
    case 3:
    case 4:
        return ACTOR_WAY_BACK;
    case 2:
        return ACTOR_WAY_X;
    }
}

// A player on foot: the direction for one of the ways that he can walk, in his own axes.
void PLAYERactor::RS_getWayDirection(ActorWay way, Vec3 *direction)
{
    switch (way) {
    case ACTOR_WAY_FORWARD:
    default:
        *direction = z_vector;
        break;
    case ACTOR_WAY_BACK:
        *direction = minus_z_vector;
        break;
    case ACTOR_WAY_MINUS_X:
        *direction = minus_x_vector;
        break;
    case ACTOR_WAY_X:
        *direction = x_vector;
        break;
    }
}

// How fast he walks the way that he walks now, without his settings: 8, or -5 for backwards.
float PLAYERactor::RS_getDefaultWaySpeed()
{
    switch (RS_getWay()) {
    case ACTOR_WAY_NONE:
        return 0.0f;
    case ACTOR_WAY_BACK:
        return -5.0f;
    default:
        return 8.0f;
    }
}

// A player on foot: a direction in the axes of the world in those of a transform, or in his own. Without a direction it is ahead.
void PLAYERactor::RS_directionToLocal(Vec3 *direction, const Transform *transform)
{
    if (RS_isNear(*direction, zero_vector)) {
        *direction = z_vector;
    } else {
        Matrix34 matrix;
        const Transform *from;

        if (transform)
            from = transform;
        else
            from = RS_getTransform();
        Mtx43ToMtxScaled(from, matrix);
        RS_mtxInverse(matrix, matrix);
        fn_8003E8E0(direction, matrix, direction);
        RS_vec3Normalize(direction);
    }
}

// A player on foot: a direction in the axes of a transform, or in his own, in those of the world. Without a direction it is ahead.
void PLAYERactor::RS_directionToWorld(Vec3 *direction, const Transform *transform)
{
    const Transform *from;

    if (transform)
        from = transform;
    else
        from = RS_getTransform();
    if (RS_isNear(*direction, zero_vector)) {
        *direction = from->rotation[2];
    } else {
        Matrix34 matrix;

        Mtx43ToMtxScaled(from, matrix);
        fn_8003E8E0(direction, matrix, direction);
        RS_vec3Normalize(direction);
    }
}

// A player on foot: whether he holds his weapon up. When that changes, the time since then starts at 0.
void PLAYERactor::RS_setAiming(int new_is_aiming)
{
    int is_changed = 0;

    if (new_is_aiming != RS_isAiming())
        is_changed = 1;
    is_aiming = new_is_aiming;
    if (is_changed)
        RS_setAimTime(0.0f);
}

// A player on foot: whether the button and the axes for firing do nothing.
void PLAYERactor::RS_setFireOff(int is_off)
{
    RS_getInput()->button_off[BUTTON_FIRE] = is_off;
    RS_getInput()->axis_off[AXIS_FIRE] = is_off;
    RS_getInput()->axis_off[AXIS_OTHER_FIRE] = is_off;
}

// A player on foot aims at something far away in a direction, seen from the place of a transform or his own.
void PLAYERactor::RS_lookInDirection(const Vec3 *direction, const Transform *transform)
{
    Vec3 point;

    if (transform)
        point.RS_setAlong(transform->position, *direction, 500.0f);
    else
        point.RS_setAlong(RS_getTransform()->position, *direction, 500.0f);
    RS_lookAtPoint(&point, 0);
}

void PLAYERactor::RS_updateWantedSpeed(float)
{
}

// A player on foot: whether he can jump now.
int PLAYERactor::RS_canJump()
{
    if (!RS_isInCockpitView()) {
        ActorState now = RS_getActorState();

        if (now == ACTOR_STANDS || now == ACTOR_WALKS || now == ACTOR_FALLS)
            return 1;
    }
    return 0;
}

// A player on foot: whether he can jump again in the air.
int PLAYERactor::RS_canJumpTwice()
{
    return RS_getActorConfigConst()->can_jump_twice;
}

// A player on foot: whether he can crouch now.
int PLAYERactor::RS_canCrouch()
{
    if (!RS_getCharacterConst()->RS_getCrouchAnimation())
        return 0;

    ActorState now = RS_getActorState();

    return now == ACTOR_STANDS || now == ACTOR_WALKS;
}

// A player on foot: whether he can roll now.
int PLAYERactor::RS_canRoll()
{
    if (RS_getCharacterConst()->RS_getRollLeftAnimation() && !RS_isAimPointUsed()) {
        ActorState now = RS_getActorState();

        if (now == ACTOR_STANDS || now == ACTOR_WALKS || now == ACTOR_CROUCHES)
            return 1;
    }
    return 0;
}

// A player on foot: whether he can throw a grenade now: he stands, walks or crouches. PLAYER_TYPE_LUKE_SNOW_SPEEDER, Luke as the pilot of a snow speeder, never can.
int PLAYERactor::RS_canThrowGrenade()
{
    if (type != PLAYER_TYPE_LUKE_SNOW_SPEEDER) {
        ActorState now = RS_getActorState();

        if (now == ACTOR_STANDS || now == ACTOR_WALKS || now == ACTOR_CROUCHES)
            return 1;
    }
    return 0;
}

// A player on foot: whether the stick moves him now: his character does nothing of its own, and strikes only in a way that lets him walk.
int PLAYERactor::RS_canWalk()
{
    if (RS_getCharacterConst()->RS_isStriking() && !RS_getCharacterConst()->strike)
        return 0;
    return !RS_getCharacterConst()->RS_isActive();
}

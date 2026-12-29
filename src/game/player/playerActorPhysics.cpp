#include "audio/events.h"
#include "camera/camera_input.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player/stats.h"
#include "player_craft/player_gun.h"

#define CLIMB_SPEED 10.0f // at most.

// A player on foot has run into something: it does damage to him, and a tauntaun does damage to the character that it runs over. Returns 0 if that
// one is gone now, so that he can go on.
int PLAYERactor::RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal)
{
    if (hit->hit_id_byte == 1 || hit->kind == HIT_KIND_LANDSCAPE || hit->kind == HIT_KIND_TILE || hit->kind == HIT_KIND_ROOM)
        return 1;

    float damage = RS_getCollisionDamage(direction, hit);

    if (is_fatal)
        damage = RS_playerGetHealthStep(this, 6);

    int result = 1;
    int still_there = 1;
    Message message;

    RS_initMessage(message);
    message.hit = hit;
    if (hit->object_handle != NO_HANDLE && type == PLAYER_TYPE_TAUNTAUN && dynamic_cast<OBJcharacter *>(RS_handleResolve(hit->object_handle))) {
        message.sender_handle = RS_getObject()->handle;
        message.shot_handle = RS_getObject()->handle;
        message.side = RS_getObject()->affiliation;
        message.type = MESSAGE_CLOSE_HIT;
        message.damage = (int)RS_getRammingDamage(direction, hit);
        message.direction = 0;
        if (!RS_objectSendMessageByHandle(&message, hit->object_handle)) {
            result = 0;
            still_there = !RS_hitsContainObject(&RS_getClsnHandler()->hits, hit->object_handle);
        }
    }
    if (still_there) {
        R3Object *object = RS_handleToObject(hit->object_handle);

        if (object && object->RS_getCrashDamage()) {
            message.sender_handle = hit->object_handle;
            message.side = object->affiliation;
            message.shot_handle = hit->object_handle;
            message.damage = (int)damage;
            message.direction = 0;
            switch (hit->kind) {
            case 1:
            case 3:
            case 4:
            case 5:
                message.type = MESSAGE_FLAK;
                break;
            case 0:
            default:
                message.type = MESSAGE_CLOSE_HIT;
                break;
            }
            RS_objectSendMessage(&message, RS_getObject());
        }
    }
    return result;
}

// Puts him on the ground below him, if there is some. If that moves him by more than 10, his cameras start anew instead of following him there.
// Returns 0.
int PLAYERactor::RS_keepInBounds(float)
{
    Matrix34 unused_matrices[4];

    if (RS_getGround()->is_found) {
        if (RS_abs(RS_putOnGround(!unk_a08(), 0.0f)) > 10.0f)
            RS_getCameraManager()->RS_restart(0);
    }
    return 0;
}

// A player on foot walks or stands, for one frame: he turns, aims, and moves as fast as his animation, but slower uphill and not through walls.
void PLAYERactor::RS_updateWalk(float seconds)
{
    Transform transform = *RS_getTransform();
    Vec3 look;
    PLAYERcontrollerInfo *controls = 0;
    int has_target = 0;

    RS_getWantedDirection(RS_getMoveDirection());
    RS_getLookDirection(&look, &controls);
    RS_getBodyDirection(RS_getMoveDirection(), &look, RS_getWantedBodyDirection());
    if (RS_isLocking()) {
        WeaponTarget target;

        if (RS_getLockedTarget(&target))
            has_target = 1;
    }
    if (controls || has_target)
        RS_turnToWay(seconds, RS_getWantedBodyDirection(), RS_getConfig()->yaw_speed, &transform, controls);
    RS_getTurn()->RS_setSum(*RS_getTurn(), *RS_getWantedTurn());
    RS_updateAim(seconds, &look);
    if (!RS_isNear(*RS_getTurn(), zero_vector))
        RS_setRotationFromTransform(&transform);
    RS_updateLook(seconds);

    int is_on_stairs = 0;

    if (RS_canWalk()) {
        PLAYERcontrollerInfo *info = RS_getFirstController();

        transform.speed = RS_lerp(RS_getStepSpeed(RS_getFirstController()->steps[0]),
                                  RS_getStepSpeed(RS_getFirstController()->steps[0] + 1), info->step_parts[0]);
        if (type == PLAYER_TYPE_HAN_ENDOR && RS_footstepIsOnStairs(RS_getTransform()))
            is_on_stairs = 1;
    } else {
        transform.speed = 0.0f;
    }

    if (!is_on_stairs && RS_getGround()->is_found && RS_getGround()->distance < 0.1f
        && !(RS_getGround()->object_handle != NO_HANDLE && dynamic_cast<OBJcharacter *>(RS_handleResolve(RS_getGround()->object_handle)))) {
        Vec3 normal = RS_getGround()->normal;
        Vec3 way = *RS_getMoveDirection();

        if (!RS_isNear(way, zero_vector)) {
            RS_vec3Normalize(&way);

            float slope = normal.RS_dot(way);
            float limit = cosf(RS_toRadians(45.0f)) - 1.0f;

            if (slope >= limit) {
                slope = 1.0f;
            } else {
                float end = 1.0f - cosf(RS_toRadians(60.0f));

                if (slope > end) {
                    slope = 0.0f;
                } else {
                    slope = RS_abs(slope) - RS_abs(limit);
                    slope = RS_clamp(slope / end, 0.0f, 1.0f);
                    slope = 1.0f - slope;
                }
            }
            transform.speed *= slope;
        }
        if (transform.speed < 0.0f) {
            RS_getMoveDirection()->RS_setNegative(*RS_getMoveDirection());
            transform.speed = -transform.speed;
        }
    }

    RS_setWantedSpeed(transform.speed);
    transform.velocity.RS_setScaled(*RS_getMoveDirection(), transform.speed);
    if (!RS_isNear(*RS_getMoveDirection(), zero_vector)) {
        Matrix34 matrix;
        Vec3 result;

        Mtx43ToMtxScaled(&transform, matrix);

        float part = RS_getClsnHandler()->RS_moveInDirection(matrix, RS_getMoveDirection(), transform.speed * seconds, &result, 1);

        if (part == 0.0f) {
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
        } else {
            transform.velocity.RS_scale(part);
            transform.speed *= part;
        }
    }
    RS_updateActorState(&transform);

    Vec3 move = RS_playerGetAnimation()->RS_getAnimationVelocity();
    float speed = RS_abs(RS_vec3Length(&move));

    speed *= RS_getCharacter()->RS_getSpeedFactor();
    if (jump_time > 0.0f)
        speed = RS_lerp(speed, transform.speed, RS_clamp(jump_time, 0.0f, 1.0f));
    transform.velocity.RS_setScaled(RS_getFirstController()->stick_direction, speed);
    transform.speed = speed;
    *RS_getVelocity() = transform.velocity;
    RS_updateGravity(seconds);
    added_velocity.u.values[1] += RS_getFallSpeed();
}

// A player on foot jumps, for one frame: he can still turn and aim, and when he falls fast he can jump off again right before he lands.
void PLAYERactor::RS_updateJump(float seconds)
{
    Transform transform = *RS_getTransform();
    int was_in_air = RS_getCharacter()->RS_isInAir();

    RS_characterUpdateJump(*RS_getCharacter(), RS_actorGetJumpButton(RS_getInput()), &transform, RS_getMoveDirection(), RS_canJumpTwice());
    jump_time -= seconds;
    if (jump_time < 0.0f)
        jump_time = 0.0f;

    if (RS_getCharacter()->RS_isInAir() || was_in_air) {
        if (RS_getActorState() != ACTOR_JUMPS)
            RS_setActorState(ACTOR_JUMPS);

        Vec3 look;
        PLAYERcontrollerInfo *controls = 0;

        RS_getWantedDirection(RS_getMoveDirection());
        RS_getLookDirection(&look, &controls);
        RS_getBodyDirection(RS_getMoveDirection(), &look, RS_getWantedBodyDirection());
        RS_turnToWay(seconds, RS_getWantedBodyDirection(), RS_getConfig()->yaw_speed * 0.03f, &transform, controls);
        RS_getTurn()->RS_setSum(*RS_getTurn(), *RS_getWantedTurn());
        RS_setRotationFromTransform(&transform);
        if (!RS_isNearZero(seconds))
            added_velocity.u.values[1] = (transform.position.u.values[1] - RS_getTransform()->position.u.values[1]) / seconds;

        PLAYERcontrollerInfo *info = RS_getFirstController();
        float speed = RS_lerp(RS_getStepSpeed(RS_getFirstController()->steps[0]),
                              RS_getStepSpeed(RS_getFirstController()->steps[0] + 1), info->step_parts[0]);

        speed *= RS_clamp(RS_getMoveDirection()->RS_dot(RS_getTransform()->rotation[2]), 0.0f, 1.0f);
        RS_setWantedSpeed(speed);
        if (RS_getCharacter()->jump_state == 2) {
            transform.speed = speed;
            transform.velocity.RS_setScaled(RS_getTransform()->rotation[2], speed);
            RS_updateActorState(&transform);

            Vec3 move = RS_playerGetAnimation()->RS_getAnimationVelocity();

            speed = RS_abs(RS_vec3Length(&move));
            speed *= RS_getCharacter()->RS_getSpeedFactor();
            speed = RS_larger(speed, transform.speed * 0.5f);
        }
        RS_getVelocity()->RS_setScaled(RS_getTransform()->rotation[2], speed);
        RS_updateAim(seconds, &look);
        RS_updateLook(seconds);
        RS_statsSetWalking(&level_stats, player);
        jump_time = 0.0f;

        if (RS_getCharacter()->RS_isInAir() && RS_isAtMost(added_velocity.u.values[1], -10.0f)
            && RS_isNotBelowZero(RS_getTransform()->velocity.u.values[1]) && RS_getGround()->is_found && RS_getGround()->distance > 0.1f) {
            Vec3 result;
            GroundHit hit;
            Vec3 down = zero_vector;

            down.u.values[1] = -0.6f;
            if (RS_getClsnHandler()->RS_moveUntilHit(RS_getTransform(), &down, &result, &hit) < 1.0f) {
                const Vec3 &normal = hit.normal;

                // BUG: 10 degrees, but the function takes radians and gives -0.54: no ground that he can stand on is too steep
                if (normal.u.values[1] >= sinf(10.0f) && RS_actorGetJumpButton(RS_getInput()) != 0.0f)
                    RS_characterJump(*RS_getCharacter(), RS_actorGetJumpButton(RS_getInput()), 1, 1);
            }
        }
    } else if (RS_getActorState() == ACTOR_JUMPS) {
        jump_time = 1.0f;
        RS_setActorState(ACTOR_WALKS);
    }
}

// A player on foot takes a rope and hangs at a point of it. From now on he swings.
void PLAYERactor::RS_takeRope(const TAGpoint &point)
{
    if (RS_getActorState() != ACTOR_CLIMBS) {
        RS_getRopePoint() = point;
        rope_swing.RS_start(20.0f, 90.0f, 1.0f, 2.0f);
        RS_setActorState(ACTOR_CLIMBS);
        RS_setVelocity(zero_vector);
        RS_setAiming(0);
        climb_speed = 0.0f;
    }
}

// A player on foot climbs on a rope, for one frame: he swings, turns to it, looks around while he sits in the first person view, and moves up or down
// with the stick, but not over the end of the rope.
void PLAYERactor::RS_updateClimb(float seconds)
{
    if (RS_getActorState() != ACTOR_CLIMBS || RS_isNearZero(seconds))
        return;

    Vec3 turn; // in degrees per second
    float climb;
    float part;

    RS_tagPointUpdate(&RS_getRopePoint(), seconds, 0);
    turn.RS_clear();
    rope_swing.RS_update(seconds);
    turn.u.values[1] = rope_swing.RS_getAngle();

    // The nearer he is to the upper end, the more he is turned to one side of the rope.
    part = RS_getRopePoint().RS_getTransform().position.u.values[1] - RS_getObject()->RS_getSphere()->radius - RS_getTransform()->position.u.values[1];

    part = 1.0f - (part - 0.9f) * 0.5f;
    part = RS_clamp(part, 0.0f, 1.0f);

    if (part > 0.0f) {
        Vec3 direction;
        float angle;

        RS_rotateAroundAxisDeg(direction, RS_getRopePoint().RS_getTransform().rotation[0], RS_getTransform()->rotation[1], -35.0f);
        RS_vec3RemoveAxis(&direction, &direction, &RS_getTransform()->rotation[1]);
        angle = -RS_vec3Length(&direction);
        direction.RS_scale(angle); // BUG: multiplied by its length instead of divided by it

        angle = RS_acos(RS_getTransform()->rotation[2].RS_dot(direction));

        RS_vec3Cross(&direction, &RS_getTransform()->rotation[2], &direction);
        if (RS_getTransform()->rotation[1].RS_dot(direction) < 0.0f)
            angle = -angle;
        turn.u.values[1] = (1.0f - part) * turn.u.values[1] + part * angle * (57.29578f / 0.3f);
    }

    if (RS_getCameraManager()->RS_isInCockpitView()) {
        float x;
        float y;

        x = RS_readAxis(RS_getInput(), AXIS_STICK_X);
        y = RS_readAxis(RS_getInput(), AXIS_STICK_Y);

        RS_stickCorrectOctagon(&x, &y);

        float max_pitch = y > 0.0f ? 75.0f - RS_abs(look_pitch_offset) : 10.0f;
        float max_yaw = x > 0.0f ? RS_getConfig()->look_around_turn_max : RS_abs(RS_getConfig()->look_around_turn_min);

        turn.u.values[1] = turn.u.values[1] * 0.25f - x * 15.0f;

        float yaw = -x * max_yaw;
        float pitch = y * max_pitch;

        RS_getCameraManager()->RS_getLookAngles()->u.values[0] -= look_pitch_offset;

        float pitch_way = -pitch - RS_getCameraManager()->RS_getLookAngles()->u.values[0];
        float yaw_way = yaw - RS_getCameraManager()->RS_getLookAngles()->u.values[1];
        pitch_way = RS_sqrt(pitch_way * pitch_way + yaw_way * yaw_way);

        if (pitch_way >= 1.0f) {
            Matrix34 matrix;
            Vec3 direction;

            pitch_way *= 5.0f;
            if (pitch_way < 2.0f)
                pitch_way = 2.0f;
            RS_directionTurnerSetMinSpeed(&look_turner, pitch_way);
            RS_mtxFromRotX(matrix, pitch);
            RS_mtxRotY(matrix, yaw);
            fn_8003E8E0(&direction, matrix, &z_vector);
            RS_directionTurnerSetTarget(&look_turner, &direction);
            RS_directionTurnerUpdate(&look_turner, seconds);
        }
        RS_vec3GetPitchAndHeading(&look_turner.direction, &RS_getCameraManager()->RS_getLookAngles()->u.values[0],
                                  &RS_getCameraManager()->RS_getLookAngles()->u.values[1]);
        RS_getCameraManager()->RS_getLookAngles()->u.values[0] += look_pitch_offset;

        Transform view;

        RS_transformReset(&view);

        const Vec3 *angles = RS_getCameraManager()->RS_getLookAngles();

        RS_transformFromAngles(&view, angles->u.values[0], angles->u.values[1], angles->u.values[2], 0);
        RS_aimInLocalDirection(view.rotation[2]);
        *RS_getLocalAimDirection() = view.rotation[2];
        RS_setAimYaw(RS_toDegrees(RS_getCharacter()->gun_pitch));
        RS_setAimPitch(RS_toDegrees(RS_getCharacter()->gun_yaw));
        climb = 0.0f;
    } else {
        climb = -RS_getInput()->RS_getAxisValue(AXIS_STICK_Y) * CLIMB_SPEED - RS_getInput()->RS_getAxisValue(AXIS_LOOK_Y) * CLIMB_SPEED;
        climb = RS_clamp(climb, -CLIMB_SPEED, CLIMB_SPEED);
    }

    part = RS_getTransform()->velocity.RS_dot(y_vector);

    if (climb > part)
        climb = RS_min(part + 0.5f, climb);
    else if (climb < part)
        climb = RS_max(part - 0.5f, climb);
    RS_getVelocity()->RS_setScaled(y_vector, climb);

    Vec3 way;

    way.RS_setScaled(*RS_getVelocity(), seconds);
    if (RS_getTransform()->position.u.values[1] + way.u.values[1]
        > RS_getRopePoint().RS_getTransform().position.u.values[1] - RS_getObject()->RS_getSphere()->radius - 0.8f)
        RS_getVelocity()->u.values[1] = (RS_getRopePoint().RS_getTransform().position.u.values[1] - RS_getObject()->RS_getSphere()->radius - 0.8f
            - RS_getTransform()->position.u.values[1]) / seconds;

    Vec3 to_rope;

    to_rope.RS_setDifference(RS_getRopePoint().RS_getTransform().position, RS_getTransform()->position);
    to_rope.u.values[1] = 0.0f;
    RS_getVelocity()->RS_setAlong(*RS_getVelocity(), to_rope, 4.0f);

    Transform transform = *RS_getTransform();

    RS_getTurn()->RS_setSum(*RS_getTurn(), turn);
    RS_mtxRotateLocalAxisDeg(&transform, 1, turn.u.values[1] * seconds);
    RS_setRotationFromTransform(&transform);

    Vec3 ahead = RS_getTransform()->rotation[2];

    RS_updateAim(seconds, &ahead);
    RS_updateLook(seconds);
    RS_updateActorState(&transform);

    float speed = RS_getCharacter()->transform.velocity.u.values[1];

    if (speed == 0.0f) {
        if (climb_speed != 0.0f)
            RS_eventTurnOffAtObject(*RS_getCharacter(), "player_character_climbing_rope");
    } else if (climb_speed == 0.0f) {
        RS_eventTurnOnAtObject(*RS_getCharacter(), "player_character_climbing_rope");
    }
    climb_speed = speed;
}

// A player on foot falls, for one frame: he can still turn, aim and jump. If something is close below him he slides off it to the side, away from where it is, and can
// jump off it in any case. When he is not in the air any more he walks, or is destroyed if he has no health left.
void PLAYERactor::RS_updateFall(float seconds)
{
    Transform transform = *RS_getTransform();
    Vec3 look;
    PLAYERcontrollerInfo *controls;

    transform.velocity.u.values[0] = 0.0f;
    transform.velocity.u.values[2] = 0.0f;
    if (!RS_isNearZero(transform.velocity)) {
        transform.speed = RS_vec3Normalize(&transform.velocity);
    } else {
        transform.speed = 0.0f;
        transform.velocity.RS_clear();
    }
    RS_characterUpdateJump(*RS_getCharacter(), RS_actorGetJumpButton(RS_getInput()), &transform, RS_getMoveDirection(), RS_canJumpTwice());
    controls = 0;
    RS_getWantedDirection(RS_getMoveDirection());
    RS_getLookDirection(&look, &controls);
    RS_getBodyDirection(RS_getMoveDirection(), &look, RS_getWantedBodyDirection());
    RS_turnToWay(seconds, RS_getWantedBodyDirection(), RS_getConfig()->yaw_speed * 0.03f, &transform, controls);
    RS_getTurn()->RS_setSum(*RS_getTurn(), *RS_getWantedTurn());
    RS_setRotationFromTransform(&transform);
    if (!RS_isNearZero(seconds))
        added_velocity.u.values[1] = (transform.position.u.values[1] - RS_getTransform()->position.u.values[1]) / seconds;

    PLAYERcontrollerInfo *info = RS_getFirstController();
    float speed = RS_lerp(RS_getStepSpeed(RS_getFirstController()->steps[0]), RS_getStepSpeed(RS_getFirstController()->steps[0] + 1), info->step_parts[0]);

    speed *= RS_clamp(RS_getMoveDirection()->RS_dot(RS_getTransform()->rotation[2]), 0.0f, 1.0f);
    RS_setWantedSpeed(speed);
    if (RS_getCharacter()->jump_state == 2) {
        transform.speed = speed;
        transform.velocity.RS_setScaled(RS_getTransform()->rotation[2], speed);
        RS_updateActorState(&transform);

        Vec3 move = RS_playerGetAnimation()->RS_getAnimationVelocity();

        speed = RS_abs(RS_vec3Length(&move));
        speed *= RS_getCharacter()->RS_getSpeedFactor();
        speed = RS_larger(speed, transform.speed * 0.5f);
    }
    RS_getVelocity()->RS_setScaled(RS_getTransform()->rotation[2], speed);
    RS_updateAim(seconds, &look);
    RS_updateLook(seconds);

    if (RS_getGround()->is_found && RS_getGround()->distance > 0.1f) {
        Vec3 result;
        GroundHit hit;
        const Vec3 &place = hit.position;
        Vec3 down = zero_vector;

        down.u.values[1] = -0.6f;
        if (RS_getClsnHandler()->RS_moveUntilHit(RS_getTransform(), &down, &result, &hit) < 1.0f) {
            Vec3 away;

            away.RS_setDifference(RS_getTransform()->position, place);

            away.u.values[1] = 0.0f;
            if (!RS_isNearZero(away)) {
                RS_vec3Normalize(&away);
                RS_getVelocity()->RS_setScaled(away, 10.0f);
            } else {
                RS_getVelocity()->RS_setScaled(RS_getTransform()->rotation[2], 10.0f);
            }
            if (RS_actorGetJumpButton(RS_getInput()) > 0.0f) {
                RS_characterJump(*RS_getCharacter(), RS_actorGetJumpButton(RS_getInput()), 1, 1);
                return;
            }
        }
    }
    if (!RS_getCharacter()->RS_isInAir()) {
        if (RS_playerStateGet(&player_state) == PLAYER_FALLS)
            RS_destroy(0, 0);
        else
            RS_setActorState(ACTOR_WALKS);
    }
}

// A player on foot falls faster and faster, up to a limit, while he is above the ground.
void PLAYERactor::RS_updateGravity(float seconds)
{
    if (RS_getGround()->is_found && RS_getGround()->distance > 0.01f)
        RS_setFallSpeed(RS_getFallSpeed() - seconds * 39.2f);
    else
        RS_setFallSpeed(0.0f);
    if (RS_getFallSpeed() < -50.0f)
        RS_setFallSpeed(-50.0f);
}

// A player on foot crouches, for one frame: he does not move, but he can turn his aim and his head. The button for jumping makes him stand up. When his character does
// not crouch any more, he walks again.
void PLAYERactor::RS_updateCrouch(float seconds)
{
    bool was_crouching = RS_getCharacter()->RS_isCrouching();
    float button = RS_actorGetCrouchButton(RS_getInput());

    if (RS_actorGetJumpButton(RS_getInput()) > 0.1f)
        button = 0.0f;
    RS_characterUpdateCrouch(*RS_getCharacter(), button);
    *RS_getVelocity() = zero_vector;
    if (RS_getCharacter()->RS_isCrouching() || was_crouching) {
        if (RS_getActorState() != ACTOR_CROUCHES)
            RS_setActorState(ACTOR_CROUCHES);

        Vec3 look;
        PLAYERcontrollerInfo *controls = 0;

        RS_getLookDirection(&look, &controls);
        RS_getBodyDirection(RS_getMoveDirection(), &look, RS_getWantedBodyDirection());
        RS_updateAim(seconds, &look);
        RS_updateLook(seconds);

        float speed = RS_playerGetAnimation()->RS_getAnimationMotion().u.values[2];

        RS_getVelocity()->RS_setScaled(RS_getTransform()->rotation[2], speed);
        RS_statsSetCrouching(&level_stats, player);
    } else if (RS_getActorState() == ACTOR_CROUCHES) {
        RS_setActorState(ACTOR_WALKS);
    }
}

// A player on foot rolls over the ground: to the side that the stick points to, or forwards. He does nothing if the stick is not moved far enough or points
// back. is_forced: he rolls anyway, as if the button was down. Returns whether he rolls.
int PLAYERactor::RS_startRoll(int is_forced)
{
    int side = ROLL_FORWARD;

    if (is_forced || RS_getFirstController()->stick_length > 0.7f) {
        if (RS_abs(RS_toDegrees(RS_acos(RS_getTransform()->rotation[0].RS_dot(RS_getFirstController()->stick_direction)))) < 45.0f)
            side = ROLL_LEFT;
        else if (RS_abs(RS_toDegrees(RS_acos(RS_getTransform()->rotation[0].RS_dot(RS_getFirstController()->stick_direction)))) > 135.0f)
            side = ROLL_RIGHT;
        else if (RS_getFirstController()->stick_direction.RS_dot(RS_getTransform()->rotation[2]) < 0.0f)
            return 0;
    } else {
        return 0;
    }
    RS_characterRoll(*RS_getCharacter(), side, RS_getRollButton(is_forced));
    RS_setActorState(ACTOR_ROLLS);
    RS_setVelocity(zero_vector);
    return 1;
}

// A player on foot rolls over the ground, for one frame: his animation moves him, forwards and to the side. When his character does not roll any more, he walks again.
void PLAYERactor::RS_updateRoll(float seconds)
{
    bool was_rolling = RS_getCharacter()->RS_isRolling();

    RS_characterUpdateRoll(*RS_getCharacter(), RS_getInput()->RS_getButton(BUTTON_ROLL));
    *RS_getVelocity() = zero_vector;
    if (RS_getCharacter()->RS_isRolling() || was_rolling) {
        if (RS_getActorState() != ACTOR_ROLLS)
            RS_setActorState(ACTOR_ROLLS);

        Vec3 move = RS_playerGetAnimation()->RS_getAnimationVelocity();

        RS_getVelocity()->RS_setScaled(RS_getTransform()->rotation[2], move.u.values[2]);
        RS_getVelocity()->RS_setAlong(*RS_getVelocity(), RS_getTransform()->rotation[0], move.u.values[0]);
        RS_updateGravity(seconds);
        added_velocity.u.values[1] += RS_getFallSpeed();
        RS_statsSetRolling(&level_stats, player);
    } else if (RS_getActorState() == ACTOR_ROLLS) {
        RS_setActorState(ACTOR_WALKS);
    }
}

inline float RS_getStickX(Input *input) { return input->RS_getAxisValue(AXIS_STICK_X); }

inline float RS_getStickY(Input *input) { return input->RS_getAxisValue(AXIS_STICK_Y); }

// A player on foot looks around with his stick, while the camera sees through his eyes. For one frame.
void PLAYERactor::RS_updateLookAround(float seconds)
{
    if (!RS_getCameraManager()->RS_isInCockpitView()) {
        RS_turnerStart(look_turner, z_vector, 150.0f);
    } else if (!RS_isNearZero(seconds)) {
        RS_characterResetActions(*RS_getCharacter());
        RS_changeActorState(ACTOR_STANDS, 0, 16);
        RS_setVelocity(zero_vector);

        float x = RS_getStickX(RS_getInput());
        float y = RS_getStickY(RS_getInput());
        float most_y;
        float most_x;

        RS_stickCorrectOctagon(&x, &y);
        if (y < 0.0f)
            most_y = RS_getConfig()->look_around_pitch_max;
        else
            most_y = RS_abs(RS_getConfig()->look_around_pitch_min);
        if (x > 0.0f)
            most_x = RS_getConfig()->look_around_turn_max;
        else
            most_x = RS_abs(RS_getConfig()->look_around_turn_min);

        float yaw = -x * most_x;
        float pitch = y * most_y;
        float change = -pitch - RS_getCameraManager()->RS_getLookAngles()->u.values[0];
        float yaw_change = yaw - RS_getCameraManager()->RS_getLookAngles()->u.values[1];

        change = RS_sqrt(change * change + yaw_change * yaw_change); // both together, in degrees
        if (change >= 1.0f) {
            Matrix34 matrix;
            Vec3 direction;

            change *= 5.0f;
            if (change < 2.0f)
                change = 2.0f;
            RS_directionTurnerSetMinSpeed(&look_turner, change);
            RS_mtxFromRotX(matrix, pitch);
            RS_mtxRotY(matrix, yaw);
            fn_8003E8E0(&direction, matrix, &z_vector);
            RS_directionTurnerSetTarget(&look_turner, &direction);
            RS_directionTurnerUpdate(&look_turner, seconds);
        }
        RS_vec3GetPitchAndHeading(&look_turner.direction, &RS_getCameraManager()->RS_getLookAngles()->u.values[0],
                                  &RS_getCameraManager()->RS_getLookAngles()->u.values[1]);

        Transform view;

        RS_transformReset(&view);

        const Vec3 &angles = *RS_getCameraManager()->RS_getLookAngles();

        RS_transformFromAngles(&view, angles.u.values[0], angles.u.values[1], angles.u.values[2], 0);
        RS_aimInLocalDirection(view.rotation[2]);
        *RS_getLocalAimDirection() = view.rotation[2];
        RS_setAimYaw(RS_toDegrees(RS_getCharacter()->gun_pitch));
        RS_setAimPitch(RS_toDegrees(RS_getCharacter()->gun_yaw));
    }
}

// A player on foot strikes with his light saber, for one frame: he can walk meanwhile if the strike allows it. Otherwise he only turns to where he looks, and once half
// of the strike is over he ends it by moving the stick.
void PLAYERactor::RS_updateStrike(float seconds)
{
    if (RS_getCharacter()->strike_is_on_top) {
        RS_updateWalk(seconds);
    } else if (!RS_getCharacter()->strike_outlasts_animation && RS_getCharacter()->strike_state == 2 && RS_getFirstController()->stick_length > 0.2f
               && RS_astGetProgress(RS_playerGetAnimation()) > 0.5f) {
        RS_getCharacter()->RS_endStrike();
    } else {
        Transform transform = *RS_getTransform();
        Vec3 look;
        PLAYERcontrollerInfo *controls = 0;

        RS_getWantedDirection(RS_getMoveDirection());
        RS_getLookDirection(&look, &controls);
        RS_getBodyDirection(RS_getMoveDirection(), &look, RS_getWantedBodyDirection());
        RS_turnToWay(seconds, RS_getWantedBodyDirection(), RS_getConfig()->yaw_speed * 0.3f, &transform, controls);
        RS_getTurn()->RS_setSum(*RS_getTurn(), *RS_getWantedTurn());
        RS_setRotationFromTransform(&transform);
    }
}

// Moves a player on foot for one frame: by what he does now, and with the ground that he stands on.
void PLAYERactor::RS_move(float seconds, const Vec3 *way)
{
    Transform transform = *RS_getTransform();
    Vec3 old_velocity = transform.velocity;

    added_velocity.RS_clear();
    RS_getVelocity()->RS_clear();
    if (RS_getActorState() == ACTOR_FALLS)
        fall_time += seconds;
    else
        fall_time = 0.0f;
    if (RS_getCameraManager()->RS_isInCockpitView() && RS_getActorState() != ACTOR_CLIMBS)
        RS_setActorState(ACTOR_LOOKS_AROUND);
    else if (RS_getActorState() != ACTOR_CLIMBS && RS_getActorState() != ACTOR_JUMPS && RS_getGround()->is_found && RS_getGround()->distance > 1.0f)
        RS_startFall();
    RS_updateStanding(seconds);
    if (!RS_isSwitchingCraft()) {
        switch ((unsigned int)RS_getActorState()) {
        case ACTOR_LOOKS_AROUND:
            RS_updateLookAround(seconds);
            break;
        case ACTOR_CLIMBS:
            RS_updateClimb(seconds);
            break;
        case ACTOR_FALLS:
            RS_updateFall(seconds);
            break;
        case ACTOR_CROUCHES:
            RS_updateCrouch(seconds);
            if (RS_getActorState() != ACTOR_CROUCHES) {
                RS_setActorState(ACTOR_WALKS);
                RS_updateWalk(seconds);
            }
            break;
        case ACTOR_ROLLS:
            RS_updateRoll(seconds);
            break;
        case ACTOR_STRIKES:
            RS_updateStrike(seconds);
            break;
        case ACTOR_STATE_6:
        case ACTOR_IS_DESTROYED:
            break;
        case ACTOR_STANDS:
        case ACTOR_WALKS:
        case ACTOR_JUMPS:
        default:
            RS_updateJump(seconds);
            if (RS_getActorState() != ACTOR_JUMPS)
                RS_updateWalk(seconds);
            break;
        }
    }
    RS_getVelocity()->RS_setSum(*RS_getVelocity(), added_velocity);
    if (RS_getConfig()->walks) {
        if (!fn_8003E6EC(RS_getTransform()->rotation[1].RS_dot(RS_getUpTransform()->rotation[1]), 1.0f, 0.000001f)) {
            Transform upright = *RS_getTransform();

            upright.rotation[1] = RS_getUpTransform()->rotation[1];
            RS_transformStraightenAround(&upright, 1);
            RS_setRotationFromTransform(&upright);
        }
    }
    if (!(player_flags & PLAYER_FLAG_STAYS))
        RS_moveWithCollision(seconds);
    if (!RS_isNearZero(*RS_getVelocity())) {
        transform.velocity = *RS_getVelocity();
        transform.speed = RS_vec3Length(RS_getVelocity());
    } else {
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
    }
    if (RS_getGround()->is_found) {
        R3Object *object = RS_handleToObject(RS_getGround()->object_handle);

        if (object) {
            StandOnBase *base = dynamic_cast<StandOnBase *>(object);

            if (base)
                base->RS_addObject(RS_getObject()->handle, &RS_getTransform()->position);
        }
    }
    RS_setVelocityAndSpeed(transform.velocity, transform.speed);
}

// A player on foot moves, for one frame. Where he was is kept.
void PLAYERactor::RS_updateMovement(float seconds)
{
    *RS_getLastTransform() = *RS_getTransform();
    if (RS_getClsnHandler())
        RS_getClsnHandler()->RS_prepareSearch();

    Vec3 way;

    way.RS_clear();
    *RS_getNextRotation() = *RS_getRotation();
    RS_applyForces(seconds, &way, RS_getNextRotation());
    RS_move(seconds, &way);
    RS_moveByVelocity(0, seconds);
    RS_keepInBounds(seconds);
}

// Gives the swinging of a player on a rope another size, at random.
void RopeSwing::RS_changeSize()
{
    size = min_size == max_size ? min_size : RS_randRange(min_size, max_size);
}

// Gives the swinging of a player on a rope another speed, at random.
void RopeSwing::RS_changeSpeed()
{
    speed = min_speed == max_speed ? min_speed : RS_randRange(min_speed, max_speed);
}

extern "C" {

// Always false.
bool fn_7F49B318(PLAYERactor *player)
{
    if (player->RS_getCharacter()->RS_isInAir())
        return false;
    if (player->RS_getActorState() == ACTOR_CLIMBS)
        return false;
    return false;
}

}

void PLAYERactor::RS_updateRotation(float)
{
}

// A player on foot goes back to the usual view: the targeting computer goes off if it is on, or else he comes out of the first person view.
void PLAYERactor::RS_endSpecialView()
{
    if (is_view_on)
        RS_endTargetingComputer(1, 1);
    else if (RS_isInCockpitView())
        RS_getCameraManager()->RS_toggleCockpit(0);
}

// A player on foot lets go of the rope: he takes his weapon again and the sound of climbing stops.
void PLAYERactor::RS_letGoOfRope()
{
    if (RS_getActorState() == ACTOR_CLIMBS) {
        RS_selectWeapon(RS_getBestGun());
        RS_eventTurnOffAtObject(*RS_getCharacter(), "player_character_climbing_rope");
    }
}

// A player on foot throws a grenade.
void PLAYERactor::RS_throwGrenade()
{
    RS_characterThrowGrenade(*RS_getCharacter());
}

extern "C" {

void fn_7F49B528(PLAYERactor *)
{
}

}

void PLAYERactor::RS_updateGrenades(float)
{
}

// A player on foot starts to fall.
void PLAYERactor::RS_startFall()
{
    if (RS_getActorState() != ACTOR_FALLS) {
        RS_characterJumpWithSpeed(*RS_getCharacter(), 0, -5.0f);
        RS_setActorState(ACTOR_FALLS);
    }
}

// A player on foot crouches and stops moving.
void PLAYERactor::RS_startCrouch()
{
    RS_characterCrouch(*RS_getCharacter(), RS_actorGetCrouchButton(RS_getInput()));
    RS_setActorState(ACTOR_CROUCHES);
    RS_setVelocity(zero_vector);
}

// A player on foot stands up again after crouching.
void PLAYERactor::RS_endCrouch()
{
    RS_characterUpdateCrouch(*RS_getCharacter(), 0.0f);
    RS_setActorState(ACTOR_WALKS);
}

// A player on foot has rolled.
void PLAYERactor::RS_endRoll()
{
    RS_characterUpdateRoll(*RS_getCharacter(), 0.0f);
    RS_setActorState(ACTOR_WALKS);
}

// A player on foot who stands begins to stand anew, which can start another animation for that. If he does anything else, the next time starts with
// the usual one.
void PLAYERactor::RS_updateStanding(float seconds)
{
    if (RS_getActorState() != ACTOR_STANDS)
        RS_setIdleState(0);
    else
        RS_changeActorState(ACTOR_STANDS, RS_getTransform(), 0);
}

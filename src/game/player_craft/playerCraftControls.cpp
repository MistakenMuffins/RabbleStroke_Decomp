#include "animation/curve.h"
#include "math_asm.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player/stats.h"
#include "player_craft/player_gun.h"

// Whether the player presses the button that opens and closes wings or starts a speed-up, and it counts: not while the wings are open and he holds
// both triggers for tighter turns.
int PLAYERcraft::RS_isSpecialButtonPressed()
{
    if (RS_getInputConst()->RS_getButton(BUTTON_SPECIAL) == 0.0f)
        return 0;
    if (wings && (wings->RS_areWingsOpen() || wings->RS_areWingsOpening())) {
        float turns_tighter = RS_areWingsOpen() && tight_turn.is_on ? 1.0f : 0.0f;

        if (turns_tighter > 0.0f)
            return 0;
    }
    return 1;
}

// The speed that he wants, for one frame: the right trigger makes him faster, the left one slower, and as slow as he can be when it is pressed to its
// end. Without them the craft goes back to its usual speed. The statistics hear how fast he goes, too.
void PLAYERcraft::RS_updateWantedSpeed(float seconds)
{
    float speed = RS_getWantedSpeed();

    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) != 0.0f && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) == 0.0f) {
        float brake = RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER);
        float wanted = (1.0f - brake) * (RS_getIdleSpeed() - RS_getMinSpeed()) + RS_getMinSpeed();

        if (RS_abs(wanted - speed) > RS_abs(RS_getConfigBrakeRate() * seconds)) {
            if (wanted < speed)
                wanted = RS_getConfigBrakeRate() * seconds + speed;
            else
                wanted = speed - RS_getConfigBrakeRate() * seconds;
        }
        speed = wanted;
    }
    if (RS_getInput()->RS_getButton(BUTTON_L) != 0.0f && are_wings_open)
        speed = RS_getMinSpeed();
    if (speed < RS_getMinSpeed())
        speed = RS_getMinSpeed();

    float fast = RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) * (RS_getMaxSpeed() - RS_getIdleSpeed()) + RS_getIdleSpeed();

    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) != 0.0f && speed < fast && !(RS_getInput()->RS_getButton(BUTTON_L) != 0.0f && are_wings_open))
        speed = fast;
    if (speed > RS_getTransform()->speed + 0.000001f && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) != 0.0f) {
        if (!is_accelerating)
            is_accelerating = 1;
    } else if (speed < RS_getTransform()->speed - 0.000001f) {
        is_accelerating = 0;
        field_790 = 0;
    }

    float throttle;

    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) != 0.0f && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) == 0.0f) {
        throttle = RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER);
        throttle = RS_clamp(throttle, 0.0f, RS_getInput()->RS_getButton(BUTTON_L) != 0.0f ? 1.0f : 0.8f);
        RS_statsSetThrottle(&level_stats, player, -throttle);
    } else if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) == 0.0f && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) != 0.0f) {
        if (!RS_statsIsSpeedingUpFully(&level_stats, player)) {
            throttle = RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER);
            throttle = RS_clamp(throttle, 0.0f, 0.8f);
            RS_statsSetThrottle(&level_stats, player, throttle);
        }
    } else {
        RS_statsSetThrottle(&level_stats, player, 0.0f);
    }
    if (RS_getInput()->RS_getButtonAndAxis(BUTTON_SLOWER, AXIS_SLOWER) == 0.0f && RS_getInput()->RS_getButtonAndAxis(BUTTON_FASTER, AXIS_FASTER) == 0.0f) {
        if (RS_getTransform()->speed < RS_getIdleSpeed()) {
            speed += RS_getConfigIdleAccel() * seconds;
            if (speed > RS_getIdleSpeed())
                speed = RS_getIdleSpeed();
        } else if (RS_getConfig()->slows_to_idle && RS_getTransform()->speed > RS_getIdleSpeed()) {
            speed -= RS_getConfigIdleAccel() * seconds;
            if (speed < RS_getIdleSpeed())
                speed = RS_getIdleSpeed();
        }
    }
    if (speed > RS_getMaxSpeed())
        speed = RS_getMaxSpeed();
    RS_setWantedSpeed(speed);
}

// How much the stick counts, by how far it is moved: little at first, and more and more.
inline float RS_bendStick(const float amount)
{
    if (RS_abs(amount) <= 0.3f)
        return RS_responseCurve(0, amount, 0.0f, 0.3f, 0) * 0.15f;
    if (RS_abs(amount) <= 0.8f)
        return RS_responseCurve(0, amount, 0.3f, 0.8f, 0) * 0.25f + 0.15f;
    return RS_responseCurve(0, amount, 0.8f, 1.0f, 0) * 0.6f + 0.4f;
}

// The controls of a craft, for one frame: which speed he wants, and how fast the stick turns it. If he leans it to the side with the stick it turns
// that way too; with BUTTON_SPIN it only rolls.
void PLAYERcraft::RS_updateControls(float seconds)
{
    RS_getInput();
    RS_updateTightTurn();
    RS_updateTargetingComputer();
    RS_updateSpecialControls(seconds);
    RS_updateWantedSpeed(seconds);

    float stick_x = RS_getStickX();
    float stick_y = RS_getStickY();
    RS_stickCorrectOctagon(&stick_x, &stick_y);

    float turn = RS_abs(stick_x);

    turn = RS_bendStick(turn);
    if (stick_x < 0.0f)
        turn = -turn;
    turn *= RS_getAgility();
    turn *= RS_getYawScale();

    float pitch = RS_abs(stick_y);

    pitch = RS_bendStick(pitch);
    if (stick_y < 0.0f)
        pitch = -pitch;

    pitch *= RS_getAgility();
    pitch *= RS_getPitchScale();

    float roll = turn * RS_getConfigRollSpeed() * RS_getRollAgility();
    float edge = 0.0f; // how near the stick is to its end, while BUTTON_L is held
    float roll_share = 1.0f;
    float heading_share = 1.0f;
    float pitch_share = 1.0f;

    if (RS_getInput()->RS_getButton(BUTTON_L) != 0.0f) {
        float extra = RS_getTightTurn() == 0.0f ? 0.0f : 1.35f - 1.0f;

        if (are_wings_open && RS_abs(stick_x) >= 0.97f) {
            edge = RS_responseCurve(0, RS_abs(stick_x), 0.97f, 1.0f, 0);

            float part = edge * 0.85f;

            roll_share = RS_lerp(1.0f, RS_getTightTurnRollScale() + extra, part);
            heading_share = RS_lerp(1.0f, RS_getTightTurnYawScale() + extra, part);
        } else {
            roll_share = RS_responseCurve(0, RS_abs(stick_x), 0.0f, 0.97f, 0);
            heading_share = roll_share;
        }
        if (are_wings_open && RS_abs(stick_y) >= 0.97f) {
            float part = RS_responseCurve(0, RS_abs(stick_y), 0.97f, 1.0f, 0);

            pitch_share = RS_lerp(1.0f, RS_getTightTurnPitchScale() + extra, part);
        } else {
            pitch_share = RS_responseCurve(0, RS_abs(stick_y), 0.0f, 0.97f, 0);
        }
    }

    int is_upright = 0; // its nose points straight up or down, nearly

    if (RS_isInCockpitView() || RS_isInSpace() || player_manager->RS_hasFlag(PLAYERS_FLAT_BORDER))
        yaws_around_own_axis = 1;
    else
        yaws_around_own_axis = 0;
    if (!yaws_around_own_axis) {
        if (RS_isNoseDown()) {
            yaws_around_own_axis = 0;
            if (RS_abs(RS_getAngles()->u.values[0]) >= RS_getCraftConfig()->no_yaw_angle)
                is_upright = 1;
        } else {
            yaws_around_own_axis = 1;
        }
    }
    if (yaws_around_own_axis && RS_getSteepness() > 0.45f)
        turns_around_own_axes = 1;

    float heading;

    if (RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_playerStateGet(&player_state) != PLAYER_TURNS_BACK && RS_getPlayTime() > 2.0f) {
        heading = 0.0f;
        roll *= RS_lerp(1.0f, 3.0f, RS_clamp(RS_getInput()->RS_getButtonTime(BUTTON_SPIN) * 2.0f, 0.0f, 1.0f));
        if (y_vector.RS_dot(RS_getTransform()->rotation[1]) < 0.5f)
            RS_statsSetRolling(&level_stats, player);
    } else {
        heading = -turn * RS_getConfigYawSpeed() * RS_getAgility();
        RS_getAngles();
        RS_getConfig();
        if (RS_abs(RS_getAngles()->u.values[0]) < RS_getCraftConfig()->no_yaw_angle && RS_getTransform()->rotation[1].u.values[1] >= 0.0f
            && ((roll < 0.0f && field_6e0) || (roll > 0.0f && !field_6e0))
            && !RS_isNearZero(RS_getTransform()->rotation[0].u.values[1], 0.001f)) {
            float share = RS_abs(stick_x);
            float amount = share;

            share = RS_lerp(0.6f, 0.8f, amount);
            share = RS_lerp(share, 1.0f, RS_minPlain(edge, 1.0f));
            heading *= share;
            if (heading_share >= 1.0f) {
                share = RS_lerp(1.0f, 1.3f, amount);
                roll *= share;
            }
        }
    }
    if (is_upright) {
        roll *= 2.0f;
        heading = 0.0f;
    }
    is_nose_vertical = is_upright;
    if (yaws_around_own_axis && !(RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f))
        roll *= 1.0f - RS_getSteepness();
    heading *= heading_share;
    roll *= roll_share;

    float nose = pitch * RS_getConfigPitchSpeed() * RS_getAgility() * pitch_share;

    if (RS_getObject()->object_flags & OBJECT_ION_DISABLED) {
        nose *= 0.5f;
        heading *= 0.5f;
        roll *= 0.5f;
    }

    float lean = RS_responseCurve(0, stick_x, 0.0f, 0.95f, 0);

    // It leans as far as the stick says, and not further.
    if (!(RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f) && RS_abs(RS_getRelativeTransform()->rotation[2].u.values[1]) < 0.4f
        && RS_getRelativeTransform()->rotation[1].u.values[1] >= 0.0f && RS_abs(stick_y) < 0.5f && lean != 0.0f) {
        float angle = lean * RS_getMaxRoll();

        float difference = RS_abs(angle - RS_getAngles()->u.values[2]);

        if (RS_abs(roll) > difference)
            roll = difference;
        roll = RS_abs(roll);
        if (RS_getAngles()->u.values[2] > angle)
            roll = -roll;
    }
    if (turns_around_own_axes && !(RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && RS_getPlayTime() > 2.0f))
        roll = 0.0f;

    Vec3 turns;

    turns.RS_set(nose, heading, roll);
    RS_getWantedTurn()->RS_setSum(*RS_getWantedTurn(), turns);
}

// The axis that the craft turns around when its nose goes up or down: its own one if it points nearly straight up or down, else one that is level,
// and something between the two for a while. Upside down it is the other way round.
void PLAYERcraft::RS_getPitchAxis(Vec3 *result)
{
    Vec3 axis;

    axis.u.values[0] = RS_getTransform()->rotation[2].u.values[2];
    axis.u.values[1] = 0.0f;
    axis.u.values[2] = -RS_getTransform()->rotation[2].u.values[0];

    Vec3 own_axis = RS_getTransform()->rotation[0];
    float length = axis.u.values[0] * axis.u.values[0] + axis.u.values[2] * axis.u.values[2];

    RS_vec3Normalize(&axis);
    if (length < 0.25f) {
        if (length > 0.15f) {
            float part = (length - 0.15f) / (0.25f - 0.15f);

            if (RS_getTransform()->rotation[1].u.values[1] < 0.0f) {
                axis.u.values[0] = -axis.u.values[0];
                axis.u.values[1] = -axis.u.values[1];
                axis.u.values[2] = -axis.u.values[2];
            }
            axis.u.values[0] = part * axis.u.values[0] + (1.0f - part) * own_axis.u.values[0];
            axis.u.values[1] = part * axis.u.values[1] + (1.0f - part) * own_axis.u.values[1];
            axis.u.values[2] = part * axis.u.values[2] + (1.0f - part) * own_axis.u.values[2];
        } else {
            axis = own_axis;
        }
    } else if (RS_getTransform()->rotation[1].u.values[1] < 0.0f) {
        axis.u.values[0] = -axis.u.values[0];
        axis.u.values[1] = -axis.u.values[1];
        axis.u.values[2] = -axis.u.values[2];
    }
    RS_vec3Normalize(&axis);
    *result = axis;
}

// The axis that the craft turns around when it turns to the side: up in the world while RS_getSteepness is low, its own one while that is high, and
// something between the two else. The limits are higher while the player steers to the side.
void PLAYERcraft::RS_getYawAxis(Vec3 *result)
{
    float way = RS_getSteepness();
    Vec3 own_up = RS_getTransform()->rotation[1];
    Vec3 up = y_vector;
    float low = 0.15f;
    float high = 0.25f;

    if (way < 0.8f && RS_abs(RS_getInput()->RS_getAxisValue(AXIS_STICK_Y)) >= 0.5f) {
        low = 0.6f;
        high = 0.8f;
    }
    if (way < high) {
        if (way > low) {
            float part = (way - low) / (high - low);

            if (RS_getTransform()->rotation[1].u.values[1] < 0.0f)
                up.RS_scale(-1.0f);
            result->u.values[0] = RS_lerp(up.u.values[0], own_up.u.values[0], part);
            result->u.values[1] = RS_lerp(up.u.values[1], own_up.u.values[1], part);
            result->u.values[2] = RS_lerp(up.u.values[2], own_up.u.values[2], part);
            RS_vec3Normalize(result);
        } else {
            if (RS_getTransform()->rotation[1].u.values[1] < 0.0f)
                up.RS_scale(-1.0f);
            *result = up;
        }
    } else {
        *result = own_up;
    }
    if (result->RS_dot(own_up) < 0.0f)
        result->RS_scale(-1.0f);
    RS_vec3Normalize(result);
}

// Watches both triggers for one frame: while the wings are open and the player holds both down to their ends, tight turns are even tighter (see
// CraftTightTurn). Returns whether it is so. It does not begin when the right one was down first: then he has to press that one again.
int PLAYERcraft::RS_updateTightTurn()
{
    int is_16_down = RS_getInput()->RS_getButton(BUTTON_L) > 0.0f;
    int is_24_down = RS_getInput()->RS_getButton(BUTTON_R) > 0.0f;

    if (!are_wings_open) {
        tight_turn.is_on = 0;
        tight_turn.was_24_down = is_24_down;
        tight_turn.was_16_down = is_16_down;
        return 0;
    }
    if (!is_16_down || !is_24_down) {
        tight_turn.is_on = 0;
        tight_turn.was_24_down = is_24_down;
        tight_turn.was_16_down = is_16_down;
        return 0;
    }
    if (tight_turn.is_on) {
        tight_turn.was_24_down = is_24_down;
        tight_turn.was_16_down = is_16_down;
        return 1;
    }
    if (tight_turn.was_24_down)
        return 0;
    tight_turn.is_on = 1;
    tight_turn.was_16_down = is_16_down;
    tight_turn.was_24_down = is_24_down;
    return 1;
}

// Sets up which buttons the player uses. In a craft that does not walk, the main stick is smoothed (Input::is_axis_smooth).
void PLAYERcraft::RS_initControls()
{
    PLAYER::RS_initControls();
    if (RS_doesNotWalk()) {
        RS_getInput()->is_axis_smooth[AXIS_STICK_X] = 1;
        RS_getInput()->is_axis_smooth[AXIS_STICK_Y] = 1;
    }
}

// How fast the stick turns the craft to the side: with another scale when he sees it from the cockpit.
float PLAYERcraft::RS_getYawScale()
{
    float scale = 1.0f;

    if (RS_isInCockpitView())
        scale = RS_getCraftConfigConst()->cockpit_turn_scale;
    scale *= unk_930() ? RS_getCraftConfigConst()->yaw_scale_special : RS_getCraftConfigConst()->yaw_scale;
    return scale;
}

// How fast the stick turns the nose of the craft up or down: with another scale when he sees it from the cockpit.
float PLAYERcraft::RS_getPitchScale()
{
    float scale = 1.0f;

    if (RS_isInCockpitView())
        scale = RS_getCraftConfigConst()->cockpit_pitch_scale;
    scale *= unk_930() ? RS_getCraftConfigConst()->pitch_scale_special : RS_getCraftConfigConst()->pitch_scale;
    return scale;
}

// How far the craft is from level: the up part of its forward direction (0 to 1), squared.
float PLAYERcraft::RS_getSteepness()
{
    float slope = RS_clamp(RS_abs(RS_getTransform()->rotation[2].RS_dot(y_vector)), 0.0f, 1.0f);
    return slope * slope;
}

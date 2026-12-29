// The class PLAYERcontrollerInfo.

class type_info;
#pragma implementation "PLAYERcontrollerInfo"

#include "camera/camera.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "models/model.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"

// Gives everything about a stick its first values.
void PLAYERcontrollerInfo::RS_reset()
{
    stick.RS_clear();
    stick_sector = -1;
    stick_length = 0.0f;
    stick_angle = 0.0f;
    stick_full_angle = 0.0f;
    old_step_kind = step_kind = 0;
    stick_direction.RS_clear();
    for (unsigned int i = 0; i < STICK_TABLE_COUNT; i++) {
        steps[i] = 0;
        old_steps[i] = 0;
        step_values[i] = 0.0f;
        step_parts[i] = 0.0f;
        step_lengths[i] = 0.0f;
    }
    unk_60 = 0.0f;
    unk_64 = 0.0f;
    is_second_trigger_used = 0;
    is_fire_down = 0;
    RS_transformReset(&stick_view);
    RS_transformReset(&camera_view);
    RS_transformReset(&old_view);
    is_blending = 0;
    blend_time = 0.0f;
    view_blend.RS_reset();
    blend_stick.RS_clear();
    filter.RS_reset();
    filter.times[0] = 0.01f;
    filter.times[1] = 0.1f;
    filter.times[2] = 0.3f;
    filter.times[3] = 1.5f;
    filter.times[4] = 2.0f;
    filter.times[5] = 5.0f;
    raw_stick.RS_clear();
    unk_204 = 0;
    smoothing_time = -1.0f;
    has_length_smoothing = 0;
    length_smoothing_time = -1.0f;
    smoothing_scale = 1.0f;
}

// Gives where the camera is that a player looks through: the one of the zone or view that he is in, or else what his picture shows.
void PLAYERcontrollerInfo::RS_getCameraTransform(Transform *result)
{
    int id = owner->RS_getCameraManager()->active_camera;
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraManagerFindCamera(current_camera_manager, id));
    int uses_picture = !camera || owner->RS_getCameraManager()->RS_isBlending();

    if (uses_picture) {
        View *shown = RS_viewGet(view);

        RS_transformReset(result);
        result->position = shown->camera->draw_position;
        result->rotation[2] = shown->camera->forward[0];
        result->rotation[1] = shown->camera->up[0];
        result->rotation[0] = shown->camera->side[0];
    } else {
        *result = camera->CAMERAtrack::unfixed_transform;
    }
}

// Reads the stick, smooths it, and works out how far and where it is moved.
void PLAYERcontrollerInfo::RS_updateStick(float seconds)
{
    Input *controls = input;
    float x = stick_index == 0 ? controls->axes[0] : controls->axes[2];
    float sign = 1.0f;

    if (is_inverted)
        sign = -1.0f;

    float y = sign * (stick_index == 0 ? input->axes[1] : input->axes[3]);

    RS_stickCorrectOctagon(&x, &y);

    float side = RS_abs(x);
    float ahead = RS_abs(y);

    if (side > 0.01f && ahead > 0.01f) {
        float length = RS_sqrt(side * side + ahead * ahead);

        if (side >= ahead) {
            ahead = length * ahead / side;
            side = length;
        } else {
            side = length * side / ahead;
            ahead = length;
        }
    }
    if (x < 0.0f)
        side = -side;
    if (y < 0.0f)
        ahead = -ahead;
    stick.u.values[0] = side;
    stick.u.values[1] = 0.0f;
    stick.u.values[2] = -ahead;
    raw_stick = stick;

    float time = smoothing_time * smoothing_scale;
    float length_time = length_smoothing_time * smoothing_scale;

    if (is_stick_slow || time > 0.0f) {
        stick.u.values[1] = RS_clamp(RS_vec3Length(&stick), 0.0f, 1.0f);
        filter.RS_addInput(seconds, stick);
        if (!is_stick_slow && time > 0.0f) {
            if (RS_isNear(stick, zero_vector, 0.05f) && RS_isNear(filter.averages[3], zero_vector, 0.3f)) {
                stick = filter.averages[0];
            } else {
                Vec3 average = stick;

                filter.RS_getAverage(time, stick);
                if (has_length_smoothing && length_time > 0.0f) {
                    filter.RS_getAverage(length_time, average);
                    stick.u.values[1] = average.u.values[1];
                }
            }
        } else if (unk_204 || (RS_isNear(stick, zero_vector, 0.05f) && RS_isNear(filter.averages[3], zero_vector, 0.3f))) {
            stick = filter.averages[0];
        } else {
            filter.RS_getAverage(smoothing_scale * 1.5f, stick);
        }
        if (!is_stick_slow && has_length_smoothing && length_time < 0.0f) {
            stick.u.values[0] = side;
            stick.u.values[2] = -ahead;
        }
        stick.u.values[0] = RS_clamp(stick.u.values[0], -1.0f, 1.0f);
        stick.u.values[2] = RS_clamp(stick.u.values[2], -1.0f, 1.0f);
        stick.u.values[1] = RS_clamp(stick.u.values[1], 0.0f, 1.0f);
        if (RS_isNearZero(stick.u.values[0], 0.05f))
            stick.u.values[0] = 0.0f;
        if (RS_isNearZero(stick.u.values[2], 0.05f))
            stick.u.values[2] = 0.0f;
        if (RS_isNearZero(stick.u.values[1], 0.05f))
            stick.u.values[1] = 0.0f;
    }

    float smooth_length = stick.u.values[1];

    stick.u.values[1] = 0.0f;

    float length = RS_vec3Length(&stick);
    float amount = length;

    if (!is_stick_slow && has_length_smoothing)
        amount = smooth_length;

    float angle;
    float full_angle;

    if (length <= 0.01f) {
        stick.u.values[2] = 0.0f;
        stick.u.values[0] = 0.0f;
        stick_length = 0.0f;
        angle = 0.0f;
        stick_full_angle = angle;
        stick_angle = angle;
        stick_sector = -1;
    } else {
        stick.u.values[0] /= length;
        stick.u.values[2] /= length;
        amount *= 1.0f / 0.9f;
        if (amount > 1.0f)
            amount = 1.0f;
        stick_length = amount;
        stick.u.values[0] *= amount;
        stick.u.values[2] *= amount;
        angle = RS_toDegrees((float)atan2(stick.u.values[0], stick.u.values[2]));
        stick_angle = angle;
        full_angle = angle;
        if (full_angle < 0.0f)
            full_angle += 360.0f;
        stick_full_angle = full_angle;
        stick_sector = (signed char)(full_angle * (1.0f / 45.0f));
    }
}

inline void RS_lerpEach(Vec3 &result, const Vec3 &a, const Vec3 &b, float t)
{
    result.u.values[0] = RS_lerp(a.u.values[0], b.u.values[0], t);
    result.u.values[1] = RS_lerp(a.u.values[1], b.u.values[1], t);
    result.u.values[2] = RS_lerp(a.u.values[2], b.u.values[2], t);
}

// Works out what the directions of the stick are seen from. When the camera changes suddenly, they stay as they were at first and then go over to the new
// camera, sooner if the player moves the stick.
void PLAYERcontrollerInfo::RS_updateView(float seconds)
{
    if (is_blending) {
        float angle = RS_abs(RS_toDegrees(RS_acos(stick.RS_dot(blend_stick))));

        if (angle > stick_blend_free_angle || RS_isNear(blend_stick, zero_vector)) {
            blend_time += seconds * RS_lerp(1.0f, stick_blend_max_haste, RS_clamp((angle - stick_blend_free_angle) / stick_blend_haste_angle, 0.0f, 1.0f));
            blend_stick.RS_clear();
        }
    }
    if (owner->RS_getCameraManager()->is_about_to_cut) {
        if (!is_blending) {
            view_blend.RS_reset();
            blend_time = 0.0f;
            blend_stick = stick;

            PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(owner->RS_getCameraManager()->RS_getActiveCamera());

            if (camera && camera->RS_getDirection()) {
                Vec3 direction = *camera->RS_getDirection();

                if (!RS_isNear(direction, zero_vector)) {
                    Transform turned = old_view;

                    RS_transformAimAxis(&turned, &direction, 2);

                    float angle = RS_toDegrees(RS_acos(z_vector.RS_dot(blend_stick)));

                    if (blend_stick.u.values[0] < 0.0f)
                        angle = -angle;
                    RS_mtxRotateLocalAxisDeg(&turned, 1, angle);
                    old_view = turned;
                }
            }
        } else {
            view_blend.RS_reset();
            blend_time = 0.0f;
            old_view = stick_view;
        }
        is_blending = 1;
    }
    if (is_blending) {
        float angle = RS_abs(RS_toDegrees(RS_acos(stick.RS_dot(blend_stick))));

        if (RS_isNearZero(stick_length) || angle > stick_blend_end_angle) {
            is_blending = 0;
            blend_time = 0.0f;
            view_blend.RS_reset();
            blend_stick.RS_clear();
        }
    }
    RS_getCameraTransform(&camera_view);
    if (is_blending) {
        stick_view = old_view;
        if (!RS_isNearZero(stick_blend_duration)) {
            float part = RS_clamp(blend_time / stick_blend_duration, 0.0f, 1.0f);

            if (part == 1.0f) {
                is_blending = 0;
                stick_view = camera_view;
                old_view = camera_view;
            } else {
                view_blend.RS_reset();
                RS_rotationBlendTurnPart(&view_blend, &old_view, &camera_view, &stick_view, part);
                RS_lerpEach(stick_view.position, old_view.position, camera_view.position, part);
            }
        }
    } else {
        stick_view = camera_view;
        old_view = camera_view;
    }
}

// Works out where the stick points in the world, along a surface that faces up. Always returns 0.
int PLAYERcontrollerInfo::RS_updateStickDirection(const Vec3 *place, const Vec3 *up)
{
    if (stick_length == 0.0f) {
        stick_direction.RS_set(0.0f, 0.0f, 0.0f);
        return 0;
    }

    Vec3 direction;
    Matrix34 matrix;
    Transform seen_from;
    Vec3 surface = *up;

    seen_from = stick_view;
    Mtx43ToMtxScaled(&seen_from, matrix);
    if (RS_abs(surface.RS_dot(seen_from.rotation[2])) >= 0.70710677f)
        direction.RS_set(-stick.u.values[0], stick.u.values[2], 0.0f);
    else
        direction.RS_set(-stick.u.values[0], 0.0f, stick.u.values[2]);
    fn_8003E8E0(&direction, matrix, &direction);
    RS_vec3RemoveAxis(&direction, &direction, &surface);
    RS_vec3Normalize(&direction);
    stick_direction = direction;
    return 0;
}

// Works out which step the stick is in, and where in it: from tables, of which there are two kinds. When the stick has just slipped back a little into the
// step below, it counts as still in the one above.
void PLAYERcontrollerInfo::RS_updateSteps(const Transform *, int)
{
    const StickStep *tables[STICK_TABLE_COUNT];
    float lengths[STICK_TABLE_COUNT];

    tables[1] = 0;
    lengths[0] = 0.0f; // UNUSED: every case sets it again
    switch (step_kind) {
    case 0:
    default:
        lengths[0] = stick_length;
        tables[0] = stick_steps;
        break;
    case 1:
        lengths[0] = stick_length;
        tables[0] = other_stick_steps;
        break;
    }
    for (int i = 0; tables[i] && i < STICK_TABLE_COUNT; i++) {
        const StickStep *table = tables[i];

        if (lengths[i] > 1.0f)
            lengths[i] = 1.0f;

        for (int entry = 0;; entry++) {
            if (lengths[i] <= table[entry].limit) {
                old_steps[i] = steps[i];
                steps[i] = table[entry].step;
                if (step_kind == old_step_kind && old_steps[i] - steps[i] == 1 && lengths[i] > 0.0f && step_lengths[i] - lengths[i] < 0.05f) {
                    entry++;
                    steps[i] = table[entry].step;
                    lengths[i] = step_lengths[i];
                }

                float start = entry > 0 ? table[entry - 1].limit : 0.0f;

                step_parts[i] = (start - lengths[i]) / (start - table[entry].limit);
                step_values[i] = step_parts[i] * (table[entry].high - table[entry].low) + table[entry].low;
                break;
            }
        }
        step_lengths[i] = lengths[i];
    }
    old_step_kind = step_kind;
}

PLAYERcontrollerInfo::PLAYERcontrollerInfo(PLAYER *owner)
{
    this->owner = owner;
}

PLAYERcontrollerInfo::~PLAYERcontrollerInfo()
{
}

// Empties the filter of the stick.
void PLAYERcontrollerInfo::RS_resetFilter()
{
    for (int i = 0; i < FILTER_AVERAGE_COUNT; i++)
        filter.averages[i] = zero_vector;
    smoothing_scale = 1.0f;
}

// Gets ready for one of the two sticks of a player.
void PLAYERcontrollerInfo::RS_init(int new_stick_index)
{
    RS_reset();
    input = owner->RS_getInput();
    view = owner->player;
    stick_index = new_stick_index;
    is_inverted = 0;
    is_stick_slow = 0;
    stick_blend_duration = 1.0f;
    stick_blend_free_angle = 15.0f;
    stick_blend_end_angle = 360.0f;
    stick_blend_max_haste = 3.0f;
    stick_blend_haste_angle = 90.0f;
}

// 1 while the button was down in held_buttons, else 0.
inline float Input::RS_getHeldButtons(int button)
{
    return (held_buttons & RS_getMask(button)) ? 1.0f : 0.0f;
}

// Looks which of two buttons a player uses.
void PLAYERcontrollerInfo::RS_updateButtons(float seconds)
{
    is_second_trigger_used = input->RS_getSecondTrigger() != 0.0f;
    is_fire_down = input->RS_getHeldButtons(BUTTON_FIRE) != 0.0f;
}

// Works out everything about a stick for one frame.
void PLAYERcontrollerInfo::RS_update(float seconds)
{
    RS_updateView(seconds);
    RS_updateStick(seconds);
    RS_updateButtons(seconds);
}

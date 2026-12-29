#include "animation/animation.h"
#include "characters/character.h"
#include "characters/leg_ik.h"

#define RS_TOGGLE(flag) \
    do { \
        (flag) ^= 1; \
    } while (0)

// Places both feet on the ground while the object stands. The object goes down to the lower foot, and the other leg is bent.
void LegIK::RS_updateStanding(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times)
{
    Vec3 place;
    GroundHit hits[2];
    float heights[2];
    int i;

    *result = 1.0f;
    height_offset += last_height - transform->position.u.values[1];
    last_height = transform->position.u.values[1];

    for (i = 0; i <= 1; i++) {
        Vec3 along;
        Vec3 front_side;
        Vec3 side;

        if (leg_model != 1) {
            RS_modelGetNodePosition(&place, model, transform, leg_parts[leg_model][LEG_NODE_FOOT + i]);
            place.u.values[1] += 0.5f;
            if (!RS_playerFindGroundHeight(&place, &heights[i], &hits[i], 1)) {
                heights[i] = transform->position.u.values[1];
                hits[i].RS_setNormal(y_vector);
            }

            // The front of the foot, if the ground is higher there.
            float front_height;

            place.RS_addScaled(transform->rotation[2], foot_lengths[leg_model]);
            if (RS_playerFindGroundHeight(&place, &front_height, &hits[i], 1) && front_height > heights[i]) {
                RS_vec3Cross(&front_side, &hits[i].RS_getNormal(), &transform->rotation[2]);
                RS_vec3Cross(&along, &front_side, &hits[i].RS_getNormal());
                front_height -= RS_getSlope(along.u.values[1]) * foot_lengths[leg_model];
                if (front_height > heights[i])
                    heights[i] = front_height;
            }
        } else {
            RS_modelGetNodePosition(&place, model, transform, leg_parts[leg_model][LEG_NODE_STEP + i]);
            place.u.values[1] += 1.0f;
            if (RS_playerFindGroundHeight(&place, &heights[i], &hits[i], 1)) {
                RS_vec3Cross(&side, &hits[i].RS_getNormal(), &transform->rotation[2]);
                RS_vec3Cross(&along, &side, &hits[i].RS_getNormal());
                heights[i] -= RS_getSlope(along.u.values[1]) * -0.55f;

                float level_height = RS_getNodeHeight(0.0f);

                heights[i] += RS_getNodeHeight(angles[i].pitch) - level_height;
            } else {
                heights[i] = transform->position.u.values[1];
                hits[i].RS_setNormal(y_vector);
            }
        }
    }

    int lowest;
    int highest;

    if (heights[0] < heights[1]) {
        lowest = 0;
        highest = 1;
    } else {
        lowest = 1;
        highest = 0;
    }

    float offset = heights[lowest] - transform->position.u.values[1];
    float step;

    if (leg_model == 1)
        step = frame_seconds * 5.0f;
    else
        step = frame_seconds;

    RS_STEP_TO(height_offset, offset, step);

    float highest_target = leg_model == 1 ? 1.5f : 0.4f;
    Vec3 targets[2];

    for (i = 0; i <= 1; i++) {
        targets[i].u.values[1] = heights[i] - height_offset - transform->position.u.values[1];
        if (targets[i].u.values[1] < 0.0f)
            targets[i].u.values[1] = 0.0f;
        else if (targets[i].u.values[1] > highest_target)
            targets[i].u.values[1] = highest_target;

        step = frame_seconds;
        RS_STEP_UP_TO(angles[i].height, targets[i].u.values[1], step);
        RS_STEP_DOWN_TO(angles[i].side, 0.0f, step);
        RS_STEP_DOWN_TO(angles[i].forward, 0.0f, step);
        RS_STEP_DOWN_TO(angles[i].slip, 0.0f, step);
        RS_alignFoot(i, transform, &hits[i].RS_getNormal());
        RS_applyLeg(i, animation);
    }
    transform->position.u.values[1] += height_offset;
}

// Bends the legs of a walking object for the ground. The feet are lifted to where they will step, in the time that is left until then.
void LegIK::RS_updateWalking(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times, int shortens,
                             int is_forward)
{
    Vec3 targets[2];
    GroundHit hits[2];
    float unk_a[2]; // these two are only cleared, nothing reads them
    float unk_b[2];
    float heights[2];
    float next_heights[2];
    float height_ahead;
    int i;

    height_offset += last_height - transform->position.u.values[1];
    last_height = transform->position.u.values[1];

    float length = RS_astGetLastFrame(animation);
    float time = RS_astGetFrame(animation);
    float rate = RS_astGetSpeed(*animation);
    Vec3 movement;

    movement = animation->RS_getFirstAnimationVelocity();

    float speed = RS_vec3Length(&movement);

    for (i = 0; i <= 1; i++) {
        targets[i].u.values[0] = 0.0f;
        targets[i].u.values[1] = 0.0f;
        targets[i].u.values[2] = 0.0f;
        unk_a[i] = 0.0f;
        unk_b[i] = 0.0f;
    }

    if (shortens)
        RS_changeStepSize(animation, result, transform, times, 1, step_size);
    else
        *result = 1.0f;
    RS_findGround(transform, model, result, heights, next_heights, hits, &height_ahead, &movement, 1, is_forward);

    int lowest;
    int highest;

    if (next_heights[0] < next_heights[1]) {
        lowest = 0;
        highest = 1;
    } else {
        lowest = 1;
        highest = 0;
    }

    float offset = next_heights[lowest] - transform->position.u.values[1];
    float difference = offset - height_offset;
    float time_left = times[highest].RS_getTimeToTouch(time, length) * 0.5f;

    if (rate != 0.0f)
        time_left /= rate * FRAMES_PER_SECOND;
    else
        time_left = 10000.0f;

    float step;

    if (time_left != 0.0f)
        step = RS_abs(difference * frame_seconds) / time_left;
    else
        step = frame_seconds;
    RS_STEP_TO(height_offset, offset, step);

    float highest_target = 0.4f;

    for (i = 0; i <= 1; i++) {
        targets[i].u.values[1] = next_heights[i] - height_offset - transform->position.u.values[1];
        if (targets[i].u.values[1] < 0.0f)
            targets[i].u.values[1] = 0.0f;
        else if (targets[i].u.values[1] > highest_target)
            targets[i].u.values[1] = highest_target;

        difference = targets[i].u.values[1] - angles[i].height;
        time_left = times[i].RS_getTimeToTouch(time, length);
        if (rate != 0.0f)
            time_left /= rate * FRAMES_PER_SECOND;
        else
            time_left = 10000.0f;
        if (time_left != 0.0f)
            step = RS_abs(difference * frame_seconds / time_left);
        else
            step = rate * frame_seconds;
        RS_STEP_UP_TO(angles[i].height, targets[i].u.values[1], step);
        angles[i].side = 0.0f;
        RS_alignFoot(i, transform, &hits[i].RS_getNormal());
        RS_applyLeg(i, animation);
    }
    transform->position.u.values[1] += height_offset;

    if (shortens) {
        // Shorter steps where the ground ahead goes up or down.
        step_size = 0.2f / (RS_abs(height_ahead - transform->position.u.values[1]) + 0.2f);
        if (step_size > 1.0f)
            step_size = 1.0f;
        else if (step_size < 0.3f)
            step_size = 0.3f;

        float half_step = speed * length * (0.5f / FRAMES_PER_SECOND);
        float new_half_step = half_step * step_size;

        for (i = 0; i <= 1; i++) {
            if (times[i].RS_isDown(time)) {
                float since_touch = times[i].RS_getTimeSinceTouch(time, length);
                float start = (new_half_step - half_step) * 0.5f;
                float pace = 1.0f / length * speed * length;
                float loss = (1.0f - step_size) / FRAMES_PER_SECOND;
                float end = pace * loss + start;
                float place = (end - start) * since_touch + start;

                angles[i].slip = angles[i].forward - place;
            }
        }
    } else {
        for (i = 0; i <= 1; i++) {
            step = frame_seconds;
            RS_STEP_DOWN_TO(angles[i].slip, 0.0f, step);
        }
    }
}

// Whether a foot is on the ground at a time of the animation, like FootTimes::RS_isDown.
inline int RS_isFootDown(const FootTimes *times, float time)
{
    int down = times->is_down;
    int i = 0;
    int is_last;

    do {
        if (time <= times->times[i])
            break;

        int next = i + 1;

        is_last = next >= times->count;
        i = next;
        RS_TOGGLE(down);
    } while (!is_last);
    return down == 1;
}

// The same as LegIK::RS_updateWalking for an object that runs: a foot only begins to reach for the ground that it will step on some time after it was
// lifted.
void LegIK::RS_updateRunning(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times, int is_forward)
{
    Vec3 targets[2];
    GroundHit hits[2];
    float unk_a[2]; // these two are only cleared, nothing reads them
    float unk_b[2];
    float heights[2];
    float next_heights[2];
    float height_ahead;
    int i;

    height_offset += last_height - transform->position.u.values[1];
    last_height = transform->position.u.values[1];

    float length = RS_astGetLastFrame(animation);
    float time = RS_astGetFrame(animation);
    float rate = RS_astGetSpeed(*animation);
    Vec3 movement;

    movement = animation->RS_getFirstAnimationVelocity();

    float speed = RS_vec3Length(&movement);

    for (i = 0; i <= 1; i++) {
        targets[i].u.values[0] = 0.0f;
        targets[i].u.values[1] = 0.0f;
        targets[i].u.values[2] = 0.0f;
        unk_a[i] = 0.0f;
        unk_b[i] = 0.0f;
    }

    RS_changeStepSize(animation, result, transform, times, 1, step_size);
    RS_findGround(transform, model, result, heights, next_heights, hits, &height_ahead, &movement, 1, is_forward);

    int lowest = next_heights[0] >= next_heights[1];
    float offset = next_heights[lowest] - transform->position.u.values[1];
    float difference = offset - height_offset;
    float time_left = times[lowest].RS_getTimeToTouch(time, length) * 0.5f;

    if (rate != 0.0f)
        time_left /= rate * FRAMES_PER_SECOND;
    else
        time_left = 10000.0f;

    float step;

    if (time_left != 0.0f)
        step = RS_abs(difference * frame_seconds) / time_left;
    else
        step = rate * frame_seconds;
    RS_STEP_TO(height_offset, offset, step);

    float highest_target = 0.2f;

    for (i = 0; i <= 1; i++) {
        int is_reaching = times[i].RS_getTimeSinceLift(time, length) >= times[i].reach_delay;

        if (is_reaching)
            targets[i].u.values[1] = next_heights[i] - height_offset - transform->position.u.values[1];
        else
            targets[i].u.values[1] = heights[i] - height_offset - transform->position.u.values[1];
        if (targets[i].u.values[1] < 0.0f)
            targets[i].u.values[1] = 0.0f;
        else if (targets[i].u.values[1] > highest_target)
            targets[i].u.values[1] = highest_target;
        if (is_reaching) {
            difference = targets[i].u.values[1] - angles[i].height;
            time_left = times[i].RS_getTimeToTouch(time, length);
            if (rate != 0.0f)
                time_left /= rate * FRAMES_PER_SECOND;
            else
                time_left = 10000.0f;
            if (time_left != 0.0f)
                step = RS_abs(difference * frame_seconds / time_left);
            else
                step = 10000.0f;
        } else {
            step = frame_seconds * 2.0f;
        }
        RS_STEP_UP_TO(angles[i].height, targets[i].u.values[1], step);
        angles[i].side = 0.0f;
        RS_alignFoot(i, transform, &hits[i].RS_getNormal());
        RS_applyLeg(i, animation);
    }
    transform->position.u.values[1] += height_offset;

    // Shorter steps where the ground ahead goes up by 0.2 or more. Where it goes down, only 0.3 of the height counts.
    float rise = height_ahead - transform->position.u.values[1];

    if (rise < 0.0f)
        rise *= -0.3f;
    if (rise < 0.2f)
        rise = 0.0f;
    step_size = 0.3f / (rise + 0.3f);
    if (step_size > 1.0f)
        step_size = 1.0f;
    else if (step_size < 0.8f)
        step_size = 0.8f;

    float half_step = speed * length * (0.5f / FRAMES_PER_SECOND);
    float new_half_step = half_step * step_size;

    for (i = 0; i <= 1; i++) {
        if (RS_isFootDown(&times[i], time)) {
            float since_touch = times[i].RS_getTimeSinceTouch(time, length);
            float start = (new_half_step - half_step) * 0.5f;
            float pace = 1.0f / length * speed * length;
            float loss = (1.0f - step_size) / FRAMES_PER_SECOND;
            float end = pace * loss + start;
            float place = (end - start) * since_touch + start;

            angles[i].slip = angles[i].forward - place;
        }
    }
}

// The same as LegIK::RS_updateWalking for an object that goes to the side. The steps keep their size.
void LegIK::RS_updateSidestep(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times, int direction)
{
    Vec3 targets[2];
    GroundHit hits[2];
    float unk_a[2]; // these two are only cleared, nothing reads them
    float unk_b[2];
    float heights[2];
    float next_heights[2];
    float height_ahead;
    int i;

    height_offset += last_height - transform->position.u.values[1];
    last_height = transform->position.u.values[1];

    float length = RS_astGetLastFrame(animation);
    float time = RS_astGetFrame(animation);
    float rate = RS_astGetSpeed(*animation);
    Vec3 movement;

    movement = animation->RS_getFirstAnimationVelocity();

    RS_vec3Length(&movement);

    for (i = 0; i <= 1; i++) {
        targets[i].u.values[0] = 0.0f;
        targets[i].u.values[1] = 0.0f;
        targets[i].u.values[2] = 0.0f;
        unk_a[i] = 0.0f;
        unk_b[i] = 0.0f;
    }

    step_size = 1.0f;
    *result = 1.0f;
    RS_findGround(transform, model, result, heights, next_heights, hits, &height_ahead, &movement, 0, direction);

    int lowest = next_heights[0] >= next_heights[1];
    float offset = next_heights[lowest] - transform->position.u.values[1];
    float difference = offset - height_offset;
    float time_left = times[lowest].RS_getTimeToTouch(time, length);

    if (rate != 0.0f)
        time_left /= rate * FRAMES_PER_SECOND;
    else
        time_left = 10000.0f;

    float step;

    if (time_left != 0.0f) {
        step = RS_abs(difference * frame_seconds) / time_left;
    } else {
        float usual_step = frame_seconds * 4.0f;

        step = rate * usual_step;
    }
    RS_STEP_TO(height_offset, offset, step);

    float highest_target = 0.25f;

    for (i = 0; i <= 1; i++) {
        targets[i].u.values[1] = next_heights[i] - height_offset - transform->position.u.values[1];
        if (targets[i].u.values[1] < 0.0f)
            targets[i].u.values[1] = 0.0f;
        else if (targets[i].u.values[1] > highest_target)
            targets[i].u.values[1] = highest_target;

        difference = targets[i].u.values[1] - angles[i].height;
        time_left = times[i].RS_getTimeToTouch(time, length);
        if (rate != 0.0f)
            time_left /= rate * FRAMES_PER_SECOND;
        else
            time_left = 10000.0f;
        if (time_left != 0.0f)
            step = RS_abs(difference * frame_seconds / time_left);
        else
            step = frame_seconds * 4.0f;
        RS_STEP_UP_TO(angles[i].height, targets[i].u.values[1], step);
        angles[i].forward = 0.0f;
        RS_alignFoot(i, transform, &hits[i].RS_getNormal());
        RS_applyLeg(i, animation);
    }
    transform->position.u.values[1] += height_offset;
}

// Lets both legs go back to how the animation has them, for when the feet do not follow the ground.
void LegIK::RS_updateFree(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times)
{
    height_offset = 0.0f;
    last_height = transform->position.u.values[1];
    *result = 1.0f;

    float step = frame_seconds;

    for (int i = 0; i <= 1; i++) {
        RS_STEP_DOWN_TO(angles[i].side, 0.0f, step);
        RS_STEP_DOWN_TO(angles[i].height, 0.0f, step);
        RS_STEP_DOWN_TO(angles[i].forward, 0.0f, step);
        RS_STEP_DOWN_TO(angles[i].slip, 0.0f, step);
        RS_applyLeg(i, animation);
    }
}

// Makes the steps of a walking object shorter or longer. A foot on the ground is moved back or forward by what its step differs from that of the
// animation; a foot in the air goes over to where it will touch the ground.
void LegIK::RS_changeStepSize(AstHandler *animation, float *result, Transform *transform, const FootTimes *times, int from_middle, float size)
{
    Vec3 movement;

    movement = animation->RS_getFirstAnimationVelocity();

    float speed = RS_vec3Length(&movement);
    Vec3 clip_movement; // nothing reads it

    clip_movement = animation->RS_getAnimationMotion();

    float time = RS_astGetFrame(animation);
    float length = RS_astGetLastFrame(animation);
    float rate = RS_astGetSpeed(*animation);
    float half_step = speed * length * (0.5f / FRAMES_PER_SECOND);

    size *= half_step; // now a distance

    if (half_step == 0.0f) {
        *result = 1.0f;
        return;
    }
    *result = size / half_step;

    float step = rate * frame_seconds;

    for (int i = 0; i <= 1; i++) {
        float *offset;
        int is_back;

        if (RS_abs(movement.u.values[2]) > RS_abs(movement.u.values[0])) {
            offset = &angles[i].forward;
            is_back = movement.u.values[2] < 0.0f;
        } else {
            offset = &angles[i].side;
            is_back = movement.u.values[0] < 0.0f;
        }

        int is_down = times[i].RS_isDown(time);
        float since_touch = times[i].RS_getTimeSinceTouch(time, length);
        float start;

        if (from_middle)
            start = (size - half_step) * 0.5f;
        else
            start = 0.0f;

        float pace = 1.0f / length * speed * length;
        float loss = (1.0f - *result) / FRAMES_PER_SECOND;
        float end = pace * loss + start;
        float place;

        if (is_back) {
            start = -start;
            end = -end;
        }
        if (is_down) {
            place = (end - start) * since_touch + start;
            *offset = place + angles[i].slip;
        } else {
            float to_touch = times[i].RS_getTimeToTouch(time, length);

            RS_STEP_DOWN_TO(angles[i].slip, 0.0f, step);

            place = (end - start) * to_touch + start + angles[i].slip;

            if (*offset < place) {
                *offset += step;
                if (*offset > place)
                    *offset = place;
            } else if (*offset > place) {
                *offset -= step;
                if (*offset < place)
                    *offset = place;
            }
        }
        if (*offset < -0.2f)
            *offset = -0.2f;
        else if (*offset > 0.2f)
            *offset = 0.2f;
    }
}

// Turns a foot so that it lies on the ground: its pitch and its roll go towards those of the ground, by at most half a turn per second.
void LegIK::RS_alignFoot(int leg, const Transform *transform, const Vec3 *normal)
{
    Vec3 forward;
    Vec3 side;

    RS_vec3Cross(&side, normal, &transform->rotation[2]);
    RS_vec3Cross(&forward, &side, normal);

    float step = frame_seconds * 3.1415927f;

    float pitch = -RS_directionGetPitch(forward.u.values[0], forward.u.values[1], forward.u.values[2]);

    RS_STEP_UP_TO(angles[leg].pitch, pitch, step);

    float roll = RS_directionGetPitch(side.u.values[0], side.u.values[1], side.u.values[2]);

    // At most 30 degrees.
    if (roll > 0.5235988f)
        roll = 0.5235988f;
    else if (roll < -0.5235988f)
        roll = -0.5235988f;
    RS_STEP_UP_TO(angles[leg].roll, roll, step);
}

// Looks for the ground below both feet and where they will step, and a bit ahead of the object. On a slope the front of the foot counts, too.
void LegIK::RS_findGround(const Transform *transform, int model, const float *step_size, float *heights, float *next_heights, GroundHit *hits,
                          float *height_ahead, const Vec3 *movement, int is_along, int is_positive)
{
    Vec3 place;
    Vec3 feet[2];
    float distances[2];

    RS_modelGetNodePosition(&feet[0], model, transform, leg_parts[leg_model][LEG_NODE_STEP]);
    feet[0].RS_subtract(transform->position);
    distances[0] = RS_vec3Length(&feet[0]);
    RS_modelGetNodePosition(&feet[1], model, transform, *(leg_parts[leg_model] + LEG_NODE_STEP + 1));
    feet[1].RS_subtract(transform->position);
    distances[1] = RS_vec3Length(&feet[1]);

    if (distances[0] >= distances[1])
        place = feet[0];
    else
        place = feet[1];

    float distance_ahead = 0.55f;

    if (!is_along)
        place.RS_setAlong(transform->position, transform->rotation[0], is_positive ? distance_ahead : -distance_ahead);
    else
        place.RS_setAlong(transform->position, transform->rotation[2], is_positive ? distance_ahead : -distance_ahead);

    place.u.values[1] += 0.5f;
    if (!RS_playerFindGroundHeight(&place, height_ahead, 0, 1))
        *height_ahead = transform->position.u.values[1];

    float rise = *height_ahead - transform->position.u.values[1];

    if (rise > 0.42f) {
        RS_setLevelGround(transform, heights, next_heights, hits, height_ahead);
        return;
    }

    int is_up = rise > 0.0f;

    if (movement->u.values[2] < 0.0f)
        is_up ^= 1;

    for (int i = 0; i <= 1; i++) {
        Vec3 along;
        Vec3 next_side;
        Vec3 side;

        // Where the foot will be with the new size of the steps.
        RS_modelGetNodePosition(&place, model, transform, leg_parts[leg_model][LEG_NODE_STEP + i]);
        place.RS_subtract(transform->position);
        place.RS_scaleBy(*step_size);
        place.RS_add(transform->position);
        if (is_up)
            place.RS_addScaled(transform->rotation[2], foot_lengths[leg_model]);
        place.u.values[1] += 0.5f;
        place.u.values[1] += rise * distances[i] / distance_ahead;

        int found = RS_playerFindGroundHeight(&place, &next_heights[i], &hits[i], 1);
        float reach = (RS_abs(rise) + 0.5f) * distances[i] / distance_ahead;

        if (!found || RS_abs(next_heights[i] - transform->position.u.values[1]) > reach || hits[i].RS_getNormal().u.values[1] < 0.5f) {
            hits[i].RS_setGround(place, y_vector);
            hits[i].RS_setNormal(y_vector);
            next_heights[i] = transform->position.u.values[1];
        } else {
            float difference = next_heights[i] - transform->position.u.values[1];

            if (difference > 0.0f) {
                float slope_ahead = (*height_ahead - transform->position.u.values[1]) / distance_ahead;
                float slope = distances[i] > 0.0001f ? (difference - 0.4f) / distances[i] : 0.0f;

                if (slope > slope_ahead + 0.15f) {
                    RS_setLevelGround(transform, heights, next_heights, hits, height_ahead);
                    return;
                }
            }
        }
        if (is_up) {
            RS_vec3Cross(&next_side, &hits[i].RS_getNormal(), &transform->rotation[2]);
            RS_vec3Cross(&along, &next_side, &hits[i].RS_getNormal());
            next_heights[i] -= RS_getSlope(along.u.values[1]) * foot_lengths[leg_model];
        }

        RS_modelGetNodePosition(&place, model, transform, leg_parts[leg_model][LEG_NODE_FOOT + i]);
        place.u.values[1] += 0.5f;
        if (is_up)
            place.RS_addScaled(transform->rotation[2], foot_lengths[leg_model]);
        if (!RS_playerFindGroundHeight(&place, &heights[i], &hits[i], 1) || RS_abs(heights[i] - transform->position.u.values[1]) > 1.5f
            || hits[i].RS_getNormal().u.values[1] < 0.5f) {
            hits[i].RS_setNormal(y_vector);
            heights[i] = transform->position.u.values[1];
        }
        if (is_up) {
            RS_vec3Cross(&side, &hits[i].RS_getNormal(), &transform->rotation[2]);
            RS_vec3Cross(&along, &side, &hits[i].RS_getNormal());
            heights[i] -= RS_getSlope(along.u.values[1]) * foot_lengths[leg_model];
        }
        if (next_heights[i] < heights[i])
            next_heights[i] = heights[i];
    }
}

// Whether a foot is on the ground at a time of the animation.
int RS_footTimesIsDown(const FootTimes *times, float time)
{
    return times->RS_isDown(time);
}

// Finds the next time at which a foot is lifted from the ground.
int RS_footTimesFindNextLift(const FootTimes *times, float time, float length)
{
    return times->RS_findLift(time);
}

// Finds the last time at which a foot was lifted from the ground.
int RS_footTimesFindLastLift(const FootTimes *times, float time, float length)
{
    int i = times->RS_findLift(time) - 2;

    if (i < 0)
        i += times->count;
    return i;
}

// Constructor of what places the legs of a walker or a character.
LegIK::LegIK() : height_offset(0.0f), last_height(-3.0f)
{
    for (int i = 0; i <= 1; i++) {
        angles[i].side = 0.0f;
        angles[i].height = 0.0f;
        angles[i].forward = 0.0f;
        angles[i].pitch = 0.0f;
        angles[i].roll = 0.0f;
        angles[i].slip = 0.0f;
    }
    leg_model = 0;
    step_size = 1.0f;
}

// Bends the legs of a walker or a character for the ground, in the way that fits what it does.
void LegIK::RS_update(AstHandler &animation, Transform *transform, int model, int kind, float *result, const FootTimes *times, float ground_height)
{
    int is_side_1 = 1;

    switch (kind) {
    case LEG_MODE_STAND:
        RS_updateStanding(&animation, transform, model, result, times);
        break;
    case LEG_MODE_FORWARD:
        RS_updateWalking(&animation, transform, model, result, times, 1, 1);
        break;
    case LEG_MODE_BACK:
        RS_updateWalking(&animation, transform, model, result, times, 0, 0);
        break;
    case LEG_MODE_RUN:
        RS_updateRunning(&animation, transform, model, result, times, 1);
        break;
    case LEG_MODE_FREE:
        RS_updateFree(&animation, transform, model, result, times);
        break;
    case LEG_MODE_RIGHT:
        is_side_1 = 0;
        // falls through
    case LEG_MODE_LEFT:
        RS_updateSidestep(&animation, transform, model, result, times, is_side_1);
        break;
    case LEG_MODE_FREE_2:
        RS_updateFree(&animation, transform, model, result, times);
        break;
    }
}

// Gives the angles of one leg to the parts of the model.
void LegIK::RS_applyLeg(int leg, AstHandler *handler)
{
    RS_astSetPartValue(*handler, leg_parts[leg_model][LEG_PART_SIDE + leg], angles[leg].side);
    RS_astSetPartValue(*handler, leg_parts[leg_model][LEG_PART_HEIGHT + leg], angles[leg].height);
    RS_astSetPartValue(*handler, leg_parts[leg_model][LEG_PART_FORWARD + leg], angles[leg].forward);
    RS_astSetPartValue(*handler, leg_parts[leg_model][LEG_PART_PITCH + leg], angles[leg].pitch);
    RS_astSetPartValue(*handler, leg_parts[leg_model][LEG_PART_ROLL + leg], angles[leg].roll);
}

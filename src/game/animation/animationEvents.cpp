#include "animation/animation.h"
#include "physics/physics.h"

// ANIM_JUMP_IF: goes on at another event if the frame of the animation is right, else at the next one. The second parameter is not used.
int RS_animMacroJumpIf(ANIMtrack *track, AnimEventState *)
{
    const AnimEventJump *jump = (const AnimEventJump *)&track->events[track->event_offset];
    int is_true;

    switch (jump->condition) {
    case ANIM_IF_EQUAL:
    default:
        is_true = fn_8003E6EC(track->frame, jump->frame, 0.00001f);
        break;
    case ANIM_IF_NOT_EQUAL:
        is_true = !fn_8003E6EC(track->frame, jump->frame, 0.00001f);
        break;
    case ANIM_IF_AT_LEAST:
        is_true = jump->frame <= track->frame;
        break;
    case ANIM_IF_AT_MOST:
        is_true = jump->frame >= track->frame;
        break;
    case ANIM_IF_ABOVE:
        is_true = jump->frame < track->frame;
        break;
    case ANIM_IF_BELOW:
        is_true = jump->frame > track->frame;
        break;
    }
    if (is_true)
        track->event_offset = jump->target;
    else
        track->event_offset += sizeof(AnimEventJump);
    return 1;
}

// Each of these does one event and sets the next one. They return 0 if that has to wait until the next update.

// The animation is over.
static inline int RS_animEnd(ANIMtrack *track, AnimEventState *)
{
    track->has_ended = 1;
    return 0;
}

// Sets the part that is repeated, and goes to its first frame.
static inline int RS_animSetLoop(ANIMtrack *track, AnimEventState *)
{
    const AnimEventSetLoop *event = (const AnimEventSetLoop *)&track->events[track->event_offset];

    track->event_offset += sizeof(AnimEventSetLoop);

    float first = event->first_frame;

    if (first < 0.0f)
        first = track->first_frame;
    else if (first > track->last_frame)
        first = track->last_frame;
    track->loop_first_frame = first;

    float last;

    if (event->last_frame < 0.0f) {
        last = track->last_frame;
    } else {
        last = event->last_frame;
        if (last > track->last_frame)
            last = track->last_frame;
    }
    track->loop_last_frame = last;
    track->frame = track->loop_first_frame;
    track->RS_updateProgress();
    return 1;
}

// Goes back to the first frame of the loop, and beyond it by as much as the animation was beyond the last one. last_place goes back by the way that the
// clip moves the model from its start to its end, so that the jump does not count as movement.
static inline int RS_animLoop(ANIMtrack *track, AnimEventState *)
{
    track->event_offset += sizeof(AnimEventNumber);
    track->frame = track->loop_first_frame + (track->frame - track->loop_last_frame);
    track->frame = RS_remainder(track->frame, track->loop_last_frame);
    track->progress = track->frame / (track->last_frame - track->first_frame);

    float seconds = (track->last_frame - track->first_frame) * (1.0f / FRAMES_PER_SECOND);

    track->last_place.u.values[0] -= track->clip_velocity.u.values[0] * seconds;
    track->last_place.u.values[1] -= track->clip_velocity.u.values[1] * seconds;
    track->last_place.u.values[2] -= track->clip_velocity.u.values[2] * seconds;
    return 1;
}

static inline int RS_animSetCounter(ANIMtrack *track, AnimEventState *)
{
    const AnimEventNumber *event = (const AnimEventNumber *)&track->events[track->event_offset];

    track->event_offset += sizeof(AnimEventNumber);
    track->event_counters[event->index] = event->value;
    return 1;
}

static inline int RS_animJump(ANIMtrack *track, AnimEventState *)
{
    const AnimEventTarget *event = (const AnimEventTarget *)&track->events[track->event_offset];

    track->event_offset = event->target;
    return 1;
}

// ANIM_NOTHING_1 and ANIM_NOTHING_2.
static inline int RS_animNothing(ANIMtrack *, AnimEventState *)
{
    return 1;
}

// Waits for the next update.
static inline int RS_animPause(ANIMtrack *track, AnimEventState *)
{
    track->event_offset += sizeof(AnimEventNumber);
    return 0;
}

// Waits for good, because it stays the next event.
static inline int RS_animHold(ANIMtrack *, AnimEventState *)
{
    return 0;
}

// Waits until the animation gets to a frame.
static inline int RS_animWait(ANIMtrack *track, AnimEventState *)
{
    const AnimEventWait *event = (const AnimEventWait *)&track->events[track->event_offset];
    float frame = event->frame < 0.0f ? track->loop_last_frame : event->frame;

    if (track->frame >= frame) {
        track->event_offset += sizeof(AnimEventWait);
        return 1;
    }
    return 0;
}

// RS_animMacroRun looks at these numbers when it is done.
static inline int RS_animTell(ANIMtrack *track, AnimEventState *)
{
    const AnimEventNumber *event = (const AnimEventNumber *)&track->events[track->event_offset];

    track->event_offset += sizeof(AnimEventNumber);
    track->passed[track->passed_count++] = event->index;
    return 1;
}

// Counts up, and jumps from the given count on.
static inline int RS_animCountUp(ANIMtrack *track, AnimEventState *)
{
    const AnimEventCountUp *event = (const AnimEventCountUp *)&track->events[track->event_offset];

    if (++track->event_counters[event->counter] >= event->count)
        track->event_offset = event->target;
    else
        track->event_offset += sizeof(AnimEventCountUp);
    return 1;
}

// Counts down, and jumps at 0.
static inline int RS_animCountDown(ANIMtrack *track, AnimEventState *)
{
    const AnimEventTarget *event = (const AnimEventTarget *)&track->events[track->event_offset];

    if (--track->event_counters[event->counter] == 0)
        track->event_offset = event->target;
    else
        track->event_offset += sizeof(AnimEventTarget);
    return 1;
}

// Calls the callback of the ANIMhandler.
static inline int RS_animPassOn(ANIMtrack *track, AnimEventState *state)
{
    const AnimEventPassOn *event = (const AnimEventPassOn *)&track->events[track->event_offset];

    track->event_offset += sizeof(AnimEventPassOn) - sizeof(event->values) + event->value_count * sizeof(int);
    if (state->handler->event_callback) {
        AnimEvent passed_on;

        passed_on.frame = track->frame;
        if (event->frame == ANIM_NO_FRAME)
            passed_on.frames_over = 0.0f;
        else if (event->frame != ANIM_LAST_FRAME)
            passed_on.frames_over = track->frame - event->frame;
        else
            passed_on.frames_over = track->frame - track->loop_last_frame;
        passed_on.number = event->number;
        passed_on.track = state->track;
        passed_on.player = state->handler->player;
        passed_on.values = event->values;
        state->handler->event_callback(&passed_on);
    }
    return 1;
}

// Works on the events of a track's script, one after the other, until one of them has to wait. Then it tells the callback about the
// times that the animation has begun again. Returns 0 after the last event.
//
// same_track is always track. frames: how far the animation has gone on.
int RS_animMacroRun(ANIMtrack *track, ANIMhandler *handler, ANIMtrack *same_track, float frames)
{
    AnimEventState state;
    int goes_on;

    state.handler = handler;
    state.track = same_track;
    state.frames = frames;
    track->passed_count = 0;
    do {
        switch (track->events[track->event_offset]) {
        case ANIM_END:
            goes_on = RS_animEnd(track, &state);
            break;
        case ANIM_SET_LOOP:
            goes_on = RS_animSetLoop(track, &state);
            break;
        case ANIM_LOOP:
            goes_on = RS_animLoop(track, &state);
            break;
        case ANIM_SET_COUNTER:
            goes_on = RS_animSetCounter(track, &state);
            break;
        case ANIM_JUMP:
            goes_on = RS_animJump(track, &state);
            break;
        case ANIM_NOTHING_1:
            goes_on = RS_animNothing(track, &state);
            break;
        case ANIM_NOTHING_2:
            goes_on = RS_animNothing(track, &state);
            break;
        case ANIM_PAUSE:
            goes_on = RS_animPause(track, &state);
            break;
        case ANIM_HOLD:
            goes_on = RS_animHold(track, &state);
            break;
        case ANIM_WAIT:
            goes_on = RS_animWait(track, &state);
            break;
        case ANIM_TELL:
            goes_on = RS_animTell(track, &state);
            break;
        case ANIM_COUNT_UP:
            goes_on = RS_animCountUp(track, &state);
            break;
        case ANIM_COUNT_DOWN:
            goes_on = RS_animCountDown(track, &state);
            break;
        case ANIM_JUMP_IF:
            goes_on = RS_animMacroJumpIf(track, &state);
            break;
        case ANIM_SET_PLACE: {
            const AnimEventPlace *event = (const AnimEventPlace *)&track->events[track->event_offset];

            track->event_offset += sizeof(AnimEventPlace);
            state.place.RS_set(event->place[0], event->place[1], event->place[2]);
            goes_on = 1;
            break;
        }
        case ANIM_PASS_ON:
            goes_on = RS_animPassOn(track, &state);
            break;
        default:
            goes_on = 0;
            break;
        }
    } while (goes_on);
    for (int i = 0; i < track->passed_count; i++)
        if (!track->passed[i])
            RS_animTrackTellLooped(same_track);
    return !track->has_ended;
}

// Sets the events of an animation back to the first one. Always returns 1.
int RS_animMacroReset(ANIMtrack *track)
{
    int i;

    track->event_offset = 0;
    for (i = 0; i < 2; i++)
        track->event_counters[i] = 0;
    for (i = 0; i < 4; i++)
        track->event_loops[i].count = 0;
    track->has_ended = 0;
    return 1;
}

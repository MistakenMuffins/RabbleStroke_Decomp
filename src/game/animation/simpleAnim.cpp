// The class SIMAhandler.

class type_info;
#pragma implementation "SIMAhandler"
#pragma implementation "R3instCallback"

#include "ai/homing.h"
#include "animation/curve.h"
#include "cutscene/cutscene.h"
#include "graphics/image.h"
#include "math/angle.h"
#include "math/vector.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"

extern "C" {

// Moves a curve on by the given time (seconds) and returns its new value.
float RS_curveStep(Curve *curve, float time)
{
    curve->progress += curve->speed * time;
    if (curve->progress >= 1.0f) {
        curve->progress = 1.0f;
        curve->value = curve->to;
    } else if (curve->type == CURVE_ACCELERATED) {
        if (curve->progress < 0.5f)
            curve->velocity += curve->u.acceleration * time;
        else
            curve->velocity -= curve->u.acceleration * time;
        curve->value += curve->velocity * time;
        if (curve->from <= curve->to)
            curve->value = RS_clamp(curve->value, curve->from, curve->to);
        else
            curve->value = RS_clamp(curve->value, curve->to, curve->from);
    } else {
        float t;

        if (curve->type == CURVE_CUSTOM)
            t = RS_clamp(curve->u.shape(curve->progress), 0.0f, 1.0f);
        else
            t = curve->u.shape(curve->progress);
        curve->value = curve->from + (curve->to - curve->from) * t;
        if (curve->from > curve->to)
            curve->value = RS_clamp(curve->value, curve->to, curve->from);
        else
            curve->value = RS_clamp(curve->value, curve->from, curve->to);
    }
    return curve->value;
}

// Turns a direction towards its target, for one frame: along a curve in a given time, or by an angle that depends on how far it still has to go.
void RS_directionTurnerUpdate(DirectionTurner *turner, float seconds)
{
    if (!turner->has_speed) {
        Curve *curve = &turner->curve;

        if (curve->progress < 1.0f) {
            RS_curveStep(curve, seconds);
            if (curve->progress < 1.0f) {
                RS_quatSlerp(&turner->turn, &turner->start_turn, &turner->end_turn, curve->progress);
                RS_vec3RotateByQuat(&turner->direction, &turner->start, &turner->turn);
            } else {
                turner->turn = turner->end_turn;
                turner->direction = turner->target;
            }
        }
        return;
    }

    float cosine = turner->target.RS_dot(turner->direction);

    if (cosine < turner->reached_cosine) {
        if (cosine > -turner->reached_cosine) {
            Vec3 axis;
            Vec3 new_axis;
            float angle = RS_acos(cosine);

            if (angle < turner->min_speed)
                angle = turner->min_speed;
            RS_vec3Cross(&axis, &turner->direction, &turner->target);
            RS_quatFromAxisRad(&turner->turn, &axis, angle * seconds);
            RS_vec3RotateByQuat(&turner->direction, &turner->direction, &turner->turn);
            RS_vec3Normalize(&turner->direction);

            // The axis points the other way when it has turned too far: then it is there.
            RS_vec3Cross(&new_axis, &turner->direction, &turner->target);
            if (new_axis.RS_dot(axis) < 0.0f) {
                turner->direction = turner->target;
                turner->turn = turner->end_turn;
            }
        } else {
            // Exactly the other way there is no axis: half a degree around any one begins the turn.
            Vec3 axis;

            RS_quatFromAxisDeg(&turner->turn, RS_vec3Perpendicular(&axis, &turner->target), 0.5f);
            RS_vec3RotateByQuat(&turner->direction, &turner->direction, &turner->turn);
        }
    } else {
        turner->direction = turner->target;
        turner->turn = turner->end_turn;
    }
}

// Starts moving a curve's value from one number to another in the given time (seconds). Without any time it is there at once.
void RS_curveStart(Curve *curve, float from, float to, float time, int type, float (*shape)(float progress))
{
    if (time <= 0.0f) {
        curve->from = from;
        curve->to = to;
        curve->value = to;
        curve->progress = 1.0f;
        curve->speed = 0.0f;
        curve->velocity = 0.0f;
        curve->u.acceleration = 0.0f;
        RS_curveSetType(curve, type, shape);
    } else {
        curve->value = from;
        curve->from = from;
        curve->to = to;
        curve->progress = 0.0f;
        curve->speed = 1.0f / time;
        curve->velocity = 0.0f;
        // Half the way in half the time: distance / 2 = acceleration * (time / 2)^2 / 2
        if (type == CURVE_ACCELERATED) {
            if (RS_abs(to - from) > 0.0f)
                curve->u.acceleration = (to - from) / (time * time * 0.25f);
            else
                curve->u.acceleration = 0.0f;
        } else {
            curve->u.acceleration = 0.0f;
        }
        RS_curveSetType(curve, type, shape);
        RS_curveStep(curve, 0.0f);
    }
}

// Chooses how a curve gets from its first number to its last. shape is only used for CURVE_CUSTOM.
void RS_curveSetType(Curve *curve, int type, float (*shape)(float progress))
{
    curve->type = type;
    if (type == CURVE_CUSTOM) {
        curve->u.shape = shape;
        return;
    }
    switch (type) {
    case CURVE_LINEAR:
        curve->u.shape = RS_curveLinear;
        break;
    case CURVE_HALF_SINE:
        curve->u.shape = RS_curveHalfSine;
        break;
    case CURVE_SINE_OUT:
        curve->u.shape = RS_curveSineOut;
        break;
    case CURVE_COSINE_IN_OUT:
        curve->u.shape = RS_curveCosineInOut;
        break;
    case CURVE_COSINE_IN:
        curve->u.shape = RS_curveCosineIn;
        break;
    case CURVE_SQUARE:
        curve->u.shape = RS_curveSquare;
        break;
    case CURVE_SQRT:
        curve->u.shape = RS_curveSqrt;
        break;
    case CURVE_QUAD_IN_OUT:
        curve->u.shape = RS_curveQuadInOut;
        break;
    case CURVE_ACCELERATED: // keeps its acceleration there
        break;
    default:
        curve->u.shape = 0;
        break;
    }
}

// Puts a curve at the given part (0 to 1) of its time. The value of CURVE_ACCELERATED stays where it is before the end: it only moves while time passes.
void RS_curveSetStartT(Curve *curve, float progress)
{
    curve->progress = RS_clamp(progress, 0.0f, 1.0f);
    RS_curveStep(curve, 0.0f);
}

// Seconds until a curve reaches its last number.
float RS_curveGetTimeLeft(Curve *curve)
{
    if (curve->speed <= 0.0f)
        return 0.0f;
    return (1.0f - curve->progress) * (1.0f / curve->speed);
}

// How much of its way a curve's value has done, 0 to 1. Not the same as progress, which is about time.
float RS_curveGetValueProgress(Curve *curve)
{
    float distance = curve->to - curve->from;

    if (distance != 0.0f)
        return 1.0f - (curve->to - curve->value) / distance;
    return 1.0f;
}

// Starts to turn a direction towards a target, with a speed: see DirectionTurner::has_speed. min_speed: in degrees per second.
void RS_directionTurnerStart(DirectionTurner *turner, float min_speed, const Vec3 *start, const Vec3 *target)
{
    turner->has_speed = 1;
    turner->start = *start;
    turner->target = *target;
    turner->reached_cosine = 0.999999f;
    turner->min_speed = min_speed * 0.017453292f; // to radians
    RS_quatFromAxisRad(&turner->start_turn, &turner->start, 0.0f);
    RS_quatFromAxisRad(&turner->end_turn, &turner->target, 0.0f);
    turner->direction = turner->start;
    turner->turn = turner->start_turn;
}

// Sets how fast a DirectionTurner turns at least, in degrees per second.
void RS_directionTurnerSetMinSpeed(DirectionTurner *turner, float min_speed)
{
    turner->min_speed = RS_toRadians(min_speed);
}

// Sets the direction that a DirectionTurner turns to.
void RS_directionTurnerSetTarget(DirectionTurner *turner, const Vec3 *target)
{
    turner->target = *target;
}

// The shape of CURVE_HALF_SINE: quick at both ends, slow in the middle.
float RS_curveHalfSine(float progress)
{
    float value = sinf(progress * 3.14159265f) * 0.5f;

    if (progress >= 0.5f)
        value = 1.0f - value;
    if (value > 1.0f)
        value = 1.0f;
    return value;
}

// The shape of CURVE_SINE_OUT: quick at first, then slower.
float RS_curveSineOut(float progress)
{
    float value = sinf(progress * 1.57079633f);

    if (value > 1.0f)
        value = 1.0f;
    return value;
}

// The shape of CURVE_COSINE_IN_OUT: slow at both ends.
float RS_curveCosineInOut(float progress)
{
    float value = 0.5f - cosf(progress * 3.14159265f) * 0.5f;

    if (value > 1.0f)
        value = 1.0f;
    return value;
}

// The shape of CURVE_COSINE_IN: slow at first, then quicker.
float RS_curveCosineIn(float progress)
{
    float value = 1.0f - cosf(progress * 1.57079633f);

    if (value > 1.0f)
        value = 1.0f;
    return value;
}

// The shape of CURVE_LINEAR: the same speed all the way.
float RS_curveLinear(float progress)
{
    return progress;
}

// The shape of CURVE_SQUARE: slow at first, then quicker.
float RS_curveSquare(float progress)
{
    return progress * progress;
}

// The shape of CURVE_SQRT: quick at first, then slower.
float RS_curveSqrt(float progress)
{
    return RS_sqrt(progress);
}

// The shape of CURVE_QUAD_IN_OUT: slow at both ends.
float RS_curveQuadInOut(float progress)
{
    if (progress < 0.5f)
        return 2.0f * progress * progress;
    return 1.0f - 2.0f * (1.0f - progress) * (1.0f - progress);
}

}

// Constructor: remembers the object, looks its animation up if it has a model, and joins the object's list of callbacks.
SIMAhandler::SIMAhandler(R3Object *object)
{
    this->object = object;
    frame = 0.0f;
    is_changed = 1;
    is_enabled = 1;
    animation = 0;
    first_frame = last_frame = 0.0f;
    if (object->model_handle)
        RS_onModelChanged();
    RS_objectAddCallback(this->object, this);
}

extern "C" {

// The object has another model: looks its animation up again.
void RS_simaOnModelChanged(SIMAhandler &handler)
{
    RS_simaSetAnimation(handler, RS_simaFindAnimation(handler.object->model_handle));
}

// Is called after a new animation: the classes whose models have moving parts set them again here. Nothing to do for the others.
void RS_simaResetParts(SIMAhandler *handler)
{
}

// Sets the animation of a SIMAhandler, or 0 for none, starts it on the object's model, and remembers its first and last frame.
void RS_simaSetAnimation(SIMAhandler &handler, AnimClip *animation)
{
    handler.animation = animation;
    if (animation) {
        AnimRange range;

        RS_modelInstancePrepareClip(handler.object->model_handle, animation, &range);
        RS_modelInstanceStartClip(handler.object->model_handle, &range, 0);
        handler.first_frame = range.first_frame;
        handler.last_frame = range.last_frame;
        handler.RS_resetModelParts();
        handler.is_changed = 1;
    }
}

// Sets the frame of a SIMAhandler, if it is enabled.
void RS_simaSetFrame(SIMAhandler &handler, float frame)
{
    if (handler.is_enabled) {
        handler.frame = frame;
        handler.is_changed = 1;
    }
}

// Sets the value of one of the object's moving parts, unless it has that value already.
void RS_simaSetPart(SIMAhandler &handler, int part, float value)
{
    if (handler.animation && handler.is_enabled) {
        if (RS_modelInstanceGetPartValue(handler.object->model_handle, part, 0) != value) {
            RS_modelInstanceSetPartValue(handler.object->model_handle, part, value, 0);
            handler.is_changed = 1;
        }
    }
}

// Passes the animation's frame on to the object's model, if it or the value of a part has changed.
void RS_simaUpdateModel(SIMAhandler &handler)
{
    if (handler.is_changed && handler.animation && handler.is_enabled) {
        RS_modelInstanceSetTrackFrame(handler.object->model_handle, 0, handler.frame);
        RS_modelInstanceUpdatePose(handler.object->model_handle);
        handler.is_changed = 0;
    }
}

// Enables a SIMAhandler, or stops it from moving its object.
void RS_simaSetEnabled(SIMAhandler &handler, int is_enabled)
{
    handler.is_enabled = is_enabled;
    if (handler.is_enabled)
        handler.is_changed = 1;
    else
        handler.is_changed = 0;
}

// Finds the animation of a model, the file "<model>_an". Returns 0 if the model has no name.
AnimClip *RS_simaFindAnimation(int model_handle)
{
    const char *model_name = RS_modelInstanceGetName(model_handle);
    char name[128];

    if (!model_name)
        return 0;
    RS_gsysStrcpy(name, model_name);
    RS_gsysStrcat(name, "_an");
    return (AnimClip *)RS_textureFind(name, 0);
}

}

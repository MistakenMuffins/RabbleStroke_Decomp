// The class CAMERAviewport.

#define Transform ST

class type_info;
#pragma implementation "CAMERAviewport"

#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/pause.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/physics.h"

// Whether a viewport needs a blend to go from one camera to another. If the first is a blend itself, the camera that it goes to counts. Between two
// camera zones the time from the level data decides, if there is one, else the times that the two cameras have for their blends.
bool RS_cameraViewportNeedsBlend(CAMERAviewport *viewport, CAMERA *from, CAMERA *to)
{
    if (!from || !to)
        return false;

    CAMERAblend *blend = dynamic_cast<CAMERAblend *>(from);

    if (blend) {
        CAMERA *blend_to = RS_cameraManagerFindCamera(current_camera_manager, blend->to_id);

        if (blend_to)
            from = blend_to;
    }

    PLAYERcameraZone *from_zone = dynamic_cast<PLAYERcameraZone *>(from);
    PLAYERcameraZone *to_zone = dynamic_cast<PLAYERcameraZone *>(to);

    if (from_zone && to_zone) {
        int transition;
        float time = RS_cameraZonesGetBlendTime(&current_camera_manager->zones, from_zone->RS_getZone(), to_zone->RS_getZone(), &transition);

        if (time > 0.0f)
            return true;
        if (time == 0.0f)
            return false;
    }
    if (to->blend.blend_time == 0.0f || (from->blend.has_blend_out_time && from->blend.blend_out_time == 0.0f))
        return false;
    return true;
}

// Makes a copy of a camera at a place, for a blend that starts in the middle of another one. If the camera follows an object with FOLLOW_CHASE, the copy
// keeps its place in the axes of that object, else it stands still. The other cameras come before it, and it is removed after use.
CAMERA *RS_cameraViewportCreateBlendStart(CAMERAviewport *, CAMERA *camera, CAMERAblend *blend, const Transform *transform)
{
    CAMERA *copy = camera->RS_clone();
    CAMERAfollow *follow = dynamic_cast<CAMERAfollow *>(copy);

    if (follow) {
        if (follow->follow_mode == FOLLOW_CHASE) {
            // Its controller stays where the camera is now, seen from the object.
            TAGpoint *controller = follow->RS_getController();

            if (controller) {
                WObject *object = RS_handleResolve(controller->object_handle);

                if (object) {
                    Matrix34 to_object;
                    Vec3 offset;
                    Transform unused;

                    Mtx43ToMtxScaled(&object->transform, to_object);
                    RS_mtxInverse(to_object, to_object);
                    PSMTXMultVec(&offset, to_object, &transform->position);
                    controller->RS_setTarget(object->handle, -1, offset);
                    follow->follow_mode = FOLLOW_CONTROLLER;
                }
            }
        } else {
            follow->follow_mode = FOLLOW_NOT;
        }
    }

    CAMERAtrack *track = dynamic_cast<CAMERAtrack *>(copy);

    if (track && follow && follow->follow_mode == FOLLOW_CHASE) {
        // Only if its controller has no object: else follow_mode is FOLLOW_CONTROLLER by now. It turns as the object that it looks at does.
        if (track->RS_getTarget()) {
            WObject *object = RS_handleResolve(track->RS_getTarget()->object_handle);

            if (object) {
                Matrix34 to_object;

                Mtx43ToMtxScaled(&object->transform, to_object);
                RS_mtxInverse(to_object, to_object);

                Transform offset = *transform;

                RS_transformApplyMtx(&offset, to_object, 0);
                track->RS_getTarget()->RS_setTargetTransform(object->handle, -1, offset);
                track->turn_mode = TRACK_TURN_WITH_TARGET;
            }
        }
    } else if (track && blend->turn_mode == BLEND_TURN_TO_TARGET) {
        // It looks at the place that the blend looked at or, if its target is a player over the ground, as far above that as RS_getGroundOffset goes down.
        Transform base = track->RS_getTarget()->base_transform;
        Matrix34 to_base; // UNUSED: never read
        Vec3 way;
        Vec3 offset;

        Mtx43ToMtxScaled(&base, to_base);
        RS_mtxInverse(to_base, to_base);
        way.RS_setDifference(blend->RS_getTargetConst()->transform.position, base.position);
        track->RS_getGroundOffset(&offset);
        way.RS_subtract(offset);
        track->RS_getTarget()->RS_setOffset(way);
        track->RS_getTarget()->flags |= TAG_MOVES_OFFSET_ONLY;
        track->RS_setUsesSecondPoint(0);
    }
    copy->RS_setTransform(transform);
    copy->flags |= CAMERA_REMOVE_AFTER_USE;
    copy->RS_setPriority(0);
    copy->RS_setEnabled(1);
    return copy;
}

// Makes the blend that takes a viewport from one camera to another. If a blend is already on its way, that one is used again: it starts where it is now,
// from a copy of the camera that it was going to.
CAMERAblend *RS_cameraViewportStartBlend(CAMERAviewport *viewport, CAMERA *from, CAMERA *to)
{
    int from_id = from->id;
    CAMERAblend *blend;

    if (viewport->active_camera && viewport->active_camera->type == CAMERA_TYPE_BLEND) {
        blend = dynamic_cast<CAMERAblend *>(viewport->active_camera);

        CAMERA *start = RS_cameraViewportCreateBlendStart(viewport, RS_cameraManagerFindCamera(current_camera_manager, blend->to_id), blend,
                                                          &blend->transform);

        start->lens.fov = blend->lens.fov;
        start->lens.near_distance = blend->lens.near_distance;

        CAMERAtrack *track = dynamic_cast<CAMERAtrack *>(start);

        if (track) {
            if (blend->has_angle_limits) {
                track->has_angle_limits = 1;
                track->low_angles = blend->low_angles;
                track->high_angles = blend->high_angles;
            }
            track->free_pitch = blend->free_pitch;
            track->free_heading = blend->free_heading;
        }
        blend->RS_cancel();
        from_id = start->id;
    } else {
        blend = RS_cameraBlendCreate();
    }
    blend->from_id = from_id;
    blend->to_id = to->id;
    blend->RS_start();
    if (blend != viewport->active_camera) {
        blend->RS_setEnabled(1);
        viewport->cameras.RS_addLast(blend);
    }
    return blend;
}

// The camera that a viewport should have now: of those that are enabled, the one with the highest priority.
CAMERA *RS_cameraViewportFindBestCamera(CAMERAviewport *viewport)
{
    mmlConstListItr<CAMERA *> camera;
    CAMERA *best = 0;

    for (camera = viewport->cameras.RS_begin(); camera != viewport->cameras.RS_end(); ++camera) {
        if (*camera && (*camera)->RS_isEnabled()) {
            if (!best)
                best = *camera;
            else if ((*camera)->RS_getPriority() > best->RS_getPriority())
                best = *camera;
        }
    }
    return best;
}

// Of the cameras of a viewport that are enabled and of this type, the one with the highest priority. Those of priority 0 that are removed after use
// don't count, here and in the next function.
CAMERA *RS_cameraViewportFindBestOfType(CAMERAviewport *viewport, int type)
{
    CAMERA *best = 0;
    mmlConstListItr<CAMERA *> camera;

    for (camera = viewport->cameras.RS_begin(); camera != viewport->cameras.RS_end(); ++camera) {
        if (*camera && (*camera)->RS_isEnabled() && ((*camera)->RS_getPriority() || !((*camera)->flags & CAMERA_REMOVE_AFTER_USE))) {
            if (!best) {
                if ((*camera)->type == type)
                    best = *camera;
            } else if ((*camera)->RS_getPriority() > best->RS_getPriority()) {
                if ((*camera)->type == type)
                    best = *camera;
            }
        }
    }
    return best;
}

// Of the player's cameras of this kind that are enabled in a viewport, the one with the highest priority.
CAMERA *RS_cameraViewportFindBestPlayerCamera(CAMERAviewport *viewport, int kind)
{
    CAMERA *best = 0;
    mmlConstListItr<CAMERA *> camera;

    for (camera = viewport->cameras.RS_begin(); camera != viewport->cameras.RS_end(); ++camera) {
        if (*camera && (*camera)->RS_isEnabled() && ((*camera)->RS_getPriority() || !((*camera)->flags & CAMERA_REMOVE_AFTER_USE))) {
            if (!best) {
                if ((*camera)->RS_isKind(kind))
                    best = *camera;
            } else if ((*camera)->RS_getPriority() > best->RS_getPriority()) {
                if ((*camera)->RS_isKind(kind))
                    best = *camera;
            }
        }
    }
    return best;
}

// Makes another camera the active one of a viewport, or none with 0. If the two need a blend, that becomes the active one instead.
void RS_viewportSetCamera(CAMERAviewport *viewport, CAMERA *camera)
{
    if (camera) {
        if (!viewport->active_camera) {
            viewport->active_camera = camera;
            camera->RS_onActivated(0);
            return;
        }

        if (camera->type == CAMERA_TYPE_PLAYER) {
            PLAYERcameraZone *from = dynamic_cast<PLAYERcameraZone *>(viewport->active_camera);
            PLAYERcameraZone *to = dynamic_cast<PLAYERcameraZone *>(camera);
            if (from && to) {
                Vec3 direction;
                if (RS_cameraZonesGetTurnDirection(&current_camera_manager->zones, from->RS_getZone(), to->RS_getZone(), &direction))
                    to->turn_direction = direction;
            }
        }

        if (RS_cameraViewportNeedsBlend(viewport, viewport->active_camera, camera)) {
            CAMERAblend *blend = RS_cameraViewportStartBlend(viewport, viewport->active_camera, camera);
            if (blend) {
                viewport->active_camera->RS_onDeactivated(blend);
                blend->RS_onActivated(viewport->active_camera);
                viewport->active_camera = blend;
                return;
            }
        } else {
            viewport->is_cut = 1;
        }

        if (viewport->active_camera && viewport->active_camera->type == CAMERA_TYPE_BLEND)
            dynamic_cast<CAMERAblend *>(viewport->active_camera)->RS_cancel();
        viewport->active_camera->RS_onDeactivated(camera);
        camera->RS_onActivated(viewport->active_camera);
        if (viewport->active_camera->flags & CAMERA_REMOVE_AFTER_USE)
            RS_cameraRemove(viewport->active_camera);
    }
    viewport->active_camera = camera;
}

// Shakes the picture of a viewport: turns the view's camera a little around two of its axes, less and less until the time is over. The angles come
// from a wave that repeats, and each begins at a random place of its own in it (offset_x and offset_y). With a camera that is not shaken, only the time
// goes on.
void RS_cameraViewportUpdateShake(CAMERAviewport *viewport, float seconds)
{
    if (viewport->shake.duration == 0.0f || !viewport->view_camera)
        return;

    if (!viewport->active_camera || !viewport->active_camera->lens.is_shaken) {
        viewport->RS_advanceShake(seconds);
    } else {
        if (RS_isNearZero(viewport->shake.frequency) || RS_isNearZero(viewport->shake.strength))
            return;

        float strength = viewport->shake.strength * (1.0f - RS_clamp(viewport->shake.time / viewport->shake.duration, 0.0f, 1.0f));
        float pitch = RS_steppedWave(viewport->shake.time + viewport->shake.offset_x, viewport->shake.frequency) * strength;
        float heading = RS_steppedWave(viewport->shake.time + viewport->shake.offset_y, viewport->shake.frequency) * strength;
        Transform transform;
        Matrix34 matrix;

        RS_transformReset(&transform);
        transform.rotation[2] = viewport->view_camera->forward[0];
        transform.rotation[0] = viewport->view_camera->side[0];
        transform.rotation[1] = viewport->view_camera->up[0];
        transform.position = viewport->view_camera->draw_position;
        RS_mtxRotateLocalAxisDeg(&transform, 1, heading);
        RS_mtxRotateLocalAxisDeg(&transform, 0, pitch);
        Mtx43ToMtxScaled(&transform, matrix);
        RS_cameraSetMatrix(viewport->view_camera, matrix);
        viewport->RS_advanceShake(seconds);
    }
}

// Lets the picture go dark and come back, for one frame. It is the whole picture, not only that of this viewport.
// BUG: the brightness of the last frame stays after the fade. That is a little less than 1 at the end of FADE_IN, and 0 if in_time is 0 and it ends with
// FADE_WAIT.
void RS_cameraViewportUpdateFade(CAMERAviewport *viewport, float seconds)
{
    if (viewport->RS_isFading()) {
        float brightness = 1.0f;

        switch (viewport->fade.state) {
        case FADE_NONE:
            break;
        case FADE_OUT:
            brightness = 0.0f;
            if (RS_isNearZero(viewport->fade.out_time)) {
                viewport->fade.state = FADE_WAIT;
            } else {
                brightness = 1.0f - RS_clamp(viewport->fade.time / viewport->fade.out_time, 0.0f, 1.0f);
                viewport->fade.time += seconds;
                if (viewport->fade.time >= viewport->fade.out_time) {
                    if (viewport->fade.wait_time == 0.0f)
                        viewport->fade.state = FADE_IN;
                    else
                        viewport->fade.state = FADE_WAIT;
                    viewport->fade.time = 0.0f;
                }
            }
            break;
        case FADE_WAIT:
            brightness = 0.0f;
            viewport->fade.time += seconds;
            if (viewport->fade.time >= viewport->fade.wait_time) {
                if (viewport->fade.in_time == 0.0f)
                    viewport->fade.state = FADE_NONE;
                else
                    viewport->fade.state = FADE_IN;
                viewport->fade.time = 0.0f;
            }
            break;
        case FADE_IN:
            if (RS_isNearZero(viewport->fade.in_time)) {
                viewport->fade.state = FADE_NONE;
            } else {
                brightness = RS_clamp(viewport->fade.time / viewport->fade.in_time, 0.0f, 1.0f);
                viewport->fade.time += seconds;
                if (viewport->fade.time >= viewport->fade.in_time) {
                    viewport->fade.state = FADE_NONE;
                    viewport->fade.time = 0.0f;
                }
            }
            break;
        }
        RS_gamehubSetMaxBrightness(brightness);
    }
}

// The work of a viewport for one frame: picks its camera, moves the view to it, shakes and fades the picture, and works out how far the camera has moved.
void RS_cameraViewportUpdate(CAMERAviewport *viewport, float seconds)
{
    if (!viewport->is_active) {
        viewport->movement.RS_clear();
    } else {
        int was_without_camera = viewport->active_camera == 0;

        viewport->is_cut = 0;
        Vec3 last_position = zero_vector; // UNUSED: never read
        CAMERA *camera = RS_cameraViewportFindBestCamera(viewport);
        if (camera != viewport->active_camera)
            RS_viewportSetCamera(viewport, camera);
        if (viewport->active_camera) {
            RS_cameraViewportApplyCamera(viewport);
            RS_cameraViewportUpdateShake(viewport, seconds);
        }
        RS_cameraViewportUpdateFade(viewport, seconds);

        if (viewport->is_cut || !viewport->active_camera || was_without_camera)
            viewport->movement.RS_clear();
        else
            viewport->movement.RS_setDifference(viewport->active_camera->transform.position, viewport->last_position);
    }
    if (viewport->active_camera)
        viewport->last_position = viewport->active_camera->transform.position;
}

// Sets the renderer's camera of a view to what the active camera of a viewport sees.
void RS_cameraViewportApplyCamera(CAMERAviewport *viewport)
{
    if (viewport->is_view_held) {
        if (viewport->updates_letterbox && viewport->active_camera && viewport->view_camera)
            viewport->is_letterboxed = viewport->active_camera->lens.is_letterboxed;
    } else if (viewport->active_camera && viewport->view_camera) {
        viewport->active_camera->RS_applyToView(viewport->view_camera);
        viewport->is_letterboxed = viewport->active_camera->lens.is_letterboxed;
    }
}

CAMERAviewport::CAMERAviewport()
{
    RS_cameraViewportInit(this);
}

// Turns the viewport off, which takes its cameras out without deleting them.
CAMERAviewport::~CAMERAviewport()
{
    RS_cameraViewportTurnOff(this);
}

// Gives everything in a viewport its first value.
int RS_cameraViewportInit(CAMERAviewport *viewport)
{
    viewport->active_camera = 0;
    viewport->view_camera = 0;
    viewport->cameras.RS_clear();
    viewport->is_view_held = 0;
    viewport->is_active = 1;
    RS_cameraViewportSetUpdatesLetterbox(viewport, 0);
    viewport->updates_letterbox = 0;
    viewport->is_cut = 0;
    viewport->is_letterboxed = 0;
    viewport->movement.RS_clear();
    viewport->last_position.RS_clear();
    RS_cameraViewportStopShake(viewport);
    RS_cameraViewportStopFade(viewport);
    return 1;
}

// Sets updates_letterbox of a viewport: whether is_letterboxed of its active camera still counts while is_view_held is set. UNUSED: is_on is always 0.
void RS_cameraViewportSetUpdatesLetterbox(CAMERAviewport *viewport, int is_on)
{
    viewport->updates_letterbox = is_on;
}

// Turns a viewport off: it has no cameras any more, and its view no motion blur. RS_cameraViewportUpdate does nothing with it then.
void RS_cameraViewportTurnOff(CAMERAviewport *viewport)
{
    if (viewport->view_camera)
        RS_cameraSetMotionBlur(viewport->view_camera, 0, 0);
    viewport->active_camera = 0;
    viewport->view_camera = 0;
    viewport->cameras.RS_clear();
    viewport->is_active = 0;
}

// Stops the shaking of a viewport.
void RS_cameraViewportStopShake(CAMERAviewport *viewport)
{
    viewport->RS_stopShake();
}

// Stops the fade of a viewport.
void RS_cameraViewportStopFade(CAMERAviewport *viewport)
{
    viewport->fade.out_time = 0.0f;
    viewport->fade.wait_time = 0.0f;
    viewport->fade.in_time = 0.0f;
    viewport->fade.time = 0.0f;
    viewport->fade.state = FADE_NONE;
}

// Adds a camera to a viewport.
int RS_cameraViewportAddCamera(CAMERAviewport *viewport, CAMERA *camera)
{
    viewport->cameras.RS_addLast(camera);
    return 1;
}

// Takes a camera out of a viewport.
void RS_cameraViewportRemoveCamera(CAMERAviewport *viewport, CAMERA *camera)
{
    viewport->cameras.RS_remove(camera);
    if (camera == viewport->RS_getActiveCamera())
        viewport->active_camera = 0;
}

// Picks the camera that a viewport should have now and makes it the active one.
void RS_cameraViewportChooseCamera(CAMERAviewport *viewport)
{
    CAMERA *camera = RS_cameraViewportFindBestCamera(viewport);
    if (camera != viewport->active_camera)
        RS_viewportSetCamera(viewport, camera);
}

// Whether a viewport is about to go over to another camera at once, without a blend.
int RS_cameraViewportIsAboutToCut(CAMERAviewport *viewport)
{
    CAMERA *camera = RS_cameraViewportFindBestCamera(viewport);

    if (camera != viewport->active_camera && camera && viewport->active_camera)
        return !RS_cameraViewportNeedsBlend(viewport, viewport->active_camera, camera);
    return 0;
}

// Starts to shake the picture of a viewport for half a second: SHAKE_WEAK, SHAKE_MEDIUM or SHAKE_STRONG.
void RS_cameraViewportStartShake(CAMERAviewport *viewport, int strength)
{
    viewport->shake.frequency = RS_randRange(8.0f, 12.0f);
    viewport->shake.duration = 0.5f;
    viewport->shake.time = 0.0f;
    viewport->shake.offset_x = RS_randRange(0.0f, 1023.0f);
    viewport->shake.offset_y = RS_randRange(0.0f, 1023.0f);

    switch (strength) {
    case SHAKE_WEAK:
        viewport->shake.strength = 0.3f;
        break;
    case SHAKE_STRONG:
        viewport->shake.strength = 1.0f;
        break;
    case SHAKE_MEDIUM:
    default:
        viewport->shake.strength = 0.8f;
        break;
    }
}

// Starts to let the picture go dark and come back. The times are in seconds.
void RS_cameraViewportStartFade(CAMERAviewport *viewport, float out_time, float wait_time, float in_time)
{
    viewport->fade.out_time = out_time;
    viewport->fade.wait_time = wait_time;
    viewport->fade.in_time = in_time;
    viewport->fade.time = 0.0f;
    viewport->fade.state = FADE_OUT;
}

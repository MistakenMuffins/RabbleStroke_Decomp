// The classes OBJhothTripodImperialCarryAI, OBJtripodCarry, AIMOVEtripodCarry, OBJtripodImperialCarryAI and OBJhothTripodImperialCarry.

class type_info;
#pragma implementation "OBJhothTripodImperialCarryAI"
#pragma implementation "AIMOVEtripodCarry"
#pragma implementation "OBJtripodCarry"
#pragma implementation "OBJhothTripodImperialCarry"
#pragma implementation "OBJtripodImperialCarryAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "math/vector.h"
#include "objects/object.h"

// Updates two soldiers who carry a tripod gun. They stop at the end of their path, and when nobody sees them any more, the gun that stands
// there takes their place.
void AIMOVEtripodCarry::RS_aiUpdate(float seconds)
{
    R3Object *carriers = object;
    Transform &transform = carriers->RS_changeTransform();
    Vec3 last_position = transform.position;

    AIMOVE::RS_aiUpdate(seconds);
    float distance = RS_vec3Distance(&transform.position, &last_position);
    RS_transformAimAxis(&transform, &y_vector, 1);

    if (control == 0) {
        Path *way = path;
        if (!is_slowing) {
            if (way->line.RS_getLength() - way->distance < 3.0f) {
                is_slowing = 1;
                RS_pathSetSpeedTarget(way, 0.0f, way->line.RS_getLength() - 1.0f, 1);
            }
        } else if (!has_stopped) {
            if (way->speed <= 0.1f) {
                has_stopped = 1;
                RS_modelInstanceSetTrackFrame(carriers->model_handle, 0, walk.first_frame);
                RS_modelInstanceUpdatePose(carriers->model_handle);
                RS_pathSetSpeedTarget(way, 0.0f, 0.0f, 0);
            }
        } else if (!current_game->has_no_landscape || !RS_modelInstanceGetVisibleViews(carriers->model_handle)) {
            L3Dobject *gun = RS_l3dObjectFromHandle(tripod);
            if (gun) {
                L3DpickupPart *part = gun->RS_getPickupPart();
                if (part)
                    part->is_held = 0;
            }
            RS_objectRemove(carriers);
            return;
        }
    }
    if (distance > 0.0f) {
        float camera_distance = RS_camerasGetNearestZoomedDistance(&transform.position);
        if (camera_distance > -5.0f && camera_distance < 150.0f) {
            frame = RS_remainder(frame - walk.first_frame + distance * frames_per_unit, walk.last_frame - walk.first_frame) + walk.first_frame;
            RS_modelInstanceSetTrackFrame(carriers->model_handle, 0, frame);
            RS_modelInstanceUpdatePose(carriers->model_handle);
        }
    }
    carriers->RS_applyTransform();
}

// Marks the gun that the soldiers bring as not there yet. Always returns 0.
int OBJtripodImperialCarryAI::RS_load(L3DtripodCarry *record)
{
    L3Dobject *tripod = RS_l3dObjectFromHandle(record->tripod);

    if (tripod) {
        L3DpickupPart *part = tripod->RS_getPickupPart();
        if (part)
            part->is_held = 1;
    }
    return 0;
}

int OBJhothTripodImperialCarryAI::RS_load(L3DhothTripodCarry *record)
{
    L3Dobject *tripod = RS_l3dObjectFromHandle(record->tripod);

    if (tripod) {
        L3DpickupPart *part = tripod->RS_getPickupPart();
        if (part)
            part->is_held = 1;
    }
    return 0;
}

void OBJtripodCarry::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

int OBJtripodCarry::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_tripodcarryXplo");
    return 1;
}

// Sets up the AI of two soldiers who carry a tripod gun: their animation goes as fast as they do.
void AIMOVEtripodCarry::RS_aiInit(void *record, int flags, int track_count)
{
    L3Dobject *l3d_obj = (L3Dobject *)record;

    RS_aiMoveInit(this, l3d_obj, flags, 1);
    R3Object *carriers = object;
    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common && common->vrml) {
        RS_modelInstancePrepareClip(carriers->model_handle, (AnimClip *)RS_animationFindFile(common->vrml, 0), &walk);
        RS_modelInstanceStartClip(carriers->model_handle, &walk, 0);

        Vec3 velocity;
        RS_modelInstanceGetClipVelocity(carriers->model_handle, walk.clip, &velocity, 24.0f / (walk.last_frame - walk.first_frame));
        frames_per_unit = RS_vec3Length(&velocity);
        frame = walk.first_frame;
    }
    has_stopped = 0;
    is_slowing = 0;
    tripod = 0;
    bloke_plane = -1;
}

// The bloke plane that somebody who carries a tripod gun is on, or -1.
int AIMOVEtripodCarry::RS_getBlokePlane()
{
    return bloke_plane;
}

OBJtripodImperialCarryAI *OBJtripodImperialCarryAI::RS_create(int type)
{
    return new OBJtripodImperialCarryAI(type);
}

// Sets up two soldiers of the Empire who carry a tripod gun, from the level data: they walk along their line, near the ground.
void OBJtripodImperialCarryAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DtripodCarry *record = (L3DtripodCarry *)l3d_obj;

    record->line_part.height = 0.1f;
    record->line_part.height_change = 0.0f;
    RS_aiInit(record, AI_SETS_ALL, 0);
    tripod = record->tripod;
    L3DroamingPart *part = record->RS_getRoamingPart();
    if (part)
        bloke_plane = part->bloke_plane;
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJtripodImperialCarryAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

int OBJtripodImperialCarryAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJhothTripodImperialCarryAI *OBJhothTripodImperialCarryAI::RS_create(int type)
{
    return new OBJhothTripodImperialCarryAI(type);
}

// Sets up two soldiers of the Empire who carry a tripod gun on Hoth, from the level data. Unlike the others they cannot be destroyed, at least not by what
// looks for that type.
void OBJhothTripodImperialCarryAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DhothTripodCarry *record = (L3DhothTripodCarry *)l3d_obj;

    record->line_part.height = 0.1f;
    record->line_part.height_change = 0.0f;
    RS_aiInit(record, AI_SETS_ALL, 0);
    tripod = record->tripod;
    L3DroamingPart *part = record->RS_getRoamingPart();
    if (part)
        bloke_plane = part->bloke_plane;
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJhothTripodImperialCarryAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

int OBJhothTripodImperialCarryAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

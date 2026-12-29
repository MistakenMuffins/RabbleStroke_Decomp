// The classes CAMERAzone, CAMERAzoneBox, CAMERAzoneObjectSphere, CAMERAzoneManager and CAMERAzoneTransition.

class type_info;
#pragma implementation "CAMERAzone"
#pragma implementation "CAMERAzoneBox"
#pragma implementation "CAMERAzoneObjectSphere"
#pragma implementation "CAMERAzoneManager"
#pragma implementation "CAMERAzoneTransition"

#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "level_data/level_data.h"
#include "math/path_line.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "system/array.h"
#include "system/array_code.h"

// Sets up a camera zone from the level data (an L3DcameraZone): the box, and one or two places for the camera.
void CAMERAzoneBox::RS_init(L3Dobject *new_l3d_obj)
{
    L3DcameraZone *l3d_zone = static_cast<L3DcameraZone *>(new_l3d_obj);

    RS_reset();
    l3d_obj = l3d_zone;
    RS_transformReset(&place);

    Matrix34 matrix;

    RS_mtxFromRotX(matrix, l3d_zone->rotation[0]);
    RS_mtxRotY(matrix, l3d_zone->rotation[1]);
    RS_mtxRotZ(matrix, l3d_zone->rotation[2]);
    RS_mtxTranslate(matrix, &l3d_zone->position);
    RS_transformFromMtx(&place, matrix);

    // The level data has a corner; place gets the middle of the box, and as its velocity how far the box goes from there on each axis, with its border.
    // inner_box is the same without the border.
    Vec3 size = l3d_zone->size;

    fn_8003E8E0(&size, matrix, &size);
    place.position.RS_addScaled(size, 0.5f);
    size = l3d_zone->size;
    size.u.values[0] = RS_abs(size.u.values[0]);
    size.u.values[1] = RS_abs(size.u.values[1]);
    size.u.values[2] = RS_abs(size.u.values[2]);
    place.velocity.RS_setScaled(size, static_cast<L3DcameraZone *>(l3d_obj)->border_percent * 0.01f + 0.5f);
    inner_box = place;
    inner_box.velocity.RS_setScaled(size, 0.5f);

    place_handles.RS_clear();

    int handle = l3d_zone->place;

    place_handles.RS_add(handle);

    unsigned int other_handle = (u16)l3d_zone->other_place; // its upper half does not matter here

    if (RS_l3dFromHandle(other_handle))
        place_handles.RS_add(l3d_zone->other_place);
    default_place = 0;
    l3d_target = RS_l3dFromHandle(l3d_zone->target);
    place_choice = l3d_zone->place_choice;
}

// Finds out which of its places a camera zone takes for the camera: an index of place_handles. camera_id: of the camera that is active until now.
int CAMERAzoneBox::RS_choosePlace(int camera_id, PLAYERcamera *new_camera)
{
    if (place_handles.RS_getCount() == 1 || place_choice == ZONE_PLACE_DEFAULT)
        return default_place;

    CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, camera_id);

    if (!camera)
        return default_place;

    int best = 0;

    new_camera->RS_updateController(0.0f);

    Transform target = new_camera->controller.RS_getTransform();

    switch (place_choice) {
    case ZONE_PLACE_LEAST_TURN: {
        // The one from where the way to the target differs least from the way that the camera looks now.
        float best_angle = 10000.0f;

        for (unsigned int i = 0; i < place_handles.RS_getCount(); i++) {
            L3DcameraPlace *l3d_place = static_cast<L3DcameraPlace *>(RS_l3dFromHandle((u16)RS_getPlaces()[i]));
            Transform place;
            Vec3 way;

            l3d_place->RS_getTransform(&place);
            way.RS_setDifference(target.position, place.position);
            if (RS_isNear(way, zero_vector))
                way = place.rotation[2];
            else
                RS_vec3Normalize(&way);

            float angle = RS_abs(RS_toDegrees(RS_acos(camera->transform.rotation[2].RS_dot(way))));

            if (angle < best_angle) {
                best_angle = angle;
                best = i;
            }
        }
        break;
    }
    case ZONE_PLACE_NEAREST: {
        // The one that is nearest to the camera.
        float best_distance = 1e37f;

        for (unsigned int i = 0; i < place_handles.RS_getCount(); i++) {
            L3DcameraPlace *l3d_place = static_cast<L3DcameraPlace *>(RS_l3dFromHandle((u16)RS_getPlaces()[i]));
            Transform place;

            l3d_place->RS_getTransform(&place);

            float distance = RS_distance(place.position, camera->transform.position);

            if (distance < best_distance) {
                best_distance = distance;
                best = i;
            }
        }
        break;
    }
    }
    return best;
}

// Sets up a camera zone around an object: the inner one of its two spheres has this radius, the outer one is a little larger. Its priority is higher
// than that of the zones from the level data.
void CAMERAzoneObjectSphere::RS_initAroundObject(float radius, const TAGpoint *point)
{
    RS_reset();
    center = *point;
    RS_tagPointUpdate(&center, 0.0f, 0);
    inner.RS_getCenter() = center.RS_getTransform().position;
    inner.RS_setRadius(radius);
    outer.RS_getCenter() = center.RS_getTransform().position;
    outer.RS_setRadius(radius * 1.05f);
    place_handles.RS_clear();
    RS_setPriority(1);
}

// Sets the player's camera up for a zone that stays with an object: that is the one for the AT-ATs. It gets two places beside the object, on the side
// where the camera is now: one at the height of the zone's center, and one 9.5 higher.
int CAMERAzoneObjectSphere::RS_setupCamera(int camera_id, PLAYERcamera *camera)
{
    PLAYERcamera *old_camera = dynamic_cast<PLAYERcamera *>(RS_cameraManagerFindCamera(current_camera_manager, camera_id));
    PLAYERcameraATAT *atat_camera = dynamic_cast<PLAYERcameraATAT *>(camera);

    if (old_camera)
        RS_cameraSetTransform(camera, &old_camera->transform);
    *camera->RS_getController() = center;
    RS_tagPointUpdate(&camera->controller, 0.0f, 0);
    camera->follow_mode = FOLLOW_CONTROLLER;

    Transform target = camera->controller.RS_getTransform();
    Vec3 target_place = camera->controller.RS_getTransform().position;
    Vec3 way;
    Vec3 offset;

    way.RS_setDifference(camera->transform.position, target_place);
    if (!RS_isNear(way, zero_vector)) {
        RS_vec3Normalize(&way);
        if (way.RS_dot(target.rotation[0]) > 0.0f)
            offset = x_vector;
        else
            offset = minus_x_vector;
    } else {
        offset = minus_x_vector;
    }
    offset.RS_scale(outer.RS_getRadius() * 0.5f);
    camera->controller.RS_setOffset(offset);
    RS_tagPointUpdate(&camera->controller, 0.0f, 0);
    RS_cameraSetPosition(camera, &camera->controller.RS_getTransform().position);
    atat_camera->low_controller_point = camera->controller;

    Vec3 other_offset = VEC3(4.0f, 9.5f, -0.0f);

    if (offset.u.values[0] < 0.0f)
        other_offset.u.values[0] = -other_offset.u.values[0];
    atat_camera->high_controller_point.RS_setTarget(atat_camera->controller.RS_getTarget(), -1, other_offset);
    return 1;
}

// Moves a zone's two spheres with its object, for one frame. When the object is gone, the zone is no longer enabled.
void CAMERAzoneObjectSphere::RS_moveWithObject(float seconds)
{
    RS_tagPointUpdate(&center, seconds, 0);
    if (!RS_tagPointIsValid(&center)) {
        RS_setEnabled(0);
    } else {
        inner.RS_getCenter() = center.RS_getTransform().position;
        outer.RS_getCenter() = center.RS_getTransform().position;
    }
}

// Sets up what happens between two camera zones from the level data. The two directions are level: only the heading of what they come from counts.
void CAMERAzoneTransition::RS_init(L3Dobject *new_l3d_obj)
{
    L3DcameraZoneTransition *l3d_transition = static_cast<L3DcameraZoneTransition *>(new_l3d_obj);

    from = RS_cameraZonesFindByNumber(&current_camera_manager->zones, l3d_transition->from);
    to = RS_cameraZonesFindByNumber(&current_camera_manager->zones, l3d_transition->to);
    blend_time = l3d_transition->time;
    blend_time_back = l3d_transition->time_back;

    Transform transform;
    L3Dobject *direction = RS_l3dFromHandle(l3d_transition->direction);

    if (direction) {
        RS_l3dGetTransform(&transform, direction);
        turn_direction = transform.rotation[2];
        turn_direction.u.values[1] = 0.0f;
        RS_vec3Normalize(&turn_direction);
    } else {
        turn_direction.RS_clear();
    }

    direction = RS_l3dFromHandle(l3d_transition->direction_back);
    if (direction) {
        RS_l3dGetTransform(&transform, direction);
        turn_direction_back = transform.rotation[2];
        turn_direction_back.u.values[1] = 0.0f;
        RS_vec3Normalize(&turn_direction_back);
    } else {
        turn_direction_back.RS_clear();
    }
    l3d_obj = l3d_transition;
}

// Makes the camera zones of a level from its level data, then what happens between them.
void CAMERAzoneManager::RS_createZones()
{
    L3Dobject *l3d_obj;

    zones.RS_clear();
    for (int handle = RS_l3dFindByClass(L3D_CLASS_CAMERA_ZONE, 0); (l3d_obj = RS_l3dFromHandle(handle)) != 0;
         handle = RS_l3dFindByClass(L3D_CLASS_CAMERA_ZONE, handle)) {
        CAMERAzoneBox *zone = new CAMERAzoneBox;

        zone->RS_init(l3d_obj);
        zones.RS_add(zone);
    }
    RS_createTransitions();
}

// Makes what happens between the camera zones of a level from its level data.
void CAMERAzoneManager::RS_createTransitions()
{
    L3Dobject *l3d_obj;

    transitions.RS_clear();
    for (int handle = RS_l3dFindByClass(L3D_CLASS_CAMERA_ZONE_TRANSITION, 0); (l3d_obj = RS_l3dFromHandle(handle)) != 0;
         handle = RS_l3dFindByClass(L3D_CLASS_CAMERA_ZONE_TRANSITION, handle)) {
        CAMERAzoneTransition *transition = new CAMERAzoneTransition;

        transition->RS_init(l3d_obj);
        transitions.RS_add(transition);
    }
}

// Sets the camera up for a zone of the level: where it is, whether it stays there, follows the player or goes along a line, what it looks at and
// what it sees. All of that comes from one of the zone's places, but for a zone that has a way of its own (CAMERAzone::RS_setupCamera).
void RS_cameraZonesSetupCamera(CAMERAzoneManager *zones, int zone, int camera_id, PLAYERcameraZone *camera)
{
    if (zones->zones[zone]->RS_setupCamera(camera_id, camera))
        return;

    unsigned int place_handle = (u16)zones->zones[zone]->place_handles[zones->zones[zone]->RS_choosePlace(camera_id, camera)];
    L3DcameraPlace *l3d_place = static_cast<L3DcameraPlace *>(RS_l3dFromHandle(place_handle));
    int is_on_line = 0;
    Transform place;

    RS_transformReset(&place);
    place.position = l3d_place->position;
    place.rotation[2] = l3d_place->forward;
    place.rotation[1] = l3d_place->up;
    RS_transformStraighten(&place);
    RS_cameraSetTransform(camera, &place);
    if (!l3d_place->is_fixed) {
        RS_tagPointUpdate(&camera->controller, 0.0f, 0);

        L3Dline *l3d_line = RS_l3dLineFromHandle(l3d_place->camera_line);

        if (l3d_line) {
            RS_pathLineInit(&camera->line, l3d_line);
            camera->line.RS_setLoop(0);
            camera->follow_mode = FOLLOW_LINE;
            if (l3d_place->distance != 0.0f)
                camera->follow_distance = l3d_place->distance;
            is_on_line = 1;
            camera->line_start_choice = l3d_place->line_start_choice;
        } else {
            camera->follow_mode = FOLLOW_SPRING;

            Vec3 target = camera->controller.RS_getTransform().position;
            Vec3 way;
            float distance = 0.0f;

            way.RS_setDifference(camera->transform.position, target);
            if (!RS_isNear(way, zero_vector))
                distance = RS_vec3Normalize(&way);
            if (l3d_place->distance != 0.0f) {
                Vec3 position;

                distance = l3d_place->distance;
                camera->follow_distance = distance;
                position.RS_setAlong(target, way, l3d_place->distance);
                RS_cameraSetPosition(camera, &position);
            } else {
                camera->follow_distance = distance;
            }
            if (l3d_place->keeps_direction) {
                // It starts where it sees the player with the same heading as the camera before it, but at the height and the distance that it has now.
                CAMERA *old_camera = RS_cameraManagerFindCamera(current_camera_manager, camera_id);

                if (old_camera) {
                    Vec3 forward = old_camera->transform.rotation[2];

                    if (!RS_isNear(RS_abs(forward.u.values[1]), 1.0f)) {
                        forward.u.values[1] = 0.0f;
                        RS_vec3Normalize(&forward);

                        float height = camera->transform.position.u.values[1] - target.u.values[1];

                        if (height < distance) {
                            Vec3 position;

                            forward.RS_scale(-RS_sqrt(distance * distance - height * height));
                            position.RS_setSum(target, forward);
                            position.u.values[1] += height;
                            RS_cameraSetPosition(camera, &position);
                        }
                    }
                }
            }
            camera->is_pitch_limited = 1;
            if (distance > 0.0f)
                camera->max_pitch = RS_larger(RS_abs(RS_toDegrees(fn_8003D55C(way.u.values[1]))), 45.0f);
        }
    } else {
        camera->follow_mode = FOLLOW_NOT;
        camera->is_pitch_limited = 0;
    }

    if (!is_on_line) {
        if (l3d_place->is_height_fixed) {
            TAGpoint *controller = camera->RS_getController();
            const Transform *target = 0;

            camera->is_height_fixed = 1;
            if (controller) {
                RS_tagPointUpdate(controller, 0.0f, 0);
                target = &controller->RS_getTransform();
            }
            camera->RS_fixHeight(l3d_place->height_mode, &camera->transform, target);
            if (!l3d_place->is_fixed) {
                Transform controller_transform;
                Vec3 target_place;
                Vec3 way;

                camera->RS_getControllerTransform(&controller_transform, 0);
                target_place = controller_transform.position;
                way.RS_setDifference(camera->transform.position, target_place);

                float distance = 0.0f;

                if (!RS_isNear(way, zero_vector))
                    distance = RS_vec3Normalize(&way);
                camera->follow_distance = distance;
            }
        }
        camera->moves_with_collision = 1;
    } else {
        camera->is_kept_over_ground = 0;
        camera->is_pitch_limited = 0;
        camera->is_height_fixed = 0;
        camera->moves_with_collision = 0;
    }

    // The zone's target: the object that was made from its level data or, if there is none now, the place in the level data.
    if (zones->zones[zone]->RS_getL3dTargetConst()) {
        int handle = RS_recordObjectIterFirst(zones->zones[zone]->RS_getL3dTargetConst(), 0);

        if (handle == NO_HANDLE || !RS_handleResolve(handle)) {
            L3Dobject *l3d_target = zones->zones[zone]->RS_getL3dTargetConst();

            if (l3d_target) {
                Transform transform;

                RS_l3dGetTransform(&transform, l3d_target);

                TAGpoint point;

                RS_tagPointSetTransform(&point, &transform);
                if (l3d_place->is_fixed || is_on_line)
                    camera->RS_setSecondPoint(point);
                camera->RS_setFirstPoint(point);
            }
        } else {
            TAGpoint point;

            point.RS_setTarget(handle, -1, zero_vector);
            if (l3d_place->is_fixed || is_on_line)
                camera->RS_setSecondPoint(point);
            camera->RS_setFirstPoint(point);
        }
    }

    if (is_on_line) {
        camera->line_mode = l3d_place->line_mode;
        if (camera->line_mode == FOLLOW_LINE_TWO_POINTS && !l3d_place->varies_line_distance)
            camera->follow_distance = 0.0f;
        camera->varies_line_distance = l3d_place->varies_line_distance != 0;

        // The three points of the line get their objects or places in the same way.
        L3Dobject *l3d_obj = RS_l3dFromHandle(l3d_place->line_start_object);

        if (l3d_obj) {
            TAGpoint *point = &camera->line_start_point;
            int handle = RS_recordObjectIterFirst(l3d_obj, 0);

            if (handle == NO_HANDLE || !RS_handleResolve(handle)) {
                Transform transform;

                RS_l3dGetTransform(&transform, l3d_obj);
                RS_tagPointSetTransform(point, &transform);
            } else {
                point->RS_setTarget(handle, -1, zero_vector);
            }
        }

        l3d_obj = RS_l3dFromHandle(l3d_place->line_end_object);
        if (l3d_obj) {
            TAGpoint *point = &camera->line_end_point;
            int handle = RS_recordObjectIterFirst(l3d_obj, 0);

            if (handle == NO_HANDLE || !RS_handleResolve(handle)) {
                Transform transform;

                RS_l3dGetTransform(&transform, l3d_obj);
                RS_tagPointSetTransform(point, &transform);
            } else {
                point->RS_setTarget(handle, -1, zero_vector);
            }
        }

        l3d_obj = RS_l3dFromHandle(l3d_place->line_middle_object);
        if (l3d_obj) {
            TAGpoint *point = &camera->line_middle_point;
            int handle = RS_recordObjectIterFirst(l3d_obj, 0);

            if (handle == NO_HANDLE || !RS_handleResolve(handle)) {
                Transform transform;

                RS_l3dGetTransform(&transform, l3d_obj);
                RS_tagPointSetTransform(point, &transform);
            } else {
                point->RS_setTarget(handle, -1, zero_vector);
            }
        }
    }

    if (l3d_place->has_max_distance_factor) {
        camera->player_flags |= PLAYER_CAMERA_UPDATES_DISTANCE_FACTOR;
        camera->RS_setMaxDistanceFactor(l3d_place->max_distance_factor);
    } else {
        camera->player_flags &= ~PLAYER_CAMERA_UPDATES_DISTANCE_FACTOR;
    }
    if (l3d_place->has_no_blend) {
        camera->blend.has_blend_out_time = 1;
        camera->blend.blend_time = 0.0f;
        camera->blend.blend_out_time = 0.0f;
    } else if (l3d_place->blend_time != -1.0f) {
        camera->blend.blend_time = l3d_place->blend_time;
        camera->blend.blend_out_time = l3d_place->blend_time;
    }
    if (l3d_place->fov > 0.0f)
        camera->lens.fov = l3d_place->fov;
    if (l3d_place->has_near_distance)
        camera->lens.near_distance = l3d_place->near_distance;
    if (l3d_place->has_angle_limits) {
        camera->has_angle_limits = 1;
        camera->low_angles.u.values[0] = l3d_place->low_angle;
        camera->high_angles.u.values[0] = l3d_place->high_angle;
    }
    if (!l3d_place->turns_to_target)
        camera->turns_to_target = 0;

    Vec3 offset = l3d_place->target_offset;

    if (!RS_isNear(offset, zero_vector)) {
        camera->RS_getTarget()->RS_setWorldOffset(offset);
        camera->controller.RS_setWorldOffset(offset);
    }
    camera->lens.is_letterboxed = l3d_place->is_letterboxed != 0;
    if (l3d_place->is_letterboxed)
        camera->RS_setPriority(10); // higher than the first priority of any other camera
}

// Whether two camera zones have the same place for the camera. Only the default place of each counts, not RS_choosePlace.
int RS_cameraZonesSharePlace(const CAMERAzoneManager *zones, int zone, int other_zone)
{
    if (!zones->zones[zone]->place_handles.RS_getCount() || !zones->zones[other_zone]->place_handles.RS_getCount())
        return 0;

    int place = zones->zones[zone]->RS_getPlaces()[zones->zones[zone]->default_place];

    return place == zones->zones[other_zone]->RS_getPlaces()[zones->zones[other_zone]->default_place];
}

// Runs the script of a camera zone, if it has one, when the player comes in.
void RS_cameraZonesRunScript(CAMERAzoneManager *zones, int zone)
{
    if (zone != -1 && zones->zones[zone]->RS_getL3dObjectConst()
        && static_cast<L3DcameraZone *>(zones->zones[zone]->RS_getL3dObjectConst())->script) {
        RS_scriptRun(RS_l3dGetAddress(static_cast<L3DcameraZone *>(zones->zones[zone]->RS_getL3dObjectConst())->script,
                                      zones->zones[zone]->RS_getL3dObjectConst()),
                     1, zones->zones[zone]->RS_getL3dObjectConst(), zones->zones[zone]->RS_getL3dObjectConst());
    }
}

void CAMERAzone::RS_initAroundObject(float radius, const TAGpoint *point)
{
}

// The level data that a camera zone was made from: none, for zones that do not come from there.
L3Dobject *CAMERAzone::RS_getL3dObject()
{
    return 0;
}

// The level data that a camera zone was made from: none, for zones that do not come from there.
L3Dobject *CAMERAzone::RS_getL3dObjectConst() const
{
    return 0;
}

// The level data of what the zone's camera shows besides the player: none, for zones that do not come from the level data.
L3Dobject *CAMERAzone::RS_getL3dTarget()
{
    return 0;
}

// The level data of what the zone's camera shows besides the player: none, for zones that do not come from the level data.
L3Dobject *CAMERAzone::RS_getL3dTargetConst() const
{
    return 0;
}

int CAMERAzone::RS_isEnabled()
{
    return is_enabled;
}

void CAMERAzone::RS_setEnabled(int new_is_enabled)
{
    is_enabled = new_is_enabled;
}

int CAMERAzone::RS_getPriority()
{
    return priority;
}

void CAMERAzone::RS_setPriority(int new_priority)
{
    priority = new_priority;
}

int CAMERAzone::RS_setupCamera(int camera_id, PLAYERcamera *camera)
{
    return 0;
}

int CAMERAzoneObjectSphere::RS_choosePlace(int, PLAYERcamera *)
{
    return default_place;
}

void CAMERAzone::RS_update(float seconds)
{
}

void CAMERAzoneBox::RS_initAroundObject(float radius, const TAGpoint *point)
{
}

// The level data that a camera zone was made from.
L3Dobject *CAMERAzoneBox::RS_getL3dObject()
{
    return l3d_obj;
}

// The level data that a camera zone was made from.
L3Dobject *CAMERAzoneBox::RS_getL3dObjectConst() const
{
    return l3d_obj;
}

// The level data of what the zone's camera shows besides the player, or 0.
L3Dobject *CAMERAzoneBox::RS_getL3dTarget()
{
    return l3d_target;
}

// The level data of what the zone's camera shows besides the player, or 0.
L3Dobject *CAMERAzoneBox::RS_getL3dTargetConst() const
{
    return l3d_target;
}

void CAMERAzoneObjectSphere::RS_init(L3Dobject *l3d_obj)
{
}

// The level data that the transition between two camera zones was made from.
L3Dobject *CAMERAzoneTransition::RS_getL3dObject()
{
    return l3d_obj;
}

// The level data that the transition between two camera zones was made from.
const L3Dobject *CAMERAzoneTransition::RS_getL3dObjectConst() const
{
    return l3d_obj;
}

CAMERAzone::~CAMERAzone()
{
}

// Sets the fields that all camera zones have to their first values.
void CAMERAzone::RS_init(L3Dobject *l3d_obj)
{
    RS_reset();
}

// Makes a camera for a zone from the level data.
PLAYERcamera *CAMERAzoneBox::RS_createCamera()
{
    return PLAYERcameraZone::RS_create();
}

// Whether a camera zone from the level data is enabled: that can depend on what has happened in the level.
int CAMERAzoneBox::RS_isEnabled()
{
    if (!RS_getL3dObject())
        return 0;
    return RS_l3dCanCreate(RS_getL3dObject());
}

// Whether a place is in a box, which must be enabled, or close to it: on each side up to twice border_percent of the box's size away.
int CAMERAzoneBox::RS_isPointNear(const Vec3 *place)
{
    if (!RS_isEnabled())
        return 0;
    return RS_areaContainsPoint(place, l3d_obj, static_cast<L3DcameraZone *>(l3d_obj)->border_percent * 0.02f + 1.0f);
}

// Whether a place is in a box, which must be enabled.
int CAMERAzoneBox::RS_containsPoint(const Vec3 *place)
{
    if (!RS_isEnabled())
        return 0;
    return RS_areaContainsPoint(place, l3d_obj, 1.0f);
}

CAMERAzoneObjectSphere::CAMERAzoneObjectSphere()
{
    is_enabled = 0;
}

CAMERAzoneObjectSphere::~CAMERAzoneObjectSphere()
{
}

// Whether a place is in the outer one of the two spheres of a zone, which must be enabled.
int CAMERAzoneObjectSphere::RS_isPointNear(const Vec3 *place)
{
    if (!RS_isEnabled())
        return 0;
    return RS_pointInSphere(place, &outer);
}

// Whether a place is in the inner one of the two spheres of a zone, which must be enabled.
int CAMERAzoneObjectSphere::RS_containsPoint(const Vec3 *place)
{
    if (!RS_isEnabled())
        return 0;
    return RS_pointInSphere(place, &inner);
}

// Makes a camera for a zone that stays with an object: the one for the AT-ATs.
PLAYERcamera *CAMERAzoneObjectSphere::RS_createCamera()
{
    return PLAYERcameraATAT::RS_create();
}

// The work of a zone around an object, for one frame: its spheres go with the object.
void CAMERAzoneObjectSphere::RS_update(float seconds)
{
    RS_moveWithObject(seconds);
}

// Sets the fields back to what they are in a new transition.
CAMERAzoneTransition::~CAMERAzoneTransition()
{
    from = -1;
    to = -1;
    blend_time = 0.0f;
    blend_time_back = 0.0f;
}

// Whether the camera goes along the line of a transition from its end to its beginning on the way from one camera zone to another, by the level data;
// -1 if the transition is not for these two.
int RS_cameraZoneTransitionStartsAtLineEnd(CAMERAzoneTransition *transition, int first, int second)
{
    if (first == transition->from && second == transition->to)
        return static_cast<L3DcameraZoneTransition *>(transition->RS_getL3dObject())->starts_at_line_end;
    if (second == transition->from && first == transition->to)
        return static_cast<L3DcameraZoneTransition *>(transition->RS_getL3dObject())->starts_at_line_end_back;
    return -1;
}

CAMERAzoneManager::CAMERAzoneManager() : zones(0), transitions(0)
{
}

CAMERAzoneManager::~CAMERAzoneManager()
{
}

// Deletes all camera zones and the transitions between them.
void CAMERAzoneManager::RS_freeZones()
{
    for (int i = 0; i < zones.RS_getCount(); i++) {
        if (zones[i]) {
            delete zones[i];
            zones[i] = 0;
        }
    }
    zones.RS_clear();
    RS_freeTransitions();
}

// Deletes the transitions between the camera zones.
void CAMERAzoneManager::RS_freeTransitions()
{
    for (int i = 0; i < transitions.RS_getCount(); i++) {
        if (transitions[i]) {
            delete transitions[i];
            transitions[i] = 0;
        }
    }
    transitions.RS_clear();
}

// Lists the indexes of the camera zones that a place is in or close to, and returns how many there are.
int RS_cameraZonesFindNear(const CAMERAzoneManager *zones, const Vec3 *place, Array<int> *result)
{
    result->RS_clear();

    unsigned int count = zones->zones.RS_getCount();
    if (!count)
        return 0;

    for (int i = 0; i < count; i++) {
        if (zones->zones[i]->RS_isPointNear(place))
            result->RS_add(i);
    }
    return result->RS_getCount();
}

// Lists the indexes of the camera zones that a place is in, and returns how many there are.
int RS_cameraZonesFindContaining(const CAMERAzoneManager *zones, const Vec3 *place, Array<int> *result)
{
    result->RS_clear();

    unsigned int count = zones->zones.RS_getCount();
    if (!count)
        return 0;

    for (int i = 0; i < count; i++) {
        if (zones->zones[i]->RS_containsPoint(place))
            result->RS_add(i);
    }
    return result->RS_getCount();
}

// Finds a camera zone by the number in its level data: its index, or -1. All zones must come from the level data, those around an object have none.
int RS_cameraZonesFindByNumber(const CAMERAzoneManager *zones, int number)
{
    for (int i = 0; i < zones->zones.RS_getCount(); i++) {
        if (zones->zones[i]->RS_getL3dObject()->number == number)
            return i;
    }
    return -1;
}

// How long the blend from one camera zone to another takes, in seconds; -1 if no transition is for these two. index gets that of the transition, or -1.
float RS_cameraZonesGetBlendTime(const CAMERAzoneManager *zones, int from, int to, int *index)
{
    for (int i = 0; i < zones->transitions.RS_getCount(); i++) {
        float time = zones->transitions[i]->RS_getTime(from, to);

        if (time != -1.0f) {
            *index = i;
            return time;
        }
    }
    *index = -1;
    return -1.0f;
}

// Gives the direction that is set for the way from one camera zone to another. Returns whether a transition is for these two; if it has no direction,
// result gets 0.
int RS_cameraZonesGetTurnDirection(const CAMERAzoneManager *zones, int from, int to, Vec3 *result)
{
    for (int i = 0; i < zones->transitions.RS_getCount(); i++) {
        const Vec3 *const &direction = zones->transitions[i]->RS_getDirection(from, to);
        if (direction) {
            *result = *direction;
            return 1;
        }
    }
    return 0;
}

// Makes a camera for one of the camera zones. UNUSED: last_zone, the one that the player was in before.
PLAYERcamera *RS_cameraZonesCreateCamera(const CAMERAzoneManager *zones, int last_zone, int zone)
{
    return zones->zones[zone]->RS_createCamera();
}

// The work of the camera zones, for one frame.
void RS_cameraZonesUpdate(CAMERAzoneManager *zones, float seconds)
{
    if (RS_isNearZero(seconds))
        return;

    for (int i = 0; i < zones->zones.RS_getCount(); i++)
        zones->zones[i]->RS_update(seconds);
}

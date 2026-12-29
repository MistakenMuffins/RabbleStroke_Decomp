// The classes PLAYERcamera, PLAYERcameraFollow, PLAYERcameraFollowClose, PLAYERcameraFollowFar, PLAYERcameraCockpit and more.

class type_info;
#pragma implementation "PLAYERcamera"
#pragma implementation "PLAYERcameraFollow"
#pragma implementation "PLAYERcameraFollowClose"
#pragma implementation "PLAYERcameraFollowFar"
#pragma implementation "PLAYERcameraCockpit"
#pragma implementation "PLAYERcameraTarget"
#pragma implementation "PLAYERcameraZone"
#pragma implementation "PLAYERcameraFollowActor"
#pragma implementation "PLAYERcameraFollowActorStart"
#pragma implementation "PLAYERcameraATAT"
#pragma implementation "PLAYERcameraChase"
#pragma implementation "PLAYERcameraCable"
#pragma implementation "PLAYERcameraBomb"
#pragma implementation "PLAYERcameraTurnback"
#pragma implementation "PLAYERcameraAiming"
#pragma implementation "PLAYERcameraStart"

#include "ai/homing.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/player_camera.h"
#include "collision/clsn.h"
#include "hud/hud.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player_craft/cockpit.h"
#include "system/pad.h"

void PLAYERcamera::RS_reset()
{
    CAMERAfollow::RS_reset();
    RS_resetPlayerFlags();
    RS_setPriority(RS_getDefaultPriority());
    turn_part = 0.075f;
    offset_centering = 0.0f;
    RS_setUsesFirstPoint(0);
    RS_setUsesSecondPoint(0);
    RS_setMinDistanceFactor(1.0f);
    RS_setMaxDistanceFactor(2.0f);
    RS_setDistanceFactorRise(1.0f);
    RS_setDistanceFactorFall(0.5f);
    turn_direction.RS_clear();
}

// Which part of its roll the camera turns in this frame (CAMERA::RS_lookAtSmoothly): turn_part in 1 / 30 of a second. From 70 degrees on that gets
// more, most from 160 on.
float PLAYERcamera::RS_getTurnPart(float angle, float seconds)
{
    // The offset of such a target is moved to the middle by offset_centering. While it is, that decides and not the angle.
    if (RS_getTarget() && RS_getTarget()->flags & TAG_CENTERS_OFFSET && offset_centering != 0.0f) {
        float frames = seconds * 30.0f;

        return RS_lerp(turn_part, 1.0f, RS_minPlain(offset_centering * frames, 1.0f));
    }

    float frames = seconds * 30.0f;
    float result = turn_part * frames;

    angle = RS_abs(angle);
    if (angle >= 70.0f)
        result = RS_lerp(turn_part, 1.0f, RS_clamp((angle - 70.0f) * (1.0f / 90.0f), 0.0f, 1.0f)) * frames;
    return RS_minPlain(result, 1.0f);
}

// Works out distance_factor for a player on foot, for one frame: it changes slowly between two values, by how far the camera is turned away from the
// direction that he aims in (his aim_turner), or from ahead if there is none.
void PLAYERcamera::RS_updateDistanceFactor(float frame_time)
{
    WObject *object = RS_handleResolve(player_handle);

    if (!object)
        return;

    PLAYERactor *player = dynamic_cast<PLAYERactor *>(object);
    Matrix34 matrix;

    Mtx43ToMtxScaled(player->RS_getTransform(), matrix);

    Vec3 way = *player->RS_getSmoothAimDirection();

    if (!RS_isNear(way, zero_vector))
        fn_8003E8E0(&way, matrix, &way);
    else
        way = player->RS_getTransform()->rotation[2];
    if (RS_isNear(RS_abs(way.u.values[1]), 1.0f))
        return;

    way.u.values[1] = 0.0f;
    RS_vec3Normalize(&way);

    float wanted = 1.0f;
    float value = distance_factor;
    float high = RS_getMaxDistanceFactor();
    float low = RS_getMinDistanceFactor();

    if (!RS_isNear(RS_abs(transform.rotation[2].u.values[1]), 1.0f)) {
        Vec3 direction = transform.rotation[2];

        direction.u.values[1] = 0.0f;
        RS_vec3Normalize(&direction);

        float angle = RS_abs(RS_toDegrees(RS_acos(direction.RS_dot(way))));

        if (angle >= 10.0f) {
            angle -= 10.0f;
            wanted = RS_lerp(low, high, RS_clamp((angle - 10.0f) * 0.01f, 0.0f, 1.0f));
        }
    }
    if (wanted < value) {
        value -= RS_getDistanceFactorFall() * frame_time;
        if (value < wanted)
            value = wanted;
    } else if (wanted > value) {
        value += RS_getDistanceFactorRise() * frame_time;
        if (value > wanted)
            value = wanted;
    }
    distance_factor = value;
}

// Moves the camera, for one frame. While the special shot at the player's start is on, it only turns.
void PLAYERcamera::RS_update(float seconds)
{
    if (RS_getFirstPoint())
        RS_tagPointUpdate(RS_getFirstPoint(), seconds, 0);
    if (RS_getSecondPoint())
        RS_tagPointUpdate(RS_getSecondPoint(), seconds, 0);
    if (player_flags & PLAYER_CAMERA_UPDATES_DISTANCE_FACTOR)
        RS_updateDistanceFactor(seconds);

    WObject *object = RS_handleResolve(player_handle);

    if (object) {
        PLAYER *player = dynamic_cast<PLAYER *>(object);

        if (player && RS_playerStateGet(&player->player_state) == PLAYER_IN_SHOT && player->shot_state == PLAYER_SHOT_START) {
            CAMERAtrack::RS_update(seconds);
            return;
        }
    }
    CAMERAfollow::RS_update(seconds);
}

CAMERA *PLAYERcameraFollow::RS_clone()
{
    PLAYERcameraFollow *copy = new PLAYERcameraFollow(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

PLAYERcameraFollow::PLAYERcameraFollow()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_FOLLOW;
    player_handle = -1;
}

PLAYERcameraFollow::~PLAYERcameraFollow()
{
}

PLAYERcameraFollowClose::PLAYERcameraFollowClose()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_FOLLOW_CLOSE;
    player_handle = -1;
}

PLAYERcameraFollowClose *PLAYERcameraFollowClose::RS_create()
{
    PLAYERcameraFollowClose *camera = new PLAYERcameraFollowClose;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraFollowClose::RS_clone()
{
    PLAYERcameraFollowClose *copy = new PLAYERcameraFollowClose(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void PLAYERcameraFollowClose::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_CHASE;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_WITH_TARGET;
    smooth_turn_mode = 3;
    turn_rate = 0.8f;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
}

PLAYERcameraFollowFar::PLAYERcameraFollowFar()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_FOLLOW_FAR;
    player_handle = -1;
}

PLAYERcameraFollowFar *PLAYERcameraFollowFar::RS_create()
{
    PLAYERcameraFollowFar *camera = new PLAYERcameraFollowFar;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraFollowFar::RS_clone()
{
    PLAYERcameraFollowFar *copy = new PLAYERcameraFollowFar(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

CAMERA *PLAYERcameraCockpit::RS_clone()
{
    PLAYERcameraCockpit *copy = new PLAYERcameraCockpit(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// Moves the camera in the cockpit, for one frame: it sways as PLAYERcockpit::RS_getViewOffset says, unless the player is in something that walks.
void PLAYERcameraCockpit::RS_update(float seconds)
{
    R3Object *object = RS_handleToObject(player_handle);

    if (object) {
        PLAYERcraft *player = dynamic_cast<PLAYERcraft *>(object);

        if (player && player->cockpit && !player->RS_getConfig()->walks) {
            Vec3 offset;

            player->cockpit->RS_getViewOffset(&offset);
            RS_moveController(offset);
        }
    }
    PLAYERcamera::RS_update(seconds);
}

PLAYERcameraTarget *PLAYERcameraTarget::RS_create()
{
    PLAYERcameraTarget *camera = new PLAYERcameraTarget;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraTarget::RS_clone()
{
    PLAYERcameraTarget *copy = new PLAYERcameraTarget(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

PLAYERcameraZone::PLAYERcameraZone()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_ZONE;
    player_handle = -1;
}

PLAYERcameraZone *PLAYERcameraZone::RS_create()
{
    PLAYERcameraZone *camera = new PLAYERcameraZone;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraZone::RS_clone()
{
    PLAYERcameraZone *copy = new PLAYERcameraZone(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// Makes what finds out where the camera ends up when it runs into something, unless it has one: a ball with a radius of 0.2. It only runs into the
// ground, trees and water, not into objects.
void PLAYERcameraZone::RS_resetCollisionHandler()
{
    if (RS_getCollisionHandlerConst())
        return;

    CLSNhandler *handler = new CLSNhandler(1);
    ClsnShape ball;

    handler->flags = RAY_TILES | RAY_WATER;
    handler->shape.RS_setAtPlace(zero_vector, 0.2f);
    ball.RS_setAtPlace(zero_vector, 0.2f);
    handler->shapes.RS_add(ball);
    RS_setCollisionHandler(handler);
}

void PLAYERcameraZone::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_NOT;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_TO_PLACE;
    RS_setRemovesRoll(1);
    RS_setPriority(RS_getDefaultPriority());
    spring_stiffness = usual_spring_stiffness * 3.0f;
    blend.blend_time = 3.0f;
    blend.move_mode = BLEND_MOVE_STRAIGHT;
    is_time_smoothed = 1;
    blend.turn_mode = BLEND_TURN_TO_TARGET;
    blend.blend_out_time = 5.0f;
    max_pitch = 30.0f;
    is_pitch_limited = 1;
    RS_setZone(-1);
    blend.field_80 = 1;
    blend.uses_velocity = 1;
    free_pitch = 10.0f;
    free_heading = 2.0f;
}

// Where the target of the camera is. If the camera has a second point, the target is moved around the camera towards the middle between both, up to
// 10 degrees.
void PLAYERcameraZone::RS_getTargetTransform(Transform *result)
{
    CAMERAtrack::RS_getTargetTransform(result);
    if (!turns_to_target || !RS_getSecondPoint())
        return;

    Transform middle = RS_getSecondPoint()->transform;
    Vec3 way;
    Vec3 middle_way;

    way.RS_setDifference(result->position, transform.position);
    middle.position.RS_setLerp(middle.position, result->position, 0.5f);
    middle_way.RS_setDifference(middle.position, transform.position);
    if (RS_isNear(way, zero_vector) || RS_isNear(middle_way, zero_vector) || RS_isNear(way, middle_way))
        return;

    Vec3 direction = way;
    Vec3 middle_direction = middle_way;

    RS_vec3Normalize(&direction);
    RS_vec3Normalize(&middle_direction);

    float angle = RS_toDegrees(RS_acos(direction.RS_dot(middle_direction)));

    if (RS_abs(angle) > 90.0f) {
        float rest = 180.0f - RS_abs(angle);

        angle = angle >= 0.0f ? rest : -rest;
        if (RS_abs(angle) > 90.0f)
            return;
    }
    if (RS_abs(angle) > 10.0f)
        angle = angle < 0.0f ? -10.0f : 10.0f;

    Vec3 axis;
    Quaternion turn;

    RS_vec3Cross(&axis, &direction, &middle_direction);
    RS_quatFromAxisDeg(&turn, &axis, angle);
    RS_vec3RotateByQuat(&way, &way, &turn);
    result->position.RS_setSum(way, transform.position);
}

// How fast the camera moves now, per second. If it has a first point, it also goes around its target, until that is in front of the point; the further away
// it is from there, the faster. Heights don't count for this.
void PLAYERcameraZone::RS_followTarget(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way)
{
    CAMERAfollow::RS_followTarget(seconds, transform, old_target, target, way);
    if (!follow_mode || RS_isNearZero(seconds) || is_blend_from || !RS_getFirstPoint())
        return;

    Transform point = RS_getFirstPoint()->RS_getTransform();
    Vec3 target_way;
    Vec3 point_way;

    target_way.RS_setDifference(target->position, transform->position);
    point_way.RS_setDifference(point.position, transform->position);
    target_way.u.values[1] = 0.0f;
    point_way.u.values[1] = 0.0f;
    if (RS_isNear(target_way, zero_vector) || RS_isNear(point_way, zero_vector))
        return;
    RS_vec3Normalize(&target_way);
    RS_vec3Normalize(&point_way);

    float angle = RS_toDegrees(RS_acos(target_way.RS_dot(point_way)));

    if (RS_abs(angle) <= 10.0f)
        return;

    Vec3 from_point;

    from_point.RS_setDifference(target->position, point.position);

    Vec3 flat_from_point = from_point;

    flat_from_point.u.values[1] = 0.0f;
    if (RS_isNear(flat_from_point, zero_vector))
        return;

    Vec3 wanted_direction = flat_from_point;

    RS_vec3Normalize(&wanted_direction);

    Vec3 from_target;

    from_target.RS_setDifference(transform->position, target->position);

    Vec3 flat_from_target = from_target;

    flat_from_target.u.values[1] = 0.0f;
    if (RS_isNear(flat_from_target, zero_vector))
        return;

    Vec3 direction = flat_from_target;
    RS_vec3Normalize(&direction);

    RS_acos(wanted_direction.RS_dot(direction)); // UNUSED: nothing looks at the result
    float size = RS_abs(angle);

    Matrix34 to_target;
    Vec3 local_direction;
    Vec3 place;
    Vec3 move;

    Mtx43ToMtxScaled(target, to_target);
    RS_mtxInverse(to_target, to_target);
    fn_8003E8E0(&local_direction, to_target, &wanted_direction);
    RS_orbitAroundAxis(seconds, transform, target, &local_direction, &y_vector, RS_abs(size), &place);

    move.RS_setDifference(place, transform->position);

    float part = RS_clamp((RS_abs(size) - 10.0f) * 0.1f, 0.0f, 1.0f);

    move.RS_scale(1.0f / seconds * part);
    way->RS_add(move);
}

// The camera becomes the active one. It starts the player's special shot if it has one, and turns him into the direction that is set for the way from
// the last zone to this one.
void PLAYERcameraZone::RS_onActivated(CAMERA *previous)
{
    if (lens.is_letterboxed) {
        WObject *object = RS_handleResolve(player_handle);

        if (!object)
            return;

        PLAYER *player = dynamic_cast<PLAYER *>(object);

        if (!player)
            return;
        player->RS_startCameraShot(PLAYER_SHOT_CUTSCENE, -1, 0.0f, 0);
    }
    if (!RS_getDirection())
        return;

    WObject *object = RS_handleResolve(player_handle);

    if (!object)
        return;

    PLAYER *player = dynamic_cast<PLAYER *>(object);

    if (!player)
        return;

    Transform place = *player->RS_getTransform();
    Vec3 &forward = place.rotation[2];
    float cosine = forward.RS_dot(*RS_getDirection());

    if (cosine > -0.999999f) {
        if (cosine < 0.999999f) {
            Quaternion turn;
            Vec3 axis;

            RS_vec3Cross(&axis, &place.rotation[2], RS_getDirection());
            // twice the cosine of half of the angle
            cosine = RS_sqrt((cosine + 1.0f) * 2.0f);
            float factor = 1.0f / cosine;
            turn.x = axis.u.values[0] * factor;
            turn.y = axis.u.values[1] * factor;
            turn.z = axis.u.values[2] * factor;
            turn.w = cosine * 0.5f;
            RS_transformRotate(&place, &turn);
            RS_vec3RotateByQuat(&place.velocity, &place.velocity, &turn);
        }
    } else { // exactly the other way
        place.rotation[0].RS_setNegative(place.rotation[0]);
        place.velocity.RS_setNegative(place.velocity);
    }
    place.rotation[2] = *RS_getDirection();
    RS_transformStraightenAroundClean(&place, 2);
    player->RS_setRotationFromTransform(&place);
    player->RS_setVelocity(place.velocity);
}

// Makes what finds out where the camera ends up when it runs into something, unless it has one: a ball with a radius of 0.2. It only runs into the
// landscape and objects of the type GRP_CAM_COLLIDES.
void PLAYERcameraFollowActor::RS_resetCollisionHandler()
{
    if (RS_getCollisionHandlerConst())
        return;

    CLSNhandler *handler = new CLSNhandler(1);
    ClsnShape ball;

    handler->flags = RAY_USUAL;
    handler->RS_addHitType(GRP_CAM_COLLIDES);
    handler->shape.RS_setAtPlace(zero_vector, 0.2f);
    ball.RS_setAtPlace(zero_vector, 0.2f);
    handler->shapes.RS_add(ball);
    RS_setCollisionHandler(handler);
    crumbs.radius = 0.2f;
    moves_with_collision = 1;
}

CAMERA *PLAYERcameraFollowActor::RS_clone()
{
    PLAYERcameraFollowActor *copy = new PLAYERcameraFollowActor(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void PLAYERcameraFollowActor::RS_reset()
{
    RS_resetFollow();
    turns_to_target = 1;
    turn_mode = TRACK_TURN_TO_PLACE;
    RS_setPriority(RS_getDefaultPriority());
    spring_stiffness = usual_spring_stiffness * 2.0f;
    is_pitch_limited = 1;
    RS_setRemovesRoll(1);
    RS_setMinDistanceFactor(1.0f);
    RS_setMaxDistanceFactor(2.0f);
    RS_setDistanceFactorRise(1.0f);
    RS_setDistanceFactorFall(0.5f);
    blend.turn_mode = BLEND_TURN_TO_TARGET;
    free_pitch = 10.0f;
    free_heading = 2.0f;
    blend.field_80 = 1;
    blend.uses_velocity = 1;
    checks_target_sight = 1;
    orbits_oncoming_target = 1;
}

// Where the controller of the camera was before, but lower by the player's distance from the ground if there is any below him. If the camera keeps to a
// height, so does this place.
void PLAYERcameraFollowActor::RS_getOldControllerTransform(Transform *result)
{
    CAMERAfollow::RS_getOldControllerTransform(result);

    WObject *object = RS_handleResolve(player_handle);

    if (object) {
        PLAYERactor *player = dynamic_cast<PLAYERactor *>(object);

        if (player->RS_getGround()->is_found)
            result->position.u.values[1] -= player->RS_getGround()->last_smooth_distance;
        if (is_height_fixed)
            result->position.u.values[1] = RS_getFixedHeight(&transform, result);
    }
}

// Where the camera of a player on foot is: the place that the camera would have otherwise, or as far on the way there from its controller as there is room.
void PLAYERcameraFollowActor::RS_getIdealTransform(const Transform *source, Transform *result)
{
    CAMERAfollow::RS_getIdealTransform(source, result);
    if (!RS_getController())
        return;

    Transform start;

    RS_getControllerTransform(&start, 0);

    Transform reached = *result;

    RS_moveWithCollision(0.0f, &start, result, &reached);
    *result = reached;
}

PLAYERcameraFollowActor::PLAYERcameraFollowActor()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_FOLLOW;
    player_handle = -1;
}

CAMERA *PLAYERcameraFollowActorStart::RS_clone()
{
    PLAYERcameraFollowActorStart *copy = new PLAYERcameraFollowActorStart(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// The same as for other cameras of a player on foot, but then it goes around him by 135 degrees, so that it shows him from the
// front at an angle.
void PLAYERcameraFollowActorStart::RS_getIdealTransform(const Transform *source, Transform *result)
{
    PLAYERcameraFollowActor::RS_getIdealTransform(source, result);
    if (!RS_getController())
        return;

    Transform start;

    RS_getControllerTransform(&start, 0);

    Vec3 way;
    Vec3 turned_way;

    way.RS_setDifference(result->position, start.position);
    RS_rotateAroundAxisDeg(turned_way, way, y_vector, 135.0f);
    result->position.RS_setSum(start.position, turned_way);

    Transform reached = *result;

    RS_moveWithCollision(0.0f, &start, result, &reached);
    *result = reached;
}

// The camera that shows a player on foot when he starts: it ends once it is behind him, or earlier if he presses A or B.
// BUG: the way isn't made 1 long, so this is no real angle. It is 0 as soon as the camera is 1 or more behind him, however far it is to the side.
void PLAYERcameraFollowActorStart::RS_update(float seconds)
{
    Transform place; // UNUSED: nothing reads it

    PLAYERcamera::RS_update(seconds);
    RS_getControllerTransform(&place, 0);

    WObject *object = RS_handleResolve(player_handle);

    if (object) {
        PLAYER *player = dynamic_cast<PLAYER *>(object);
        Vec3 way;

        way.RS_setDifference(player->RS_getTransform()->position, transform.position);

        int is_pressed = player->RS_getInput()->RS_isPadPressed(PAD_BUTTON_A | PAD_BUTTON_B);
        float angle = RS_toDegrees(RS_acos(way.RS_dot(player->RS_getTransform()->rotation[2])));

        if (angle < 20.0f || (is_pressed && angle < 45.0f)) {
            RS_playerStateSet(&player->player_state, PLAYER_PLAYS);
            RS_setPriority(0);
        }
    }
}

PLAYERcameraATAT::~PLAYERcameraATAT()
{
}

CAMERA *PLAYERcameraATAT::RS_clone()
{
    PLAYERcameraATAT *copy = new PLAYERcameraATAT(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void PLAYERcameraATAT::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_CONTROLLER;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_TO_PLACE;
    RS_setRemovesRoll(1);
    RS_setPriority(RS_getDefaultPriority());
    spring_stiffness = usual_spring_stiffness * 3.0f;
    blend.move_mode = BLEND_MOVE_STRAIGHT;
    blend.turn_mode = BLEND_TURN_TO_TARGET;
    blend.blend_time = 3.0f;
    max_pitch = 30.0f;
    is_time_smoothed = 1;
    is_pitch_limited = 1;
    is_kept_over_ground = 1;
    blend.field_80 = 1;
    blend.uses_velocity = 1;
}

// The camera on a player on foot at an AT-AT: it goes from its first place to its second one as he gets from the height of the one to that of the other,
// but by at most 10 per second. What it looks at goes up by 2 on the way, too.
void PLAYERcameraATAT::RS_update(float seconds)
{
    RS_tagPointUpdate(&low_controller_point, seconds, 0);
    RS_tagPointUpdate(&high_controller_point, seconds, 0);

    Vec3 first = low_controller_point.RS_getTransform().position;
    Vec3 second = high_controller_point.RS_getTransform().position;
    WObject *object = RS_handleResolve(player_handle);

    if (object) {
        PLAYERactor *player = dynamic_cast<PLAYERactor *>(object);
        Vec3 player_place = player->RS_getTransform()->position;
        float height = RS_clamp((player_place.u.values[1] - first.u.values[1]) / (second.u.values[1] - first.u.values[1]), 0.0f, 1.0f);
        Vec3 wanted;
        Matrix34 to_followed;

        float part = (3.0f - 2.0f * height) * height * height; // starts and ends slowly
        wanted.RS_setLerp(first, second, part);
        RS_tagPointUpdate(&controller, 0.0f, 0);
        Mtx43ToMtxScaled(&controller.base_transform, to_followed);
        RS_mtxInverse(to_followed, to_followed);

        Vec3 offset = controller.offset.position;
        Vec3 new_offset;
        Vec3 way;

        PSMTXMultVec(&new_offset, to_followed, &wanted);
        way.RS_setDifference(new_offset, offset);
        if (!RS_isNear(way, zero_vector)) {
            float length = RS_vec3Normalize(&way);
            float most = seconds * 10.0f;

            if (length > most)
                new_offset.RS_setAlong(offset, way, most);
        }
        controller.RS_setOffset(new_offset);

        Vec3 target_offset = RS_getTarget()->usual_offset.position;

        target_offset.u.values[1] += 2.0f * part;
        RS_getTarget()->RS_setOffset(target_offset);
        PLAYERcamera::RS_update(seconds);
    }
}

PLAYERcameraChase::PLAYERcameraChase()
{
    is_ready = 0;
    type = CAMERA_TYPE_CHASE;
    camera_kind = PLAYER_CAMERA_CHASE;
    player_handle = -1;
}

PLAYERcameraChase::~PLAYERcameraChase()
{
}

PLAYERcameraChase *PLAYERcameraChase::RS_create()
{
    PLAYERcameraChase *camera = new PLAYERcameraChase;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraChase::RS_clone()
{
    PLAYERcameraChase *copy = new PLAYERcameraChase(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// Moves the camera, for one frame: it stays behind the player, the farther back the farther the object behind him is.
void PLAYERcameraChase::RS_update(float seconds)
{
    if (!is_blend_from) {
        RS_tagPointUpdate(&chase_point, seconds, 0);
        if (!RS_tagPointIsValid(&chase_point))
            RS_setPriority(0);

        Vec3 offset;
        Vec3 way;

        way.RS_setDifference(chase_point.RS_getTransform().position, controller.base_transform.position);

        float distance;

        if (RS_isNear(way, zero_vector))
            distance = 0.0f;
        else
            distance = RS_vec3Length(&way);

        offset.RS_set(0.0f, 10.0f, -20.0f - distance);
        controller.RS_setOffset(offset);
    }
    PLAYERcamera::RS_update(seconds);
}

PLAYERcameraCable::PLAYERcameraCable()
{
    is_ready = 0;
    type = CAMERA_TYPE_CHASE;
    camera_kind = PLAYER_CAMERA_CABLE;
    player_handle = -1;
}

PLAYERcameraCable::~PLAYERcameraCable()
{
}

PLAYERcameraCable *PLAYERcameraCable::RS_create()
{
    PLAYERcameraCable *camera = new PLAYERcameraCable;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraCable::RS_clone()
{
    PLAYERcameraCable *copy = new PLAYERcameraCable(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// Moves the camera, for one frame: it is on the other side of the player's craft than what the tow cable is attached to, a bit higher, and looks at the
// middle between that and the craft.
void PLAYERcameraCable::RS_update(float seconds)
{
    if (is_blend_from || !RS_getPriority()) {
        RS_tagPointUpdate(&cable_point, seconds, 0);
        RS_cameraSetVelocity(this, &zero_vector);
        full_follow_speed = 0.0f;
        follow_speed = 0.0f;
        return;
    }

    WObject *object = RS_handleResolve(player_handle);
    PLAYER *player;

    if (!object)
        player = 0;
    else
        player = dynamic_cast<PLAYER *>(object);

    if (!RS_tagPointIsValid(&controller))
        return;

    float size = 7.3125f;
    float back = -3.0f;
    Vec3 hook;
    Matrix34 matrix;
    Vec3 place;

    back *= size;
    hook.RS_set(0.0f, size, back);
    Mtx43ToMtxScaled(player->RS_getTransform(), matrix);
    PSMTXMultVec(&place, matrix, &hook);
    RS_tagPointUpdate(&cable_point, seconds, 0);
    if (!RS_tagPointIsValid(&cable_point)) {
        RS_setPriority(0);
        return;
    }

    Vec3 target = cable_point.RS_getTransform().position;
    Vec3 way;

    way.RS_setDifference(place, target);

    Vec3 direction = way;

    direction.u.values[1] = 0.0f;
    RS_vec3Normalize(&direction);
    direction.RS_scale(size * 10.0f);
    way.RS_add(direction);
    place.RS_setSum(target, way);
    place.u.values[1] += size;

    Matrix34 target_matrix;
    Matrix34 inverse;

    Mtx43ToMtxScaled(&cable_point.RS_getTransform(), target_matrix);
    RS_mtxInverse(inverse, target_matrix);
    PSMTXMultVec(&place, inverse, &place);
    RS_setControllerOffset(&place);
    PSMTXMultVec(&place, inverse, &player->RS_getTransform()->position);
    place.RS_scale(0.5f);
    RS_setTargetOffset(&place);
    PLAYERcamera::RS_update(seconds);
}

PLAYERcameraBomb::PLAYERcameraBomb()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_BOMB;
    player_handle = -1;
}

PLAYERcameraBomb *PLAYERcameraBomb::RS_create()
{
    PLAYERcameraBomb *camera = new PLAYERcameraBomb;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraBomb::RS_clone()
{
    PLAYERcameraBomb *copy = new PLAYERcameraBomb(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void PLAYERcameraBomb::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_CHASE;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
    flags |= CAMERA_REMOVE_AFTER_USE;
    blend.blend_time = 0.5f;
}

PLAYERcameraTurnback::PLAYERcameraTurnback()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_TURNBACK;
    player_handle = -1;
}

PLAYERcameraTurnback *PLAYERcameraTurnback::RS_create()
{
    PLAYERcameraTurnback *camera = new PLAYERcameraTurnback;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraTurnback::RS_clone()
{
    PLAYERcameraTurnback *copy = new PLAYERcameraTurnback(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void PLAYERcameraTurnback::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_NOT;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
    lens.is_letterboxed = 1;
    flags |= CAMERA_REMOVE_AFTER_USE;
    blend.blend_time = 0.0f;
    RS_setRemovesRoll(1);
    full_follow_speed = 20.0f;
    follow_speed = 20.0f;
}

PLAYERcameraAiming::PLAYERcameraAiming()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_AIMING;
    player_handle = -1;
}

PLAYERcameraAiming *PLAYERcameraAiming::RS_create()
{
    PLAYERcameraAiming *camera = new PLAYERcameraAiming;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraAiming::RS_clone()
{
    PLAYERcameraAiming *copy = new PLAYERcameraAiming(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

PLAYERcameraStart::PLAYERcameraStart()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_START;
    player_handle = -1;
}

PLAYERcameraStart *PLAYERcameraStart::RS_create()
{
    PLAYERcameraStart *camera = new PLAYERcameraStart;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcameraStart::RS_clone()
{
    PLAYERcameraStart *copy = new PLAYERcameraStart(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void PLAYERcameraStart::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_CONTROLLER;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 0;
    lens.is_letterboxed = 0;
    flags |= CAMERA_REMOVE_AFTER_USE;
    blend.blend_time = 0.0f;
    RS_setRemovesRoll(1);
    full_follow_speed = 0.0f;
    follow_speed = 0.0f;
    is_kept_over_ground = 1;
}

// The camera that shows the player when he starts: it ends once he has flown past it, or earlier if he presses A or B after half a second.
void PLAYERcameraStart::RS_update(float seconds)
{
    Transform place; // UNUSED: nothing reads it

    RS_updateController(seconds);
    RS_getControllerTransform(&place, 0);

    WObject *object = RS_handleResolve(player_handle);

    if (!object)
        return;

    PLAYER *player = dynamic_cast<PLAYER *>(object);
    Vec3 way;

    way.RS_setDifference(player->RS_getTransform()->position, transform.position);

    int is_pressed = player->RS_getInput()->RS_isPadPressed(PAD_BUTTON_A | PAD_BUTTON_B);

    if (player->RS_getPlayTime() < 0.5f)
        is_pressed = 0;
    if (way.RS_dot(player->RS_getTransform()->rotation[2]) >= 0.0f || is_pressed) {
        RS_playerStateSet(&player->player_state, PLAYER_PLAYS);
        RS_setPriority(0);
        if (is_pressed) {
            blend.blend_out_time = 0.0f;
            blend.has_blend_out_time = 1;
            RS_radarsSkipDelay(&radars_switch, player->player);
        }
    }
    PLAYERcamera::RS_update(seconds);
}

int PLAYERcamera::RS_getDefaultPriority()
{
    return 2;
}

// Whether a player's camera is of this kind (PLAYER_CAMERA_COCKPIT and so on).
int PLAYERcamera::RS_isKind(int kind)
{
    return camera_kind == kind;
}

void PLAYERcamera::RS_resetPlayerFlags()
{
    player_flags = PLAYER_CAMERA_SETS_OFFSET_CENTERING | PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
        | PLAYER_CAMERA_SETS_TARGET_OFFSET | PLAYER_CAMERA_SETS_TARGET_ANGLES;
}

void PLAYERcamera::RS_setUsesFirstPoint(int value)
{
    uses_first_point = value;
}

void PLAYERcamera::RS_setUsesSecondPoint(int value)
{
    uses_second_point = value;
}

float PLAYERcamera::RS_getMinDistanceFactor()
{
    return min_distance_factor;
}

void PLAYERcamera::RS_setMinDistanceFactor(float value)
{
    min_distance_factor = value;
}

float PLAYERcamera::RS_getMaxDistanceFactor()
{
    return max_distance_factor;
}

void PLAYERcamera::RS_setMaxDistanceFactor(float value)
{
    max_distance_factor = value;
}

float PLAYERcamera::RS_getDistanceFactorRise()
{
    return distance_factor_rise;
}

void PLAYERcamera::RS_setDistanceFactorRise(float value)
{
    distance_factor_rise = value;
}

float PLAYERcamera::RS_getDistanceFactorFall()
{
    return distance_factor_fall;
}

void PLAYERcamera::RS_setDistanceFactorFall(float value)
{
    distance_factor_fall = value;
}

int PLAYERcameraFollow::RS_getDefaultPriority()
{
    return 2;
}

void PLAYERcameraFollow::RS_resetPlayerFlags()
{
    player_flags = PLAYER_CAMERA_SETS_OFFSET_CENTERING | PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
        | PLAYER_CAMERA_SETS_TARGET_OFFSET;
}

int PLAYERcameraFollowClose::RS_getDefaultPriority()
{
    return 2;
}

int PLAYERcameraFollowFar::RS_getDefaultPriority()
{
    return 2;
}

int PLAYERcameraCockpit::RS_getDefaultPriority()
{
    return 6;
}

void PLAYERcameraCockpit::RS_resetPlayerFlags()
{
    player_flags = PLAYER_CAMERA_SETS_TARGET_ANGLES;
}

int PLAYERcameraTarget::RS_getDefaultPriority()
{
    return 6;
}

void PLAYERcameraTarget::RS_resetPlayerFlags()
{
    player_flags = 0;
}

int PLAYERcameraZone::RS_getDefaultPriority()
{
    return 4;
}

void PLAYERcameraZone::RS_resetPlayerFlags()
{
    player_flags = 0;
}

int PLAYERcameraZone::RS_getZone()
{
    return zone;
}

void PLAYERcameraZone::RS_setZone(int value)
{
    zone = value;
}

int PLAYERcameraFollowActor::RS_getDefaultPriority()
{
    return 2;
}

int PLAYERcameraFollowActorStart::RS_getDefaultPriority()
{
    return 8;
}

int PLAYERcameraATAT::RS_getDefaultPriority()
{
    return 4;
}

void PLAYERcameraATAT::RS_resetPlayerFlags()
{
    player_flags = 0;
}

int PLAYERcameraChase::RS_getDefaultPriority()
{
    return 4;
}

void PLAYERcameraChase::RS_resetPlayerFlags()
{
    player_flags = PLAYER_CAMERA_SETS_OFFSET_CENTERING | PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET
        | PLAYER_CAMERA_SETS_TARGET_OFFSET;
}

int PLAYERcameraCable::RS_getDefaultPriority()
{
    return 6;
}

void PLAYERcameraCable::RS_resetPlayerFlags()
{
    player_flags = PLAYER_CAMERA_SETS_DISTANCE | PLAYER_CAMERA_SETS_SPEED | PLAYER_CAMERA_SETS_OFFSET | PLAYER_CAMERA_SETS_TARGET_OFFSET;
}

int PLAYERcameraBomb::RS_getDefaultPriority()
{
    return 4;
}

int PLAYERcameraTurnback::RS_getDefaultPriority()
{
    return 8;
}

int PLAYERcameraAiming::RS_getDefaultPriority()
{
    return 6;
}

int PLAYERcameraStart::RS_getDefaultPriority()
{
    return 8;
}

PLAYERcamera *PLAYERcamera::RS_create()
{
    PLAYERcamera *camera = new PLAYERcamera;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *PLAYERcamera::RS_clone()
{
    PLAYERcamera *copy = new PLAYERcamera(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// A blend to the camera or away from it starts. While it blends to this one, the camera has the speed that it needs at once.
void PLAYERcamera::RS_onBlendStart(CAMERAblend *blend)
{
    CAMERAfollow::RS_onBlendStart(blend);
    if (blend->to_id == id)
        has_instant_speed = 1;
    else
        has_instant_speed = 0;
}

// A blend to the camera or away from it ends.
void PLAYERcamera::RS_onBlendEnd(CAMERAblend *blend)
{
    CAMERAfollow::RS_onBlendEnd(blend);
    has_instant_speed = 0;
}

// Sets offset_centering of the camera and of the two points that it follows and looks at.
void PLAYERcamera::RS_setOffsetCentering(float centering)
{
    if (player_flags & PLAYER_CAMERA_SETS_OFFSET_CENTERING) {
        TAGpoint *point = RS_getController();

        if (point)
            point->offset_centering = centering;
        if (RS_getTarget())
            RS_getTarget()->offset_centering = centering;
        offset_centering = centering;
    }
}

// Sets how far away the camera is from what it follows.
void PLAYERcamera::RS_setDistance(float distance)
{
    if (player_flags & PLAYER_CAMERA_SETS_DISTANCE)
        follow_distance = distance;
}

// Sets how fast the camera follows, as a part of full_follow_speed.
void PLAYERcamera::RS_setSpeedFactor(float factor)
{
    if (player_flags & PLAYER_CAMERA_SETS_SPEED)
        follow_speed = full_follow_speed * factor;
}

// Sets how far the camera's controller is away from what it follows.
void PLAYERcamera::RS_setControllerOffset(const Vec3 *offset)
{
    if ((player_flags & PLAYER_CAMERA_SETS_OFFSET) && offset) {
        TAGpoint *point = RS_getController();

        if (point) {
            point->RS_setOffset(*offset);
            point->RS_setLastOffset(*offset);
        }
    }
}

// Sets how far the point that the camera looks at is away from what it follows.
void PLAYERcamera::RS_setTargetOffset(const Vec3 *offset)
{
    if ((player_flags & PLAYER_CAMERA_SETS_TARGET_OFFSET) && offset && RS_getTarget()) {
        RS_getTarget()->RS_setOffset(*offset);
        RS_getTarget()->RS_setLastOffset(*offset);
    }
}

// Sets by which angles the camera looks past its target.
void PLAYERcamera::RS_setTargetAngles(const Vec3 *angles)
{
    if ((player_flags & PLAYER_CAMERA_SETS_TARGET_ANGLES) && angles && RS_getTarget())
        RS_getTarget()->RS_setAngles(*angles);
}

// Sets how much the camera sees, in degrees. 0 or less changes nothing.
void PLAYERcamera::RS_setFov(float new_fov)
{
    if ((player_flags & PLAYER_CAMERA_SETS_FOV) && new_fov > 0.0f)
        lens.fov = new_fov;
}

PLAYERcameraFollow *PLAYERcameraFollow::RS_create()
{
    PLAYERcameraFollow *camera = new PLAYERcameraFollow;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

// The same as PLAYERcameraFollow::RS_resetFollow, written out.
void PLAYERcameraFollow::RS_reset()
{
    PLAYERcamera::RS_reset();
    follow_mode = FOLLOW_CHASE;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
    blend.blend_time = 1.0f;
}

void PLAYERcameraFollowFar::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_CHASE;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
}

PLAYERcameraCockpit *PLAYERcameraCockpit::RS_create()
{
    PLAYERcameraCockpit *camera = new PLAYERcameraCockpit;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

void PLAYERcameraCockpit::RS_reset()
{
    PLAYERcamera::RS_reset();
    lens.fov = default_cockpit_fov;
    follow_mode = FOLLOW_CONTROLLER;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_WITH_TARGET;
    flags |= CAMERA_REMOVE_AFTER_USE;
    RS_setPriority(RS_getDefaultPriority());
    lens.is_shaken = 0;
    blend.blend_time = 0.0f;
    blend.has_blend_out_time = 1;
    blend.blend_out_time = 0.0f;
}

// There are no blends to this camera and away from it: the picture changes at once.
void PLAYERcameraCockpit::RS_resetBlendTimes()
{
    blend.blend_time = 0.0f;
    blend.has_blend_out_time = 1;
    blend.blend_out_time = 0.0f;
}

void PLAYERcameraTarget::RS_reset()
{
    PLAYERcamera::RS_reset();
    lens.fov = default_cockpit_fov;
    follow_mode = FOLLOW_CONTROLLER;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_WITH_TARGET;
    RS_setPriority(RS_getDefaultPriority());
    blend.blend_time = 0.0f;
}

// Where the camera belongs: on its line if it follows one, else where it is.
void PLAYERcameraZone::RS_getIdealTransform(const Transform *source, Transform *result)
{
    if (follow_mode == FOLLOW_LINE)
        CAMERAfollow::RS_getIdealTransform(source, result);
    else
        *result = transform;
}

// The same as PLAYERcamera::RS_onBlendStart.
void PLAYERcameraZone::RS_onBlendStart(CAMERAblend *blend)
{
    CAMERAfollow::RS_onBlendStart(blend);
    if (blend->to_id == id)
        has_instant_speed = 1;
    else
        has_instant_speed = 0;
}

// Ends the player's special shot, if there is one, when another camera takes over from this one.
void PLAYERcameraZone::RS_onDeactivated(CAMERA *)
{
    if (lens.is_letterboxed) {
        WObject *object = RS_handleResolve(player_handle);
        if (object) {
            PLAYER *player = dynamic_cast<PLAYER *>(object);
            if (player)
                player->RS_endCameraShot();
        }
    }
}

PLAYERcameraFollowActor::~PLAYERcameraFollowActor()
{
}

void PLAYERcameraFollowActor::RS_getTargetTransform(Transform *result)
{
    CAMERAtrack::RS_getTargetTransform(result);

    WObject *object = RS_handleResolve(player_handle);

    if (object)
        dynamic_cast<PLAYERactor *>(object); // UNUSED: nothing is done with the player
}

// Where the controller of the camera is. If the camera keeps to a height, so does this place.
void PLAYERcameraFollowActor::RS_getControllerTransform(Transform *result, int unk_r5)
{
    CAMERAfollow::RS_getControllerTransform(result, unk_r5);

    WObject *object = RS_handleResolve(player_handle);

    if (object) {
        PLAYERactor *player = dynamic_cast<PLAYERactor *>(object); // UNUSED: nothing is done with the player

        if (is_height_fixed)
            result->position.u.values[1] = RS_getFixedHeight(&transform, result);
    }
}

PLAYERcameraFollowActorStart *PLAYERcameraFollowActorStart::RS_create()
{
    PLAYERcameraFollowActorStart *camera = new PLAYERcameraFollowActorStart;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

PLAYERcameraFollowActorStart::PLAYERcameraFollowActorStart()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_START;
    player_handle = -1;
}

void PLAYERcameraFollowActorStart::RS_reset()
{
    PLAYERcameraFollowActor::RS_reset();
    flags |= CAMERA_REMOVE_AFTER_USE;
    orbits_oncoming_target = 1;
}

// Goes around its target until it is in the direction orbit_direction from there.
void PLAYERcameraFollowActorStart::RS_orbitOncomingTarget(float seconds, const Transform *transform, const Transform *target, Vec3 *place)
{
    if (orbits_oncoming_target)
        RS_orbitAroundAxis(seconds, transform, target, &orbit_direction, &y_vector, 120.0f, place);
}

PLAYERcameraATAT *PLAYERcameraATAT::RS_create()
{
    PLAYERcameraATAT *camera = new PLAYERcameraATAT;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

PLAYERcameraATAT::PLAYERcameraATAT()
{
    is_ready = 0;
    type = CAMERA_TYPE_PLAYER;
    camera_kind = PLAYER_CAMERA_ZONE;
    player_handle = -1;
}

void PLAYERcameraChase::RS_reset()
{
    PLAYERcamera::RS_reset();
    follow_mode = FOLLOW_CHASE;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
    flags |= CAMERA_REMOVE_AFTER_USE;
}

void PLAYERcameraCable::RS_reset()
{
    PLAYERcamera::RS_reset();
    follow_mode = FOLLOW_CHASE;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_SLOWLY;
    RS_setPriority(RS_getDefaultPriority());
    is_time_smoothed = 1;
    flags |= CAMERA_REMOVE_AFTER_USE;
    RS_setRemovesRoll(1);
}

// Moves the camera, for one frame: it goes straight on with its velocity, and turns to its target.
void PLAYERcameraTurnback::RS_update(float seconds)
{
    Vec3 position;

    position.RS_setAlong(transform.position, transform.velocity, seconds);
    RS_cameraSetPosition(this, &position);
    PLAYERcamera::RS_update(seconds);
}

void PLAYERcameraAiming::RS_reset()
{
    RS_resetFollow();
    follow_mode = FOLLOW_CONTROLLER;
    turns_to_target = 1;
    turn_mode = TRACK_TURN_WITH_TARGET;
    RS_setPriority(RS_getDefaultPriority());
    flags |= CAMERA_REMOVE_AFTER_USE;
    blend.blend_time = 0.0f;
}

// Sets what a player does. If it is something else than before, what he did until now goes to last_state.
void RS_playerStateSet(PlayerStates *states, int new_state)
{
    if (new_state != states->state)
        states->last_state = states->state;
    states->state = new_state;
}

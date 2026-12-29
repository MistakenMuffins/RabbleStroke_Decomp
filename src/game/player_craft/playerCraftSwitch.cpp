#include "ai/homing.h"
#include "animation/curve.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/player.h"

// How far one place is turned from another, in radians.
inline float RS_angleBetween(const Transform *from, const Transform *to)
{
    Matrix34 from_matrix;
    Matrix34 to_matrix;
    Quaternion from_rotation;
    Quaternion to_rotation;

    Mtx43ToMtxScaled(from, from_matrix);
    Mtx43ToMtxScaled(to, to_matrix);
    RS_quatFromMtx(&from_rotation, from_matrix);
    RS_quatFromMtx(&to_rotation, to_matrix);
    return RS_abs(RS_acos(from_rotation.RS_dot(to_rotation)));
}

// He has got into another craft: it starts to fly from this place on, and the camera that showed the change is no longer needed.
void PLAYERcraft::RS_startFromCraftSwitch(int handle, const Transform *target)
{
    if (RS_playerStateGet(&player_state) == PLAYER_TAKES_OFF)
        return;
    craft_switch.object_handle = handle;
    craft_switch.transform = *target;
    craft_switch.RS_setStartSpeed(RS_getTransform()->speed);
    craft_switch.start_position = RS_getTransform()->position;
    craft_switch.start_rotation = *RS_getRotation();
    craft_switch.rotation = *RS_getRotation();
    craft_switch.RS_setTime(0.0f);
    craft_switch.RS_setTurnSpeed(RS_angleBetween(RS_getTransform(), target) / RS_getCraftConfig()->craft_switch_time);

    PLAYERcamera *start_camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[RS_getCameraManager()->viewport_index], PLAYER_CAMERA_START));

    if (start_camera)
        RS_cameraRemove(start_camera);
    RS_playerStateSet(&player_state, PLAYER_TAKES_OFF);
    RS_setVelocityAndSpeed(zero_vector, 0.0f);

    CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, player_manager->RS_getInfo(player)->craft_switch_camera);

    if (camera) {
        Transform place;

        dynamic_cast<CAMERAtrack *>(camera)->RS_getTarget()->RS_setTarget(RS_getObject()->handle, -1, zero_vector);
        camera->RS_getIdealTransform(0, &place);
        RS_cameraTakeRotation(camera, &place);
        camera->RS_setEnabled(1);
        RS_cameraManagerAddCameraToViewport(current_camera_manager, RS_getCameraManager()->viewport_index, camera);
        RS_cameraViewportChooseCamera(current_camera_manager->viewports[RS_getCameraManager()->viewport_index]);
        RS_getCameraManager()->RS_updateActiveCameras();
    }
    player_manager->RS_getInfo(player)->craft_switch_camera = -1;
    if (wings) {
        wings->RS_setWingsClosed();
        wings->RS_openWings();
    }
}

// He changes to another craft: his own begins to fly there, and a camera shows it. If he can walk he only waits.
void PLAYERcraft::RS_startCraftSwitch(int handle, const Transform *target)
{
    if (RS_playerStateGet(&player_state) != PLAYER_PLAYS)
        return;
    RS_prepareCraftSwitch();

    WObject *object = RS_handleResolve(handle);

    if (object) {
        const Vec3 &up = object->transform.rotation[1];
        Vec3 place;

        // As high above the other craft as he is now.
        place.RS_setBehind(target->position, up, target->position.RS_dot(up));
        place.RS_addScaled(up, RS_getTransform()->position.RS_dot(up));
        RS_setPosition(place);
    }
    craft_switch.object_handle = handle;
    craft_switch.transform = *target;
    craft_switch.RS_setStartSpeed(RS_getTransform()->speed);
    craft_switch.start_position = RS_getTransform()->position;
    craft_switch.start_rotation = *RS_getRotation();
    craft_switch.RS_setTime(0.0f);
    craft_switch.RS_setTurnSpeed(RS_angleBetween(RS_getTransform(), target) / RS_getCraftConfig()->craft_switch_time);
    if (RS_getConfig()->walks) {
        RS_playerStateSet(&player_state, PLAYER_WAITS);
        RS_setVelocityAndSpeed(zero_vector, 0.0f);
    } else {
        RS_playerStateSet(&player_state, PLAYER_CHANGES_CRAFT);

        Vec3 offset;

        offset.RS_set(RS_getObject()->RS_getSphere()->radius * 2.0f, RS_getObject()->RS_getSphere()->radius * 2.0f, 0.0f);

        PLAYERcamera *camera = RS_getCameraManager()->RS_createShotCamera(handle, &offset, &zero_vector);

        camera->camera_kind = PLAYER_CAMERA_CRAFT_SWITCH;
        camera->RS_getTarget()->RS_setTarget(RS_getObject()->handle, -1, zero_vector);
        camera->turns_to_target = 1;
        camera->follow_mode = FOLLOW_CONTROLLER;
    }
}

// He changes to another craft, for one frame: his own flies to the place where the other one is, and turns like it. When it is there he waits
// for it; if the other one is gone, he goes on playing.
void PLAYERcraft::RS_updateCraftSwitch(float seconds)
{
    WObject *object = craft_switch.RS_getObject();

    player_flags |= PLAYER_FLAG_NO_TURN | PLAYER_FLAG_STAYS | PLAYER_FLAG_KEEPS_SPEED;
    player_flags |= PLAYER_FLAG_KEEPS_LEVEL;
    if (!object) {
        RS_finishCraftSwitch();
        return;
    }

    Matrix34 matrix;
    Quaternion rotation;

    Mtx43ToMtxScaled(&craft_switch.transform, matrix);
    RS_quatFromMtx(&rotation, matrix);

    Quaternion &aligned = aligned_rotation;

    aligned = *RS_getRotation();

    float angle = RS_abs(RS_toDegrees(RS_acos(RS_getRotation()->RS_dot(rotation))));

    if (craft_switch.RS_isOver(RS_getCraftConfig()->craft_switch_time + 0.5f)) {
        RS_waitForCraftSwitch();
        return;
    }
    craft_switch.RS_addTime(seconds);

    float part = RS_responseCurve(7, craft_switch.RS_getPart(RS_getCraftConfig()->craft_switch_time), 0.0f, 1.0f, 0);
    Vec3 velocity;

    velocity.RS_setLerp(craft_switch.start_position, craft_switch.transform.position, part);
    velocity.RS_setDifference(velocity, RS_getTransform()->position);
    velocity.RS_scale(1.0f / seconds);
    RS_setVelocity(velocity);
    if (angle >= 1.0f)
        RS_quatSlerp(&craft_switch.rotation, &craft_switch.start_rotation, &rotation, part);
}

// While he waits (PLAYER_WAITS), for one frame: moves the craft to the place in craft_switch at once, by giving it the velocity that takes it
// there. If it is there already it stands still.
void PLAYERcraft::RS_updateCraftSwitchWait(float seconds)
{
    Vec3 velocity;

    velocity.RS_setDifference(craft_switch.transform.position, RS_getTransform()->position);
    if (!RS_isZero(velocity)) {
        velocity.RS_scale(1.0f / seconds);
        RS_setVelocity(velocity);
        RS_moveByVelocity(1, seconds);
    } else {
        RS_setVelocityAndSpeed(zero_vector, 0.0f);
        last_way.RS_clear();
    }
}

// He leaves a craft, for one frame: his own rises along the up axis of the object in craft_switch, faster and faster for three seconds, up to its
// lowest speed. After that, or if that object is gone, he is back in the game. This is what he does in PLAYER_TAKES_OFF.
void PLAYERcraft::RS_updateTakeoff(float seconds)
{
    WObject *object = craft_switch.RS_getObject();

    player_flags |= PLAYER_FLAG_NO_TURN | PLAYER_FLAG_STAYS | PLAYER_FLAG_KEEPS_SPEED;
    player_flags |= PLAYER_FLAG_MUST_LEVEL;
    if (!object) {
        RS_finishCraftSwitch();
        return;
    }

    PlayerCraftSwitch &change = craft_switch;

    change.RS_addTime(seconds);

    float part = change.time / 3.0f;

    if (part > 1.0f) {
        RS_finishCraftSwitch();
        return;
    }

    Vec3 velocity = object->transform.rotation[1];

    part = RS_clamp(part, 0.0f, 1.0f);

    float speed = RS_getConfig()->min_speed * part;

    velocity.RS_scaleBy(speed);
    RS_setVelocityAndSpeed(velocity, speed);
}

// Closes the wings of his craft when a camera shot begins.
void PLAYERcraft::RS_prepareCraftSwitch()
{
    PLAYER::RS_prepareCraftSwitch();
    if (wings)
        wings->RS_closeWings();
}

// The craft stands still and waits. Keeps the camera that the player has, for later.
void PLAYERcraft::RS_waitForCraftSwitch()
{
    PLAYER::RS_waitForCraftSwitch();

    CAMERA *camera = RS_getCameraManager()->RS_getActiveCamera();

    if (camera) {
        CAMERA *copy = camera->RS_clone();

        player_manager->RS_getInfo(player)->craft_switch_camera = copy->id;
    }
}

// Sets the place that he flies to when he changes to another craft (craft_switch).
void PLAYERcraft::RS_setCraftSwitchPlace(const Transform *transform)
{
    craft_switch.transform = *transform;
}

void PLAYERcraft::RS_finishCraftSwitch()
{
    PLAYER::RS_finishCraftSwitch();
}

// The class PLAYERcameraManager.

#define Transform ST

class type_info;
#pragma implementation "PLAYERcameraManager"

#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "camera/camera_input.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player_craft/cockpit.h"
#include "tiles/tile_map.h"

// Copies everything of a camera of the player.
PLAYERcamera &PLAYERcamera::operator=(const PLAYERcamera &other)
{
    CAMERAfollow::operator=(other);
    player_flags = other.player_flags;
    camera_kind = other.camera_kind;
    player_handle = other.player_handle;
    turn_part = other.turn_part;
    offset_centering = other.offset_centering;
    first_point = other.first_point;
    second_point = other.second_point;
    uses_first_point = other.uses_first_point;
    uses_second_point = other.uses_second_point;
    min_distance_factor = other.min_distance_factor;
    max_distance_factor = other.max_distance_factor;
    distance_factor_rise = other.distance_factor_rise;
    distance_factor_fall = other.distance_factor_fall;
    turn_direction = other.turn_direction;
    return *this;
}

// Connects the camera manager to a player and gives its fields their first values.
void PLAYERcameraManager::RS_init(PLAYER *player)
{
    object_handle = player->RS_getObject()->handle;
    RS_setPlayer(player);
    input = player->RS_getInput();
    finder = 0;

    PLAYERcraft *craft = dynamic_cast<PLAYERcraft *>(player);
    if (craft)
        cockpit = craft->cockpit;
    else
        cockpit = 0;

    viewport_index = player->player;
    can_chase = 0;
    RS_setZoomEffectOn(0);
    offset_centering = 0.0f;
    RS_setFollowOffset(&zero_vector, 0.0f);
    active_camera = -1;
    follow_camera = -1;
    chase_camera = -1;
    last_active_kind = PLAYER_CAMERA_FOLLOW;
    active_kind = PLAYER_CAMERA_NONE;
    follow_kind = PLAYER_CAMERA_NONE;
    last_follow_kind = PLAYER_CAMERA_NONE;
    RS_removeCameras();
    RS_initZones();
    RS_setDistance(player->RS_getConfig()->cam_dist);
    RS_setFov(-1.0f);
    was_in_cockpit = 0;
    if (craft && !craft->RS_getConfig()->walks)
        RS_createTargetFinder();
}

// The player's cameras start anew: with one of the kind that he used last, if that one followed him (RS_startCamera). uses_start_camera: with the one for
// the start of a level as well, which he also gets if that was the active one.
void PLAYERcameraManager::RS_restart(int uses_start_camera)
{
    RS_reset();
    RS_setDistance(RS_getPlayer()->RS_getConfig()->cam_dist);
    RS_setFov(-1.0f);
    RS_setFollowOffset(&zero_vector, 0.0f);
    active_camera = -1;
    follow_camera = -1;
    last_active_kind = active_kind;
    last_follow_kind = follow_kind;
    active_kind = PLAYER_CAMERA_NONE;
    follow_kind = PLAYER_CAMERA_NONE;
    RS_removeCameras();
    RS_startCamera(PLAYER_CAMERA_NONE, 0.0f, uses_start_camera || last_active_kind == PLAYER_CAMERA_START);
    RS_updateZones(0.0f);
}

// Makes what looks for objects behind the player for the chase camera. How it does that is in the settings of the craft.
void PLAYERcameraManager::RS_createTargetFinder()
{
    finder = new CameraTargetFinder(RS_getPlayer());
    RS_getFinder()->inner_distance = RS_getPlayer()->RS_getCraftConfig()->inner_chase_dist;
    RS_getFinder()->outer_distance = RS_getPlayer()->RS_getCraftConfig()->outer_chase_dist;
    RS_getFinder()->inner_angle = RS_getPlayer()->RS_getCraftConfig()->inner_chase_angle;
    RS_getFinder()->outer_angle = RS_getPlayer()->RS_getCraftConfig()->outer_chase_angle;
    RS_getFinder()->delay = RS_getPlayer()->RS_getCraftConfig()->chase_delay;
    RS_getFinder()->min_time = RS_getPlayer()->RS_getCraftConfig()->chase_min_time;
    can_chase = 1;
    chase_camera = -1;
}

// Sets up the points that the camera that follows the player belongs to and looks at: 10 units behind him and 1 unit ahead of him.
void PLAYERcameraManager::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 0.0f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 1.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// The same for the camera that follows him closely.
void PLAYERcameraManager::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 0.0f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 1.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// The same for the camera that follows him from far away.
void PLAYERcameraManager::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 0.0f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 1.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Sets up the parts that the camera in the cockpit follows: both are the place of the player.
void PLAYERcameraManager::RS_initCockpitCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 0.0f, 0.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 0.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Sets up the camera of a zone: the parts that it follows, and the zone. BUG: without a camera it goes on with the null pointer and sets that up like
// the camera in the cockpit (PLAYERcameraManager::RS_initCockpitCamera). PLAYERcameraManager::RS_createZoneCamera, which calls it, always has one.
void PLAYERcameraManager::RS_initZoneCamera(PLAYERcameraZone *camera)
{
    if (camera) {
        RS_initFollowCamera(camera);
    } else {
        static Vec3 camera_offset = VEC3(0.0f, 0.0f, 0.0f);
        static Vec3 target_offset = VEC3(0.0f, 0.0f, 0.0f);

        TAGpoint controller;

        controller.RS_setTarget(object_handle, -1, camera_offset);
        camera->RS_setController(controller);
        camera->follow_distance = 0.0f;

        controller.RS_setTarget(object_handle, -1, target_offset);
        camera->RS_setTarget(controller);
    }
    camera->RS_setZone(zone);
    RS_cameraZonesSetupCamera(&current_camera_manager->zones, zone, active_camera, camera);
}

// Sets up the parts that the chase camera follows. It stays above and behind the player and looks at him. The farther the object behind him is away, the
// farther back it is, so that it stays behind that as well.
void PLAYERcameraManager::RS_initChaseCamera(PLAYERcameraChase *camera)
{
    Vec3 camera_offset;
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 1.0f);

    RS_tagPointUpdate(&chase_point, 0.0f, 0);

    const Transform *transform = RS_getPlayer()->RS_getTransform();
    float distance = RS_distance(chase_point.RS_getTransform().position, transform->position);

    camera_offset.RS_set(0.0f, 10.0f, -20.0f - distance);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->RS_setSpeeds(RS_getPlayer()->RS_getMaxSpeed());
    camera->chase_point.RS_copy(chase_point);
}

// Sets up the parts that the camera for the player's tow cable follows: both are the place where that is attached.
void PLAYERcameraManager::RS_initCableCamera(PLAYERcameraCable *camera)
{
    Vec3 offset;

    RS_tagPointUpdate(&cable_point, 0.0f, 0);

    TAGpoint controller;

    controller.RS_setTarget(cable_point.RS_getTarget(), cable_point.RS_getTargetNode(), zero_vector);
    camera->RS_setController(controller);
    camera->follow_distance = 5.0f;
    camera->RS_setSpeeds(180.0f);

    RS_handleToObject(cable_point.RS_getTarget()); // not used

    int target = cable_point.RS_getTarget();
    int node = cable_point.RS_getTargetNode();

    offset.RS_set(0.0f, 0.0f, 0.0f);
    controller.RS_setTarget(target, node, offset);
    camera->RS_setTarget(controller);
    camera->cable_point.RS_copy(cable_point);
}

// Sets up the points for the player's bomb camera, like those of the one that follows him.
void PLAYERcameraManager::RS_initBombCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 0.0f, -10.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 1.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Sets up the parts that the camera for aiming follows.
void PLAYERcameraManager::RS_initAimingCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.0f, -1.3f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 1.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Sets up the parts that the camera for the start of a level follows.
void PLAYERcameraManager::RS_initStartCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(20.0f, -20.0f, 150.0f);
    static Vec3 target_offset = VEC3(0.0f, 0.0f, 0.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = 0.0f;

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
}

// Makes a camera of any kind for the player and gives it to his viewport. It starts at once where it belongs, with
// the speed that it follows with. The kinds from 5 to 10, which no camera has, become one of the three cameras that follow the player.
PLAYERcamera *PLAYERcameraManager::RS_createCamera(int kind)
{
    PLAYERcamera *camera = 0;

    switch (kind) {
    case PLAYER_CAMERA_NONE:
        break;
    case PLAYER_CAMERA_FOLLOW:
    case 7:
    case 8:
        camera = RS_createFollowCamera();
        break;
    case PLAYER_CAMERA_FOLLOW_CLOSE:
    case 5:
    case 6:
        camera = RS_createFollowCloseCamera();
        break;
    case PLAYER_CAMERA_FOLLOW_FAR:
    case 9:
    case 10:
        camera = RS_createFollowFarCamera();
        break;
    case PLAYER_CAMERA_COCKPIT:
        camera = RS_createCockpitCamera();
        break;
    case PLAYER_CAMERA_ZONE:
        camera = RS_createZoneCamera();
        break;
    case PLAYER_CAMERA_CHASE:
        camera = RS_createChaseCamera();
        break;
    case PLAYER_CAMERA_CABLE:
        camera = RS_createCableCamera();
        break;
    case PLAYER_CAMERA_BOMB:
        camera = RS_createBombCamera();
        break;
    case PLAYER_CAMERA_TARGET:
        camera = RS_createTargetCamera();
        break;
    case PLAYER_CAMERA_AIMING:
        camera = RS_createAimingCamera();
        break;
    case PLAYER_CAMERA_START:
        camera = RS_createStartCamera();
        break;
    }
    if (camera) {
        Transform transform;

        camera->RS_setEnabled(1);
        camera->RS_getIdealTransform(current_camera_manager->viewports[viewport_index]->active_camera
            ? &current_camera_manager->viewports[viewport_index]->active_camera->transform : 0, &transform);
        transform.velocity.RS_setScaled(transform.rotation[2], camera->follow_speed);
        transform.speed = camera->follow_speed;
        RS_cameraSetTransform(camera, &transform);
        RS_cameraManagerAddCameraToViewport(current_camera_manager, viewport_index, camera);
    }
    return camera;
}

// Makes a camera for a shot that shows an object. It comes before the usual ones, stands still, and is removed after its use. offset and target_offset:
// where it stands and where it looks, seen from the object.
PLAYERcamera *PLAYERcameraManager::RS_createShotCamera(int target, const Vec3 *offset, const Vec3 *target_offset)
{
    PLAYERcamera *camera = PLAYERcamera::RS_create();

    camera->player_handle = object_handle;
    camera->RS_setPriority(8);
    camera->blend.blend_time = 0.0f;
    camera->flags |= CAMERA_REMOVE_AFTER_USE;
    camera->RS_setRemovesRoll(1);
    camera->lens.is_letterboxed = 1;
    camera->min_ground_distance = 2.0f;
    camera->is_kept_over_ground = 1;

    TAGpoint point;

    point.RS_setTarget(target, -1, *offset);
    camera->RS_setController(point);
    camera->follow_distance = RS_playerGetDistance();
    camera->full_follow_speed = 0.0f;
    camera->follow_speed = 0.0f;
    point.RS_setTarget(target, -1, *target_offset);
    camera->RS_setTarget(point);
    camera->RS_setEnabled(1);

    Transform transform;

    camera->RS_getIdealTransform(0, &transform);
    transform.velocity.RS_setScaled(transform.rotation[2], camera->follow_speed);
    transform.speed = camera->follow_speed;
    RS_cameraSetTransform(camera, &transform);
    camera->follow_mode = FOLLOW_NOT;
    RS_cameraManagerAddCameraToViewport(current_camera_manager, viewport_index, camera);
    return camera;
}

// Whether the player moves one of the two axes for his cameras.
int PLAYERcameraManager::RS_isCameraStickMoved()
{
    int is_moved = 0;

    if (!RS_isNearZero(RS_getAxisWithSign(input, AXIS_C_STICK_Y), 0.3f) || !RS_isNearZero(RS_getAxisWithSign(input, AXIS_C_STICK_X), 0.5f))
        is_moved = 1;
    return is_moved;
}

// Changes to a camera of this kind. If the one of the zone or the one that follows him (follow_camera) is of that kind already, it gets its usual
// priority back; else a new one is made. The one before it gives way to one that follows him. The other kinds have a higher priority and end by
// themselves, so it stays. Only for that of a zone it gives way as well, unless it follows him itself (or is in the cockpit, if the one of the zone is
// new).
void PLAYERcameraManager::RS_changeCamera(int kind, float)
{
    PLAYERcameraZone *of_zone = dynamic_cast<PLAYERcameraZone *>(RS_cameraManagerFindCamera(current_camera_manager, zone_camera));
    CAMERA *active = RS_cameraManagerFindCamera(current_camera_manager, active_camera);

    if (RS_isZoneKind(kind) && of_zone) {
        if (of_zone->RS_getZone() == zone) {
            of_zone->RS_setPriority(of_zone->RS_getDefaultPriority());
            if (active && active->id != of_zone->id && !RS_isFollowKind(active_kind, 0))
                active->RS_giveWay();
            RS_updateActiveCameras();
            return;
        }
    } else if (kind == active_kind) {
        return;
    }
    if (kind == PLAYER_CAMERA_CHASE && chase_camera != -1)
        return;

    CAMERA *last = RS_cameraManagerFindCamera(current_camera_manager, follow_camera);

    if (kind == follow_kind && last) {
        last->RS_setPriority(last->RS_getDefaultPriority());
        if (active)
            active->RS_giveWay();
        RS_updateActiveCameras();
    } else {
        RS_createCamera(kind);
        if ((RS_isFollowKind(kind, 0) || (RS_isZoneKind(kind) && !RS_isFollowKind(active_kind, 1))) && active)
            active->RS_giveWay();
        RS_updateActiveCameras();
    }
}

// Changes between the camera in the cockpit and the one outside. The weapons shoot from the cockpit or from the ship.
void PLAYERcameraManager::RS_toggleCockpit(int ends_other)
{
    if (active_kind == PLAYER_CAMERA_COCKPIT) {
        CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, active_camera);

        if (camera)
            camera->RS_setPriority(0);
        RS_changeCamera(zone_camera != -1 ? PLAYER_CAMERA_ZONE : follow_kind, -1.0f);
        RS_getPlayer()->RS_setMuzzleObject(object_handle);
        RS_getPlayer()->RS_setInsideView(0);
    } else {
        int is_done = 0;

        if (ends_other) {
            CAMERA *camera = RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index], PLAYER_CAMERA_COCKPIT);

            if (camera) {
                is_done = 1;
                camera->RS_setPriority(0);
                if (active_kind != PLAYER_CAMERA_ZONE)
                    RS_changeCamera(zone_camera != -1 ? PLAYER_CAMERA_ZONE : follow_kind, -1.0f);
                RS_getPlayer()->RS_setMuzzleObject(object_handle);
                RS_getPlayer()->RS_setInsideView(0);
            }
        }
        if (!is_done) {
            RS_changeCamera(PLAYER_CAMERA_COCKPIT, -1.0f);
            if (cockpit)
                RS_getPlayer()->RS_setMuzzleObject(cockpit->handle);
            RS_getPlayer()->RS_setInsideView(1);
        }
    }
}

// Goes on to the camera that RS_getNextFollowKind gives when the player does not move the C-stick. That one is always of the same kind, so nothing
// changes.
void PLAYERcameraManager::RS_changeToNextFollowCamera()
{
    if (RS_canChangeFollowCamera()) {
        float up = RS_abs(RS_getAxisWithSign(input, AXIS_C_STICK_Y)) >= 0.3 ? RS_getAxisWithSign(input, AXIS_C_STICK_Y) : 0.0f;
        float side = RS_abs(RS_getAxisWithSign(input, AXIS_C_STICK_X)) >= 0.5 ? RS_getAxisWithSign(input, AXIS_C_STICK_X) : 0.0f;

        if (up == 0.0f && side == 0.0f) {
            int kind = active_kind;
            int next_kind = RS_getNextFollowKind(kind);

            if (kind && next_kind && kind != next_kind)
                RS_changeCamera(next_kind, -1.0f);
        }
    }
}

// Starts the chase camera for an object behind the player, unless it shows that one already or the player looks out of the cockpit.
void PLAYERcameraManager::RS_startChaseCamera(int target)
{
    if (finder && !RS_isInCockpitView() && target != -1 && !(RS_tagPointIsValid(&chase_point) && chase_point.RS_getTarget() == target)) {
        if (chase_camera != -1) {
            CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, chase_camera);

            camera->RS_giveWay();
        }
        chase_point.RS_setTarget(target, -1, zero_vector);
        RS_createCamera(PLAYER_CAMERA_CHASE);
        RS_updateActiveCameras();
    }
}

// The camera that shows the player's tow cable gives way to the others: its priority becomes 0. The crosshair is shown again.
void PLAYERcameraManager::RS_endCableCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_CABLE));

    if (camera) {
        camera->RS_setPriority(0);
        RS_targetCompSetTapFlag(&target_computer_switch, RS_getPlayer()->player, 0, 1);
    }
}

// Starts the camera that shows how the player's ship turns back at the end of the level's area. It stands behind the place that is given, higher and
// to the side, looks at the ship and hides the HUD.
void PLAYERcameraManager::RS_startTurnbackCamera(const Transform *place)
{
    PLAYERcameraTurnback *camera = PLAYERcameraTurnback::RS_create();
    TAGpoint point;

    point.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(point);
    camera->RS_setEnabled(1);

    Transform transform = *place;
    float radius = RS_getPlayer()->RS_getObject()->RS_getSphere()->radius;

    transform.position.RS_addScaled(transform.rotation[0], radius * 1.7f);

    PLAYERcraft *craft = dynamic_cast<PLAYERcraft *>(RS_getPlayer());

    if (craft && !craft->RS_isInSpace())
        transform.position.u.values[1] += radius * 1.2f;
    else
        transform.position.RS_addScaled(transform.rotation[1], radius * 1.2f);
    transform.position.RS_setBehind(transform.position, place->rotation[2], radius);
    camera->RS_getIdealTransform(&transform, &transform);
    transform.velocity.RS_setScaled(transform.rotation[2], camera->follow_speed);
    transform.speed = camera->follow_speed;
    RS_cameraSetTransform(camera, &transform);
    RS_cameraManagerAddCameraToViewport(current_camera_manager, viewport_index, camera);
    RS_hudHide(&game_hud, 1, viewport_index);
}

// Starts the camera that shows the player when he has no health left. place: where he falls to; kind: DAMAGE_...
// - If he flies, it stands somewhere 20 metres or more to the side of him. If no such place sees him, it stands away from the thing that he has hit, or
//   else behind him, but not behind something that is in the way.
// - When he falls (DAMAGE_FALLS), it stands beside place instead, where both can be seen, and follows him a bit faster than he falls. In one of five
//   cases it starts away from the thing that he has hit, or behind him, instead.
// - If he walks, it stands still somewhere around him, or around place when he falls.
void PLAYERcameraManager::RS_startDeathCamera(const Vec3 *place, const GroundHit *hit, int kind)
{
    Transform start = *RS_getPlayer()->RS_getTransform();
    Vec3 way;
    Vec3 offset;
    int moves = 0;

    if (kind == DAMAGE_FALLS)
        moves = RS_randFloat() < 0.2f;
    if (RS_getPlayer()->is_on_foot != 1 && !RS_getPlayer()->RS_getConfig()->walks) {
        if (kind != DAMAGE_FALLS || moves) {
            int is_blocked = 1;

            if (!moves && RS_getPlayer()->is_on_foot != 1) {
                way.RS_setAlong(start.position, start.rotation[2], -RS_getPlayer()->RS_getObject()->RS_getSphere()->radius);
                offset.RS_setAlong(start.position, y_vector, RS_getPlayer()->RS_getObject()->RS_getSphere()->radius);
                if (RS_cameraFindPlaceBeside(&way, &offset, &start.position, RS_getPlayer()->RS_getObject()->handle)) {
                    if (RS_cameraPlaceSeesBoth(&start.position, &RS_getPlayer()->RS_getTransform()->position,
                                               &RS_getPlayer()->RS_getTransform()->position, RS_getPlayer()->RS_getObject()->handle))
                        is_blocked = 0;
                    else
                        start.position = RS_getPlayer()->RS_getTransform()->position;
                }
            }
            if (is_blocked) {
                if (hit) {
                    const Vec3 &normal = hit->normal;

                    way.RS_setScaled(normal, RS_getPlayer()->RS_getObject()->RS_getSphere()->radius * 2.0f);
                } else {
                    way.RS_setScaled(RS_getPlayer()->RS_getTransform()->rotation[2], -40.0f);
                }

                Vec3 direction = way;
                GroundHit in_the_way;
                float length = RS_vec3Normalize(&direction);
                int types[1] = {GRP_DESTRUCTIBLE};
                int hidden_handle = RS_getPlayer()->RS_getObject()->handle;

                if (RS_collideSweepRef(start.position, direction, length, 0.5f, RAY_USUAL, &in_the_way, types, 1, &hidden_handle, 1)) {
                    RS_hitRoundToZero(&in_the_way);
                    way.RS_scale(in_the_way.fraction);
                }
                start.position.RS_add(way);
            }
        } else {
            RS_transformReset(&start);
            start.position = *place;
            RS_cameraFindPlaceBeside(&RS_getPlayer()->RS_getTransform()->position, place, &start.position, RS_getPlayer()->RS_getObject()->handle);
            moves = 1;
            RS_randFloat(); // the result is not used
        }
    } else {
        moves = 0;
        start.position = RS_getPlayer()->RS_getObject()->RS_getSphere()->center;
        way = RS_getPlayer()->RS_getTransform()->rotation[2];
        RS_rotateAroundAxisDeg(way, way, y_vector, RS_randFloatMax(360.0f));
        if (kind == DAMAGE_FALLS)
            start.position = *place;
        RS_cameraFindFreeWay(object_handle, &start, &way, RS_getPlayer()->RS_getObject()->RS_getSphere()->radius * 3.0f, &offset);
        start.position.RS_add(offset);
    }

    way = zero_vector;
    way.u.values[2] = -0.5f;

    PLAYERcamera *camera = RS_createShotCamera(object_handle, &way, &zero_vector);

    RS_cameraSetPosition(camera, &start.position);
    camera->min_ground_distance = RS_getPlayer()->RS_getObject()->RS_getSphere()->radius;
    camera->RS_keepOverGround(&camera->transform.position, &start.position);
    RS_cameraSetPosition(camera, &start.position);
    camera->turns_to_target = 1;
    camera->turn_mode = TRACK_TURN_SLOWLY;
    if (RS_getPlayer()->is_on_foot == 1 || RS_getPlayer()->RS_getConfig()->walks) {
        offset.RS_set(0.0f, RS_getPlayer()->RS_getObject()->RS_getSphere()->radius * 0.8f, 0.0f);
        camera->RS_getTarget()->RS_setOffset(offset);
    }
    if (moves) {
        camera->follow_mode = FOLLOW_CHASE;
        camera->full_follow_speed = RS_getPlayer()->RS_getTransform()->speed * 1.1f;
        camera->unk_398 = camera->follow_speed = RS_getPlayer()->RS_getTransform()->speed * 1.1f;
        camera->waits_when_ahead = 1;
    }
    camera->CAMERAtrack::RS_getIdealTransform(0, &start);
    RS_cameraTakeRotation(camera, &start);
}

// Goes into the cockpit or out of it if the player presses the button for that, except while a camera shot shows him. The button for the cameras that
// follow him does nothing, and RS_changeToNextFollowCamera never changes anything.
void PLAYERcameraManager::RS_updateButtons(float)
{
    if (RS_playerStateGet(&RS_getPlayer()->player_state) != PLAYER_IN_SHOT) {
        if (RS_canChangeFollowCamera() && RS_isCameraButtonPressed())
            RS_onCameraButton();
        else if (RS_canUseCockpit() && RS_isCockpitButtonPressed())
            RS_toggleCockpit(0);
        else if (RS_canChangeFollowCamera())
            RS_changeToNextFollowCamera();
    }
}

// Starts the player's cameras with one of this kind. PLAYER_CAMERA_NONE: of the kind that he used last, if that one followed him, or PLAYER_CAMERA_FOLLOW.
// If he is not on foot and looked out of the cockpit last, he does so again. uses_start_camera: the camera for the start of a level comes first.
void PLAYERcameraManager::RS_startCamera(int kind, float unk_f1, int uses_start_camera)
{
    int is_inside = 0;

    if (was_in_cockpit && active_camera == -1)
        is_inside = !RS_getPlayer()->is_on_foot;

    int new_kind = kind;
    if (!new_kind)
        new_kind = RS_isFollowKind(last_active_kind, 0) ? last_active_kind : PLAYER_CAMERA_FOLLOW;
    if (new_kind == PLAYER_CAMERA_COCKPIT)
        RS_changeCamera(PLAYER_CAMERA_COCKPIT, 0.0f);
    else
        RS_changeCamera(new_kind, unk_f1);
    if (is_inside)
        RS_toggleCockpit(0);
    if (uses_start_camera && !RS_isStartActive())
        RS_startStartCamera();
}

// While the player holds BUTTON_SPIN, offset_centering goes up to 1 within a second, except while his view goes over from one camera to another.
// Then it goes back to 0.
void PLAYERcameraManager::RS_updateOffsetCentering(float seconds)
{
    if (RS_getPlayer()->RS_getInput()->RS_getButton(BUTTON_SPIN) != 0.0f && !RS_isBlending()) {
        offset_centering += seconds;
        if (offset_centering > 1.0f)
            offset_centering = 1.0f;
    } else {
        offset_centering -= seconds;
        if (offset_centering < 0.0f)
            offset_centering = 0.0f;
    }
}

// Tells all cameras of the player how far away they are, how much they see and the like, for one frame. follow_offset goes over from
// follow_offset_start to follow_offset_end within follow_offset_duration seconds (RS_setFollowOffset). It moves the camera of the kind
// PLAYER_CAMERA_FOLLOW, but not that of a walking craft.
void PLAYERcameraManager::RS_updateCameraSettings(float seconds)
{
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];
    mmlListItr<CAMERA *> place;

    if (!RS_isNearZero(follow_offset_duration)) {
        follow_offset_time += seconds;
        if (follow_offset_time > follow_offset_duration) {
            follow_offset_duration = 0.0f;
            follow_offset_time = 0.0f;
            *RS_getFollowOffset() = follow_offset_end;
        } else {
            float part = follow_offset_time / follow_offset_duration;

            follow_offset.RS_setLerp(follow_offset_start, follow_offset_end, part);
        }
    }
    for (place = viewport->cameras.RS_begin(); place != viewport->cameras.RS_end(); ++place) {
        PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(*place);

        if (camera) {
            camera->RS_setDistance(RS_playerGetDistance());
            camera->RS_setSpeedFactor(RS_getSpeedFactor());
            camera->RS_setFov(RS_getFov());
            if (RS_hasControllerOffset(camera->camera_kind))
                camera->RS_setControllerOffset(RS_getControllerOffset());
            if (RS_hasTargetOffset(camera->camera_kind))
                camera->RS_setTargetOffset(RS_getTargetOffset());
            if (RS_hasLookAngles(camera->camera_kind))
                camera->RS_setTargetAngles(RS_getLookAngles());
            camera->RS_setOffsetCentering(RS_getOffsetCentering());
            if (RS_getPlayer()->is_on_foot || !RS_getPlayer()->RS_getConfig()->walks) {
                camera->controller.flags &= ~TAGpoint::FLAG_HAS_MATRIX;
                if (RS_hasFollowOffset() && camera->camera_kind == PLAYER_CAMERA_FOLLOW && !RS_isNear(*RS_getFollowOffset(), zero_vector)) {
                    RS_setPositionByRows(camera->controller.offset_matrix, *RS_getFollowOffset());
                    camera->controller.flags |= TAGpoint::FLAG_HAS_MATRIX;
                }
            }
        }
    }
}

// The effect that RS_setZoomEffectOn switches on: RS_getSpeedupProgress goes from 0 to 1 during a speed-up and counts on after it. The cameras that
// follow him, or stand in the cockpit, see up to 1.3 times as much in the middle of it, and as much as usual again at 1.5. The two numbers for their
// motion blur go down to 0 until the end of the speed-up.
void PLAYERcameraManager::RS_updateZoomEffect()
{
    if (RS_isZoomEffectOn()) {
        CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];
        mmlListItr<CAMERA *> place;
        unsigned char amount = (unsigned char)(RS_clamp(1.0f - RS_clamp(RS_getSpeedupProgress(), 0.0f, 1.0f), 0.0f, 1.0f) * 128.0f);
        float part = RS_getSpeedupProgress();

        if (part < 0.5f) {
            part += part;
        } else {
            part = 1.0f - (part - 0.5f);
            part = RS_clamp(part, 0.0f, 1.0f);
            part *= part;
        }

        float factor = RS_lerp(1.0f, 1.3f, part);

        for (place = viewport->cameras.RS_begin(); place != viewport->cameras.RS_end(); ++place) {
            PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(*place);

            if (camera && RS_isFollowKind(camera->camera_kind, 1)) {
                camera->lens.motion_blur_scale = amount;
                camera->lens.motion_blur_bias = amount >> 1;
                camera->lens.fov_factor = factor;
            }
        }
    }
}

// Finds the player's camera with the highest priority among those that follow him from outside. Those that give way already do not count.
PLAYERcamera *PLAYERcameraManager::RS_findFollowCamera()
{
    PLAYERcamera *result = 0;
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];
    mmlConstListItr<CAMERA *> place;

    for (place = viewport->cameras.RS_begin(); place != viewport->cameras.RS_end(); ++place) {
        if (*place && (*place)->RS_isEnabled()) {
            PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(*place);

            if (camera && camera->type == CAMERA_TYPE_PLAYER && RS_isFollowKind(camera->camera_kind, 0)
                && (camera->RS_getPriority() || !(camera->flags & CAMERA_REMOVE_AFTER_USE))) {
                if (!result)
                    result = camera;
                else if (camera->RS_getPriority() > result->RS_getPriority())
                    result = camera;
            }
        }
    }
    return result;
}

// Looks which of the player's cameras is active now, and which one of those that follow him would be. Only cameras of CAMERA_TYPE_PLAYER count there, so
// the chase camera and the one for the tow cable are never active_camera. Also finds the one for a zone and the chase camera.
void PLAYERcameraManager::RS_updateActiveCameras()
{
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestOfType(viewport, CAMERA_TYPE_PLAYER));

    if (camera) {
        if (camera->id != active_camera) {
            last_active_kind = active_kind;
            active_camera = camera->id;
            active_kind = camera->camera_kind;
        }
    } else if (active_camera != -1) {
        last_active_kind = active_kind;
        active_camera = -1;
        active_kind = PLAYER_CAMERA_NONE;
    }

    camera = RS_findFollowCamera();
    if (camera) {
        if (camera->id != follow_camera) {
            last_follow_kind = follow_kind;
            follow_kind = camera->camera_kind;
            follow_camera = camera->id;
        }
    } else if (follow_camera != -1) {
        last_follow_kind = follow_kind;
        follow_camera = -1;
        follow_kind = PLAYER_CAMERA_NONE;
    }
    if (follow_camera == active_camera)
        was_in_cockpit = 0;
    else if (active_kind == PLAYER_CAMERA_COCKPIT)
        was_in_cockpit = 1;

    camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(viewport, PLAYER_CAMERA_ZONE));
    if (camera) {
        if (camera->id != zone_camera)
            zone_camera = camera->id;
    } else if (zone_camera != -1) {
        zone_camera = -1;
    }

    camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(viewport, PLAYER_CAMERA_CHASE));
    if (camera) {
        if (camera->id != chase_camera)
            chase_camera = camera->id;
    } else if (chase_camera != -1) {
        chase_camera = -1;
    }
}

// Does all that the camera manager of a player has to do in one frame.
void PLAYERcameraManager::RS_update(float seconds)
{
    RS_oldZoneCamerasGiveWay();
    RS_updateActiveCameras();
    RS_updateZones(seconds);
    RS_updateTargetFinder(seconds);
    RS_updateButtons(seconds);
    RS_updateOffsetCentering(seconds);
    RS_updateCameraSettings(seconds);
    RS_updateZoomEffect();
    is_about_to_cut = RS_cameraViewportIsAboutToCut(current_camera_manager->viewports[viewport_index]);
}

// Changes to the camera of the zone that the player is in now, or back to the usual one if he left all zones.
// BUG: in both cases it uses the camera of the last zone without checking first that there is one.
void PLAYERcameraManager::RS_setZone(int new_zone)
{
    if (new_zone != zone) {
        RS_setLastZone(zone);
        zone = new_zone;
        if (new_zone == -1) {
            RS_setLastZone(-1);
            if (zone_camera != -1) {
                CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, zone_camera);

                camera->RS_giveWay();
                if (camera && zone_camera != active_camera)
                    RS_cameraRemoveById(zone_camera);
                zone_camera = -1;
            }
        } else {
            int is_new = 1;
            PLAYERcameraZone *camera = dynamic_cast<PLAYERcameraZone *>(RS_cameraManagerFindCamera(current_camera_manager, zone_camera));

            if (last_zone != -1 && RS_cameraZonesSharePlace(&current_camera_manager->zones, last_zone, zone) && camera->RS_getPriority() > 0)
                is_new = 0;
            if (is_new)
                RS_changeCamera(PLAYER_CAMERA_ZONE, -1.0f);
            else if (camera)
                camera->RS_setZone(zone);
        }
        RS_cameraZonesRunScript(&current_camera_manager->zones, zone);
    }
    RS_updateActiveCameras();
}

int PLAYERcameraManager::RS_isInZone(int zone) const
{
    if (inside_zones.RS_isEmpty())
        return 0;

    mmlConstListItr<unsigned long> place;

    for (place = inside_zones.RS_begin(); place != inside_zones.RS_end(); ++place) {
        if (*place == zone)
            return 1;
    }
    return 0;
}

// Looks in which of the level's zones the player is now. The one with the highest priority counts: RS_setZone changes to its camera. A zone that he
// was in already only ends when he is no longer close to it, so that the camera does not change all the time at its edge.
void PLAYERcameraManager::RS_updateZones(float)
{
    if (current_camera_manager->zones.zones.RS_getCount()) {
        Transform transform = *RS_getPlayer()->RS_getTransform();
        Array<int> found(4);

        if (RS_cameraZonesFindNear(&current_camera_manager->zones, &transform.position, &found)) {
            if (!inside_zones.RS_isEmpty()) {
                mmlListItr<unsigned long> place = inside_zones.RS_begin();
                mmlListItr<unsigned long> next;

                for (; place != inside_zones.RS_end(); place = next) {
                    int is_inside = 0;

                    next = place;
                    ++next;
                    for (unsigned int i = 0; i < found.RS_getCount(); i++) {
                        if (found[i] == *place) {
                            is_inside = 1;
                            break;
                        }
                    }
                    if (!is_inside)
                        inside_zones.RS_removeAt(place);
                }
            }
        } else {
            inside_zones.RS_clear();
        }
        if (RS_cameraZonesFindContaining(&current_camera_manager->zones, &transform.position, &found)) {
            for (unsigned int i = 0; i < found.RS_getCount(); i++) {
                if (!RS_isInZone(found[i]))
                    inside_zones.RS_addLast(found[i]);
            }
        }
        if (inside_zones.RS_isEmpty()) {
            RS_setZone(-1);
        } else {
            int new_zone = *inside_zones.RS_begin();
            unsigned int highest = current_camera_manager->zones.zones[new_zone]->RS_getPriority();
            mmlListItr<unsigned long> place = inside_zones.RS_begin();
            mmlListItr<unsigned long> next;

            for (; place != inside_zones.RS_end(); place = next) {
                next = place;
                ++next;

                unsigned int priority = current_camera_manager->zones.zones[*place]->RS_getPriority();

                if (priority > highest) {
                    new_zone = *place;
                    highest = priority;
                }
            }
            RS_setZone(new_zone);
        }
    }
}

// The cameras of zones that do not count now give way to the others, unless the view goes over to one of them or away from it.
void PLAYERcameraManager::RS_oldZoneCamerasGiveWay()
{
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];
    mmlListItr<CAMERA *> place;

    for (place = viewport->cameras.RS_begin(); place != viewport->cameras.RS_end(); ++place) {
        if (*place && (*place)->RS_isEnabled()) {
            PLAYERcameraZone *camera = dynamic_cast<PLAYERcameraZone *>(*place);

            if (camera && (camera->RS_getPriority() || !(camera->flags & CAMERA_REMOVE_AFTER_USE)) && camera->RS_getZone() != zone
                && !camera->RS_isBlending())
                camera->RS_giveWay();
        }
    }
}

float PLAYERcameraManager::RS_playerGetDistance()
{
    return distance;
}

// Sets the usual distance of the player's camera. Below 0 it takes the one of his settings.
void PLAYERcameraManager::RS_setDistance(float distance)
{
    if (distance < 0.0f)
        distance = RS_getPlayer()->RS_getCameraDistance();
    this->distance = distance;
}

float PLAYERcameraManager::RS_getFov()
{
    return fov;
}

// Sets how much the player's cameras see. Below 0 it takes the usual angle.
void PLAYERcameraManager::RS_setFov(float new_fov)
{
    if (new_fov < 0.0f)
        fov = default_camera_fov;
    else
        fov = new_fov;
}

float PLAYERcameraManager::RS_getSpeedFactor()
{
    return RS_getPlayer()->RS_getSpeedFactor();
}

// None: the cameras keep the offset that they were set up with (PLAYERcameraManager::RS_hasControllerOffset).
const Vec3 *PLAYERcameraManager::RS_getControllerOffset()
{
    return 0;
}

int PLAYERcameraManager::RS_hasTargetOffset(int kind)
{
    return 0;
}

const Vec3 *PLAYERcameraManager::RS_getTargetOffset()
{
    return 0;
}

int PLAYERcameraManager::RS_hasLookAngles(int kind)
{
    return 1;
}

// RS_getFollowOffset moves the camera that follows him.
int PLAYERcameraManager::RS_hasFollowOffset()
{
    return 1;
}

Vec3 *PLAYERcameraManager::RS_getFollowOffset()
{
    return &follow_offset;
}

int PLAYERcameraManager::RS_canChangeFollowCamera()
{
    return 1;
}

int PLAYERcameraManager::RS_canUseCockpit()
{
    return 1;
}

int PLAYERcameraManager::RS_isCameraButtonPressed()
{
    return input->RS_getButton(BUTTON_CAMERA) != 0.0f;
}

int PLAYERcameraManager::RS_isCockpitButtonPressed()
{
    return input->RS_getButton(BUTTON_COCKPIT) != 0.0f;
}

// Whether the player looks out of his cockpit, also with the camera that shows a target.
int PLAYERcameraManager::RS_isInCockpitView()
{
    return RS_isActiveKind(PLAYER_CAMERA_COCKPIT) || RS_isActiveKind(PLAYER_CAMERA_TARGET);
}

int PLAYERcameraManager::RS_isStartActive()
{
    return RS_isActiveKind(PLAYER_CAMERA_START);
}

int PLAYERcameraManager::RS_isBombActive()
{
    return RS_isActiveKind(PLAYER_CAMERA_BOMB);
}

int PLAYERcameraManager::RS_isChaseActive()
{
    return RS_isActiveKind(PLAYER_CAMERA_CHASE);
}

int PLAYERcameraManager::RS_isTurnbackActive()
{
    return RS_isActiveKind(PLAYER_CAMERA_TURNBACK);
}

int PLAYERcameraManager::RS_isCockpitActive()
{
    return RS_isActiveKind(PLAYER_CAMERA_COCKPIT);
}

int PLAYERcameraManager::RS_isAimingActive()
{
    return RS_isActiveKind(PLAYER_CAMERA_AIMING);
}

float PLAYERcameraManager::RS_getOffsetCentering()
{
    return offset_centering;
}

void PLAYERcameraManager::RS_setLastZone(int new_last_zone)
{
    last_zone = new_last_zone;
}

int PLAYERcameraManager::RS_canChase()
{
    return can_chase;
}

int PLAYERcameraManager::RS_isZoomEffectOn()
{
    return is_zoom_effect_on;
}

void PLAYERcameraManager::RS_setZoomEffectOn(int is_on)
{
    is_zoom_effect_on = is_on;
}

float PLAYERcameraManager::RS_getSpeedupProgress()
{
    return 1.0f;
}

int PLAYERcameraManager::RS_isZoneKind(int kind)
{
    return kind == PLAYER_CAMERA_ZONE;
}

PLAYERcameraManager::PLAYERcameraManager()
{
}

// Destructor of what sets up a player's cameras: removes them.
PLAYERcameraManager::~PLAYERcameraManager()
{
    RS_freeCameras();
}

// Removes the player's cameras and the finder of the chase camera.
void PLAYERcameraManager::RS_freeCameras()
{
    RS_removeCameras();
    follow_camera = -1;
    active_camera = -1;
    follow_kind = PLAYER_CAMERA_NONE;
    active_kind = PLAYER_CAMERA_NONE;
    last_active_kind = PLAYER_CAMERA_NONE;
    last_follow_kind = PLAYER_CAMERA_NONE;
    RS_freeZones();
    RS_freeTargetFinder();
}

// Forgets the zones, the target of the chase camera and the offsets, but not the cameras.
void PLAYERcameraManager::RS_reset()
{
    offset_centering = 0.0f;
    RS_resetZones();
    RS_resetTargetFinder();
    is_about_to_cut = 0;
    RS_setFollowOffset(&zero_vector, 0.0f);
}

void PLAYERcameraManager::RS_initZones()
{
    RS_resetZones();
}

void PLAYERcameraManager::RS_freeZones()
{
    RS_resetZones();
}

// Forgets the zones that the player is in, and the camera of the last one.
void PLAYERcameraManager::RS_resetZones()
{
    inside_zones.RS_clear();
    zone = -1;
    last_zone = -1;
    zone_camera = -1;
}

// The search for an object for the chase camera starts anew.
void PLAYERcameraManager::RS_resetTargetFinder()
{
    if (finder)
        finder->RS_reset();
    chase_camera = -1;
}

// Removes what looks for objects for the chase camera.
void PLAYERcameraManager::RS_freeTargetFinder()
{
    if (finder) {
        delete finder;
        finder = 0;
    }
}

// Removes all cameras of the player's viewport.
void PLAYERcameraManager::RS_removeCameras()
{
    RS_cameraManagerRemoveCamerasOfViewport(current_camera_manager, viewport_index);
}

// The camera that the player looks through now.
CAMERA *PLAYERcameraManager::RS_getActiveCamera()
{
    return current_camera_manager->viewports[viewport_index]->active_camera;
}

// How far the player looks around in his cockpit, in degrees, or 0 if there is no cockpit.
Vec3 *PLAYERcameraManager::RS_getLookAngles()
{
    if (!cockpit)
        return 0;
    return &cockpit->look;
}

// follow_offset goes over to this in so many seconds. In 0 seconds it becomes that at once.
void PLAYERcameraManager::RS_setFollowOffset(const Vec3 *offset, float seconds)
{
    follow_offset_end = *offset;
    follow_offset_time = 0.0f;
    follow_offset_duration = seconds;
    if (seconds == 0.0f) {
        *RS_getFollowOffset() = *offset;
        follow_offset_start = *offset;
    } else {
        follow_offset_start = *RS_getFollowOffset();
    }
}

// The camera for a target is like the one in the cockpit.
void PLAYERcameraManager::RS_initTargetCamera(CAMERAfollow *camera)
{
    RS_initCockpitCamera(camera);
}

// Sets a camera up as RS_initFollowCamera does. It is removed when it stops being the active one.
void PLAYERcameraManager::RS_initActorStartCamera(CAMERAfollow *camera)
{
    RS_initFollowCamera(camera);
    camera->orbits_oncoming_target = 1;
    camera->flags |= CAMERA_REMOVE_AFTER_USE;
}

// Makes the camera that follows the player from the usual distance and sets it up. If he flies, it moves nearer when something is in its way.
PLAYERcamera *PLAYERcameraManager::RS_createFollowCamera()
{
    PLAYERcameraFollow *camera = PLAYERcameraFollow::RS_create();

    camera->player_handle = object_handle;
    if (!RS_getPlayer()->is_on_foot && !RS_getPlayer()->RS_getConfig()->walks)
        camera->shortens_controller_offset = 1;
    RS_initFollowCamera(camera);
    return camera;
}

// Makes the camera that follows the player closely and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createFollowCloseCamera()
{
    PLAYERcameraFollowClose *camera = PLAYERcameraFollowClose::RS_create();

    camera->player_handle = object_handle;
    RS_initFollowCloseCamera(camera);
    return camera;
}

// Makes the camera that follows the player from far away and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createFollowFarCamera()
{
    PLAYERcameraFollowFar *camera = PLAYERcameraFollowFar::RS_create();

    camera->player_handle = object_handle;
    RS_initFollowFarCamera(camera);
    return camera;
}

// Makes the camera in the cockpit and sets it up. On foot he sees 55 degrees with it, in a craft as much as the level says.
PLAYERcamera *PLAYERcameraManager::RS_createCockpitCamera()
{
    PLAYERcameraCockpit *camera = PLAYERcameraCockpit::RS_create();

    camera->player_handle = object_handle;
    if (RS_getPlayer()->is_on_foot == 1)
        camera->lens.fov = 55.0f;
    RS_initCockpitCamera(camera);
    return camera;
}

// Makes the camera of the zone that the player is in and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createZoneCamera()
{
    PLAYERcameraZone *camera = dynamic_cast<PLAYERcameraZone *>(RS_cameraZonesCreateCamera(&current_camera_manager->zones, last_zone, zone));

    camera->player_handle = object_handle;
    RS_initZoneCamera(camera);
    return camera;
}

// Makes the chase camera and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createChaseCamera()
{
    PLAYERcameraChase *camera = PLAYERcameraChase::RS_create();

    camera->player_handle = object_handle;
    RS_initChaseCamera(camera);
    return camera;
}

// Makes the camera that shows the tow cable and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createCableCamera()
{
    PLAYERcameraCable *camera = PLAYERcameraCable::RS_create();

    camera->player_handle = object_handle;
    RS_initCableCamera(camera);
    return camera;
}

// Makes the camera that is for the player's bombs and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createBombCamera()
{
    PLAYERcameraBomb *camera = PLAYERcameraBomb::RS_create();

    camera->player_handle = object_handle;
    RS_initBombCamera(camera);
    return camera;
}

// Makes the camera that looks out of the cockpit at a target and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createTargetCamera()
{
    PLAYERcameraTarget *camera = PLAYERcameraTarget::RS_create();

    camera->player_handle = object_handle;
    RS_initTargetCamera(camera);
    return camera;
}

// Makes the camera that is for aiming and sets it up.
PLAYERcamera *PLAYERcameraManager::RS_createAimingCamera()
{
    PLAYERcameraAiming *camera = PLAYERcameraAiming::RS_create();

    camera->player_handle = object_handle;
    RS_initAimingCamera(camera);
    return camera;
}

// Makes the camera for the start of a level and sets it up. A player on foot has one of his own.
PLAYERcamera *PLAYERcameraManager::RS_createStartCamera()
{
    if (!RS_getPlayer()->is_on_foot) {
        PLAYERcameraStart *camera = PLAYERcameraStart::RS_create();

        camera->player_handle = object_handle;
        RS_initStartCamera(camera);
        return camera;
    } else {
        PLAYERcameraFollowActorStart *camera = PLAYERcameraFollowActorStart::RS_create();

        camera->player_handle = object_handle;
        RS_initActorStartCamera(camera);
        return camera;
    }
}

// Whether a camera of this kind follows the player from outside, or, if with_cockpit is set, is in the cockpit.
int PLAYERcameraManager::RS_isFollowKind(int kind, int with_cockpit)
{
    if ((kind >= PLAYER_CAMERA_FOLLOW_CLOSE && kind <= PLAYER_CAMERA_FOLLOW_FAR) || (with_cockpit && kind == PLAYER_CAMERA_COCKPIT))
        return 1;
    return 0;
}

// Which of the three cameras that follow the player it goes on with after one of this kind, or none. After each of the three that is the same one.
int PLAYERcameraManager::RS_getNextFollowKind(int kind)
{
    switch (kind) {
    case PLAYER_CAMERA_FOLLOW_CLOSE:
    case 5:
    case 6:
        return PLAYER_CAMERA_FOLLOW_CLOSE;
    case PLAYER_CAMERA_FOLLOW:
    case 7:
    case 8:
        return PLAYER_CAMERA_FOLLOW;
    case PLAYER_CAMERA_FOLLOW_FAR:
    case 9:
    case 10:
        return PLAYER_CAMERA_FOLLOW_FAR;
    // These do the same as default.
    case PLAYER_CAMERA_NONE:
    case PLAYER_CAMERA_COCKPIT:
    case PLAYER_CAMERA_CHASE:
    case PLAYER_CAMERA_CABLE:
    case PLAYER_CAMERA_BOMB:
    case PLAYER_CAMERA_START:
    case 15:
    case PLAYER_CAMERA_TURNBACK:
    case 17:
    case PLAYER_CAMERA_ZONE:
    case PLAYER_CAMERA_TARGET:
    case PLAYER_CAMERA_AIMING:
    case PLAYER_CAMERA_CRAFT_SWITCH:
    default:
        return PLAYER_CAMERA_NONE;
    }
}

// The player presses the button for the cameras that follow him: nothing happens.
void PLAYERcameraManager::RS_onCameraButton()
{
}

// Whether the player changes or moves his cameras himself.
int PLAYERcameraManager::RS_usesCameraControls()
{
    if (RS_isCameraButtonPressed() || RS_isCockpitButtonPressed() || RS_isCameraStickMoved())
        return 1;
    return 0;
}

// The finder of the chase camera does its work for one frame. It gives up its target if the player presses one of the two buttons for his cameras or
// moves one of their two axes.
void PLAYERcameraManager::RS_updateTargetFinder(float seconds)
{
    if (finder)
        finder->RS_update(seconds);
    if (RS_usesCameraControls() && chase_camera != -1 && finder)
        finder->RS_giveUpTarget();
}

// The chase camera gives way to the others, and is removed when it is no longer in use.
void PLAYERcameraManager::RS_endChaseCamera()
{
    if (chase_camera != -1) {
        CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, chase_camera);

        camera->RS_giveWay();
    }
    RS_updateActiveCameras();
}

// Changes to the camera that shows the player's tow cable, at an object or a node of its model, and hides the crosshair.
void PLAYERcameraManager::RS_startCableCamera(int target, int node)
{
    cable_point.RS_setTarget(target, node, zero_vector);
    RS_changeCamera(PLAYER_CAMERA_CABLE, -1.0f);
    RS_targetCompSetTapFlag(&target_computer_switch, RS_getPlayer()->player, 1, 1);
}

// Changes to the camera for the player's bombs, if he plays and does not look out of the cockpit.
void PLAYERcameraManager::RS_startBombCamera()
{
    if (!RS_isInCockpitView() && !RS_isBombActive() && RS_playerStateGet(&RS_getPlayer()->player_state) == PLAYER_PLAYS)
        RS_changeCamera(PLAYER_CAMERA_BOMB, -1.0f);
}

// The camera for the player's bombs gives way to the others: its priority becomes 0.
void PLAYERcameraManager::RS_endBombCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_BOMB));

    if (camera)
        camera->RS_setPriority(0);
}

// Changes to the camera in the cockpit, if the player plays.
void PLAYERcameraManager::RS_startCockpitCamera()
{
    if (!RS_isCockpitActive() && RS_playerStateGet(&RS_getPlayer()->player_state) == PLAYER_PLAYS)
        RS_changeCamera(PLAYER_CAMERA_COCKPIT, -1.0f);
}

// Removes the camera in the cockpit.
void PLAYERcameraManager::RS_removeCockpitCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_COCKPIT));

    if (camera)
        RS_cameraRemove(camera);
}

// Changes to the camera for aiming, if the player plays.
void PLAYERcameraManager::RS_startAimingCamera()
{
    if (!RS_isAimingActive() && RS_playerStateGet(&RS_getPlayer()->player_state) == PLAYER_PLAYS)
        RS_changeCamera(PLAYER_CAMERA_AIMING, -1.0f);
}

// Removes the camera for aiming.
void PLAYERcameraManager::RS_removeAimingCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_AIMING));

    if (camera)
        RS_cameraRemove(camera);
}

// Changes to the camera for the start of a level. That of a craft stands still.
void PLAYERcameraManager::RS_startStartCamera()
{
    if (!RS_isStartActive()) {
        PLAYERcamera *camera = RS_createCamera(PLAYER_CAMERA_START);

        RS_updateActiveCameras();
        if (!RS_getPlayer()->is_on_foot)
            camera->follow_mode = FOLLOW_NOT;
        RS_getPlayer()->RS_getInput()->RS_ignoreHeldButtons();
    }
}

// Removes the camera for the start of a level.
void PLAYERcameraManager::RS_removeStartCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_START));

    if (camera)
        RS_cameraRemove(camera);
}

// The camera that shows how the player turns back gives way to the others: its priority becomes 0. The hud is shown again at once.
void PLAYERcameraManager::RS_endTurnbackCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_TURNBACK));

    if (camera)
        camera->RS_setPriority(0);

    RS_hudShow(&game_hud, 1, viewport_index);
}

// The camera for a change of craft gives way to the others: its priority becomes 0. It is removed when it stops being the active one.
void PLAYERcameraManager::RS_endCraftSwitchCamera()
{
    PLAYERcamera *camera = dynamic_cast<PLAYERcamera *>(RS_cameraViewportFindBestPlayerCamera(current_camera_manager->viewports[viewport_index],
        PLAYER_CAMERA_CRAFT_SWITCH));

    if (camera) {
        camera->flags |= CAMERA_REMOVE_AFTER_USE;
        camera->RS_setPriority(0);
    }
}

int PLAYERcameraManager::RS_hasControllerOffset(int kind)
{
    return 0;
}

// Whether the player looks through a camera of this kind now. If that is not active_camera, it asks the camera itself.
int PLAYERcameraManager::RS_isActiveKind(int kind)
{
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];

    if (!viewport || !viewport->active_camera)
        return 0;
    if (viewport->active_camera->id == active_camera)
        return active_kind == kind;
    return viewport->active_camera->RS_isKind(kind);
}

// Whether the player's view goes over from one camera to another now.
int PLAYERcameraManager::RS_isBlending()
{
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];

    if (!viewport || !viewport->active_camera)
        return 0;
    return viewport->active_camera->type == CAMERA_TYPE_BLEND;
}

// Whether the player sees a sphere.
int PLAYERcameraManager::RS_seesSphere(float radius, const Vec3 *center)
{
    CAMERAviewport *viewport = current_camera_manager->viewports[viewport_index];

    if (!viewport || !viewport->view_camera)
        return 0;
    return RS_sphereInView(center, radius, &viewport->view_camera->planes);
}

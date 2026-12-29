#ifndef PLAYER_CAMERA_H
#define PLAYER_CAMERA_H

#include "system/list.h"
#include "common.h"
#include "player/tag_point.h"
#include "math/vector.h"

struct CAMERA;
struct CAMERAfollow;
struct PLAYER;
struct PLAYERcraftAWing;
struct GroundHit;
struct PLAYERcamera;
struct PLAYERcockpit;
struct PLAYERcameraZone;
struct PLAYERcameraChase;
struct PLAYERcameraCable;
struct PLAYERcameraManager;
struct Input;

// Finds the object that the chase camera of a player (PLAYER_CAMERA_CHASE) shows together with his craft: one of another side, behind him, that moves
// the same way. It only works while PLAYERcameraManager::RS_canChase says so.
struct CameraTargetFinder {
    PLAYER *player;
    PLAYERcameraManager *manager;
    int is_started; // it has a target, and time counts
    float time; // how long it has the target already
    int target_handle; // or -1
    int last_target_handle; // or -1
    float wait; // it does nothing for so many seconds
    // From here on the settings of the player's craft, by their names there. The angles are in degrees.
    float delay; // the camera only changes to a target after this time
    float min_time; // and then stays with it for this time, at least
    float inner_distance; // it takes a new target that is in here
    float outer_distance; // and gives it up out there
    float inner_angle;
    float outer_angle;

    CameraTargetFinder(PLAYER *new_player) NAMED(CameraTargetFinder__ctor);
    ~CameraTargetFinder();
    // Whether an object can be the target, up to this distance and angle.
    int RS_canTarget(int handle, float distance, float angle) NAMED(CameraTargetFinder__RS_canTarget);
    int RS_findTarget() NAMED(CameraTargetFinder__RS_findTarget); // the handle of a new target, or -1
    // For one frame: keeps its target or looks for one, and starts and ends the chase camera.
    void RS_update(float seconds) NAMED(CameraTargetFinder__RS_update);
    void RS_reset() NAMED(CameraTargetFinder__RS_reset); // it starts anew
    void RS_giveUpTarget() NAMED(CameraTargetFinder__RS_giveUpTarget); // it gives up its target, and looks for another one after ten seconds
};
struct PLAYERcraftYWing;
struct PLAYERcraftTieBomber;
struct PLAYERcraftImperialShuttle;
struct PLAYERcraftATST;
struct PLAYERcraftMilleniumFalcon;
struct PLAYERcraftNSF;
struct PLAYERcraftRudi;
struct PLAYERcraftSlave;
struct PLAYERcraftTieVader;
struct PLAYERcraftBWing;
struct PLAYERcraftXWing;
struct PLAYERcraftCloudCar;
struct PLAYERcraftSnowSpeeder;
struct PLAYERcraftTieFighter;
struct PLAYERcraftTieInterceptor;
struct PLAYERcraftSkyHopper;
struct PLAYERcraftTieHunter;
struct PLAYERcraftJSF;
struct PLAYERactorDarthVader;
struct PLAYERactorLuke;
struct PLAYERactorTaunTaun;

// Makes a player's cameras, sets them up and changes between them.
struct PLAYERcameraManager {
    int viewport_index; // the number of his viewport
    int object_handle; // what a camera follows
    PLAYERcockpit *cockpit; // of his ship, or 0
    Input *input; // the player's controls
    CameraTargetFinder *finder; // or 0
    int active_camera; // the id of the active one of his cameras, or -1. Only those of CAMERA_TYPE_PLAYER count
    int active_kind; // the kind of a camera, see PLAYER_CAMERA_COCKPIT; so are follow_kind, last_active_kind and last_follow_kind
    int follow_camera; // the id of the best one of those that follow him from outside (RS_findFollowCamera), or -1
    int follow_kind;
    int last_active_kind; // these two: the kinds before that
    int last_follow_kind;
    float offset_centering; // from 0 to 1: how much of x and y is left out of the offsets of his cameras; goes up while he holds BUTTON_SPIN
    List<unsigned long> inside_zones; // all zones that he is in
    int zone; // the one of them that counts, or -1
    int last_zone; // the one that counted before, or -1
    int zone_camera; // the id of a camera, or -1
    TAGpoint chase_point; // on the object behind him that finder has found: the chase camera stays 20 units further back than that
    int can_chase; // whether the chase camera may be used: a craft sets it in every frame from GAME_SETTING_ENEMY_CAMERA; RS_canChase gives it
    int chase_camera; // the id of the chase camera, or -1
    TAGpoint cable_point; // where his tow cable is attached
    float distance; // the usual distance of his camera
    float fov; // how much his cameras see, in degrees
    int is_about_to_cut; // whether another camera becomes the active one of his viewport now without a blend (RS_cameraViewportIsAboutToCut)
    int is_zoom_effect_on; // see RS_updateZoomEffect
    Vec3 follow_offset; // moves the camera of the kind PLAYER_CAMERA_FOLLOW, in the axes of what it follows
    Vec3 follow_offset_end; // follow_offset goes over to this
    Vec3 follow_offset_start; // from this
    float follow_offset_time; // how long it does so already, in seconds
    float follow_offset_duration; // how long that takes, or 0 while it doesn't change
    int was_in_cockpit; // he looked out of the cockpit last, not through a camera that follows him: RS_startCamera goes back there

    PLAYERcameraManager() NAMED(PLAYERcameraManager__ctor);
    CameraTargetFinder *RS_getFinder() { return finder; }
    float RS_getDistance() { return distance; }
    virtual ~PLAYERcameraManager();
    virtual void RS_init(PLAYER *player) NAMED(PLAYERcameraManager__RS_init);
    virtual void RS_freeCameras() NAMED(PLAYERcameraManager__RS_freeCameras); // removes his cameras and finder
    virtual void RS_restart(int uses_start_camera) NAMED(PLAYERcameraManager__RS_restart); // starts anew with the cameras that he had
    virtual void RS_reset() NAMED(PLAYERcameraManager__RS_reset);
    // All three forget the zones that he is in: RS_init calls the first one, RS_freeCameras the second one.
    virtual void RS_initZones() NAMED(PLAYERcameraManager__RS_initZones);
    virtual void RS_freeZones() NAMED(PLAYERcameraManager__RS_freeZones);
    virtual void RS_resetZones();
    virtual void RS_createTargetFinder() NAMED(PLAYERcameraManager__RS_createTargetFinder); // makes finder
    virtual void RS_resetTargetFinder() NAMED(PLAYERcameraManager__RS_resetTargetFinder); // it starts anew
    virtual void RS_freeTargetFinder() NAMED(PLAYERcameraManager__RS_freeTargetFinder); // deletes it
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_playerGetDistance() NAMED(PLAYERcameraManager__RS_getDistance);
    virtual void RS_setDistance(float distance) NAMED(PLAYERcameraManager__RS_setDistance); // sets it; below 0: takes the one of his settings
    virtual float RS_getFov(); // gives fov
    virtual void RS_setFov(float new_fov) NAMED(PLAYERcameraManager__RS_setFov); // sets fov; below 0: the usual one
    // How fast his cameras follow, as a factor of their usual speed: here the player's own speed factor, usually 1. Some craft give more the faster they
    // fly, and still more during a speed-up.
    virtual float RS_getSpeedFactor() NAMED(PLAYERcameraManager__RS_getSpeedFactor);
    // In pairs: whether a camera of this kind is told something every frame, and what.
    virtual int RS_hasControllerOffset(int kind);
    virtual const Vec3 *RS_getControllerOffset();
    virtual int RS_hasTargetOffset(int kind);
    virtual const Vec3 *RS_getTargetOffset();
    virtual int RS_hasLookAngles(int kind);
    virtual Vec3 *RS_getLookAngles() NAMED(PLAYERcameraManager__RS_getLookAngles); // how far he looks around, as three angles in degrees, or 0
    virtual int RS_hasFollowOffset(); // whether RS_getFollowOffset moves the camera of the kind PLAYER_CAMERA_FOLLOW
    virtual Vec3 *RS_getFollowOffset(); // gives follow_offset
    virtual int RS_canChangeFollowCamera(); // whether he may change between the cameras that follow him
    virtual int RS_canUseCockpit(); // whether he may look out of the cockpit
    virtual int RS_isCameraButtonPressed() NAMED(PLAYERcameraManager__RS_isCameraButtonPressed); // whether he presses BUTTON_CAMERA
    virtual int RS_isCockpitButtonPressed() NAMED(PLAYERcameraManager__RS_isCockpitButtonPressed); // whether he presses BUTTON_COCKPIT
    virtual int RS_isCameraStickMoved() NAMED(PLAYERcameraManager__RS_isCameraStickMoved); // whether he moves the C-stick
    virtual int RS_isFollowKind(int kind, int with_cockpit) NAMED(PLAYERcameraManager__RS_isFollowKind); // whether such a camera follows him
    // Which of the three cameras that follow him comes after one of this kind, or PLAYER_CAMERA_NONE. For each of the three that is the same one.
    virtual int RS_getNextFollowKind(int kind) NAMED(PLAYERcameraManager__RS_getNextFollowKind);
    virtual int RS_isActiveKind(int kind) NAMED(PLAYERcameraManager__RS_isActiveKind); // whether the active camera is of this kind, see PLAYER_CAMERA_COCKPIT
    // These ask that for some kinds. The first one: whether he looks out of the cockpit, also at a target (PLAYER_CAMERA_TARGET).
    virtual int RS_isInCockpitView() NAMED(PLAYERcameraManager__RS_isInCockpitView);
    virtual int RS_isStartActive() NAMED(PLAYERcameraManager__RS_isStartActive);
    virtual int RS_isBombActive() NAMED(PLAYERcameraManager__RS_isBombActive);
    virtual int RS_isChaseActive() NAMED(PLAYERcameraManager__RS_isChaseActive);
    virtual int RS_isTurnbackActive() NAMED(PLAYERcameraManager__RS_isTurnbackActive);
    virtual int RS_isCockpitActive() NAMED(PLAYERcameraManager__RS_isCockpitActive);
    virtual int RS_isAimingActive() NAMED(PLAYERcameraManager__RS_isAimingActive);
    virtual int RS_isBlending() NAMED(PLAYERcameraManager__RS_isBlending); // whether his view goes over from one camera to another now
    virtual float RS_getOffsetCentering(); // gives offset_centering
    virtual void RS_setZone(int new_zone) NAMED(PLAYERcameraManager__RS_setZone); // he is in another zone now, or in none (-1)
    virtual void RS_setLastZone(int new_last_zone);
    virtual int RS_canChase();
    // Whether he does one of these: RS_isCameraButtonPressed, RS_isCockpitButtonPressed or RS_isCameraStickMoved.
    virtual int RS_usesCameraControls() NAMED(PLAYERcameraManager__RS_usesCameraControls);
    virtual void RS_startChaseCamera(int target) NAMED(PLAYERcameraManager__RS_startChaseCamera); // starts the chase camera for this object behind him
    virtual int RS_isZoomEffectOn();
    virtual void RS_setZoomEffectOn(int is_on);
    virtual float RS_getSpeedupProgress(); // how far the speed-up of his craft is: 1 at its end, and it counts on; 1 if it has none
    virtual void RS_removeCameras() NAMED(PLAYERcameraManager__RS_removeCameras); // removes all cameras of his viewport
    // Each of these sets up the points that a camera of one kind follows and looks at. Craft and actors have versions of their own.
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera) NAMED(PLAYERcameraManager__RS_initCockpitCamera);
    virtual void RS_initZoneCamera(PLAYERcameraZone *camera) NAMED(PLAYERcameraManager__RS_initZoneCamera);
    virtual void RS_initChaseCamera(PLAYERcameraChase *camera) NAMED(PLAYERcameraManager__RS_initChaseCamera);
    virtual void RS_initCableCamera(PLAYERcameraCable *camera) NAMED(PLAYERcameraManager__RS_initCableCamera);
    virtual void RS_initBombCamera(CAMERAfollow *camera);
    virtual void RS_initTargetCamera(CAMERAfollow *camera);
    virtual void RS_initAimingCamera(CAMERAfollow *camera) NAMED(PLAYERcameraManager__RS_initAimingCamera);
    virtual void RS_initStartCamera(CAMERAfollow *camera) NAMED(PLAYERcameraManager__RS_initStartCamera);
    virtual void RS_initActorStartCamera(CAMERAfollow *camera) NAMED(PLAYERcameraManager__RS_initActorStartCamera);
    // Each of these makes a camera of one kind and sets it up.
    virtual PLAYERcamera *RS_createFollowCamera() NAMED(PLAYERcameraManager__RS_createFollowCamera); // PLAYER_CAMERA_FOLLOW
    virtual PLAYERcamera *RS_createFollowCloseCamera() NAMED(PLAYERcameraManager__RS_createFollowCloseCamera); // ..._FOLLOW_CLOSE
    virtual PLAYERcamera *RS_createFollowFarCamera() NAMED(PLAYERcameraManager__RS_createFollowFarCamera); // ..._FOLLOW_FAR
    virtual PLAYERcamera *RS_createCockpitCamera() NAMED(PLAYERcameraManager__RS_createCockpitCamera); // ..._COCKPIT
    virtual PLAYERcamera *RS_createZoneCamera() NAMED(PLAYERcameraManager__RS_createZoneCamera); // ..._ZONE
    virtual PLAYERcamera *RS_createChaseCamera() NAMED(PLAYERcameraManager__RS_createChaseCamera); // ..._CHASE
    virtual PLAYERcamera *RS_createCableCamera() NAMED(PLAYERcameraManager__RS_createCableCamera); // ..._CABLE
    virtual PLAYERcamera *RS_createBombCamera() NAMED(PLAYERcameraManager__RS_createBombCamera); // ..._BOMB
    virtual PLAYERcamera *RS_createTargetCamera() NAMED(PLAYERcameraManager__RS_createTargetCamera); // ..._TARGET
    virtual PLAYERcamera *RS_createAimingCamera() NAMED(PLAYERcameraManager__RS_createAimingCamera); // ..._AIMING
    virtual PLAYERcamera *RS_createStartCamera() NAMED(PLAYERcameraManager__RS_createStartCamera); // ..._START
    virtual PLAYERcamera *RS_createCamera(int kind) NAMED(PLAYERcameraManager__RS_createCamera); // of any kind
    // Makes one for a shot that shows an object.
    virtual PLAYERcamera *RS_createShotCamera(int target, const Vec3 *offset, const Vec3 *target_offset) NAMED(PLAYERcameraManager__RS_createShotCamera);
    virtual void RS_startCamera(int kind, float unk_f1, int uses_start_camera) NAMED(PLAYERcameraManager__RS_startCamera); // UNUSED: unk_f1
    virtual void RS_changeCamera(int kind, float unk_f1) NAMED(PLAYERcameraManager__RS_changeCamera); // changes to a camera of this kind. UNUSED: unk_f1
    // Goes into the cockpit, or out of it. ends_other: if there is a camera of the kind PLAYER_CAMERA_COCKPIT that is not the active one, he comes out of
    // that instead.
    virtual void RS_toggleCockpit(int ends_other) NAMED(PLAYERcameraManager__RS_toggleCockpit);
    virtual void RS_onCameraButton() NAMED(PLAYERcameraManager__RS_onCameraButton); // he presses BUTTON_CAMERA; does nothing
    // Goes on to the camera that RS_getNextFollowKind gives while he does not move the C-stick.
    virtual void RS_changeToNextFollowCamera() NAMED(PLAYERcameraManager__RS_changeToNextFollowCamera);
    virtual void RS_updateButtons(float) NAMED(PLAYERcameraManager__RS_updateButtons);
    virtual void RS_updateTargetFinder(float seconds) NAMED(PLAYERcameraManager__RS_updateTargetFinder);
    virtual void RS_updateOffsetCentering(float seconds) NAMED(PLAYERcameraManager__RS_updateOffsetCentering);
    virtual void RS_updateCameraSettings(float seconds) NAMED(PLAYERcameraManager__RS_updateCameraSettings); // distance, fov, offsets and the like
    virtual void RS_updateZoomEffect() NAMED(PLAYERcameraManager__RS_updateZoomEffect); // the effect of a speed-up
    virtual PLAYERcamera *RS_findFollowCamera() NAMED(PLAYERcameraManager__RS_findFollowCamera); // the best one that follows him, or 0
    virtual void RS_updateActiveCameras() NAMED(PLAYERcameraManager__RS_updateActiveCameras); // looks which of his cameras are active now
    virtual void RS_update(float seconds) NAMED(PLAYERcameraManager__RS_update); // all of it for one frame
    virtual void RS_startCableCamera(int target, int node) NAMED(PLAYERcameraManager__RS_startCableCamera); // starts the one that shows his tow cable
    virtual void RS_endCableCamera() NAMED(PLAYERcameraManager__RS_endCableCamera); // that one gives way to the others
    virtual void RS_startBombCamera() NAMED(PLAYERcameraManager__RS_startBombCamera); // starts the one for his bombs
    virtual void RS_endBombCamera() NAMED(PLAYERcameraManager__RS_endBombCamera); // the one for his bombs gives way to the others
    // Starts the one that shows him when he has no health left. place: where he falls to; hit: what he has hit, or 0; kind: that of PLAYER::RS_getDeathKind.
    virtual void RS_startDeathCamera(const Vec3 *place, const GroundHit *hit, int kind) NAMED(PLAYERcameraManager__RS_startDeathCamera);
    // Starts the one that shows how his craft turns back at the end of the level's area.
    virtual void RS_startTurnbackCamera(const Transform *place) NAMED(PLAYERcameraManager__RS_startTurnbackCamera);
    virtual void RS_endTurnbackCamera() NAMED(PLAYERcameraManager__RS_endTurnbackCamera); // that one gives way to the others
    virtual void RS_startCockpitCamera() NAMED(PLAYERcameraManager__RS_startCockpitCamera); // starts the one in the cockpit
    virtual void RS_removeCockpitCamera() NAMED(PLAYERcameraManager__RS_removeCockpitCamera); // removes it. UNUSED
    virtual void RS_startAimingCamera() NAMED(PLAYERcameraManager__RS_startAimingCamera); // starts the one for aiming. UNUSED
    virtual void RS_removeAimingCamera() NAMED(PLAYERcameraManager__RS_removeAimingCamera); // removes it. UNUSED
    virtual void RS_startStartCamera() NAMED(PLAYERcameraManager__RS_startStartCamera); // starts the one for the start of a level
    virtual void RS_removeStartCamera() NAMED(PLAYERcameraManager__RS_removeStartCamera); // removes it. UNUSED
    // The one that shows how he changes to another craft gives way to the others.
    virtual void RS_endCraftSwitchCamera() NAMED(PLAYERcameraManager__RS_endCraftSwitchCamera);
    virtual int RS_isInZone(int zone) const NAMED(PLAYERcameraManager__RS_isInZone); // whether he is in this zone
    virtual int RS_isZoneKind(int kind); // whether it is the camera of a zone
    virtual void RS_updateZones(float seconds) NAMED(PLAYERcameraManager__RS_updateZones); // looks in which zones he is now
    // The cameras of zones that do not count now (see zone) give way to the others.
    virtual void RS_oldZoneCamerasGiveWay() NAMED(PLAYERcameraManager__RS_oldZoneCamerasGiveWay);
    virtual int RS_seesSphere(float radius, const Vec3 *center) NAMED(PLAYERcameraManager__RS_seesSphere); // whether his camera sees a sphere
    // follow_offset goes over to this in so many seconds.
    virtual void RS_setFollowOffset(const Vec3 *offset, float seconds) NAMED(PLAYERcameraManager__RS_setFollowOffset);
    CAMERA *RS_getActiveCamera() NAMED(PLAYERcameraManager__RS_getActiveCamera); // of any type: what he looks through now
    void RS_endChaseCamera() NAMED(PLAYERcameraManager__RS_endChaseCamera); // the chase camera gives way to the others, if there is one
};

struct PLAYERcamManAWing : PLAYERcameraManager {
    PLAYERcraftAWing *craft;

    PLAYERcamManAWing() NAMED(PLAYERcamManAWing__ctor);
    virtual ~PLAYERcamManAWing();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedupProgress();
    virtual void RS_init(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManAWing__RS_getDistance);
};

struct PLAYERcamManYWing : PLAYERcameraManager {
    PLAYERcraftYWing *craft;

    PLAYERcamManYWing() NAMED(PLAYERcamManYWing__ctor);
    virtual ~PLAYERcamManYWing();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initBombCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual int RS_canChangeFollowCamera();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManYWing__RS_getDistance);
};

struct PLAYERcamManImperialShuttle : PLAYERcameraManager {
    PLAYERcraftImperialShuttle *craft;

    PLAYERcamManImperialShuttle() NAMED(PLAYERcamManImperialShuttle__ctor);
    virtual ~PLAYERcamManImperialShuttle();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManImperialShuttle__RS_getDistance);
};

struct PLAYERcamManATST : PLAYERcameraManager {
    PLAYERcraftATST *craft;
    Vec3 look_angles;

    PLAYERcamManATST() NAMED(PLAYERcamManATST__ctor);
    virtual ~PLAYERcamManATST();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_hasControllerOffset(int kind);
    virtual void RS_reset();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual Vec3 *RS_getLookAngles();
};

struct PLAYERcamManBWing : PLAYERcameraManager {
    PLAYERcraftBWing *craft;

    PLAYERcamManBWing() NAMED(PLAYERcamManBWing__ctor);
    virtual ~PLAYERcamManBWing();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_hasControllerOffset(int kind);
    virtual int RS_hasTargetOffset(int kind);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManBWing__RS_getDistance);
};

struct PLAYERcamManCloudCar : PLAYERcameraManager {
    PLAYERcraftCloudCar *craft;

    PLAYERcamManCloudCar() NAMED(PLAYERcamManCloudCar__ctor);
    virtual ~PLAYERcamManCloudCar();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManCloudCar__RS_getDistance);
};

struct PLAYERcamManSnowSpeeder : PLAYERcameraManager {
    PLAYERcraftSnowSpeeder *craft;

    PLAYERcamManSnowSpeeder() NAMED(PLAYERcamManSnowSpeeder__ctor);
    virtual ~PLAYERcamManSnowSpeeder();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initBombCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManSnowSpeeder__RS_getDistance);
};

struct PLAYERcamManTieFighter : PLAYERcameraManager {
    PLAYERcraftTieFighter *craft;

    PLAYERcamManTieFighter() NAMED(PLAYERcamManTieFighter__ctor);
    virtual ~PLAYERcamManTieFighter();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManTieFighter__RS_getDistance);
};

struct PLAYERcamManTieInterceptor : PLAYERcameraManager {
    PLAYERcraftTieInterceptor *craft;

    PLAYERcamManTieInterceptor() NAMED(PLAYERcamManTieInterceptor__ctor);
    virtual ~PLAYERcamManTieInterceptor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManTieInterceptor__RS_getDistance);
};

struct PLAYERcamManSkyHopper : PLAYERcameraManager {
    PLAYERcraftSkyHopper *craft;

    PLAYERcamManSkyHopper() NAMED(PLAYERcamManSkyHopper__ctor);
    virtual ~PLAYERcamManSkyHopper();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initBombCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_canChangeFollowCamera();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManSkyHopper__RS_getDistance);
};

struct PLAYERcamManTieBomber : PLAYERcameraManager {
    PLAYERcraftTieBomber *craft;

    PLAYERcamManTieBomber() NAMED(PLAYERcamManTieBomber__ctor);
    virtual ~PLAYERcamManTieBomber();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initBombCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual int RS_canChangeFollowCamera();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManTieBomber__RS_getDistance);
};

struct PLAYERcamManTieHunter : PLAYERcameraManager {
    PLAYERcraftTieHunter *craft;

    PLAYERcamManTieHunter() NAMED(PLAYERcamManTieHunter__ctor);
    virtual ~PLAYERcamManTieHunter();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManTieHunter__RS_getDistance);
};

struct PLAYERcamManJSF : PLAYERcameraManager {
    PLAYERcraftJSF *craft;

    PLAYERcamManJSF() NAMED(PLAYERcamManJSF__ctor);
    virtual ~PLAYERcamManJSF();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedupProgress();
    virtual void RS_init(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManJSF__RS_getDistance);
};

struct PLAYERcamManXWing : PLAYERcameraManager {
    PLAYERcraftXWing *craft;

    PLAYERcamManXWing() {}
    virtual ~PLAYERcamManXWing();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
};

// Of the guns that a player can sit at, and of two vehicles.
struct PLAYERcraftImperialShuttleGun;
struct PLAYERcraftImperialTripodGun;
struct PLAYERcraftMilleniumFalconGun;
struct PLAYERcraftMilleniumFalconMiniGun;
struct PLAYERcraftATATGun;
struct PLAYERcraftSpeederBike;
struct PLAYERcraftLandSpeeder;

struct PLAYERcamManImperialShuttleGun : PLAYERcameraManager {
    PLAYERcraftImperialShuttleGun *craft;

    PLAYERcamManImperialShuttleGun() NAMED(PLAYERcamManImperialShuttleGun__ctor);
    virtual ~PLAYERcamManImperialShuttleGun();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_canChase();
    virtual int RS_canChangeFollowCamera();
    virtual int RS_canUseCockpit();
    virtual void RS_init(PLAYER *player);
    virtual void RS_createTargetFinder();
    virtual float RS_getSpeedFactor();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManImperialShuttleGun__RS_getDistance);
    virtual void RS_startCamera(int kind, float unk_f1, int uses_start_camera);
};

struct PLAYERcamManImperialTripodGun : PLAYERcameraManager {
    PLAYERcraftImperialTripodGun *craft;

    PLAYERcamManImperialTripodGun() NAMED(PLAYERcamManImperialTripodGun__ctor);
    virtual ~PLAYERcamManImperialTripodGun();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_canChase();
    virtual int RS_canChangeFollowCamera();
    virtual int RS_canUseCockpit();
    virtual void RS_init(PLAYER *player);
    virtual void RS_createTargetFinder();
    virtual float RS_getSpeedFactor();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManImperialTripodGun__RS_getDistance);
    virtual void RS_startCamera(int kind, float unk_f1, int uses_start_camera);
};

struct PLAYERcamManMilleniumFalconGun : PLAYERcameraManager {
    PLAYERcraftMilleniumFalconGun *craft;

    PLAYERcamManMilleniumFalconGun() NAMED(PLAYERcamManMilleniumFalconGun__ctor);
    virtual ~PLAYERcamManMilleniumFalconGun();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_canChase();
    virtual int RS_canChangeFollowCamera();
    virtual int RS_canUseCockpit();
    virtual void RS_init(PLAYER *player);
    virtual void RS_createTargetFinder();
    virtual float RS_getSpeedFactor();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManMilleniumFalconGun__RS_getDistance);
    virtual void RS_startCamera(int kind, float unk_f1, int uses_start_camera);
};

struct PLAYERcamManMilleniumFalconMiniGun : PLAYERcameraManager {
    PLAYERcraftMilleniumFalconMiniGun *craft;

    PLAYERcamManMilleniumFalconMiniGun() NAMED(PLAYERcamManMilleniumFalconMiniGun__ctor);
    virtual ~PLAYERcamManMilleniumFalconMiniGun();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_canChase();
    virtual int RS_canChangeFollowCamera();
    virtual int RS_canUseCockpit();
    virtual void RS_init(PLAYER *player);
    virtual void RS_createTargetFinder();
    virtual float RS_getSpeedFactor();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManMilleniumFalconMiniGun__RS_getDistance);
    virtual void RS_startCamera(int kind, float unk_f1, int uses_start_camera);
};

struct PLAYERcamManATATGun : PLAYERcameraManager {
    PLAYERcraftATATGun *craft;

    PLAYERcamManATATGun() NAMED(PLAYERcamManATATGun__ctor);
    virtual ~PLAYERcamManATATGun();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_canChase();
    virtual int RS_canChangeFollowCamera();
    virtual int RS_canUseCockpit();
    virtual void RS_init(PLAYER *player);
    virtual void RS_createTargetFinder();
    virtual float RS_getSpeedFactor();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManATATGun__RS_getDistance);
    virtual void RS_startCamera(int kind, float unk_f1, int uses_start_camera);
};

struct PLAYERcamManSpeederBike : PLAYERcameraManager {
    PLAYERcraftSpeederBike *craft;

    PLAYERcamManSpeederBike() NAMED(PLAYERcamManSpeederBike__ctor);
    virtual ~PLAYERcamManSpeederBike();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedupProgress();
    virtual void RS_init(PLAYER *player);
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManSpeederBike__RS_getDistance);
};

struct PLAYERcamManLandSpeeder : PLAYERcameraManager {
    PLAYERcraftLandSpeeder *craft;

    PLAYERcamManLandSpeeder() NAMED(PLAYERcamManLandSpeeder__ctor);
    virtual ~PLAYERcamManLandSpeeder();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedupProgress();
    virtual void RS_init(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManLandSpeeder__RS_getDistance);
};

struct PLAYERcamManMilleniumFalcon : PLAYERcameraManager {
    PLAYERcraftMilleniumFalcon *craft;
    int was_hint_shown; // see RS_startChaseCamera

    PLAYERcamManMilleniumFalcon() NAMED(PLAYERcamManMilleniumFalcon__ctor);
    virtual ~PLAYERcamManMilleniumFalcon();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedupProgress();
    virtual void RS_init(PLAYER *player);
    virtual void RS_createTargetFinder();
    virtual int RS_canChase();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual void RS_startChaseCamera(int target);
    virtual int RS_usesCameraControls();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManMilleniumFalcon__RS_getDistance);
};

struct PLAYERcamManNSF : PLAYERcameraManager {
    PLAYERcraftNSF *craft;

    PLAYERcamManNSF() NAMED(PLAYERcamManNSF__ctor);
    virtual ~PLAYERcamManNSF();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManNSF__RS_getDistance);
};

struct PLAYERcamManRudi : PLAYERcameraManager {
    PLAYERcraftRudi *craft;

    PLAYERcamManRudi() {}
    virtual ~PLAYERcamManRudi();
    virtual float RS_getSpeedFactor();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManRudi__RS_getDistance);
};

struct PLAYERcamManSlave : PLAYERcameraManager {
    PLAYERcraftSlave *craft;

    PLAYERcamManSlave() NAMED(PLAYERcamManSlave__ctor);
    virtual ~PLAYERcamManSlave();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManSlave__RS_getDistance);
};

struct PLAYERcamManTieVader : PLAYERcameraManager {
    PLAYERcraftTieVader *craft;

    PLAYERcamManTieVader() NAMED(PLAYERcamManTieVader__ctor);
    virtual ~PLAYERcamManTieVader();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual float RS_getSpeedFactor();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManTieVader__RS_getDistance);
};

struct PLAYERcamManLuke : PLAYERcameraManager {
    PLAYERactorLuke *actor;
    float used_distance; // what RS_playerGetDistance gives: distance, or a smaller one with PLAYERS_NEAR_CAMERA
    Vec3 look_angles; // what RS_getLookAngles gives: always 0

    PLAYERcamManLuke() NAMED(PLAYERcamManLuke__ctor);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManLuke__RS_getDistance);
    virtual ~PLAYERcamManLuke();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual Vec3 *RS_getLookAngles();
    virtual PLAYERcamera *RS_createFollowCamera();
};

struct PLAYERcamManDarthVader : PLAYERcameraManager {
    PLAYERactorDarthVader *actor;
    float used_distance; // what RS_playerGetDistance gives: distance, or a smaller one with PLAYERS_NEAR_CAMERA
    Vec3 look_angles; // what RS_getLookAngles gives: always 0

    PLAYERcamManDarthVader() NAMED(PLAYERcamManDarthVader__ctor);
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManDarthVader__RS_getDistance);
    virtual ~PLAYERcamManDarthVader();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual Vec3 *RS_getLookAngles();
    virtual PLAYERcamera *RS_createFollowCamera();
};

struct PLAYERcamManTaunTaun : PLAYERcameraManager {
    PLAYERactorTaunTaun *actor;
    float used_distance; // what RS_playerGetDistance gives: distance, smaller the more his camera sees
    Vec3 look_angles; // what RS_getLookAngles gives: always 0

    PLAYERcamManTaunTaun() NAMED(PLAYERcamManTaunTaun__ctor);
    virtual void RS_initFollowCamera(CAMERAfollow *camera) NAMED(PLAYERcamManTaunTaun__RS_initFollowCamera);
    virtual ~PLAYERcamManTaunTaun();
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual Vec3 *RS_getLookAngles();
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual float RS_playerGetDistance() NAMED(PLAYERcamManTaunTaun__RS_getDistance);
};

#endif

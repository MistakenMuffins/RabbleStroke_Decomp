#ifndef CAMERA_H
#define CAMERA_H

#include "system/array.h"
#include "system/list.h"
#include "camera/breadcrumb.h"
#include "collision/clsn.h"
#include "math/path_line.h"
#include "physics/physics.h"
#include "camera/player_camera.h"
#include "player/tag_point.h"

struct L3Dobject;
struct ViewCamera;

enum { CAMERA_TYPE_TRACK = 1, CAMERA_TYPE_CHASE = 2, CAMERA_TYPE_BLEND = 3, CAMERA_TYPE_PLAYER = 4 }; // CHASE: CAMERAfollow itself, PLAYERcameraChase and Cable

// The flags of a camera.
enum {
    CAMERA_ENABLED = 1, // a viewport only takes a camera that is
    CAMERA_LOCKED = 2, // it cannot be removed yet
    CAMERA_REMOVE_LATER = 4,
    CAMERA_REMOVED = 8,
    CAMERA_UPDATE_LAST = 0x10, // its update comes after that of the cameras without this flag
    CAMERA_REMOVE_AFTER_USE = 0x20 // it is removed when it stops being the active camera
};

struct CAMERAblend;

// What a camera sees.
struct CameraLens {
    float fov; // how much it sees, in degrees
    float fov_factor; // the renderer gets fov * fov_factor
    float aspect; // 4 / 3 at first
    float near_distance; // nothing nearer than this is drawn
    float far_distance; // UNUSED: the renderer does not get it
    int is_letterboxed; // not 0 while the player is in a special shot of this camera, which has a display mode of its own; PLAYER::RS_endCameraShot clears it
    unsigned char motion_blur_scale; // the renderer gets these two
    unsigned char motion_blur_bias;
    int is_shaken; // the shaking of the viewport moves it too
};

// How the blends to a camera and away from it are: how long they take, and modes that CAMERAblend takes over from the camera that it
// goes to (field_80 to uses_velocity).
struct CameraBlendTimes {
    float blend_time; // how long the blend to this camera takes; 0: none
    int field_80; // UNUSED: CAMERAblend copies it to unk_f54, which nothing reads
    int move_mode; // see BLEND_MOVE_STRAIGHT
    int turn_mode; // see BLEND_TURN_QUATERNION
    int uses_velocity; // see CAMERAblend
    float blend_out_time; // the same for the blend away from it, if it has a time of its own for that
    int has_blend_out_time;
};

struct CAMERA {
    int is_ready; // 1 after RS_init, 0 again when it is deleted
    int type; // see CAMERA_TYPE_BLEND
    int id;
    int flags;
    int priority; // a viewport takes the camera with the highest one
    float unk_14; // 1 at first
    CameraLens lens;
    Transform transform;
    CameraBlendTimes blend;
    int is_blend_to; // a blend to this camera is on its way
    int is_blend_from; // a blend away from it

    const Transform &RS_getTransform() const { return transform; }

    CAMERA() NAMED(CAMERA__ctor);
    CAMERA(const CAMERA &other) NAMED(CAMERA__ctor2);
    virtual CAMERA *RS_clone() NAMED(CAMERA__RS_clone); // gives a copy of it with an id of its own
    virtual void RS_onCloned(); // called for the copy; nothing to do for most of them
    virtual void RS_delete() NAMED(CAMERA__RS_delete); // deletes it
    virtual int RS_init() NAMED(CAMERA__RS_init); // called after it was made: sets it up; returns 1
    virtual int RS_isKind(int kind) NAMED(CAMERA__RS_isKind); // whether it is a camera of the player of this kind (see PLAYER_CAMERA_COCKPIT)
    virtual int RS_isEnabled() NAMED(CAMERA__RS_isEnabled); // whether it is enabled
    virtual void RS_setEnabled(int is_enabled) NAMED(CAMERA__RS_setEnabled); // enables it, or not
    virtual int RS_getPriority() NAMED(CAMERA__RS_getPriority); // gives its priority
    virtual void RS_setPriority(int new_priority) NAMED(CAMERA__RS_setPriority); // sets it
    virtual int RS_getDefaultPriority() NAMED(CAMERA__RS_getDefaultPriority); // the priority that it has at first
    virtual float unk_58() NAMED(fn_7F3F68E8); // gives unk_14
    virtual void unk_60(float unk_f1) NAMED(fn_7F3F68F0); // sets it
    virtual void RS_resetTransform() NAMED(CAMERA__RS_resetTransform); // puts it back to where it was at first, also its priority
    virtual void RS_resetLens() NAMED(CAMERA__RS_resetLens); // the same for what it sees
    virtual void RS_resetBlendTimes() NAMED(CAMERA__RS_resetBlendTimes); // and for its blends
    virtual void RS_reset() NAMED(CAMERA__RS_reset); // all three
    virtual void unk_88() NAMED(fn_7F3F68F8); // calls RS_resetBlendTimes
    virtual float unk_90() NAMED(fn_7F3F6E9C); // sets unk_14 to its first value and returns it
    // These two turn a transform towards a place or an object. If transform is 0, it is the camera's own. up is not the up axis that it gets: that
    // stays as near to its old one as it can. up is only compared with the new direction: if they are almost parallel, the axes first turn by about 90
    // degrees. If it is 0, that is the up axis of the camera itself, even if another transform turns. offset: from the object, in its own axes; may
    // be 0.
    virtual void RS_lookAt(const Vec3 *place, Transform *transform, const Vec3 *up) NAMED(CAMERA__RS_lookAt);
    virtual void RS_lookAtObject(int object_handle, Transform *transform, const Vec3 *up, const Vec3 *offset, int is_middle) NAMED(CAMERA__RS_lookAtObject);
    // Turns transform (0: its own) to the place of target, 99% of the way at once. Then it rolls until its up axis stands like that of target: with
    // rolls_slowly only by the part that RS_getTurnPart gives, else all the way. Right at that place it takes the axes of target.
    virtual void RS_lookAtSmoothly(const Transform *target, Transform *transform, int rolls_slowly, float seconds) NAMED(CAMERA__RS_lookAtSmoothly);
    virtual float RS_getTurnPart(float angle, float seconds); // which part of its roll, angle in degrees, RS_lookAtSmoothly turns in this frame; here all of it
    virtual void RS_removeRoll(Transform *transform) NAMED(CAMERA__RS_removeRoll); // no longer lets it lean to the side; 0: the camera's own
    // Whether nothing is between it and a place or an object, within this radius around the line. types and hidden_handles: as for RS_collideSweepRef.
    virtual int RS_canSeePlace(const Vec3 *place, const Transform *transform, float radius, const int *hidden_handles, int hidden_count, const int *types,
        int type_count) NAMED(CAMERA__RS_canSeePlace);
    virtual int RS_canSeeObject(int object_handle, const Transform *transform, const Vec3 *offset, float radius, int is_middle, const int *hidden_handles,
        int hidden_count, const int *types, int type_count) NAMED(CAMERA__RS_canSeeObject);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result) NAMED(CAMERA__RS_getIdealTransform); // copies source, or its own if that is 0
    virtual void RS_jumpToIdealTransform() NAMED(CAMERA__RS_jumpToIdealTransform); // moves it to what RS_getIdealTransform gives
    virtual void RS_onActivated(CAMERA *previous); // it becomes the active camera instead of previous, which may be 0
    virtual void RS_onDeactivated(CAMERA *next); // next becomes the active camera instead of it
    virtual void RS_onBlendStart(CAMERAblend *blend) NAMED(CAMERA__RS_onBlendStart); // a blend to it or away from it starts
    virtual void RS_onBlendEnd(CAMERAblend *blend) NAMED(CAMERA__RS_onBlendEnd); // and ends
    virtual void RS_update(float seconds); // for one frame
    virtual void RS_applyToView(ViewCamera *view_camera) NAMED(CAMERA__RS_applyToView); // sets the camera of a view to what it sees
    virtual ~CAMERA();

    int RS_getId() const { return id; }
    int RS_isBlending() const { return is_blend_to || is_blend_from; }

    // Removes it now, or later if it is locked.
    void RS_remove()
    {
        if (!(flags & CAMERA_LOCKED)) {
            flags |= CAMERA_REMOVED;
            RS_delete();
        } else {
            flags |= CAMERA_REMOVE_LATER;
        }
    }

    inline void RS_setTransform(const Transform *new_transform); // moves it there

    // The others come first from now on, and it is removed when it is not used any more.
    void RS_giveWay()
    {
        RS_setPriority(0);
        flags |= CAMERA_REMOVE_AFTER_USE;
    }
};

enum {
    TRACK_TURN_TO_PLACE = 0, // looks at the target
    TRACK_TURN_SLOWLY = 1, // the same with RS_lookAtSmoothly: it also rolls slowly until its up axis stands like that of the target
    TRACK_TURN_WITH_TARGET = 2 // looks the same way as the target
};

// CAMERAtrack::smooth_turn_mode: how much of the turn that turn_mode asks for is done in one frame (RS_smoothTurn).
enum {
    SMOOTH_TURN_NOT = 0, // all of it
    SMOOTH_TURN_DIRECTLY = 1, // at most turn_rate degrees per second, with RS_transformTurnLike
    SMOOTH_TURN_AXIS = 2, // the same with RotationBlend
    SMOOTH_TURN_PART = 3, // turn_rate is the part of the way that it turns in each frame, 0 to 1
    SMOOTH_TURN_ROLL = 4 // all of it, and then RS_removeRollSlowly
};

// A camera that looks at a target.
struct CAMERAtrack : CAMERA {
    int turns_to_target; // else RS_updateRotation leaves its axes as they are
    int turn_mode; // see TRACK_TURN_TO_PLACE
    int smooth_turn_mode; // see SMOOTH_TURN_NOT
    TAGpoint target;
    float turn_rate; // how fast it turns, in degrees per second: 90 at first; with SMOOTH_TURN_PART a part of the way
    float unk_2f8; // UNUSED: 90 at first, only copied
    float current_turn_rate; // what RS_getTurnRate gave in this frame
    Vec3 fixed_direction; // the direction for RS_turnToFixedDirection, in the axes of the target; forward at first
    int has_fixed_direction; // whether RS_turnToFixedDirection does something. UNUSED: nothing sets it
    // Its new transform, or with has_fixed_direction the one before RS_turnToFixedDirection: the stick of a player goes by its axes.
    Transform unfixed_transform;
    int shortens_steep_offset; // the target's offset gets shorter the further up or down that points, see RS_updateRotation
    int removes_roll; // it slowly stops leaning to the side
    int has_angle_limits; // whether RS_limitAngles keeps its angles within the next two, in degrees
    Vec3 low_angles;
    Vec3 high_angles;
    float free_heading; // in degrees: so far the target may be off to the side before it turns, see RS_getLookPlace
    float free_pitch; // the same up and down

    CAMERAtrack() NAMED(CAMERAtrack__ctor);
    CAMERAtrack(const CAMERAtrack &other) NAMED(CAMERAtrack__ctor2);
    virtual CAMERA *RS_clone() NAMED(CAMERAtrack__RS_clone);
    virtual void RS_delete() NAMED(CAMERAtrack__RS_delete);
    virtual int RS_init() NAMED(CAMERAtrack__RS_init);
    virtual void RS_reset() NAMED(CAMERAtrack__RS_reset);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result) NAMED(CAMERAtrack__RS_getIdealTransform); // also turns the result towards the target
    virtual void RS_update(float seconds) NAMED(CAMERAtrack__RS_update);
    virtual void RS_resetTracking() NAMED(CAMERAtrack__RS_resetTracking); // sets its own fields to their first values
    virtual TAGpoint *RS_getTargetConst() NAMED(CAMERAtrack__RS_getTargetConst); // what it looks at, or 0: here the same as RS_getTarget
    virtual TAGpoint *RS_getTarget() NAMED(CAMERAtrack__RS_getTarget); // what it looks at, or 0
    virtual void RS_setTarget(const TAGpoint &point) NAMED(CAMERAtrack__RS_setTarget); // sets it
    virtual int RS_getShortensSteepOffset() NAMED(CAMERAtrack__RS_getShortensSteepOffset); // gives shortens_steep_offset
    virtual void RS_setShortensSteepOffset(int is_on) NAMED(CAMERAtrack__RS_setShortensSteepOffset); // sets it
    virtual int RS_getRemovesRoll() NAMED(CAMERAtrack__RS_getRemovesRoll); // gives removes_roll
    virtual void RS_setRemovesRoll(int is_on) NAMED(CAMERAtrack__RS_setRemovesRoll); // sets it
    virtual void RS_setUsesSecondPoint(int is_on) NAMED(CAMERAtrack__RS_setUsesSecondPoint); // nothing to do here
    virtual void RS_updateTarget(float seconds) NAMED(CAMERAtrack__RS_updateTarget); // moves the target, for one frame
    virtual void RS_getTargetTransform(Transform *result) NAMED(CAMERAtrack__RS_getTargetTransform); // where RS_getTargetConst is; its own transform if there is none
    // How fast RS_smoothTurn turns, with the same two transforms; here always turn_rate.
    virtual float RS_getTurnRate(const Transform *start, const Transform *transform) NAMED(CAMERAtrack__RS_getTurnRate);
    // Copies source to result and turns that around up until it looks in this direction, but not further up or down than before. direction and up are
    // in the axes of target. Does nothing at all if seconds is 0. UNUSED: unk_f2, which RS_turnToFixedDirection sets to 180.
    virtual void RS_turnToDirection(const Transform *source, Transform *target, const Vec3 *direction, const Vec3 *up, Transform *result, float seconds,
        float unk_f2) NAMED(CAMERAtrack__RS_turnToDirection);
    // For a player: the way from him to the ground below him, at most 2.3 down; else 0.
    virtual void RS_getGroundOffset(Vec3 *offset) NAMED(CAMERAtrack__RS_getGroundOffset);
    // Where it looks: at the target, but free_heading degrees less to the side and free_pitch less up or down than that is.
    virtual void RS_getLookPlace(float seconds, const Transform *target, Transform *transform, Vec3 *place) NAMED(CAMERAtrack__RS_getLookPlace);
    // Stops leaning to the side: at once if it looks up or down by less than 45 degrees, else slowly.
    virtual void RS_removeRollSlowly(float seconds, Transform *transform) NAMED(CAMERAtrack__RS_removeRollSlowly);
    // These two change transform, which is never 0. The first one keeps its angles within the limits (see has_angle_limits); it does not use
    // seconds or old_transform, for which RS_updateRotation gives it the camera's own. The second one turns it towards the target (see turn_mode).
    virtual void RS_limitAngles(float seconds, const Transform *old_transform, Transform *transform) NAMED(CAMERAtrack__RS_limitAngles);
    virtual void RS_turnToTarget(float seconds, const Transform *target, Transform *transform) NAMED(CAMERAtrack__RS_turnToTarget);
    // RS_turnToDirection with fixed_direction, if has_fixed_direction is set. For one frame; RS_updateRotation gives it the camera's new transform as
    // source and result, and that of RS_getTargetTransform as target.
    virtual void RS_turnToFixedDirection(float seconds, const Transform *source, Transform *target, Transform *result) NAMED(CAMERAtrack__RS_turnToFixedDirection);
    // Makes a turn slower: start is how the camera was turned until now, transform how it wants to be turned. transform gets a turn in between, see
    // smooth_turn_mode.
    virtual void RS_smoothTurn(float seconds, const Transform *start, Transform *transform) NAMED(CAMERAtrack__RS_smoothTurn);
    virtual void RS_updateRotation(float seconds) NAMED(CAMERAtrack__RS_updateRotation); // the work for one frame that all cameras with a target have
    virtual ~CAMERAtrack();
};

// How a camera with is_height_fixed gets its height.
enum FollowHeight {
    FOLLOW_HEIGHT_FIXED, // height itself
    FOLLOW_HEIGHT_OVER_GROUND, // height over the ground below the camera
    FOLLOW_HEIGHT_OVER_TARGET // height over the target
};

// CAMERAfollow::follow_mode: how it gets to the place where its controller wants it.
enum {
    FOLLOW_NOT = 0, // it stays where it is
    FOLLOW_CHASE = 1, // CAMERAfollow::RS_followChase
    FOLLOW_SPRING = 2, // RS_followSpring
    FOLLOW_CONTROLLER = 3, // it is always there
    FOLLOW_BEHIND = 4, // RS_followBehind
    FOLLOW_LINE = 5 // it moves along a line
};

// CAMERAfollow::line_mode: where on its line a camera with FOLLOW_LINE wants to be.
enum {
    FOLLOW_LINE_AT_DISTANCE = 0, // follow_distance away from its target
    FOLLOW_LINE_TWO_POINTS = 1, // as far along the line as its target is on the way from line_start_point to line_end_point
    FOLLOW_LINE_THREE_POINTS = 2 // the same with line_middle_point between the two
};

// CAMERAfollow::line_start_choice: where on the line it starts.
enum {
    LINE_START_AT_PLACE = 0, // at the place of the line that is next to its target, or to a point up to follow_distance away from that
    LINE_START_AT_NEARER_END = 1 // at the end that is nearer to its target
};

// A camera that also moves with a target: its controller.
struct CAMERAfollow : CAMERAtrack {
    int follow_mode; // how it follows: FOLLOW_...
    int is_time_smoothed; // see RS_smoothFrameTime
    int is_distance_limited; // whether RS_limitDistance does something
    float follow_speed; // in metres per second: full_follow_speed times a factor, see PLAYERcamera::RS_setSpeedFactor
    float full_follow_speed;
    float unk_394; // UNUSED: 40 at first, only copied
    float unk_398; // UNUSED: RS_setSpeeds and others set it, but nothing reads it
    float follow_distance; // how far it stays away; everything that uses it takes it times distance_factor
    float distance_factor;
    float distance_slack; // RS_limitDistance starts to pull when it is too far away by this part of the distance, and pulls fully at twice that
    float spring_stiffness; // these two are for RS_followSpring: how strongly it goes back to its distance
    float spring_damping; // and how much the target's movement counts
    int orbits_oncoming_target; // whether RS_orbitOncomingTarget does something
    Vec3 orbit_direction; // the direction that it goes to then, in the axes of its target
    float oncoming_time; // for how many seconds the target has come towards it
    int has_instant_speed; // it always has the speed that it needs at once, for RS_followChase
    int is_pitch_limited; // see RS_limitPitch
    float max_pitch; // the largest angle for that, in degrees
    TAGpoint controller; // what it follows: where it wants to be, or what it keeps its distance from
    int follows_target_way; // whether RS_followChase goes along with the movement of its target
    int checks_target_sight; // whether it looks for the next two
    float unseen_time; // for how many seconds it has not seen its target
    Transform last_seen_target; // where that was when it saw it last
    float min_ground_distance; // for RS_keepOverGround
    int is_kept_over_ground; // see RS_keepOverGround
    int is_height_fixed; // it keeps to the height that height_mode gives
    int height_mode; // see FOLLOW_HEIGHT_FIXED
    float height;
    float last_seconds; // how long the last frame took: see RS_smoothFrameTime
    int follows_crumbs; // whether it goes the same way as its target went: see crumbs
    BREADcrumbHandler crumbs; // where its target has been
    int unk_720; // UNUSED: always 0
    int line_mode; // see FOLLOW_LINE_AT_DISTANCE
    PathLine line; // for a camera that keeps to a line
    int follows_line_forward; // which way it goes along line: 1 from the beginning to the end, 0 from the end to the beginning
    TAGpoint line_start_point; // for line_mode; without a place of their own they are the start, the end and the middle of the line
    TAGpoint line_end_point;
    TAGpoint line_middle_point;
    int line_start_choice; // see LINE_START_AT_PLACE
    int varies_line_distance; // with FOLLOW_LINE_THREE_POINTS: it goes further away, while its target looks back
    PHYSICSspring1D spring; // UNUSED: only copied
    CLSNhandler *collision_handler; // finds out where it ends up when it runs into something, or 0
    int moves_with_collision; // whether RS_moveWithCollision uses that
    int shortens_controller_offset; // see RS_updateController
    float controller_offset_part; // this part of the controller's offset is used
    int waits_when_ahead; // it does not move while RS_isAheadOfTarget

    int RS_getLineMode() const { return line_mode; }

    CAMERAfollow() NAMED(CAMERAfollow__ctor);
    CAMERAfollow(const CAMERAfollow &other) NAMED(CAMERAfollow__ctor2);
    CAMERAfollow &operator=(const CAMERAfollow &other) NAMED(__as__12CAMERAfollowRC12CAMERAfollow);
    virtual CAMERA *RS_clone() NAMED(CAMERAfollow__RS_clone);
    virtual void RS_reset() NAMED(CAMERAfollow__RS_reset);
    virtual void RS_onCloned() NAMED(CAMERAfollow__RS_onCloned);
    virtual void RS_delete() NAMED(CAMERAfollow__RS_delete); // also what is in collision_handler
    virtual int RS_init() NAMED(CAMERAfollow__RS_init);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result) NAMED(CAMERAfollow__RS_getIdealTransform); // also puts it where follow_mode wants it
    virtual void RS_update(float seconds) NAMED(CAMERAfollow__RS_update);
    virtual void RS_resetCollisionHandler() NAMED(CAMERAfollow__RS_resetCollisionHandler); // sets collision_handler and moves_with_collision to 0
    virtual void RS_freeCollisionHandler() NAMED(CAMERAfollow__RS_freeCollisionHandler); // deletes what is in collision_handler
    virtual CLSNhandler *RS_getCollisionHandler() NAMED(CAMERAfollow__RS_getCollisionHandler); // gives collision_handler
    virtual CLSNhandler *RS_getCollisionHandlerConst() const NAMED(CAMERAfollow__RS_getCollisionHandlerConst); // the same
    virtual void RS_setCollisionHandler(CLSNhandler *handler) NAMED(CAMERAfollow__RS_setCollisionHandler); // sets it
    virtual void RS_resetFollowing() NAMED(CAMERAfollow__RS_resetFollowing); // sets its own fields to their first values
    // Whether it is in front of the other one, by the way that that moves; always 0 without waits_when_ahead.
    virtual int RS_isAheadOfTarget(const Transform *transform, const Transform *other) NAMED(CAMERAfollow__RS_isAheadOfTarget);
    virtual void RS_limitDistance(const Vec3 *target, Vec3 *place) NAMED(CAMERAfollow__RS_limitDistance); // pulls place nearer to target, if it is too far from there
    // Moves its controller; with shortens_controller_offset nearer to its object while something is where the camera flies to.
    virtual void RS_updateController(float seconds) NAMED(CAMERAfollow__RS_updateController);
    // Where its controller is; its own transform if there is none. UNUSED: unk_r5.
    virtual void RS_getControllerTransform(Transform *result, int unk_r5) NAMED(CAMERAfollow__RS_getControllerTransform);
    virtual void RS_getOldControllerTransform(Transform *result) NAMED(CAMERAfollow__RS_getOldControllerTransform); // the same for the place where the controller was before
    // Turns a place around center until it is in this direction from there, but at most by this speed (degrees per second). direction is in the axes of center.
    virtual void RS_orbit(float seconds, const Transform *place, const Transform *center, const Vec3 *direction, Vec3 *result, float speed) NAMED(CAMERAfollow__RS_orbit);
    // The same, but only around up, also in the axes of center: it stays as far above or below as it was.
    virtual void RS_orbitAroundAxis(float seconds, const Transform *place, const Transform *center, const Vec3 *direction, const Vec3 *up, float speed, Vec3 *result)
        NAMED(CAMERAfollow__RS_orbitAroundAxis);
    // Makes the change from the last frame's time to a longer one smooth: returns the time to use, and moves new_place back to fit.
    virtual float RS_smoothFrameTime(float seconds, const Vec3 *old_place, Vec3 *new_place) NAMED(CAMERAfollow__RS_smoothFrameTime);
    // The ways to follow, for FOLLOW_CHASE, FOLLOW_SPRING and FOLLOW_BEHIND. transform: the camera, target: what it follows, old_target: where that was
    // before. way: gets how fast it moves, per second.
    virtual void RS_followChase(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way) NAMED(CAMERAfollow__RS_followChase);
    virtual void RS_followSpring(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way) NAMED(CAMERAfollow__RS_followSpring);
    virtual void RS_followBehind(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way) NAMED(CAMERAfollow__RS_followBehind);
    virtual void RS_followTarget(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way) NAMED(CAMERAfollow__RS_followTarget); // the one of them that is in use
    // Gives a place that is not further up or down from center than max_pitch degrees, if is_pitch_limited is set and nothing is between the two there.
    virtual void RS_limitPitch(float seconds, const Vec3 *place, const Vec3 *center, Vec3 *result) NAMED(CAMERAfollow__RS_limitPitch);
    virtual void RS_keepOverGround(const Vec3 *place, Vec3 *result) NAMED(CAMERAfollow__RS_keepOverGround); // the same place, but not nearer to the ground than min_ground_distance
    virtual float RS_getFixedHeight(const Transform *transform, const Transform *target) NAMED(CAMERAfollow__RS_getFixedHeight); // see height_mode
    virtual void RS_updateTargetSight(float seconds, const Transform *transform, const Transform *target) NAMED(CAMERAfollow__RS_updateTargetSight); // looks whether it can see its target (see unseen_time)
    virtual int RS_followCrumbs(float seconds, const Transform *target) NAMED(CAMERAfollow__RS_followCrumbs); // goes the way that its target went, if follows_crumbs is set; returns whether it did
    // Keeps place high enough. It does not use seconds and the two velocities.
    virtual void RS_keepHighEnough(float seconds, const Transform *transform, const Vec3 *velocity, const Transform *target, Vec3 *place, Vec3 *new_velocity)
        NAMED(CAMERAfollow__RS_keepHighEnough);
    // Goes around a target that has come towards it for a second, until it is in orbit_direction from there (see orbits_oncoming_target).
    virtual void RS_orbitOncomingTarget(float seconds, const Transform *transform, const Transform *target, Vec3 *place) NAMED(CAMERAfollow__RS_orbitOncomingTarget);
    // Moves from old to wanted, or as far as collision_handler lets it.
    virtual void RS_moveWithCollision(float seconds, const Transform *old, const Transform *wanted, Transform *result) NAMED(CAMERAfollow__RS_moveWithCollision);
    // The way to follow for FOLLOW_LINE.
    virtual void RS_followLine(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Transform *result) NAMED(CAMERAfollow__RS_followLine);
    virtual void RS_updatePosition(float seconds) NAMED(CAMERAfollow__RS_updatePosition); // follows its target, for one frame
    virtual ~CAMERAfollow();

    void RS_fixHeight(int new_mode, const Transform *transform, const Transform *target) NAMED(CAMERAfollow__RS_fixHeight); // keeps to the height that it has now
    float RS_getDistanceFactor() NAMED(CAMERAfollow__RS_getDistanceFactor); // gives distance_factor
    // Moves a value for distance_factor towards another one, by 0.5 in every second.
    static void RS_moveDistanceFactor(float &value, float wanted, float seconds)
    {
        if (wanted < value) {
            value -= seconds * 0.5f;
            if (value < wanted)
                value = wanted;
        } else if (wanted > value) {
            value += seconds * 0.5f;
            if (value > wanted)
                value = wanted;
        }
    }
    TAGpoint *RS_getController() { return &controller; }
    void RS_setController(const TAGpoint &new_controller) { controller = new_controller; }
    void RS_moveController(const Vec3 &position) // moves it by this, besides its offset, in the axes of what it follows
    {
        RS_setPositionByRows(controller.offset_matrix, position);
        controller.flags |= TAGpoint::FLAG_HAS_MATRIX;
    }
    void RS_setSpeeds(float speed) // how fast it moves, in metres per second
    {
        full_follow_speed = speed;
        follow_speed = speed;
        unk_398 = speed;
    }
};

// Starts from the beginning.
inline void RotationBlend::RS_reset()
{
    is_new = 1;
    axis.RS_clear();
    is_long_way = 0;
}

// How a CAMERAblend moves from one camera to the other, and how it turns.
enum {
    BLEND_MOVE_STRAIGHT = 0,
    BLEND_MOVE_FOLLOW = 1, // follows the camera that it goes to, in the way that CAMERAfollow does
    BLEND_MOVE_LINE = 2 // along a line of the level
};
enum {
    BLEND_TURN_QUATERNION = 0, // CAMERAblend::RS_turnByQuaternion
    BLEND_TURN_AXIS = 1, // with RotationBlend
    BLEND_TURN_TO_TARGET = 2 // looks at a place that goes from the target of the first camera to that of the second
};

// A camera on the way from one to another.
struct CAMERAblend : CAMERAfollow {
    int move_mode; // see BLEND_MOVE_STRAIGHT
    int turn_mode; // see BLEND_TURN_QUATERNION
    int from_id; // the id of the camera before it
    int to_id; // and of the one after it
    float time_left; // in seconds
    float duration; // from beginning to end
    RotationBlend rotation; // for BLEND_TURN_AXIS
    int unk_f54; // UNUSED: CameraBlendTimes::field_80 of the camera that it goes to
    Vec3 start_velocity; // how the camera before it moved at the start
    int uses_velocity; // whether it takes the movement of the camera that it goes to into account, see RS_moveStraight

    CAMERAblend()
    {
        is_ready = 0;
        type = CAMERA_TYPE_BLEND;
    }
    virtual CAMERA *RS_clone();
    virtual void RS_delete() NAMED(CAMERAblend__RS_delete); // only the camera itself: unlike CAMERAfollow's it does not call RS_freeCollisionHandler
    virtual int RS_init() NAMED(CAMERAblend__RS_init);
    virtual int RS_getPriority() NAMED(CAMERAblend__RS_getPriority); // one more than that of the camera it goes to
    virtual void RS_reset() NAMED(CAMERAblend__RS_reset);
    virtual void RS_update(float seconds) NAMED(CAMERAblend__RS_update);
    virtual void RS_resetBlend() NAMED(CAMERAblend__RS_resetBlend); // sets its own fields to their first values
    virtual int RS_hasBothCameras() NAMED(CAMERAblend__RS_hasBothCameras); // whether both cameras are still there
    virtual void RS_setupForCameras(CAMERA *from, CAMERA *to) NAMED(CAMERAblend__RS_setupForCameras); // sets it up for these two
    virtual int RS_hasArrived() NAMED(CAMERAblend__RS_hasArrived); // whether it has arrived
    virtual float RS_getPart() NAMED(CAMERAblend__RS_getPart); // how far it is, from 0 to 1; it starts and ends slowly
    virtual void RS_countDown(float seconds) NAMED(CAMERAblend__RS_countDown); // counts time_left down
    virtual void RS_getCameraTransforms(Transform *from, Transform *to) NAMED(CAMERAblend__RS_getCameraTransforms); // gives where the two cameras are
    virtual void RS_start() NAMED(CAMERAblend__RS_start); // starts it
    virtual void RS_finish() NAMED(CAMERAblend__RS_finish); // ends it when it has arrived
    virtual void RS_cancel() NAMED(CAMERAblend__RS_cancel); // ends the blend and removes those of its cameras that are not needed any more
    // These work out the position for the move modes, and the axes for the turn modes.
    virtual void RS_moveStraight(float seconds, const Transform *from, const Transform *to, Transform *result) NAMED(CAMERAblend__RS_moveStraight);
    virtual void RS_moveFollowing(float seconds, const Transform *from, const Transform *to, Transform *result) NAMED(CAMERAblend__RS_moveFollowing);
    virtual void RS_moveAlongLine(float seconds, const Transform *from, const Transform *to, Transform *result) NAMED(CAMERAblend__RS_moveAlongLine);
    virtual void RS_turnByQuaternion(float seconds, const Transform *from, const Transform *to, Transform *result) NAMED(CAMERAblend__RS_turnByQuaternion);
    virtual void RS_turnAroundAxis(float seconds, const Transform *from, const Transform *to, Transform *result) NAMED(CAMERAblend__RS_turnAroundAxis);
    virtual void RS_turnToBlendedTarget(float seconds, const Transform *from, const Transform *to, Transform *result) NAMED(CAMERAblend__RS_turnToBlendedTarget);
    virtual void RS_turn(float seconds) NAMED(CAMERAblend__RS_turn); // turns it, for one frame
    virtual void RS_move(float seconds) NAMED(CAMERAblend__RS_move); // moves it
    virtual void RS_blendLens(float seconds) NAMED(CAMERAblend__RS_blendLens); // the same for what it sees
    virtual void RS_updateBlend(float seconds) NAMED(CAMERAblend__RS_updateBlend); // all of it
    virtual ~CAMERAblend();
};

// The kinds of PLAYERcamera.
enum {
    PLAYER_CAMERA_NONE = 0,
    PLAYER_CAMERA_COCKPIT = 1,
    PLAYER_CAMERA_FOLLOW_CLOSE = 2,
    PLAYER_CAMERA_FOLLOW = 3,
    PLAYER_CAMERA_FOLLOW_FAR = 4,
    PLAYER_CAMERA_CHASE = 11,
    PLAYER_CAMERA_CABLE = 12,
    PLAYER_CAMERA_BOMB = 13,
    PLAYER_CAMERA_START = 14,
    PLAYER_CAMERA_TURNBACK = 16,
    PLAYER_CAMERA_ZONE = 18,
    PLAYER_CAMERA_TARGET = 19,
    PLAYER_CAMERA_AIMING = 20,
    PLAYER_CAMERA_CRAFT_SWITCH = 21 // shows how he changes to another craft
};

// PLAYERcamera::player_flags: what the player's camera manager may change in every frame (PLAYERcameraManager::RS_updateCameraSettings).
enum {
    PLAYER_CAMERA_SETS_OFFSET_CENTERING = 2,
    PLAYER_CAMERA_SETS_DISTANCE = 4,
    PLAYER_CAMERA_SETS_SPEED = 8,
    PLAYER_CAMERA_SETS_OFFSET = 0x10,
    PLAYER_CAMERA_SETS_TARGET_OFFSET = 0x20,
    PLAYER_CAMERA_SETS_TARGET_ANGLES = 0x40,
    PLAYER_CAMERA_SETS_FOV = 0x80,
    PLAYER_CAMERA_UPDATES_DISTANCE_FACTOR = 0x100 // not for the manager: PLAYERcamera::RS_update calls RS_updateDistanceFactor
};

// A camera of a player.
struct PLAYERcamera : CAMERAfollow {
    int player_flags; // see PLAYER_CAMERA_SETS_OFFSET_CENTERING
    int camera_kind; // its kind, see PLAYER_CAMERA_COCKPIT
    int player_handle;
    float turn_part; // which part of its roll it turns in 1 / 30 of a second, see RS_getTurnPart
    float offset_centering; // from 0 to 1: how much of x and y is left out of the offsets of controller and target, if they have TAG_CENTERS_OFFSET
    TAGpoint first_point; // PLAYERcameraZone goes around its target until that is between it and this point
    TAGpoint second_point; // PLAYERcameraZone looks a little towards this one, too
    int uses_first_point; // first_point is in use
    int uses_second_point; // second_point is in use
    float min_distance_factor; // distance_factor goes between these two
    float max_distance_factor;
    float distance_factor_rise; // by so much in a second when it gets larger
    float distance_factor_fall; // and when it gets smaller
    Vec3 turn_direction; // the direction for the way from the last zone (RS_cameraZonesGetTurnDirection); all 0 for none

    PLAYERcamera()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = 0;
        player_handle = -1;
    }
    PLAYERcamera &operator=(const PLAYERcamera &other) NAMED(__as__12PLAYERcameraRC12PLAYERcamera);
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcamera__RS_reset);
    // Which part of its roll it turns in this frame, from 0 to 1. angle: how far it still has to roll, in degrees.
    virtual float RS_getTurnPart(float angle, float seconds) NAMED(PLAYERcamera__RS_getTurnPart);
    virtual void RS_onBlendStart(CAMERAblend *blend) NAMED(PLAYERcamera__RS_onBlendStart);
    virtual void RS_onBlendEnd(CAMERAblend *blend) NAMED(PLAYERcamera__RS_onBlendEnd);
    virtual void RS_update(float seconds) NAMED(PLAYERcamera__RS_update);
    virtual void RS_setUsesSecondPoint(int is_on); // sets uses_second_point
    virtual void RS_resetPlayerFlags(); // sets player_flags to what the manager may change for this kind
    virtual void RS_setUsesFirstPoint(int is_on); // sets uses_first_point
    virtual float RS_getMinDistanceFactor(); // gives min_distance_factor
    virtual void RS_setMinDistanceFactor(float factor); // sets min_distance_factor
    virtual float RS_getMaxDistanceFactor(); // gives max_distance_factor
    virtual void RS_setMaxDistanceFactor(float factor); // sets max_distance_factor
    virtual float RS_getDistanceFactorRise(); // gives distance_factor_rise
    virtual void RS_setDistanceFactorRise(float rate); // sets distance_factor_rise
    virtual float RS_getDistanceFactorFall(); // gives distance_factor_fall
    virtual void RS_setDistanceFactorFall(float rate); // sets distance_factor_fall
    // The player's camera manager calls these in every frame. Each of them only does something if player_flags has its flag.
    virtual void RS_setOffsetCentering(float centering) NAMED(PLAYERcamera__RS_setOffsetCentering); // also that of its controller and target
    virtual void RS_setDistance(float distance) NAMED(PLAYERcamera__RS_setDistance); // sets how far away it is
    virtual void RS_setSpeedFactor(float factor) NAMED(PLAYERcamera__RS_setSpeedFactor); // sets follow_speed as a part of full_follow_speed
    virtual void RS_setControllerOffset(const Vec3 *offset) NAMED(PLAYERcamera__RS_setControllerOffset); // sets how far its controller is away from what that follows; 0: nothing changes. So are the next two
    virtual void RS_setTargetOffset(const Vec3 *offset) NAMED(PLAYERcamera__RS_setTargetOffset); // the same for its target
    virtual void RS_setTargetAngles(const Vec3 *angles) NAMED(PLAYERcamera__RS_setTargetAngles);
    virtual void RS_setFov(float new_fov) NAMED(PLAYERcamera__RS_setFov);
    // Moves distance_factor towards what it should be now, for one frame.
    virtual void RS_updateDistanceFactor(float frame_time) NAMED(PLAYERcamera__RS_updateDistanceFactor);
    virtual ~PLAYERcamera() { }

    TAGpoint *RS_getFirstPoint() { return uses_first_point ? &first_point : 0; }
    TAGpoint *RS_getSecondPoint() { return uses_second_point ? &second_point : 0; }
    void RS_setFirstPoint(const TAGpoint &point)
    {
        first_point = point;
        RS_setUsesFirstPoint(1);
    }
    void RS_setSecondPoint(const TAGpoint &point)
    {
        second_point = point;
        RS_setUsesSecondPoint(1);
    }

    const Vec3 *RS_getDirection() const
    {
        if (RS_isNear(turn_direction, zero_vector))
            return 0;
        return &turn_direction;
    }

    virtual int RS_isKind(int kind);
    static PLAYERcamera *RS_create() NAMED(PLAYERcamera__RS_create);
};

// The usual camera, which follows the player. It adds no members, only functions of its own.
struct PLAYERcameraFollow : PLAYERcamera {
    PLAYERcameraFollow() NAMED(PLAYERcameraFollow__ctor);
    virtual ~PLAYERcameraFollow(); // the cameras in the files of the craft call it
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraFollow__RS_reset);

    // What RS_reset of the class itself sets.
    void RS_resetFollow()
    {
        PLAYERcamera::RS_reset();
        follow_mode = FOLLOW_CHASE;
        turns_to_target = 1;
        turn_mode = TRACK_TURN_SLOWLY;
        RS_setPriority(RS_getDefaultPriority());
        is_time_smoothed = 1;
        blend.blend_time = 1.0f;
    }

    virtual void RS_resetPlayerFlags();
    static PLAYERcameraFollow *RS_create() NAMED(PLAYERcameraFollow__RS_create);
};

// Shakes the picture of a viewport.
struct ViewportShake {
    float frequency;
    float strength; // in degrees: the angles are the wave times this, less and less until the end; 0: none
    float duration; // in seconds
    float time; // since the start
    float offset_x; // in seconds: where in the wave (RS_steppedWave) the pitch starts, a random place
    float offset_y; // the same for the heading
};

enum { FADE_NONE = 0, FADE_OUT = 1, FADE_WAIT = 2, FADE_IN = 3 };

// Lets the picture of a viewport go dark, and come back.
struct ViewportFade {
    int state; // see FADE_NONE
    float out_time; // how long each part takes, in seconds
    float wait_time;
    float in_time;
    float time; // since the start of the part
};

// How a shake feels: for RS_cameraViewportStartShake.
enum { SHAKE_WEAK = 0, SHAKE_MEDIUM = 1, SHAKE_STRONG = 2 };

// What a player sees through.
struct CAMERAviewport {
    int is_active; // 0 after RS_cameraViewportTurnOff: RS_cameraViewportUpdate does nothing then
    int is_view_held; // the active camera does not set the view's camera: while the game is paused
    int updates_letterbox; // but whether it has a display mode of its own counts all the same
    List<CAMERA *> cameras;
    CAMERA *active_camera;
    ViewCamera *view_camera; // the renderer's camera that it sets
    int is_letterboxed; // that of the active camera's lens
    int is_cut; // the camera changed in this frame without a blend
    Vec3 movement; // how far the active camera has moved since the last frame; 0 after a cut
    Vec3 last_position; // where it was in the last frame
    ViewportShake shake;
    ViewportFade fade;

    CAMERA *RS_getActiveCamera() const { return active_camera; }

    void RS_stopShake()
    {
        shake.frequency = 0.0f;
        shake.strength = 0.0f;
        shake.duration = 0.0f;
        shake.time = 0.0f;
        shake.offset_y = 0.0f;
        shake.offset_x = 0.0f;
    }

    void RS_advanceShake(float seconds)
    {
        shake.time += seconds;
        if (shake.time >= shake.duration)
            RS_stopShake();
    }

    int RS_isFading() const { return fade.state != FADE_NONE ? 1 : 0; }

    CAMERAviewport() NAMED(CAMERAviewport__ctor);
    virtual ~CAMERAviewport();
};

// CAMERAzone::place_choice, for zones with more than one place (CAMERAzoneBox::RS_choosePlace).
enum {
    ZONE_PLACE_DEFAULT = 0, // always default_place
    ZONE_PLACE_LEAST_TURN = 1, // the one that turns the camera least
    ZONE_PLACE_NEAREST = 2 // the one that is nearest to the camera
};

// A part of the level with a camera behaviour of its own.
struct CAMERAzone {
    Array<int> place_handles; // of L3DcameraPlace: where its camera can be
    int default_place; // the index of the usual one
    int is_enabled;
    int priority; // of all zones that the player is in, the one with the highest counts
    int place_choice; // which of its places it takes, see ZONE_PLACE_DEFAULT

    const Array<int> &RS_getPlaces() const { return place_handles; }
    // Sets its fields to their first values, for all kinds of zones.
    void RS_reset()
    {
        place_handles.RS_clear();
        default_place = 0;
        RS_setEnabled(1);
        RS_setPriority(0);
        place_choice = ZONE_PLACE_LEAST_TURN;
    }

    CAMERAzone() : place_handles(0) {}
    virtual ~CAMERAzone();
    virtual void RS_init(L3Dobject *l3d_obj) NAMED(CAMERAzone__RS_init); // sets it up from the level data; here only its own fields
    virtual void RS_initAroundObject(float radius, const TAGpoint *point); // sets it up around an object; only for the kind that has one: CAMERAzoneObjectSphere
    virtual L3Dobject *RS_getL3dObject() NAMED(CAMERAzone__RS_getL3dObject); // the level data that it was made from, or 0
    virtual L3Dobject *RS_getL3dObjectConst() const NAMED(CAMERAzone__RS_getL3dObjectConst);
    virtual L3Dobject *RS_getL3dTarget() NAMED(CAMERAzone__RS_getL3dTarget); // that of what its camera shows besides the player, or 0
    virtual L3Dobject *RS_getL3dTargetConst() const NAMED(CAMERAzone__RS_getL3dTargetConst);
    virtual int RS_isEnabled() NAMED(CAMERAzone__RS_isEnabled); // whether it is enabled
    virtual void RS_setEnabled(int new_is_enabled) NAMED(CAMERAzone__RS_setEnabled);
    virtual int RS_getPriority() NAMED(CAMERAzone__RS_getPriority); // gives priority
    virtual void RS_setPriority(int new_priority) NAMED(CAMERAzone__RS_setPriority); // sets it
    virtual int RS_isPointNear(const Vec3 *place) = 0; // whether a place is in it or close to it
    virtual int RS_containsPoint(const Vec3 *place) = 0; // whether it is in it
    virtual PLAYERcamera *RS_createCamera() = 0; // makes a camera for it
    // Sets the player's camera up for it in a way of its own; returns whether it did. camera_id: of the one that he had before.
    virtual int RS_setupCamera(int camera_id, PLAYERcamera *camera);
    virtual int RS_choosePlace(int camera_id, PLAYERcamera *camera) = 0; // which item of place_handles the camera takes
    virtual void RS_update(float seconds); // for one frame
};

// A zone around an object: two spheres that move with it.
struct CAMERAzoneObjectSphere : CAMERAzone {
    Sphere outer; // for RS_isPointNear
    Sphere inner; // for RS_containsPoint
    TAGpoint center; // stays with the object

    CAMERAzoneObjectSphere() NAMED(CAMERAzoneObjectSphere__ctor);
    virtual ~CAMERAzoneObjectSphere();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_initAroundObject(float radius, const TAGpoint *point) NAMED(CAMERAzoneObjectSphere__RS_initAroundObject);
    virtual int RS_isPointNear(const Vec3 *place) NAMED(CAMERAzoneObjectSphere__RS_isPointNear);
    virtual int RS_containsPoint(const Vec3 *place) NAMED(CAMERAzoneObjectSphere__RS_containsPoint);
    virtual PLAYERcamera *RS_createCamera() NAMED(CAMERAzoneObjectSphere__RS_createCamera);
    virtual int RS_setupCamera(int camera_id, PLAYERcamera *camera) NAMED(CAMERAzoneObjectSphere__RS_setupCamera);
    virtual int RS_choosePlace(int camera_id, PLAYERcamera *camera) NAMED(CAMERAzone__RS_choosePlace); // gives default_place
    virtual void RS_update(float seconds) NAMED(CAMERAzoneObjectSphere__RS_update);
    virtual void RS_moveWithObject(float seconds) NAMED(CAMERAzoneObjectSphere__RS_moveWithObject); // moves its spheres with the object, for one frame
};

// A part of the level with the form of a box.
struct CAMERAzoneBox : CAMERAzone {
    // The middle of the box and how it is turned; the velocity is half of its size on each axis. The first one is larger by border_percent of the level data.
    // UNUSED: nothing reads them, RS_isPointNear and RS_containsPoint look at the level data.
    Transform place;
    Transform inner_box;
    L3Dobject *l3d_obj; // the level data that it was made from
    L3Dobject *l3d_target; // what its camera gets as first_point, and on a line or at a fixed place also as second_point; or 0

    CAMERAzoneBox() : l3d_obj(0), l3d_target(0) {}
    virtual void RS_init(L3Dobject *l3d_obj) NAMED(CAMERAzoneBox__RS_init);
    virtual void RS_initAroundObject(float radius, const TAGpoint *point);
    virtual L3Dobject *RS_getL3dObject() NAMED(CAMERAzoneBox__RS_getL3dObject);
    virtual L3Dobject *RS_getL3dObjectConst() const NAMED(CAMERAzoneBox__RS_getL3dObjectConst);
    virtual L3Dobject *RS_getL3dTarget() NAMED(CAMERAzoneBox__RS_getL3dTarget);
    virtual L3Dobject *RS_getL3dTargetConst() const NAMED(CAMERAzoneBox__RS_getL3dTargetConst);
    virtual int RS_isEnabled() NAMED(CAMERAzoneBox__RS_isEnabled); // only if its level data allows it, too
    virtual int RS_isPointNear(const Vec3 *place) NAMED(CAMERAzoneBox__RS_isPointNear);
    virtual int RS_containsPoint(const Vec3 *place) NAMED(CAMERAzoneBox__RS_containsPoint);
    virtual PLAYERcamera *RS_createCamera() NAMED(CAMERAzone__RS_createCamera);
    virtual int RS_choosePlace(int camera_id, PLAYERcamera *camera) NAMED(CAMERAzoneBox__RS_choosePlace);
};

// What happens when the player goes from one zone to another.
struct CAMERAzoneTransition {
    int from; // the index of the zone, or -1
    int to;
    float blend_time; // how long the way from the first to the second takes, in seconds
    float blend_time_back; // and the way back
    Vec3 turn_direction; // a direction for the first way
    Vec3 turn_direction_back; // and for the way back
    L3Dobject *l3d_obj; // the level data that it was made from

    CAMERAzoneTransition() : from(-1), to(-1), blend_time(0.0f), blend_time_back(0.0f) {}
    virtual ~CAMERAzoneTransition();
    virtual void RS_init(L3Dobject *l3d_obj) NAMED(CAMERAzoneTransition__RS_init); // sets it up from the level data
    virtual L3Dobject *RS_getL3dObject() NAMED(CAMERAzoneTransition__RS_getL3dObject); // the level data that it was made from
    virtual const L3Dobject *RS_getL3dObjectConst() const NAMED(CAMERAzoneTransition__RS_getL3dObjectConst); // the same, for one that must not be changed

    // How long a blend between two zones takes, in seconds; -1 if the transition is not for these two.
    float RS_getTime(int first, int second) const
    {
        if (first == from && second == to)
            return blend_time;
        if (second == from && first == to)
            return blend_time_back;
        return -1.0f;
    }

    // Its direction for the way between two zones; 0 if the transition is not for these two.
    const Vec3 *RS_getDirection(int first, int second) const
    {
        if (first == from && second == to)
            return &turn_direction;
        else if (second == from && first == to)
            return &turn_direction_back;
        else
            return 0;
    }
};

// The zones of the level.
struct CAMERAzoneManager {
    Array<CAMERAzone *> zones;
    Array<CAMERAzoneTransition *> transitions; // from one zone to another

    CAMERAzoneManager() NAMED(CAMERAzoneManager__ctor);
    virtual ~CAMERAzoneManager();
    virtual void RS_createZones();
    virtual void RS_createTransitions();
    virtual void RS_freeZones() NAMED(CAMERAzoneManager__RS_freeZones); // removes the zones and transitions
    virtual void RS_freeTransitions() NAMED(CAMERAzoneManager__RS_freeTransitions); // only the transitions

    // Adds a zone and returns its place.
    int RS_addZone(CAMERAzone *zone)
    {
        int place = zones.RS_getCount();

        zones.RS_add(zone);
        return place;
    }
};

// All cameras, the viewports that they are for, and the zones of the level.
struct CAMERAmanager {
    Array<CAMERAviewport *> viewports;
    List<CAMERA *> cameras;
    CAMERAzoneManager zones;

    CAMERAmanager() NAMED(CAMERAmanager__ctor);
    virtual ~CAMERAmanager();

    int RS_hasActiveViewport() const
    {
        for (int i = 0; i < viewports.RS_getCount(); i++) {
            if (viewports[i]->is_active)
                return 1;
        }
        return 0;
    }
    void RS_removeFromViewports(CAMERA *camera);
    inline void RS_addViewport(CAMERAviewport *viewport);
};

struct PLAYERcameraZone;
extern "C" {

extern CAMERAmanager *current_camera_manager; // the only one
extern int default_camera_priority; // the priority that a camera has at first
extern int next_camera_id; // the id for the next new camera
extern float default_camera_fov; // the fov that a camera has at first
extern const float usual_spring_stiffness; // 1: a factor for spring_stiffness of the cameras that follow
extern float default_cockpit_fov; // the same for the cameras in a cockpit
extern const float first_camera_fov; // what default_camera_fov and default_cockpit_fov have at first
extern const float first_cockpit_fov;
extern const char *letterbox_display_mode; // the name of the display mode for cameras with is_letterboxed
// What a camera has at first for its blends.
extern const int first_blend_move_mode; // the first value of default_blend_move_mode
extern const int first_blend_turn_mode; // of default_blend_turn_mode
extern const float first_blend_time; // of default_blend_time
extern float default_blend_time; // blend_time and blend_out_time
extern int default_blend_move_mode; // move_mode
extern int default_blend_turn_mode; // turn_mode

// Of its cameras that are enabled, the one with the highest priority, or 0. The second only takes cameras of one type (CAMERA_TYPE_PLAYER), the
// third only the player's cameras of one kind (PLAYER_CAMERA_COCKPIT); both leave out those of priority 0 that are removed after use.
CAMERA *RS_cameraViewportFindBestCamera(CAMERAviewport *viewport);
CAMERA *RS_cameraViewportFindBestOfType(CAMERAviewport *viewport, int type);
CAMERA *RS_cameraViewportFindBestPlayerCamera(CAMERAviewport *viewport, int kind);
void RS_rotationBlendTurnPart(RotationBlend *blend, const Transform *from, const Transform *to, Transform *result, float t); // turns by a part of the way, t from 0 to 1; result can be 0: then from is turned
bool RS_cameraViewportNeedsBlend(CAMERAviewport *viewport, CAMERA *from, CAMERA *to); // whether it needs a blend from one to the other
int RS_cameraViewportIsAboutToCut(CAMERAviewport *viewport); // whether another camera becomes the active one now without a blend
void RS_cameraViewportApplyCamera(CAMERAviewport *viewport); // sets the view's camera to what the active one sees
void RS_cameraViewportUpdateShake(CAMERAviewport *viewport, float seconds); // shakes the picture, for one frame
void RS_cameraViewportUpdateFade(CAMERAviewport *viewport, float seconds); // the same for the fade
void RS_cameraViewportUpdate(CAMERAviewport *viewport, float seconds); // its whole work, for one frame
void RS_cameraViewportSetUpdatesLetterbox(CAMERAviewport *viewport, int is_on);
void RS_cameraViewportTurnOff(CAMERAviewport *viewport); // turns it off
void RS_cameraViewportStopShake(CAMERAviewport *viewport); // stops the shaking
void RS_cameraViewportStopFade(CAMERAviewport *viewport); // stops the fade
int RS_cameraViewportAddCamera(CAMERAviewport *viewport, CAMERA *camera); // adds a camera; always returns 1
void RS_cameraViewportRemoveCamera(CAMERAviewport *viewport, CAMERA *camera); // takes one out
void RS_cameraViewportStartShake(CAMERAviewport *viewport, int strength); // starts to shake (see SHAKE_WEAK)
void RS_cameraViewportStartFade(CAMERAviewport *viewport, float out_time, float wait_time, float in_time); // starts a fade
void RS_cameraManagerForgetViewports(CAMERAmanager *manager); // forgets its viewports
void RS_cameraViewportChooseCamera(CAMERAviewport *viewport); // picks the camera that it should have now and makes it the active one
void RS_cameraZonesSetupCamera(CAMERAzoneManager *zones, int zone, int camera_id, PLAYERcameraZone *camera); // sets the camera up for a zone; camera_id: of the one before it
// How the camera goes along the line of a transition: 0: from its beginning, else from its end; -1: the transition is not for these two zones.
int RS_cameraZoneTransitionStartsAtLineEnd(CAMERAzoneTransition *transition, int first, int second);
int RS_cameraZonesSharePlace(const CAMERAzoneManager *zones, int zone, int other_zone); // whether these two zones have the same place as their usual one
void RS_cameraZonesRunScript(CAMERAzoneManager *zones, int zone); // runs the script of this zone, if it has one
void RS_viewportSetCamera(CAMERAviewport *viewport, CAMERA *camera); // makes it the active one
CAMERAblend *RS_cameraBlendCreate(); // makes one
CAMERAblend *RS_cameraViewportStartBlend(CAMERAviewport *viewport, CAMERA *from, CAMERA *to); // makes the one between these two
// A copy of a camera that stands still at a place, for a blend that starts in the middle of another blend.
CAMERA *RS_cameraViewportCreateBlendStart(CAMERAviewport *viewport, CAMERA *camera, CAMERAblend *blend, const Transform *transform);
int RS_cameraManagerInit(CAMERAmanager *manager); // forgets all its viewports and cameras, but not its zones; always returns 1
int RS_cameraViewportInit(CAMERAviewport *viewport); // the same for a viewport
int RS_cameraManagerHasCamera(const CAMERAmanager *manager, int id); // whether it has a camera with this id
void RS_cameraManagerFreeViewports(CAMERAmanager *manager); // deletes its viewports
void RS_cameraManagerRemoveAllCameras(CAMERAmanager *manager); // removes all its cameras
void RS_cameraManagerRemoveCamerasOfViewport(CAMERAmanager *manager, int viewport); // only those of one viewport
void RS_cameraManagerRemoveWaitingCameras(CAMERAmanager *manager); // only those that have to go (CAMERA_REMOVE_LATER)
void RS_cameraManagerRemoveUsedCameras(CAMERAmanager *manager); // only those that are not used any more (CAMERA_REMOVE_AFTER_USE)
void RS_cameraManagerUpdateCameras(CAMERAmanager *manager, float seconds); // moves its cameras, for one frame
void RS_cameraManagerUpdateViewports(CAMERAmanager *manager, float seconds); // the same for its viewports
void RS_cameraManagerUpdate(CAMERAmanager *manager, float seconds); // its whole work, for one frame
void RS_cameraManagerRemoveAll(CAMERAmanager *manager); // removes everything that it has
void RS_cameraManagerRemoveViewportsAndCameras(CAMERAmanager *manager); // only the viewports and cameras
void RS_cameraManagerCreateZones(CAMERAmanager *manager); // makes the zones of the level
void RS_cameraManagerFreeZones(CAMERAmanager *manager); // removes the zones
void RS_cameraManagerSetViewsHeld(CAMERAmanager *manager, int is_held); // sets is_view_held of all its viewports; 1 while the game is paused
void RS_cameraManagerSetViewHeld(CAMERAmanager *manager, int viewport, int is_held); // only of one
void RS_cameraManagerAddViewport(CAMERAmanager *manager, ViewCamera *view_camera); // adds a viewport for this camera of the renderer
int RS_cameraManagerAddCameraToViewport(CAMERAmanager *manager, int viewport, CAMERA *camera); // adds a camera to a viewport; gives what RS_cameraViewportAddCamera returns
void RS_cameraZonesUpdate(CAMERAzoneManager *zones, float seconds); // the work of the zones, for one frame
// The indexes of the zones that a place is in, with RS_isPointNear and with RS_containsPoint. Return how many there are.
int RS_cameraZonesFindNear(const CAMERAzoneManager *zones, const Vec3 *place, Array<int> *result);
int RS_cameraZonesFindContaining(const CAMERAzoneManager *zones, const Vec3 *place, Array<int> *result);
int RS_cameraZonesFindByNumber(const CAMERAzoneManager *zones, int number); // the index of the zone whose level data has this number, or -1
// For the way from one zone to another: how long the blend takes, or -1 if nothing is set for it; index: which transition says so, or -1.
float RS_cameraZonesGetBlendTime(const CAMERAzoneManager *zones, int from, int to, int *index);
int RS_cameraZonesGetTurnDirection(const CAMERAzoneManager *zones, int from, int to, Vec3 *result); // gives its direction; returns whether it has one
PLAYERcamera *RS_cameraZonesCreateCamera(const CAMERAzoneManager *zones, int last_zone, int zone); // makes a camera for this zone. UNUSED: last_zone
int RS_cameraManagerAddCamera(CAMERAmanager *manager, CAMERA *camera); // adds one; always returns 1
void RS_cameraManagerForgetCamera(CAMERAmanager *manager, CAMERA *camera); // takes one out of its lists and out of those of its viewports
// Whether nothing is between a place and two others. hidden_handle: an object that does not count.
int RS_cameraPlaceSeesBoth(const Vec3 *place, const Vec3 *target, const Vec3 *other_target, int hidden_handle);
// Looks for a place near target from which both this place and target can be seen; returns 0 if it finds none in ten random tries.
int RS_cameraFindPlaceBeside(const Vec3 *place, const Vec3 *target, Vec3 *result, int hidden_handle);
// Looks how far a camera can go from an object: first in this direction, and as long as something is in the way there, in the
// three others at right angles to it. result gets the longest way. Returns whether nothing is in that way.
int RS_cameraFindFreeWay(int object_handle, const Transform *transform, const Vec3 *direction, float distance, Vec3 *result);
CAMERA *RS_cameraManagerFindCamera(CAMERAmanager *manager, int id); // the one with this id, or 0; -1 stands for none
void RS_cameraGiveId(CAMERA *camera); // gives it an id of its own
void RS_cameraRegister(CAMERA *camera); // puts a new one into the manager's list
void RS_cameraSetTransform(CAMERA *camera, const Transform *transform); // moves it there
void RS_cameraSetPosition(CAMERA *camera, const Vec3 *position); // only its position
void RS_cameraTakePosition(CAMERA *camera, const Transform *transform); // the same
void RS_cameraTakeRotation(CAMERA *camera, const Transform *transform); // only its axes
void RS_cameraSetVelocity(CAMERA *camera, const Vec3 *velocity); // sets its velocity and speed
void RS_cameraRemove(CAMERA *camera); // removes it, now or later if it is locked
void RS_cameraRemoveById(int id); // the same for the one with this id

}

// Takes a camera out of all viewports, but not out of the manager's own list.
inline void CAMERAmanager::RS_removeFromViewports(CAMERA *camera)
{
    for (int i = 0; i < viewports.RS_getCount(); i++)
        RS_cameraViewportRemoveCamera(viewports[i], camera);
}

inline void CAMERAmanager::RS_addViewport(CAMERAviewport *viewport)
{
    viewports.RS_add(viewport);
}

inline void CAMERA::RS_setTransform(const Transform *new_transform)
{
    RS_cameraTakePosition(this, new_transform);
    RS_cameraTakeRotation(this, new_transform);
}

#endif

#include "camera/player_camera.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"

// Whether the chase camera can take an object as its target: it belongs to another side, is near enough, moves, does not point
// against the way of the craft, and is behind the craft, up to this angle (in degrees) from straight behind it.
int CameraTargetFinder::RS_canTarget(int handle, float distance, float angle)
{
    if (RS_getDistanceTo(player->RS_getTransform(), handle) > distance)
        return 0;

    const Transform *own = player->RS_getTransform();
    const Transform *other = RS_objectGetTransform(handle);

    if (!other)
        return 0;

    R3Object *object = RS_handleToObject(handle);

    if (!object)
        return 0;

    int side = object->affiliation;

    if (side == player->RS_getObject()->affiliation)
        return 0;
    if (own->rotation[2].RS_dot(other->rotation[2]) < 0.0f)
        return 0;
    if (RS_isNearZero(other->speed))
        return 0;

    Vec3 way;

    way.RS_setDifference(other->position, own->position);
    RS_vec3Normalize(&way);
    way.RS_scale(-1.0f); // from the object to the craft

    float cosine = way.RS_dot(own->rotation[2]);

    if (cosine < 0.0f) // it is in front of the craft
        return 0;
    return RS_abs(RS_toDegrees(RS_acos(cosine))) < angle;
}

// Looks for a new target for the chase camera, behind the craft, and returns its handle, or -1.
int CameraTargetFinder::RS_findTarget()
{
    float max_cosine = 1.0f;
    // BUG: inner_angle is in degrees, but this function takes radians, so the cone of the search has nothing to do with the setting. With 60, the
    // default of a craft, it goes up to 162 degrees. CameraTargetFinder::RS_canTarget checks the real angle later, so no wrong target is taken. But
    // only the nearest five objects are found, and those at a wrong angle can keep out the right one.
    float min_cosine = cosf(inner_angle);
    float distance = inner_distance;
    int types[2] = { GRP_CHASE_CAM, OBJECT_TYPE_COUNT };
    Transform start = *player->RS_getTransform();
    Vec3 line;
    ConeSearch cone;
    int handles[5];

    cone.flags = SEARCH_CONE | SEARCH_NEAREST_FIRST;
    cone.max_cosine = max_cosine;
    cone.min_cosine = min_cosine;
    cone.min_distance = 0.0f;
    line.RS_setScaled(start.rotation[2], -distance);

    int count = RS_objectFindInShape(handles, 5, &start, &line, &cone, types);

    if (!count)
        return NO_HANDLE;
    for (int i = 0; i < count; i++) {
        if (handles[i] != last_target_handle && handles[i] != player->RS_getObject()->handle
            && RS_canTarget(handles[i], inner_distance, inner_angle))
            return handles[i];
    }
    return NO_HANDLE;
}

// From now on the time that it has this target counts, and the target before may be taken again.
static inline void RS_start(CameraTargetFinder *finder, int handle)
{
    finder->is_started = 1;
    finder->target_handle = handle;
    finder->last_target_handle = NO_HANDLE;
}

// Looks for the target of the chase camera, for one frame: keeps the one it has as long as that is near, and shows it once
// it has had it for a while.
void CameraTargetFinder::RS_update(float seconds)
{
    if (!manager->RS_canChangeFollowCamera() || manager->RS_isStartActive() || !manager->RS_canChase()) {
        is_started = 0;
        target_handle = NO_HANDLE;
        manager->RS_endChaseCamera();
        return;
    }
    wait -= seconds;
    if (wait > 0.0f)
        return;
    if (min_time != 0.0f && is_started && manager->RS_isChaseActive() && time < this->delay + min_time) {
        if (target_handle != NO_HANDLE && RS_handleResolve(target_handle)) {
            time += seconds;
            return;
        }
    }
    if (target_handle != NO_HANDLE
        && !RS_canTarget(target_handle, outer_distance, outer_angle)) {
        is_started = 0;
        target_handle = NO_HANDLE;
    }

    int old_handle = target_handle;

    if (target_handle == NO_HANDLE) {
        target_handle = RS_findTarget();
        if (target_handle == last_target_handle)
            target_handle = old_handle;
    }
    if (target_handle != NO_HANDLE) {
        if (!is_started)
            RS_start(this, target_handle);
        if (old_handle != target_handle || !manager->RS_isChaseActive()) {
            float delay = this->delay;

            if (time > delay)
                manager->RS_startChaseCamera(target_handle);
        }
    } else {
        manager->RS_endChaseCamera();
    }
    if (is_started)
        time += seconds;
    else
        time = 0.0f;
}

// Sets up what finds targets for the chase camera of a player.
CameraTargetFinder::CameraTargetFinder(PLAYER *new_player)
{
    player = new_player;
    manager = new_player->RS_getCameraManager();
    RS_reset();
}

// Destructor of what finds a target for the chase camera: it only resets itself, as before a new search.
CameraTargetFinder::~CameraTargetFinder()
{
    RS_reset();
}

// What finds targets for the chase camera starts anew, with settings of its own until it gets those of the craft.
void CameraTargetFinder::RS_reset()
{
    time = 0.0f;
    is_started = 0;
    target_handle = NO_HANDLE;
    last_target_handle = NO_HANDLE;
    inner_distance = 100.0f;
    outer_distance = 150.0f;
    inner_angle = 30.0f;
    outer_angle = 45.0f;
    delay = 2.0f;
    wait = 0.0f;
    min_time = 0.0f;
}

// Gives up the target of the chase camera and ends that camera. The search for another one goes on after ten seconds.
void CameraTargetFinder::RS_giveUpTarget()
{
    if (is_started) {
        last_target_handle = target_handle;
        wait = 10.0f;
        is_started = 0;
        target_handle = NO_HANDLE;
    }
    manager->RS_endChaseCamera();
}

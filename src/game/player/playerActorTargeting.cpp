#include "camera/camera.h"
#include "camera/player_camera.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "player/stats.h"

extern float targeting_cone_start; // where the cone starts: this far in front of him
extern float targeting_cone_width; // how wide it is there
extern float targeting_cone_length; // how long it is
extern float targeting_cone_angle; // how far its sides go apart, each in degrees

extern float outside_cone_range; // the objects outside of the cone have to be closer to him than this: 2

// A player on foot: chooses his target for one frame and tells his weapon.
void PLAYERactorTargeting::RS_update(float seconds)
{
    if (!is_on)
        RS_start();
    has_aim = 0;

    int is_away = player->RS_isInCockpitView();

    if (is_away) {
        if (shown.object_handle != -1) {
            RS_targetCompRemoveLocksOn(&target_computer_switch, player->player, shown.object_handle);
            shown.object_handle = -1;
            shown_time = 0.0f;
            is_shown_chosen = 0;
        }
        state = TARGETING_WAITS;
        state_time = 0.0f;

        Transform place = player->RS_getCameraManager()->RS_getActiveCamera()->transform;

        RS_targetCompSetAimTransform(&target_computer_switch, player->player, &place);

        int number = player->player;

        RS_targetCompSetTapFlag(&target_computer_switch, number, RS_targetDisplayIsOn(&target_display_switch, number), 1);
        return;
    }

    RS_targetCompSetTapFlag(&target_computer_switch, player->player, 1, 1);

    const Transform *place = RS_getAim();

    RS_targetCompSetAimTransform(&target_computer_switch, player->player, place);
    player->RS_getInput()->use_other_buttons[BUTTON_LOCK] = 0;
    state_time += seconds;

    int is_again;

    do {
        switch (state) {
        case TARGETING_WAITS:
            is_again = RS_updateWaits();
            break;
        case TARGETING_NOTHING:
            is_again = RS_updateNothing();
            break;
        case TARGETING_LOCKED:
            is_again = RS_updateLocked(seconds);
            break;
        case TARGETING_ENDS:
            is_again = RS_updateEnds();
            break;
        case TARGETING_FIRES:
            is_again = RS_updateFires();
            break;
        default:
            is_again = 0;
            break;
        }
    } while (is_again);
    RS_showTarget(seconds);

    OBJcharacter *character = player->RS_getCharacter();

    if (character) {
        OBJcharacterWeapon *weapon = RS_characterGetWeapon(character);

        if (weapon) {
            WPNCtrlBase *laser = weapon->RS_getWeapon(0);

            if (laser) {
                WeaponTarget target;

                if (RS_getTarget(&target))
                    laser->RS_aimAt(&target, 1);
                else
                    laser->RS_aimAt(0, 0);
            }
        }
    }
}

// A player on foot: the targeting computer shows a lock on what he aims at, once he has aimed at it for 0.1 seconds.
void PLAYERactorTargeting::RS_showTarget(float seconds)
{
    R3Object *object;

    shown_time += seconds;
    if (shown.object_handle != -1) {
        object = RS_handleToObject(shown.object_handle);

        if (!object || object->health <= 0) {
            RS_targetCompClearLocks(&target_computer_switch, player->player);
            shown.object_handle = -1;
            is_shown_chosen = 0;
        }
    }

    int chosen = target.object_handle;

    if (best < 0 && chosen == -1) {
        if (shown.object_handle != -1)
            RS_targetCompRemoveLocksOn(&target_computer_switch, player->player, shown.object_handle);
        shown.object_handle = -1;
        last_object = -1;
        shown_time = 0.0f;
        is_shown_chosen = 0;
        return;
    }

    int handle = chosen;

    if (handle == -1 || !(object = RS_handleToObject(handle))) {
        target.object_handle = -1;
        if (best < 0)
            return;
        handle = objects[best];
        object = RS_handleToObject(handle);
        if (!object)
            return;
    }
    if (shown.object_handle == -1) {
        if (last_object == handle) {
            if (shown_time > 0.1f) {
                shown.object_handle = handle;
                shown.point = object->RS_chooseAimPoint(&aim.position, 0);
                RS_targetCompAddWaitingLock(&target_computer_switch, player->player, &shown);
                if (state == TARGETING_LOCKED) {
                    RS_targetCompSetLockKind(&target_computer_switch, player->player, shown.object_handle, TARGET_LOCK_CHOSEN);
                    is_shown_chosen = 1;
                }
            }
        } else {
            shown_time = 0.0f;
        }
    } else if (handle != shown.object_handle) {
        if (shown_time > 0.1f) {
            RS_targetCompRemoveLocksOn(&target_computer_switch, player->player, shown.object_handle);
            shown.object_handle = handle;
            shown.point = object->RS_chooseAimPoint(&aim.position, 0);
            RS_targetCompAddWaitingLock(&target_computer_switch, player->player, &shown);
            if (state == TARGETING_LOCKED) {
                RS_targetCompSetLockKind(&target_computer_switch, player->player, shown.object_handle, TARGET_LOCK_CHOSEN);
                is_shown_chosen = 1;
            }
            shown_time = 0.0f;
        }
    } else if (!is_shown_chosen) {
        if (state == TARGETING_LOCKED) {
            RS_targetCompSetLockKind(&target_computer_switch, player->player, handle, TARGET_LOCK_CHOSEN);
            is_shown_chosen = 1;
        }
    } else if (state != TARGETING_LOCKED) {
        RS_targetCompSetLockKind(&target_computer_switch, player->player, handle, TARGET_LOCK_WAITING);
        is_shown_chosen = 0;
    }
    last_object = handle;
}

// A player on foot has no target yet: BUTTON_LOCK chooses one for as long as it is down, and so does firing with BUTTON_FIRE.
int PLAYERactorTargeting::RS_updateWaits()
{
    if (player->RS_getInput()->RS_getButton(BUTTON_LOCK) != 0.0f) {
        if (best >= 0) {
            RS_setTarget(objects[best]);
        } else if (best_other >= 0) {
            RS_setTarget(other_objects[best_other]);
        } else {
            target.object_handle = -1;
            state = TARGETING_NOTHING;
        }
        state_time = 0.0f;
        return 0;
    }
    player->RS_setLocking(0);
    if (player->RS_getInput()->RS_getButton(BUTTON_FIRE) != 0.0f) {
        R3Object *object;

        if (best >= 0 && (object = RS_handleToObject(objects[best]))) {
            target.object_handle = objects[best];
            target.point = object->RS_chooseAimPoint(&aim.position, 0);
            state = TARGETING_FIRES;
            state_time = 0.0f;
        } else {
            target.object_handle = -1;
        }
    }
    return 0;
}

// A player on foot has found no target: waits until BUTTON_LOCK is up again.
int PLAYERactorTargeting::RS_updateNothing()
{
    if (player->RS_getInput()->RS_getButton(BUTTON_LOCK) == 0.0f) {
        state = TARGETING_WAITS;
        state_time = 0.0f;
        player->RS_setLocking(0);
    }
    return 0;
}

// A player on foot keeps his target while BUTTON_LOCK is down. When it is destroyed, or out of view for a quarter of a second, he gets the next one.
int PLAYERactorTargeting::RS_updateLocked(float seconds)
{
    int is_lost = 0;

    player->RS_setLocking(1);
    if (player->RS_getInput()->RS_getButton(BUTTON_LOCK) == 0.0f) {
        target.object_handle = -1;
        state = TARGETING_ENDS;
        state_time = 0.0f;
        return 0;
    }

    R3Object *object = RS_handleToObject(target.object_handle);

    if (!object || object->health <= 0 || (object->object_flags & OBJECT_NO_LOCK_ON))
        is_lost = 1;
    if (object) {
        if (!object->model_handle) {
            View *view = RS_viewGet(player->player);

            if (view) {
                Vec3 place;

                object->RS_getAimPoint(target.point, &place);
                if (!RS_sphereInView(&place, 2.0f, &view->camera->planes)) {
                    hidden_time += seconds;
                    if (hidden_time > 0.25f)
                        is_lost = 1;
                } else {
                    hidden_time = 0.0f;
                }
            } else {
                is_lost = 1;
            }
        } else if (!RS_modelInstanceGetVisibleViews(object->model_handle)) {
            hidden_time += seconds;
            if (hidden_time > 0.25f)
                is_lost = 1;
        } else {
            hidden_time = 0.0f;
        }
    }
    if (is_lost) {
        if (best >= 0) {
            RS_setTarget(objects[best]);
        } else {
            state = TARGETING_NOTHING;
            state_time = 0.0f;
            target.object_handle = -1;
        }
    } else {
        RS_statsSetTargetLocked(&level_stats, player->player);
    }
    return 0;
}

// A player on foot has let go of BUTTON_LOCK: half a second later, or when he presses it again, he can choose the next target.
int PLAYERactorTargeting::RS_updateEnds()
{
    if (state_time > 0.5f || player->RS_getInput()->RS_getButton(BUTTON_LOCK) != 0.0f) {
        player->RS_setLocking(player->RS_getInput()->RS_getButton(BUTTON_LOCK) != 0.0f);
        state = TARGETING_WAITS;
        state_time = 0.0f;
        return 1;
    }
    return 0;
}

// A player on foot fires at a target: keeps it while BUTTON_FIRE is down, and for another half a second.
int PLAYERactorTargeting::RS_updateFires()
{
    if (player->RS_getInput()->RS_getButton(BUTTON_FIRE) == 0.0f) {
        if (state_time > 0.5f) {
            target.object_handle = -1;
            state = TARGETING_WAITS;
            state_time = 0.0f;
            return 0;
        }
        return 0;
    }

    R3Object *object = RS_handleToObject(target.object_handle);

    if (object && object->health > 0) {
        for (int i = 0; i < object_count; i++) {
            if (target.object_handle == objects[i]) {
                target.point = object->RS_chooseAimPoint(&aim.position, 0);
                state_time = 0.0f;
                return 0;
            }
        }
    }
    target.object_handle = -1;
    state = TARGETING_WAITS;
    state_time = 0.0f;
    return 1;
}

// A player on foot: where he aims from and to, worked out once per frame. Without a target he aims where the stick points, or else straight
// ahead. Also makes the cone in front of him that his targets are looked for in.
const Transform *PLAYERactorTargeting::RS_getAim()
{
    if (has_aim)
        return &aim;

    aim = *player->RS_getTransform();
    aim.position.RS_addScaled(y_vector, 1.4f);
    if (state == TARGETING_WAITS && player->RS_getFirstController()->stick_direction.RS_lengthSquared() > 0.1f) {
        aim.rotation[2] = player->RS_getFirstController()->stick_direction;
        RS_transformStraighten(&aim);
    } else if (target.object_handle != -1) {
        R3Object *object = RS_handleToObject(target.object_handle);

        if (object) {
            aim.rotation[2].RS_setDifference(object->transform.position, aim.position);
            RS_vec3RemoveAxis(&aim.rotation[2], &aim.rotation[2], &aim.rotation[1]);
            RS_transformStraighten(&aim);
            if (state != TARGETING_LOCKED && aim.rotation[2].RS_dot(player->RS_getTransform()->rotation[2]) < 0.5f)
                target.object_handle = -1;
        }
    }

    Vec3 places[4]; // one on each side of the cone
    Vec3 side;

    cone_normals[0] = aim.rotation[2];
    places[0].RS_setAlong(aim.position, aim.rotation[2], targeting_cone_start);
    RS_rotateAroundAxisDeg(side, aim.rotation[2], aim.rotation[1], -targeting_cone_angle);
    RS_vec3CrossNormalized(&cone_normals[1], &aim.rotation[1], &side);
    places[1].RS_setAlong(places[0], aim.rotation[0], targeting_cone_width * -0.5f);
    cone_normals[2].RS_setNegative(aim.rotation[2]);
    places[2].RS_setAlong(places[0], aim.rotation[2], targeting_cone_length);
    RS_rotateAroundAxisDeg(side, aim.rotation[2], aim.rotation[1], targeting_cone_angle);
    RS_vec3CrossNormalized(&cone_normals[3], &side, &aim.rotation[1]);
    places[3].RS_setAlong(places[0], aim.rotation[0], targeting_cone_width * 0.5f);
    for (int i = 0; i < 4; i++)
        cone_distances[i] = places[i].RS_dot(cone_normals[i]);
    has_aim = 1;
    RS_updateObjectsInCone();
    return &aim;
}

// Finds what a player on foot could aim at: the objects in the cone in front of him, and those close to him outside of it. Remembers the nearest one of each kind. Only
// objects with health that he can see and that he may lock on count.
void PLAYERactorTargeting::RS_updateObjectsInCone()
{
    ObjectIterator iterator;
    View *view = RS_viewGet(player->player);
    float best_distance = 1.0e37f;
    float best_other_distance = 1.0e37f;

    other_object_count = 0;
    object_count = 0;
    best = -1;
    best_other = -1;
    for (int handle = RS_objectIterFirst(GRP_AIMING_AID_TEAM_1, &iterator); handle != NO_HANDLE
         && object_count < TARGETING_OBJECT_COUNT; handle = RS_objectIterNext(&iterator)) {
        R3Object *object = RS_handleToObject(handle);

        if (object->health <= 0 || object->object_flags & OBJECT_NO_LOCK_ON)
            continue;
        if (object->model_handle && !RS_modelInstanceGetVisibleViews(object->model_handle))
            continue;

        const Sphere *sphere = object->RS_getSphere();

        if (!object->model_handle && view && !RS_sphereInView(&sphere->center, sphere->radius, &view->camera->planes))
            continue;

        Vec3 way;

        way.RS_setDifference(aim.position, sphere->center);
        way.u.values[0] = aim.position.u.values[0] - sphere->center.u.values[0];
        way.u.values[2] = aim.position.u.values[2] - sphere->center.u.values[2];

        float distance = RS_estimateSqrt(way.u.values[0] * way.u.values[0] + way.u.values[2] * way.u.values[2]) - sphere->radius;
        unsigned int i;

        for (i = 0; i < 4; i++) {
            if (sphere->center.RS_dot(cone_normals[i]) < cone_distances[i] - sphere->radius)
                break;
        }
        if (i > 3) {
            if (distance < best_distance) {
                best = object_count;
                best_distance = distance;
            }
            objects[object_count++] = handle;
        } else if (other_object_count < TARGETING_OBJECT_COUNT && distance < outside_cone_range) {
            if (distance < best_other_distance) {
                best_other = other_object_count;
                best_other_distance = distance;
            }
            other_objects[other_object_count++] = handle;
        }
    }
}

PLAYERactorTargeting::PLAYERactorTargeting(PLAYERactor *player)
{
    this->player = player;
    is_on = 0;
    state = TARGETING_WAITS;
    other_object_count = 0;
    object_count = 0;
    best = -1;
    best_other = -1;
    target.object_handle = -1;
    shown.object_handle = -1;
    has_aim = 0;
    last_object = -1;
    shown_time = 0.0f;
}

// Destructor of what picks the targets of a player on foot: takes its locks away.
PLAYERactorTargeting::~PLAYERactorTargeting()
{
    if (is_on)
        RS_targetCompClearLocks(&target_computer_switch, player->player);
}

// A player on foot: copies the target that he has chosen. Returns 0 if there is none.
int PLAYERactorTargeting::RS_getLockedTarget(WeaponTarget *target)
{
    int is_locked;

    if (state == TARGETING_LOCKED) {
        *target = this->target;
        is_locked = 1;
    } else {
        is_locked = 0;
    }
    return is_locked;
}

// A player on foot: copies the target that he has chosen, or else the one that he aims at. Returns 0 if there is none.
int PLAYERactorTargeting::RS_getTarget(WeaponTarget *target)
{
    if (this->target.object_handle != -1) {
        *target = this->target;
        return 1;
    }
    if (best >= 0) {
        R3Object *object = RS_handleToObject(objects[best]);

        if (object) {
            target->object_handle = objects[best];
            target->point = object->RS_chooseAimPoint(&RS_getAim()->position, 0);
            return 1;
        }
    }
    return 0;
}

void PLAYERactorTargeting::RS_setTarget(int object_handle)
{
    R3Object *object = RS_handleToObject(object_handle);

    target.object_handle = object_handle;
    target.point = object->RS_chooseAimPoint(&aim.position, 0);
    state = TARGETING_LOCKED;
    state_time = 0.0f;
    hidden_time = 0.0f;
}

// A player on foot starts to aim: the targeting computer shows what he locks on to.
void PLAYERactorTargeting::RS_start()
{
    is_on = 1;
    state = TARGETING_WAITS;
    state_time = 0.0f;
    RS_targetCompSetLockMode(&target_computer_switch, player->player, 1);
    RS_targetCompSetMaxLocks(&target_computer_switch, player->player, TARGETING_LOCK_COUNT);
}

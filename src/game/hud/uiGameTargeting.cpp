#include "audio/events.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/input.h"
#include "player/player.h"
#include "system/pad.h"

enum { MAX_VIEW_LOCKS = 4 }; // that can be made in the picture of the targeting display, without lock_mode

// An object in a sorted list.
struct PickedObject {
    PickedObject *previous;
    PickedObject *next;
    float distance; // from the line, more or less: the length to the object times the difference between that and the way along the line
    R3Object *object;

    void RS_insertAfter(PickedObject *other)
    {
        if ((next = other->next))
            other->next->previous = this;
        previous = other;
        other->next = this;
    }

    void RS_clear()
    {
        previous = 0;
        next = 0;
    }

    void RS_remove()
    {
        if (previous)
            previous->next = next;
        if (next)
            next->previous = previous;
        RS_clear();
    }
};

// The targeting computers, which are off until RS_targetCompInit makes them, and their pictures.
TargetComputerSwitch target_computer_switch;

TargetComputers target_computers;

// Makes a targeting computer for each player, all of them off, and loads the textures of their pictures.
void RS_targetCompInit(TargetComputerSwitch *target_comp)
{
    unsigned int i;

    for (i = 0; i < game_hud.player_count; i++) {
        target_computers.computers[i] = new TargetComputer;

        TargetComputer *computer = target_computers.computers[i];

        computer->is_on = 0;
        computer->skips_frame = 0;
        computer->has_aim = 0;
        computer->has_target = 0;
        computer->target.object_handle = NO_HANDLE;
        computer->max_lock_count = 0;
        computer->lock_count = 0;
        computer->lock_mode = 0;
        computer->lock_order = 0;
        computer->has_far_place = 0;
        computer->has_transform = 0;
        computer->damage_per_lock = 100000; // so high that one lock is enough for an object
        computer->pick_count = 0;
        computer->is_charged = 0;
        computer->charged_fade = 0.0f;
        computer->shows_bomb_cross = 0;
        computer->hides_bomb_cross = 0;
        computer->bomb_cross_fade = 0.0f;
        computer->lock_mode_fade = 0.0f;
        computer->has_tap = 0;
        computer->is_hidden = 0;
        computer->tap_fade = 1.0f;
        computer->shown_fade = 1.0f;
        computer->lock_delay = 0.0f;
        computer->unk_bc = 0;
        computer->view_y = 0.0f;
        computer->view_x = 0.0f;
        computer->is_view_on = 0;
        computer->draws_in_box = 0;
        computer->view_fade = 0.0f;
        computer->hides_on_foot = 0;
        computer->hides_f4 = 0;
        computer->on_foot_fade = 0.0f;
        computer->shows_players = 0;
        for (unsigned int j = 0; j < 2; j++)
            computer->player_fades[j] = 0.0f;
    }
    for (i = 0; i < TARGET_IMAGE_COUNT; i++)
        target_computers.images[i].RS_init(target_image_names[i], 1);
    target_comp->is_on = 1;
}

// Makes an empty list out of its two ends.
inline void RS_connect(PickedObject &first, PickedObject &last)
{
    first.previous = 0;
    first.next = &last;
    last.previous = &first;
    last.next = 0;
}

// Finds the objects of a type that are nearest to the line along which a targeting computer aims, at most eight, the nearest first.
int RS_targetCompPickAlongAim(int *handles, const Vec3 *start, const Vec3 *direction, float range, int type)
{
    Vec3 offset;
    PickedObject first; // the ends of the list, not objects
    PickedObject last;
    PickedObject free_places;
    PickedObject places[MAX_TARGET_PICKS];
    ObjectIterator iterator;
    PickedObject *other;

    free_places.RS_clear();
    RS_connect(first, last);
    for (int i = 0; i < MAX_TARGET_PICKS; i++) {
        places[i].RS_clear();
        places[i].RS_insertAfter(&free_places);
    }

    for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        R3Object *object = RS_handleToObject(handle);

        if (object->health <= 0)
            continue;

        const Sphere *sphere = object->RS_getSphere();

        if (!sphere)
            continue;

        offset.RS_setDifference(sphere->center, *start);

        float along = offset.RS_dot(*direction);

        if (along <= 0.0f)
            continue;

        float length = RS_vec3Length(&offset);
        float squared = length * length - along * along;

        if (squared < 0.0f)
            continue;

        RS_sqrt(squared); // how far from the line it is, but that is not used
        if (along > range)
            continue;

        float distance = length * (length - along);
        PickedObject *place = free_places.next;

        // Without a free place, the last one goes if this one is nearer.
        if (!place) {
            other = last.previous;
            if (other->distance >= distance)
                place = other;
        }
        if (!place)
            continue;

        place->RS_remove();
        place->object = object;
        place->distance = distance;

        for (other = last.previous; other != &first; other = other->previous) {
            if (other->distance < place->distance)
                break;
        }
        place->RS_insertAfter(other);
    }

    int count = 0;

    for (other = first.next; other != &last; other = other->next)
        handles[count++] = other->object->handle;
    return count;
}

// Looks where a player's targeting display is on the screen: his targeting computer draws only in this box. While locks are made in the display, the
// C stick moves the place in it that he aims at.
void RS_targetCompUpdateView(int player)
{
    TargetComputer *computer = target_computers.computers[player];
    PLAYER *owner = player_manager->RS_getPlayer(player);
    const Vec2 *corners = RS_targetDisplayGetCorners(&target_display_switch, player);
    Input *input;

    if (!corners || RS_targetDisplayIsMoving(&target_display_switch, player) || !owner || !(input = owner->RS_getInput())) {
        computer->view_y = 0.0f;
        computer->view_x = 0.0f;
        if (computer->is_view_on)
            RS_targetCompClearLocks(&target_computer_switch, player);
        computer->is_view_on = 0;
        computer->draws_in_box = 0;
        return;
    }

    computer->draws_in_box = 1;
    computer->is_view_on = RS_targetDisplayIsLocking(&target_display_switch, player);
    if (computer->is_view_on) {
        const float *axes = input->axes;

        computer->view_x += (axes[PAD_C_STICK_X] - computer->view_x) * 0.25f;
        computer->view_y += (axes[PAD_C_STICK_Y] - computer->view_y) * 0.25f;
    } else {
        computer->view_y = 0.0f;
        computer->view_x = 0.0f;
    }

    computer->box_low = computer->box_high = corners[0];
    for (int i = 1; i < 4; i++) {
        computer->box_low.values[0] = corners[i].values[0] > computer->box_low.values[0] ? computer->box_low.values[0] : corners[i].values[0];
        computer->box_low.values[1] = corners[i].values[1] > computer->box_low.values[1] ? computer->box_low.values[1] : corners[i].values[1];
        computer->box_high.values[0] = corners[i].values[0] < computer->box_high.values[0] ? computer->box_high.values[0] : corners[i].values[0];
        computer->box_high.values[1] = corners[i].values[1] < computer->box_high.values[1] ? computer->box_high.values[1] : corners[i].values[1];
    }
    computer->box_low.values[0] = RS_clamp(computer->box_low.values[0], -1.0f, 1.0f);
    computer->box_low.values[1] = RS_clamp(computer->box_low.values[1], -1.0f, 1.0f);
    computer->box_high.values[0] = RS_clamp(computer->box_high.values[0], -1.0f, 1.0f);
    computer->box_high.values[1] = RS_clamp(computer->box_high.values[1], -1.0f, 1.0f);
}

// Whether an object is gone or has no health left.
inline int RS_isDestroyed(R3Object *object)
{
    int is_destroyed = object == 0;

    if (object && object->health <= 0)
        is_destroyed = 1;
    return is_destroyed;
}

// Updates the targeting computers of all players: fades their parts in and out, drops the locks on destroyed objects and tries
// to lock on to what the player aims at.
void RS_targetCompUpdate(TargetComputerSwitch *target_comp, float seconds)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        TargetComputer *computer = target_computers.computers[i];

        if (!computer->is_on)
            continue;

        if (computer->is_charged) {
            if (computer->charged_fade < 1.0f)
                computer->charged_fade = RS_min(computer->charged_fade + seconds * 2.0f, 1.0f);
        } else {
            if (computer->charged_fade > 0.0f)
                computer->charged_fade = RS_clamp(computer->charged_fade - seconds * 3.0f, 0.0f, 1.0f);
        }

        if (computer->shows_bomb_cross) {
            if (computer->bomb_cross_fade < 1.0f)
                computer->bomb_cross_fade = RS_min(computer->bomb_cross_fade + seconds * 2.0f, 1.0f);
        } else {
            if (computer->bomb_cross_fade > 0.0f)
                computer->bomb_cross_fade = RS_clamp(computer->bomb_cross_fade - seconds * 3.0f, 0.0f, 1.0f);
        }

        if (computer->lock_mode) {
            if (computer->lock_mode_fade < 1.0f)
                computer->lock_mode_fade = RS_min(computer->lock_mode_fade + seconds * 4.0f, 1.0f);
        } else {
            if (computer->lock_mode_fade > 0.0f)
                computer->lock_mode_fade = RS_clamp(computer->lock_mode_fade - seconds * 4.0f, 0.0f, 1.0f);
        }

        if (!computer->is_hidden) {
            if (computer->shown_fade < 1.0f)
                computer->shown_fade = RS_min(computer->shown_fade + seconds * 4.0f, 1.0f);
        } else {
            if (computer->shown_fade > 0.0f)
                computer->shown_fade = RS_clamp(computer->shown_fade - seconds * 4.0f, 0.0f, 1.0f);
        }

        if (!computer->has_tap) {
            if (computer->tap_fade < 1.0f)
                computer->tap_fade = RS_min(computer->tap_fade + seconds * 4.0f, 1.0f);
        } else {
            if (computer->tap_fade > 0.0f)
                computer->tap_fade = RS_clamp(computer->tap_fade - seconds * 4.0f, 0.0f, 1.0f);
        }

        if ((computer->hides_f4 || computer->hides_on_foot) && computer->on_foot_fade > 0.0f)
            computer->on_foot_fade = RS_clamp(computer->on_foot_fade - seconds * 4.0f, 0.0f, 1.0f);
        else if (!computer->hides_f4 && !computer->hides_on_foot && computer->on_foot_fade < 1.0f)
            computer->on_foot_fade = RS_min(computer->on_foot_fade + seconds * 2.0f, 1.0f);

        float last_view_fade = computer->view_fade;
        float view_fade;

        if (computer->is_view_on && !computer->lock_mode)
            view_fade = last_view_fade + seconds * 3.0f;
        else
            view_fade = last_view_fade + seconds * -3.0f;
        computer->view_fade = RS_clamp(view_fade, 0.0f, 1.0f);
        computer->lock_delay -= seconds;

        if (computer->lock_count) {
            int lock = RS_placeListFirst(computer->lock_order);

            while (lock != NO_INDEX) {
                int next = RS_placeListNext(computer->lock_order, lock);

                if (RS_isDestroyed(RS_handleToObject(computer->locks[lock].target.object_handle))) {
                    RS_targetCompRemoveLock(target_comp, i, lock);
                } else if (computer->locks[lock].marker_time > 0.0f) {
                    computer->locks[lock].marker_time -= seconds * 4.0f;
                    if (computer->locks[lock].marker_time < 0.0f)
                        computer->locks[lock].marker_time = 0.0f;
                }
                lock = next;
            }
        }

        RS_targetCompUpdateView(i);

        if (!computer->has_aim || computer->mode == TARGET_COMPUTER_ON_FOOT)
            continue;

        GroundHit hit;

        computer->has_aim = 0;
        // It aims at nothing behind the ground.
        if (RS_collideRay(&computer->aim_start, &computer->aim_direction, computer->aim_distance, RAY_TILES | RAY_WATER, &hit, 0, 0, 0, 0))
            computer->aim_distance = hit.distance;

        PLAYER *player = player_manager->RS_getPlayer(i);

        if (player) {
            switch (player->RS_getObject()->affiliation) {
            case SIDE_REBEL:
            case SIDE_IMPERIAL:
            case SIDE_NEUTRAL:
                computer->target_type = GRP_AIMING_AID_TEAM_1;
                break;
            case SIDE_TEAM_1:
                computer->target_type = GRP_AIMING_AID_TEAM_1;
                break;
            case SIDE_TEAM_2:
                computer->target_type = GRP_AIMING_AID_TEAM_2;
                break;
            case SIDE_TEAM_3:
                computer->target_type = GRP_AIMING_AID_TEAM_3;
                break;
            case SIDE_TEAM_4:
                computer->target_type = GRP_AIMING_AID_TEAM_4;
                break;
            }
        }

        computer->pick_count = RS_targetCompPickAlongAim(computer->picks, &computer->aim_start, &computer->aim_direction,
            computer->aim_distance, computer->target_type);
        if (computer->pick_count) {
            R3Object *object = RS_handleToObject(computer->picks[0]);

            RS_targetCompTryLock(target_comp, i, object->handle,
                object->RS_chooseAimPoint(&computer->aim_start, &computer->aim_direction));
        }
    }
}

// Turns a player's targeting computer on, without locks. The mode decides what the crosshair looks like.
void RS_targetCompTurnOn(TargetComputerSwitch *target_comp, int player, int mode)
{
    if (!target_comp->is_on)
        return;

    TargetComputer *computer = target_computers.computers[player];

    computer->is_on = 1;
    computer->mode = mode;
    computer->target_type = GRP_AIMING_AID_TEAM_1;
    computer->skips_frame = 0;
    computer->has_aim = 0;
    computer->has_target = 0;
    computer->target.object_handle = NO_HANDLE;
    computer->max_lock_count = 0;
    computer->lock_count = 0;
    computer->lock_mode = 0;
    computer->has_far_place = 0;
    computer->has_transform = 0;
    computer->damage_per_lock = 100000; // so high that one lock is enough for an object
    computer->pick_count = 0;
    computer->is_charged = 0;
    computer->charged_fade = 0.0f;
    computer->shows_bomb_cross = 0;
    computer->hides_bomb_cross = 0;
    computer->bomb_cross_fade = 0.0f;
    computer->lock_mode_fade = 0.0f;
    computer->has_tap = 0;
    computer->is_hidden = 0;
    computer->tap_fade = 1.0f;
    computer->shown_fade = 1.0f;
    computer->lock_delay = 0.0f;
    computer->unk_bc = 0;
    computer->view_y = 0.0f;
    computer->view_x = 0.0f;
    computer->is_view_on = 0;
    computer->draws_in_box = 0;
    computer->view_fade = 0.0f;
    computer->hides_on_foot = 0;
    computer->hides_f4 = 0;
    computer->on_foot_fade = 0.0f;
    computer->shows_players = 0;
    RS_targetCompSetMaxLocks(target_comp, player, 0);
    RS_targetCompSetLockMode(target_comp, player, 0);
}

// Finds the place that a player's targeting computer aims at: a point of its target, the place that was set, or a place in front of
// the player. For a player on foot only the target of the chosen lock counts.
int RS_targetCompGetAimPlace(TargetComputerSwitch *target_comp, int player, Vec3 *place)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->is_on)
        return 0;

    const WeaponTarget *target;
    R3Object *object;

    if (computer->mode == TARGET_COMPUTER_ON_FOOT) {
        if ((target = RS_targetCompGetChosenTarget(target_comp, player)) && (object = RS_handleToObject(target->object_handle)))
            object->RS_getAimPoint(target->point, place);
        else
            *place = computer->far_place;
        return 1;
    } else {
        if (computer->has_target && (object = RS_handleToObject(computer->target.object_handle))) {
            object->RS_getAimPoint(computer->target.point, place);
        } else if (computer->has_far_place) {
            *place = computer->far_place;
        } else {
            const Transform *transform = computer->has_transform ? &computer->transform : player_manager->RS_getPlayer(player)->RS_getTransform();

            place->RS_setAlong(transform->position, transform->rotation[2], 320.0f);
        }
    }
    return 1;
}

// Locks on to an object that the player aims at, if it was his target before, too, and the line that he aims along hits it before the ground. The
// same object gets more locks until they are enough to destroy it, one after another. In the targeting display it gets only one, and none if his
// wingmen have it as a target already.
void RS_targetCompTryLock(TargetComputerSwitch *target_comp, int player, int object_handle, int point)
{
    TargetComputer *computer = target_computers.computers[player];
    int is_blocked = 1;

    if (object_handle == NO_HANDLE) {
        computer->has_target = 0;
        computer->target.object_handle = NO_HANDLE;
        return;
    }

    unsigned int max_locks;

    if (!computer->is_view_on || computer->lock_mode)
        max_locks = computer->max_lock_count;
    else
        max_locks = MAX_VIEW_LOCKS;

    if (object_handle == computer->target.object_handle) {
        R3Object *object;

        if (max_locks && (object = RS_handleToObject(object_handle)) != 0) {
            GroundHit hit;

            if (RS_rayHitObject(object_handle, &computer->aim_start, &computer->aim_direction, computer->aim_distance, 1.0f, RAY_NO_MODELS,
                    &hit))
                is_blocked = 0;

            if (!is_blocked) {
                if (computer->is_view_on && RS_objectHasType(object, player == 0 ? GRP_WINGMAN_PLAYER_1_TARGETS : GRP_WINGMAN_PLAYER_2_TARGETS))
                    is_blocked = 1;

                if (!is_blocked) {
                    unsigned int locks = RS_targetCompLocksOn(target_comp, player, object_handle);

                    if (computer->is_view_on && !computer->lock_mode) {
                        if (locks) {
                            computer->lock_delay = 0.5f;
                        } else if (computer->lock_delay <= 0.0f) {
                            RS_targetCompAddLock(target_comp, player, object_handle, point, TARGET_LOCK_NORMAL);
                            computer->lock_delay = 0.1f;
                        }
                    } else if (computer->lock_delay <= 0.0f && locks * computer->damage_per_lock < object->health
                        && locks < max_locks) {
                        RS_targetCompAddLock(target_comp, player, object_handle, point, TARGET_LOCK_NORMAL);
                        computer->lock_delay = 0.1f;
                    }
                }
            }
        }
    } else {
        computer->lock_delay = 0.01f;
    }

    computer->has_target = 1;
    computer->target.point = point;
    computer->target.object_handle = object_handle;
}

// Adds a lock to a player's targeting computer. If it has as many as it can have, the oldest one goes.
void RS_targetCompAddLock(TargetComputerSwitch *target_comp, int player, int object_handle, int point, int kind)
{
    TargetComputer *computer = target_computers.computers[player];
    unsigned int max_locks;

    if (!computer->is_view_on || computer->lock_mode)
        max_locks = computer->lock_mode ? computer->max_lock_count : 0;
    else
        max_locks = MAX_VIEW_LOCKS;

    if (!max_locks)
        return;

    if (!computer->lock_order)
        computer->lock_order = RS_placeListCreate(MAX_TARGET_LOCKS);
    if (computer->lock_count >= max_locks)
        RS_targetCompRemoveLock(target_comp, player, RS_placeListFirst(computer->lock_order));

    int lock = RS_placeListTake(computer->lock_order);

    computer->locks[lock].target.object_handle = object_handle;
    computer->locks[lock].target.point = point;
    computer->locks[lock].marker_time = 1.0f;
    computer->locks[lock].index = 0;
    computer->locks[lock].kind = kind;
    computer->lock_count++;

    u8 index = 0;

    for (lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock)) {
        if (object_handle == computer->locks[lock].target.object_handle && point == computer->locks[lock].target.point)
            computer->locks[lock].index = index++;
    }

    RS_eventPlay("targeting_computer_lockon");
}

// Removes all locks of a player on an object.
void RS_targetCompRemoveLocksOn(TargetComputerSwitch *target_comp, int player, int object_handle)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on)
        return;

    int lock = RS_placeListFirst(computer->lock_order);

    while (lock != NO_INDEX && computer->locks[lock].target.object_handle != object_handle)
        lock = RS_placeListNext(computer->lock_order, lock);

    if (lock != NO_INDEX) {
        RS_removeLock(player, lock);
        RS_targetCompRemoveLocksOn(target_comp, player, object_handle); // the next one
    }
}

// Sets how many locks a player can have. If there are more already, the oldest ones go.
void RS_targetCompSetMaxLocks(TargetComputerSwitch *target_comp, int player, unsigned int count)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on)
        return;

    while (computer->lock_count > count)
        RS_removeLock(player, RS_placeListFirst(computer->lock_order));
    computer->max_lock_count = count;
}

// Returns whether a place is in front of a camera, and where it is seen from it.
inline int RS_isInFront(Vec3 *result, ViewCamera *camera, const Vec3 *place)
{
    PSMTXMultVec(result, camera->view_matrix[0], place);
    return -result->u.values[2] > camera->near_distance;
}

// The angle between two directions around an axis, in radians. flat becomes the first one without its part along the axis; cross is
// overwritten.
inline float RS_getAngleAround(const Vec3 &from, const Vec3 &to, const Vec3 &axis, Vec3 &flat, Vec3 &cross)
{
    RS_vec3Normalize(RS_vec3RemoveAxis(&flat, &from, &axis));

    float angle = RS_acos(flat.RS_dot(to));

    if (RS_vec3Cross(&cross, &flat, &to)->RS_dot(axis) < 0.0f)
        angle = -angle;
    return angle;
}

// How far something leans to the side as a camera sees it, in degrees.
inline float RS_getLeaning(const Transform *transform, ViewCamera *camera, Vec3 &cross)
{
    Vec3 up;

    return RS_toDegrees(RS_getAngleAround(transform->rotation[1], camera->up[0], camera->forward[0], up, cross));
}

// Draws what a player's targeting computer shows: markers around the targets that rockets will go to, markers around the other players or arrows to
// those that are not in the picture, and the crosshair. The crosshair is at a place far ahead in the direction of the ship, and for most craft it has a
// second part at a nearer one. It also works out from where and where to the targeting computer aims.
void RS_targetCompDraw(TargetComputerSwitch *target_comp, int player)
{
    Vec3 far_place; // where the crosshair is
    Vec3 near_place; // where its second part is
    Vec4 projected;
    Vec3 screen[2]; // the two above
    HudPlace place;
    Vec3 vector;
    Matrix34 matrix;
    Color lock_color;
    Color color;
    TargetComputer *computer = target_computers.computers[player];
    Viewport *viewport = current_view->viewport;
    const Transform *transform = 0;
    float size = 1.0f;

    if (!target_comp->is_on || !computer->is_on)
        return;

    float opacity = game_hud.RS_getOpacity(player);

    if (opacity <= 0.0f)
        return;
    if (computer->skips_frame) {
        computer->skips_frame = 0;
        return;
    }

    RS_shadingResetMaterial(shading_state);

    HudOffset offset;

    offset.alignment = IMAGE_DRAW_CENTERED;
    place.scale_x = place.scale_y = size;

    ViewCamera *camera = current_view->camera;
    PLAYER *owner = player_manager ? player_manager->RS_getPlayer(player) : 0;

    if (computer->has_far_place) {
        near_place = computer->far_place;
        far_place = near_place;
    } else {
        if (computer->has_transform) {
            transform = &computer->transform;
        } else {
            if (!owner)
                return;
            transform = owner->RS_getTransform();
        }

        if (computer->mode == TARGET_COMPUTER_ON_FOOT) {
            Vec3 edge;
            Vec3 line;
            Vec3 middle;
            float nearest = 1000.0f; // how far it is to the first side of what the camera sees
            float length;

            for (int i = 0; i < 5; i++) {
                float distance = camera->plane_normals[i].RS_dot(transform->position) - camera->plane_distances[i];

                length = camera->plane_normals[i].RS_dot(transform->rotation[2]);

                if (RS_abs(length) < 0.00001)
                    continue;

                length = distance / -length;
                if (length >= 0.0f && length < nearest)
                    nearest = length;
            }

            // Where the direction of the player leaves the picture. After that, these are places in the picture.
            edge.RS_setAlong(transform->position, transform->rotation[2], nearest);
            RS_cameraProject(camera, &far_place, &transform->position, 0, 0);
            RS_cameraProject(camera, &near_place, &edge, 0, 0);
            line.RS_setDifference(near_place, far_place);

            if (owner && owner->RS_isInCockpitView()) {
                far_place.RS_setAlong(camera->draw_position, camera->forward[0], 100.0f);
                size = 1.0f;
                computer->hides_on_foot = computer->lock_count != 0;
            } else {
                // Two thirds of the way there
                middle.RS_setAlong(far_place, line, 0.66f);
                RS_cameraUnproject(camera, &far_place, &middle, 0, 0);
                size = (1.0f - transform->rotation[2].RS_dot(camera->forward[0])) * 0.25f + 0.5f;

                // It is hidden while he has locks, and when he aims towards the camera and is near to it.
                length = (10.0f - RS_vec3Distance(&transform->position, &camera->draw_position)) * 0.007f - 0.95f;

                if (transform->rotation[2].RS_dot(camera->forward[0]) < length || computer->lock_count)
                    computer->hides_on_foot = 1;
                else
                    computer->hides_on_foot = 0;
            }
            computer->far_place = far_place;
        } else {
            far_place.RS_setAlong(transform->position, transform->rotation[2], 320.0f);
            near_place.RS_setAlong(transform->position, transform->rotation[2], 70.0f);
        }
    }

    RS_hudSetScaleForViewport(0);
    RS_hudSetPlace(0);
    if (RS_cameraProject(camera, &screen[0], &far_place, 0, 0) == 0.0f)
        return;
    if (RS_cameraProject(camera, &screen[1], &near_place, 0, 0) == 0.0f)
        return;

    if (computer->draws_in_box)
        RS_viewportSetScissor(viewport, 0, (computer->box_low.values[0] + 1.0f) * 0.5f, (1.0f - computer->box_high.values[1]) * 0.5f,
            (computer->box_high.values[0] - computer->box_low.values[0]) * 0.5f,
            (computer->box_high.values[1] - computer->box_low.values[1]) * 0.5f);

    // The line that it aims along: from the camera through the crosshair, or through the place in the targeting display.
    // Without the display it begins only a little in front of the player.
    if (computer->is_view_on) {
        vector.u.values[0] = computer->view_x * (1.0f - computer->lock_mode_fade) + screen[0].u.values[0];
        vector.u.values[1] = computer->view_y * (1.0f - computer->lock_mode_fade) + screen[0].u.values[1];
        vector.u.values[0] = RS_clamp(vector.u.values[0], computer->box_low.values[0], computer->box_high.values[0]);
        vector.u.values[1] = RS_clamp(vector.u.values[1], computer->box_low.values[1], computer->box_high.values[1]);
        vector.u.values[2] = screen[0].u.values[2];
        PSMTXMultVec(&computer->aim_start, camera->facing_matrix[0], &vector);
        RS_cameraUnproject(camera, &computer->aim_direction, &vector, 0, 0);
        computer->aim_direction.RS_setDifference(computer->aim_direction, computer->aim_start);
        RS_vec3Normalize(&computer->aim_direction);
        RS_drawTargetImage(TARGET_IMAGE_LOCK_S_2, vector.u.values[0], vector.u.values[1], 0.85f, &target_view_sight_color, computer->view_fade, 0);
    } else {
        PSMTXMultVec(&computer->aim_start, camera->facing_matrix[0], &screen[0]);
        computer->aim_direction.RS_setDifference(far_place, computer->aim_start);
        RS_vec3Normalize(&computer->aim_direction);
        if (transform)
            computer->aim_start.RS_addScaled(computer->aim_direction, RS_vec3Distance(&camera->draw_position, &transform->position) + 5.0f);
    }
    computer->aim_distance = camera->far_distance * 0.75f;
    computer->has_aim = 1;

    if (computer->lock_count) {
        ViewCamera *view_camera = current_view->camera;

        RS_colorLerp(&lock_color, &target_view_lock_color, &target_lock_color, computer->view_fade);
        place.scale_x = place.scale_y = 1.0f;

        for (int lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock)) {
            R3Object *object = RS_handleToObject(computer->locks[lock].target.object_handle);

            if (!object)
                continue;

            Vec3 position;

            object->RS_getAimPoint(computer->locks[lock].target.point, &position);
            if (!RS_isInFront(&position, view_camera, &position))
                continue;
            // Only the first lock on a target keeps its marker.
            if (computer->locks[lock].index && computer->locks[lock].marker_time <= 0.0f)
                continue;
            RS_mtx44MultVec3(&projected, view_camera->projection, &position);
            if (projected.w == 0.0f)
                continue;

            const Color *marker_color;
            float scale;
            float marker_opacity;

            switch (computer->locks[lock].kind) {
            case TARGET_LOCK_CHOSEN:
                marker_color = &target_lock_color;
                scale = 0.75f;
                marker_opacity = 0.9f;
                break;
            case TARGET_LOCK_WAITING:
                marker_color = &target_waiting_lock_color;
                scale = 0.75f;
                marker_opacity = 0.9f;
                break;
            default:
                marker_color = &lock_color;
                scale = 1.0f;
                marker_opacity = 0.55f;
                break;
            }

            place.x = projected.x / projected.w;
            place.y = projected.y / projected.w;
            RS_hudSetRelativePlace(&place);

            // A new marker comes from farther away and turns by 45 degrees meanwhile. Its four arrows lie around the target.
            unsigned short distance = (short)(computer->locks[lock].marker_time * 20.0f + 20.0f);

            marker_opacity *= (1.0f - computer->locks[lock].marker_time) * opacity * computer->shown_fade;
            RS_mtxFromRotZ(matrix, computer->locks[lock].marker_time * 45.0f);
            fn_8003ED14(matrix, scale);
            offset.x = 0;
            offset.y = distance;
            RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_TOP], &offset, marker_color, marker_opacity, &matrix);
            offset.x = distance;
            offset.y = 0;
            RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_RIGHT], &offset, marker_color, marker_opacity, &matrix);
            offset.x = 0;
            offset.y = -distance;
            RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_BOTTOM], &offset, marker_color, marker_opacity, &matrix);
            offset.x = -distance;
            offset.y = 0;
            RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_LEFT], &offset, marker_color, marker_opacity, &matrix);
        }
    }

    if (computer->shows_players) {
        ViewCamera *view_camera = current_view->camera;

        place.scale_x = place.scale_y = 1.0f;
        for (unsigned int i = 0; i < game_hud.player_count; i++) {
            int is_in_picture = 0;

            if (i == player)
                continue;

            PLAYER *other = player_manager->RS_getPlayer(i);

            if (!other || RS_playerStateGet(&other->player_state))
                continue;

            const Sphere *sphere = other->RS_getObject()->RS_getSphere();
            Vec3 position;

            while (PSMTXMultVec(&position, view_camera->view_matrix[0], &sphere->center), -position.u.values[2] > view_camera->near_distance) {
                RS_mtx44MultVec3(&projected, view_camera->projection, &position);
                if (projected.w != 0.0f) {
                    place.x = projected.x / projected.w;
                    place.y = projected.y / projected.w;
                    if (RS_abs(place.x) > 1.1f || RS_abs(place.y) > 1.2f)
                        break;
                    RS_hudSetRelativePlace(&place);

                    // How large he is in the picture: there is only a marker around him while he is small.
                    position.RS_addScaled(view_camera->up[0], sphere->radius);
                    RS_mtx44MultVec3(&projected, view_camera->projection, &position);
                    if (projected.w == 0.0f)
                        break;
                    is_in_picture = 1;
                    position.u.values[0] = projected.x / projected.w;
                    position.u.values[1] = projected.y / projected.w;

                    float x = place.x - position.u.values[0];
                    float y = place.y - position.u.values[1];
                    float marker_opacity = 1.0f - (RS_sqrt(x * x + y * y) - 0.2f) * 20.0f;

                    if (marker_opacity <= 0.0f)
                        break;
                    if (marker_opacity > 1.0f)
                        marker_opacity = 1.0f;
                    RS_mtxFromRotZ(matrix, 45.0f);
                    offset.x = 0;
                    offset.y = 20;
                    RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_TOP], &offset, &target_sight_color, marker_opacity, &matrix);
                    offset.x = 20;
                    offset.y = 0;
                    RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_RIGHT], &offset, &target_sight_color, marker_opacity, &matrix);
                    offset.x = 0;
                    offset.y = -20;
                    RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_BOTTOM], &offset, &target_sight_color, marker_opacity, &matrix);
                    offset.x = -20;
                    offset.y = 0;
                    RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_LEFT], &offset, &target_sight_color, marker_opacity, &matrix);
                }
                break;
            }

            if (!is_in_picture)
                computer->player_fades[i] = RS_min(frame_seconds * 4.0f + computer->player_fades[i], 1.0f);
            else
                computer->player_fades[i] = RS_max(computer->player_fades[i] - frame_seconds * 4.0f, 0.0f);

            // The arrow that points at him, three quarters of the way to the edge of the picture
            if (computer->player_fades[i] > 0.0f) {
                vector.RS_setDifference(sphere->center, view_camera->draw_position);
                RS_vec3RemoveAxis(&vector, &vector, &view_camera->forward[0]);
                RS_vec3Normalize(&vector);

                float angle = RS_acos(view_camera->up[0].RS_dot(vector));

                if (vector.RS_dot(view_camera->side[0]) < 0.0f)
                    angle = -angle;
                RS_mtxFromRotZ(matrix, RS_toDegrees(angle));
                vector.RS_set(0.0f, 0.75f, 0.0f);
                PSMTXMultVec(&vector, matrix, &vector);
                place.x = vector.u.values[0];
                place.y = vector.u.values[1];
                place.scale_x = place.scale_y = 1.5f;
                RS_hudSetRelativePlace(&place);
                offset.x = 0;
                offset.y = 0;
                RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_ARROW_BOTTOM], &offset, &target_sight_color, computer->player_fades[i], &matrix);
            }
        }
    }

    float cross_opacity = (1.0f - computer->bomb_cross_fade) * (1.0f - computer->lock_mode_fade) * (1.0f - computer->view_fade) * opacity
        * computer->shown_fade * computer->tap_fade;

    if (!RS_hasSetting(GAME_SETTING_CROSSHAIR))
        cross_opacity = 0.0f;

    switch (computer->mode) {
    case TARGET_COMPUTER_WALKER:
        RS_drawTargetImage(TARGET_IMAGE_CROSS_S, screen[0].u.values[0], screen[0].u.values[1], 1.0f, &crosshair_walker_color, cross_opacity, 0);
        RS_drawTargetImage(TARGET_IMAGE_LOCK_SS, screen[0].u.values[0], screen[0].u.values[1], 1.25f, &target_sight_color,
            computer->lock_mode_fade, 0);
        break;
    case TARGET_COMPUTER_CRAFT:
    case TARGET_COMPUTER_GUN:
        RS_colorLerp(&color, &crosshair_charged_color, &crosshair_color, computer->charged_fade);
        if (transform) {
            float angle = RS_getLeaning(transform, camera, vector);

            RS_mtxFromRotZ(matrix, angle);
        } else {
            RS_mtxIdentity(matrix);
        }
        RS_drawTargetImage(TARGET_IMAGE_CROSS_S, screen[0].u.values[0], screen[0].u.values[1], 1.0f, &color, cross_opacity, &matrix);
        RS_drawTargetImage(TARGET_IMAGE_LOCK_S_2, screen[0].u.values[0], screen[0].u.values[1], 0.85f, &target_sight_color,
            computer->lock_mode_fade, &matrix);

        if (!game_hud.RS_isOnPanels(player) && computer->mode != TARGET_COMPUTER_GUN) {
            RS_drawTargetImage(TARGET_IMAGE_CROSS_L, screen[1].u.values[0], screen[1].u.values[1], 1.0f, &color, cross_opacity,
                &matrix);

            float x = screen[1].u.values[0] - screen[0].u.values[0];
            float y = screen[1].u.values[1] - screen[0].u.values[1];

            // The two sides of the second part, farther apart the farther it is from the crosshair
            vector.RS_clear();
            vector.u.values[0] = RS_sqrt(x * x + y * y) * 0.125f + 0.04f;
            PSMTXMultVec(&vector, matrix, &vector);
            RS_drawTargetImage(TARGET_IMAGE_CROSS_LL, screen[1].u.values[0] - vector.u.values[0],
                screen[1].u.values[1] - vector.u.values[1], 1.0f, &color, cross_opacity, &matrix);
            RS_drawTargetImage(TARGET_IMAGE_CROSS_RL, screen[1].u.values[0] + vector.u.values[0],
                screen[1].u.values[1] + vector.u.values[1], 1.0f, &color, cross_opacity, &matrix);
        }
        break;
    case TARGET_COMPUTER_SPEEDER_BIKE:
        RS_colorLerp(&color, &crosshair_charged_color, &crosshair_color, computer->charged_fade);
        RS_drawTargetImage(TARGET_IMAGE_CROSS_S, screen[0].u.values[0], screen[0].u.values[1], 0.75f, &color, cross_opacity, 0);
        break;
    case TARGET_COMPUTER_TIE_BOMBER:
        if (transform) {
            float angle = RS_getLeaning(transform, camera, vector);

            RS_mtxFromRotZ(matrix, angle);
        } else {
            RS_mtxIdentity(matrix);
        }
        RS_drawTargetImage(TARGET_IMAGE_LOCK_S_2, screen[0].u.values[0], screen[0].u.values[1], 0.85f, &target_sight_color, cross_opacity, 0);
        RS_drawTargetImage(TARGET_IMAGE_LOCK_S_2, screen[0].u.values[0], screen[0].u.values[1], 0.85f, &target_sight_color,
            computer->lock_mode_fade, &matrix);
        break;
    case TARGET_COMPUTER_ON_FOOT:
        RS_colorLerp(&color, &crosshair_charged_color, &crosshair_on_foot_color, computer->charged_fade);
        place.x = screen[0].u.values[0];
        place.y = screen[0].u.values[1];
        RS_hudSetRelativePlace(&place);
        RS_mtxFromScale(matrix, size);
        offset.x = 0;
        offset.y = 0;
        RS_hudElementDraw(&target_computers.images[TARGET_IMAGE_CROSS_S], &offset, &color,
            computer->on_foot_fade * computer->shown_fade * computer->tap_fade, &matrix);
        break;
    }

    if (computer->shows_bomb_cross && !computer->hides_bomb_cross && !RS_targetDisplayGetBombCamera(&target_display_switch, player)) {
        if (RS_cameraProject(camera, &screen[0], &computer->bomb_cross_place, 0, 0) != 0.0f)
            RS_drawTargetImage(TARGET_IMAGE_CROSS_L, screen[0].u.values[0], screen[0].u.values[1], 1.0f, &bomb_cross_color,
                opacity * computer->bomb_cross_fade * computer->shown_fade, 0);
    }

    if (computer->draws_in_box)
        RS_viewportClearScissor(viewport);
}

// Draws the cross that a player's targeting computer shows on a place in the world, set by RS_targetCompMoveBombCross.
void RS_targetCompDrawBombCross(TargetComputerSwitch *target_comp, int player)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!computer->shows_bomb_cross || computer->hides_bomb_cross)
        return;

    RS_hudSetScaleForViewport(0);
    RS_hudSetPlace(0);

    Vec3 screen;

    if (RS_cameraProject(current_view->camera, &screen, &computer->bomb_cross_place, 0, 0) == 0.0f)
        return;

    RS_drawTargetImage(TARGET_IMAGE_CROSS_L, screen.u.values[0], screen.u.values[1], 1.0f, &bomb_cross_panel_color,
        game_hud.RS_getOpacity(player) * computer->bomb_cross_fade, 0);
}

// Removes the targeting computers of all players and frees the textures of their pictures.
void RS_targetCompFree(TargetComputerSwitch *target_comp)
{
    for (unsigned int i = 0; i < game_hud.player_count; i++) {
        TargetComputer *computer = target_computers.computers[i];

        if (computer->lock_order)
            RS_placeListDestroy(computer->lock_order);
        delete computer;
    }
    for (unsigned int i = 0; i < TARGET_IMAGE_COUNT; i++)
        RS_imageFree(&target_computers.images[i]);
    target_comp->is_on = 0;
}

// Turns a player's targeting computer off.
void RS_targetCompTurnOff(TargetComputerSwitch *target_comp, int player)
{
    if (target_comp->is_on)
        target_computers.computers[player]->is_on = 0;
}

// Whether a player's targeting computer is on.
int RS_targetCompIsOn(TargetComputerSwitch *target_comp, int player)
{
    return target_comp->is_on ? target_computers.computers[player]->is_on : 0;
}

// Hides or shows the crosshair and the locks of a player's targeting computer. is_at_once: without a fade.
void RS_targetCompSetHidden(TargetComputerSwitch *target_comp, int player, int is_hidden, int is_at_once)
{
    if (!target_comp->is_on)
        return;

    target_computers.computers[player]->is_hidden = is_hidden;
    if (is_at_once) {
        TargetComputer *computer = target_computers.computers[player];

        if (is_hidden)
            computer->shown_fade = 0.0f;
        else
            computer->shown_fade = 1.0f;
    }
}

// Tells a player's targeting computer whether a single shot is waiting: then it doesn't show the crosshair. is_at_once: without a
// fade.
void RS_targetCompSetTapFlag(TargetComputerSwitch *target_comp, int player, int has_tap, int is_at_once)
{
    if (!target_comp->is_on)
        return;

    target_computers.computers[player]->has_tap = has_tap;
    if (is_at_once) {
        TargetComputer *computer = target_computers.computers[player];

        if (has_tap)
            computer->tap_fade = 0.0f;
        else
            computer->tap_fade = 1.0f;
    }
}

// Lets the crosshair of a player's targeting computer show by its color that a weapon is charged, or ends that.
void RS_targetCompSetCharged(TargetComputerSwitch *target_comp, int player, int is_on)
{
    if (!target_comp->is_on)
        return;
    target_computers.computers[player]->is_charged = is_on;
}

// Shows or hides the cross for the place where a player's bomb would fall.
void RS_targetCompShowBombCross(TargetComputerSwitch *target_comp, int player, int is_on)
{
    if (target_comp->is_on)
        target_computers.computers[player]->shows_bomb_cross = is_on;
}

// Moves the cross that a player's targeting computer shows on a place in the world, or hides it if there is no place.
void RS_targetCompMoveBombCross(TargetComputerSwitch *target_comp, int player, const Vec3 *place)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->shows_bomb_cross)
        return;

    if (place) {
        computer->bomb_cross_place = *place;
        computer->hides_bomb_cross = 0;
    } else {
        computer->hides_bomb_cross = 1;
    }
}

// Puts the crosshair of a player's targeting computer on a place in the world, or lets it follow the player's direction again.
void RS_targetCompSetCrosshairPlace(TargetComputerSwitch *target_comp, int player, const Vec3 *place)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->is_on)
        return;

    if (place) {
        computer->has_far_place = 1;
        computer->far_place = *place;
    } else {
        computer->has_far_place = 0;
    }
}

// Lets a player's targeting computer aim from another place than the player's own, or from that again.
void RS_targetCompSetAimTransform(TargetComputerSwitch *target_comp, int player, const Transform *transform)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->is_on)
        return;

    if (transform) {
        computer->has_transform = 1;
        computer->transform = *transform;
    } else {
        computer->has_transform = 0;
    }
}

// What a player's targeting computer aims at, or 0.
const WeaponTarget *RS_targetCompGetTarget(TargetComputerSwitch *target_comp, int player)
{
    if (!target_comp->is_on)
        return 0;

    TargetComputer *computer = target_computers.computers[player];

    if (!computer->is_on || !computer->has_target)
        return 0;
    return &computer->target;
}

// Lets a player's targeting computer make locks at the crosshair, or ends that; then only its picture in the targeting display can.
void RS_targetCompSetLockMode(TargetComputerSwitch *target_comp, int player, int lock_mode)
{
    TargetComputer *computer = target_computers.computers[player];

    if (target_comp->is_on)
        computer->lock_mode = lock_mode;
}

// Removes one of a player's locks and gives the others on the same target new numbers.
void RS_targetCompRemoveLock(TargetComputerSwitch *target_comp, int player, int lock)
{
    RS_removeLock(player, lock);
}

// Counts a player's locks on an object.
int RS_targetCompLocksOn(TargetComputerSwitch *target_comp, int player, int object_handle)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->lock_count)
        return 0;

    int count = 0;

    for (int lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock)) {
        if (computer->locks[lock].target.object_handle == object_handle)
            count++;
    }
    return count;
}

// Makes a list of the targets of a player's locks, the oldest first. It is valid until the next call.
const WeaponTarget *RS_targetCompGetLockTargets(TargetComputerSwitch *target_comp, int player, int *count)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->lock_count) {
        *count = 0;
        return 0;
    }

    int target_count = 0;

    for (int lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock))
        computer->lock_targets[target_count++] = computer->locks[lock].target;
    *count = target_count;
    return computer->lock_targets;
}

// Copies the targets of a player's locks, the oldest first.
int RS_targetCompTakeLocks(TargetComputerSwitch *target_comp, int player, WeaponTarget *targets, int room)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->lock_count)
        return 0;

    unsigned int count = 0;

    for (int lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX && count < room;
         lock = RS_placeListNext(computer->lock_order, lock)) {
        targets[count++] = computer->locks[lock].target;
    }
    return count;
}

// Whether a player has locks that were made in the targeting computer's view, not with the crosshair.
int RS_targetCompHasViewLocks(TargetComputerSwitch *target_comp, int player)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->lock_count || !computer->is_view_on || computer->lock_mode)
        return 0;
    return 1;
}

// Removes all locks of a player.
void RS_targetCompClearLocks(TargetComputerSwitch *target_comp, int player)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on)
        return;

    computer->lock_count = 0;
    if (computer->lock_order)
        RS_placeListClear(computer->lock_order);
}

// Adds a lock to a player's targeting computer that is not the chosen one.
void RS_targetCompAddWaitingLock(TargetComputerSwitch *target_comp, int player, const WeaponTarget *target)
{
    if (!target_comp->is_on)
        return;
    RS_targetCompAddLock(target_comp, player, target->object_handle, target->point, TARGET_LOCK_WAITING);
}

// Gives the locks on an object another kind; the locks on all other objects wait. Where the kind changes, the marker gets smaller
// again.
void RS_targetCompSetLockKind(TargetComputerSwitch *target_comp, int player, int object_handle, int kind)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->lock_order)
        return;

    for (int lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock)) {
        if (computer->locks[lock].target.object_handle == object_handle) {
            if (computer->locks[lock].kind != kind)
                computer->locks[lock].marker_time = 1.0f;
            computer->locks[lock].kind = kind;
        } else {
            if (computer->locks[lock].kind != TARGET_LOCK_WAITING)
                computer->locks[lock].marker_time = 1.0f;
            computer->locks[lock].kind = TARGET_LOCK_WAITING;
        }
    }
}

// The target of the lock that is the chosen one, see RS_targetCompSetLockKind.
const WeaponTarget *RS_targetCompGetChosenTarget(TargetComputerSwitch *target_comp, int player)
{
    TargetComputer *computer = target_computers.computers[player];

    if (!target_comp->is_on || !computer->lock_order)
        return 0;

    for (int lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock)) {
        if (computer->locks[lock].kind == TARGET_LOCK_CHOSEN)
            return &computer->locks[lock].target;
    }
    return 0;
}

// Sets how much damage one rocket does, so that a target gets no more locks than it needs.
void RS_targetCompSetDamagePerLock(TargetComputerSwitch *target_comp, int player, int damage)
{
    TargetComputer *computer = target_computers.computers[player];

    if (target_comp->is_on)
        computer->damage_per_lock = damage;
}

// Draws a player's targeting computer if it shows its picture in a box. It is not drawn a second time in this frame then.
void RS_targetCompDrawInBox(TargetComputerSwitch *target_comp, int player)
{
    TargetComputer *computer = target_computers.computers[player];
    Viewport *viewport = current_view->viewport;

    if (!target_comp->is_on || !computer->draws_in_box)
        return;

    RS_viewportUseFlatProjection(viewport);
    RS_targetCompDraw(target_comp, player);
    RS_viewportSetProjection(viewport);
    computer->skips_frame = 1;
}

// Lets a player's targeting computer show where the other players are; -1 stands for the computers of all players.
void RS_targetCompShowPlayers(TargetComputerSwitch *target_comp, int player)
{
    if (player < 0) {
        for (player = 0; player < game_hud.player_count; player++)
            RS_targetCompShowPlayers(target_comp, player);
    } else {
        target_computers.computers[player]->shows_players = 1;
    }
}

// The classes WPNLaserImage, WPNLaserCustomDraw, WPNLaserNozzle, WPNIonRearFX and WPNLaserImageServices.

class type_info;
#pragma implementation "WPNLaserImage"
#pragma implementation "WPNLaserImageServices"
#pragma implementation "WPNLaserCustomDraw"
#pragma implementation "WPNLaserNozzle"
#pragma implementation "WPNIonRearFX"

#include "arcade/arcade.h"
#include "audio/events.h"
#include "effects/laser_blast.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/target_computer.h"
#include "console.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"
#include "weapons/laser_draw.h"
#include "weapons/weapon.h"

#define LASER_FRAME_TIME (1.0f / 60.0f) // how far ahead it looks is a number of frames

// The shots of lasers that were fired last and the textures of lasers.
RecentShots recent_laser_shots;

LoadedTexture laser_flash_textures[LASER_COLOR_COUNT];
LoadedTexture laser_textures[LASER_COLOR_COUNT];

// Draws one flat picture that turns to the camera around its length, for the flash of a laser at a muzzle. There is none if it is too far away or out
// of view.
void RS_laserImageDraw(WPNLaserImageServices *image, const Transform *transform)
{
    if (!laser_image_drawing_is_set_up) {
        laser_image_drawing_is_set_up = 1;
        RS_setLaserStage(3);
        RS_setLaserBlending();
        RS_setLaserVertex(0, 4, 0);
        for (unsigned char i = 0; i < image->texture_count; i++)
            fn_7F63A210(image->RS_getTexture(i), i);
        GXSetCurrentMtx(60);
    }

    ViewCamera *camera = current_view->camera;

    if (RS_vec3DistanceSquared(&transform->position, &camera->draw_position) * camera->distance_factor_squared > 250000.0f)
        return;

    if (laser_image_texture != image->texture) {
        fn_7F63B978(0, 0, image->texture, 255);
        laser_image_texture = image->texture;
    }

    Vec3 start;
    Vec3 end;
    Vec3 middle;
    Vec3 side;
    Vec3 direction;
    Matrix34 matrix;

    Mtx43ToMtxScaled(transform, matrix);
    PSMTXConcat(matrix, camera->view_matrix[0], matrix);
    start.u.values[0] = matrix[0][3];
    start.u.values[1] = matrix[1][3];
    start.u.values[2] = matrix[2][3];
    direction.u.values[0] = matrix[0][2];
    direction.u.values[1] = matrix[1][2];
    direction.u.values[2] = matrix[2][2];

    float half_length = image->length * 0.5f;

    middle.RS_setBehind(start, direction, half_length);
    if (!RS_viewContainsSphere(&middle, &camera->planes, half_length))
        return;

    end.RS_setBehind(start, direction, image->length);
    RS_vec3Cross(&side, &direction, &start);
    side.u.values[2] = 0.0f;
    RS_vec3Normalize(&side);
    side.u.values[0] *= image->half_width;
    side.u.values[1] *= image->half_width;

    float texture_end = image->texture_start + image->length / image->texture_length;

    GXSetTevColor(1, image->color);
    GXSetClipMode(0);
    GXBegin(128, 0, 4);
    RS_writePosition(start.u.values[0] + side.u.values[0], start.u.values[1] + side.u.values[1], start.u.values[2]);
    RS_writeFlatPosition(image->texture_start, 0.0f);
    RS_writePosition(end.u.values[0] + side.u.values[0], end.u.values[1] + side.u.values[1], end.u.values[2]);
    RS_writeFlatPosition(texture_end, 0.0f);
    RS_writePosition(end.u.values[0] - side.u.values[0], end.u.values[1] - side.u.values[1], end.u.values[2]);
    RS_writeFlatPosition(texture_end, 1.0f);
    RS_writePosition(start.u.values[0] - side.u.values[0], start.u.values[1] - side.u.values[1], start.u.values[2]);
    RS_writeFlatPosition(image->texture_start, 1.0f);
}

// Finds out what a laser hits first on the rest of its way: the ground or one of the objects in laser_extra_targets. Those that no longer exist are taken
// out of that list.
float RS_laserShotFindGroundHit(const Laser *laser, GroundHit *result)
{
    float distance = laser->range - laser->distance;
    if (distance > 0.0f) {
        GroundHit *const ground_hit = &LASER_CACHE->ground_hit;
        GroundHit *const object_hit = &LASER_CACHE->object_hit;
        int hits_ground = RS_collideSweepRef(laser->position, laser->direction, distance, 0.0f, 12, ground_hit, 0, 0, 0, 0);
        if (hits_ground == 1)
            distance = ground_hit->distance;

        int hits_object = 0;
        for (int i = laser_extra_target_count - 1; i >= 0; i--) {
            if (RS_handleResolve(laser_extra_targets[i])) {
                if (RS_rayHitObject(laser_extra_targets[i], &laser->position, &laser->direction, distance, 0.0f, 2, object_hit)) {
                    distance = object_hit->distance;
                    hits_object = 1;
                }
            } else {
                laser_extra_target_count--;
                for (int j = i; j < laser_extra_target_count; j++)
                    laser_extra_targets[j] = laser_extra_targets[j + 1];
            }
        }

        if (hits_object) {
            if (result)
                *result = *object_hit;
            return object_hit->distance;
        }
        if (hits_ground) {
            if (result)
                *result = *ground_hit;
            return ground_hit->distance;
        }
    }
    return 1e37f;
}

// Makes a laser and returns its number. hidden_handle: an object that it does not hit either, or -1.
int RS_laserShotInit(unsigned int place, const Transform *start, float width, float length, int color, float speed, int damage, int owner_handle,
    float owner_speed, int has_light, float frames_ahead, float acceleration, float acceleration_start, int is_reserved, int hidden_handle,
    int weapon)
{
    Laser *laser = &laser_groups[place / LASERS_IN_GROUP].lasers[place % LASERS_IN_GROUP];
    int number;

    do {
        number = next_laser_number++;
    } while (number == -1);

    laser->width = width;
    laser->hidden_share = 0.0f;
    laser->shown_share = 1.0f;
    laser->alpha = 255;
    laser->color = color;
    laser->number = number;
    laser->shown_length = length;
    if (has_light)
        laser->flags = LASER_HAS_LIGHT;
    else
        laser->flags = 0;
    laser->hidden_count = 0;
    if (is_reserved) {
        if (RS_objOwnerPlayerIndex(RS_handleToObject(owner_handle)) >= 0) {
            laser->hidden_handles[laser->hidden_count++] = owner_handle;
            if (hidden_handle != -1)
                laser->hidden_handles[laser->hidden_count++] = hidden_handle;
        } else {
            if (hidden_handle != -1)
                laser->hidden_handles[laser->hidden_count++] = hidden_handle;
            laser->hidden_handles[laser->hidden_count++] = owner_handle;
        }
        laser->flags |= LASER_IS_RESERVED;
    } else {
        if (hidden_handle != -1)
            laser->hidden_handles[laser->hidden_count++] = hidden_handle;
        laser->hidden_handles[laser->hidden_count++] = owner_handle;
    }
    laser->weapon = weapon;
    laser->damage = damage;
    laser->range = laser_seconds * speed;
    laser->length = length;
    laser->owner_speed = owner_speed;
    laser->speed = speed;
    laser->distance = 0.0f;
    laser->age = 0.0f;
    laser->hidden_length = 0.0f;
    laser->direction = start->rotation[2];
    laser->position = start->position;
    laser->frames_ahead = frames_ahead;
    laser->free_distance = 0.0f;
    laser->acceleration = acceleration;
    if (acceleration != 0.0f)
        laser->acceleration_start = acceleration_start;
    else
        laser->acceleration_start = 1e37f;
    laser->ground_distance = 0.0f;
    DCFlushRangeNoSync(laser, sizeof(Laser));
    return number;
}

inline void RS_moveLaser(Laser *laser, float step)
{
    laser->position.RS_addScaled(laser->direction, step);
    laser->distance += step;
}

// Moves a laser for one frame: tells those that it comes near, makes its sound when it flies past a camera, looks for what it hits, and lights the ground
// around it. Once it has hit something, the rest of it still flies into that place. Returns 0 at its end.
int RS_laserShotUpdate(Laser *laser, float seconds, ViewCamera *const *cameras, unsigned int camera_count)
{
    Vec3 difference;
    GroundHit caught_hit;
    Vec3 place;
    Transform sound;
    Color color;
    float step;
    int is_caught = 0;

    if (!(laser->flags & LASER_HAS_HIT) && first_laser_proximity_notify) {
        for (WPNLaserProximityNotify *notify = first_laser_proximity_notify; notify; notify = notify->next) {
            const Vec3 &position = laser->position;
            float max_distance = notify->radius * notify->radius;

            // Is one of its ends inside, or the part between them?
            if (RS_vec3DistanceSquared(&notify->center, &position) > max_distance) {
                place.RS_setBehind(position, laser->direction, laser->shown_length);
                if (RS_vec3DistanceSquared(&notify->center, &place) > max_distance) {
                    place.RS_setDifference(notify->center, position);

                    float along = laser->direction.RS_dot(place);

                    if (along > 0.0f || along < -laser->shown_length)
                        continue;
                    place.RS_setAlong(position, laser->direction, along);
                    if (RS_vec3DistanceSquared(&place, &notify->center) > max_distance)
                        continue;
                }
            }

            const GroundHit *hit = notify->RS_onLaserNear(position, laser->direction, laser->shown_length, laser->speed, laser->hidden_handles[0]);

            if (hit && !is_caught) {
                caught_hit = *hit;
                is_caught = 1;
            }
        }
    }

    float old_age = laser->age;

    seconds *= laser->frames_ahead + 1.0f;
    laser->frames_ahead = 0.0f;
    laser->age = old_age + seconds;
    if (laser->distance >= laser->range * 0.95f) {
        if (laser->distance >= laser->range)
            return 0;
        laser->alpha = (unsigned char)((1.0f - (laser->distance / laser->range - 0.95f) / (1.0f - 0.95f)) * 255.0f);
    }

    float speed = laser->speed;
    float way = laser->age * speed;

    laser->shown_length = RS_clamp(way - old_age * laser->owner_speed, 0.0f, laser->length);
    laser->shown_share = laser->shown_length / laser->length;

    if (!(laser->flags & LASER_HAS_HIT)) {
        if (way >= laser->acceleration_start)
            laser->speed = laser->acceleration * seconds + speed;

        float nearest_distance = 1e37f;

        for (unsigned int i = 0; i < camera_count; i++) {
            const Vec3 *camera_place = &cameras[i]->draw_position;

            difference.RS_setDifference(laser->position, *camera_place);
            laser->nearest_distance = RS_vec3Length(&difference);
            if (laser->nearest_distance < nearest_distance)
                nearest_distance = laser->nearest_distance;
            if (RS_laserShotPassesPlace(laser, camera_place, seconds)) {
                sound.position = laser->position;
                sound.rotation[2] = laser->direction;
                sound.RS_setVelocity(sound.rotation[2], laser->speed);
                sound.rotation[0].RS_setPerpendicular(sound.rotation[2]);
                RS_vec3Cross(&sound.rotation[1], &sound.rotation[0], &sound.rotation[2]);
                if (laser->color == 2)
                    RS_eventPlayAtPlace(&sound, "ion_flyby");
                else
                    RS_eventPlayAtPlace(&sound, "laser_flyby");
            }
        }

        step = laser->speed * seconds;
        float new_distance = laser->distance + step;

        laser->nearest_distance = nearest_distance;

        const GroundHit *hit;
        float look_distance;
        int is_hit;

        if (!laser->damage)
            goto advance;

        if (laser->flags & LASER_IS_RESERVED)
            look_distance = laser->speed * (RS_clamp((nearest_distance - 500.0f) * 0.002f, 0.0f, 1.0f) * (3.0f * LASER_FRAME_TIME)
                                            + 2.0f * LASER_FRAME_TIME);
        else
            look_distance = laser->speed * (RS_clamp((nearest_distance - 200.0f) * (1.0f / 300.0f), 0.0f, 1.0f) * (5.0f * LASER_FRAME_TIME)
                                            + 3.0f * LASER_FRAME_TIME);

        if (is_caught) {
            hit = &caught_hit;
            goto strike;
        }

        if (new_distance >= laser->ground_distance
            && new_distance >= (laser->ground_distance = RS_laserShotFindGroundHit(laser, &LASER_CACHE->first_hit))) {
            RS_objectHideFromSearch(1, laser_extra_targets, laser_extra_target_count);
            is_hit = RS_collideRay(&laser->position, &laser->direction, look_distance * 1.5f, 18, &LASER_CACHE->second_hit, laser_hit_types, 1,
                laser->hidden_handles, laser->hidden_count);
            RS_objectHideFromSearch(0, laser_extra_targets, laser_extra_target_count);
            if (is_hit) {
                const GroundHit *first = &LASER_CACHE->first_hit;
                const GroundHit *second = &LASER_CACHE->second_hit;

                hit = first->distance < second->distance ? first : second;
            } else {
                hit = &LASER_CACHE->first_hit;
                is_hit = 1;
            }
            goto check;
        }
        if (laser->free_distance <= step)
            goto look;

    advance:
        RS_moveLaser(laser, step);
        laser->free_distance -= step;
        goto moved;

    look:
        RS_objectHideFromSearch(1, laser_extra_targets, laser_extra_target_count);
        is_hit = RS_collideRay(&laser->position, &laser->direction, look_distance * 1.5f, 18, &LASER_CACHE->first_hit, laser_hit_types, 1,
            laser->hidden_handles, laser->hidden_count);
        RS_objectHideFromSearch(0, laser_extra_targets, laser_extra_target_count);
        hit = &LASER_CACHE->first_hit;

    check:
        if (!is_hit || hit->distance > step * 1.1f) {
            RS_moveLaser(laser, step);
            if (is_hit)
                laser->free_distance = 0.0f;
            else
                laser->free_distance = look_distance - step;
            goto moved;
        }

    strike:
        unsigned int index = RS_placeListTake(laser_hit_places);

        if (index != 0xffff) {
            LaserHit *laser_hit = &laser_hits[index];

            laser_hit->number = laser->number;
            laser_hit->owner_handle = laser->hidden_handles[0];
            laser_hit->direction = laser->direction;
            laser_hit->message_type = laser->color == 2 ? MESSAGE_ION_HIT : 1;
            laser_hit->weapon = laser->weapon;
            laser_hit->damage = laser->damage;
            laser_hit->hit = *hit;
        }
        laser->flags |= LASER_HAS_HIT;
        if (laser->distance > laser->range * 0.95f)
            laser->distance = laser->range * 0.95f;
        laser->position = hit->position;
        if (step > hit->distance)
            laser->hidden_length = step - hit->distance;
    } else {
        laser->hidden_length = laser->speed * seconds + laser->hidden_length;
    }

    laser->hidden_share = laser->hidden_length / laser->length;
    laser->shown_length -= laser->hidden_length;
    if (laser->shown_length <= 0.0f)
        return 0;

moved:
    if (laser->flags & LASER_HAS_LIGHT) {
        unsigned int frame = (unsigned int)(laser->age * 20.0f) & 15;

        color = laser_light_colors[laser_light_color_starts[laser->color] + frame];
        color.r >>= 1;
        color.g >>= 1;
        color.b >>= 1;
        RS_lightAddPoint(level_light_sets, 0, &color, &laser->position, current_game->laser_light_size, 255);
    }

    if (near_lasers.lasers) {
        float distance = RS_vec3DistanceSquared(near_lasers.place, &laser->position);

        if (distance <= near_lasers.max_distance) {
            int index;

            if (near_lasers.first == 0xffff) {
                index = 0;
                near_lasers.first = 0;
                near_lasers.links[0].next = 0xffff;
                near_lasers.links[0].previous = 0xffff;
                near_lasers.count = 1;
                near_lasers.last = 0;
            } else if (near_lasers.count != near_lasers.max_count || !(near_lasers.lasers[near_lasers.last].distance < distance)) {
                index = near_lasers.first;
                int previous = 0xffff;
                u16 added;

                while (index != 0xffff && near_lasers.lasers[index].distance < distance) {
                    previous = index;
                    index = near_lasers.links[previous].next;
                }
                if (near_lasers.count == near_lasers.max_count) {
                    // There is no room: the farthest one goes.
                    added = near_lasers.last;
                    if (near_lasers.links[added].previous != 0xffff)
                        near_lasers.links[near_lasers.links[added].previous].next = 0xffff;
                    else
                        near_lasers.first = 0xffff;
                } else {
                    added = near_lasers.count++;
                }
                near_lasers.links[added].next = index;
                if ((u16)index == 0xffff)
                    near_lasers.last = added;
                else
                    near_lasers.links[index].previous = added;
                near_lasers.links[added].previous = previous;
                if ((u16)previous != 0xffff)
                    near_lasers.links[previous].next = added;
                else
                    near_lasers.first = added;
                index = added;
            } else {
                return 1;
            }
            near_lasers.lasers[index].distance = distance;
            near_lasers.lasers[index].position = laser->position;
            near_lasers.lasers[index].velocity.RS_setScaled(laser->direction, laser->speed);
        }
    }
    return 1;
}

// These two: where one of the two groups in the cache is, and its part of the display list.
static inline Laser *getCachedLasers(int which)
{
    return which ? LASER_CACHE->groups[1].lasers : LASER_CACHE->groups[0].lasers;
}

static inline unsigned char *getCachedList(int which)
{
    return which ? LASER_CACHE->lists[1] : LASER_CACHE->lists[0];
}

// Moves all lasers, and makes a display list of them for each view. The groups of lasers go through the locked cache: while one is worked on, the
// next one is loaded.
void RS_laserShotsUpdate(float seconds)
{
    const Matrix34 *view_matrices[LASER_VIEW_COUNT];
    float far_distances[LASER_VIEW_COUNT];
    ViewCamera *cameras[LASER_VIEW_COUNT];
    unsigned int i;
    unsigned int group;

    RS_recentShotsUpdate(&recent_laser_shots, seconds);
    RS_SET_PACKED_FORMAT_7(PACKED_FORMAT(PACKED_U16, 14));
    if (near_lasers.lasers)
        near_lasers.first = 0xffff;

    unsigned int view_count = laser_view_count < RS_viewGetCount() ? laser_view_count : RS_viewGetCount();
    for (i = 0; i < view_count; i++) {
        View *view = RS_viewGet(i);

        view_matrices[i] = &view->camera->view_matrix[0];
        far_distances[i] = view->camera->far_distance;
        cameras[i] = view->camera;
    }
    for (i = 0; i <= LASER_VIEW_COUNT - 1; i++)
        laser_display_lists[i] = 0;

    for (group = 0; group <= LASER_GROUP_COUNT - 1; group++) {
        if (flying_lasers[group]) {
            unsigned char *lists[LASER_VIEW_COUNT];
            unsigned int frame;
            unsigned int next = group + 1;
            int used_count = 1; // how many groups have lasers

            LCQueueWait(14);
            fn_8001FFE8();
            LCLoadBlocks(&LASER_CACHE->groups[0], &laser_groups[group], sizeof(LaserGroup) / CACHE_BLOCK_SIZE);
            for (unsigned int other = next; other <= LASER_GROUP_COUNT - 1; other++) {
                if (flying_lasers[other])
                    used_count++;
            }
            RS_frameMemorySetMark(frame_memory, &laser_frame_memory_mark);
            for (next = 0; next <= LASER_VIEW_COUNT - 1; next++)
                lists[next] = (unsigned char *)(laser_display_lists[next] = RS_frameMemoryAlloc(frame_memory,
                    used_count * LASERS_IN_GROUP * LASER_CORNERS_SIZE, &frame));
            LCQueueWait(0);

            int which = 0;
            int which_list = 0;
            do {
                for (next = group + 1; next <= LASER_GROUP_COUNT - 1; next++) {
                    if (flying_lasers[next]) {
                        LCLoadBlocks(which ? LASER_CACHE->groups[0].lasers : LASER_CACHE->groups[1].lasers, &laser_groups[next],
                                     sizeof(LaserGroup) / CACHE_BLOCK_SIZE);
                        break;
                    }
                    for (i = 0; i <= LASER_VIEW_COUNT - 1; i++)
                        laser_display_list_sizes[i][next] = 0;
                }

                Laser *laser = which ? LASER_CACHE->groups[1].lasers : LASER_CACHE->groups[0].lasers;
                for (unsigned int bit = 1; bit; bit <<= 1) {
                    if (flying_lasers[group] & bit) {
                        if (!RS_laserShotUpdate(laser, seconds, cameras, view_count))
                            flying_lasers[group] &= ~bit;
                    }
                    laser++;
                }

                if (!current_game->is_cutscene_preroll) {
                    for (unsigned int view = 0; view < view_count; view++) {
                        laser_display_list_sizes[view][group] = RS_laserGroupMakeDisplayList(flying_lasers[group], getCachedLasers(which),
                            getCachedList(which_list), far_distances[view], view_matrices[view], cameras[view]);
                        if (view == 0)
                            LCStoreBlocks(&laser_groups[group], getCachedLasers(which), sizeof(LaserGroup) / CACHE_BLOCK_SIZE);
                        LCQueueWait(0);
                        if (laser_display_list_sizes[view][group] && lists[view]) {
                            LCStoreBlocks(lists[view], getCachedList(which_list), laser_display_list_sizes[view][group] / CACHE_BLOCK_SIZE);
                            lists[view] += laser_display_list_sizes[view][group];
                        }
                        which_list ^= 1;
                    }
                } else {
                    LCStoreBlocks(&laser_groups[group], getCachedLasers(which), sizeof(LaserGroup) / CACHE_BLOCK_SIZE);
                    LCQueueWait(0);
                }
                group = next;
                which ^= 1;
            } while (group <= LASER_GROUP_COUNT - 1);
            break;
        }
        for (i = 0; i <= LASER_VIEW_COUNT - 1; i++)
            laser_display_list_sizes[i][group] = 0;
    }
    LCQueueWait(0);
    fn_8001FFE8();
}

// Tells an object about the laser that has hit it (Message::get_laser_info), if it still flies.
const LaserInfo *RS_laserShotGetInfo(int unk_r3)
{
    if (unk_r3 == 0) {
        if (asked_laser_number != -1) {
            for (unsigned int i = 0; i <= LASER_GROUP_COUNT - 1; i++) {
                if (flying_lasers[i]) {
                    for (unsigned int j = 0; j < LASERS_IN_GROUP; j++) {
                        if (flying_lasers[i] & 1 << j && laser_groups[i].lasers[j].number == asked_laser_number) {
                            const Laser *laser = &laser_groups[i].lasers[j];

                            asked_laser_info.distance = laser->distance;
                            asked_laser_info.number = laser->number;
                            asked_laser_info.shot.width = laser->width;
                            asked_laser_info.shot.length = laser->length;
                            asked_laser_info.shot.color = laser->color;
                            asked_laser_info.shot.speed = laser->speed;
                            asked_laser_info.shot.damage = laser->damage;
                            asked_laser_info.shot.acceleration = laser->acceleration;
                            asked_laser_info.shot.acceleration_start = laser->acceleration_start;
                            return &asked_laser_info;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

extern "C" {

// Tells the objects that lasers have hit. The shots of ion cannons also start their sparks.
void RS_laserHitsSendMessages()
{
    int place = RS_placeListFirst(laser_hit_places);

    while (place != 0xffff) {
        LaserHit *hit = &laser_hits[place];

        switch (hit->hit.kind) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            R3Object *object = RS_handleToObject(hit->hit.object_handle);

            if (object) {
                Message message;

                asked_laser_number = hit->number;
                message.RS_set(-1, hit->owner_handle, RS_handleGetSide(hit->owner_handle), hit->message_type, hit->damage, &hit->direction, &hit->hit,
                    RS_laserShotGetInfo);
                message.weapon = hit->weapon;
                if (hit->message_type == MESSAGE_ION_HIT) {
                    if (RS_objOwnerPlayerIndex(object) < 0)
                        RS_eventPlayFromHitAtObject(object, &message, "VFX_electricDischargeIon");
                    else
                        RS_eventPlayFromHitAtObject(object, &message, "VFX_electricDischargeIonPlayer");
                }
                RS_objectSendMessage(&message, object);
                asked_laser_number = -1;
            }
            break;
        }
        place = RS_placeListNext(laser_hit_places, place);
    }
    RS_placeListClear(laser_hit_places);
}

// Draws all lasers of a view, which RS_laserShotsUpdate has made display lists of, then their flashes and the effects of ion cannons. After the last view it
// gives the memory of the lists back.
void RS_laserShotsDraw(int only_frees)
{
    if (only_frees == 0) {
        int view = current_view_number;

        if (laser_display_lists[view]) {
            RS_setLaserStage(11);
            fn_7F63B978(0, 0, 0, 4);
            RS_setLaserBlending();
            GXSetChanAmbColor(4, laser_ambient_color);
            fn_7F63965C(2, 1, 0, 0, 0, 2, 1);
            RS_setLaserVertex(1, 2, 14);

            LoadedTexture *textures = laser_textures;

            fn_7F63A210(&textures[0], 0);
            fn_7F63A210(&textures[1], 1);
            fn_7F63A210(&textures[2], 2);
            fn_7F63A210(&textures[3], 3);
            fn_7F63A210(&textures[4], 4);
            fn_7F63A210(&textures[5], 5);
            GXSetCurrentMtx(60);

            char *list = (char *)laser_display_lists[view];

            if (list) {
                for (unsigned int i = 0; i <= LASER_GROUP_COUNT - 1; i++) {
                    if (laser_display_list_sizes[view][i]) {
                        GXCallDisplayList(list, laser_display_list_sizes[view][i]);
                        list += laser_display_list_sizes[view][i];
                    }
                }
            }
        }
    }

    if (only_frees != 0 || main_renderer->RS_isLastView()) {
        for (unsigned int i = 0; i <= LASER_VIEW_COUNT - 1; i++) {
            if (laser_display_lists[i]) {
                RS_frameMemoryRemoveMark(frame_memory, &laser_frame_memory_mark);
                break;
            }
        }
    }

    if (only_frees == 0) {
        RS_laserFlashesDraw();
        RS_ionRearFXSetupDraw();
        RS_objectDrawAllOfType(GRP_LASER_ION, 2);
    }
}

}

// Remembers a shot of a laser. Returns 0 if another one with its color has just started and is still near its start: then the new one gets no light.
int RS_recentShotsAdd(RecentShots *recent, const LaserShot *shot, const Transform *start)
{
    int i = recent->next;
    float distance = current_game->laser_light_size * 1.5f;

    distance *= distance;
    while (i != recent->first) {
        if (shot->color == recent->shots[i].color) {
            Vec3 position;

            position.RS_setAlong(recent->shots[i].position, recent->shots[i].direction,
                                 recent->shots[i].speed * (float)(recent->time - recent->shots[i].time));
            if (RS_vec3DistanceSquared(&position, &start->position) < distance)
                return 0;
        }
        i = i ? (unsigned char)(i - 1) : RECENT_SHOT_COUNT - 1;
    }

    unsigned char next = (recent->next + 1) % RECENT_SHOT_COUNT;

    if (next == recent->first)
        recent->first = (next + 1) % RECENT_SHOT_COUNT;
    recent->shots[recent->next].color = shot->color;
    recent->shots[recent->next].time = recent->time;
    recent->shots[recent->next].direction = start->rotation[2];
    recent->shots[recent->next].position = start->position;
    recent->shots[recent->next].speed = shot->speed;
    recent->next = next;
    return 1;
}

// Updates the flash of a laser for one frame: it stays at its muzzle and fades out at the end of its time.
void WPNLaserNozzle::RS_update()
{
    WObject *object = 0;

    if (object_handle != -1) {
        object = RS_handleResolve(object_handle);
        if (!object || object->model_handle != model) {
            RS_objectRemove(&RS_asObject(*this));
            return;
        }
    }

    if (time_left < 0.15f * 0.1f) // the last tenth of its time
        color.a = (unsigned char)(time_left * 17000.0f);
    time_left -= frame_seconds;
    if (time_left <= 0.0f) {
        RS_objectRemove(&RS_asObject(*this));
        return;
    }

    if (object) {
        Transform &transform = RS_changeTransform();

        RS_modelGetNodeTransform(&transform, object->model_handle, &object->transform, muzzle);
        transform.position.RS_addScaled(transform.rotation[2], length + offset);
    }
}

inline void RS_loadTextures(const char *const *names, TextureFile **files, LoadedTexture *textures, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++) {
        files[i] = RS_packagesFindFile(names[i], 0);
        RS_textureInit(&textures[i], files[i], 1);
    }
}

extern "C" {

// Loads the textures of the lasers and makes room for them, for a level. view_count: how many pictures there are at once.
void RS_lasersInit(unsigned char view_count)
{
    for (unsigned int i = 0; i <= LASER_COLOR_COUNT - 1; i++)
        RS_textureInit(&laser_textures[i], RS_packagesFindFile(laser_texture_names[i], 0), 1);
    laser_light_colors = (const Color *)RS_packagesFindFile("weapons/colors", 0); // it has nothing but colors in it
    RS_loadTextures(laser_flash_texture_names, laser_flash_texture_files, laser_flash_textures, LASER_COLOR_COUNT);

    laser_view_count = view_count;
    laser_groups = (LaserGroup *)RS_memAlloc(LASER_GROUP_COUNT * sizeof(LaserGroup), 6);
    DCInvalidateRange(laser_groups, LASER_GROUP_COUNT * sizeof(LaserGroup));
    for (unsigned int i = 0; i <= LASER_VIEW_COUNT - 1; i++)
        laser_display_lists[i] = 0;
    laser_hit_places = RS_placeListCreate(LASER_HIT_COUNT);
    laser_hits = (LaserHit *)RS_memAlloc(LASER_HIT_COUNT * sizeof(LaserHit), 0);
    laser_seconds = 2.0f;
    first_laser_proximity_notify = 0;
    next_laser_number = 0;
    near_lasers.lasers = 0;
    for (unsigned int i = 0; i < LASER_GROUP_COUNT; i++)
        flying_lasers[i] = 0;
    RS_placeListClear(laser_hit_places);
    recent_laser_shots.RS_clear();
}

}

// Updates the effect behind the shot of an ion cannon for one frame: it flies along, grows, and goes away after two seconds or when it hits
// something.
void WPNIonRearFX::RS_update()
{
    time += frame_seconds;
    if (time > 2.0f) {
        RS_objectRemove(this);
        return;
    }

    GroundHit hit;
    const Transform &transform = RS_seeTransform();

    length = RS_clamp((transform.speed - owner_speed) * time, 0.0f, 300.0f);
    if (!RS_collideRay(&this->transform.position, &this->transform.rotation[2], transform.speed * frame_seconds, 30, &hit, ion_rear_fx_hit_types, 1,
            &owner_handle, 1)) {
        RS_changeTransform().position.RS_addScaled(this->transform.velocity, frame_seconds);
        RS_applyTransform();
    } else {
        RS_objectRemove(this);
    }
}

inline void RS_useBlastTexture(int color) { fn_7F63A210(&laser_blast_textures[color], 0); }

// Prepares the graphics chip for the effects behind the shots of ion cannons (WPNIonRearFX). They use the texture of the blue flashes.
void RS_ionRearFXSetupDraw()
{
    RS_setLaserStage(3);
    fn_7F63B978(0, 0, 0, 255);
    RS_setLaserBlending();
    RS_setLaserVertex(0, 0, 0);
    RS_useBlastTexture(2);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
}

// Draws the effect behind the shot of an ion cannon: a row of flat pictures across its way. It gets wider over the first ones and narrower again over
// the rest.
void WPNIonRearFX::RS_draw(int mode)
{
    Color color;

    color.a = 32;
    GXSetTevColor(1, color);
    GXSetClipMode(0);

    int count = (int)((length - 5.0f) * (4.0f / 3.0f));

    if (count < 1)
        count = 1;
    else if (count > 80)
        count = 80;
    GXBegin(128, 0, (u16)(count * 4));

    float distance = 2.5f;

    for (int i = 0; i < count; i++) {
        float size;
        Vec3 middle;
        Vec3 side;
        Vec3 up;

        if (i <= 8) {
            float t = i * 0.125f;

            size = this->size * t;
        } else {
            float t = (i - 9) * (1.0f / 140.0f);

            size = this->size - RS_clamp(this->size * t, 0.0f, this->size);
        }
        const Transform &transform = this->transform;

        side.RS_setScaled(transform.rotation[0], size);
        up.RS_setScaled(transform.rotation[1], size);
        middle.RS_setBehind(transform.position, transform.rotation[2], distance);
        RS_writePosition(middle.u.values[0] - side.u.values[0] + up.u.values[0], middle.u.values[1] - side.u.values[1] + up.u.values[1],
            middle.u.values[2] - side.u.values[2] + up.u.values[2]);
        RS_writeTexCoord(0, 0);
        RS_writePosition(middle.u.values[0] + side.u.values[0] + up.u.values[0], middle.u.values[1] + side.u.values[1] + up.u.values[1],
            middle.u.values[2] + side.u.values[2] + up.u.values[2]);
        RS_writeTexCoord(1, 0);
        RS_writePosition(middle.u.values[0] + side.u.values[0] - up.u.values[0], middle.u.values[1] + side.u.values[1] - up.u.values[1],
            middle.u.values[2] + side.u.values[2] - up.u.values[2]);
        RS_writeTexCoord(1, 1);
        RS_writePosition(middle.u.values[0] - side.u.values[0] - up.u.values[0], middle.u.values[1] - side.u.values[1] - up.u.values[1],
            middle.u.values[2] - side.u.values[2] - up.u.values[2]);
        RS_writeTexCoord(0, 1);
        distance += 0.75f;
    }
}

WPNLaserImage::~WPNLaserImage()
{
}

WPNLaserNozzle::~WPNLaserNozzle()
{
}

LoadedTexture *WPNLaserNozzle::RS_getTexture(int index)
{
    return &laser_flash_textures[index];
}

extern "C" {

// Whether a sphere is in view of a camera, in the camera's own axes. RS_laserGroupMakeDisplayList asks it for each laser.
int RS_cameraSeesSphere(const ViewCamera *camera, const Vec3 *center, float radius)
{
    return RS_viewContainsSphere(center, &camera->planes, radius);
}

}

// Draws the flash of a laser at a muzzle.
void WPNLaserImage::RS_draw(int)
{
    RS_laserImageDraw(this, &transform);
}

LoadedTexture *WPNLaserCustomDraw::RS_getTexture(int index)
{
    return &laser_textures[index];
}

extern "C" {

// Draws all objects of a type that RS_laserImageDraw draws. That has to prepare the graphics chip again.
void RS_laserImagesDrawOfType(int type)
{
    laser_image_drawing_is_set_up = 0;
    laser_image_texture = LASER_COLOR_COUNT;
    RS_objectDrawAllOfType(type, 1);
}

// Adds an object to those that are told when a laser comes near.
void RS_laserProximityAdd(WPNLaserProximityNotify *notify)
{
    notify->next = first_laser_proximity_notify;
    if (notify->next)
        notify->next->previous = notify;
    first_laser_proximity_notify = notify;
}

// Takes an object out of the list of those that are told when a laser comes near.
void RS_laserProximityRemove(WPNLaserProximityNotify *notify)
{
    if (notify->previous)
        notify->previous->next = notify->next;
    else
        first_laser_proximity_notify = notify->next;
    if (notify->next)
        notify->next->previous = notify->previous;
    notify->previous = 0;
    notify->next = 0;
}

// Forgets all hits of lasers.
void RS_laserHitsClear()
{
    RS_placeListClear(laser_hit_places);
}

}

// Forgets the last shots.
void RS_recentShotsClear(RecentShots *recent)
{
    recent->next = 0;
    recent->time = 0.0;
    recent->first = 0;
}

// Counts the time for the last shots.
void RS_recentShotsUpdate(RecentShots *recent, float seconds)
{
    recent->time += seconds;
}

inline u16 RS_takeShotPlace(int first_word)
{
    for (unsigned int word = first_word; word < 10; word++) {
        if (flying_lasers[word] != 0xffffffff) {
            unsigned int bit = 1;
            for (int i = 0; i < 32; i++) {
                if (!(flying_lasers[word] & bit)) {
                    flying_lasers[word] |= bit;
                    return i + word * 32;
                }
                bit <<= 1;
            }
        }
    }
    return 0xffff;
}

// Makes the shot of a laser and returns its number, or -1 if there is no room. flags: 1: a shot that may use the first 64 places,
// which are kept free for these, 2: looks whether another one of its color has just started near it. The shot of an ion weapon gets
// its own effect behind it.
int RS_laserShotCreate(const LaserShot *shot, const Transform *start, int owner_handle, float owner_speed,
                       float age, int flags, int hidden_handle, int weapon)
{
    int place = RS_takeShotPlace(flags & 1 ? 0 : 2);
    int number;

    if (place != 0xffff) {
        int is_alone = flags & 2 ? RS_recentShotsAdd(&recent_laser_shots, shot, start) : 0;
        number = RS_laserShotInit(place, start, shot->width, shot->length, shot->color, shot->speed, shot->damage, owner_handle, owner_speed,
                                 is_alone, age, shot->acceleration, shot->acceleration_start, flags & 1, hidden_handle, weapon);
        if (shot->color == 2) {
            WPNIonRearFX *effect = WPNIonRearFX::RS_create(GRP_HANGAR);
            if (effect)
                RS_ionRearFXInit(effect, start, owner_handle, shot->speed, owner_speed);
        }
    } else {
        number = -1;
    }
    return number;
}

// Deletes the flash of a laser at a muzzle.
void WPNLaserNozzle::RS_delete()
{
    delete this;
}

// Puts the flash of a laser somewhere else.
void WPNLaserNozzle::RS_setTransform(const Transform *transform)
{
    this->transform = *transform;
}

// Makes the flash of a laser at a muzzle. There is none if the object is more than 2000 m away from all players or cannot be seen.
WPNLaserNozzle *RS_laserFlashCreate(int object_handle, int muzzle, int kind, float half_width, float length, float offset)
{
    if (object_handle != -1) {
        R3Object *object = RS_handleToObject(object_handle);
        if (RS_camerasGetNearestDistanceSquared(&object->transform.position) > 4000000.0f)
            return 0;
        if (object->model_handle && !RS_modelInstanceGetVisibleViews(object->model_handle))
            return 0;
    }

    WPNLaserNozzle *flash = new WPNLaserNozzle(4);
    RS_laserFlashInit(flash, object_handle, muzzle, kind, half_width, length, offset);
    return flash;
}

// Sets up the flash of a laser at a muzzle. Returns 0 if the object is gone.
int RS_laserFlashInit(WPNLaserNozzle *flash, int object_handle, int muzzle, int kind, float half_width, float length, float offset)
{
    Transform transform;

    flash->time_left = 0.15f;
    flash->offset = offset;
    flash->object_handle = object_handle;
    flash->muzzle = muzzle;
    if (object_handle != -1) {
        WObject *object = RS_handleResolve(object_handle);

        if (!object)
            return 0;
        if (flash->muzzle != -1)
            RS_modelGetNodeTransform(&transform, object->model_handle, &object->transform, flash->muzzle);
        else
            transform = object->transform;
        flash->model = object->model_handle;
    } else {
        flash->model = 0;
        RS_transformReset(&transform);
    }
    flash->RS_init(transform, kind, half_width, length);
    RS_objectAddType(&RS_asObject(*flash), GRP_LASERNOZZLES);
    return 1;
}

// Puts the flash of a laser in front of a muzzle.
void RS_laserFlashSetPlace(WPNLaserImage *flash, const Transform *muzzle)
{
    Transform &transform = flash->RS_changeTransform();

    transform = *muzzle;
    transform.position.RS_addScaled(transform.rotation[2], flash->length + flash->offset);
    flash->RS_applyTransform();
}

// Draws the flashes of the lasers at the muzzles.
void RS_laserFlashesDraw()
{
    laser_image_drawing_is_set_up = 0;
    laser_image_texture = LASER_COLOR_COUNT;
    RS_objectDrawAllOfType(GRP_LASERNOZZLES, 1);
}

inline void RS_freeTextures(LoadedTexture *textures, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
        RS_textureFree(&textures[i]);
}

extern "C" {

// Frees what the lasers use, at the end of a level.
void RS_lasersFree()
{
    RS_memFree(laser_hits);
    RS_placeListDestroy(laser_hit_places);
    RS_memFree(laser_groups);
    RS_nearLasersFree();
    for (unsigned int i = 0; i <= LASER_COLOR_COUNT - 1; i++)
        RS_textureFree(&laser_textures[i]);
    RS_freeTextures(laser_flash_textures, LASER_COLOR_COUNT);
}

// Frees what the list of the nearest lasers uses.
void RS_nearLasersFree()
{
    if (near_lasers.lasers) {
        near_lasers.lasers = 0;
        delete[] near_lasers.links;
    }
}

// Removes all lasers.
void RS_laserShotsRemoveAll()
{
    for (unsigned int i = 0; i < LASER_GROUP_COUNT; i++)
        flying_lasers[i] = 0;
    RS_placeListClear(laser_hit_places);
    recent_laser_shots.RS_clear();
}

// Removes all effects behind ion cannon shots, when a cutscene starts or ends.
void RS_ionRearFXRemoveAll()
{
    ObjectIterator iterator;
    for (int handle = RS_objectIterFirst(GRP_LASER_ION, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        WObject *object = RS_handleResolve(handle);
        if (object && dynamic_cast<WPNIonRearFX *>(object))
            RS_objectRemoveByHandle(handle);
    }
}

}

WPNIonRearFX *WPNIonRearFX::RS_create(int type)
{
    return new WPNIonRearFX(type);
}

void WPNIonRearFX::RS_delete()
{
    delete this;
}

// Sets up the effect behind the shot of an ion cannon.
int RS_ionRearFXInit(WPNIonRearFX *effect, const Transform *start, int owner_handle, float speed, float owner_speed)
{
    RS_objectAddType(effect, GRP_LASERS);
    RS_objectAddType(effect, GRP_LASER_ION);
    effect->owner_handle = owner_handle;

    Transform transform = *start;

    transform.scale = 1.0f;
    transform.speed = speed;
    transform.velocity.RS_setScaled(transform.rotation[2], transform.speed);
    effect->RS_setTransform(&transform);
    effect->time = 0.0f;
    effect->size = 4.15f;
    effect->owner_speed = owner_speed;
    effect->length = 0.0f;
    return 1;
}

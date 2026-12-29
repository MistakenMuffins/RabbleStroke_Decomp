// The classes WPNstunGun and StunGunTrail.

class type_info;
#pragma implementation "WPNstunGun"
#pragma implementation "StunGunTrail"

#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/target_computer.h"
#include "math/vector.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "weapons/laser.h"
#include "weapons/weapon_frame.h"

extern const int stun_shot_hit_types[1]; // the type of the objects that it hits

extern "C" {

int RS_stunShotHurt(WPNstunGun *shot);
void RS_stunShotAddTrailPoint(StunGunTrail *trail, const Transform *place, float size);
void RS_stunShotInit(WPNstunGun *shot, const Transform *place, float speed, int damage, float size, int owner_handle, float last_size,
                     float size_time);
void RS_stunShotSetTrailPoint(StunGunTrailPoint *point, const Transform *place, float size, float seconds);

}

// The texture of the stun gun, not loaded yet.
LoadedTexture stun_shot_texture;

// Tells the object that was hit.
inline void RS_hitObject(WPNstunGun *shot, const Vec3 *direction, const GroundHit *hit)
{
    switch (hit->kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5: {
        R3Object *object = RS_handleToObject(hit->object_handle);
        if (object) {
            Message message;
            message.RS_setHit(shot->handle, shot->affiliation, shot->owner_handle, MESSAGE_ION_HIT, shot->damage, direction, hit);
            RS_objectSendMessage(&message, object);
        }
        break;
    }
    }
}

// Moves the shot of a stun gun on for one frame: it grows, hurts what is near its way and ends at the first thing that it hits.
void WPNstunGun::RS_update()
{
    Transform &transform = RS_changeTransform();

    if (model_handle)
        RS_modelInstanceForgetSphere(model_handle);
    nearest_distance = 1000000.0f;
    time_left -= frame_seconds;
    if (time_left <= 0.0f) {
        RS_objectRemove(this);
        return;
    }

    float distance = transform.speed * frame_seconds;
    if (size < last_size) {
        size += frame_seconds * size_speed;
        if (size > last_size)
            size = last_size;
    }

    GroundHit hit;
    if (!RS_collideRay(&transform.position, &transform.rotation[2], distance, 28, &hit, stun_shot_hit_types, 1, &owner_handle, 1)) {
        if (fly_time <= 0.0f) {
            RS_objectRemove(this);
        } else {
            fly_time -= frame_seconds;
            RS_stunShotHurt(this);
            transform.position.RS_addScaled(transform.velocity, frame_seconds);
            RS_stunShotAddTrailPoint(trail, &transform, size);
        }
        return;
    }

    RS_hitObject(this, &transform.rotation[2], &hit);
    RS_objectRemove(this);
}

extern "C" {

// Hurts everything that is near the shot of a stun gun, but each object only once. Returns how many objects that were in this frame.
int RS_stunShotHurt(WPNstunGun *shot)
{
    const int types[2] = {GRP_DESTRUCTIBLE, OBJECT_TYPE_COUNT};

    Vec3 place;
    Vec3 direction;
    GroundHit hit;
    Vec3 difference;
    Message message;
    ObjectIterator iterator;
    R3Object *object;

    if (shot->hit_count >= MAX_STUN_HANDLES)
        return 0;

    place.RS_setAlong(shot->RS_seeTransform().position, shot->RS_seeTransform().velocity, frame_seconds * 0.5f);
    // First the size of the sphere around the way of this frame, further down the length of that way.
    float reach = shot->RS_seeTransform().speed * frame_seconds * 0.5f + shot->size;

    int near_count = 0;
    for (int handle = RS_objectIterFirst(types[0], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        object = RS_handleToObject(handle);
        if (!object)
            continue;
        const Sphere *sphere = object->RS_getSphere();
        if (!sphere)
            continue;
        float hit_radius = reach + sphere->radius;
        if (difference.RS_setDifference(place, sphere->center).RS_lengthSquared() > hit_radius * hit_radius)
            continue;
        shot->near_handles[near_count++] = handle;
        if (near_count >= MAX_STUN_HANDLES)
            break;
    }
    if (near_count <= 0)
        return 0;

    int hits = 0;
    place = shot->RS_seeTransform().position;
    reach = shot->RS_seeTransform().speed * frame_seconds;
    VecNormalize(&direction, &shot->RS_seeTransform().velocity);
    for (int i = 0; i < near_count; i++) {
        int j;
        for (j = 0; j < shot->hit_count; j++) {
            if (shot->hit_handles[j] == shot->near_handles[i])
                break;
        }
        if (j < shot->hit_count)
            continue;

        if (RS_rayHitObject(shot->near_handles[i], &place, &direction, reach, shot->size, 30, &hit)) {
            object = RS_handleToObject(shot->near_handles[i]);
            message.RS_setHit(shot->handle, shot->affiliation, shot->owner_handle, MESSAGE_ION_HIT, shot->damage,
                              &shot->RS_seeTransform().rotation[2], &hit);
            RS_objectSendMessage(&message, object);
            shot->hit_handles[shot->hit_count++] = shot->near_handles[i];
            if (shot->hit_count >= MAX_STUN_HANDLES)
                break;
            hits++;
        }
    }
    return hits;
}

}

// Makes the model that the trail of a stun gun's shot is drawn with: a ring like a thin doughnut, 1 in radius and 0.05 thick, and its display
// list, which gives a strip of triangles for each of its parts.
void RS_stunShotsInit()
{
    unsigned short side_count = STUN_RING_SIDES;
    unsigned short part_count = STUN_RING_PARTS;

    RS_textureInit(&stun_shot_texture, RS_packagesFindFile("weapons/stunGunBlue", 0), 1);

    float thickness = 0.05f;
    float radius = 1.0f;
    int place = 0;
    stun_ring_points = (Vec3 *)RS_memAlloc(STUN_RING_PARTS * STUN_RING_SIDES * 2 * sizeof(Vec3), 6);
    float part_angle = 0.0f; // these two: 1 is a full turn
    for (unsigned short part = 0; part < part_count; part++) {
        float side_angle = 0.0f;

        for (unsigned short side = 0; side < side_count; side++) {
            float side_cosine;
            float part_cosine;
            float y;
            float side_sine = RS_sinCos(&side_cosine, side_angle * 2.0f * 3.14159265f);
            float normal_x = side_cosine;
            float normal_z = side_sine;

            side_cosine = side_cosine * thickness + radius;
            side_sine *= thickness;
            float part_sine = -RS_sinCos(&part_cosine, part_angle * 2.0f * 3.14159265f);
            float normal_y = part_sine * normal_x;
            normal_x *= part_cosine;
            y = part_sine * side_cosine;
            side_cosine = part_cosine * side_cosine;
            stun_ring_points[place++].RS_set(side_cosine, y, side_sine);
            stun_ring_points[place++].RS_set(normal_x, normal_y, normal_z);
            side_angle += 1.0f / side_count;
        }
        part_angle += 1.0f / part_count;
    }
    // BUG: 512 is how many points and normals there are, not their size, so only the first of them surely get into the memory.
    DCFlushRange(stun_ring_points, STUN_RING_PARTS * STUN_RING_SIDES * 2);

    stun_ring_display_list_size = 2400;
    stun_ring_display_list = (u8 *)RS_memAlloc(2400, 0);
    u8 *cursor = stun_ring_display_list;
    DisplayListWriter writer(cursor);
    RS_memClear(stun_ring_display_list, stun_ring_display_list_size);
    for (unsigned short part = 0; part < part_count; part++) {
        writer.RS_begin(DISPLAY_LIST_TRIANGLE_STRIP, (side_count + 1) * 2);
        for (unsigned short side = 0; side <= side_count; side++) {
            unsigned short point = part * side_count + side % side_count;

            writer.RS_write(point); // the point and its normal
            writer.RS_write(point);
            point = part != part_count - 1 ? point + side_count : side % side_count; // the last part ends at the first one
            writer.RS_write(point);
            writer.RS_write(point);
        }
    }
    DCFlushRange(stun_ring_display_list, stun_ring_display_list_size);
    first_stun_trail = 0;
}

// Draws the trail of a stun gun's shot: a ring at each of its points, with a light at the camera.
void RS_stunTrailDraw(StunGunTrail *trail)
{
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 8, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 1, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 4);
    GXSetTexCoordGen2(0, 10, 19, 60, 0, 125);
    GXSetBlendMode(1, 1, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(2);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);

    GXSetChanAmbColor(0, stun_trail_color);
    GXSetChanMatColor(0, stun_trail_light_color);
    fn_7F63965C(0, 1, 0, 0, 128, 1, 2);
    LightObject light;
    fn_7F639344(&light, stun_trail_light_place.u.values[0], stun_trail_light_place.u.values[1], stun_trail_light_place.u.values[2]);
    fn_7F639370(&light, stun_trail_light_color);
    fn_7F63937C(&light, 128);
    fn_7F63A210(&stun_shot_texture, 0);

    GXClearVtxDesc();
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 10, 0, 4, 0);
    fn_7F637410(9, &stun_ring_points[0], 2 * sizeof(Vec3));
    fn_7F637410(10, &stun_ring_points[1], 2 * sizeof(Vec3));
    GXSetCurrentMtx(0);
    for (int point = trail->first_point; point != trail->next_point; point = (point + 1) % trail->point_count)
        RS_stunTrailDrawRing(&trail->points[point]);
}

// A color of which only the alpha is used.
static inline Color getAlphaColor(u8 alpha)
{
    Color color;

    color.a = alpha;
    return color;
}

// Draws a ring of the trail of a stun gun's shot, if the view that is drawn now sees it. In its last 0.3 seconds it fades out.
void RS_stunTrailDrawRing(StunGunTrailPoint *point)
{
    if (!point->is_used)
        return;

    ViewCamera *camera = current_view->camera;
    if (!RS_sphereInView(&point->place.position, point->size, &camera->planes))
        return;

    Matrix34 matrix;
    Mtx43ToMtxScaled(&point->place, matrix);
    matrix[0][0] *= point->size;
    matrix[1][0] *= point->size;
    matrix[2][0] *= point->size;
    matrix[0][1] *= point->size;
    matrix[1][1] *= point->size;
    matrix[2][1] *= point->size;
    matrix[0][2] *= point->size;
    matrix[1][2] *= point->size;
    matrix[2][2] *= point->size;
    PSMTXConcat(matrix, camera->view_matrix[0], matrix);

    GXSetTevColor(1, getAlphaColor(point->time_left < 0.3f ? (u8)(point->time_left * 850.0f) : 255));
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);
    GXSetClipMode(0);
    GXCallDisplayList(stun_ring_display_list, stun_ring_display_list_size);
}

// Destructor of a stun gun's shot. Its trail stays until all its points are gone.
WPNstunGun::~WPNstunGun()
{
    trail->is_shot_gone = 1;
}

// Makes the shot of a stun gun. It grows from size to last_size within size_time seconds.
WPNstunGun *RS_stunShotCreate(const Transform *start, float speed, int damage, float size, int owner_handle, float last_size, float size_time)
{
    WPNstunGun *shot = new WPNstunGun(4);

    RS_stunShotInit(shot, start, speed, damage, size, owner_handle, last_size, size_time);
    return shot;
}

// Constructor of a stun gun's shot, with a trail of 32 points.
WPNstunGun::WPNstunGun(int type) : R3Object(type)
{
    trail = new StunGunTrail(32, 0.25f);
}

void WPNstunGun::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}

extern "C" {

// Sets up the shot of a stun gun. It grows from size to last_size within size_time seconds.
void RS_stunShotInit(WPNstunGun *shot, const Transform *place, float speed, int damage, float size, int owner_handle, float last_size,
                     float size_time)
{
    Transform &transform = shot->RS_changeTransform();

    shot->owner_handle = owner_handle;
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner)
        shot->affiliation = owner->affiliation;
    RS_objectAddType(shot, GRP_ROCKETS);
    RS_objectAddType(shot, GRP_DRAW_IN_TGT_COMP);
    transform.rotation[2] = place->rotation[2];
    transform.rotation[0] = place->rotation[0];
    transform.rotation[1] = place->rotation[1];
    transform.position = place->position;
    transform.scale = 1.0f;
    transform.speed = speed;
    transform.velocity.RS_setScaled(transform.rotation[2], speed);
    shot->time_left = 10.0f;
    shot->damage = damage;
    shot->size = size;
    shot->nearest_distance = 1000000.0f;
    shot->last_size = last_size;
    if (last_size <= size) {
        shot->last_size = size;
        shot->size_speed = 0.0f;
    } else {
        shot->size_speed = (last_size - size) / size_time;
    }
    shot->fly_time = 10.0f;
    shot->hit_count = 0;
    shot->hit_handles[shot->hit_count++] = shot->owner_handle;
    shot->RS_applyTransform();
}

}

// Lets the shot of a stun gun go through an object. object_handle: -1 for none.
void RS_stunShotIgnoreObject(WPNstunGun *shot, int object_handle)
{
    if (shot->hit_count < MAX_STUN_HANDLES && object_handle != -1)
        shot->hit_handles[shot->hit_count++] = object_handle;
}

// Draws the shot and keeps how near the camera it is.
void WPNstunGun::RS_draw(int mode)
{
    float distance = RS_vec3Distance(&transform.position, &current_view->camera->draw_position);
    if (nearest_distance > distance)
        nearest_distance = distance;
    RS_objectDrawModel(*this, mode, model_handle);
}

// Stun gun: deletes all trails that are left and frees the ring that they are drawn with, and its texture.
void RS_stunShotsFree()
{
    StunGunTrail *trail = first_stun_trail;

    while (trail) {
        StunGunTrail *next = trail->next;

        delete trail;
        trail = next;
    }
    RS_memFree(stun_ring_display_list);
    RS_memFree(stun_ring_points);
    RS_textureFree(&stun_shot_texture);
}

// Moves all trails of stun gun shots on by a time.
void RS_stunTrailsUpdate(float seconds)
{
    StunGunTrail *trail = first_stun_trail;

    while (trail) {
        StunGunTrail *next = trail->next; // the trail may be gone after this

        RS_stunTrailUpdate(trail, seconds);
        trail = next;
    }
}

extern "C" {

// Draws all trails of stun gun shots.
void RS_stunTrailsDraw()
{
    for (StunGunTrail *trail = first_stun_trail; trail; trail = trail->next)
        RS_stunTrailDraw(trail);
}

}

// Makes the trail of a stun gun's shot and puts it at the start of the list of all trails.
StunGunTrail::StunGunTrail(int point_count, float point_time)
{
    this->point_count = point_count;
    points = new StunGunTrailPoint[point_count];
    this->point_time = point_time;
    next_point = 0;
    first_point = 0;
    is_shot_gone = 0;

    next = first_stun_trail;
    if (next)
        next->previous = this;
    first_stun_trail = this;
    previous = 0;
}

extern "C" {

// Adds a point to the trail of a stun gun's shot, if one is free.
void RS_stunShotAddTrailPoint(StunGunTrail *trail, const Transform *place, float size)
{
    unsigned int next = (trail->next_point + 1) % trail->point_count;

    if (trail->first_point != next) {
        RS_stunShotSetTrailPoint(&trail->points[trail->next_point], place, size, trail->point_time);
        trail->next_point = next;
    }
}

// Sets a point of the trail of a stun gun's shot.
void RS_stunShotSetTrailPoint(StunGunTrailPoint *point, const Transform *place, float size, float seconds)
{
    point->is_used = 1;
    point->time_left = seconds;
    point->place = *place;
    point->size = size;
}

}

// Takes the trail out of the list of all trails and frees its points.
StunGunTrail::~StunGunTrail()
{
    if (previous)
        previous->next = next;
    else
        first_stun_trail = next;
    if (next)
        next->previous = previous;
    delete[] points;
}

// Updates the trail of a stun gun's shot: its points get older, and those at its end that are over are taken off. Deletes it once the shot is
// gone and no point is left.
void RS_stunTrailUpdate(StunGunTrail *trail, float seconds)
{
    if (trail->is_shot_gone && trail->first_point == trail->next_point) {
        delete trail;
        return;
    }

    int point;
    for (point = trail->first_point; point != trail->next_point; point = (point + 1) % trail->point_count)
        RS_stunTrailUpdatePoint(&trail->points[point], seconds);

    for (point = trail->first_point; point != trail->next_point && trail->points[point].is_used != 1;)
        point = (point + 1) % trail->point_count;
    trail->first_point = point;
}

// Moves a point of the trail of a stun gun's shot on by a time: it is not used any more once its time is over.
void RS_stunTrailUpdatePoint(StunGunTrailPoint *point, float seconds)
{
    if (!point->is_used)
        return;
    point->time_left -= seconds;
    if (point->time_left <= 0.0f)
        point->is_used = 0;
}

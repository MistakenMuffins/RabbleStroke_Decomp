// The classes WPNBombImage and WPNBomb.

class type_info;
#pragma implementation "WPNBombImage"
#pragma implementation "WPNBomb"

#include "ai/homing.h"
#include "audio/events.h"
#include "effects/blast_waves.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/target_computer.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/input.h"
#include "player/player.h"
#include "shading/tev.h"
#include "weapons/bomb.h"
#include "weapons/laser.h"
#include "weapons/weapon.h"

// The textures of the bombs, not loaded yet.
LoadedTexture bomb_textures[BOMB_KINDS];

// The largest of three.
inline float RS_largest(float a, float b, float c)
{
    if (a > b)
        return c >= a ? c : a;
    return c >= b ? c : b;
}

// How far the second trigger of the controller is used: the button that fires, or one of the axes for that, whichever is most.
float Input::RS_getSecondTrigger()
{
    float pressure = RS_largest(RS_getButton(BUTTON_FIRE), RS_abs(RS_getAxisValue(AXIS_FIRE)), RS_abs(RS_getAxisValue(AXIS_OTHER_FIRE)));

    return RS_largest(pressure, RS_abs(RS_getAxisValue(AXIS_BOMB)), RS_abs(RS_getAxisValue(AXIS_OTHER_BOMB)));
}

// Draws a bomb: a round light that is turned to the camera, and nine smaller and darker ones behind it, along the way that it flew.
void WPNBombImage::RS_draw(int mode)
{
    ViewCamera *camera = current_view->camera;
    int i;

    if (mode != 1)
        return;
    if (RS_vec3DistanceSquared(&transform.position, &camera->draw_position) > 1000000.0f)
        return;
    if (!RS_sphereInView(&transform.position, size * 7.0f + size, &camera->planes))
        return;

    if (!bombs_are_prepared) {
        bombs_are_prepared = 1;
        RS_shadingResetMaterial(shading_state);
        setTevColor(0, 15, 3, 8, 15, 0, 0, 1, 0, 0);
        setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
        GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
        GXSetAlphaCompare(7, 0, 0, 7, 0);
        GXSetBlendMode(1, 1, 1, 0);
        GXSetZMode(1, 3, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(0);
        GXSetNumChans(0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxAttrFmt(0, 13, 1, 0, 0);
        for (i = 0; i < BOMB_KINDS; i++)
            fn_7F63A210(&bomb_textures[i], i);
        GXLoadPosMtxImm(camera->view_matrix[0], 0);
        GXSetCurrentMtx(0);
    }
    if (bomb_texture_in_use != kind) {
        fn_7F63B978(0, 0, kind, 255);
        bomb_texture_in_use = kind;
    }

    Vec3 right_corner; // from the middle of a light, in the plane of the picture
    Vec3 left_corner;
    Vec3 place;
    Vec3 step; // from one light to the next one

    const Vec3 &side = camera->side[0];
    const Vec3 &up = camera->up[0];

    right_corner.RS_setScaledSum(side, up, size * 0.5f);
    left_corner.RS_setScaledDifference(up, side, size * 0.5f);
    place = transform.position;

    int index = next_trail - 1;
    if (index < 0)
        index += BOMB_TRAIL_POINTS;
    step.RS_setDifference(trail[index], transform.position);

    for (i = 0; i < BOMB_TRAIL_POINTS; i++) {
        bomb_color.a = 160 - i * 16;
        GXSetTevColor(1, bomb_color);
        GXSetClipMode(0);
        GXBegin(128, 0, 4);
        RS_writePosition(place.u.values[0] + left_corner.u.values[0], place.u.values[1] + left_corner.u.values[1],
                         place.u.values[2] + left_corner.u.values[2]);
        RS_writeTexCoord(0, 0);
        RS_writePosition(place.u.values[0] + right_corner.u.values[0], place.u.values[1] + right_corner.u.values[1],
                         place.u.values[2] + right_corner.u.values[2]);
        RS_writeTexCoord(1, 0);
        RS_writePosition(place.u.values[0] - left_corner.u.values[0], place.u.values[1] - left_corner.u.values[1],
                         place.u.values[2] - left_corner.u.values[2]);
        RS_writeTexCoord(1, 1);
        RS_writePosition(place.u.values[0] - right_corner.u.values[0], place.u.values[1] - right_corner.u.values[1],
                         place.u.values[2] - right_corner.u.values[2]);
        RS_writeTexCoord(0, 1);

        RS_vec3Normalize(&step);
        place.RS_addScaled(step, size * 0.7f);

        int previous = index;

        index--;
        if (index < 0)
            index += BOMB_TRAIL_POINTS;
        step.RS_setDifference(trail[index], trail[previous]);
    }
}

// Sets up a bomb. It flies with the velocity of its owner and its own speed.
void RS_bombInit(WPNBomb *bomb, const Transform *place, float size, int kind, float speed, int damage, float blast_radius, int owner_handle,
    int unk_r8, int is_cluster, float gravity, int weapon)
{
    Transform &transform = bomb->RS_changeTransform();

    bomb->RS_setImage(transform, place, size, kind);
    RS_objectAddType(bomb, GRP_BOMBS);
    RS_objectAddType(bomb, bomb_object_types[bomb->kind]);
    bomb->has_big_explosion = 0;
    bomb->owner_handle = owner_handle;
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner) {
        int player = RS_objOwnerPlayerIndex(owner);
        if (player >= 0 && last_big_bomb_times[player] < current_game->time - 0.8f) {
            last_big_bomb_times[player] = current_game->time;
            bomb->has_big_explosion = 1;
        }
        bomb->affiliation = owner->affiliation;
        transform.velocity.RS_setAlong(owner->transform.velocity, transform.rotation[2], speed);
    } else {
        transform.velocity.RS_setScaled(transform.rotation[2], speed);
    }
    for (int i = 0; i < BOMB_TRAIL_POINTS; i++)
        bomb->trail[i] = transform.position;
    bomb->next_trail = 0;
    transform.speed = RS_vec3Length(&transform.velocity);
    bomb->damage = damage;
    bomb->weapon = weapon;
    bomb->blast_radius = blast_radius;
    bomb->blast_radius_squared = blast_radius * blast_radius;
    bomb->time_left = 10.0f;
    bomb->unk_1f4 = unk_r8;
    bomb->is_cluster = is_cluster;
    bomb->gravity = gravity;
    bomb->time = 0.0f;
    bomb->RS_applyTransform();
}

inline void RS_keepBombPlace(Vec3 &kept, const Vec3 &place, int is_known)
{
    has_bomb_impact_place = is_known;
    kept = place;
}

// Finds where a bomb would hit the ground: lets it fall for up to ten seconds, in steps of an eighth of a second. Returns 0 if it hits nothing.
int RS_bombSimulateFall(Vec3 *result, const Transform *start, int owner_handle, int is_kept, float speed)
{
    GroundHit hit;
    Vec3 way;
    Vec3 from;
    Transform bomb = *start;
    float time_left = 10.0f;
    R3Object *owner = static_cast<R3Object *>(RS_handleResolve(owner_handle));

    if (owner)
        bomb.velocity.RS_setAlong(owner->transform.velocity, bomb.rotation[2], speed);
    else
        bomb.velocity.RS_setScaled(bomb.rotation[2], speed);
    bomb.speed = RS_vec3Length(&bomb.velocity);

    while (time_left > 0.0f) {
        from = bomb.position;
        bomb.position.RS_addScaled(bomb.velocity, 0.125f);
        bomb.velocity.RS_addScaled(minus_y_vector, 0.125f * 100.0f);
        bomb.speed = RS_vec3Length(&bomb.velocity);
        way.RS_setDifference(bomb.position, from);
        float length = RS_vec3Normalize(&way);
        if (length == 0.0f)
            break;
        if (RS_collideRay(&from, &way, length, 30, &hit, bomb_hit_types, 1, &owner_handle, 1)) {
            *result = hit.position;
            if (is_kept)
                RS_keepBombPlace(bomb_impact_place, hit.position, 1);
            return 1;
        }
        time_left -= 0.125f;
    }
    if (is_kept)
        RS_keepBombPlace(bomb_impact_place, hit.position, 0);
    return 0;
}

// Becomes (a + b) / 2.
inline void RS_setMiddle(Vec3 &middle, const Vec3 &a, const Vec3 &b)
{
    float half = 0.5f;
    middle.u.parts.xy.pair = __builtin_ps_muls0(a.u.parts.xy.pair + b.u.parts.xy.pair, half);
    middle.u.parts.z = (a.u.parts.z + b.u.parts.z) * half;
}

// Moves a bomb on for one frame. When it hits something it hurts everything that is near, and a cluster bomb breaks up into eight others.
void WPNBomb::RS_update()
{
    Transform &transform = RS_changeTransform();
    float seconds = frame_seconds;
    GroundHit hit;
    Vec3 step;

    time_left -= seconds;
    if (time_left <= 0.0f) {
        RS_objectRemove(this);
        return;
    }
    time += seconds;
    trail[next_trail] = transform.position;
    next_trail = (unsigned int)(next_trail + 1) % BOMB_TRAIL_POINTS;

    transform.position.RS_add(step.RS_setScaled(transform.velocity, seconds));
    float speed_change = seconds * 100.0f;
    transform.velocity.RS_addScaled(minus_y_vector, gravity * speed_change);
    transform.speed = RS_vec3Length(&transform.velocity);
    float length = RS_vec3Normalize(&step);
    if (length == 0.0f) {
        RS_objectRemove(this);
        return;
    }

    if (!RS_collideRay(&transform.position, &step, length, 30, &hit, bomb_hit_types, 1, &owner_handle, 1))
        return;

    if (is_cluster) {
        const Vec3 &normal = hit.normal;
        Transform place;
        Vec3 up = y_vector;
        Quaternion turn;

        RS_setMiddle(up, normal, up);
        fn_8003EEF8(&up);
        place.position.RS_setAlong(hit.position, normal, 2.0f);
        place.rotation[0] = transform.rotation[0];
        place.rotation[2] = up;
        RS_vec3Cross(&place.rotation[1], &place.rotation[0], &place.rotation[2]);
        fn_8003EEF8(&place.rotation[1]);
        RS_vec3Cross(&place.rotation[0], &place.rotation[2], &place.rotation[1]);
        fn_8003EEF8(&place.rotation[0]);
        RS_quatFromUnitAxisRad(&turn, &place.rotation[0], 0.17453292f);
        RS_vec3RotateByQuat(&place.rotation[1], &place.rotation[1], &turn);
        RS_vec3RotateByQuat(&place.rotation[2], &place.rotation[2], &turn);
        RS_quatFromUnitAxisRad(&turn, &up, 0.7853982f);
        for (unsigned int i = 0; i < 8; i++) {
            WPNBomb *part = new WPNBomb(4);
            RS_bombInit(part, &place, size, kind, transform.speed * 0.5f, damage, RS_sqrt(blast_radius) * 0.5f,
                owner_handle, unk_1f4 ? 1 : 0, 0, 2.0f, weapon);
            RS_vec3RotateByQuat(&place.rotation[0], &place.rotation[0], &turn);
            RS_vec3RotateByQuat(&place.rotation[1], &place.rotation[1], &turn);
            RS_vec3RotateByQuat(&place.rotation[2], &place.rotation[2], &turn);
            RS_transformStraighten(&place);
        }
    }

    transform.position = hit.position;
    const GroundHit *impact = &hit;
    Message message;
    message.RS_setHit(this->handle, affiliation, owner_handle, MESSAGE_EXPLOSION, damage, &transform.rotation[2], impact);
    message.weapon = weapon;
    R3Object *object = RS_handleToObject(impact->object_handle);
    if (object) {
        RS_objectSendMessage(&message, object);
        message.shot_handle = -1;

        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            if (handle == owner_handle)
                continue;
            object = RS_handleToObject(handle);
            if (!object)
                continue;

            Vec3 way;
            if (RS_modelInstanceExists(object->model_handle)) {
                const Sphere *sphere = object->RS_getSphere();
                way.RS_setDifference(sphere->center, transform.position);
                float distance = RS_vec3Length(&way);
                if (distance > 0.00001f) {
                    float reach = sphere->radius + blast_radius;
                    if (distance < reach) {
                        float share = RS_clamp(reach - distance, 0.0f, reach) / reach;
                        if (share > 0.0f) {
                            message.damage = (int)(damage * share);
                            RS_objectSendMessage(&message, object);
                        }
                    }
                } else {
                    message.damage = damage;
                    RS_objectSendMessage(&message, object);
                }
            } else {
                way.RS_setDifference(object->transform.position, transform.position);
                float rest = blast_radius_squared - way.RS_lengthSquared();
                if (rest > 0.0f) {
                    message.damage = (int)(damage * (rest / blast_radius_squared));
                    if (message.damage > 0)
                        RS_objectSendMessage(&message, object);
                }
            }
        }
    }

    switch (kind) {
    case 0:
    default:
        RS_eventPlayFromHitAtObject(this, &message, "VFX_tiebombExplo");
        RS_eventPlayAtObject(*this, "player_bomb_xplo");
        break;
    case 1:
        RS_eventPlayFromHitAtObject(this, &message, "VFX_ywingbombExplo");
        RS_eventPlayAtObject(*this, "player_bomb_xplo");
        break;
    }
    if (has_big_explosion) {
        Transform &place = RS_changeTransform();
        place.position.u.values[1] += 0.1f;
        RS_blastWaveAdd(1, &place);
    }
    RS_objectRemove(this);
}

// Nothing happens when a bomb is removed.
void WPNBombImage::RS_delete()
{
}

void WPNBomb::RS_delete()
{
    delete this;
}

// Makes a bomb.
WPNBomb *RS_bombCreate(const Transform *start, float size, int kind, float speed, int damage, float blast_radius, int owner_handle, int unk_r7,
    int is_cluster, int weapon)
{
    WPNBomb *bomb = new WPNBomb(4);

    RS_bombInit(bomb, start, size, kind, speed, damage, blast_radius, owner_handle, unk_r7, is_cluster, 1.0f, weapon);
    return bomb;
}

// Loads the textures of the bombs for a level.
void RS_bombsLoadTextures()
{
    for (unsigned int i = 0; i <= BOMB_KINDS - 1; i++) {
        TextureFile *file = RS_packagesFindFile(bomb_texture_names[i], 0);

        RS_textureInit(&bomb_textures[i], file, 1);
    }
    last_big_bomb_times[0] = last_big_bomb_times[1] = -10.0f;
}

extern "C" {

// Draws all bombs. The first one prepares the graphics chip, and the first one of each kind its texture.
void RS_bombsDraw(int mode)
{
    bomb_texture_in_use = BOMB_KINDS;
    bombs_are_prepared = 0;
    for (unsigned int i = 0; i <= BOMB_KINDS - 1; i++)
        RS_objectDrawAllOfType(bomb_object_types[i], mode);
}

}

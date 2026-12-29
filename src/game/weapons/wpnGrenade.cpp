// The classes WPNgrenade, WPNgrenadeNormal and CLSNhandlerGrenade.

class type_info;
#pragma implementation "WPNgrenade"
#pragma implementation "WPNgrenadeNormal"
#pragma implementation "CLSNhandlerGrenade"

#include "audio/events.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "levels/level.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "physics/gravity.h"
#include "player/player.h"
#include "weapons/weapon.h"

// Fills in the direction down for the code that throws something when the game starts.
const Vec3 gravity_direction = VEC3(0.0f, -1.0f, 0.0f);

extern "C" {

// Sets up a grenade: it gets its model and jumps off what it hits. It explodes after three seconds.
void RS_grenadeInit(WPNgrenade *grenade, const Transform *start, int damage, float blast_radius, int owner_handle, int weapon)
{
    grenade->RS_changeTransform() = *start;
    grenade->RS_applyTransform();
    grenade->owner_handle = owner_handle;
    grenade->damage = damage;
    grenade->blast_radius = blast_radius;
    grenade->weapon = weapon;
    grenade->time_left = 3.0f;
    RS_objectSetModelByName(grenade, "grndLukesHothGrenade", 0, 0);

    grenade->collision = new CLSNhandlerGrenade(0);
    grenade->collision->RS_init();
    grenade->collision->RS_setObject(grenade->handle);
    grenade->collision->RS_hideObject(grenade->handle);
    grenade->collision->RS_hideObject(grenade->owner_handle);
    grenade->collision->RS_addHitType(GRP_DESTRUCTIBLE);
    grenade->collision->flags = RAY_OBJECTS | RAY_TILES;
    grenade->collision->restitution = 0.5f;
    grenade->collision->friction = -0.2f;
    RS_objectAddType(grenade, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(grenade, GRP_BOMBS);
    grenade->tree_item = RS_collideAddObject(grenade);
    RS_objectFindRooms(grenade);
}

}

// Moves a grenade on for one frame. It falls, bounces and explodes when its time is over.
void WPNgrenade::RS_update()
{
    Transform &transform = RS_changeTransform();
    Vec3 position;
    Vec3 new_velocity;
    Vec3 velocity;
    Vec3 gravity;

    gravity.RS_set(0.0f, -9.81f, 0.0f);
    velocity.RS_setAlong(transform.velocity, gravity, frame_seconds);
    collision->RS_move(&transform, &velocity, frame_seconds, &position, &new_velocity);
    if (velocity.u.values[0] != new_velocity.u.values[0] || velocity.u.values[1] != new_velocity.u.values[1]
        || velocity.u.values[2] != new_velocity.u.values[2])
        RS_onBounce();
    transform.velocity = new_velocity;
    transform.speed = RS_vec3Length(&new_velocity);
    transform.position = position;
    RS_applyTransform();

    time_left -= frame_seconds;
    if (time_left <= 0.0f) {
        RS_explode();
        RS_objectRemove(this);
    }
}

// Plays the sound of a grenade that hits the ground, which depends on the level.
void WPNgrenade::RS_onBounce()
{
    switch (current_level->sound.surface) {
    case SURFACE_DIRT:
        RS_eventPlayAtPlace(&transform, "genade_bounce");
        break;
    case SURFACE_GRASS:
        RS_eventPlayAtPlace(&transform, "grenade_bounce");
        break;
    case SURFACE_SNOW:
        RS_eventPlayAtPlace(&transform, "grenade_bounce");
        break;
    case SURFACE_METAL:
        RS_eventPlayAtPlace(&transform, "grenade_bounce");
        break;
    case SURFACE_WATER:
        RS_eventPlayAtPlace(&transform, "grenade_bounce");
        break;
    case SURFACE_MUD:
        RS_eventPlayAtPlace(&transform, "grenade_bounce");
        break;
    case SURFACE_GROUND:
    case SURFACE_GRITTY:
    case SURFACE_GRAVEL:
        RS_eventPlayAtPlace(&transform, "grenade_bounce");
        break;
    }
}

// Hurts all objects near an explosion, except for the one that threw the grenade. The damage gets less with the distance.
void WPNgrenade::RS_hurtNearby(const Vec3 *place, float radius)
{
    Message message;
    Vec3 direction;
    ObjectIterator iterator;

    RS_messageInit(&message);
    R3Object *owner = RS_handleToObject(owner_handle);
    message.damage = damage;
    message.type = MESSAGE_EXPLOSION;
    message.shot_handle = this->handle;
    message.sender_handle = owner_handle;
    message.side = owner ? owner->affiliation : 0;
    message.weapon = weapon;
    message.direction = &direction;

    for (int handle = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        if (handle == owner_handle)
            continue;
        R3Object *object = RS_handleToObject(handle);
        if (!object)
            continue;
        const Sphere *sphere = object->RS_getSphere();
        if (!sphere)
            continue;
        direction.RS_setDifference(sphere->center, *place);
        float distance = RS_vec3Normalize(&direction);
        if (distance > 0.00001f) {
            float reach = sphere->radius + radius;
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
    }
}

// Works out how something has to be thrown so that it lands at the target after a time. Where it would have to go up too steep it is thrown as steep as allowed,
// and takes as long as it needs then. Returns how long it flies.
float RS_grenadeCalcThrow(Transform *result, const Vec3 *start, const Vec3 *target, float time, float max_angle)
{
    const float gravity = 9.81f;
    Vec3 velocity;
    Vec3 fall;
    Vec3 flat;

    float value;

    velocity.RS_setDifference(*target, *start);
    value = time * gravity;
    fall.RS_setScaled(gravity_direction, -value * 0.5f + velocity.RS_dot(gravity_direction));
    RS_vec3RemoveAxis(&flat, &velocity, &gravity_direction);
    float distance = RS_vec3Normalize(&flat);
    velocity.RS_setAlong(fall, flat, distance / time);

    value = RS_vec3AngleBetween(&velocity, &flat) * 57.29578f;
    if (value > max_angle) {
        Vec3 direction;
        Vec3 flat_direction;

        RS_vec3Cross(&direction, &velocity, &flat);
        RS_rotateAroundAxisDeg(direction, velocity, direction, value - max_angle);
        value = distance * gravity;
        RS_vec3RemoveAxis(&flat_direction, &direction, &gravity_direction);
        float length = RS_vec3Length(&flat_direction);
        value /= (length + length) * -direction.RS_dot(gravity_direction);
        if (value > 0.0f) {
            value = RS_sqrt(value);
            velocity.RS_setScaled(direction, value);
            time *= value;
        }
    }

    RS_transformReset(result);
    result->position = *start;
    result->velocity = velocity;
    result->speed = VecNormalize(&result->rotation[2], &result->velocity);
    RS_transformStraighten(result);
    return time;
}

// A grenade that would have to turn back goes on.
int CLSNhandlerGrenade::RS_onTurnBack(Vec3 *velocity, const GroundHit *hit)
{
    return 0;
}

// Lets a grenade explode: the effect, the damage and the sound.
void WPNgrenade::RS_explode()
{
    RS_eventPlayAtPlace(&transform, "VFX_grenadeExplo");
    RS_hurtNearby(&transform.position, blast_radius);
    RS_eventPlayAtPlace(&transform, "grenade_xplo");
}

// Makes a grenade and plays the sound of the throw.
WPNgrenadeNormal *RS_grenadeThrow(const Transform *start, int damage, float blast_radius, int owner_handle, int weapon)
{
    WPNgrenadeNormal *grenade = new WPNgrenadeNormal(4);

    grenade->RS_init(start, damage, blast_radius, owner_handle, weapon);
    RS_eventPlayAtPlace((void *)start, "player_character_throwing");
    return grenade;
}

// Removes a grenade with its collision handler.
void WPNgrenadeNormal::RS_delete()
{
    if (collision)
        delete collision;
    RS_objectSetModelByName(this, 0, 0, 0);
    delete this;
}

// Sets up a grenade of the usual kind, which has nothing of its own.
void WPNgrenadeNormal::RS_init(const Transform *start, int damage, float blast_radius, int owner_handle, int weapon)
{
    RS_grenadeInit(this, start, damage, blast_radius, owner_handle, weapon);
}

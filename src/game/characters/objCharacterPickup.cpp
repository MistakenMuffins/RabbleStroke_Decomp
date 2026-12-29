// Weapons that lie on the ground, or are dropped there, until a player picks them up: the classes OBJcharacterPickup and OBJcharacterPickupAI.

class type_info;
#pragma implementation "OBJcharacterPickup"
#pragma implementation "OBJcharacterPickupAI"

#include "audio/events.h"
#include "characters/character.h"
#include "characters/pickup.h"
#include "data/registry.h"
#include "effects/effect.h"
#include "effects/impact.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "level_data/object_create.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "tiles/tile_map.h"

extern "C" {

// Takes the settings of the things that characters can pick up from the registry. Those that are not there are as in default_pickup_settings.
void RS_pickupLoadSettings()
{
    RS_memCopy(&pickup_settings, &default_pickup_settings, sizeof(PickupSettings));
    if (!level_registry)
        return;
    RegistryKey *key = RS_regFind(level_registry, "weapon_bounce");
    if (!key)
        return;

    RS_regGetFloat(key, "initialDirJitter", &pickup_settings.initial_dir_jitter);
    RS_regGetS32(key, "initialDirJitterMinMul", &pickup_settings.initial_dir_jitter_min_mul);
    RS_regGetS32(key, "initialDirJitterMaxMul", &pickup_settings.initial_dir_jitter_max_mul);
    RS_regGetFloat(key, "initialSpeed", &pickup_settings.initial_speed);
    RS_regGetS32(key, "initialSpeedMinMul", &pickup_settings.initial_speed_min_mul);
    RS_regGetS32(key, "initialSpeedMaxMul", &pickup_settings.initial_speed_max_mul);
    RS_regGetFloat(key, "yBoost", &pickup_settings.y_boost);
    RS_regGetS32(key, "yBoostMinMul", &pickup_settings.y_boost_min_mul);
    RS_regGetS32(key, "yBoostMaxMul", &pickup_settings.y_boost_max_mul);
    RS_regGetFloat(key, "ySpeedMin", &pickup_settings.y_speed_min);
    RS_regGetFloat(key, "ySpeedMax", &pickup_settings.y_speed_max);
    RS_regGetFloat(key, "spinAxisJitter", &pickup_settings.spin_axis_jitter);
    RS_regGetS32(key, "spinAxisJitterMinMul", &pickup_settings.spin_axis_jitter_min_mul);
    RS_regGetS32(key, "spinAxisJitterMaxMul", &pickup_settings.spin_axis_jitter_max_mul);
    RS_regGetFloat(key, "spinSpeed", &pickup_settings.spin_speed);
    RS_regGetS32(key, "spinSpeedMinMul", &pickup_settings.spin_speed_min_mul);
    RS_regGetS32(key, "spinSpeedMaxMul", &pickup_settings.spin_speed_max_mul);
    RS_regGetFloat(key, "rndImpactRotate", &pickup_settings.rnd_impact_rotate);
    RS_regGetS32(key, "rndImpactRotateMinMul", &pickup_settings.rnd_impact_rotate_min_mul);
    RS_regGetS32(key, "rndImpactRotateMaxMul", &pickup_settings.rnd_impact_rotate_max_mul);
    RS_regGetFloat(key, "friction", &pickup_settings.friction);
    RS_regGetS32(key, "frictionMinMul", &pickup_settings.friction_min_mul);
    RS_regGetS32(key, "frictionMaxMul", &pickup_settings.friction_max_mul);
    RS_regGetFloat(key, "yBounceAddScale", &pickup_settings.y_bounce_add_scale);
    RS_regGetS32(key, "yBounceAddScaleMinMul", &pickup_settings.y_bounce_add_scale_min_mul);
    RS_regGetS32(key, "yBounceAddScaleMaxMul", &pickup_settings.y_bounce_add_scale_max_mul);
    RS_regGetFloat(key, "gravity", &pickup_settings.gravity);
    RS_regGetS32(key, "maxBounces", &pickup_settings.max_bounces);
    RS_regGetFloat(key, "minSpeedThreshold", &pickup_settings.min_speed_threshold);
    RS_regGetFloat(key, "minHeightThreshold", &pickup_settings.min_height_threshold);
    RS_regGetFloat(key, "rotCosLevelThreshold", &pickup_settings.rot_cos_level_threshold);
    RS_regGetFloat(key, "rotLevelSpeed", &pickup_settings.rot_level_speed);
}

}

// Puts something that a character can pick up into the level. If it is above the ground it flies off, about the way that it points and never downwards, at a
// random speed, and spins around a random axis. Otherwise it lies on the ground.
void OBJcharacterPickup::RS_startMoving()
{
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    radius = 1.0f;
    if (model_handle && RS_getSphere())
        radius = RS_getSphere()->radius;

    Transform &transform = this->transform;
    float height = RS_groundFindHeightNear(&this->transform.position, 0, 0) + radius;
    is_moving = 0;
    has_bounced = 0;
    ground_normal = y_vector;
    if (transform.position.u.values[1] < height) {
        RS_changeTransform();
        transform.position.u.values[1] = height;
        RS_applyTransform();
    } else if (transform.position.u.values[1] > height) {
        is_moving = 1;
        has_bounced = 0;
        RS_changeTransform();
        const PickupSettings &settings = pickup_settings;
        RS_randDirectionNear(&this->transform.velocity, &this->transform.rotation[2],
            settings.initial_dir_jitter * RS_randIntRange(settings.initial_dir_jitter_min_mul, settings.initial_dir_jitter_max_mul));
        transform.velocity.u.values[1] = RS_abs(transform.velocity.u.values[1]);
        this->transform.velocity.RS_scale(settings.initial_speed * RS_randIntRange(settings.initial_speed_min_mul, settings.initial_speed_max_mul));
        transform.velocity.u.values[1] += settings.y_boost * RS_randIntRange(settings.y_boost_min_mul, settings.y_boost_max_mul);
        transform.velocity.u.values[1] = RS_clamp(transform.velocity.u.values[1], settings.y_speed_min, settings.y_speed_max);
        transform.speed = RS_vec3Length(&this->transform.velocity);
        RS_applyTransform();
        RS_randDirectionNear(&spin_axis, &this->transform.rotation[2],
            settings.spin_axis_jitter * RS_randIntRange(settings.spin_axis_jitter_min_mul, settings.spin_axis_jitter_max_mul));
        spin_speed = RS_randIntRange(settings.spin_speed_min_mul, settings.spin_speed_max_mul) * settings.spin_speed;
        bounce_count = 0;
    }
}

// Sets up something that a character can pick up: its kind, where it is and its model.
void OBJcharacterPickup::RS_init(int kind, const Transform *place)
{
    this->kind = kind;
    if (place)
        RS_changeTransform() = *place;
    else
        RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    const char *model_name = pickup_model_names[this->kind];
    if (model_name)
        RS_objectSetModelByName(this, model_name, 0, 0);
    RS_startMoving();
}

// Finds the player that is nearest to something that a character can pick up. Returns his handle, or NO_HANDLE. distance gets how far the thing is away
// from the sphere around him; it may be 0.
int RS_pickupFindPlayer(OBJcharacterPickup *pickup, float *distance)
{
    int handle;
    int types[2] = {GRP_PLAYER, OBJECT_TYPE_COUNT};
    if (!RS_objectFindNearestOfTypes(&handle, 1, &pickup->transform, types))
        return NO_HANDLE;

    float length = 0.0f;
    const Transform *place = RS_objectGetTransform(handle);
    if (place) {
        R3Object *object = RS_handleToObject(handle);
        length = RS_distance(place->position, pickup->transform.position);
        if (object) {
            length -= object->RS_getSphere()->radius;
            if (length < 0.0f)
                length = 0.0f;
        }
    }
    if (distance)
        *distance = length;
    return handle;
}

// A player on foot gets the weapon that he has found, and it goes away. One who does not take any (the Jedi) gets nothing, and it stays.
void RS_pickupCollect(OBJcharacterPickup *pickup, int player_handle)
{
    R3Object *object = RS_handleToObject(player_handle);
    PLAYERactor *player = dynamic_cast<PLAYERactor *>(object);
    if (!player || !player->RS_getActorConfig()->takes_pickups)
        return;
    switch (pickup->kind) {
    case PICKUP_BLASTER: player->RS_addWeaponType(OBJcharacterWeapon::WEAPON_TYPE_BLASTER, -1); break;
    case PICKUP_RIFLE: player->RS_addWeaponType(OBJcharacterWeapon::WEAPON_TYPE_RIFLE, -1); break;
    case PICKUP_STUN_RIFLE: player->RS_addWeaponType(OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE, -1); break;
    }
    RS_eventPlayAtObject(*object, "player_character_collect_amo");
    RS_objectRemove(pickup);
}

// Updates something that a character can pick up for one frame: it flies, bounces and spins until it is slow and near the ground, or has bounced too often.
// After its first bounce it also turns to lie flat. A player who is near enough gets it.
void OBJcharacterPickup::RS_update()
{
    Transform &transform = RS_changeTransform();

    if (is_moving) {
        Vec3 start = this->transform.position;
        this->transform.position.RS_setAlong(start, this->transform.velocity, frame_seconds);
        if (transform.speed * frame_seconds > 0.0f) {
            int types[2] = {GRP_DRAW_IN_TGT_COMP, GRP_DRAW_NOT_IN_TGT_COMP};
            Vec3 direction;
            VecNormalize(&direction, &this->transform.velocity);
            GroundHit hit;
            int hidden_handles[2];
            hidden_handles[0] = handle;
            if (RS_collideSweepRef(start, direction, transform.speed * frame_seconds, radius, RAY_TILES, &hit, types, 2, hidden_handles, 1)) {
                this->transform.position = hit.position_2;
                RS_vec3Reflect(&this->transform.velocity, &hit.normal_2, &this->transform.velocity);
                RS_rotateAroundAxisDeg(this->transform.velocity, this->transform.velocity, hit.normal_2,
                    RS_randSide(pickup_settings.rnd_impact_rotate * RS_randIntRange(pickup_settings.rnd_impact_rotate_min_mul,
                        pickup_settings.rnd_impact_rotate_max_mul)));
                transform.velocity.RS_scale(pickup_settings.friction * RS_randIntRange(pickup_settings.friction_min_mul,
                    pickup_settings.friction_max_mul));
                transform.speed = RS_vec3Length(&transform.velocity);
                transform.velocity.u.values[1] -= transform.speed * pickup_settings.y_bounce_add_scale
                    * RS_randIntRange(pickup_settings.y_bounce_add_scale_min_mul, pickup_settings.y_bounce_add_scale_max_mul);
                RS_vec3Normalize(&transform.velocity);
                Vec3 new_direction = transform.velocity;
                transform.velocity.RS_scale(transform.speed);
                float rest = transform.speed * (1.0f - hit.fraction) * frame_seconds;
                GroundHit second_hit;
                if (rest > 0.0f
                    && !RS_collideSweepRef(transform.position, new_direction, rest, radius, RAY_TILES, &second_hit, types, 2, hidden_handles, 1))
                    transform.position.RS_addScaled(new_direction, rest); // the rest of the way in this frame
                const Vec3 &normal = hit.normal_2;
                spin_axis.RS_add(normal);
                RS_vec3Normalize(&spin_axis);
                bounce_count++;
                has_bounced = 1;
                ground_normal = hit.normal_2;
            }
        }
        transform.velocity.u.values[1] -= pickup_settings.gravity * frame_seconds;
        transform.speed = RS_vec3Length(&transform.velocity);
        RS_transformRotateAxisDeg(&transform, &spin_axis, spin_speed * frame_seconds);
        float ground = RS_groundFindHeightNear(&transform.position, 0, 0);
        if (transform.position.u.values[1] < ground + radius)
            transform.position.u.values[1] = ground + radius;
        if (bounce_count > pickup_settings.max_bounces
            || (bounce_count > 0 && transform.speed < pickup_settings.min_speed_threshold
                && RS_abs(transform.position.u.values[1] - ground) < pickup_settings.min_height_threshold))
            is_moving = 0;
    }

    if (has_bounced) {
        Vec3 axis; // at right angles to its way, along the ground
        RS_vec3Cross(&axis, &ground_normal, &transform.velocity);
        if (RS_vec3Normalize(&axis) > 0.000001f && transform.rotation[2].RS_dot(axis) < pickup_settings.rot_cos_level_threshold)
            RS_transformTurnToDirection(&transform, &axis, RS_toRadians(pickup_settings.rot_level_speed * frame_seconds));
    }
    RS_applyTransform();

    float distance;
    int player_handle = RS_pickupFindPlayer(this, &distance);
    if (player_handle != NO_HANDLE && distance <= radius)
        RS_pickupCollect(this, player_handle);
}

// Constructor of something that a character can pick up.
OBJcharacterPickup::OBJcharacterPickup(int type) : R3Object(type)
{
    l3d_obj = 0;
    kind = 0;
}

OBJcharacterPickup::~OBJcharacterPickup()
{
}

void OBJcharacterPickup::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up something that a character can pick up from the level data: where it is and its model.
void OBJcharacterPickup::RS_initFromLevel(L3Dobject *l3d_obj)
{
    this->l3d_obj = l3d_obj;
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    L3Dcommon *common = this->l3d_obj->RS_getCommon();
    if (common) {
        RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml)
            RS_objectSetModelByName(this, common->vrml, 0, 0);
    }
    RS_startMoving();
}

// Creates something that a character can pick up, at a place: always, or only if RS_pickupIsDropped says so. Returns 0 if there is none.
OBJcharacterPickup *RS_pickupCreate(int kind, const Transform *place, int always)
{
    if (!always && !RS_pickupIsDropped())
        return 0;
    OBJcharacterPickup *pickup = new OBJcharacterPickup(GRP_DESTRUCTIBLE);
    pickup->RS_init(kind, place);
    return pickup;
}

// 1 in one of five cases, by chance: whether a dead character leaves something that a player can pick up.
int RS_pickupIsDropped(void)
{
    return RS_randFloat() < 0.2f;
}

// Something that a character can pick up is hit: nothing happens to it.
int OBJcharacterPickup::RS_handleMessage(Message *message)
{
    return -1;
}

// Removes something that a character can pick up and that the level data has placed.
void OBJcharacterPickupAI::RS_delete()
{
    RS_l3dRemoveObject(l3d_obj, handle);
    if (l3d_obj->RS_isAdded())
        RS_l3dOnObjectRemoved(l3d_obj);
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}

// Sets up something that a character can pick up from the level data, which says whether it is a rifle or a stun rifle.
void OBJcharacterPickupAI::RS_initFromLevel(L3Dobject *record)
{
    L3DcharacterPickup *l3d_obj = static_cast<L3DcharacterPickup *>(record);

    this->l3d_obj = l3d_obj;
    int kind;
    switch (l3d_obj->kind) {
    case 0: kind = PICKUP_RIFLE; break;
    case 1: kind = PICKUP_RIFLE; break;
    case 2: kind = PICKUP_STUN_RIFLE; break;
    default: kind = PICKUP_RIFLE; break;
    }
    Transform transform;
    RS_l3dGetTransform(&transform, l3d_obj);
    RS_init(kind, &transform);
}

// Updates something that a character can pick up for one frame.
void OBJcharacterPickupAI::RS_update()
{
    OBJcharacterPickup::RS_update();
}

// Before something that a character can pick up is made from the level data: it may wait in the lists of objects that are too far away, whatever its flag
// says. Always returns 0.
int RS_pickupPrepare(L3Dobject *l3d_obj)
{
    static_cast<L3DcommonObject *>(l3d_obj)->common.flags &= ~L3D_COMMON_NEVER_FAR;
    return 0;
}

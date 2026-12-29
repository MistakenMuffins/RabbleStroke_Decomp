// The classes OBJprobeDroidAI, OBJprobeDroidAIBot, OBJprobeDroidLaser, OBJprobeDroidWeapons, OBJprobeDroid and more.

class type_info;
#pragma implementation "OBJprobeDroidAI"
#pragma implementation "AIMOVEprobeDroid"
#pragma implementation "OBJprobeDroidWeapons"
#pragma implementation "OBJprobeDroid"
#pragma implementation "OBJprobeDroidAIBot"
#pragma implementation "OBJprobeDroidLaser"

#include "ai/ai_collision.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/gravity.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "weapons/weapon.h"

extern const NodeNames probe_droid_node_names;
extern const LaserParams probe_droid_laser_params;
extern const LaserShotParams probe_droid_laser_shot_params;
extern const float probe_droid_laser_aim_limit;

const Vec3 lbl_7F8228AC = VEC3(0.0f, -100.0f, 0.0f);

// Sets up a probe droid, without its AI. One part of its model is turned in the Dantooine level, except in one part of that (RS_levelGetPart).
void OBJprobeDroid::RS_init()
{
    node_names = &probe_droid_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_initWeapons(this);
    RS_setSoundOn(1);

    unsigned char is_turned = 0;
    if (current_level && dynamic_cast<LEVEL_L_02_Dantooine *>(current_level) && RS_levelGetPart(current_level) != 2)
        is_turned = 1;
    is_search_light_tilted = is_turned;
    if (is_turned)
        unk_200 = RS_randRange(0.0f, 6.28318548f);
}

// The probe droid is shot down: it starts to crash in one of the ways of PROBE_DROID_..., with debris and smoke. Returns whether it is gone at once.
// There are three sets of effects: for levels with a speeder bike, for flying ones and for the others.
int RS_probedroidStartCrash(OBJprobeDroid *droid, int kind, Message *message)
{
    Transform &transform = droid->RS_changeTransform();
    int is_gone = 0;
    EffectPlace place(droid);

    droid->crash.kind = kind;
    droid->is_shot_down = 1;
    place.message = message;

    if (kind != PROBE_DROID_EXPLODES) {
        if (current_game->is_on_speeder_bike) {
            RS_fxSpawnDebris(droid, &place, &fxusrprm_probe_droid_debris_knockout_bike);
            EffectPlace explosion_place;
            explosion_place.RS_set(&transform, -1, 0, 0);
            RS_fxSpawnExplosions(0, explosion_place, &fxusrprm_probe_droid_hit_xplo_bike, 0);
        } else if (current_game->has_no_landscape) {
            RS_fxSpawnShapeDebris(droid, &place, &fxusrprm_probe_droid_debris_knockout_flt);
            EffectPlace explosion_place;
            explosion_place.RS_set(&transform, -1, 0, 0);
            RS_fxSpawnExplosions(0, explosion_place, &fxusrprm_probe_droid_hit_xplo_flt, 0);
        } else {
            RS_fxSpawnShapeDebris(droid, &place, &fxusrprm_probe_droid_debris_knockout_grnd);
            EffectPlace explosion_place;
            explosion_place.RS_set(&transform, -1, 0, 0);
            RS_fxSpawnExplosions(0, explosion_place, &fxusrprm_probe_droid_hit_xplo_grnd, 0);
        }
    }

    switch (kind) {
    default:
        is_gone = 1;
        break;
    case PROBE_DROID_EXPLODES:
        is_gone = 1;
        droid->RS_destroyed(message);
        break;
    case PROBE_DROID_CRASH_3: {
        float push;
        int spin_min;
        int spin_max;
        droid->crash.time_left = 5.0f;
        if (current_game->is_on_speeder_bike) {
            droid->crash.fall_acceleration = 40.0f;
            push = 40.0f;
            spin_min = 360;
            spin_max = 480;
        } else {
            droid->crash.fall_acceleration = 15.0f;
            push = 10.0f;
            spin_min = 90;
            spin_max = 180;
        }
        Vec3 direction;
        if (message->direction)
            VecNormalize(&direction, message->direction);
        else if (message->hit)
            direction = message->hit->normal_2;
        else
            direction.RS_setNegative(transform.rotation[2]);
        transform.velocity.RS_addScaled(direction, push);
        transform.speed = RS_vec3Length(&transform.velocity);
        droid->crash.spin_axis.RS_setPerpendicular(direction);
        droid->crash.spin_speed = RS_randIntRange(spin_min, spin_max);
        break;
    }
    case PROBE_DROID_CRASH_2:
        if (current_game->is_on_speeder_bike) {
            droid->crash.time_left = 5.0f;
            droid->crash.fall_acceleration = 100.0f;
            transform.velocity.u.values[1] *= 0.5f;
        } else {
            droid->crash.time_left = 5.0f;
            droid->crash.fall_acceleration = 20.0f;
            transform.velocity.u.values[1] *= 0.5f;
        }
        transform.speed = RS_vec3Length(&transform.velocity);
        if (RS_randIntMax(100) < 70) {
            if (current_game->is_on_speeder_bike)
                RS_fxSpawnSmoke(droid, place, &fxparam_probe_droid_smoke_trail_bike, 0);
            else if (current_game->has_no_landscape)
                RS_fxSpawnSmoke(droid, place, &fxparam_probe_droid_smoke_trail_flt, 0);
            else
                RS_fxSpawnSmoke(droid, place, &fxparam_probe_droid_smoke_trail_grnd, 0);
        } else if (current_game->is_on_speeder_bike) {
            for (int i = 0; i < 3; i++) {
                Vec3 velocity;
                RS_randDirectionNear(&velocity, &y_vector, 70.0f);
                velocity.RS_scale(RS_randIntRange(25, 35));
                RS_fxSpawnFireBurstAt(&transform.position, &fxparam_probe_droid_fire_burst_bike, &velocity, 40.0f);
            }
        } else if (current_game->has_no_landscape) {
            EffectPlace fire_place(droid);
            RS_fxSpawnFireBurstShape(droid, &fire_place, &fxparam_probe_droid_fire_burst_shape_flt);
        } else {
            EffectPlace fire_place(droid);
            RS_fxSpawnFireBurstShape(droid, &fire_place, &fxparam_probe_droid_fire_burst_shape_grnd);
        }
        RS_randDirection(&droid->crash.spin_axis);
        if (current_game->is_on_speeder_bike) {
            droid->crash.spin_speed = RS_randFloatMax(100.0f) < 60.0f ? RS_randIntRange(3, 8) * 8.0f : 0.0f;
        } else {
            droid->crash.spin_speed = RS_randIntRange(5, 8) * 25.0f;
        }
        break;
    }
    RS_transformStraighten(&transform);
    droid->RS_applyTransform();
    return is_gone;
}

// What RS_destroyed gets: there is no message, but 1 instead of it means that the droid starts no explosion (RS_probedroidDestroyed).
inline Message *RS_getCause(int has_hit_object)
{
    if (has_hit_object)
        return (Message *)1;
    return 0;
}

// Moves a probe droid that crashes for one frame: it falls and spins until it hits something or its time is up, and is gone then. If it hits an object,
// that gets a message (without damage), and the droid has no explosion of its own.
void RS_probedroidUpdateCrash(OBJprobeDroid *droid)
{
    Transform &transform = droid->RS_changeTransform();
    int is_over = 0;
    int has_hit_object = 0;

    droid->crash.time_left -= frame_seconds;
    if (droid->crash.time_left <= 0.0f) {
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
        is_over = 1;
    } else if (transform.speed > 0.000001f) {
        GroundHit hit;
        Vec3 direction;
        VecNormalize(&direction, &transform.velocity);
        if (RS_collideSweepRef(transform.position, direction, transform.speed * frame_seconds, 0.0f, 28, &hit, 0, 0, 0, 0)) {
            const GroundHit *impact = &hit;
            transform.position = impact->position;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            is_over = 1;
            if (impact->kind == HIT_KIND_WATER) {
                Message message;
                RS_initMessage(message);
                message.shot_handle = droid->WObject::handle;
                message.direction = &direction;
                message.side = droid->affiliation;
                message.sender_handle = -1;
                message.type = MESSAGE_CLOSE_HIT;
                message.weapon = WEAPON_ID_PROBE_DROID;
                message.damage = 0;
                message.hit = impact;
                RS_objectSendMessageByHandle(&message, impact->object_handle);
                has_hit_object = 1;
            } else {
                EffectPlace place(droid);
                RS_fxSpawnScorchMark(droid, &place, &fxparam_probe_droid_scorch_mark);
            }
        } else {
            transform.position.RS_addScaled(transform.velocity, frame_seconds);
            transform.velocity.u.values[1] -= droid->crash.fall_acceleration * frame_seconds;
            transform.speed = RS_vec3Length(&transform.velocity);
            if (droid->crash.spin_speed > 0.0f)
                RS_transformRotateAxisDeg(&transform, &droid->crash.spin_axis, droid->crash.spin_speed * frame_seconds);
        }
    }
    droid->RS_applyTransform();
    if (is_over) {
        droid->RS_destroyed(RS_getCause(has_hit_object));
        RS_objectRemove(droid);
    }
}

// Updates the AI of a probe droid for one frame. When it is near enough to its target, it blows itself up and damages it.
void AIMOVEprobeDroid::RS_aiUpdate(float seconds)
{
    int is_on = 0;

    AIMOVE::RS_aiUpdate(seconds);
    if (control != 2) {
        if (((L3DprobeDroid *)l3d_obj)->self_destruct.is_on)
            is_on = 1;
    } else {
        if (((L3DprobeDroidBot *)l3d_obj)->self_destruct.is_on)
            is_on = 1;
    }

    if (control != 2 || RS_botIsCharging(bot) || is_on) {
        R3Object *target = 0;
        float range;
        int damage;
        if (control != 2) {
            range = ((L3DprobeDroid *)l3d_obj)->self_destruct.range;
            damage = ((L3DprobeDroid *)l3d_obj)->self_destruct.damage;
            WeaponTarget *weapon_target = RS_aiGetWeaponTarget(this);
            if (weapon_target)
                target = RS_handleToObject(weapon_target->object_handle);
        } else {
            range = ((L3DprobeDroidBot *)l3d_obj)->self_destruct.range;
            damage = ((L3DprobeDroidBot *)l3d_obj)->self_destruct.damage;
            target = RS_handleToObject(bot->targets.target);
        }

        if (range != 0.0f && target) {
            const Transform &transform = object->transform;
            const Transform &target_transform = target->transform;
            float x = transform.position.u.values[0] - target_transform.position.u.values[0];
            float z = transform.position.u.values[2] - target_transform.position.u.values[2];
            if (RS_sqrt(x * x + z * z) < range) {
                Message message;
                message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, damage, 0, 0);
                RS_objectSendMessage(&message, target);
                message.type = MESSAGE_SELF_DESTRUCT;
                RS_objectSendMessage(&message, object);
            }
        }
    }
}

OBJprobeDroidAIBot::OBJprobeDroidAIBot(int type) : OBJprobeDroid(type), AIMOVEprobeDroid(this)
{
    RS_aiCollisionInit(nearby);
}

// A piece of a probe droid that has not come off yet.
ProbeDroidPart::ProbeDroidPart()
{
    kind = PROBE_DROID_NO_CRASH;
}

OBJprobeDroidAI::OBJprobeDroidAI(int type) : OBJprobeDroid(type), AIMOVEprobeDroid(this)
{
}

void OBJprobeDroidLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

// Puts back the settings that the laser of the probe droid starts with.
void OBJprobeDroidLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
}

// Fires the laser of the probe droid.
int OBJprobeDroidLaser::RS_fire()
{
    RS_laserSetMuzzle(this, 0);
    return RS_projectileFire(this);
}

void OBJprobeDroidWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &probe_droid_laser_params, &probe_droid_laser_shot_params, &probe_droid_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

// The weapon of a probe droid: it has only one, the laser.
WPNCtrlBase *OBJprobeDroidWeapons::RS_getWeapon(int index)
{
    if (index != 0)
        return 0;
    return &laser;
}

void OBJprobeDroid::RS_delete()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Updates the probe droid for one frame: its model and its weapon, or its crash once it is shot down.
void OBJprobeDroid::RS_update()
{
    if (crash.kind == PROBE_DROID_NO_CRASH) {
        if (is_search_light_tilted) {
            RS_simaSetPart(*this, 1, -0.800000012f);
            unk_200 += frame_seconds;
            while (unk_200 > 6.28318548f)
                unk_200 -= 6.28318548f;
        }
        RS_simaUpdateModel(*this);
        RS_weaponsUpdate(*this);
    } else {
        RS_probedroidUpdateCrash(this);
    }
}

// The probe droid has no health left: it crashes in one of three ways, by chance. Returns whether it is gone at once; if not, its engine makes a
// broken sound.
int OBJprobeDroid::RS_chooseCrash(Message *message)
{
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);

    int kind;
    switch (RS_randIntMax(2)) {
    case 0:
        kind = PROBE_DROID_EXPLODES;
        break;
    case 1:
        kind = PROBE_DROID_CRASH_2;
        break;
    default:
        kind = PROBE_DROID_CRASH_3;
        break;
    }

    int is_gone = RS_probedroidStartCrash(this, kind, message);
    if (!is_gone)
        RS_eventTurnOnAtObject(*this, "probedroid_engine_defect");
    else
        RS_destroyed(message);
    return is_gone;
}

extern "C" {

// The probe droid is destroyed: it explodes, unless there is a 1 instead of a message, and its broken engine is silent.
int RS_probedroidDestroyed(OBJprobeDroid *droid, Message *message)
{
    if (message != (Message *)1) {
        RS_eventPlayFromHitAtObject(droid, message, "VFX_probedroidKill");
        RS_eventPlayFromHitAtObject(droid, message, "probedroid_explo");
    }
    if (droid->crash.kind == PROBE_DROID_CRASH_2 || droid->crash.kind == PROBE_DROID_CRASH_3)
        RS_eventTurnOffAtObject(*droid, "probedroid_engine_defect");
    return 1;
}

void RS_probedroidSetEngineEffect(OBJprobeDroid *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "probedroid_engine");
    else
        RS_eventTurnOffAtObject(*object, "probedroid_engine");
}

}

void OBJprobeDroid::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "probedroid_laser");
}

// Sets up the AI of the probe droid.
void AIMOVEprobeDroid::RS_aiInit(void *unk_record, int unk_r5, int unk_r6)
{
    L3Dobject *l3d_obj = static_cast<L3Dobject *>(unk_record);

    RS_aiMoveInit(this, l3d_obj, unk_r5, unk_r6);
    hover_height = 0.0f;
}

int AIMOVEprobeDroid::RS_getRoamingFlags()
{
    return 0;
}

AIfire *AIMOVEprobeDroid::RS_getMainWeapon()
{
    return &static_cast<OBJprobeDroidAI *>(object)->weapon;
}

// How high above the ground a probe droid moves.
float AIMOVEprobeDroid::RS_getHoverHeight()
{
    return hover_height;
}

// Sets how high above the ground a probe droid moves.
void AIMOVEprobeDroid::RS_setHoverHeight(float height)
{
    hover_height = height;
}

extern "C" {

// 20 in a level without a landscape, else 3.
float fn_7F2B5B10(AIMOVEprobeDroid *move)
{
    if (current_game->has_no_landscape)
        return 20.0f;
    else
        return 3.0f;
}

}

// The flags that its bot has at first.
int AIMOVEprobeDroid::RS_getBotFlags()
{
    return BOT_CHARGES+BOT_NEVER_RUNS_AWAY;
}

// The kind of its bot.
int AIMOVEprobeDroid::RS_getBotKind()
{
    return 2;
}

// How high its floor is at this place: 0, most craft carry nobody.
float AIMOVEprobeDroid::RS_getBotHeight()
{
    return 4.0f;
}

// Creates a computer-controlled probe droid.
OBJprobeDroidAI *OBJprobeDroidAI::RS_create(int type)
{
    return new OBJprobeDroidAI(type);
}

// Sets up a computer-controlled probe droid: the droid itself, its AI with its weapon, and what makes it a target.
void OBJprobeDroidAI::RS_initFromLevel(void *unk_record)
{
    OBJprobeDroid::RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    if (current_game->flags & 4)
        RS_modelInstanceSetCounterScale(model_handle, 1.5f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// The part without the AI, as in OBJprobeDroid::RS_update.

inline void RS_updateDroid(OBJprobeDroid *droid)
{
    if (droid->crash.kind == PROBE_DROID_NO_CRASH) {
        if (droid->is_search_light_tilted) {
            RS_simaSetPart(*droid, 1, -0.800000012f);
            droid->unk_200 += frame_seconds;
            while (droid->unk_200 > 6.28318548f)
                droid->unk_200 -= 6.28318548f;
        }
        RS_simaUpdateModel(*droid);
        RS_weaponsUpdate(*droid);
    } else {
        RS_probedroidUpdateCrash(droid);
    }
}

// Updates a computer-controlled probe droid for one frame: the droid itself, and its AI until it is shot down.
void OBJprobeDroidAI::RS_update()
{
    RS_updateDroid(this);
    if (crash.kind == PROBE_DROID_NO_CRASH)
        RS_aiUpdate(frame_seconds);
}

int OBJprobeDroidAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// The probe droid has no health left: it crashes (RS_chooseCrash). Returns whether it still stays in the level.
int OBJprobeDroidAI::RS_destroyObject(Message *message)
{
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    return !RS_chooseCrash(message);
}

// Destructor of a probe droid that the computer controls: takes it out of the lists of what is near each other.
OBJprobeDroidAIBot::~OBJprobeDroidAIBot()
{
    RS_aiCollisionRemove(&nearby);
}

// Creates a computer-controlled probe droid of the other kind.
OBJprobeDroidAIBot *OBJprobeDroidAIBot::RS_create(int type)
{
    return new OBJprobeDroidAIBot(type);
}

// Sets up a computer-controlled probe droid of the other kind: the droid itself, its AI, what makes it a target, and its place in the lists of what is
// near.
void OBJprobeDroidAIBot::RS_initFromLevel(void *unk_record)
{
    OBJprobeDroid::RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    if (current_game->flags & 4)
        RS_modelInstanceSetCounterScale(model_handle, 1.5f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_aiCollisionAdd(&nearby, &transform.position, 1.0f, this, 0);
}

// The part without the AI, as in OBJprobeDroid::RS_update.

// Updates a computer-controlled probe droid of the other kind for one frame: the droid itself, and until it is shot down its AI and its place in the
// lists of what is near.
void OBJprobeDroidAIBot::RS_update()
{
    RS_updateDroid(this);
    if (crash.kind == PROBE_DROID_NO_CRASH) {
        RS_aiUpdate(frame_seconds);
        RS_aiCollisionMove(&nearby, &transform);
    }
}

int OBJprobeDroidAIBot::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// A probe droid of the other kind has no health left: it explodes at once after a message of type 8, else it crashes (RS_chooseCrash). Returns whether it
// still stays in the level.
int OBJprobeDroidAIBot::RS_destroyObject(Message *message)
{
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);

    if (message->type != MESSAGE_SELF_DESTRUCT)
        return !RS_chooseCrash(message);
    return !RS_probedroidStartCrash(this, PROBE_DROID_EXPLODES, message);
}

// What a droid has for finding others near it.
NearbyEntry *OBJprobeDroidAIBot::RS_getNearby()
{
    return &nearby;
}

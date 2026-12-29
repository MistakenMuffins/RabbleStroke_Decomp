// The classes OBJtieFighter, TIEWeapons, AIMOVEtieFighter, OBJtieFighterAI, OBJtieCraft and more.

class type_info;
#pragma implementation "OBJtieFighter"
#pragma implementation "TIEtrail"
#pragma implementation "TIEglow"
#pragma implementation "TIEWeapons"
#pragma implementation "OBJtieCraft"
#pragma implementation "AIMOVEtieFighter"
#pragma implementation "OBJtieFighterAI"
#pragma implementation "TIELaser"
#pragma implementation "R3instCallback"

#include "ai/homing.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/fx_event_calls.h"
#include "effects/impact.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/gravity.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "vehicles/hangar_craft.h"

template <> int OBJtieCraft<OBJcraft>::RS_destroyed(Message *message);

extern const int tie_fall_hit_types[1]; // the type of the objects that a falling one hits
extern const LaserParams tie_fighter_laser_params;
extern const SalvoShotParams tie_fighter_shot_params;
extern const float tie_fighter_aim_limit;
extern const DustSettings tie_fighter_dust_settings;
extern const NodeNames tie_fighter_node_names;

// Fills in how the speed of TIE fighters that fall changes in a second when the game starts.
const Vec3 tie_fall_gravity = VEC3(0.0f, -100.0f, 0.0f);

// It spins to one side in every other frame.
inline float RS_randomSide(float speed)
{
    return current_game->frame & 1 ? speed : -speed;
}

// Shoots a TIE down: it begins to fall in one of the three ways. RS_tieUpdateFall does the rest.
template <> void OBJtieCraft<OBJcraft>::RS_startFall(int fall_kind)
{
    Transform &transform = RS_changeTransform();

    is_falling = 1;
    switch (fall_kind) {
    case TIE_FALL_TURN: {
        Vec3 axis;

        this->fall_kind = fall_kind;
        fall_time = RS_randRange(1.5f, 2.8f);
        spin_speed = RS_randomSide(RS_randIntRange(20, 80) * 10.0f);
        spin_axis = this->transform.rotation[2];
        RS_randDirectionNear(&this->transform.velocity, &this->transform.velocity, 10.0f);
        this->transform.velocity.RS_scale(RS_randRange(1.1f, 1.4f));
        transform.speed = VecNormalize(&this->transform.rotation[2], &this->transform.velocity);
        RS_randDirection(&axis);
        RS_quatFromUnitAxisDeg(&fall_turn, &axis, 0.5f);
        RS_eventPlayAtObject(*this, "VFX_tieFireTrail");
        RS_eventPlayAtObject(*this, "tie_initial_xplo");
        break;
    }
    case TIE_FALL_DROP_DEBRIS: {
        this->fall_kind = fall_kind;
        fall_time = 10.0f;
        spin_speed = RS_randomSide(RS_randIntRange(10, 40) * 10.0f);
        unk_184 = RS_randRange(0.5f, 1.1f);
        RS_randDirectionNear(&this->transform.velocity, &this->transform.velocity, 20.0f);
        this->transform.velocity.RS_scale(RS_randRange(0.8f, 1.0f));
        transform.speed = VecNormalize(&this->transform.rotation[2], &this->transform.velocity);
        RS_randDirection(&spin_axis);
        RS_eventPlayAtObject(*this, "VFX_tieSmokeTrail");
        RS_setSoundOn(0);

        float speed = RS_abs(spin_speed);
        if (speed <= 200.0f)
            RS_eventTurnOnAtObject(*this, "tie_crash_spiral_slow");
        else if (speed <= 270.0f)
            RS_eventTurnOnAtObject(*this, "tie_crash_spiral_medium_slow");
        else if (speed <= 340.0f)
            RS_eventTurnOnAtObject(*this, "tie_crash_spiral_medium_fast");
        else
            RS_eventTurnOnAtObject(*this, "tie_crash_spiral_fast");
        RS_eventPlayAtObject(*this, "tie_initial_xplo");
        break;
    }
    case TIE_FALL_DROP: {
        this->fall_kind = fall_kind;
        fall_time = 30.0f;
        RS_randDirection(&spin_axis);
        spin_speed = RS_randomSide(RS_randIntRange(10, 40) * 10.0f);
        transform.velocity.u.values[1] -= transform.speed;
        RS_vec3Normalize(&this->transform.velocity);
        transform.speed *= RS_randRange(0.7f, 0.85f);
        this->transform.velocity.RS_scale(transform.speed);
        RS_eventPlayAtObject(*this, "tie_initial_xplo");
        break;
    }
    }
    debris_time = retrace_seconds * 2.0f;
    RS_transformStraighten(&transform);
    RS_applyTransform();
}

// Moves it on for one frame.
inline void RS_moveOneFrame(Vec3 &position, const Vec3 &velocity)
{
    position.RS_addScaled(velocity, frame_seconds);
}

// Moves a TIE that is shot down for one frame, until it hits something or its time is up. It hurts what it hits. See fall_kind in
// OBJtieCraft for the three ways.
void RS_tieUpdateFall(OBJtieCraft<OBJcraft> *craft)
{
    Transform &transform = craft->RS_changeTransform();
    GroundHit hit;
    float distance;

    switch (craft->fall_kind) {
    case TIE_FALL_TURN: {
        craft->fall_time -= frame_seconds;
        if (!(craft->fall_time > 0.0f)) {
            RS_eventPlayAtObject(*craft, "VFX_tieDestroy");
            RS_objectRemove(craft);
            return;
        }
        RS_transformRotateAxisDeg(&transform, &craft->spin_axis, craft->spin_speed * frame_seconds);
        RS_transformRotate(&transform, &craft->fall_turn);
        RS_vec3RotateByQuat(&craft->transform.velocity, &craft->transform.velocity, &craft->fall_turn);
        transform.speed = RS_vec3Length(&craft->transform.velocity);
        RS_transformStraighten(&transform);

        distance = transform.speed * frame_seconds;
        if (distance != 0.0f
            && RS_collideSweepRef(craft->transform.position, craft->transform.rotation[2], distance, 0.0f, 30, &hit, tie_fall_hit_types, 1, 0, 0)) {
            craft->transform.position = hit.position;
            const GroundHit *impact = &hit;
            RS_eventPlayAtObject(*craft, "VFX_tieDestroyCrashed");
            Message message;
            message.RS_setHit(craft->handle, craft->affiliation, craft->handle, 6, 100, &craft->transform.rotation[2], impact);
            message.weapon = WEAPON_ID_WRECK;
            RS_objectSendMessageByHandle(&message, impact->object_handle);
            RS_objectRemove(craft);
            return;
        }
        RS_moveOneFrame(transform.position, transform.velocity);
        craft->debris_time -= frame_seconds;
        if (!(craft->debris_time > 0.0f)) {
            craft->debris_time += RS_randRange(0.6f, 1.3f);
            float speed = RS_randRange(transform.speed * 1.3f, transform.speed * 1.8f);
            float size = RS_randIntRange(3, 8);
            Vec3 debris_direction;
            RS_randDirectionNear(&debris_direction, &transform.rotation[2], 50.0f);
            DebrisPiece piece(transform.position, debris_direction, speed, 2.0f, size);
            piece.speed_max = 4.0f;
            piece.RS_setModels(0, 6);
            piece.has_trail = 1;
            RS_debrisAddPiece(&piece);
        }
        break;
    }
    case TIE_FALL_DROP_DEBRIS: {
        craft->fall_time -= frame_seconds;
        if (!(craft->fall_time > 0.0f)) {
            RS_eventPlayAtObject(*craft, "VFX_tieDestroy");
            RS_objectRemove(craft);
            return;
        }
        RS_transformRotateAxisDeg(&transform, &craft->spin_axis, craft->spin_speed * frame_seconds);
        RS_transformStraighten(&transform);
        craft->transform.velocity.RS_addScaled(tie_fall_gravity, frame_seconds);
        transform.speed = RS_vec3Length(&craft->transform.velocity);

        Vec3 direction;
        distance = transform.speed * frame_seconds;
        VecNormalize(&direction, &craft->transform.velocity);
        if (distance != 0.0f && RS_collideSweepRef(craft->transform.position, direction, distance, 0.0f, 30, &hit, tie_fall_hit_types, 1, 0, 0)) {
            craft->transform.position = hit.position;
            const GroundHit *impact = &hit;
            RS_eventPlayAtObject(*craft, "VFX_tieDestroyCrashed");
            Message message;
            message.RS_setHit(craft->handle, craft->affiliation, craft->handle, 6, 100, &direction, impact);
            message.weapon = WEAPON_ID_WRECK;
            RS_objectSendMessageByHandle(&message, impact->object_handle);
            RS_objectRemove(craft);
            return;
        }
        RS_moveOneFrame(transform.position, transform.velocity);
        craft->debris_time -= frame_seconds;
        if (!(craft->debris_time > 0.0f)) {
            craft->debris_time += RS_randRange(0.6f, 1.3f);
            float speed = RS_randRange(transform.speed * 1.3f, transform.speed * 1.8f);
            float size = RS_randIntRange(3, 8);
            Vec3 debris_direction;
            RS_randDirectionNear(&debris_direction, &direction, 50.0f);
            DebrisPiece piece(transform.position, debris_direction, speed, 2.0f, size);
            piece.speed_max = 4.0f;
            piece.RS_setModels(0, 6);
            piece.has_trail = 1;
            RS_debrisAddPiece(&piece);
        }
        break;
    }
    case TIE_FALL_DROP: {
        craft->fall_time -= frame_seconds;
        if (!(craft->fall_time > 0.0f)) {
            RS_eventPlayAtObject(*craft, "VFX_tieDestroy");
            RS_objectRemove(craft);
            return;
        }
        RS_transformRotateAxisDeg(&transform, &craft->spin_axis, craft->spin_speed * frame_seconds);
        RS_transformStraighten(&transform);
        craft->transform.velocity.RS_addScaled(tie_fall_gravity, frame_seconds);
        transform.speed = RS_vec3Length(&craft->transform.velocity);

        Vec3 direction;
        distance = transform.speed * frame_seconds;
        VecNormalize(&direction, &craft->transform.velocity);
        if (distance != 0.0f && RS_collideSweepRef(craft->transform.position, direction, distance, 0.0f, 30, &hit, tie_fall_hit_types, 1, 0, 0)) {
            craft->transform.position = hit.position;
            const GroundHit *impact = &hit;
            RS_eventPlayAtObject(*craft, "VFX_tieDestroyCrashed");
            Message message;
            message.RS_setHit(craft->handle, craft->affiliation, craft->handle, 6, 100, &direction, impact);
            message.weapon = WEAPON_ID_WRECK;
            RS_objectSendMessageByHandle(&message, impact->object_handle);
            RS_objectRemove(craft);
            return;
        }
        transform.position.RS_addScaled(transform.velocity, frame_seconds);
        break;
    }
    }
    craft->RS_applyTransform();
}

OBJtieFighter::OBJtieFighter(int type) : OBJtieCraft<OBJcraft>(type), TIEglow(this), TIEtrail(this), FXCraftSurfaceDust(this)
{
}

int OBJtieFighterAI::RS_destroyObject(Message *message)
{
    return RS_destroyed(message) == 0;
}

TIEtrail::TIEtrail(R3Object *object)
{
    this->object = object;
    RS_objectAddCallback(object, this);
}

TIEglow::TIEglow(R3Object *object)
{
    this->object = object;
    RS_objectAddCallback(object, this);
}

void TIEWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &tie_fighter_laser_params, &tie_fighter_shot_params, &tie_fighter_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *TIEWeapons::RS_getWeapon(int index)
{
    return &laser;
}

// An effect event: the wings of a TIE break into pieces.
void RS_tieEventBreakWings(R3Object *object, const EffectPlace *place)
{
    RS_craftBreakWings(static_cast<OBJcraft *>(object));
}

// Shoots a TIE down: it turns away and leaves pieces behind.
template <> void OBJtieCraft<OBJcraft>::RS_startFallTurning(const EffectPlace *place)
{
    ((OBJtieCraft<OBJcraft> *)this)->RS_startFall(TIE_FALL_TURN);
}

// Shoots a TIE down: it drops and leaves pieces behind.
template <> void OBJtieCraft<OBJcraft>::RS_startFallWithDebris(const EffectPlace *place)
{
    ((OBJtieCraft<OBJcraft> *)this)->RS_startFall(TIE_FALL_DROP_DEBRIS);
}

const DustSettings *OBJtieFighter::RS_getDustSettings()
{
    return &tie_fighter_dust_settings;
}

OBJtieFighter *OBJtieFighter::RS_create(int type)
{
    return new OBJtieFighter(type);
}

void OBJtieFighter::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a TIE: what all TIEs have, its weapons, then its sound, except in the hangars.
void OBJtieFighter::RS_init()
{
    OBJtieCraft__RS_init(this);
    node_names = &tie_fighter_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES);

    int level = RS_levelHistoryGet(0, 0);
    if (level < LEVEL_NUMBER_HANGAR_CALAMARI || level > LEVEL_NUMBER_HANGAR_YAVIN)
        RS_setSoundOn(1);
}

void OBJtieFighter::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJtieCraft__RS_free(this);
}

void OBJtieFighter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_tie_laser");
        else
            RS_eventPlayAtPlace(sound_object, "tie_laser");
    }
}

void RS_tieSetEngineEffect(OBJtieFighter *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "tie_engine");
    else
        RS_eventTurnOffAtObject(*object, "tie_engine");
}

int OBJtieFighter::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 200.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 400.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

// A ship without health falls; that of a player is left alone then.
void OBJtieFighter::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else if (RS_objOwnerPlayerIndex(this) < 0)
        RS_tieUpdateFall(this);
}

void OBJtieFighter::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

const char *OBJtieFighter::RS_getBrokenWingModelName(int wing)
{
    if (wing == 0)
        return "TieStandardBrknWing01";
    return "TieStandardBrknWing02";
}

AIfire *AIMOVEtieFighter::RS_getMainWeapon()
{
    return &static_cast<OBJtieFighterAI *>(object)->weapon;
}

OBJtieFighterAI *OBJtieFighterAI::RS_create(int type)
{
    return new OBJtieFighterAI(type);
}

// Sets up a computer-controlled TIE Fighter or TIE Interceptor: the ship itself, its AI and its laser. The version of the other ships is in OBJaWingAI::RS_initFromLevel,
// the TIE Bomber's in OBJtieBomberAI::RS_initFromLevel.
void OBJtieFighterAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    if (!(current_game->flags & TIES_KEEP_SIZE))
        RS_modelInstanceSetCounterScale(model_handle, 6.0f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_objectAddType(this, GRP_CHASE_CAM);
}

// What OBJtieFighter::RS_update does for the ship itself, then its AI.
void OBJtieFighterAI::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else if (RS_objOwnerPlayerIndex(this) < 0)
        RS_tieUpdateFall(this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJtieFighterAI::RS_getMove()
{
    return this;
}

template <class BASE>
OBJtieCraft<BASE>::OBJtieCraft(int type) : BASE(type)
{
    fall_kind = TIE_FALL_NONE;
}

template <class BASE>
OBJtieCraft<BASE>::~OBJtieCraft()
{
}

// Something has destroyed the ship. A player's ship explodes at once. Any other gets the event VFX_tieDestroy if it hardly moves, else VFX_tieKill,
// and nothing can destroy it again.
template <> int OBJtieCraft<OBJcraft>::RS_destroyed(Message *message)
{
    if (RS_objOwnerPlayerIndex(this) >= 0) {
        RS_eventPlayFromHitAtObject(this, message, "VFX_playerCraftXplo");
        RS_eventPlayFromHitAtObject(this, message, "player_craft_small_xplo");
        return 1;
    }

    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    if (transform.speed < 0.5f)
        RS_eventPlayFromHitAtObject(this, message, "VFX_tieDestroy");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_tieKill");
    return is_falling == 0;
}

// Sets up a TIE: the same as for every ship.
template <> void OBJtieCraft<OBJcraft>::RS_init()
{
    OBJcraft::RS_init();
}

// Releases what a TIE holds: the same as for every ship.
template <> void OBJtieCraft<OBJcraft>::RS_free()
{
    OBJcraft::RS_free();
}

// Whether a TIE that is shot down falls; the sound of its engine gets higher then.
template <> int OBJtieCraft<OBJcraft>::RS_isFalling()
{
    return (unsigned char)fall_kind;
}

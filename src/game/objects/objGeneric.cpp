// The classes OBJgeneric, OBJgenericStatic, OBJgenericStaticAnimated, OBJgenericStaticMovie, OBJgenericMoving and more.

class type_info;
#pragma implementation "OBJgeneric"
#pragma implementation "OBJgenericStatic"
#pragma implementation "OBJgenericStaticAnimated"
#pragma implementation "OBJgenericStaticMovie"
#pragma implementation "OBJgenericMoving"
#pragma implementation "OBJgenericStaticInvisible"

#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/image.h"
#include "landscape/water.h"
#include "levels/level.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/generic_object.h"
#include "objects/object.h"
#include "player/player.h"
#include "scripts/script.h"
#include "shading/movie_screen.h"
#include "stdlib.h"
#include "tiles/tile_map.h"

template <> L3Dobject *GenericObject::RS_getLevelData();

template <> AI *GenericObject::RS_getAi();

template <> void GenericObject::RS_resetDamage();

template <> int GenericObject::RS_destroyed(Message *message);

extern const NodeNames generic_static_node_names;

// Where the effects on the water around an ordinary object start.
const Vec3 generic_water_effect_places[2] = {
    VEC3(0.0f, 0.0f, -2.0f),
    VEC3(0.0f, 0.0f, 2.0f),
};

// Its AI learns that it is destroyed: starts the effects and gives it the model of the next stage that it does not reach by damage, or the one called
// "Destroyed". Returns whether it has got one and stays in the level.
int RS_genericObjectShowDestroyedModel(GenericObject *object, Message *message)
{
    object->RS_destroyed(message);

    // BUG (probably): for an OBJgenericMoving this is an L3DgenericMoving, which has its stage_health at another place.
    L3DgenericStatic *l3d_obj = (L3DgenericStatic *)object->RS_getLevelData();
    if (l3d_obj) {
        int stage;
        if (!l3d_obj->stage_health[0])
            stage = 1;
        else if (!l3d_obj->stage_health[1])
            stage = 2;
        else if (!l3d_obj->stage_health[2])
            stage = 3;
        else
            return 0;

        L3Dcommon *common = l3d_obj->RS_getCommon();
        if (common) {
            char name[256];
            char ending[256];
            RS_gsysStrcpy(name, common->vrml);
            sprintf(ending, "DESTROYED%02d", stage);
            RS_gsysStrcat(name, ending);
            if (!RS_modelIsLoaded(name)) {
                RS_gsysStrcpy(name, common->vrml);
                sprintf(ending, "Destroyed");
                RS_gsysStrcat(name, ending);
            }
            if (RS_modelIsLoaded(name)) {
                RS_objectSetModelByName(object, name, 0, 0);
                RS_modelInstanceUpdatePose(object->model_handle);
                return 1;
            }
        }
    }
    return 0;
}

// Updates an object that stays where it is: it turns around its axis, or two parts of its model turn to another object.
template <> void GenericStaticAI::RS_update()
{
    L3DgenericStatic *l3d_obj = (L3DgenericStatic *)this->l3d_obj;

    if (l3d_obj && (l3d_obj->turn_speed != 0.0f || l3d_obj->target_id)) {
        if (!l3d_obj->target_id) {
            RS_transformRotateAxisDeg(&RS_changeTransform(), &y_vector, l3d_obj->turn_speed * frame_seconds);
            RS_transformSetLevel(&transform);
            RS_applyTransform();
        } else {
            int handle;
            if (RS_scriptResolveId(&handle, 1, (u16)l3d_obj->target_id, l3d_obj) == 1) {
                R3Object *target = RS_handleToObject(handle);
                if (target) {
                    Matrix34 matrix;
                    Vec3 place;
                    Mtx43ToMtxScaled(&transform, matrix);
                    RS_mtxInverseNoScale(matrix, matrix);
                    PSMTXMultVec(&place, matrix, &target->transform.position);
                    float distance = RS_sqrt(place.u.values[0] * place.u.values[0] + place.u.values[2] * place.u.values[2]);
                    pitch = atan2(place.u.values[1], distance);
                    if (pitch < 0.0f)
                        pitch += 6.2831855f;
                    heading = atan2(place.u.values[0], place.u.values[2]);
                    if (heading < 0.0f)
                        heading += 6.2831855f;
                    RS_simaSetPart(*this, 0, heading);
                    RS_simaSetPart(*this, 1, pitch);
                    RS_simaUpdateModel(*this);
                }
            }
        }
    }
    RS_aiUpdate(frame_seconds);
}

// Updates an object that can move, and what stands on it. One kind explodes when it runs into something. Another one swims: it
// makes a sound and ripples when it comes up to the water, and always has a wake.
template <> void GenericMovingAI::RS_update()
{
    Vec3 old_position = this->transform.position;
    Transform *transform = &this->transform;
    float old_heading = RS_transformGetHeading(transform);
    L3DgenericMoving *l3d_obj = (L3DgenericMoving *)this->l3d_obj;

    if (l3d_obj->update_script)
        RS_scriptRun(l3d_obj->RS_getAddress(l3d_obj->update_script), 0, l3d_obj, l3d_obj);
    RS_aiUpdate(frame_seconds);
    StandOnBase &base = *this;
    base.RS_carryObjects(&old_position, old_heading, transform);

    if (l3d_obj->kind == GENERIC_MOVING_EXPLODES) {
        BoundingBox box;
        GroundHit hit;
        RS_modelInstanceGetBox(model_handle, &box);
        int hidden_handles[1] = { WObject::handle };
        float length = transform->speed * frame_seconds;
        if (length <= 0.001f)
            length = 0.001f;
        if (RS_collideSweep(&this->transform.position, &transform->rotation[2], length, box.maximum.u.values[0], RAY_OBJECTS | RAY_STARTS_INSIDE, &hit,
                            &generic_moving_hit_type, 1, hidden_handles, 1)) {
            Message message;
            RS_initMessage(message);
            message.shot_handle = -1;
            message.sender_handle = -1;
            message.side = 0;
            message.type = MESSAGE_SELF_DESTRUCT;
            message.damage = 1000000;
            RS_objectSendMessage(&message, this);
            return;
        }
    }

    if (l3d_obj->kind == GENERIC_MOVING_SWIMS) {
        float water_height = RS_landscapeGetWaterHeight();
        if (transform->position.u.values[1] > water_height - 1.0 && old_position.u.values[1] < water_height - 1.0)
            RS_eventPlayAtPlace(transform, "dagobah_fish_diveup");
        if (transform->position.u.values[1] > water_height - 1.4 && old_position.u.values[1] < water_height - 1.4) {
            EffectPlace place;
            Transform ripple;
            place.RS_clear();
            RS_transformReset(&ripple);
            ripple = *transform;
            RS_transformAimAxis(&ripple, &y_vector, 1);
            RS_transformMoveLocal(&ripple, &generic_water_effect_places[1]);
            ripple.position.u.values[1] = water_height;
            place.transform = &ripple;
            RS_fxSpawnWaterRipple(0, &place, &fxparam_dagobah_swamp_creature_ripples);
        }
        if (wake_effect == -1 || !PDLManager::RS_getPtrById(wake_effect)) {
            Transform wake_place;
            RS_transformReset(&wake_place);
            wake_place.position = generic_water_effect_places[0];
            wake_effect = RS_fxSpawnWaterWake(WObject::handle, &wake_place, -1, &fxparam_dagobah_swamp_creature_tail_wake);
        }
    }
}

// Shows the effect of a laser that hits an object. The box around the X-wing in the hangar is too large for that: there it only
// happens where the laser hits the model itself.
template <> void GenericObject::RS_showHit(Message *message)
{
    if (message->type != MESSAGE_LASER_HIT)
        return;

    int is_shown = 1;
    L3Dobject *l3d_obj = RS_getLevelData();
    if (l3d_obj && RS_stringCompareNoCase(l3d_obj->RS_getCommon()->vrml, "xwing_hangar") == 0) {
        is_shown = 0;
        if (message->hit && model_handle) {
            GroundHit hit;
            Matrix34 matrix;
            Mtx43ToMtxScaled(&transform, matrix);
            if (RS_rayHitsModelTriangles(model_handle, matrix, &message->hit->start, &message->hit->direction,
                                         message->hit->length, 0, &hit)) {
                Message new_message = *message;
                new_message.hit = &hit;
                RS_hitPlaySound(&new_message);
                RS_eventPlayFromHitAtObject(this, &new_message, "VFX_genericStaticHit");
            }
        }
    }
    if (is_shown) {
        RS_hitPlaySound(message);
        RS_eventPlayFromHitAtObject(this, message, "VFX_genericStaticHit");
    }
}

// Handles a message for an object: takes the damage, and gives it another model if it has so little health left that it looks more damaged now. Returns its
// health.
template <> int GenericObject::RS_handleMessage(Message *message)
{
    L3Dobject *l3d_obj = RS_getLevelData();
    if (l3d_obj && l3d_obj->object_class == L3D_CLASS_GENERIC_STATIC) {
        int script = ((L3DgenericStatic *)l3d_obj)->hit_script;
        if (script)
            RS_scriptRun(l3d_obj->RS_getAddress(script), 1, l3d_obj, l3d_obj);
    }

    int health;
    if (is_always_destructible || message->type > 6)
        health = RS_getAi()->RS_takeHit(message, 0);
    else {
        health = -1;
        RS_showHit(message);
    }

    if (health && l3d_obj && (l3d_obj->object_class == L3D_CLASS_GENERIC_STATIC || l3d_obj->object_class == L3D_CLASS_GENERIC_MOVING)) {
        int stage;
        if (l3d_obj->object_class == L3D_CLASS_GENERIC_STATIC) {
            L3DgenericStatic *generic = (L3DgenericStatic *)l3d_obj;
            if (health <= generic->stage_health[2])
                stage = 3;
            else if (health <= generic->stage_health[1])
                stage = 2;
            else
                stage = health <= generic->stage_health[0];
        } else {
            L3DgenericMoving *generic = (L3DgenericMoving *)l3d_obj;
            if (health <= generic->stage_health[2])
                stage = 3;
            else if (health <= generic->stage_health[1])
                stage = 2;
            else
                stage = health <= generic->stage_health[0];
        }
        if (damage_stage != stage) {
            damage_stage = stage;
            L3Dcommon *common = l3d_obj->RS_getCommon();
            if (common) {
                char name[256];
                char ending[256];
                RS_gsysStrcpy(name, common->vrml);
                static const char name_of_stage[] = "DESTROYED%02d";
                sprintf(ending, name_of_stage, stage);
                RS_gsysStrcat(name, ending);
                if (!RS_modelIsLoaded(name))
                    return 0;
                RS_objectSetModelByName(this, name, 0, 0);
                RS_modelInstanceUpdatePose(model_handle);
            }
        }
    }
    return health;
}

// Starts the effects of the explosion when an object is destroyed: which ones depends on its model.
template <> int GenericObject::RS_destroyed(Message *message)
{
    if (message && message->type == MESSAGE_FROM_SCRIPT)
        return 1;

    L3Dobject *l3d_obj = RS_getLevelData();
    if (l3d_obj) {
        L3Dcommon *common = l3d_obj->RS_getCommon();
        if (RS_gsysStrncmpNoCase(common->vrml, "grndTatooineBuilding", 20) == 0 || RS_gsysStrncmpNoCase(common->vrml, "fltTatooineBuilding", 19) == 0
            || RS_gsysStrncmpNoCase(common->vrml, "fltTatooineHouse", 16) == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_tatooineBldXplo");
            RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
        } else if (RS_stringCompareNoCase(common->vrml, "fltTatooineToshiStation") == 0
            || RS_stringCompareNoCase(common->vrml, "fltTatooineJabbasPalace") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_tatooineBigBldXplo");
            RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
        } else if (RS_stringCompareNoCase(common->vrml, "fltFondorGenerator") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_fondorGenXplo");
            RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
        } else if (RS_stringCompareNoCase(common->vrml, "fltFondorGeneratorFence") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_fondorGenFenceXplo");
            RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
        } else if (RS_stringCompareNoCase(common->vrml, "grndSpiderCave") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_dagobahSpiderCaveXplo");
            RS_eventPlayFromHitAtObject(this, message, "dagobah_spider_cave_xplo");
        } else if (RS_stringCompareNoCase(common->vrml, "grndSandCrawler") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "training_sandcrawler_xplo");
            RS_eventPlayFromHitAtObject(this, message, "generic_xplo_big");
        } else if (RS_stringCompareNoCase(common->vrml, "fltBakuraGirders") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_bakuraBridgeXplo");
        } else if (RS_stringCompareNoCase(common->vrml, "fltTatooineSandCrawler") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "VFX_sandCrawlerXplo");
            RS_eventPlayFromHitAtObject(this, message, "generic_xplo_big");
        } else if (RS_stringCompareNoCase(common->vrml, "fltBantha") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "training_bantha_xplo");
            RS_eventTurnOffAtObject(*this, "training_bantha_engine");
        } else if (RS_stringCompareNoCase(common->vrml, "grndDeathStarGrate") == 0) {
            RS_eventPlayFromHitAtObject(this, message, "generic_xplo_tiny");
        }
    }
    return 1;
}

// Sets up an object that stays where it is, from the level data, and starts the sounds that belong to its model.
template <> void GenericStaticAI::RS_initFromLevel(L3Dobject *record)
{
    L3DgenericStatic *l3d_obj = static_cast<L3DgenericStatic *>(record);

    RS_resetDamage();
    if (l3d_obj->target_id)
        node_names = &generic_static_node_names;

    int kind = l3d_obj->kind;
    int flags = AI_SETS_ALL;
    if (!l3d_obj->has_impostor)
        flags = AI_SETS_ALL | AI_MODEL_NO_EXTRA;
    AI &ai = *this;
    RS_objectInitHealth(&ai, l3d_obj, flags, 0);
    is_always_destructible = l3d_obj->is_always_destructible;
    heading = 0.0f;
    pitch = 0.0f;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    if (l3d_obj->is_walkable)
        RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    if (!l3d_obj->has_shadow || kind != GENERIC_STATIC_UNK_6 || transform.position.u.values[1] < -1500.0f) {
        if (l3d_obj->has_shadow)
            RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
        if (l3d_obj->shades_itself) {
            RS_objectClearDrawFlags(this, SHADOW_ONLY_ON_GROUND, 0);
            RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
        }
    }
    if (l3d_obj->sinks)
        RS_objectAddDrawFlags(this, 0, DRAW_SINKS);
    if (kind == GENERIC_STATIC_UNK_5) {
        RS_modelInstanceSetCounterScale(model_handle, 50.0f);
        RS_objectAddDrawFlags(this, 0, DRAW_FADES);
    }

    const char *model_name = l3d_obj->model_name;
    if (RS_stringCompareNoCase(model_name, "grndHomesteadVaporators") == 0 || RS_stringCompareNoCase(model_name, "grndMoistureVaporator") == 0)
        RS_eventTurnOnAtObject(*this, "generic_character_generator");
    if (RS_stringCompareNoCase(model_name, "grndSandCrawler") == 0 || RS_stringCompareNoCase(model_name, "fltTatooineSandCrawler") == 0)
        RS_eventTurnOnAtObject(*this, "training_sandcrawler_engine");
    if (RS_stringCompareNoCase(model_name, "fltWaterTub") == 0)
        RS_eventTurnOnAtObject(*this, "omega4_waterfall_ext");
    if (RS_stringCompareNoCase(model_name, "fltHothGenerator") == 0 || RS_stringCompareNoCase(model_name, "fltFondorGenerator") == 0)
        RS_eventTurnOnAtObject(*this, "hoth_generator_hum");
    if (RS_stringCompareNoCase(model_name, "fltBantha") == 0)
        RS_eventTurnOnAtObject(*this, "training_bantha_engine");
}

// Shows that something has hit an object that stays where it is. One that counts as a part of the landscape passes the hit on to the level, as if it had hit
// the landscape.
template <> void GenericStaticAI::RS_showHit(Message *message)
{
    if (((L3DgenericStatic *)l3d_obj)->kind == GENERIC_STATIC_LANDSCAPE && message && message->hit) {
        GroundHit hit;
        Message new_message;
        RS_initMessage(new_message);
        const GroundHit *old_hit = message->hit;
        hit.RS_setPlace(old_hit->position, old_hit->normal_2, old_hit->fraction, old_hit->distance, 4, 1, hit_source.landscape_handle);
        new_message = *message;
        new_message.hit = &hit;
        current_level->RS_playHitEffects(&new_message);
    } else
        GenericObject::RS_showHit(message);
}

// Sets up an object with an animated model, from the level data. The animation is called like the model, with "_Anim_an" behind it.
template <> void GenericStaticAnimatedAI::RS_initFromLevel(L3Dobject *record)
{
    L3DgenericAnimated *l3d_obj = static_cast<L3DgenericAnimated *>(record);
    char name[256];
    AnimRange range;

    RS_resetDamage();
    AI &ai = *this;
    RS_objectInitHealth(&ai, l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    if (l3d_obj->unk_6c)
        RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    else
        RS_objectAddDrawFlags(this, 0, 0);
    if (l3d_obj->unk_70) {
        RS_objectClearDrawFlags(this, SHADOW_ONLY_ON_GROUND, 0);
        RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    }

    sprintf(name, "%s_Anim_an", RS_modelInstanceGetName(model_handle));
    animation = (AnimClip *)RS_textureFind(name, 0);
    animation = ((AnimationFile *)animation)->RS_getClip();
    RS_modelInstancePrepareClip(model_handle, animation, &range);
    RS_modelInstanceStartClip(model_handle, &range, 0);
    frame = range.first_frame;
    last_frame = range.last_frame;
    if (l3d_obj->is_looping)
        play_state = GENERIC_ANIMATION_PLAYS;
    else
        play_state = GENERIC_ANIMATION_WAITS;
    RS_modelInstanceSetTrackFrame(model_handle, 0, frame);
    RS_modelInstanceUpdatePose(model_handle);

    const char *model_name = l3d_obj->model_name;
    if (RS_gsysStrncmp(model_name, "grndwaterhwygen", 15) == 0)
        RS_eventTurnOnAtObject(*this, "generic_character_generator");
    if (RS_stringCompareNoCase(model_name, "grndWaterHwySquid") == 0)
        RS_eventTurnOnAtObject(*this, "super_laser_reactor");
}

// Sets up an object that can move, from the level data, and starts the sounds that belong to its model.
template <> void GenericMovingAI::RS_initFromLevel(L3Dobject *record)
{
    L3DgenericMoving *l3d_obj = static_cast<L3DgenericMoving *>(record);

    wake_effect = -1;
    RS_resetDamage();
    AIMOVE &move = *this;
    RS_aiMoveInit(&move, l3d_obj, AI_SETS_ALL, 0);
    is_always_destructible = l3d_obj->is_always_destructible;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    if (l3d_obj->is_walkable)
        RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    if (l3d_obj->has_shadow) {
        RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
        if (l3d_obj->shades_itself) {
            RS_objectClearDrawFlags(this, SHADOW_ONLY_ON_GROUND, 0);
            RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
        }
    }

    const char *model_name = l3d_obj->model_name;
    if (RS_stringCompareNoCase(model_name, "grndWaterContainer") == 0 || RS_stringCompareNoCase(model_name, "grndWaterHangingDrum") == 0)
        RS_eventTurnOnAtObject(*this, "generic_character_generator");
    if (RS_stringCompareNoCase(model_name, "grndWaterCRSquid_Small") == 0 || RS_stringCompareNoCase(model_name, "grndWaterCRSquid_Medium") == 0
        || RS_stringCompareNoCase(model_name, "grndWaterCRSquid_Large") == 0)
        RS_eventTurnOnAtObject(*this, "super_laser_reactor");
    if (RS_stringCompareNoCase(model_name, "DagobahRocks1") == 0)
        RS_eventTurnOnAtObject(*this, "dagobah_stone_flying");
    if (RS_stringCompareNoCase(model_name, "grndBantha") == 0)
        RS_eventTurnOnAtObject(*this, "training_bantha_engine");
    if (RS_stringCompareNoCase(model_name, "grndr5") == 0 || RS_stringCompareNoCase(model_name, "grndr4") == 0
        || RS_stringCompareNoCase(model_name, "grndr2d2") == 0) {
        RS_eventTurnOnAtObject(*this, "rx_droid_engine");
        RS_eventTurnOnAtObject(*this, "rx_droid_moving");
    }
}

// Starts the effects of the explosion when an object that can move is destroyed: which ones depends on its model.
template <> int GenericMovingAI::RS_destroyed(Message *message)
{
    const char *model_name = ((L3DgenericMoving *)l3d_obj)->model_name;

    if (RS_stringCompareNoCase(model_name, "grndWaterContainer") == 0) {
        RS_eventPlayFromHitAtObject(this, message, "VFX_omega4xplocontainerXplo");
        RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
    } else if (RS_stringCompareNoCase(model_name, "grndr5") == 0 || RS_stringCompareNoCase(model_name, "grndr4") == 0
        || RS_stringCompareNoCase(model_name, "grndr2d2") == 0) {
        RS_eventPlayFromHitAtObject(this, message, "VFX_droidXplo");
        RS_eventPlayFromHitAtObject(this, message, "rx_droid_xplo");
    } else if (RS_gsysStrncmpNoCase(model_name, "grndwatercrsquid_", 17) == 0) {
        const char *size = &model_name[17];
        if (RS_stringCompareNoCase(size, "small") == 0)
            RS_eventPlayFromHitAtObject(this, message, "VFX_omega4turbineSXplo");
        else if (RS_stringCompareNoCase(size, "medium") == 0)
            RS_eventPlayFromHitAtObject(this, message, "VFX_omega4turbineMXplo");
        else if (RS_stringCompareNoCase(size, "large") == 0)
            RS_eventPlayFromHitAtObject(this, message, "VFX_omega4turbineLXplo");
        RS_eventPlayAtObject(*this, "generic_big_xplo");
    }
    return 1;
}

template <> void GenericObject::RS_resetDamage()
{
    is_always_destructible = 0;
    damage_stage = 0;
}

template <> void GenericObject::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// The AI of a generic object: the common class has none. OBJgenericStatic::RS_getAi is for those that have one.
template <> AI *GenericObject::RS_getAi()
{
    return 0;
}

template <> GenericStaticAI *GenericStaticAI::RS_create(int type)
{
    return new GenericStaticAI(type);
}

template <> AI *GenericStaticAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

// A generic object is destroyed: it gets the next model of the damaged ones, or goes away.
template <> int GenericStaticAI::RS_destroyObject(Message *message)
{
    return RS_genericObjectShowDestroyedModel(this, message);
}

template <> GenericStaticAnimatedAI *GenericStaticAnimatedAI::RS_create(int type)
{
    return new GenericStaticAnimatedAI(type);
}

// Updates an object with an animated model: lets its animation go on, 24 frames per second if the level data has no other speed.
template <> void GenericStaticAnimatedAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    if (play_state == GENERIC_ANIMATION_PLAYS) {
        L3DgenericAnimated *l3d_obj = (L3DgenericAnimated *)this->l3d_obj;
        float speed = l3d_obj->speed * 24.0f;
        frame += frame_seconds * speed;
        if (frame >= last_frame) {
            if (l3d_obj->is_looping)
                frame -= last_frame;
            else {
                play_state = GENERIC_ANIMATION_DONE;
                frame = last_frame;
            }
        }
        RS_modelInstanceSetTrackFrame(model_handle, 0, frame);
        RS_modelInstanceUpdatePose(model_handle);
    }
}

// Starts the animation of an object (RS_userEvent, from a script), with the sound of falling rocks where it belongs to the model.
template <> void GenericStaticAnimatedAI::RS_userEvent(unsigned int, int, float)
{
    if (play_state == GENERIC_ANIMATION_WAITS) {
        play_state = GENERIC_ANIMATION_PLAYS;
        const char *model_name = ((L3DgenericAnimated *)l3d_obj)->model_name;
        if (RS_stringCompareNoCase(model_name, "grndHothCutHall_Rubble") == 0 || RS_stringCompareNoCase(model_name, "grndHothHallIceBlocks") == 0
            || RS_stringCompareNoCase(model_name, "grndHothRoundCave") == 0)
            RS_eventPlayAtObject(*this, "hoth_rocks_falling");
        if (RS_gsysStrncmp(model_name, "grndendorbunkerdebris", 21) == 0)
            RS_eventPlayAtObject(*this, "endor_int_rocks_falling");
    }
}

template <> AI *GenericStaticAnimatedAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

// Makes a generic object with a movie on its model.
template <> GenericStaticMovieAI *GenericStaticMovieAI::RS_create(int type)
{
    GenericStaticMovieAI *object = new GenericStaticMovieAI(type);
    if (object) {
        object->has_movie = 0;
        return object;
    }
    return 0;
}

// Updates a generic object with a movie: only its AI.
template <> void GenericStaticMovieAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

template <> AI *GenericStaticMovieAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

// Opens or closes the movie on the model of an object (RS_userEvent, from a script). The name of the movie is always the same.
template <> void GenericStaticMovieAI::RS_userEvent(unsigned int event, int is_on, float)
{
    if (event == 0) {
        if (is_on) {
            RS_movieShadersStartMovie("/Rogue3/LightsaberFight.movie", 17);
            has_movie = 1;
        } else if (has_movie) {
            RS_movieShadersStopMovie();
            has_movie = 0;
        }
    }
}

template <> GenericStaticInvisibleAI *GenericStaticInvisibleAI::RS_create(int type)
{
    return new GenericStaticInvisibleAI(type);
}

// Updates a generic object that cannot be seen: only its AI.
template <> void GenericStaticInvisibleAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

template <> AI *GenericStaticInvisibleAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> GenericMovingAI *GenericMovingAI::RS_create(int type)
{
    return new GenericMovingAI(type);
}

template <> AI *GenericMovingAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

// Its level data, or 0.
template <> L3Dobject *GenericObject::RS_getLevelData()
{
    return 0;
}

template <class BASE, class AI_PART>
OBJgenericStatic<BASE, AI_PART>::OBJgenericStatic(int type) : BASE(type), AI_PART(this), SIMAhandler(this)
{
}

template <> L3Dobject *GenericStaticAI::RS_getLevelData()
{
    return l3d_obj;
}

template <class BASE, class AI_PART>
OBJgenericStaticAnimated<BASE, AI_PART>::OBJgenericStaticAnimated(int type) : BASE(type), AI_PART(this)
{
}

// Draws an object with an animated model, unless it is hidden until its animation begins.
template <> void GenericStaticAnimatedAI::RS_draw(int mode)
{
    L3DgenericAnimated *l3d_obj = (L3DgenericAnimated *)this->l3d_obj;

    if (play_state != GENERIC_ANIMATION_WAITS || !l3d_obj->is_hidden_first)
        RS_objectDrawModel(*this, mode, model_handle);
}

template <class BASE, class AI_PART>
OBJgenericStaticMovie<BASE, AI_PART>::OBJgenericStaticMovie(int type) : BASE(type), AI_PART(this)
{
}

// Removes an object with a movie on its model: closes the movie, releases the model and deletes it.
template <> void GenericStaticMovieAI::RS_delete()
{
    if (has_movie)
        RS_movieShadersStopMovie();
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up an object with a movie on its model, from the level data.
template <> void GenericStaticMovieAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_resetDamage();
    AI &ai = *this;
    RS_objectInitHealth(&ai, l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddDrawFlags(this, 0, 0);
    RS_modelInstanceSetFlags(model_handle, 0x80400000);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

template <class BASE, class AI_PART>
OBJgenericStaticInvisible<BASE, AI_PART>::OBJgenericStaticInvisible(int type) : BASE(type), AI_PART(this)
{
}

// Sets up an object that cannot be seen, from the level data. Only collisions find it.
template <> void GenericStaticInvisibleAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_resetDamage();
    AI &ai = *this;
    RS_objectInitHealth(&ai, l3d_obj, AI_SETS_ALL | AI_MODEL_MINI, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    if (RS_objectHasType(this, GRP_DRAW_IN_TGT_COMP))
        RS_objectRemoveType(this, GRP_DRAW_IN_TGT_COMP);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

template <> void GenericStaticInvisibleAI::RS_showHit(Message *)
{
}

template <> int GenericStaticInvisibleAI::RS_destroyed(Message *)
{
    return 1;
}

template <class BASE, class AI_PART>
OBJgenericMoving<BASE, AI_PART>::OBJgenericMoving(int type) : BASE(type), AI_PART(this)
{
}

// Removes an object that can move: ends its wake on the water, releases its model and deletes it.
template <> void GenericMovingAI::RS_delete()
{
    PDLManager::RS_remove(wake_effect);
    wake_effect = -1;
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Shows that something has hit an object that can move. A turbine has an effect of its own.
template <> void GenericMovingAI::RS_showHit(Message *message)
{
    if (((L3DgenericMoving *)l3d_obj)->kind == GENERIC_MOVING_TURBINE) {
        RS_hitPlaySound(message);
        RS_eventPlayFromHitAtObject(this, message, "VFX_omega4turbineHit");
    } else
        GenericObject::RS_showHit(message);
}

// An object that can move is destroyed: one that explodes does damage around it. The rest is as for the other generic objects.
template <> int GenericMovingAI::RS_destroyObject(Message *message)
{
    L3DgenericMoving *l3d_obj = (L3DgenericMoving *)this->l3d_obj;

    if (l3d_obj->kind == GENERIC_MOVING_EXPLODES)
        RS_damageArea(&transform.position, l3d_obj->explosion_radius, l3d_obj->explosion_height, l3d_obj->explosion_damage,
            l3d_obj->explosion_hits_players ? 1 : 0, l3d_obj->explosion_is_less_far_away ? 1 : 0, WObject::handle, 0, -1);
    return RS_genericObjectShowDestroyedModel(this, message);
}

template <> L3Dobject *GenericMovingAI::RS_getLevelData()
{
    return l3d_obj;
}

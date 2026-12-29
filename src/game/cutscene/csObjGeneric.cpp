// The classes CS_OBJcharacterType, CS_OBJcharacterType2, CS_OBJcharacterType1, OBJcsGeneric, CS_OBJstarDestroyer and more.

class type_info;
#pragma implementation "CS_OBJcharacterType"
#pragma implementation "CS_OBJcharacterType2"
#pragma implementation "CS_OBJcharacterType1"
#pragma implementation "OBJcsGeneric"
#pragma implementation "CS_OBJstarDestroyer"
#pragma implementation "CS_OBJimperialEscortCarrier"
#pragma implementation "CS_OBJaPC"
#pragma implementation "CS_OBJdarthVadarCharacter"
#pragma implementation "CS_OBJleiaSlaveCharacterIK"
#pragma implementation "CS_Hangar"
#pragma implementation "CS_OBJaTAT"
#pragma implementation "CS_OBJhothGenerator"
#pragma implementation "OBJBlokeCutsceneMixin"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "OBJsarkliCharacterIK"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJstormTrooperCharacter"
#pragma implementation "OBJstormCommandoCharacter"
#pragma implementation "OBJrebelAssaultTrooperCharacter"
#pragma implementation "OBJleiaCharacterIK"
#pragma implementation "OBJleiaSlaveCharacterIK"
#pragma implementation "OBJhanCharacterIK"

// The namespace csObjGeneric of the headers has no name in this file.
// The unnamed namespace is that of d:/Projects/gc/Rogue3/prog/src/cutscene/csObjGeneric.cpp 4Mcaaa
#define csObjGeneric // no name

#include "audio/atmosphere.h"
#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "cutscene/cutscene_craft.h"
#include "cutscene/cutscene_create.h"
#include "cutscene/cutscene_object.h"
#include "globals.h"
#include "graphics/image.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/door.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "scripts/script.h"
#include "vehicles/escort_carrier_guns.h"
#include "vehicles/hangar_craft.h"
#include "vehicles/speeder_bike.h"
#include "vehicles/star_destroyer.h"
#include "weapons/weapon.h"

extern const char *cutscene_soldier_model_names[2]; // for each BUNDLE_...

extern "C" {

void RS_csStarDestroyerInit(CS_OBJstarDestroyer *ship);

}

// Makes an object of the level for a cutscene, at the start of the world. Returns its handle, or -1.
//
// l3d_handle: of what it is made from. If there is none, its lower half is the class of the object.
int RS_csCreateLevelObject(unsigned int l3d_handle)
{
    L3Dobject *l3d_object = RS_l3dObjectFromHandle(l3d_handle);

    if (l3d_object || (l3d_object = RS_l3dAddOfClass(l3d_handle & 0xffff, 0))) {
        ((L3DcommonObject *)l3d_object)->common.flags |= L3D_COMMON_NOT_MARKED;
        l3d_object->position.RS_clear();
        l3d_object->angles.RS_clear();
        return RS_objectCreateFromRecord(l3d_object);
    }
    return -1;
}

// Makes several objects of the level for a cutscene, all from the same record and at the start of the world.
//
// handles: gets the handles of the objects, -1 without a record. l3d_handle: of the record.
void RS_csCreateLevelObjects(int *handles, unsigned int l3d_handle, int count)
{
    L3Dobject *l3d_object = RS_l3dFromHandle(l3d_handle);

    if (l3d_object) {
        L3Dcommon *common = l3d_object->RS_getCommon();

        if (common)
            common->flags |= L3D_COMMON_NOT_MARKED;
        for (int i = 0; i < count; i++) {
            l3d_object->position.RS_clear();
            l3d_object->angles.RS_clear();
            handles[i] = RS_objectCreateFromRecord(l3d_object);
        }
    } else {
        for (int i = 0; i < count; i++)
            handles[i] = -1;
    }
}

// Constructor of an object in a cutscene.
OBJcsGeneric::OBJcsGeneric(int type) : R3Object(type)
{
    animation_mode = CS_ANIMATION_NONE;
    loop_count = 0;
    animation_speed = 1.0f;
    start_frame = 1.0f;
    unk_174 = 1.0f;
    unk_178 = 0;
    has_impostor = 0;
    stays_on_ground = 0;
    is_level_object = 0;
    was_hidden = 0;
    speed_count = 0;
    has_engine = 0;
    engine_flags = 0;
    other_handle = -1;
    spark_handle = -1;
    RS_transformReset(&RS_changeTransform());
    last_position.RS_clear();
    for (unsigned int i = 0; i < 6; i++)
        last_speeds[i] = 0.0f;
    speed_count = 0;
    RS_memSet(&range, 0, sizeof(range));
}

// An object of a cutscene gets its model: that of another object, which it stands for, or one of its own.
static inline void RS_setModel(OBJcsGeneric *actor, const CSObjectInfo *info)
{
    if (fn_8003D4C8(info->type_name, "default") != 0) {
        actor->flags |= OBJECT_LOCKED;

        R3Object *object = 0;

        if (fn_8003D4C8(info->type_name, "xwing") == 0) {
            object = RS_createXwing(info);
        } else if (fn_8003D4C8(info->type_name, "xwing_hangar") == 0) {
            object = RS_createXwingHangar(info);
        } else if (fn_8003D4C8(info->type_name, "ywing") == 0) {
            object = RS_createYwing(info);
        } else if (fn_8003D4C8(info->type_name, "ywing_hangar") == 0) {
            object = RS_createYwingHangar(info);
        } else if (fn_8003D4C8(info->type_name, "awing") == 0) {
            object = RS_createAwing(info);
        } else if (fn_8003D4C8(info->type_name, "bwing") == 0) {
            object = RS_createBwing(info);
        } else if (fn_8003D4C8(info->type_name, "cloudcar") == 0) {
            object = RS_createCloudCar(info);
        } else if (fn_8003D4C8(info->type_name, "jsf") == 0) {
            object = RS_createJsf(info);
        } else if (fn_8003D4C8(info->type_name, "nsf") == 0) {
            object = RS_createNsf(info);
        } else if (fn_8003D4C8(info->type_name, "t16") == 0) {
            object = RS_createT16(info);
        } else if (fn_8003D4C8(info->type_name, "speeder") == 0) {
            object = RS_createSpeeder(info);
        } else if (fn_8003D4C8(info->type_name, "slave1") == 0) {
            object = RS_createSlave1(info);
        } else if (fn_8003D4C8(info->type_name, "falcon") == 0) {
            object = RS_createFalcon(info);
        } else if (fn_8003D4C8(info->type_name, "tiestandard") == 0) {
            object = RS_createTieStandard(info);
        } else if (fn_8003D4C8(info->type_name, "tiebomber") == 0) {
            object = RS_createTieBomber(info);
        } else if (fn_8003D4C8(info->type_name, "tieinterceptor") == 0) {
            object = RS_createTieInterceptor(info);
        } else if (fn_8003D4C8(info->type_name, "tiehunter") == 0) {
            object = RS_createTieHunter(info);
        } else if (fn_8003D4C8(info->type_name, "tievader") == 0) {
            object = RS_createTieVader(info);
        } else if (fn_8003D4C8(info->type_name, "atat") == 0) {
            object = RS_createAtat(info);
        } else if (fn_8003D4C8(info->type_name, "atst") == 0) {
            object = RS_createAtst(info);
        } else if (fn_8003D4C8(info->type_name, "atpt") == 0) {
            object = RS_createAtpt(info);
        } else if (fn_8003D4C8(info->type_name, "speederbike") == 0) {
            object = RS_createSpeederBike(info);
        } else if (fn_8003D4C8(info->type_name, "swoopbike") == 0) {
            object = RS_createSwoopBike(info);
        } else if (fn_8003D4C8(info->type_name, "landspeeder") == 0) {
            object = RS_createLandSpeeder(info);
        } else if (fn_8003D4C8(info->type_name, "rebcruiser") == 0) {
            object = RS_createRebCruiser(info);
        } else if (fn_8003D4C8(info->type_name, "rebtransport") == 0) {
            object = RS_createRebTransport(info);
        } else if (fn_8003D4C8(info->type_name, "rebcalamcrsr") == 0) {
            object = RS_createRebCalamCruiser(info);
        } else if (fn_8003D4C8(info->type_name, "rebcalamhq") == 0) {
            object = RS_createRebCalamHq(info);
        } else if (fn_8003D4C8(info->type_name, "republicgunship") == 0) {
            object = RS_createRepublicGunship(info);
        } else if (fn_8003D4C8(info->type_name, "implandingship") == 0) {
            object = RS_createImpLandingShip(info);
        } else if (fn_8003D4C8(info->type_name, "implndship") == 0) {
            object = RS_createImpLandingShip(info);
        } else if (fn_8003D4C8(info->type_name, "imploaderatst") == 0) {
            object = RS_createImpLoaderAtst(info);
        } else if (fn_8003D4C8(info->type_name, "rebblockaderunner") == 0) {
            object = RS_createRebBlockadeRunner(info);
        } else if (fn_8003D4C8(info->type_name, "impshuttle") == 0) {
            object = RS_createImpShuttle(info);
        } else if (fn_8003D4C8(info->type_name, "imploader") == 0) {
            object = RS_createImpLoader(info);
        } else if (fn_8003D4C8(info->type_name, "imploaderatstbox") == 0) {
            object = RS_createImpLoaderAtstBox(info);
        } else if (fn_8003D4C8(info->type_name, "impescortcarrier") == 0) {
            object = RS_csCreateImperialEscortCarrier(info);
        } else if (fn_8003D4C8(info->type_name, "impapc") == 0) {
            object = RS_createImpApc(info);
        } else if (fn_8003D4C8(info->type_name, "imptanker") == 0) {
            object = RS_createImpTanker(info);
        } else if (fn_8003D4C8(info->type_name, "impsubmarine") == 0) {
            object = RS_createImpSubmarine(info);
        } else if (fn_8003D4C8(info->type_name, "impsdall") == 0) {
            object = RS_createStarDestroyer(info);
        } else if (fn_8003D4C8(info->type_name, "tauntaun") == 0) {
            object = RS_createTauntaun(info);
        } else if (fn_8003D4C8(info->type_name, "hothioncannon") == 0) {
            object = RS_createHothIonCannon(info);
        } else if (fn_8003D4C8(info->type_name, "hothobservation") == 0) {
            object = RS_createHothObservation(info);
        } else if (RS_stringCompareNoCase(info->type_name, "hothgenerator") == 0) {
            object = RS_createHothGenerator(info);
        } else if (fn_8003D4C8(info->type_name, "door") == 0) {
            OBJdoor *door = OBJdoor::RS_create(GRP_AI);

            RS_transformReset(&door->RS_changeTransform());
            door->RS_applyTransform();
            door->RS_initDoor(info->model_name, 0);
            object = door;
        } else if (fn_8003D4C8(info->type_name, "bakuramsltower") == 0) {
            object = RS_createBakuraMissileTower(info);
        } else if (RS_stringCompareNoCase(info->type_name, "characterlukeik") == 0) {
            object = RS_createLukeIk(info);
        } else if (RS_stringCompareNoCase(info->type_name, "charactersarkliik") == 0) {
            object = RS_createSarkliIk(info);
        } else if (RS_stringCompareNoCase(info->type_name, "hanik") == 0) {
            object = RS_createHanIk(info);
        } else if (RS_stringCompareNoCase(info->type_name, "characterstormtrooper") == 0) {
            object = RS_createStormtrooper(info);
        } else if (RS_stringCompareNoCase(info->type_name, "characterstormcommando") == 0) {
            object = RS_createStormCommando(info);
        } else if (RS_stringCompareNoCase(info->type_name, "grndrtcmndo") == 0) {
            object = RS_createGroundRebelCommando(info);
        } else if (RS_stringCompareNoCase(info->type_name, "grndrebelhoth") == 0) {
            object = RS_createGroundRebelHoth(info);
        } else if (RS_stringCompareNoCase(info->type_name, "gfxRebelAssault") == 0) {
            object = RS_createGfxRebelAssault(info);
        } else if (RS_stringCompareNoCase(info->type_name, "slaveLeia") == 0) {
            object = RS_createSlaveLeia(info);
        } else if (RS_stringCompareNoCase(info->type_name, "darthvader") == 0) {
            object = RS_createDarthVader(info);
        }
        actor->flags &= ~OBJECT_LOCKED;
        if (object) {
            if (!object->model_handle && !dynamic_cast<OBJbloke *>(object)) {
                RS_objectSetModelByName(object, info->model_name, 0, 0);
                object->tree_item = RS_collideAddObject(object);
                RS_objectFindRooms(object);
            }
            RS_objectAddType(object, GRP_DRAW_IN_TGT_COMP);
            RS_objectAddType(object, GRP_DESTRUCTIBLE);
            if (fn_8003D4C8(info->type_name, "atat") == 0)
                RS_objectAddType(object, GRP_AI_TOWCABLE);
            RS_objectAddDrawFlags(actor, RS_objectHasDrawFlags(object, DRAW_SHADOW) && !RS_objectHasShadowFlags(object,
                SHADOW_ONLY_ON_GROUND) ? SHADOW_ON : 0, 0);
            RS_csObjectStopEngines(actor, object);

            SIMAhandler *animation = dynamic_cast<SIMAhandler *>(object);

            if (animation && !dynamic_cast<OBJdoor *>(object))
                RS_simaSetEnabled(*animation, 0);
            if (CS_OBJdarthVadarCharacter *vader = dynamic_cast<CS_OBJdarthVadarCharacter *>(object))
                vader->RS_createCape();
            else if (CS_OBJleiaSlaveCharacterIK *leia = dynamic_cast<CS_OBJleiaSlaveCharacterIK *>(object))
                leia->RS_createCape();
            actor->model_handle = object->model_handle;
            actor->other_handle = object->handle;
            return;
        }
    }
    if (RS_objectSetModelByName(actor, info->model_name, 0, 0)) {
        actor->has_impostor = 1;
        RS_objectAddType(actor, GRP_PRE_RENDER);
        RS_objectAddType(actor, GRP_DRAW_IN_TGT_COMP);
        if (RS_stringCompareNoCase(info->type_name, "yavintemple") == 0)
            RS_objectAddDrawFlags(actor, 0, DRAW_SINKS);
        else
            RS_objectAddDrawFlags(actor, SHADOW_ON, 0);
    }
}

// Sets an object of a cutscene up. It gets a model of its own, or it stands for another object: a new one of a kind that the game knows, such as an
// X-wing, or one that is in the level already.
void RS_csObjectInit(OBJcsGeneric *actor, const CSObjectInfo *info, float *first_frame, float *last_frame)
{
    if (info->l3d_name && *info->l3d_name) {
        L3Dobject *l3d_object = RS_l3dFindByName(info->l3d_name);

        if (l3d_object) {
            RecordObjectIterator iterator;
            int handle = RS_recordObjectIterFirst(l3d_object, &iterator);
            R3Object *object;

            if (handle != -1 && (object = RS_handleToObject(handle)) != 0) {
                actor->is_level_object = 1;
                object->RS_setHidden(1, 1);
                actor->was_hidden = object->RS_isHidden();
                if (actor->was_hidden)
                    object->RS_hide(0);
                actor->model_handle = object->model_handle;
                actor->other_handle = handle;
                RS_csObjectStopEngines(actor, object);
            } else {
                actor->is_level_object = 0;
            }
        } else {
            actor->is_level_object = 0;
        }
    }

    if (!actor->is_level_object) {
        if (fn_8003D4C8(info->model_name, "<unknown>") == 0)
            return;

        RS_setModel(actor, info);
    }

    if (actor->model_handle) {
        if (info->has_parts || info->animation_name) {
            char name[256];

            if (info->animation_name)
                RS_gsysStrcpy(name, info->animation_name);
            else
                RS_gsysStrcpy(name, info->model_name);
            RS_gsysStrcat(name, "_an");

            AnimClip *clip = (AnimClip *)RS_textureFind(name, 0);

            if (clip) {
                if (info->animation_name)
                    clip = ((CSAnimationFile *)clip)->RS_getClip();
                RS_modelInstancePrepareClip(actor->model_handle, clip, &actor->range);
                RS_modelInstanceStartClip(actor->model_handle, &actor->range, 0);
                *first_frame = actor->range.first_frame;
                *last_frame = actor->range.last_frame;
                if (info->animation_name) {
                    actor->loop_count = info->loop_count;
                    actor->animation_speed = info->speed;
                    actor->start_frame = info->start * 24.0f;
                    actor->animation_mode = CS_ANIMATION_PLAYS;
                } else {
                    actor->animation_mode = CS_ANIMATION_STILL;
                }
            } else {
                actor->animation_mode = CS_ANIMATION_NONE;
                *first_frame = 0.0f;
                *last_frame = 0.0f;
            }
        }
        RS_objectAddType(actor, GRP_CUTSCENE_CHILD_OBJ);
        actor->RS_applyTransform();
        if (actor->other_handle == -1) {
            actor->tree_item = RS_collideAddObject(actor);
            RS_objectFindRooms(actor);
        }
    }
}

// The smaller one of two numbers.
static inline float RS_getLesser(float a, float b)
{
    return a > b ? b : a;
}

static inline void RS_raiseTo(float &value, float lowest)
{
    if (value < lowest)
        value = lowest;
}

// Updates an object of a cutscene, which has moved it already: its speed, its animation and the object that it stands for.
void RS_csObjectUpdate(OBJcsGeneric *object)
{
    Transform &transform = object->RS_changeTransform();

    if (frame_seconds > 0.000001f) {
        Vec3 velocity;
        float speed;

        velocity.RS_setScaledDifference(transform.position, object->last_position, 1.0f / frame_seconds);
        speed = RS_vec3Length(&velocity);

        object->last_speeds[object->speed_count % 6] = speed;
        object->speed_count++;

        float average_speed = object->RS_getAverageSpeed(object->speed_count > 6 ? 6 : object->speed_count);

        if (speed > 0.000001f) {
            transform.speed = average_speed;
            transform.velocity.RS_setScaled(velocity, average_speed / speed);
        } else {
            transform.speed = 0.0f;
            transform.velocity.RS_clear();
        }
    }
    object->last_position = transform.position;
    if (object->stays_on_ground) {
        float height;

        if (RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &height, 0))
            transform.position.u.values[1] = height;
    }
    object->RS_applyTransform();

    if (object->animation_mode != CS_ANIMATION_NONE) {
        if (object->animation_mode == CS_ANIMATION_STILL) {
            RS_modelInstanceSetTrackFrame(object->model_handle, 0, 0.0f);
        } else {
            float frame = RS_csServicesGetTime(&current_game->cutscenes) * object->animation_speed - object->start_frame;

            RS_raiseTo(frame, RS_getLesser(object->range.first_frame, 0.0f));
            if (frame >= object->range.first_frame && object->loop_count) {
                float length = object->range.last_frame - object->range.first_frame;

                if (length > 0.0f && (unsigned int)((frame - object->range.first_frame) / length) < object->loop_count)
                    frame = object->range.first_frame
                        + RS_remainder(frame - object->range.first_frame, object->range.last_frame - object->range.first_frame);
            }
            RS_modelInstanceSetTrackFrame(object->model_handle, 0, frame);
        }
        RS_modelInstanceUpdatePose(object->model_handle);
    }

    if (object->other_handle != -1) {
        R3Object *other = RS_handleToObject(object->other_handle);

        if (other) {
            other->RS_changeTransform() = object->transform;
            other->RS_applyTransform();
            if (!object->is_level_object) {
                other->RS_update();
                other->RS_updateEffects();
            }
        } else {
            object->model_handle = 0;
            object->other_handle = -1;
            RS_objectRemove(object);
        }
    }
}

// An event of a cutscene for one of its objects. The object of the level that it stands for gets the events that are not handled here.
//
// result: gets 1 if something was done with the event. Returns a CS_EVENT_..., see CSObjServices.
int RS_objCsGenericEventHandler(OBJcsGeneric *object, const CSEventMessage *event, int *result)
{
    R3Object *target = RS_handleToObject(object->other_handle);
    R3Object *other = target;

    if (!target)
        target = object;

    switch (event->type) {
    default:
        if (other)
            return other->RS_csSendEvent(event, result);
        break;

    case CUTSCENE_FOOTSTEP: {
        int state = 3;

        if (other) {
            const CSNumberValues *values = (const CSNumberValues *)event->values;

            other->RS_leaveFootprint(values->number, event->is_on ? 1 : 0);
            other->RS_playFootSound(values->number, 0, event->is_on ? 1 : 0);
            state = event->is_on ? 2 : 1;
        }
        *result = 1;
        return state;
    }

    case CUTEVENT_TYPE_fireCraftWeapon:
        if (other) {
            const CSFireWeaponValues *values = (const CSFireWeaponValues *)event->values;
            WPNCtrlLaser *laser = dynamic_cast<WPNCtrlLaser *>(other);

            if (laser)
                laser->RS_setFireMode(values->fire_mode);

            WPNbasic *weapons = dynamic_cast<WPNbasic *>(other);

            if (weapons) {
                switch (values->weapon) {
                default:
                    weapons->RS_fireWeapon(0);
                    break;
                case 1:
                    weapons->RS_fireWeapon(1);
                    break;
                case 2:
                    weapons->RS_fireWeapon(2);
                    break;
                }
                *result = 1;
            }
            if (*result)
                return 1;
        }
        *result = 0;
        return 3;

    case CUTSCENE_LASER:
        if (other) {
            WPNbasic *weapons = dynamic_cast<WPNbasic *>(other);

            if (weapons) {
                weapons->RS_fireWeapon(0);
                *result = 1;
                return 1;
            }

            OBJcharacter *character = dynamic_cast<OBJcharacter *>(other);

            if (character) {
                OBJcharacterWeapon *weapon = RS_characterGetWeapon(character);

                if (weapon)
                    weapon->RS_fireWeapon(0);
            }
        }
        *result = 0;
        return 3;

    case CUTEVENT_TYPE_destroyObject:
        if (other) {
            if (object->is_level_object) {
                Message message;

                RS_initMessage(message);
                other->object_flags &= ~OBJECT_INVULNERABLE;
                message.damage = 0x7fffffff;
                RS_objectSendMessage(&message, other);
            } else {
                Message message;

                RS_initMessage(message);
                other->RS_destroyed(&message);
            }
        }
        *result = 0;
        return 3;

    case CUTEVENT_TYPE_throwShadow: {
        const CSShadowValues *values = (const CSShadowValues *)event->values;
        int is_on = values->is_on ? 1 : 0;
        int was_on = object->shadow_flags ? 1 : 0;

        if (is_on != was_on) {
            if (values->is_on) {
                RS_objectAddType(target, GRP_PRE_RENDER);
                if (values->is_kind_40)
                    RS_objectAddDrawFlags(object, SHADOW_HAS_BACK, 0);
                else
                    RS_objectAddDrawFlags(object, SHADOW_ON, 0);
            } else {
                RS_objectRemoveType(target, GRP_PRE_RENDER);
                RS_objectClearDrawFlags(object, SHADOW_ON, 0);
            }
        }
        *result = 1;
        return 1;
    }

    case CUTSCENE_MAKE_IMPOSTOR: {
        int number = ((const CSNumberValues *)event->values)->number;
        int has_impostor = number ? 1 : 0;

        if (has_impostor != object->has_impostor) {
            if (number) {
                RS_modelInstanceMakeImpostor(object->model_handle);
                object->has_impostor = 1;
            } else {
                RS_modelInstanceFreeImpostor(object->model_handle);
                object->has_impostor = 0;
            }
        }
        *result = 1;
        return 1;
    }

    case CUTEVENT_TYPE_lodBias:
    case CUTEVENT_TYPE_setLODBias: {
        float bias;

        if (event->type == CUTEVENT_TYPE_lodBias)
            bias = ((const CSFloatValues *)event->values)->number;
        else
            bias = ((const CSFloatValues *)event->values)->number;
        if (object->model_handle)
            RS_modelInstanceSetDetailBias(object->model_handle, bias);
        *result = 1;
        return 1;
    }

    case CUTEVENT_TYPE_shadowLODHighest:
    case CUTEVENT_TYPE_useHighestShadowLOD: {
        int is_on;

        if (event->type == CUTEVENT_TYPE_useHighestShadowLOD)
            is_on = ((const CSNumberValues *)event->values)->number ? 1 : 0;
        else
            is_on = 1;
        if (is_on)
            RS_modelInstanceChangeFlags(object->model_handle, MODEL_BEST_SHADOW, 0);
        else
            RS_modelInstanceChangeFlags(object->model_handle, 0, MODEL_BEST_SHADOW);
        *result = 1;
        return 1;
    }

    case 0x8019:
        object->unk_174 = ((const CSFloatValues *)event->values)->number;
        *result = 1;
        return 1;

    case CUTEVENT_TYPE_keepObjectOnGround:
        object->stays_on_ground = event->is_on ? 1 : 0;
        *result = 1;
        return event->is_on ? 2 : 1;

    case CUTSCENE_FAR_SHADOW:
        if (((const CSNumberValues *)event->values)->number)
            RS_objectAddDrawFlags(target, SHADOW_ON | SHADOW_FAR_DETAIL, 0);
        else
            RS_objectAddDrawFlags(target, 0, 0);
        *result = 1;
        return 1;

    case CUTSCENE_ION_SPARKS:
        if (((const CSNumberValues *)event->values)->number) {
            object->spark_handle = RS_ionSparksAdd(target->handle, 0, 0);
        } else if (object->spark_handle != -1) {
            R3Object *sparks = RS_handleToObject(object->spark_handle);

            if (sparks)
                sparks->RS_delete();
        }
        *result = 1;
        return 1;
    }
    return 3;
}

R3Object *RS_csCreateImperialEscortCarrier(const CSObjectInfo *info)
{
    CS_OBJimperialEscortCarrier *ship = new CS_OBJimperialEscortCarrier(9);

    RS_transformReset(&ship->RS_changeTransform());
    ship->RS_applyTransform();
    ship->RS_init();
    return ship;
}

R3Object *RS_createImpApc(const CSObjectInfo *info)
{
    CS_OBJaPC *ship = new CS_OBJaPC(9);

    RS_transformReset(&ship->RS_changeTransform());
    ship->RS_applyTransform();
    ship->RS_init();
    return ship;
}

R3Object *RS_createStarDestroyer(const CSObjectInfo *info)
{
    CS_OBJstarDestroyer *ship = new CS_OBJstarDestroyer(9);

    RS_transformReset(&ship->RS_changeTransform());
    ship->RS_applyTransform();
    RS_csStarDestroyerInit(ship);
    return ship;
}

// Creates the missile tower of Bakura for a cutscene. Its place is set later: here it only gets an empty one.
R3Object *RS_createBakuraMissileTower(const CSObjectInfo *info)
{
    OBJbakuraMissileTower *tower = new OBJbakuraMissileTower(GRP_AI);

    RS_transformReset(&tower->RS_changeTransform());
    tower->RS_applyTransform();
    tower->RS_init();
    return tower;
}

template <class CHARACTER>
inline OBJsarkliCharacterIK<CHARACTER>::OBJsarkliCharacterIK(int type) : CHARACTER(type)
{
}

template <class CHARACTER>
inline OBJsarkliCharacterIK<CHARACTER>::~OBJsarkliCharacterIK()
{
}

R3Object *RS_createLukeIk(const CSObjectInfo *info)
{
    CS_Luke *character = new CS_Luke(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

R3Object *RS_createSarkliIk(const CSObjectInfo *info)
{
    CS_Sarkli *character = new CS_Sarkli(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

CS_OBJcharacterType<HanCharacter>::CS_OBJcharacterType(int type) : HanCharacter(type)
{
}

R3Object *RS_createStormtrooper(const CSObjectInfo *info)
{
    CS_StormTrooper *character = new CS_StormTrooper(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

R3Object *RS_createStormCommando(const CSObjectInfo *info)
{
    CS_StormCommando *character = new CS_StormCommando(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

R3Object *RS_createGroundRebelCommando(const CSObjectInfo *info)
{
    CS_RebelCommando *character = new CS_RebelCommando(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

namespace {

CS_OBJstarDestroyer::~CS_OBJstarDestroyer()
{
}

}

void CS_OBJstarDestroyer::RS_delete()
{
    OBJstarDestroyer::RS_free();
    delete this;
}

extern "C" {

// Gives a star destroyer of a cutscene its parts: ion cannons, shield generators, the big ball and the command deck. There are none if the level has no
// records for them.
void RS_csStarDestroyerInit(CS_OBJstarDestroyer *ship)
{
    L3Dobject *ion_cannon = RS_l3dAddOfClass(L3D_CLASS_GUN_56, "StarDestroyerIonGun");
    L3Dobject *big_ball = RS_l3dAddOfClass(L3D_CLASS_STAR_DESTROYER_BALL, "StarDestroyerBigBall");
    L3Dobject *left_ball = RS_l3dAddOfClass(L3D_CLASS_STAR_DESTROYER_BALL, "StarDestroyerBallLeft");
    L3Dobject *right_ball = RS_l3dAddOfClass(L3D_CLASS_STAR_DESTROYER_BALL, "StarDestroyerBallRight");
    L3Dobject *deck = RS_l3dAddOfClass(L3D_CLASS_STAR_DESTROYER_DECK, 0);

    if (ion_cannon && big_ball && left_ball && right_ball) {
        OBJsdShieldGen *ball;

        ship->is_complete = 1;
        ship->RS_init();
        RS_csCreateLevelObjects(ship->ion_cannon_handles, ion_cannon->number, 8);

        ship->part_handles[0] = RS_csCreateLevelObject(left_ball->number);
        ball = (OBJsdShieldGen *)RS_handleResolve(ship->part_handles[0]);
        if (ball)
            ball->generator_number = 0;
        ship->part_handles[1] = RS_csCreateLevelObject(right_ball->number);
        ball = (OBJsdShieldGen *)RS_handleResolve(ship->part_handles[1]);
        if (ball)
            ball->generator_number = 1;
        ship->part_handles[2] = RS_csCreateLevelObject(big_ball->number);
        ball = (OBJsdShieldGen *)RS_handleResolve(ship->part_handles[2]);
        if (ball)
            ball->generator_number = 2;
        // BUG: whether there is a record for the deck is not checked.
        ship->part_handles[3] = RS_csCreateLevelObject(deck->number);
    } else {
        ship->is_complete = 0;
    }
}

// Updates a star destroyer of a cutscene for one frame: its parts move with it.
void RS_csStarDestroyerUpdate(CS_OBJstarDestroyer *ship)
{
    ship->OBJstarDestroyer::RS_update();
    if (ship->is_complete) {
        RS_objectsMoveToNodes(ship->ion_cannon_handles, ship->model_handle, &ship->transform, star_destroyer_ion_cannon_nodes, 8);
        RS_objectsMoveToNodes(ship->small_gun_handles, ship->model_handle, &ship->transform, star_destroyer_small_gun_nodes, 42);
        RS_objectsMoveToNodes(ship->part_handles, ship->model_handle, &ship->transform, star_destroyer_part_nodes, 4);
    }
}

}

namespace {

CS_OBJimperialEscortCarrier::~CS_OBJimperialEscortCarrier()
{
}

}

void CS_OBJimperialEscortCarrier::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

// Gives an escort carrier of a cutscene its six guns, unless the level has no records for them.
void RS_csEscortCarrierInit(CS_OBJimperialEscortCarrier *carrier)
{
    carrier->OBJimperialEscortCarrier::RS_init();

    L3Dobject *front_gun = RS_l3dAddOfClass(L3D_CLASS_GUN_241, "fltImpEscortCarrierSmallGunFront");
    L3Dobject *center_gun = RS_l3dAddOfClass(L3D_CLASS_GUN_241, "fltImpEscortCarrierSmallGunMiddle");
    L3Dobject *main_gun = RS_l3dAddOfClass(L3D_CLASS_GUN_241, "fltImpEscortCarrierBigGun");

    if (front_gun && center_gun && main_gun) {
        carrier->has_guns = 1;
        carrier->gun_handles[0] = RS_createFrontGun(carrier->priority, front_gun);
        carrier->gun_handles[1] = RS_createFrontGun(carrier->priority, front_gun);
        carrier->gun_handles[2] = RS_createCenterGun(carrier->priority, center_gun);
        carrier->gun_handles[3] = RS_createCenterGun(carrier->priority, center_gun);
        carrier->gun_handles[4] = RS_createMainGun(carrier->priority, main_gun);
        carrier->gun_handles[5] = RS_createMainGun(carrier->priority, main_gun);
    } else {
        carrier->has_guns = 0;
    }
}

// Updates an escort carrier of a cutscene for one frame: its guns move with it.
void RS_csEscortCarrierUpdate(CS_OBJimperialEscortCarrier *carrier)
{
    RS_escortCarrierUpdateB(carrier);
    if (carrier->has_guns)
        RS_objectsMoveToNodes(carrier->gun_handles, carrier->model_handle, &carrier->transform, escort_carrier_gun_nodes, 6);
}

}

namespace {

CS_OBJaPC::~CS_OBJaPC()
{
}

}

void CS_OBJaPC::RS_delete()
{
    RS_free();
    delete this;
}

// Returns its handle.
static inline int RS_createApcFrontGun(int priority, L3Dobject *l3d_object)
{
    OBJaPCfrontGunAI *gun = new OBJaPCfrontGunAI(priority);
    gun->RS_initFromLevel(l3d_object);
    return gun->WObject::handle;
}

extern "C" {

// Gives an APC of a cutscene its two front guns, unless the level has no record for them.
void RS_csApcInit(CS_OBJaPC *apc)
{
    apc->OBJaPC::RS_init();

    const char *name;
    if (current_game->has_no_landscape)
        name = "fltImpApcFrontTurret";
    else
        name = "grndImpApcFrontTurret";

    L3Dobject *front_gun = RS_l3dAddOfClass(L3D_CLASS_GUN_241, name);
    if (front_gun) {
        apc->has_guns = 1;
        apc->front_gun_handles[0] = RS_createApcFrontGun(apc->priority, front_gun);
        apc->front_gun_handles[1] = RS_createApcFrontGun(apc->priority, front_gun);
    } else {
        apc->has_guns = 0;
    }
}

// Updates an APC of a cutscene for one frame: its guns move with it.
void RS_csApcUpdate(CS_OBJaPC *apc)
{
    if (apc->has_guns)
        RS_objectsMoveToNodes(apc->front_gun_handles, apc->model_handle, &apc->transform, apc_front_gun_nodes, 2);
}

}

// Makes an object of a cutscene.
OBJcsGeneric *RS_csObjectCreate(int type)
{
    return new OBJcsGeneric(type);
}

// Removes an object of a cutscene. The one that it stands for goes with it, or is as it was before the cutscene if it belongs to the level.
void RS_csObjectDelete(OBJcsGeneric *object)
{
    if (object->other_handle != -1) {
        R3Object *other = RS_handleToObject(object->other_handle);

        if (other)
            RS_csObjectRestoreEngines(object, other);
        if (!object->is_level_object) {
            RS_objectRemoveByHandle(object->other_handle);
        } else if (other) {
            if (object->was_hidden)
                other->RS_hide(1);
            other->RS_setHidden(0, 1);
        }
    } else if (object->model_handle) {
        RS_modelInstanceRemove(object->model_handle);
    }
    object->model_handle = 0;
    delete object;
}

// Lets an object of a cutscene stand for the object of the level that was made from a record of the level data.
void RS_csObjectUseLevelObject(OBJcsGeneric *object, L3Dobject *l3d_object)
{
    object->is_level_object = 1;

    RecordObjectIterator iterator;
    int handle = RS_recordObjectIterFirst(l3d_object, &iterator);
    R3Object *other = RS_handleToObject(handle);

    other->RS_setHidden(1, 1);
    if (other->RS_isHidden())
        other->RS_hide(0);
    object->model_handle = other->model_handle;
    object->other_handle = handle;
    RS_csObjectStopEngines(object, other);
    RS_objectAddType(object, GRP_CUTSCENE_CHILD_OBJ);
    object->RS_applyTransform();
    if (object->other_handle == -1) {
        object->tree_item = RS_collideAddObject(object);
        RS_objectFindRooms(object);
    }
}

// Draws an object of a cutscene, unless it stands for another one.
void OBJcsGeneric::RS_draw(int mode)
{
    if (other_handle == -1 && model_handle) {
        Mtx43ToMtxScaled(&transform, matrix);
        RS_objectDrawModel(*this, mode, model_handle);
    }
}

// The engines of an object that a cutscene has moved are again as they were before.
void RS_csObjectRestoreEngines(OBJcsGeneric *object, R3Object *other)
{
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(other);

    if (engine)
        engine->RS_setEngineFlags(object->engine_flags);
}

// Switches the engines of an object off that a cutscene moves from now on, and remembers how they were.
void RS_csObjectStopEngines(OBJcsGeneric *object, R3Object *other)
{
    FXCraftEngineBase *engine = dynamic_cast<FXCraftEngineBase *>(other);

    if (engine) {
        object->has_engine = 1;
        object->engine_flags = engine->flags;
        engine->RS_setEngineState(3, 0.0f, 0.0f);
    }
}

// Stops the sounds of the object that an object of a cutscene stands for, or lets them go on.
void RS_csObjectSetQuiet(OBJcsGeneric *object, int is_quiet)
{
    RS_pausableSoundsSetObjectQuiet(RS_csObjectGetRealObject(object), is_quiet);
}

// The object that an object of a cutscene stands for, or itself if it stands for none (any more).
R3Object *RS_csObjectGetRealObject(OBJcsGeneric *object)
{
    R3Object *other = RS_handleToObject(object->other_handle);

    return other ? other : object;
}

R3Object *RS_createXwing(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJxWing::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createXwingHangar(const CSObjectInfo *info)
{
    CS_Hangar<OBJxWing> *ship = new CS_Hangar<OBJxWing>(9);

    RS_transformReset(&ship->RS_changeTransform());
    ship->RS_applyTransform();
    ship->RS_init();
    return ship;
}

// The ships and other objects that a cutscene can make. Each of these functions makes one, at the middle of the world. RS_csObjectInit chooses the
// function by the word for the kind.
R3Object *RS_createYwing(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJyWing::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createYwingHangar(const CSObjectInfo *info)
{
    CS_Hangar<OBJyWing> *ship = new CS_Hangar<OBJyWing>(9);

    RS_transformReset(&ship->RS_changeTransform());
    ship->RS_applyTransform();
    ship->RS_init();
    return ship;
}

R3Object *RS_createAwing(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJaWing::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createBwing(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJbWing::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createCloudCar(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJcloudCar::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createJsf(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJjSF::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createNsf(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJnSF::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createT16(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJskyHopper::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createSpeeder(const CSObjectInfo *info)
{
    OBJsnowSpeeder *speeder = RS_snowspeederCreate(13);

    RS_transformReset(&speeder->RS_changeTransform());
    speeder->RS_applyTransform();
    speeder->RS_init();
    return speeder;
}

R3Object *RS_createSlave1(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJslave::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createFalcon(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJmilleniumFalcon::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createTieStandard(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJtieFighter::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createTieBomber(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJtieBomber::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createTieInterceptor(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJtieInterceptor::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createTieHunter(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJtieHunter::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createTieVader(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJtieVader::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createAtat(const CSObjectInfo *info)
{
    CS_OBJaTAT *walker = new CS_OBJaTAT(13);

    RS_transformReset(&walker->RS_changeTransform());
    walker->RS_applyTransform();
    walker->RS_init();
    return walker;
}

R3Object *RS_createAtst(const CSObjectInfo *info)
{
    OBJaTSTbase *walker = OBJaTSTbase::RS_create(GRP_AI);

    RS_transformReset(&walker->RS_changeTransform());
    walker->RS_applyTransform();
    walker->RS_init();
    return walker;
}

R3Object *RS_createAtpt(const CSObjectInfo *info)
{
    OBJaTPTbase *walker = OBJaTPTbase::RS_create(GRP_AI);

    RS_transformReset(&walker->RS_changeTransform());
    walker->RS_applyTransform();
    walker->RS_init();
    return walker;
}

R3Object *RS_createSpeederBike(const CSObjectInfo *entry)
{
    OBJspeederBike *object = RS_speederBikeCreate(9);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createSwoopBike(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJswoopBike::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createLandSpeeder(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJlandSpeeder::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createRebCruiser(const CSObjectInfo *entry)
{
    OBJrebelCruiser *object = OBJrebelCruiser::RS_create(GRP_AI);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createRebTransport(const CSObjectInfo *entry)
{
    OBJrebelTransport *object = OBJrebelTransport::RS_create(GRP_AI);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createRebCalamCruiser(const CSObjectInfo *entry)
{
    OBJcalamariCruiser *object = OBJcalamariCruiser::RS_create(GRP_AI);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createRebCalamHq(const CSObjectInfo *entry)
{
    OBJcalamariCruiserHQ *object = OBJcalamariCruiserHQ::RS_create(GRP_AI);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createRepublicGunship(const CSObjectInfo *entry)
{
    RepublicGunship *object = OBJrepublicGunship__RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpLandingShip(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJimperialLandingShip::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpLoaderAtst(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJimperialATSTLander::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createRebBlockadeRunner(const CSObjectInfo *entry)
{
    OBJblockadeRunner *object = RS_blockadeRunnerCtorB(9);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpShuttle(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJimperialShuttle::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpLoader(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJimperialLander::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpLoaderAtstBox(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJimperialLanderBox::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpTanker(const CSObjectInfo *entry)
{
    OBJimperialTanker *object = OBJimperialTanker::RS_create(GRP_AI);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createImpSubmarine(const CSObjectInfo *entry)
{
    OBJcraft *object = OBJimperialSubmarine::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createTauntaun(const CSObjectInfo *info)
{
    OBJtaunTaunLukeCharacter *character = OBJtaunTaunLukeCharacter::RS_create(GRP_AI);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

R3Object *RS_createHothIonCannon(const CSObjectInfo *entry)
{
    OBJhothIonCannonCS *object = OBJhothIonCannonCS::RS_create(GRP_AI);

    object->flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

R3Object *RS_createHothObservation(const CSObjectInfo *entry)
{
    OBJhothObservationTower *object = OBJhothObservationTower::RS_create(GRP_AI);

    object->WObject::flags |= TRANSFORM_CHANGED;
    RS_transformReset(&object->transform);
    object->RS_applyTransform();
    object->RS_init();
    return object;
}

// Creates the shield generator of Hoth for a cutscene. Its place is set later: here it only gets an empty one.
R3Object *RS_createHothGenerator()
{
    CS_OBJhothGenerator *generator = new CS_OBJhothGenerator(9);

    RS_transformReset(&generator->RS_changeTransform());
    generator->RS_applyTransform();
    return generator;
}

extern "C" {

void RS_csLukeInit(CS_Luke *character)
{
    OBJlukeCharacterIK__RS_init(character);
    character->uses_leg_ik = 0;
}

void RS_csSarkliInit(CS_Sarkli *character)
{
    OBJlukeCharacterIK__RS_init(character);
    character->uses_leg_ik = 0;
}

R3Object *RS_createHanIk(const CSObjectInfo *info)
{
    CS_Han *character = new CS_Han(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

R3Object *RS_createGroundRebelHoth(const CSObjectInfo *info)
{
    OBJbloke *bloke = new OBJBlokeCutsceneMixin<OBJblokeRebelSnowTrooper, BUNDLE_REBEL_SNOW_TROOPER>(9);

    RS_transformReset(&bloke->RS_changeTransform());
    bloke->RS_applyTransform();
    bloke->RS_init();
    return bloke;
}

R3Object *RS_createGfxRebelAssault(const CSObjectInfo *info)
{
    OBJbloke *bloke = new OBJBlokeCutsceneMixin<OBJblokeRebelAssaultTrooper, BUNDLE_REBEL_ASSAULT_TROOPER>(9);

    RS_transformReset(&bloke->RS_changeTransform());
    bloke->RS_applyTransform();
    bloke->RS_init();
    return bloke;
}

R3Object *RS_createSlaveLeia(const CSObjectInfo *info)
{
    CS_OBJleiaSlaveCharacterIK *character = new CS_OBJleiaSlaveCharacterIK(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

R3Object *RS_createDarthVader(const CSObjectInfo *info)
{
    CS_OBJdarthVadarCharacter *character = new CS_OBJdarthVadarCharacter(9);

    RS_transformReset(&character->RS_changeTransform());
    character->RS_applyTransform();
    character->RS_init();
    return character;
}

// An event of a cutscene for a character: CUTSCENE_WEAPON_TYPE gives it a type of weapon. Returns 3 for other events, otherwise 1. The five functions
// behind it do the same for other characters.
int RS_csRebelAssaultTrooperSendEvent(R3Object *character, const CSEventMessage *event, int *result)
{
    if (event->type == CUTSCENE_WEAPON_TYPE) {
        RS_characterSetWeaponType((OBJcharacter *)character, ((const CSNumberValues *)event->values)->number, 0);
        *result = 1;
        return 1;
    }
    return 3;
}

}

template <> void CS_RebelCommando::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

int RS_csStormCommandoSendEvent(R3Object *character, const CSEventMessage *event, int *result)
{
    if (event->type == CUTSCENE_WEAPON_TYPE) {
        RS_characterSetWeaponType((OBJcharacter *)character, ((const CSNumberValues *)event->values)->number, 0);
        *result = 1;
        return 1;
    }
    return 3;
}

}

template <> void CS_StormCommando::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

int RS_csStormTrooperSendEvent(R3Object *character, const CSEventMessage *event, int *result)
{
    if (event->type == CUTSCENE_WEAPON_TYPE) {
        RS_characterSetWeaponType((OBJcharacter *)character, ((const CSNumberValues *)event->values)->number, 0);
        *result = 1;
        return 1;
    }
    return 3;
}

}

template <> void CS_StormTrooper::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

int RS_csHanSendEvent(R3Object *character, const CSEventMessage *event, int *result)
{
    if (event->type == CUTSCENE_WEAPON_TYPE) {
        RS_characterSetWeaponType((OBJcharacter *)character, ((const CSNumberValues *)event->values)->number, 0);
        *result = 1;
        return 1;
    }
    return 3;
}

}

template <> void CS_Han::RS_delete()
{
    OBJcharacter *object = this;

    object->RS_free();
    delete object;
}

extern "C" {

int RS_csSarkliSendEvent(R3Object *character, const CSEventMessage *event, int *result)
{
    if (event->type == CUTSCENE_WEAPON_TYPE) {
        RS_characterSetWeaponType((OBJcharacter *)character, ((const CSNumberValues *)event->values)->number, 0);
        *result = 1;
        return 1;
    }
    return 3;
}

}

template <> void CS_Sarkli::RS_delete()
{
    RS_free();
    delete this;
}

extern "C" {

int RS_csLukeSendEvent(R3Object *character, const CSEventMessage *event, int *result)
{
    if (event->type == CUTSCENE_WEAPON_TYPE) {
        RS_characterSetWeaponType((OBJcharacter *)character, ((const CSNumberValues *)event->values)->number, 0);
        *result = 1;
        return 1;
    }
    return 3;
}

}

template <> void CS_Luke::RS_delete()
{
    RS_free();
    delete this;
}

namespace {

template <class CRAFT>
CS_Hangar<CRAFT>::~CS_Hangar()
{
}

}

namespace {

CS_OBJaTAT::~CS_OBJaTAT()
{
}

CS_OBJhothGenerator::~CS_OBJhothGenerator()
{
}

}

void CS_OBJhothGenerator::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// What OBJhothGenerator::RS_destroyed does too, but no hit is behind it: the message stays empty.
static inline int RS_explode(R3Object *generator, Message *message)
{
    RS_messageInit(message);
    RS_eventPlayFromHitAtObject(generator, message, "VFX_hothgeneratorXplo");
    RS_eventTurnOffAtObject(*generator, "hoth_generator_hum");
    RS_eventPlayFromHitAtObject(generator, message, "hoth_generator_xplo");
    return 1;
}

extern "C" {

// An event of a cutscene for the generator on Hoth: destroys it, as OBJhothGenerator::RS_destroyed does in the level.
int RS_objCsHothGeneratorExplode(CS_OBJhothGenerator *generator, const CSEventMessage *event, int *is_done)
{
    if (event->type == CUTEVENT_TYPE_destroyHothGenerator) {
        Message message;

        return RS_explode(generator, &message);
    }
    return generator->CSObjServices::RS_csSendEvent(event, is_done);
}

}

// An event of a cutscene for an AT-AT: chooses how it falls, or blows up its head.
int CS_OBJaTAT::RS_csSendEvent(const CSEventMessage *event, int *is_done)
{
    if (event->type == CUTEVENT_TYPE_setAtatFallStyle) {
        const int *style = (const int *)event->values;

        RS_atatSetFallStyle(this, *style);
        *is_done = 1;
        return 1;
    }
    if (event->type == CUTEVENT_TYPE_blowUpAtatHead) {
        RS_atatHeadBlowUp(this);
        return 1;
    }
    return CSObjServices::RS_csSendEvent(event, is_done);
}

namespace {

CS_OBJdarthVadarCharacter::~CS_OBJdarthVadarCharacter()
{
}

}

void CS_OBJdarthVadarCharacter::RS_delete()
{
    OBJdarthVadarCharacter::RS_free();
    delete this;
}

extern "C" {

// An event of a cutscene for Darth Vader: his cape hangs again as it does at first (CLOTHmanager::RS_reset).
int RS_objCsCharacterCommand(CS_OBJdarthVadarCharacter *character, const CSEventMessage *event, int *is_done)
{
    if (event->type == CUTEVENT_TYPE_resetCloth) {
        character->RS_resetCape();
        *is_done = 1;
        return 1;
    }
    return character->CSObjServices::RS_csSendEvent(event, is_done);
}

}

namespace {

CS_OBJleiaSlaveCharacterIK::~CS_OBJleiaSlaveCharacterIK()
{
}

}

void CS_OBJleiaSlaveCharacterIK::RS_delete()
{
    OBJleiaCharacterIK__RS_free(this);
    delete this;
}

extern "C" {

// The same for the cloth of Leia as a slave.
int RS_csSlaveLeiaSendEvent(CS_OBJleiaSlaveCharacterIK *character, const CSEventMessage *event, int *is_done)
{
    if (event->type == CUTEVENT_TYPE_resetCloth) {
        character->RS_resetCape();
        *is_done = 1;
        return 1;
    }
    return character->CSObjServices::RS_csSendEvent(event, is_done);
}

// Sets up an X-wing in a cutscene and puts a pilot into it, if its model has a place for one.
void RS_csHangarXwingInit(CS_Hangar<OBJxWing> *ship)
{
    ship->OBJxWing::RS_init();
    if (ship->RS_getPilotNode(0) >= 0) {
        int priority = ship->priority;
        CS_Hangar<OBJxWing>::OBJcockpitPilot *pilot =
            new CS_Hangar<OBJxWing>::OBJcockpitPilot(priority);

        ship->pilot_handle = pilot->handle;
        pilot->ship_handle = ship->WObject::handle;
        RS_objectSetModelByName(pilot, "PilotPlayerHangar", 0, 0);
        RS_objectAddType(pilot, GRP_DRAW_IN_TGT_COMP);
    }
}

// Sets up a Y-wing in the same way.
void RS_csHangarYwingInit(CS_Hangar<OBJyWing> *ship)
{
    ship->OBJyWing::RS_init();
    if (ship->RS_getPilotNode(0) >= 0) {
        int priority = ship->priority;
        CS_Hangar<OBJyWing>::OBJcockpitPilot *pilot =
            new CS_Hangar<OBJyWing>::OBJcockpitPilot(priority);

        ship->pilot_handle = pilot->handle;
        pilot->ship_handle = ship->WObject::handle;
        RS_objectSetModelByName(pilot, "PilotPlayerHangar", 0, 0);
        RS_objectAddType(pilot, GRP_DRAW_IN_TGT_COMP);
    }
}

void RS_csHanInit(CS_Han *character)
{
    OBJhanCharacterIK__RS_init(character);
    character->uses_leg_ik = 0;
}

// Sets up a Rebel soldier of Hoth in a cutscene, and gives him his model.
void RS_csRebelSnowTrooperInit(OBJBlokeCutsceneMixin<OBJblokeRebelSnowTrooper, BUNDLE_REBEL_SNOW_TROOPER> *bloke)
{
    bloke->OBJblokeRebelSnowTrooper::RS_init();
    RS_blokeLoadModel(bloke);
}

// Sets up a Rebel soldier with the clothes for an assault, and gives him his model.
void RS_csRebelAssaultTrooperInit(OBJBlokeCutsceneMixin<OBJblokeRebelAssaultTrooper, BUNDLE_REBEL_ASSAULT_TROOPER> *bloke)
{
    bloke->OBJblokeRebelAssaultTrooper::RS_init();
    RS_blokeLoadModel(bloke);
}

}

namespace {

template <class BLOKE, objBlokeCutsceneMixinBundleId BUNDLE_ID>
OBJBlokeCutsceneMixin<BLOKE, BUNDLE_ID>::~OBJBlokeCutsceneMixin()
{
    delete[] unk_244;
}

}

extern "C" {

const char *RS_csRebelAssaultTrooperGetModelName(OBJBlokeCutsceneMixin<OBJblokeRebelSnowTrooper, BUNDLE_REBEL_SNOW_TROOPER> *bloke)
{
    return cutscene_soldier_model_names[bloke->bundle_id];
}

const char *RS_csRebelSnowTrooperGetModelName(OBJBlokeCutsceneMixin<OBJblokeRebelSnowTrooper, BUNDLE_REBEL_SNOW_TROOPER> *bloke)
{
    return cutscene_soldier_model_names[bloke->bundle_id];
}

// Deletes a Y-wing of a cutscene, and the pilot who sits in it.
void RS_csHangarYwingDelete(CS_Hangar<OBJyWing> *ship)
{
    RS_objectRemoveByHandle(ship->pilot_handle);
    ship->RS_free();
    delete ship;
}

// Updates a Y-wing of a cutscene for one frame: the pilot stays in his seat.
void RS_csHangarYwingUpdate(CS_Hangar<OBJyWing> *ship)
{
    ship->OBJyWing::RS_update();

    R3Object *pilot = RS_handleToObject(ship->pilot_handle);
    if (pilot) {
        Transform transform;

        RS_transformReset(&transform);
        RS_craftGetPilotPlace(ship, &transform, 0);
        pilot->RS_changeTransform() = transform;
        pilot->RS_applyTransform();
    }
}

// Deletes an X-wing of a cutscene, and the pilot who sits in it.
void RS_csHangarXwingDelete(CS_Hangar<OBJxWing> *ship)
{
    RS_objectRemoveByHandle(ship->pilot_handle);
    ship->RS_free();
    delete ship;
}

// Updates an X-wing of a cutscene for one frame: the pilot stays in his seat.
void RS_csHangarXwingUpdate(CS_Hangar<OBJxWing> *ship)
{
    ship->OBJxWing::RS_update();

    R3Object *pilot = RS_handleToObject(ship->pilot_handle);
    if (pilot) {
        Transform transform;

        RS_transformReset(&transform);
        RS_craftGetPilotPlace(ship, &transform, 0);
        pilot->RS_changeTransform() = transform;
        pilot->RS_applyTransform();
    }
}

}

// Deletes the pilot and his model.
template <> void CS_Hangar<OBJyWing>::OBJcockpitPilot::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}

extern "C" {

// Updates the pilot of a ship in a cutscene for one frame.
void RS_csHangarYwingPilotUpdate(R3Object *pilot)
{
    RS_modelInstanceForgetSphere(pilot->model_handle);
    pilot->RS_applyTransform();
}

}

// Deletes the pilot and his model.
template <> void CS_Hangar<OBJxWing>::OBJcockpitPilot::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
    delete this;
}

extern "C" {

// Updates the pilot of a ship in a cutscene for one frame.
void RS_csHangarXwingPilotUpdate(R3Object *pilot)
{
    RS_modelInstanceForgetSphere(pilot->model_handle);
    pilot->RS_applyTransform();
}

}

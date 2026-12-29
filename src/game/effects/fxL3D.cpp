// The classes L3DParamSparks, L3DParamExplo, L3DParamDebris and L3DParam.

class type_info;
#pragma implementation "L3DParamSparks"
#pragma implementation "L3DParam"
#pragma implementation "L3DParamExplo"
#pragma implementation "L3DParamDebris"

#include "audio/audio.h"
#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "common.h"
#include "data/registry.h"
#include "effects/effect.h"
#include "effects/explosion.h"
#include "effects/impact.h"
#include "effects/placed_effects.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "physics/physics.h"
#include "player/player.h"
#include "scripts/script.h"
#include "stdlib.h"

// Changes the settings of a custom effect as the registry says: goes through the list of its fields and reads each one that is there.
int L3DParam::RS_loadFromRegistry(const char *name)
{
    if (level_registry) {
        RegistryKey *key = RS_regFind(level_registry, name);
        if (key) {
            unsigned char *settings = this->settings;
            for (const L3DParamField *field = RS_getFields(); field->name; field++) {
                if (!fn_8003D4C8(field->type, "bsphere")) {
                    RS_regGetFloat(key, "bSphere radius", &((BSphere *)&settings[field->offset])->radius);
                    RS_regGetVector(key, "bSphere local offset", &((BSphere *)&settings[field->offset])->center);
                    RS_regGetFloat(key, "bSphere attached scale", &((BSphere *)&settings[field->offset])->growth_scale);
                } else if (!fn_8003D4C8(field->type, "lod")) {
                    RS_regGetFloat(key, "lod half res start", &((LevelOfDetail *)&settings[field->offset])->distances[0]);
                    RS_regGetFloat(key, "lod quarter res start", &((LevelOfDetail *)&settings[field->offset])->distances[1]);
                    RS_regGetFloat(key, "lod infinity start", &((LevelOfDetail *)&settings[field->offset])->distances[2]);
                } else if (!fn_8003D4C8(field->type, "s8")) {
                    RS_regGetS8(key, field->name, (signed char *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "u8")) {
                    RS_regGetU8(key, field->name, &settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "bool")) {
                    RS_regGetBool(key, field->name, (int *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "s16")) {
                    RS_regGetS16(key, field->name, (short *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "u16")) {
                    RS_regGetU16(key, field->name, (u16 *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "s32")) {
                    RS_regGetS32(key, field->name, (int *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "u32")) {
                    RS_regGetU32(key, field->name, (unsigned int *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "f32")) {
                    RS_regGetFloat(key, field->name, (float *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "GXColor")) {
                    RS_regGetColor(key, field->name, (Color *)&settings[field->offset]);
                } else if (!fn_8003D4C8(field->type, "v32")) {
                    RS_regGetVector(key, field->name, (Vec3 *)&settings[field->offset]);
                }
            }
        }
    }
    return 1;
}

// Gives a custom effect its settings. With a preset it shares those of the other effects that use the same one, else it gets settings of its own.
// Returns 0 if there is no such kind of effect.
int RS_customEffectMakeSettings(PlacedEffectData *data, L3DcustomEffect *effect)
{
    int is_new = 1;

    switch (effect->numbers.kind) {
    case CUSTOM_EFFECT_SPARKS:
        if (!effect->numbers.preset) {
            data->param = new L3DParamSparks;
            data->is_shared = 0;
        } else {
            data->param = level_placed_effects.sparks[effect->numbers.preset - 1];
            if (!data->param) {
                data->param = level_placed_effects.sparks[effect->numbers.preset - 1] = new L3DParamSparks;
                data->is_shared = 1;
            } else
                is_new = 0;
        }
        break;
    case CUSTOM_EFFECT_EXPLOSION:
        if (!effect->numbers.preset) {
            data->param = new L3DParamExplo;
            data->is_shared = 0;
        } else {
            data->param = level_placed_effects.explosions[effect->numbers.preset - 1];
            if (!data->param) {
                data->param = level_placed_effects.explosions[effect->numbers.preset - 1] = new L3DParamExplo;
                data->is_shared = 1;
            } else
                is_new = 0;
        }
        break;
    case CUSTOM_EFFECT_DEBRIS:
        if (!effect->numbers.preset) {
            data->param = new L3DParamDebris;
            data->is_shared = 0;
        } else {
            data->param = level_placed_effects.debris[effect->numbers.preset - 1];
            if (!data->param) {
                data->param = level_placed_effects.debris[effect->numbers.preset - 1] = new L3DParamDebris;
                data->is_shared = 1;
            } else
                is_new = 0;
        }
        break;
    default:
        return 0;
    }

    char name[128];
    if (is_new)
        data->param->RS_init(name, effect->numbers.preset, effect->name);
    else
        name[0] = 0;
    return 1;
}

// Gets a custom effect ready when the level starts: its settings, and for debris from a box the place, which is that of the box.
void RS_customEffectInit(L3DcustomEffect *effect, PlacedEffectData *data)
{
    RS_customEffectMakeSettings(data, effect);
    if (effect->numbers.kind == CUSTOM_EFFECT_DEBRIS && effect->numbers.box) {
        L3DeffectBox *box = static_cast<L3DeffectBox *>(RS_l3dFromHandle(effect->numbers.box));
        if (box) {
            Transform transform = box->transform;
            effect->position = transform.position;
        }
    }
}

// Gets the boxes ready that run a script when something is hit in them: puts them into a list and works out where they are.
void RS_hitBoxesInit()
{
    L3DhitBox *last = 0;

    for (int handle = RS_l3dFindByClass(L3D_CLASS_HIT_BOX, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_HIT_BOX, handle)) {
        L3DhitBox *box = static_cast<L3DhitBox *>(RS_l3dFromHandle(handle));
        if (box) {
            RS_l3dGetBoxTransform(box->transform, box);
            if (last)
                last->next = box;
            else
                level_placed_effects.first_hit_box = box;
            last = box;
        }
    }
}

// Works out where the boxes for debris are.
void RS_effectBoxesInit()
{
    for (int handle = RS_l3dFindByClass(L3D_CLASS_EFFECT_BOX, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_EFFECT_BOX, handle)) {
        L3DeffectBox *box = static_cast<L3DeffectBox *>(RS_l3dFromHandle(handle));
        if (box)
            RS_l3dGetBoxTransform(box->transform, box);
    }
}

// Removes all effects that the level data has put somewhere, when the level ends.
void RS_placedEffectsFree()
{
    if (level_placed_effects.first) {
        for (L3Deffect *effect = level_placed_effects.first; effect; effect = effect->next) {
            PlacedEffectData *data = effect->data;
            if (effect->effect != -1)
                PDLManager::RS_remove(effect->effect);
            delete data;
        }
    }

    for (int i = 0; i < PLACED_EFFECT_PRESET_COUNT; i++) {
        delete level_placed_effects.sparks[i];
        delete level_placed_effects.explosions[i];
        delete level_placed_effects.debris[i];
    }
    RS_memClear(&level_placed_effects, sizeof(level_placed_effects));
}

// How large an effect is until its bounds are known.
inline float getUnknownRadius()
{
    if (current_game->is_on_speeder_bike)
        return 100.0f;
    if (current_game->has_no_landscape)
        return 250.0f;
    return 20.0f;
}

// Whether any view sees a sphere, and one of the rooms that it is in.
inline int isSeen(const Vec3 &center, float radius)
{
    int view_count = RS_viewGetCount();

    for (int i = 0; i < view_count; i++) {
        if (RS_viewSeesSphere(RS_viewGet(i)->camera, center, radius)) {
            Sphere sphere;
            sphere.center = center;
            sphere.radius = radius;
            return RS_sphereIsInSeenRoom(&sphere);
        }
    }
    return 0;
}

extern "C" {

// Lets time pass for the effects that the level data has put somewhere: starts those that come into view, removes those that are over or can't be seen,
// and hurts the players in them.
void RS_placedEffectsUpdate(float seconds)
{
    ObjectIterator iterator;
    int players[PLACED_EFFECT_MAX_PLAYERS];
    int player_count = 0;

    for (players[0] = RS_objectIterFirst(GRP_PLAYER, &iterator); players[player_count] != NO_HANDLE; players[player_count] = RS_objectIterNext(&iterator))
        player_count++;

    if (!level_placed_effects.first)
        return;
    for (L3Deffect *effect = level_placed_effects.first; effect; effect = effect->next) {
        if (effect->effect == -1) {
            if (effect->state == PLACED_EFFECT_IS_OVER)
                continue;
            if (effect->state != PLACED_EFFECT_TRIGGERED && !RS_l3dCanCreate(effect))
                continue;

            float radius = effect->time;
            if (radius == 0.0f)
                radius = getUnknownRadius();

            Vec3 place;
            if (!effect->parent) {
                place = effect->position;
            } else {
                RecordObjectIterator record_iterator;
                int handle = RS_recordObjectIterFirst(effect->parent, &record_iterator);
                R3Object *object;
                if (handle != NO_HANDLE && (object = RS_handleToObject(handle))) {
                    Matrix34 matrix;
                    Mtx43ToMtxScaled(&object->RS_seeTransform(), matrix);
                    PSMTXMultVec(&place, matrix, &effect->position);
                } else {
                    effect->state = PLACED_EFFECT_IS_OVER;
                    continue;
                }
            }
            if (isSeen(place, radius))
                RS_fxTriggerCPunch(effect, 0);
        } else {
            int handle = effect->effect;
            PDLSystem *system = PDLManager::RS_getPtrById(handle);
            if (system) {
                const Sphere *bounds = system->RS_getBounds();
                const Transform &transform = system->transform;
                float radius = bounds ? bounds->radius : getUnknownRadius();
                int is_over = 0;
                const Vec3 &center = bounds ? bounds->center : transform.position;

                if (!isSeen(center, radius * 1.1f)) {
                    effect->time += seconds;
                    if (effect->time >= 1.5f)
                        is_over = 1;
                }
                if (!RS_l3dCanCreate(effect))
                    is_over = 1;
                if (is_over) {
                    effect->time = radius;
                    PDLManager::RS_remove(handle);
                    effect->effect = -1;
                } else
                    effect->time = 0.0f; // BUG: also when it isn't seen, so the 1.5 seconds are never over

                if (effect->object_class != L3D_CLASS_CUSTOM_EFFECT) {
                    L3DpresetEffect *preset = static_cast<L3DpresetEffect *>(effect);
                    RS_presetEffectHurtPlayers(preset->data, system, preset, &preset->numbers, player_count, players, seconds);
                } else {
                    L3DcustomEffect *custom = static_cast<L3DcustomEffect *>(effect);
                    RS_customEffectHurtPlayers(custom->data, system, custom, &custom->numbers, player_count, players, seconds);
                }
            } else {
                effect->effect = -1;
                if (effect->object_class == L3D_CLASS_CUSTOM_EFFECT) {
                    if (!static_cast<L3DcustomEffect *>(effect)->numbers.is_repeated)
                        effect->state = PLACED_EFFECT_IS_OVER;
                } else {
                    if (!static_cast<L3DpresetEffect *>(effect)->numbers.is_repeated)
                        effect->state = PLACED_EFFECT_IS_OVER;
                }
            }
        }
    }
}

}

// Starts an effect that the level data has put somewhere, with its sound.
void RS_fxTriggerCPunch(L3Dobject *l3d_obj, int is_triggered)
{
    L3Deffect *effect = static_cast<L3Deffect *>(l3d_obj);
    EffectPlace place;
    Matrix34 matrix;
    Transform transform;
    R3Object *object;

    place.RS_clear();
    if (effect->parent) {
        RecordObjectIterator iterator;
        int handle = RS_recordObjectIterFirst(effect->parent, &iterator);
        object = RS_handleToObject(handle);
        if (!object) {
            effect->state = PLACED_EFFECT_IS_OVER;
            return;
        }
        place.owner = handle;
        RS_l3dGetMatrix(matrix, effect);
        PSMTXConcat(matrix, object->matrix, matrix);
        RS_transformFromMtx(&transform, matrix);
        transform.speed = 0.0f;
        transform.velocity.RS_clear();
        place.transform = &transform;
    } else {
        place.owner = -1;
        RS_l3dGetMatrix(matrix, effect);
        object = 0;
        RS_transformFromMtx(&transform, matrix);
        transform.speed = 0.0f;
        transform.velocity.RS_clear();
        RS_mtxRotateLocalAxisDeg(&transform, 0, 90.0f);
        place.transform = &transform;
    }

    switch (effect->object_class) {
    case L3D_CLASS_PRESET_EFFECT: {
        L3DpresetEffect *preset = static_cast<L3DpresetEffect *>(effect);
        int id = -1;

        switch (preset->numbers.kind) {
        case PRESET_EFFECT_FIRE: {
            FXPARAM_FireBurst *params = RS_fireBurstParamsCopy(PRESET_SETTINGS(fire_presets, preset->numbers.preset));
            RS_fireBurstParamsScale(params, preset->numbers.size, preset->numbers.speed);
            id = RS_fxSpawnFireBurst(0, &place, params, 1, 0, 0.0f);
            if (id != -1 && RS_genericSoundsIsOn() && !RS_genericSoundsHas(preset)) {
                RS_eventTurnOnAtPlace(place.transform, "generic_fire");
                RS_genericSoundsAdd(preset);
            }
            break;
        }
        case PRESET_EFFECT_SMOKE: {
            FXPARAM_Smoke *params = RS_smokeParamsCopy(PRESET_SETTINGS(smoke_presets, preset->numbers.preset));
            RS_smokeParamsScale(params, preset->numbers.size, preset->numbers.speed);
            id = RS_fxSpawnSmoke(0, place, params, 1);
            if (id != -1 && RS_genericSoundsIsOn() && !RS_genericSoundsHas(preset)) {
                RS_eventTurnOnAtPlace(place.transform, "generic_smoke");
                RS_genericSoundsAdd(preset);
            }
            break;
        }
        case PRESET_EFFECT_FIRE_SMOKE: {
            FXPARAM_FIRE_SMOKE *params = RS_fireSmokeParamsCopy(PRESET_SETTINGS(fire_smoke_presets, preset->numbers.preset));
            RS_fireSmokeParamsScale(params, preset->numbers.size, preset->numbers.speed);
            id = RS_fxSpawnFireSmoke(0, place, params, 1, 0);
            if (id != -1 && RS_genericSoundsIsOn() && !RS_genericSoundsHas(preset)) {
                RS_eventTurnOnAtPlace(place.transform, "generic_smoke");
                RS_genericSoundsAdd(preset);
            }
            break;
        }
        case PRESET_EFFECT_STEAM: {
            FXPARAM_Smoke *params = RS_smokeParamsCopy(PRESET_SETTINGS(steam_presets, preset->numbers.preset));
            RS_smokeParamsScale(params, preset->numbers.size, preset->numbers.speed);
            id = RS_fxSpawnSmoke(0, place, params, 1);
            if (id != -1 && RS_genericSoundsIsOn() && !RS_genericSoundsHas(preset)) {
                RS_eventTurnOnAtPlace(place.transform, "generic_steam");
                RS_genericSoundsAdd(preset);
            }
            break;
        }
        }

        PDLSystem *system = PDLManager::RS_getPtrById(id);
        if (system)
            system->RS_preRoll(0.5f, retrace_seconds * 4.0f);
        preset->effect = id;
        preset->unk_58 = 0;
        if (is_triggered)
            preset->state |= PLACED_EFFECT_TRIGGERED;
        if (preset->data)
            preset->data->RS_clearSeconds();
        break;
    }
    case L3D_CLASS_CUSTOM_EFFECT: {
        L3DcustomEffect *custom = static_cast<L3DcustomEffect *>(effect);
        PlacedEffectData *data = custom->data;
        int id = -1;

        PDLManager::RS_remove(custom->effect);
        switch (custom->numbers.kind) {
        case CUSTOM_EFFECT_SPARKS:
            id = RS_fxSpawnCustomSparks(0, place, (const FXPARAM_L3DCustomSparks *)data->param->settings);
            if (id != -1 && RS_genericSoundsIsOn() && !RS_genericSoundsHas(custom)) {
                RS_eventTurnOnAtPlace(place.transform, "generic_sparks");
                RS_genericSoundsAdd(custom);
            }
            break;
        case CUSTOM_EFFECT_EXPLOSION:
            RS_fxSpawnCustomExplo(object, &place, (const FXPARAM_L3DCustomExplo *)data->param->settings);
            custom->state = PLACED_EFFECT_IS_OVER;
            RS_eventPlayAtPlace(place.transform, "generic_small_xplo");
            break;
        case CUSTOM_EFFECT_DEBRIS: {
            Transform box_transform;
            if (custom->numbers.box) {
                L3DeffectBox *box = static_cast<L3DeffectBox *>(RS_l3dFromHandle(custom->numbers.box));
                if (box) // BUG: else box_transform is not set
                    box_transform = box->transform;
            } else
                RS_transformReset(&box_transform);
            id = RS_fxL3DDebris(place.transform, &box_transform, (const FXPARAM_L3DCustomDebris *)data->param->settings);
            if (id != -1)
                RS_eventPlayAtPlace(place.transform, "generic_debris");
            break;
        }
        }

        custom->effect = id;
        custom->unk_58 = 0;
        if (is_triggered && custom->state == PLACED_EFFECT_WAITS)
            custom->state = PLACED_EFFECT_TRIGGERED;
        if (custom->data)
            custom->data->RS_clearSeconds();
        break;
    }
    }
}

inline void getMatrix(Matrix34 result, L3Dobject *l3d_obj) { RS_l3dGetMatrix(result, l3d_obj); }

inline void multiply(Matrix34 result, Matrix34 a, Matrix34 b) { PSMTXConcat(result, a, b); }

// Gets all effects of one class in the level data ready when the level starts, and adds them to the list. An effect that moves with an object gets
// its place relative to that object. last: the last effect in the list, 0 at first.
void RS_presetEffectsInit(int object_class, L3Deffect **last)
{
    for (int handle = RS_l3dFindByClass((u16)object_class, 0); handle != 0xffff; handle = RS_l3dFindByClass((u16)object_class, handle)) {
        L3Deffect *effect = static_cast<L3Deffect *>(RS_l3dFromHandle(handle));

        // BUG: without an effect it goes on with a null pointer below.
        if (effect) {
            if (effect->parent_handle) {
                L3Dobject *parent = RS_l3dFromHandle(effect->parent_handle);
                if (parent) {
                    Matrix34 to_parent;
                    Matrix34 matrix;
                    Matrix34 turned;

                    RS_l3dGetMatrix(to_parent, parent);
                    RS_mtxInverseNoScale(to_parent, to_parent);
                    getMatrix(matrix, effect);
                    turned[0][0] = matrix[0][0];
                    turned[1][0] = matrix[1][0];
                    turned[2][0] = matrix[2][0];
                    turned[0][1] = matrix[0][2];
                    turned[1][1] = matrix[1][2];
                    turned[2][1] = matrix[2][2];
                    turned[0][2] = -matrix[0][1];
                    turned[1][2] = -matrix[1][1];
                    turned[2][2] = -matrix[2][1];
                    turned[0][3] = matrix[0][3];
                    turned[1][3] = matrix[1][3];
                    turned[2][3] = matrix[2][3];
                    multiply(matrix, to_parent, turned);
                    RS_l3dSetMatrix(effect, matrix);
                    effect->parent = parent;
                }
            } else
                effect->parent = 0;
        }

        if (*last)
            (*last)->next = effect;
        else
            level_placed_effects.first = effect;
        *last = effect;
        effect->effect = -1;
        PlacedEffectData *data = new PlacedEffectData;
        data->RS_init();
        effect->data = data;
        if (object_class == L3D_CLASS_CUSTOM_EFFECT)
            RS_customEffectInit(static_cast<L3DcustomEffect *>(effect), data);
    }
}

// Gets all effects of one class in the level data ready when the level starts, and adds them to the list. An effect that moves with an object gets
// its place relative to that object. last: the last effect in the list, 0 at first.
void RS_customEffectsInit(int object_class, L3Deffect **last)
{
    for (int handle = RS_l3dFindByClass((u16)object_class, 0); handle != 0xffff; handle = RS_l3dFindByClass((u16)object_class, handle)) {
        L3Deffect *effect = static_cast<L3Deffect *>(RS_l3dFromHandle(handle));

        // BUG: without an effect it goes on with a null pointer below.
        if (effect) {
            if (effect->parent_handle) {
                L3Dobject *parent = RS_l3dFromHandle(effect->parent_handle);
                if (parent) {
                    Matrix34 to_parent;
                    Matrix34 matrix;
                    Matrix34 turned;

                    RS_l3dGetMatrix(to_parent, parent);
                    RS_mtxInverseNoScale(to_parent, to_parent);
                    getMatrix(matrix, effect);
                    turned[0][0] = matrix[0][0];
                    turned[1][0] = matrix[1][0];
                    turned[2][0] = matrix[2][0];
                    turned[0][1] = matrix[0][2];
                    turned[1][1] = matrix[1][2];
                    turned[2][1] = matrix[2][2];
                    turned[0][2] = -matrix[0][1];
                    turned[1][2] = -matrix[1][1];
                    turned[2][2] = -matrix[2][1];
                    turned[0][3] = matrix[0][3];
                    turned[1][3] = matrix[1][3];
                    turned[2][3] = matrix[2][3];
                    multiply(matrix, to_parent, turned);
                    RS_l3dSetMatrix(effect, matrix);
                    effect->parent = parent;
                }
            } else
                effect->parent = 0;
        }

        if (*last)
            (*last)->next = effect;
        else
            level_placed_effects.first = effect;
        *last = effect;
        effect->effect = -1;
        PlacedEffectData *data = new PlacedEffectData;
        data->RS_init();
        effect->data = data;
        if (object_class == L3D_CLASS_CUSTOM_EFFECT)
            RS_customEffectInit(static_cast<L3DcustomEffect *>(effect), data);
    }
}

// Whether a place is in the part of an effect that hurts. distance_squared: gets how far it is from the axis. BUG: the cone starts with end_radius
// and changes by end_radius - start_radius from there, instead of starting with start_radius.
inline int isInEffect(const Transform &transform, const L3DpresetEffectNumbers *numbers, const Vec3 &place, float &distance_squared)
{
    int is_inside = 0;
    Vec3 way;
    way.RS_setDifference(place, transform.position);
    float along = transform.rotation[1].RS_dot(way);

    if (along >= 0.0f && along <= numbers->damage.length) {
        float part = along / numbers->damage.length;
        float radius = (numbers->damage.end_radius - numbers->damage.start_radius) * part + numbers->damage.end_radius;
        Vec3 aside;
        aside.RS_setScaled(transform.rotation[1], along);
        aside.RS_setDifference(way, aside);
        distance_squared = aside.RS_lengthSquared();
        if (distance_squared <= radius * radius)
            is_inside = distance_squared <= numbers->damage.range * numbers->damage.range;
    }
    return is_inside;
}

// Damage that nobody has caused.
inline void setDamage(Message *message, int damage)
{
    message->shot_handle = NO_HANDLE;
    message->sender_handle = NO_HANDLE;
    message->side = 0;
    message->type = 0;
    message->weapon = WEAPON_ID_NONE;
    message->damage = damage;
    message->direction = 0;
    message->hit = 0;
    message->get_laser_info = 0;
}

// Hurts the players that are in an effect that the level data has put somewhere, or runs the effect's script for them.
void RS_presetEffectHurtPlayers(PlacedEffectData *data, const PDLSystem *system, L3DpresetEffect *effect, const L3DpresetEffectNumbers *numbers,
                                int player_count, const int *players, float seconds)
{
    if (!numbers->damage.is_on)
        return;

    for (int i = 0; i < player_count; i++) {
        R3Object *object = RS_handleToObject(players[i]);
        if (!object)
            continue;
        int player = RS_objOwnerPlayerIndex(object);
        if (player < 0)
            continue;

        Vec3 place = object->RS_getSphere()->center;
        float distance = 1.0e37f;
        if (isInEffect(system->transform, numbers, place, distance)) {
            data->player_seconds[player] += seconds;
            if (data->player_seconds[player] < numbers->damage.wait)
                continue;

            int damage;
            if (numbers->damage.is_weaker_outside) {
                // BUG: nobody further away than range gets here, so this is always 1.
                float part = RS_sqrt(distance);
                if (part > 0.0f)
                    part = RS_clamp(numbers->damage.range / part, 0.0f, 1.0f);
                else
                    part = 1.0f;
                damage = fn_8003E6C4(numbers->damage.damage * part);
            } else
                damage = numbers->damage.damage;
            damage = fn_8003E6C4(damage * seconds);
            if (damage > 0) {
                if (!numbers->damage.script || numbers->damage.hurts_with_script) {
                    Message message;
                    setDamage(&message, damage);
                    RS_objectSendMessage(&message, object);
                }
                if (numbers->damage.script)
                    RS_scriptRun(effect->RS_getAddress(numbers->damage.script), 1, effect, effect);
            }
        } else
            data->player_seconds[player] = 0.0f;
    }
}

// Whether a place is in the part of an effect that hurts. distance_squared: gets how far it is from the axis. BUG: the cone starts with end_radius
// and changes by end_radius - start_radius from there, instead of starting with start_radius.
inline int isInEffect(const Transform &transform, const L3DcustomEffectNumbers *numbers, const Vec3 &place, float &distance_squared)
{
    int is_inside = 0;
    Vec3 way;
    way.RS_setDifference(place, transform.position);
    float along = transform.rotation[1].RS_dot(way);

    if (along >= 0.0f && along <= numbers->damage.length) {
        float part = along / numbers->damage.length;
        float radius = (numbers->damage.end_radius - numbers->damage.start_radius) * part + numbers->damage.end_radius;
        Vec3 aside;
        aside.RS_setScaled(transform.rotation[1], along);
        aside.RS_setDifference(way, aside);
        distance_squared = aside.RS_lengthSquared();
        if (distance_squared <= radius * radius)
            is_inside = distance_squared <= numbers->damage.range * numbers->damage.range;
    }
    return is_inside;
}

// Hurts the players that are in an effect that the level data has put somewhere, or runs the effect's script for them. This is for L3DcustomEffect.
void RS_customEffectHurtPlayers(PlacedEffectData *data, const PDLSystem *system, L3DcustomEffect *effect, const L3DcustomEffectNumbers *numbers,
                                int player_count, const int *players, float seconds)
{
    if (!numbers->damage.is_on)
        return;

    for (int i = 0; i < player_count; i++) {
        R3Object *object = RS_handleToObject(players[i]);
        if (!object)
            continue;
        int player = RS_objOwnerPlayerIndex(object);
        if (player < 0)
            continue;

        Vec3 place = object->RS_getSphere()->center;
        float distance = 1.0e37f;
        if (isInEffect(system->transform, numbers, place, distance)) {
            data->player_seconds[player] += seconds;
            if (data->player_seconds[player] < numbers->damage.wait)
                continue;

            int damage;
            if (numbers->damage.is_weaker_outside) {
                // BUG: nobody further away than range gets here, so this is always 1.
                float part = RS_sqrt(distance);
                if (part > 0.0f)
                    part = RS_clamp(numbers->damage.range / part, 0.0f, 1.0f);
                else
                    part = 1.0f;
                damage = fn_8003E6C4(numbers->damage.damage * part);
            } else
                damage = numbers->damage.damage;
            damage = fn_8003E6C4(damage * seconds);
            if (damage > 0) {
                if (!numbers->damage.script || numbers->damage.hurts_with_script) {
                    Message message;
                    setDamage(&message, damage);
                    RS_objectSendMessage(&message, object);
                }
                if (numbers->damage.script)
                    RS_scriptRun(effect->RS_getAddress(numbers->damage.script), 1, effect, effect);
            }
        } else
            data->player_seconds[player] = 0.0f;
    }
}

L3DParam::~L3DParam()
{
    RS_memFree(settings);
    settings = 0;
}

L3DParamSparks::~L3DParamSparks()
{
}

int L3DParamSparks::RS_init(char *name, int preset, const char *custom_name)
{
    settings = (unsigned char *)RS_memAlloc(sizeof(FXPARAM_L3DCustomSparks), 0);
    if (!preset)
        RS_memCopy(settings, PRESET_SETTINGS(custom_sparks_presets, 0), sizeof(FXPARAM_L3DCustomSparks));
    else
        RS_memCopy(settings, PRESET_SETTINGS(custom_sparks_presets, preset - 1), sizeof(FXPARAM_L3DCustomSparks));

    if (!preset)
        sprintf(name, "L3DParamSparks" "_%s", custom_name);
    else
        sprintf(name, "L3DParamSparks" "_Preset%02d", preset);
    L3DParam::RS_loadFromRegistry(name);
    return 1;
}

const L3DParamField *L3DParamSparks::RS_getFields()
{
    return custom_sparks_fields;
}

L3DParamExplo::~L3DParamExplo()
{
}

int L3DParamExplo::RS_init(char *name, int preset, const char *custom_name)
{
    settings = (unsigned char *)RS_memAlloc(sizeof(FXPARAM_L3DCustomExplo), 0);
    if (!preset)
        RS_memCopy(settings, PRESET_SETTINGS(custom_explosion_presets, 0), sizeof(FXPARAM_L3DCustomExplo));
    else
        RS_memCopy(settings, PRESET_SETTINGS(custom_explosion_presets, preset - 1), sizeof(FXPARAM_L3DCustomExplo));

    if (!preset)
        sprintf(name, "L3DParamExplo" "_%s", custom_name);
    else
        sprintf(name, "L3DParamExplo" "_Preset%02d", preset);
    L3DParam::RS_loadFromRegistry(name);
    return 1;
}

const L3DParamField *L3DParamExplo::RS_getFields()
{
    return custom_explosion_fields;
}

L3DParamDebris::~L3DParamDebris()
{
}

int L3DParamDebris::RS_init(char *name, int preset, const char *custom_name)
{
    settings = (unsigned char *)RS_memAlloc(sizeof(FXPARAM_L3DCustomDebris), 0);
    if (!preset)
        RS_memCopy(settings, PRESET_SETTINGS(custom_debris_presets, 0), sizeof(FXPARAM_L3DCustomDebris));
    else
        RS_memCopy(settings, PRESET_SETTINGS(custom_debris_presets, preset - 1), sizeof(FXPARAM_L3DCustomDebris));

    if (!preset)
        sprintf(name, "L3DParamDebris" "_%s", custom_name);
    else
        sprintf(name, "L3DParamDebris" "_Preset%02d", preset);
    L3DParam::RS_loadFromRegistry(name);
    return 1;
}

const L3DParamField *L3DParamDebris::RS_getFields()
{
    return custom_debris_fields;
}

// What an effect of the level data needs while the level runs: at first no player is in it, and it has no settings of its own.
void PlacedEffectData::RS_init()
{
    RS_clearSeconds();
    param = 0;
    is_shared = 1;
}

// Gets everything ready when a level starts that its level data says about effects.
void RS_placedEffectsInit()
{
    L3Deffect *last;

    RS_memClear(&level_placed_effects, sizeof(level_placed_effects));
    last = 0;
    RS_effectBoxesInit();
    RS_presetEffectsInit(L3D_CLASS_PRESET_EFFECT, &last);
    RS_customEffectsInit(L3D_CLASS_CUSTOM_EFFECT, &last);
    RS_hitBoxesInit();
    RS_flakSmokesCreate();
    RS_flakExplosionsCreate();
}

// Every value but 0 becomes 1.
inline int toFlag(int value)
{
    if (value)
        return 1;
    return 0;
}

// Tells the object that was made from some level data, if it is a shield station over Fondor, whether it has sparks.
void RS_fondorShieldStationSetSparks(L3Dobject *l3d_obj, int is_on)
{
    RecordObjectIterator iterator;
    R3Object *object = RS_handleToObject(RS_recordObjectIterFirst(l3d_obj, &iterator));

    if (object) {
        OBJfondorShieldStation *station = dynamic_cast<OBJfondorShieldStation *>(object);
        if (station) {
            station->RS_userEvent(FONDOR_EVENT_SPARKS, toFlag(is_on), 0.0f);
        }
    }
}

// Runs the scripts of all boxes that something was hit in. The effects that they start have no sounds. Always returns 0.
int RS_hitBoxesRunScripts(Message *message)
{
    RS_genericSoundsSetOn(0);
    for (L3DhitBox *box = level_placed_effects.first_hit_box; box; box = box->next) {
        if (RS_l3dCanCreate(box) && RS_pointInTurnedBox(&message->hit->position, &box->transform) && box->script)
            RS_scriptRun(box->RS_getAddress(box->script), 1, box, box);
    }
    RS_genericSoundsSetOn(1);
    return 0;
}

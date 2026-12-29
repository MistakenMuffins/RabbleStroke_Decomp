#include "audio/audio.h"
#include "audio/events.h"
#include "effects/fx_events.h"
#include "effects/impact.h"
#include "hud/target_computer.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "player_craft/player_gun.h"

// Registers an effect event under its name: only this one, as its own list is cut off (see FxEventManager::RS_registerLevelEvents). If the name is there already, the
// event comes second in the list of that, unless is_kept_first is set: then it is not registered.
void FxEventManager::RS_registerEvent(const char *name, FxEvent *event, int is_kept_first)
{
    if (event->is_script & 1) {
        const FxStep *steps = event->steps;

        for (int i = 0; steps[i].op != FX_OP_END; i++) {
            if (steps[i].op == FX_OP_START) {
                RS_setGroupFlags(steps[i].arg.group);
            } else if (steps[i].op == FX_OP_START_IF) {
                RS_setGroupFlags(steps[i].value.group);
                RS_setGroupFlags(steps[i].to_step.group);
            }
        }
    } else {
        RS_setGroupFlags(event->group);
    }

    int index = RS_nameTableFind(&names, name);
    int old_index = index;

    if (old_index == NAME_TABLE_NONE) {
        index = RS_placeListTake(event_places);
        if (index != NAME_TABLE_NONE) {
            if (RS_nameTableAdd(&names, name, index) != NAME_TABLE_NONE) {
                events[index] = event;
                event->next = 0;
            } else {
                RS_placeListGiveBack(event_places, index);
            }
        }
    } else if (!is_kept_first) {
        // BUG: if this is the first event of the list itself, it now follows itself, and FxEventManager::RS_startEvent would never end. That happens
        // to VFX_liftplatformXplo, which is in fx_event_names twice with the same event.
        event->next = events[index]->next;
        events[index]->next = event;
    }
}

// Registers the effect events that the level can use: of each name the one that is only for this level, or else the one for all levels.
void FxEventManager::RS_registerLevelEvents()
{
    FxEventManager *manager = fx_event_manager;

    RS_placeListClear(manager->event_places);
    RS_nameTableClear(&manager->names);

    const char *sound_set = RS_eventsGetLevelName();
    const char *other_level = RS_eventsGetMissionName();

    for (unsigned int i = 0; i < fx_event_name_list.count; i++) {
        FxEvent *first_for_all = 0;
        FxEvent *last_for_all = 0;
        FxEvent *first_for_level = 0;
        FxEvent *last_for_level = 0;

        for (unsigned int j = 0; j < fx_event_name_list.names[i].event_count; j++) {
            FxEvent *event = &fx_event_name_list.names[i].events[j];
            FxEvent **first;
            FxEvent **last;

            if (!RS_stringCompareNoCase(event->level, "all")) {
                first = &first_for_all;
                last = &last_for_all;
            } else if (!RS_stringCompareNoCase(event->level, sound_set) || !RS_stringCompareNoCase(event->level, other_level)) {
                first = &first_for_level;
                last = &last_for_level;
            } else {
                first = 0;
                last = 0;
            }

            // BUG: all events of a name for the same level are linked here, but FxEventManager::RS_registerEvent registers only the first one and
            // drops the others. No name has two events for the same level, though.
            if (first) {
                if (!*last)
                    *first = event;
                else
                    (*last)->next = event;
                event->next = 0;
                *last = event;
            }
        }

        if (first_for_level)
            fx_event_manager->RS_registerEvent(fx_event_name_list.names[i].name, first_for_level, 0);
        else if (first_for_all)
            fx_event_manager->RS_registerEvent(fx_event_name_list.names[i].name, first_for_all, 0);
    }
}

// Starts a group of an effect event: all of its branches, or one that is chosen by chance.
int FxEventManager::RS_startGroup(int action, const EffectPlace *place, R3Object *object, const FxGroup *group)
{
    int has_started = 0;

    if (!group)
        return 0;

    if (group->flags & FX_GROUP_ONE_BRANCH) {
        if (group->flags & FX_GROUP_BY_CHANCE) {
            int chance = RS_randIntMax(100);
            int total_chance = group->branches[0].chance;

            for (unsigned int i = 0; i < group->branch_count; i++) {
                if (chance <= total_chance) {
                    has_started = RS_startParts(action, place, object, group->branches[i].parts);
                    break;
                }
                if (i < group->branch_count - 1)
                    total_chance += group->branches[i + 1].chance;
            }
        } else {
            has_started = RS_startParts(action, place, object, group->branches[(unsigned int)RS_randInt() % group->branch_count].parts);
        }
    } else {
        for (unsigned int i = 0; i < group->branch_count; i++) {
            int branch_has_started = RS_startParts(action, place, object, group->branches[i].parts);

            has_started = (has_started != 0) | (branch_has_started != 0);
        }
    }
    return has_started;
}

// Runs the script of an effect event.
int FxEventManager::RS_runScript(int action, const EffectPlace *place, R3Object *object, const FxStep *steps)
{
    const FxStep *step = steps;

    while (step->op != FX_OP_STOP && step->op != FX_OP_END) {
        switch (step->op) {
        case FX_OP_START:
            RS_startGroup(action, place, object, step->arg.group);
            step++;
            break;
        case FX_OP_START_IF:
            RS_startGroup(action, place, object, (RS_testCondition(place, object, step->arg.number) ? step->value : step->to_step).RS_getGroup());
            step++;
            break;
        case FX_OP_START_PARTS:
            RS_startParts(action, place, object, step->arg.parts);
            step++;
            break;
        case FX_OP_START_PARTS_IF:
            RS_startParts(action, place, object, (RS_testCondition(place, object, step->arg.number) ? step->value : step->to_step).RS_getParts());
            step++;
            break;
        case FX_OP_GOTO:
            step = &steps[step->arg.number];
            break;
        case FX_OP_GOTO_IF:
            if (RS_testCondition(place, object, step->arg.number))
                step = &steps[step->value.number];
            else
                step++;
            break;
        case FX_OP_GOTO_UNLESS:
            if (!RS_testCondition(place, object, step->arg.number))
                step = &steps[step->value.number];
            else
                step++;
            break;
        case FX_OP_GOTO_IF_BIGGER:
            if (RS_isObjectBigger(place, object, step->arg.number, step->value.radius))
                step = &steps[step->to_step.number];
            else
                step++;
            break;
        case FX_OP_GOTO_UNLESS_BIGGER:
            if (!RS_isObjectBigger(place, object, step->arg.number, step->value.radius))
                step = &steps[step->to_step.number];
            else
                step++;
            break;
        case FX_OP_GOTO_IF_BIGGER_INT:
            if (RS_isObjectBigger(place, object, step->arg.number, step->value.number))
                step = &steps[step->to_step.number];
            else
                step++;
            break;
        }
    }
    return 0;
}

// Starts one part of an effect event. It always returns 0.
int FxEventManager::RS_startPart(int, const EffectPlace *place, R3Object *object, const FxPart *part)
{
    switch (part->kind) {
    case FX_EXPLO_AT_OBJ_CENTER:
        RS_fxSpawnExplosions(object, *place, part->settings, 0);
        break;
    case FX_EXPLO_AT_CLSN_P:
        RS_fxSpawnExplosions(0, *place, part->settings, 1);
        break;
    case FX_EXPLO_CLUSTER:
        RS_fxAttachToObject(object, *place, (const FXPARAM_EXPLO_CLUSTER *)part->settings);
        break;
    case FX_GLOW:
        RS_fxSpawnGlow(object, place, (const FXPARAM_GLOW *)part->settings);
        break;
    case FX_GENERIC_SPARKS:
        RS_fxSpawnGenericSparks(object, place, (const FXPARAM_GenericSparks *)part->settings);
        break;
    case FX_INDOOR_PORTAL_HIT:
        RS_fxSpawnIndoorPortalHit(object, place, part->settings, 2);
        break;
    case FX_DEBRIS:
        RS_fxSpawnDebris(object, place, (const FXPARAM_Debris *)part->settings);
        break;
    case FX_SHAPE_DEBRIS:
        RS_fxSpawnShapeDebris(object, place, (const FXPARAM_ShapeDebris *)part->settings);
        break;
    case FX_FINAL_DEBRIS:
        RS_fxSpawnNewDebris(object, place, (const FXPARAM_FinalDebris *)part->settings);
        break;
    case FX_ASTEROID_DEBRIS:
        RS_fxSpawnAsteroidDebris(object, place, (const FXPARAM_ASTEROID_DEBRIS *)part->settings);
        break;
    case FX_BATTLE_DROID:
        RS_fxSpawnBDroidDebris(object, place, (const FXPARAM_BattleDroid *)part->settings);
        break;
    case FX_FIRE_BURST_SHAPE:
        RS_fxSpawnFireBurstShape(object, place, (const FXPARAM_FireBurstShape *)part->settings);
        break;
    case FX_FIRE_BURST:
        RS_fxSpawnFireBurst(object, place, (const FXPARAM_FireBurst *)part->settings, 0, 0, 0.0f);
        break;
    case FX_FIRE_BURST_RING:
        RS_fxSpawnFireBurstRing(object, place, (const FXPARAM_FireBurst *)part->settings);
        break;
    case FX_SMOKE:
        RS_fxSpawnSmoke(object, *place, (const FXPARAM_Smoke *)part->settings, 0);
        break;
    case FX_FIRE_SMOKE:
        RS_fxSpawnFireSmoke(object, *place, (const FXPARAM_FIRE_SMOKE *)part->settings, 0, 0);
        break;
    case FX_MISSILE_SMOKE_TRAIL:
        RS_fxSpawnMissileSmokeTrail(object, place, (const FXPARAM_MissileSmokeTrail *)part->settings);
        break;
    case FX_SHOCKWAVE_3DO:
        RS_fxSpawnShockwave3DO(object, place, (const FXPARAM_Shockwave3DO *)part->settings);
        break;
    case FX_SHOCKSPHERE:
        RS_fxSpawnShocksphere(object, place, (const FXPARAM_Shocksphere *)part->settings);
        break;
    case FX_WATER_RIPPLE:
        RS_fxSpawnWaterRipple(object, place, (const FXPARAM_WaterRipple *)part->settings);
        break;
    case FX_WATER_SPLASH:
        RS_fxSpawnWaterSplash(object, place, (const FXPARAM_WaterSplash *)part->settings);
        break;
    case FX_WATER_PARTICLES:
        RS_fxSpawnWaterParticles(object, place, (const FXPARAM_WaterParticles *)part->settings);
        break;
    case FX_ELECTRIC_DISCHARGE_ION:
        RS_fxSpawnElectroSparks(object, place, (const FXPARAM_ElectricDischargeIon *)part->settings);
        break;
    case FX_CONCUSSION_HIT:
        RS_fxSpawnConcussionBlobs(object, place, (const FXPARAM_ConcussionHit *)part->settings);
        break;
    case FX_SOUND:
        if (object) {
            if (place->message)
                RS_eventPlayFromHitAtObject(object, place->message, (const char *)part->settings);
            else
                RS_eventPlayAtObject(*object, (const char *)part->settings);
        } else if (place->transform) {
            RS_eventPlayAtPlace(place->transform, (const char *)part->settings);
        } else {
            RS_eventPlay((const char *)part->settings);
        }
        break;
    case FX_CON_TRAIL:
        RS_fxSpawnConTrail(object, place, (const FXPARAM_ConTrail *)part->settings);
        break;
    case FX_EXPLO_LIGHT:
        RS_fxSpawnExploLight(object, place, (const FXPARAM_ExploLight *)part->settings);
        break;
    case FX_FOOT_PRINT:
        RS_fxSpawnFootPrint(object, place, (const FXPARAM_FootPrint *)part->settings);
        break;
    case FX_SCORCH_MARK:
        RS_fxSpawnScorchMark(object, place, (const FXPARAM_ScorchMark *)part->settings);
        break;
    case FX_EXPLO_ARRAY:
        RS_fxSpawnExploArray(object, place, (const FXPARAM_EXPLO_ARRAY *)part->settings);
        break;
    case FX_SURFACE_POINT_SPLASH_SCALE:
        RS_fxSpawnDebrisDirtSplash(object, place, (const FXPARAM_SurfacePointSplashScale *)part->settings);
        break;
    case FX_L3D_CUSTOM_SPARKS:
        RS_fxSpawnCustomSparks(object, *place, (const FXPARAM_L3DCustomSparks *)part->settings);
        break;
    case FX_SMOKE_MAVERICK:
        RS_fxSpawnSmokeMaverick(object, place, (const FXPARAM_SmokeMaverick *)part->settings);
        break;
    case FX_IGNORE_LIMITS:
        PDLManager::RS_setCreateOverride(1);
        break;
    case FX_KEEP_LIMITS:
        PDLManager::RS_setCreateOverride(0);
        break;
    }
    return 0;
}

// FxEventManager's constructor.
FxEventManager::FxEventManager()
{
    RS_nameTableInit(&names, NAME_TABLE_SIZE, FX_MAX_EVENTS);
    event_places = RS_placeListCreate(FX_MAX_EVENTS);
    events = new FxEvent *[FX_MAX_EVENTS];
    updater_places = RS_placeListCreate(FX_MAX_UPDATERS);
    updaters = (FxUpdater *)RS_memAlloc(FX_MAX_UPDATERS * sizeof(FxUpdater), 0);
    RS_eventManagerAddHandler(event_manager, RS_fxEventStart);
}

// FxEventManager's destructor.
FxEventManager::~FxEventManager()
{
    RS_eventManagerRemoveHandler(event_manager, RS_fxEventStart);
    RS_placeListDestroy(event_places);
    delete[] events;
    int next;
    for (int place = RS_placeListFirst(updater_places); place != NO_INDEX; place = next) {
        next = RS_placeListNext(updater_places, place);
        delete &updaters[place];
    }
    RS_placeListDestroy(updater_places);
    RS_memFree(updaters);
}

// Works out the flags of a group of an effect event: whether it has branches with a chance, and whether these chances are 100 together.
void FxEventManager::RS_setGroupFlags(FxGroup *group)
{
    if (group->flags & FX_GROUP_ONE_BRANCH)
        return;

    int total_chance = 0;
    int has_chances = 0;

    for (unsigned int i = 0; i < group->branch_count; i++) {
        int chance = group->branches[i].chance;

        if (chance != FX_ALWAYS)
            has_chances = 1;
        if (has_chances)
            total_chance += chance;
    }

    if (has_chances) {
        group->flags |= FX_GROUP_ONE_BRANCH;
        if (total_chance == 100)
            group->flags |= FX_GROUP_BY_CHANCE;
    }
}

// Updates the effects of its own list.
void FxEventManager::RS_update(float seconds)
{
    int next;

    for (int place = RS_placeListFirst(updater_places); place != NO_INDEX; place = next) {
        next = RS_placeListNext(updater_places, place);
        updaters[place].unk_10(seconds);
    }
}

// Starts the effects of an event. AUD::EVENTmanager calls it for each event.
int RS_fxEventStart(const char *event_name, int action, const EffectPlace *place)
{
    return fx_event_manager->RS_startEvent(event_name, action, place);
}

// Starts the effects of an event: all that are registered under its name. Nothing happens when an event is turned off.
int FxEventManager::RS_startEvent(const char *event_name, int action, const EffectPlace *place)
{
    int index = RS_nameTableFind(&names, event_name);
    int has_started = 0;

    if (index != NAME_TABLE_NONE && action != EVENT_TURN_OFF) {
        R3Object *object = RS_getObject(place->owner);

        for (FxEvent *event = events[index]; event; event = event->next) {
            if ((event->is_script & 1) == 0)
                has_started = RS_startGroup(action, place, object, event->group);
            else
                RS_runScript(action, place, object, event->steps);
        }
    }
    return has_started;
}

// Whether an object is bigger than radius: the one that an effect starts at, or the one that has sent the message.
int FxEventManager::RS_isObjectBigger(const EffectPlace *place, R3Object *object, int size_of, float radius)
{
    int result = 0;

    switch (size_of) {
    case FX_SIZE_OF_SENDER:
        if (place->message) {
            R3Object *sender = RS_handleToObject(place->message->sender_handle);

            if (sender) {
                const Sphere *sphere = sender->RS_getSphere();

                if (sphere)
                    result = sphere->radius > radius;
            }
        }
        break;
    case FX_SIZE_OF_OBJECT:
        if (object) {
            const Sphere *sphere = object->RS_getSphere();

            if (sphere)
                result = sphere->radius > radius;
        }
        break;
    }
    return result;
}

// Whether a condition of an effect event is true.
int FxEventManager::RS_testCondition(const EffectPlace *place, R3Object *, u32 condition)
{
    int result = 0;

    switch (condition) {
    case FX_ON_GROUND:
        if (current_level)
            result = !current_level->has_no_landscape;
        break;
    case FX_IN_SPACE:
        if (current_level)
            result = current_level->in_space;
        break;
    case FX_IN_FLIGHT:
        if (current_level)
            result = current_level->has_no_landscape;
        break;
    case FX_AFTER_CLOSE_HIT:
        if (place->message)
            result = place->message->type == MESSAGE_CLOSE_HIT;
        break;
    case FX_AFTER_ROOM_HIT:
        if (place->message && place->message->hit)
            result = place->message->hit->kind == HIT_KIND_ROOM;
        break;
    case FX_ON_BIKE:
        if (current_level)
            result = current_level->is_on_speeder_bike;
        break;
    }
    return result;
}

// Starts all parts of a list of an effect event.
int FxEventManager::RS_startParts(int action, const EffectPlace *place, R3Object *object, const FxPart *parts)
{
    int has_started = 0;

    if (!parts)
        return 0;

    for (; parts->kind != FX_LIST_END; parts++) {
        if (parts->kind != FX_CALL) {
            int part_has_started = RS_startPart(action, place, object, parts);

            has_started = (has_started != 0) | (part_has_started != 0);
        } else {
            R3Object *owner = RS_handleToObject(place->owner);

            if (owner)
                ((FxFunction)parts->settings)(owner, place);
        }
    }
    return has_started;
}

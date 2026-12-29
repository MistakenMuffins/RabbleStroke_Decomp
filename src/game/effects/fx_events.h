#ifndef FX_EVENTS_H
#define FX_EVENTS_H

// Effect events: what the game shows and plays for a name such as "VFX_awingXplo". An event has groups of lists, and a list has parts,
// each with the settings for it. They are all filled in in RS_fxEventsStaticInit.

#include "effects/effect.h"
#include "audio/events.h"

// What a part of an effect is, and with that what its settings are.
enum FxKind {
    FX_EXPLO_AT_OBJ_CENTER = 0, // from here on the settings are the FXPARAM_ struct with the same name
    FX_EXPLO_AT_CLSN_P = 1,
    FX_EXPLO_CLUSTER = 2,
    FX_DEBRIS = 3,
    FX_SHAPE_DEBRIS = 4,
    FX_FINAL_DEBRIS = 5,
    FX_ASTEROID_DEBRIS = 6,
    FX_BATTLE_DROID = 7,
    FX_GENERIC_SPARKS = 8,
    FX_INDOOR_PORTAL_HIT = 9, // RS_fxSpawnIndoorPortalHit: sparks and smoke from something that is hit indoors; no settings
    FX_L3D_CUSTOM_SPARKS = 10,
    FX_FIRE_BURST = 11,
    FX_FIRE_SMOKE = 12,
    FX_FIRE_BURST_SHAPE = 13,
    FX_FIRE_BURST_RING = 14, // RS_fxSpawnFireBurstRing; no event has it
    FX_SMOKE = 15,
    FX_SMOKE_MAVERICK = 16,
    FX_MISSILE_SMOKE_TRAIL = 17,
    FX_CON_TRAIL = 18,
    FX_ELECTRIC_DISCHARGE_ION = 19,
    FX_CONCUSSION_HIT = 20,
    FX_SHOCKWAVE_3DO = 21,
    FX_SHOCKSPHERE = 22,
    FX_WATER_SPLASH = 23,
    FX_WATER_RIPPLE = 24,
    FX_WATER_PARTICLES = 25,
    FX_SOUND = 26, // the settings are the name of a sound event
    FX_EXPLO_LIGHT = 27,
    FX_GLOW = 28,
    FX_FOOT_PRINT = 29,
    FX_SCORCH_MARK = 30,
    FX_SURFACE_POINT_SPLASH_SCALE = 31,
    FX_EXPLO_ARRAY = 32,
    FX_IGNORE_LIMITS = 33, // from here on new particle systems are allowed over the limits
    FX_KEEP_LIMITS = 34, // from here on they are not any more
    FX_CALL = 36, // calls a function with the object and the place
    FX_LIST_END = 37
};

struct FxPart {
    int kind; // an FxKind
    const void *settings;
};

typedef void (*FxFunction)(R3Object *object, const EffectPlace *place); // the settings of FX_CALL

struct FxBranch {
    int unk_0;
    unsigned char chance; // in percent, or FX_ALWAYS
    const FxPart *parts; // up to FX_LIST_END
};
enum { FX_ALWAYS = 255 };

// FxEventManager::RS_setGroupFlags adds the flags when the event is registered: if one of the branches has a chance, only one of them starts.
#define FX_GROUP_ONE_BRANCH 4 // not all of them
#define FX_GROUP_BY_CHANCE 8 // by its chance, which is only so if they add up to 100
struct FxGroup {
    int flags; // FX_GROUP_...
    unsigned int branch_count;
    const FxBranch *branches;
};

// One of the three values of a step.
union FxStepValue {
    u32 number;
    float radius; // of FX_OP_GOTO_IF_BIGGER and FX_OP_GOTO_UNLESS_BIGGER
    FxGroup *group;
    const FxPart *parts;

    FxGroup *RS_getGroup() const { return group; }
    const FxPart *RS_getParts() const { return parts; }
};

// A step of an event that has a script (FxEventManager::RS_runScript). What the values are depends on op.
struct FxStep {
    u32 op;
    FxStepValue arg;
    FxStepValue value;
    FxStepValue to_step;
};

enum FxOp {
    FX_OP_END = -1, // of the script
    FX_OP_STOP = 0,
    FX_OP_START = 1, // starts a group
    FX_OP_START_IF = 2, // one of two groups
    FX_OP_GOTO = 3,
    FX_OP_GOTO_IF = 4,
    FX_OP_GOTO_UNLESS = 5,
    FX_OP_GOTO_IF_BIGGER = 6,
    FX_OP_GOTO_UNLESS_BIGGER = 7,
    FX_OP_GOTO_IF_BIGGER_INT = 8,
    FX_OP_START_PARTS = 9, // a list of parts
    FX_OP_START_PARTS_IF = 10 // one of two lists
};

// What FX_OP_START_IF and the like ask (FxEventManager::RS_testCondition).
enum FxCondition {
    FX_ON_GROUND = 0, // GAME's word at 1708 is 0
    FX_IN_SPACE = 1, // the one at 1712
    FX_IN_FLIGHT = 2, // the one at 1708
    FX_AFTER_CLOSE_HIT = 3, // the message is a MESSAGE_CLOSE_HIT
    FX_AFTER_ROOM_HIT = 4, // GroundHit::kind is HIT_KIND_ROOM
    FX_ON_BIKE = 5 // GAME's word at 1720
};

// Whose size FX_OP_GOTO_IF_BIGGER compares (FxEventManager::RS_isObjectBigger): the radius of its bounding sphere.
enum FxSizeOf {
    FX_SIZE_OF_SENDER = 0, // of who has sent the message, see Message: who has shot
    FX_SIZE_OF_OBJECT = 1
};

// The steps, for the { } of an array of FxStep.
#define FX_END {FX_OP_END}
#define FX_STOP {FX_OP_STOP}
#define FX_START_IF(condition, group, other_group) {FX_OP_START_IF, condition, (int)&group, (int)&other_group}
#define FX_GOTO_IF(condition, step) {FX_OP_GOTO_IF, condition, step}
#define FX_GOTO_UNLESS(condition, step) {FX_OP_GOTO_UNLESS, condition, step}
#define FX_GOTO_IF_BIGGER(size_of, radius, step) {FX_OP_GOTO_IF_BIGGER, size_of, *(int *)&radius, step}
#define FX_START_PARTS(parts) {FX_OP_START_PARTS, (int)parts}
#define FX_START_PARTS_IF(condition, parts, other_parts) {FX_OP_START_PARTS_IF, condition, (int)parts, (int)other_parts}

struct FxEvent {
    const char *level; // the one that it is for: "lvl_" and its name, or "all"
    FxEvent *next; // another one that is registered under the same name, and starts as well (FxEventManager::RS_registerEvent); 0 here
    int is_script; // only its lowest bit counts
    union {
        FxGroup *group;
        const FxStep *steps;
    };
};

// The events of a name: one for all levels, and for some names one for a single level that is taken instead of it there (FxEventManager::RS_registerLevelEvents).
struct FxEventName {
    const char *name;
    unsigned int event_count;
    FxEvent *events;
};

struct FxEventNameList {
    int count;
    FxEventName *names;
};

// Several settings of the same kind, of which each piece takes one by chance. They can be in groups: then an effect takes one of the
// groups, and all of its pieces take theirs from that (FXPDLDebris::RS_emit).
struct FxChoice {
    unsigned char count;
    unsigned char group_size;
    unsigned char group_count; // 0: no groups
    const void *const *settings;
};

// An effect that FxEventManager::RS_update updates. UNUSED: nothing makes one.
struct FxUpdater {
    int unk_0;

    virtual ~FxUpdater();
    virtual void unk_10(float seconds);
};

enum {
    FX_MAX_EVENTS = 2048,
    FX_MAX_UPDATERS = 256
};

// The events of the level by their names; the value of a name is an index for events.
struct FxEventManager {
    NameTable names;
    PlaceList *event_places;
    FxEvent **events; // the first one of each name
    PlaceList *updater_places;
    FxUpdater *updaters; // FX_MAX_UPDATERS

    FxEventManager() NAMED(FxEventManager__ctor);
    ~FxEventManager();
    void RS_registerEvent(const char *name, FxEvent *event, int is_kept_first) NAMED(FxEventManager__RS_registerEvent);
    // registers the events that the level can use; always with fx_event_manager
    void RS_registerLevelEvents() NAMED(FxEventManager__RS_registerLevelEvents);
    int RS_startGroup(int action, const EffectPlace *place, R3Object *object, const FxGroup *group) NAMED(FxEventManager__RS_startGroup);
    int RS_runScript(int action, const EffectPlace *place, R3Object *object, const FxStep *steps) NAMED(FxEventManager__RS_runScript);
    int RS_startPart(int, const EffectPlace *place, R3Object *object, const FxPart *part) NAMED(FxEventManager__RS_startPart);
    void RS_setGroupFlags(FxGroup *group) NAMED(FxEventManager__RS_setGroupFlags); // works out its flags
    void RS_update(float seconds) NAMED(FxEventManager__RS_update); // updates its updaters
    int RS_startEvent(const char *event_name, int action, const EffectPlace *place) NAMED(FxEventManager__RS_startEvent); // starts an event
    // Whether something is bigger than radius. size_of: an FxSizeOf.
    int RS_isObjectBigger(const EffectPlace *place, R3Object *object, int size_of, float radius) NAMED(FxEventManager__RS_isObjectBigger);
    int RS_testCondition(const EffectPlace *place, R3Object *, u32 condition) NAMED(FxEventManager__RS_testCondition); // condition: an FxCondition
    int RS_startParts(int action, const EffectPlace *place, R3Object *object, const FxPart *parts) NAMED(FxEventManager__RS_startParts);
};

// A pointer to an FxChoice where otherwise a pointer to settings is: the lowest bit says which of the two it is.
#define FX_ONE_OF(choice) ((const void *)((unsigned int)&choice | 1))

// Settings where also a pointer to an FxChoice can be: the lowest bit says which of the two it is. group: which one the effect has taken, or below 0
// if none yet; may be 0.
inline const void *RS_chooseSettings(const void *settings, int *group)
{
    if (((unsigned int)settings & 1) == 0)
        return settings;

    const FxChoice *choice = (const FxChoice *)((unsigned int)settings & ~1);
    int index;
    int count = choice->count;

    if (group && choice->group_count) {
        if (*group < 0)
            *group = RS_randIntMax(choice->group_count - 1);
        index = RS_randIntMax(choice->group_size - 1) + choice->group_size * *group;
    } else {
        index = RS_randIntMax(count - 1);
    }
    return choice->settings[index];
}

extern "C" {

extern FxEventNameList fx_event_name_list; // all events of the game
extern FxEventManager *fx_event_manager;

// Registers only this one event: those that follow it in its list are dropped. is_kept_first: not if there is one with this name already. From here
// on object may be 0. They return 0. action: see EVENT_START.
int RS_fxEventStart(const char *event_name, int action, const EffectPlace *place); // the same with fx_event_manager, for AUD::EVENTmanager

// Each starts one kind of part. More of them are in effect.h.
void RS_fxSpawnGlow(R3Object *object, const EffectPlace *place, const FXPARAM_GLOW *params);
void RS_fxSpawnGenericSparks(R3Object *object, const EffectPlace *place, const FXPARAM_GenericSparks *params);
void RS_fxSpawnIndoorPortalHit(R3Object *object, const EffectPlace *place, const void *params, int unk_r6);
int RS_fxSpawnNewDebris(R3Object *object, const EffectPlace *place, const FXPARAM_FinalDebris *params);
void RS_fxSpawnAsteroidDebris(R3Object *object, const EffectPlace *place, const FXPARAM_ASTEROID_DEBRIS *params);
int RS_fxSpawnBDroidDebris(R3Object *object, const EffectPlace *place, const FXPARAM_BattleDroid *params);
void RS_fxSpawnFireBurstRing(R3Object *object, const EffectPlace *place, const FXPARAM_FireBurst *params); // a ring of bursts of fire
void RS_fxSpawnMissileSmokeTrail(R3Object *object, const EffectPlace *place, const FXPARAM_MissileSmokeTrail *params);
void RS_fxSpawnShockwave3DO(R3Object *object, const EffectPlace *place, const FXPARAM_Shockwave3DO *params);
void RS_fxSpawnShocksphere(R3Object *object, const EffectPlace *place, const FXPARAM_Shocksphere *params);
void RS_fxSpawnElectroSparks(R3Object *object, const EffectPlace *place, const FXPARAM_ElectricDischargeIon *params);
void RS_fxSpawnConcussionBlobs(R3Object *object, const EffectPlace *place, const FXPARAM_ConcussionHit *params);
void RS_fxSpawnConTrail(R3Object *object, const EffectPlace *place, const FXPARAM_ConTrail *params);
void RS_fxSpawnExploLight(R3Object *object, const EffectPlace *place, const FXPARAM_ExploLight *params);
void RS_fxSpawnFootPrint(R3Object *object, const EffectPlace *place, const FXPARAM_FootPrint *params);
int RS_fxSpawnExploArray(R3Object *object, const EffectPlace *place, const FXPARAM_EXPLO_ARRAY *params);
void RS_fxSpawnSmokeMaverick(R3Object *object, const EffectPlace *place, const FXPARAM_SmokeMaverick *params);
}

#endif

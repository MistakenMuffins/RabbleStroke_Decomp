#ifndef PLACED_EFFECTS_H
#define PLACED_EFFECTS_H

// The effects that the level data puts somewhere: smoke, steam and fire that a level chooses from a list, and sparks, explosions and debris whose
// settings a level can change in its registry.

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "level_data/level_data.h"
#include "scripts/script.h"

enum {
    PLACED_EFFECT_MAX_PLAYERS = 2,
    PLACED_EFFECT_PRESET_COUNT = 10
};

// L3DpresetEffectNumbers::kind
enum PresetEffectKind {
    PRESET_EFFECT_SMOKE = 0,
    PRESET_EFFECT_FIRE = 1,
    PRESET_EFFECT_FIRE_SMOKE = 2,
    PRESET_EFFECT_STEAM = 3
};

// L3DcustomEffectNumbers::kind
enum CustomEffectKind {
    CUSTOM_EFFECT_SPARKS = 0,
    CUSTOM_EFFECT_EXPLOSION = 1,
    CUSTOM_EFFECT_DEBRIS = 2
};

// L3Deffect::state
enum PlacedEffectState {
    PLACED_EFFECT_WAITS = 0, // until the condition of its level data allows it
    PLACED_EFFECT_TRIGGERED = 1, // a script has turned it on, whatever the condition says
    PLACED_EFFECT_IS_OVER = 2
};

// One setting of the L3DParam classes: how it is called in the registry, and where it is.
struct L3DParamField {
    const char *type; // "f32", "u8" and so on; "bsphere" and "lod" stand for three settings each
    const char *name; // 0 behind the last one
    int offset; // in the settings, in bytes
};

// The settings of a custom effect: a copy of a preset, changed by the registry.
struct L3DParam {
    unsigned char *settings; // see the classes below

    L3DParam() { settings = 0; }
    virtual ~L3DParam();
    // Makes the settings. name: gets the group of the registry; preset: from 1 on, or 0 for one that has settings of its own under custom_name.
    virtual int RS_init(char *name, int preset, const char *custom_name) = 0;
    virtual const L3DParamField *RS_getFields() = 0;
    int RS_loadFromRegistry(const char *name) NAMED(L3DParam__RS_loadFromRegistry); // changes the settings as the registry says; always returns 1
};

struct L3DParamSparks : L3DParam { // FXPARAM_L3DCustomSparks
    virtual ~L3DParamSparks();
    virtual int RS_init(char *name, int preset, const char *custom_name) NAMED(L3DParamSparks__RS_init);
    virtual const L3DParamField *RS_getFields() NAMED(L3DParamSparks__RS_getFields);
};

struct L3DParamExplo : L3DParam { // FXPARAM_L3DCustomExplo
    virtual ~L3DParamExplo();
    virtual int RS_init(char *name, int preset, const char *custom_name) NAMED(L3DParamExplo__RS_init);
    virtual const L3DParamField *RS_getFields() NAMED(L3DParamExplo__RS_getFields);
};

struct L3DParamDebris : L3DParam { // FXPARAM_L3DCustomDebris
    virtual ~L3DParamDebris();
    virtual int RS_init(char *name, int preset, const char *custom_name) NAMED(L3DParamDebris__RS_init);
    virtual const L3DParamField *RS_getFields() NAMED(L3DParamDebris__RS_getFields);
};

// What an effect of the level data needs while the level runs.
struct PlacedEffectData {
    float player_seconds[PLACED_EFFECT_MAX_PLAYERS]; // how long each player has been in it, see L3DeffectDamage::wait
    L3DParam *param; // only of custom effects
    int is_shared; // param is one of the presets in PlacedEffects

    ~PlacedEffectData()
    {
        if (!is_shared) {
            delete param;
            param = 0;
        }
    }

    void RS_clearSeconds()
    {
        for (int i = PLACED_EFFECT_MAX_PLAYERS - 1; i >= 0; i--)
            player_seconds[i] = 0.0f;
    }

    void RS_init() NAMED(PlacedEffectData__RS_init); // sets it up
};

// What an effect does to the players in it: in a part of a cone that opens along the y axis of the effect.
struct L3DeffectDamage {
    int is_on;
    float start_radius; // these two: of the cone, see RS_presetEffectHurtPlayers
    float end_radius;
    float length;
    float wait; // in seconds: how long a player has to be in it until it begins
    float range; // nothing further from the axis counts
    int damage; // in a second
    int is_weaker_outside; // it should be, but see RS_presetEffectHurtPlayers
    int hurts_with_script; // the player is also hurt if there is a script
    int script; // runs in each frame then; in bytes from the start of the L3Deffect, 0: none
};

struct L3DpresetEffectNumbers {
    int kind; // PRESET_EFFECT_...
    int preset; // from 0 on
    int is_repeated; // it starts again when it is over
    float size; // these two: 1 is as in the preset
    float speed;
    L3DeffectDamage damage;
};

struct L3DcustomEffectNumbers {
    int kind; // CUSTOM_EFFECT_...
    int preset; // from 1 on; 0: it has settings of its own under its name
    int is_repeated;
    L3DeffectDamage damage;
    int unk_34;
    unsigned int box; // of CUSTOM_EFFECT_DEBRIS: the handle of the L3DeffectBox that the pieces come from, or 0
};

// An effect in the level data (L3D_CLASS_PRESET_EFFECT and L3D_CLASS_CUSTOM_EFFECT). From parent to data it is only filled in when the level starts.
struct L3Deffect : L3Dobject {
    unsigned char unk_34[0x48 - 0x34];
    L3Dobject *parent; // it moves with the object that is made from this, or 0
    int unk_4c;
    L3Deffect *next;
    int effect; // the handle of what is seen of it now, or -1
    union {
        float time; // while there is an effect: how long it has not been seen. Else its radius when it was seen last, or 0
        int unk_58; // the same: RS_fxTriggerCPunch clears it as a whole number
    };
    int state; // PLACED_EFFECT_...
    PlacedEffectData *data;
    unsigned int unk_64;
    L3DconditionPart condition;
    unsigned int parent_handle; // or 0
};

struct L3DpresetEffect : L3Deffect {
    L3DpresetEffectNumbers numbers;
};

struct L3DcustomEffect : L3Deffect {
    L3DcustomEffectNumbers numbers;
};

// A box whose script runs when something is hit in it (L3D_CLASS_HIT_BOX), see RS_hitBoxesRunScripts.
struct L3DhitBox : L3Dobject {
    unsigned char unk_34[0x3c - 0x34];
    L3DhitBox *next;
    unsigned char unk_40[0x54 - 0x40];
    L3DconditionPart condition;
    int script; // in bytes from the start of the L3DhitBox, 0: none
    Transform transform; // of its middle; the velocity is half its size
};

// A box for the debris of a custom effect (L3D_CLASS_EFFECT_BOX).
struct L3DeffectBox : L3Dobject {
    unsigned char unk_34[0x54 - 0x34];
    Transform transform; // as in L3DhitBox
};

struct PlacedEffects {
    L3Deffect *first;
    L3DParam *sparks[PLACED_EFFECT_PRESET_COUNT]; // these three: the presets that the level uses, made when they are needed first
    L3DParam *explosions[PLACED_EFFECT_PRESET_COUNT];
    L3DParam *debris[PLACED_EFFECT_PRESET_COUNT];
    L3DhitBox *first_hit_box;
};

// Of each preset there is one for levels that are flown, and one for those on the ground.
#define PRESET_SETTINGS(presets, preset) (current_game->has_no_landscape ? (presets)[preset][0] : (presets)[preset][1])

// Works out the transform of a box from its corner, its angles and its size.
inline void RS_l3dGetBoxTransform(Transform &transform, const L3Dobject *box)
{
    Matrix34 matrix;

    RS_mtxFromRotX(matrix, box->rotation[0]);
    RS_mtxRotY(matrix, box->rotation[1]);
    RS_mtxRotZ(matrix, box->rotation[2]);
    RS_mtxGetAxes(matrix, &transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
    transform.velocity.RS_setScaled(box->size, 0.5f);
    transform.position.u.values[0] = box->position.u.values[0] + transform.rotation[0].u.values[0] * transform.velocity.u.values[0]
        + transform.rotation[1].u.values[0] * transform.velocity.u.values[1] + transform.rotation[2].u.values[0] * transform.velocity.u.values[2];
    transform.position.u.values[1] = box->position.u.values[1] + transform.rotation[0].u.values[1] * transform.velocity.u.values[0]
        + transform.rotation[1].u.values[1] * transform.velocity.u.values[1] + transform.rotation[2].u.values[1] * transform.velocity.u.values[2];
    transform.position.u.values[2] = box->position.u.values[2] + transform.rotation[0].u.values[2] * transform.velocity.u.values[0]
        + transform.rotation[1].u.values[2] * transform.velocity.u.values[1] + transform.rotation[2].u.values[2] * transform.velocity.u.values[2];
    transform.scale = 1.0f;
    transform.speed = 0.0f;
}

extern "C" {

extern PlacedEffects level_placed_effects;

extern const FXPARAM_Smoke *const smoke_presets[PLACED_EFFECT_PRESET_COUNT][2];
extern const FXPARAM_Smoke *const steam_presets[PLACED_EFFECT_PRESET_COUNT][2]; // steam
extern const FXPARAM_FireBurst *const fire_presets[PLACED_EFFECT_PRESET_COUNT][2];
extern const FXPARAM_FIRE_SMOKE *const fire_smoke_presets[PLACED_EFFECT_PRESET_COUNT][2];
extern const FXPARAM_L3DCustomSparks *const custom_sparks_presets[PLACED_EFFECT_PRESET_COUNT][2];
extern const FXPARAM_L3DCustomExplo *const custom_explosion_presets[PLACED_EFFECT_PRESET_COUNT][2];
extern const FXPARAM_L3DCustomDebris *const custom_debris_presets[PLACED_EFFECT_PRESET_COUNT][2];

extern const L3DParamField custom_sparks_fields[]; // of L3DParamSparks
extern const L3DParamField custom_explosion_fields[]; // of L3DParamExplo
extern const L3DParamField custom_debris_fields[]; // of L3DParamDebris

int RS_customEffectMakeSettings(PlacedEffectData *data, L3DcustomEffect *effect); // makes the settings of a custom effect, or takes those of a preset
void RS_customEffectInit(L3DcustomEffect *effect, PlacedEffectData *data); // gets one ready that has just been found
void RS_hitBoxesInit(); // gets the hit boxes ready
void RS_effectBoxesInit(); // and the boxes for debris
void RS_presetEffectsInit(int object_class, L3Deffect **last); // these two get all effects of a class ready and add them to the list
void RS_customEffectsInit(int object_class, L3Deffect **last);
// These two hurt the players that are in an effect.
void RS_presetEffectHurtPlayers(PlacedEffectData *data, const PDLSystem *system, L3DpresetEffect *effect, const L3DpresetEffectNumbers *numbers, int player_count,
    const int *players, float seconds);
void RS_customEffectHurtPlayers(PlacedEffectData *data, const PDLSystem *system, L3DcustomEffect *effect, const L3DcustomEffectNumbers *numbers, int player_count,
    const int *players, float seconds);

// Copies of settings, allocated; and what makes them larger and faster.
FXPARAM_FireBurst *RS_fireBurstParamsCopy(const FXPARAM_FireBurst *params);
void RS_fireBurstParamsScale(FXPARAM_FireBurst *params, float size, float speed);
FXPARAM_FIRE_SMOKE *RS_fireSmokeParamsCopy(const FXPARAM_FIRE_SMOKE *params);
void RS_fireSmokeParamsScale(FXPARAM_FIRE_SMOKE *params, float size, float speed);
FXPARAM_Smoke *RS_smokeParamsCopy(const FXPARAM_Smoke *params);
void RS_smokeParamsScale(FXPARAM_Smoke *params, float size, float speed);

}

#endif

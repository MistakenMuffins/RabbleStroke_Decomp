#ifndef OBJECT_H
#define OBJECT_H

#include "models/anim_range.h"
#include "models/model_name.h"
#include "collision/clsn.h"
#include "animation/curve.h"
#include "vehicles/flap.h"
#include "globals.h"
#include "shading/texture_priority.h"
#include "math/vector.h"
#include "weapons/weapon.h"

struct EffectPlace;
struct AnimClip;
struct SimpleShape;
struct Message;
struct R3Object;
struct R3instCallback;
struct PLAYER;
struct NodeCallbackInfo;
struct AstHandler;
struct L3Dobject;
struct L3DcharacterPickup;
struct L3DmpPowerUp;
struct L3DgrapplingHookTarget;
struct L3DionPart;
struct GroundHit;
struct ObjectTreeItem;
struct FXCraftEngineBase;
struct EngineGlows;
struct LightGlow;
struct CraftDust;
struct FXPARAM_ConTrail;
struct CraftDamageSettings;
struct FXPARAM_CraftSurfaceDust;

// The flags of a WObject.
enum {
    OBJECT_UPDATING = 1,
    OBJECT_REMOVE_LATER = 2,
    OBJECT_REMOVED = 4,
    OBJECT_LOCKED = 8,
    OBJECT_UNK_10 = 0x10, // set when it is removed to make room, or together with all others
    OBJECT_NEW = 0x20, // until its first update
    TRANSFORM_CHANGED = 0x40
};

// The types that an object can have, which are the lists that it is in. Those have one type less: from 33 on the numbers are one higher here.
enum {
    GRP_HARMLESS = 0,
    GRP_PLAYER = 1,
    GRP_COCKPIT = 2,
    GRP_SKY = 3,
    GRP_HANGAR = 4,
    GRP_HANGAR_CRAFT = 5,
    GRP_HANGAR_STUFF = 6,
    GRP_CUTSCENE_CHILD_OBJ = 7,
    GRP_PARTICLE_EMITTERS = 8,
    GRP_AI = 9,
    GRP_DESTRUCTIBLE = 10,
    GRP_LASERS = 11,
    GRP_LASERNOZZLES = 12,
    GRP_LASER_ION = 13,
    GRP_LASER_OBJECTS = 14,
    GRP_ROCKETS = 15,
    GRP_BOMBS = 16,
    GRP_BOMBS_TIE = 17,
    GRP_BOMBS_YWING = 18,
    GRP_AI_REBEL_CRAFTS = 19,
    GRP_AI_REBEL_GROUND = 20,
    GRP_AI_REBEL_INSTALLATIONS = 21,
    GRP_AI_IMPERIAL_CRAFTS = 22,
    GRP_AI_IMPERIAL_GROUND = 23,
    GRP_AI_IMPERIAL_INSTALLATIONS = 24,
    GRP_AI_NEUTRAL = 25,
    GRP_WINGMEN = 26,
    GRP_AI_TOWCABLE = 27,
    GRP_AI_AVOID = 28,
    GRP_AI_SPECIAL_FLAG = 29,
    GRP_AI_FLOCK_BLOKE = 30,
    GRP_AI_ATST = 31,
    GRP_DEAD_CHARACTERS = 32, // they lie on the ground: RS_groundFindHeight counts them as ground
    GRP_TARGET_CLASS_REBEL_TROOPER = 33,
    GRP_TARGET_CLASS_REBEL_OFFICER = 34,
    GRP_TARGET_CLASS_REBEL_GROUND_UNIT = 35,
    GRP_TARGET_CLASS_REBEL_WALKER = 36,
    GRP_TARGET_CLASS_IMPERIAL_TROOPER = 37,
    GRP_TARGET_CLASS_IMPERIAL_OFFICER = 38,
    GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT = 39,
    GRP_TARGET_CLASS_IMPERIAL_WALKER = 40,
    GRP_TARGET_CLASS_TEAM1_GROUND_UNIT = 41,
    GRP_BOT_HEARING = 42,
    GRP_RADAR_GREEN = 43,
    GRP_RADAR_RED = 44,
    GRP_RADAR_BLUE = 45,
    GRP_RADAR_SPECIAL = 46,
    GRP_PLY_AIMING_AID = 47,
    GRP_IMPPLY_AIMING_AID = 48,
    GRP_AIMING_AID_TEAM_1 = 49,
    GRP_AIMING_AID_TEAM_2 = 50,
    GRP_AIMING_AID_TEAM_3 = 51,
    GRP_AIMING_AID_TEAM_4 = 52,
    GRP_CAM_COLLIDES = 53,
    GRP_CRAFT_SWITCH = 54,
    GRP_WINGMAN_PLAYER_1_TARGETS = 55,
    GRP_WINGMAN_PLAYER_2_TARGETS = 56,
    GRP_TROOP_TARGETS = 57,
    GRP_TOWCABLE = 58,
    GRP_DOORS = 59,
    GRP_CHASE_CAM = 60,
    GRP_DRAW_IN_TGT_COMP = 61,
    GRP_DRAW_NOT_IN_TGT_COMP = 62,
    GRP_PRE_RENDER = 63,
    GRP_FX_POST_RENDER = 64,
    GRP_FX_PLAYER_POST_RENDER = 65,
    GRP_FX_POST_ORTHOGONAL_RENDER = 66,
    GRP_FX_POST_ORTHOGONAL_RENDER2 = 67,
    GRP_FX_MIRROR_GEOMETRY = 68,
    GRP_FX_SHADOW_RECEIVER = 69,
    GRP_LASER_IONFX = 70,
    GRP_ADD_LIGHTS = 71,
    GRP_BLOKE_DRAW = 72,
    GRP_WALKABLE = 73,
    GRP_CHARACTERS = 74,
    GRP_FOOTSTEPBOX = 75
};

// In affiliation of an R3Object: the side that it is on, 0 at first.
enum {
    SIDE_REBEL = 1,
    SIDE_IMPERIAL = 2,
    SIDE_NEUTRAL = 3,
    SIDE_TEAM_1 = 4, // the teams are for games of two players
    SIDE_TEAM_2 = 5,
    SIDE_TEAM_3 = 6,
    SIDE_TEAM_4 = 7,
    SIDE_8 = 8 // everybody aims at it, and it belongs to no team
};

// A set of object types: one bit for each.
struct ObjectTypes {
    unsigned int bits[3];

    void RS_clear()
    {
        for (unsigned int i = 0; i < 3; i++)
            bits[i] = 0;
    }
    void RS_add(int type) { *(bits + (type >> 5)) |= 1 << (type & 31); }
};

struct WObject;

extern "C" void RS_objectAdd(WObject *object, int type); // gives an object a handle and puts it into the table of all objects

struct WObject {
    int handle; // its handle, see object_table.h
    int priority_node; // its place in the list of its priority
    int id; // its place in the table of all objects
    int type_nodes[16]; // its places in the lists of its types
    ObjectTypes types;
    unsigned char type_count;
    unsigned char priority;
    short hidden_count; // not 0: going through the objects of a type skips it
    short lock_count; // not 0: it cannot be removed yet
    unsigned char unk_5e[0x60 - 0x5e];
    Transform transform;
    int flags;
    int added_frame; // frame_number when it was added, later when it was last updated
    unsigned char unk_ac[0xb0 - 0xac];
    u16 update_time; // in ticks; each new one counts for half
    unsigned char unk_b2[0xbc - 0xb2];
    int model_handle;

    WObject(int type) { RS_objectAdd(this, type); }
    static void *operator new(unsigned int size) NAMED(__nw__7WObjectUi);
    static void operator delete(void *object) NAMED(__dl__7WObjectPv); // also counts how many were freed
    virtual ~WObject();
    virtual void RS_delete();
    virtual void RS_update() NAMED(WObject__RS_update);
    virtual void RS_updateEffects();
    virtual void RS_draw(int mode);
    virtual int RS_changeNodeMatrix(NodeCallbackInfo *info); // for a node of its model (see model.h); returns whether it changed the matrix
    virtual void RS_setTransform(const Transform *transform); // puts it there
    virtual void RS_applyTransform();
    virtual int RS_calcSphere(Sphere *result) NAMED(WObject__RS_calcSphere); // gives the sphere around its model without the transform's effect on its size; returns 0 if there is none
    virtual const Sphere *RS_getSphere() NAMED(WObject__RS_getSphere); // the sphere around its model, in the world; may be 0
    virtual int RS_calcBox(Transform *result) NAMED(WObject__RS_calcBox); // gives the box around its model, in the world; velocity goes from its middle to a corner. Returns 0 if there is none

    // Hides it from everything that goes through the objects of a type, or shows it again.
    void RS_hideFromTypes(int hide) { hidden_count += hide ? 1 : -1; }

    Transform &RS_changeTransform()
    {
        flags |= TRANSFORM_CHANGED;
        return transform;
    }

    const Transform &RS_seeTransform() const { return transform; } // only to read it

    void RS_hide(int hide) { hidden_count += hide ? 1 : -1; } // or shows it again
    int RS_isHidden() { return hidden_count ? 1 : 0; }
    int RS_isLocked() { return lock_count != 0 || (flags & OBJECT_LOCKED); }
    // While it is set up, it cannot be removed.
    void RS_lock() { flags |= OBJECT_LOCKED; }
    void RS_unlock() { flags &= ~OBJECT_LOCKED; }
    int RS_getHandle() const { return handle; }
    int RS_getPriority() const { return priority; } // the most important ones have 15

    // Now, or after its update if it is being updated.
    void RS_remove()
    {
        if (!(flags & OBJECT_UPDATING) && !RS_isLocked()) {
            flags |= OBJECT_REMOVED;
            RS_delete();
        } else {
            flags |= OBJECT_REMOVE_LATER;
        }
    }
};

struct CSEventMessage; // cutscene.h
// The mode of RS_draw.
enum { DRAW_LIGHTS = 6 }; // the objects add their lights (GRP_ADD_LIGHTS)

struct CSObjServices {
    // An event of a cutscene for this object; returns what to do with it from then on, see CS_EVENT_...
    // an object without a use for the event: returns 3
    virtual int RS_csSendEvent(const CSEventMessage *event, int *result) NAMED(CSObjServices__RS_csSendEvent);
    // is_hidden: probably while a cutscene does not show it: its sounds stop then. is_in_cutscene: probably an object of the level that plays in it
    virtual void RS_setHidden(int is_hidden, int is_in_cutscene) NAMED(CSObjServices__RS_csSetFrozen);
};

namespace AUD {

struct EngineSpeedRange {
    float low;
    float high;
};

union ServiceAnswer {
    EngineSpeedRange engine_speeds;
    int material;
};

// What the sounds ask an object.
enum {
    SOUND_QUESTION_ENGINE_SPEEDS = 0, // the speeds between which the sound of its engine changes
    SOUND_QUESTION_MATERIAL = 1 // what it is made of, a SOUND_MATERIAL_...
};

struct OBJservices {
    // question: SOUND_QUESTION_...
    virtual int RS_answerSoundQuestion(int question, ServiceAnswer *answer); // returns 0 if it has none
    virtual void RS_playFootSound(int foot, int is_in_water, int is_down); // the sound of a walker's foot; is_down: 0: it is lifted
    virtual void RS_setSoundOn(int is_on);
};

}

// What node_names points to, the numbered parts of its model: one for each kind of object.
struct NodeNames {
    ModelNameEntry entries[2]; // there can be more of them, up to one with -1 as its group
};

extern const NodeNames hoth_ion_cannon_node_names; // the ion cannon of Hoth
extern const NodeNames tanker_node_names; // the Empire's tanker
extern const NodeNames ralltiir_bridge_node_names; // the bridge of Ralltiir
extern const NodeNames rebel_cruiser_node_names; // the cruiser of the rebels
extern const NodeNames rebel_transport_node_names; // the transport of the rebels
extern const int rebel_cruiser_aim_nodes[1]; // the node of the rebel cruiser that others aim at

// Which rooms an object is in, in a level that is put together from rooms (see portals.h).
struct RoomList {
    unsigned char count; // how many
    unsigned char is_incomplete; // 1: the list is not complete, probably because there are too many
    u16 rooms[11]; // their numbers, probably; -1 at first
};

extern "C" void RS_portalLocationInit(RoomList *rooms); // no room yet

// In target_mode.
enum {
    TARGET_OFF = 0,
    TARGET_CRITICAL = 1,
    TARGET_ENEMY = 2,
    TARGET_FRIENDLY = 3,
    TARGET_PLAYER = 4,
    TARGET_CRITICAL_BLINK = 5,
    TARGET_ENEMY_BLINK = 6,
    TARGET_FRIENDLY_BLINK = 7
};

// In object_flags.
enum {
    OBJECT_INVULNERABLE = 2, // RS_objectChangeHealth then does not change its health (health)
    OBJECT_FLAT_ON_RADAR = 4, // the radars do not show how high it is
    OBJECT_WHITE_ON_RADAR = 8,
    OBJECT_GLANCES_OFF = 0x200, // when it flies into something it turns aside and goes on (RS_roamCheckCrash)
    OBJECT_ON_GROUND = 0x400, // it is one of the GRP_AI_..._GROUND (RS_objectChangeSide), and those that OBJECT_GLANCES_OFF are the craft
    OBJECT_IS_SIMPLE = 0x800, // it only stands there: OBJsimple, a door, an elevator; nothing looks at this
    OBJECT_ION_DISABLED = 0x2000, // an ion weapon has switched it off for a while
    OBJECT_OF_PLAYER_1 = 0x4000, // see RS_objOwnerPlayerIndex
    OBJECT_OF_PLAYER_2 = 0x8000,
    OBJECT_NO_LOCK_ON = 0x10000, // a player on foot does not lock on it
    OBJECT_UNK_20000 = 0x20000, // set by a script command
    OBJECT_NAMED_AIM_NODES = 0x80000, // aim_nodes are the nodes of its model whose names start with "tar"; cleared when it gets others
    OBJECT_USES_PLAYER_MODEL = 0x100000, // set for wingmen (RS_wingmanCreateXWing), but not for the one of the Millenium Falcon; RS_aiSetModel gives it the model of the player's craft
    OBJECT_IS_COUNTED = 0x400000, // it has been counted as destroyed, and its script has run
    OBJECT_HAS_DESTROYED_MODEL = 0x200000 // it has the model of the destroyed object, see RS_simpleObjectSetDestroyedModel
};

// In draw_flags of an R3Object.
enum {
    DRAW_SHADOW = 1, // it has some shadow_flags
    DRAW_REFLECTION = 2, // the water shows it (RS_modelInstanceAddReflection)
    DRAW_FADES = 4, // it gets transparent far away
    DRAW_FADES_NEARER = 8, // the same, but from 45 on instead of 50
    DRAW_ENGINES = 0x20, // it has an FXCraftEngineBase
    DRAW_LATE = 0x40,
    DRAW_SINKS = 0x80, // it is drawn higher or lower by what RS_landscapeGetSink gives for its place
    DRAW_LATE_FOR_PLAYER = 0x100, // with DRAW_ENGINES or DRAW_LATE it is in GRP_FX_PLAYER_POST_RENDER, not in GRP_FX_POST_RENDER
    DRAW_IN_TARGET_COMPUTER = 0x200, // it has a color there, see target_mode
    DRAW_NO_GLOW = 0x400 // its model has MODEL_WITHOUT_GLOW
};

// In shadow_flags of an R3Object, which its model instance gets, too: how it throws a shadow (RS_modelInstanceCastShadow, RS_modelShadesDrawTextures).
enum {
    SHADOW_ON = 1, // always there if there is any shadow
    SHADOW_FAR_DETAIL = 2, // the shadow is drawn from the parts of the model that are for far away
    SHADOW_ONLY_ON_GROUND = 4, // only on the ground, not on the model itself
    SHADOW_SMALL_PICTURE = 8, // it gets one of the second set of shadows of ModelShades, if one is left
    SHADOW_LARGE_PICTURE = 0x10, // it gets one of the first set, and before all others
    SHADOW_SELDOM_REDRAWN = 0x20, // its picture is drawn in every second frame (the interval of RS_modelShadeNeedsRedraw)
    SHADOW_HAS_BACK = 0x40, // with ModelShade::views_with_back
    SHADOW_NEARER = 0x80, // counts as nearer than it is when there are not enough shadows for all models
    SHADOW_NEVER_FLAT = 0x100, // ModelShade::is_never_flat
    SHADOW_ON_OBJECTS = 0x200, // ModelShade::is_on_objects
    SHADOW_NO_GROUND_SEARCH = 0x400,
    SHADOW_IS_BLURRED = 0x800, // with ModelShade::views_with_blur
    SHADOW_ALL = 0xfff
};

// Base class of the objects in a level.
struct R3Object : WObject, CSObjServices, AUD::OBJservices {
    int affiliation; // the side that it is on, see SIDE_...
    int health; // its health; this and the next three: 32767 at first
    int max_health; // the most health that it can have
    short ion_health; // how much it still stands of ion weapons
    short max_ion_health; // the most of that
    R3instCallback *callbacks[4]; // those after the last one are not set, except for a 0 right behind it
    FXCraftEngineBase *engine_effects; // the object itself if it is a ship with engine effects that are drawn, or 0
    Matrix34 matrix; // its transform as a matrix, probably without the size
    ObjectTreeItem *tree_item; // its place among the objects that a search along a line can hit (object_tree.h), or 0
    const NodeNames *node_names;
    const int *aim_nodes; // the nodes of its model that others aim at
    unsigned int aim_node_count;
    u16 draw_flags; // flags for its drawing, see DRAW_...
    u16 shadow_flags; // which shadows it throws; 0: none. Only RS_modelInstanceSetShadowFlags gets it
    unsigned char target_mode; // how the target computer shows it, see TARGET_...; set by RS_objectSetAiMode
    unsigned char is_falling;
    unsigned char unk_136[0x138 - 0x136];
    int object_flags; // flags, such as OBJECT_INVULNERABLE
    RoomList rooms;
    float distance_fade;

    R3Object(int type) NAMED(R3Object__ctor);
    virtual ~R3Object();
    virtual void obj_unk_60();
    virtual int RS_handleMessage(Message *message) NAMED(R3Object__RS_handleMessage); // handles a message
    // 0: a player on foot who runs into it takes no damage (PLAYERactor::RS_handleCollision)
    virtual int RS_getCrashDamage() NAMED(R3Object__RS_getCrashDamage);
    virtual void RS_applyVelocity();
    virtual int RS_chooseAimPoint(const Vec3 *start, const Vec3 *line) NAMED(R3Object__RS_chooseAimPoint); // which of its points to aim at, or -1; line may be 0
    virtual int RS_getAimPoint(int point, Vec3 *position) NAMED(R3Object__RS_getAimPoint); // where that point is; returns 0 if there is no such point
    virtual void RS_setAimNodes(const int *nodes, int count);
    virtual void RS_setAimNode(int node); // the same with a single node
    virtual void RS_showHit(Message *message); // takes the damage of a hit
    virtual int RS_destroyed(Message *message); // something has destroyed it: starts the effects of that
    virtual void RS_leaveFootprint(int foot, int is_down); // leaves the print of a walker's foot
    virtual void RS_userEvent(unsigned int event, int number, float value) NAMED(R3Object__RS_userEvent);
    virtual int RS_answerCondition(int question, int value, float number); // what a script condition asks this object (RS_scriptCondAskObject)
    virtual int RS_ionDisabled(Message *message); // an ion weapon has switched it off; not 0: it needs no sparks and no sound
    virtual void RS_ionEnded(); // that is over
    virtual void obj_unk_d8();
    virtual void obj_unk_e0();
    virtual void RS_draw(int mode);
    virtual void RS_setTransform(const Transform *transform) NAMED(R3Object__RS_setTransform); 
    virtual void RS_applyTransform() NAMED(R3Object__RS_applyTransform);
    // what all objects answer to such a question; returns whether they know it
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer) NAMED(R3Object__RS_answerSoundQuestion);
};

// An object's weapons.
struct WPNbasic {
    WPNbasic *RS_getWeapons() { return this; }

    R3Object *weapon_owner; // the owner, set by RS_weaponsSetOwner

    virtual int RS_fireWeapon(int index) NAMED(WPNbasic__RS_fireWeapon); // returns what the weapon's RS_fire does
    virtual int RS_aimWeapon(int index, const WeaponTarget *target, int kind); // aims it; returns what the weapon's RS_aimAt does
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual unsigned int RS_getWeaponCount();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual float RS_getAmmo(int weapon); // probably what is left of its ammo; the stun gun uses 10 for a shot
    virtual void RS_setAmmo(int weapon, float ammo); // sets that
    virtual int RS_hasUnlimitedAmmo(int weapon); // whether it never runs out of ammo
    // Most classes that are based on it add RS_initWeapons, which sets the weapons up; turrets have their destructor in that place.

    inline void RS_setOwner(R3Object *owner);
};

struct R3instCallback {
    virtual void RS_onModelChanged(); // the object has another model now
};

struct SIMAhandler : R3instCallback {
    R3Object *object;
    AnimClip *animation; // of object, or 0 without one; found by RS_onModelChanged
    float first_frame; // this and the next: the range of the animation
    float last_frame;
    float frame; // passed on to the object by RS_simaUpdateModel
    unsigned char is_changed;
    unsigned char is_enabled;

    SIMAhandler(R3Object *object) NAMED(SIMAhandler__ctor);
    virtual void RS_onModelChanged() NAMED(RS_simaOnModelChanged); // looks the animation up
    virtual void RS_resetModelParts();
};

struct WPNbasicSingleWeapon : WPNbasic {
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual unsigned int RS_getWeaponCount();
    virtual int RS_fireWeapon(int index);
};

extern "C" const int at_at_gun_muzzles[2]; // the muzzles of its laser

struct OBJaTATGunLaser : WPNCtrlSalvoLaser {
    OBJaTATGunLaser(WPNbasic *weapons, int index) : WPNCtrlSalvoLaser(weapons, index, 2, at_at_gun_muzzles) {}
};

struct OBJaTATGunWeapons : WPNbasicSingleWeapon {
    OBJaTATGunLaser laser;

    OBJaTATGunWeapons() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJaTATGunWeapons__RS_init);
};

// The recoil of one muzzle of a laser.
struct LaserMuzzle {
    float recoil; // 0 to 1: how far the recoil has got, the value for a part of the model
    unsigned char is_recoiling;

    LaserMuzzle() NAMED(LaserMuzzle__ctor);

    // Moves the recoil on. Returns 0 if there is none.
    int RS_update(float frame_time, float speed)
    {
        if (!is_recoiling)
            return 0;
        recoil += frame_time * speed;
        if (recoil >= 1.0f) {
            recoil = 0.0f;
            is_recoiling = 0;
        }
        return 1;
    }
};

struct OBJTurretLaser : WPNCtrlSalvoLaser {
    const int *recoil_parts; // the part of the model that moves back for each muzzle; may be 0
    LaserMuzzle *recoils; // one for each muzzle, or 0 without recoil_parts
    SIMAhandler *handler; // of the turret's model, or 0
    int has_blast; // a flash is drawn at the muzzle

    OBJTurretLaser(WPNbasic *weapons, int index, int muzzle_count, const int *muzzles, const int *new_recoil_parts, int new_has_blast)
        NAMED(OBJTurretLaser__ctor);
    virtual void RS_setOwner(R3Object *owner) NAMED(OBJTurretLaser__RS_setOwner); virtual void RS_update();
    virtual ~OBJTurretLaser();
};

struct OBJTurretWeapons : WPNbasicSingleWeapon {
    OBJTurretLaser laser;

    OBJTurretWeapons(int muzzle_count, const int *muzzles, const int *recoil_parts, int has_blast)
        : laser(this, 0, muzzle_count, muzzles, recoil_parts, has_blast)
    {
    }
    virtual ~OBJTurretWeapons() {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
};

extern "C" const int blockade_runner_gun_muzzles[2][2]; // the muzzles of its laser, for each of the two guns

struct OBJblockadeRunnerSlaveGunWeapons : OBJTurretWeapons {
    OBJblockadeRunnerSlaveGunWeapons(int gun) : OBJTurretWeapons(2, blockade_runner_gun_muzzles[gun], 0, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJblockadeRunnerSlaveGunWeapons__RS_init);
};

extern "C" const int academy_aa_turret_muzzles[2][2]; // the muzzles of its laser, for each of the two turrets

struct WPNacademyAABuildingTurrets : OBJTurretWeapons {
    WPNacademyAABuildingTurrets(int turret) : OBJTurretWeapons(2, academy_aa_turret_muzzles[turret], 0, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNacademyAABuildingTurrets__RS_init);
};

extern "C" const int manned_tripod_gun_muzzles[1]; // the muzzle of its laser

struct OBJmannedTripodGunWeapons : OBJTurretWeapons {
    OBJmannedTripodGunWeapons() : OBJTurretWeapons(1, manned_tripod_gun_muzzles, 0, 0) {}
};

struct OBJhothImperialTripodWeapons : OBJmannedTripodGunWeapons {
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJhothImperialTripodWeapons__RS_init);
};

struct OBJhothRebelTripodWeapons : OBJmannedTripodGunWeapons {
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJhothRebelTripodWeapons__RS_init);
};

struct ATATLaser : WPNCtrlLaser {
    LaserMuzzle recoil; // of the head
    AstHandler *animation; // of the walker, or 0

    ATATLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_update(); virtual int RS_fire(); virtual void RS_setMuzzle();
};

struct ATATWeapons : WPNbasicSingleWeapon {
    ATATLaser laser;

    ATATWeapons() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual void RS_initWeapons(R3Object *owner) NAMED(ATATWeapons__RS_init);
};

struct OBJsimple : R3Object {
    L3Dobject *l3d_obj; // the level data that it was made from, or 0
    L3DionPart *ion_part; // the part of l3d_obj about ion weapons, or 0
    float ion_time_left; // in seconds, while it is OBJECT_ION_DISABLED
    int ion_sparks_handle; // its OBJfxIonSparks in that time

    OBJsimple(int type) NAMED(OBJsimple__ctor);
    virtual void RS_init(L3Dobject *l3d_obj); // sets it up from the level data (RS_simpleObjectInit)
    virtual int RS_takeIonHit(Message *message); // it is hit (OBJsimple::RS_takeIonHit)
    // it is destroyed; returns whether its model shows that (OBJsimple::RS_destroy)
    virtual int RS_destroy(Message *message) NAMED(OBJsimple__RS_destroy);
    virtual void RS_update() NAMED(OBJsimple__RS_update); // updates that for one frame
    void RS_free() NAMED(OBJsimple__RS_free); // removes what a simple object has: its place in that list and its model
    virtual void RS_delete() NAMED(OBJsimple__RS_delete); // deletes it, with its model and its place in the level data
    virtual int RS_handleMessage(Message *message) NAMED(OBJsimple__RS_handleMessage);
    virtual int RS_destroyed(Message *message);
};

// What the grappling hook of a player on foot can be shot at.
struct OBJgrapplingHookTarget : OBJsimple {
    OBJgrapplingHookTarget(int type) : OBJsimple(type) {}
    virtual ~OBJgrapplingHookTarget();
};

struct OBJgrapplingHookTargetAI : OBJgrapplingHookTarget {
    int is_hint_shown; // the player sees the hint that he can use the hook, like the next one
    int is_used; // set by OBJgrapplingHookTargetAI::RS_onHookHit
    L3DgrapplingHookTarget *record;

    OBJgrapplingHookTargetAI(int type) : OBJgrapplingHookTarget(type) {}
    virtual void RS_update();
    virtual void RS_init(L3Dobject *l3d_obj);
    void RS_onHookHit() NAMED(OBJgrapplingHookTargetAI__RS_onHookHit); // the hook hits it: runs its script
};

struct OBJacademyRadar : OBJsimple, SIMAhandler {
    OBJacademyRadar(int type) : OBJsimple(type), SIMAhandler(this) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct BalloonFire {
    int effect; // -1: it does not burn now
    float time_left; // until it starts or ends
    int node; // of the engine's model
};

struct OBJbespinBalloonEngine : OBJsimple {
    BalloonFire fires[3];
    unsigned char unk_18c[0x1a4 - 0x18c];

    OBJbespinBalloonEngine(int type) : OBJsimple(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

extern "C" void RS_balloonEngineInitFires(OBJbespinBalloonEngine *engine); // gives its fires their first values
extern "C" void RS_balloonFiresUpdate(OBJbespinBalloonEngine *engine, float seconds); // updates them
extern "C" void RS_balloonEngineEndFires(OBJbespinBalloonEngine *engine); // ends them

// In state of EndorTrap.
enum {
    TRAP_OFF = 0,
    TRAP_WAITS = 1, // until somebody comes and sets it off
    TRAP_SET_OFF = 2
};

// A log that rolls down and crushes what is below it.
struct EndorTrap {
    R3Object *object; // the object that this is a part of
    int flock_handle; // of the OBJflock that goes to it (RS_aiAssignToTrap), or -1
    int member_handle; // the member of the flock that comes to set it off, or -1
    unsigned char state; // see TRAP_...

    EndorTrap(R3Object *object) NAMED(EndorTrap__ctor);
    virtual void RS_getPlace(Vec3 *result); // where to go to set it off
    virtual void RS_go(); // starts it, when it is set off
    virtual void RS_stop(); // it waits for somebody again: a flock has been assigned to it, or the one who has set it off is gone
    virtual void RS_goWithoutFlock(); // it is switched on without a flock
    virtual int RS_canGoAgain(); // whether it can be set off again
};

// One of a stack of logs on Endor.
struct OBJendorRollingLog : OBJsimple, EndorTrap {
    float start_distance; // a player who hits it from nearer than this makes it roll
    float roll_speed; // how far it turns in a frame, in degrees
    int previous_handle; // the log before it in the stack, or -1
    int next_handle; // the one after it, or -1
    int starter_handle; // who made it roll, or -1
    unsigned char is_waiting; // the first log waits until the stack starts to roll
    unsigned char is_rolling;

    OBJendorRollingLog(int type) : OBJsimple(type), EndorTrap(this) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_update();
    static OBJendorRollingLog *RS_create(int type) NAMED(OBJendorRollingLog__RS_create);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_go();
    virtual void RS_stop();
    virtual void RS_goWithoutFlock();
    virtual int RS_canGoAgain();
};

// An effect that covers an object.
struct OBJfxHull : R3Object {
    int object_handle; // the object that it covers
    int is_temporary; // goes away as soon as RS_isNeeded says so
    int draw_mode;

    void RS_set(int object, int temporary, int mode)
    {
        object_handle = object;
        is_temporary = temporary;
        draw_mode = mode;
    }

    OBJfxHull(int type) : R3Object(type) {}
    virtual int RS_isNeeded(R3Object *object); // whether the object still needs the effect
    virtual void RS_setupDraw(R3Object *object, Matrix34 matrix); // where the object's model is drawn with it
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

// Something that the player can pick up to improve a weapon.
struct OBJtechUpgrade : OBJsimple {
    float time_left; // in half seconds, until it goes away; 0: it stays
    int sparks_handle; // its OBJfxIonSparks, or -1

    OBJtechUpgrade(int type) : OBJsimple(type) {}
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
    virtual void RS_showHit(Message *message);
    void RS_pickUp() NAMED(OBJtechUpgrade__RS_pickUp); // the player has it
};

struct OBJsimpleIndestructibleGeneric : OBJsimple {
    OBJsimpleIndestructibleGeneric(int type) : OBJsimple(type) {}
    static OBJsimpleIndestructibleGeneric *RS_create(int type) NAMED(OBJsimpleIndestructibleGeneric__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj) NAMED(OBJsimpleIndestructibleGeneric__RS_init);
    virtual void RS_delete() NAMED(OBJsimpleIndestructibleGeneric__RS_delete); // the same, for those that can't be destroyed
};

struct Material;

enum { ENERGY_BEAM_POINTS = 16 };

// How a beam of energy looks.
struct EnergyBeamLook {
    float width;
    float spread_x; // how large the numbers in points can get; also for y
    float spread_z;
};

// Lightning between two places. It bends at random points, and changes from one set of them to the next. The generators on Endor have three
// of these, and energy bars have four for each of their parts.
struct EnergyBeam {
    Vec3 points[2][ENERGY_BEAM_POINTS]; // how far it is from the straight line; the first and the last one are 0
    unsigned char set; // of points, that it changes to
    float progress; // how far it has changed, 0 to 1
    float jitter; // is added to that, another one in each frame
    float speed; // of progress, per second
    unsigned char is_started;
    EnergyBeamLook look;

    EnergyBeam()
    {
        is_started = 0;
        look.width = 0.04f;
        look.spread_x = 1.0f;
        look.spread_z = 0.02f;
    }
};

// Two of them work together: the energy goes from one to the other.
struct OBJstaticEndorGenerator : OBJsimpleIndestructibleGeneric {
    int other_handle; // the other one, or -1
    unsigned char is_other; // the other one draws the beams
    int number; // the same in both
    float time_left; // seconds until the beams go on or off
    float cycle_time; // how long both take together
    float on_time; // how long they are on
    int is_off;
    unsigned char first_light; // which color the two lights along the beams have, 0 to 7; another one in each frame
    unsigned char second_light;
    EnergyBeam beams[3];

    OBJstaticEndorGenerator(int type) : OBJsimpleIndestructibleGeneric(type) {}
    virtual void RS_update();
    virtual void RS_draw(int mode);
    virtual void RS_delete();
    static int RS_load() NAMED(OBJstaticEndorGenerator__RS_load);
    static int RS_unload() NAMED(OBJstaticEndorGenerator__RS_unload);
    virtual void RS_init(L3Dobject *l3d_obj);
    static OBJstaticEndorGenerator *RS_create(int type) NAMED(OBJstaticEndorGenerator__RS_create);
};

enum { ENERGY_BAR_BEAMS = 4 };
extern "C" {

extern Material energy_beam_material; // for all EnergyBeams: their picture is brightest in the middle
extern unsigned char *energy_beam_pixels; // the pixels of that picture
extern int energy_beam_user_count; // how many things use the two
extern int endor_generator_load_count; // how many times RS_load of the generators has run: only the first one makes the picture of the beams
void RS_energyBeamsInit(); // makes them, if nothing uses them yet
void RS_energyBeamsFree(); // frees them, if nothing else uses them
void RS_energyBeamDraw(EnergyBeam *beam, const Vec3 *from, const Vec3 *to); // draws it
void RS_energyBeamChoosePoints(EnergyBeam *beam); // starts the change to new random points
void RS_energyBeamUpdate(EnergyBeam *beam, float seconds); // updates it
void RS_endorGeneratorSetSoundOn(OBJstaticEndorGenerator *generator, int is_on); // starts or stops the sound of the beams, at both generators
}

// One of the parts of an energy bar.
struct EnergyBarPart {
    Transform ends[2]; // the beams go from one to the other
    EnergyBeam beams[ENERGY_BAR_BEAMS];
    int is_new_frame; // the beams have not been updated in this frame: that is only done when they are drawn
};

struct OBJenergyBar : R3Object {
    EnergyBarPart parts[4];
    unsigned int part_count;

    OBJenergyBar(int type) : R3Object(type) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJenergyBar__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_draw(int mode);
    static OBJenergyBar *RS_create(int type) NAMED(OBJenergyBar__RS_create);
    virtual void RS_delete();
    // returns whether a part is in view, and how opaque it is at that distance
    static int RS_isPartVisible(const EnergyBarPart *part, unsigned char *alpha) NAMED(OBJenergyBar__RS_isPartVisible);
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJenergyBar__RS_load);
};

extern "C" {

extern int energy_bar_count; // how many energy bars there are
extern const NodeNames energy_bar_four_part_node_names; // the names of the models of an energy bar of four parts
extern const NodeNames energy_bar_one_part_node_names; // and of one part
extern const EnergyBeamLook energy_bar_beam_look; // for the beams of energy bars
extern const int energy_bar_end_nodes[4][2]; // for an energy bar of several parts: the nodes of its model where each part starts and ends
void RS_energyBeamsSetupDraw(int alpha); // sets up the graphics chip for beams

}

struct OBJendorCatapultAmmo : OBJsimple {
    int catapult_handle; // what has thrown it

    OBJendorCatapultAmmo(int type) : OBJsimple(type) {}
    virtual void RS_update();
    static OBJendorCatapultAmmo *RS_create(int type) NAMED(OBJendorCatapultAmmo__RS_create); // makes a stone
    virtual void RS_delete();
};

struct L3DhangarDecoration;

struct OBJhangarDecoration : OBJsimple {
    const L3DhangarDecoration *l3d_decoration; // the level data that OBJhangarDecoration::RS_init made it from

    OBJhangarDecoration(int type) : OBJsimple(type) {}
    static OBJhangarDecoration *RS_create(int type) NAMED(OBJhangarDecoration__RS_create);
    virtual void RS_delete();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct OBJyavinLight : OBJsimple {
    OBJyavinLight(int type) : OBJsimple(type) {}
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
};

struct OBJyavinDecoration : OBJsimple {
    OBJyavinDecoration(int type) : OBJsimple(type) {}
    virtual void RS_delete();
};

struct OBJyavinRadarScreen : OBJsimple {
    OBJyavinRadarScreen(int type) : OBJsimple(type) {}
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
};

struct OBJyavinTempleBuilding : OBJsimple {
    OBJyavinTempleBuilding(int type) : OBJsimple(type) {}
    static OBJyavinTempleBuilding *RS_create(int type) NAMED(OBJyavinTempleBuilding__RS_create);
    virtual void RS_delete();
    virtual void RS_init(L3Dobject *l3d_obj);
};

struct OBJsuperStarDestroyer : OBJsimple {
    OBJsuperStarDestroyer(int type) : OBJsimple(type) {}
    static OBJsuperStarDestroyer *RS_create(int type) NAMED(OBJsuperStarDestroyer__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
};

struct OBJbespinGasPlatform : OBJsimple {
    // Its containers, or -1: OBJbespinGasPlatform::RS_init makes them from two different descriptions in the level data.
    int first_container_handles[8];
    int second_container_handles[32];

    OBJbespinGasPlatform(int type) : OBJsimple(type) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    static OBJbespinGasPlatform *RS_create(int type) NAMED(OBJbespinGasPlatform__RS_create);
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJdsExhaust : OBJsimple {
    OBJdsExhaust(int type) : OBJsimple(type) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

// In kind of OBJmawBase, by the name of its model (maw_kinds).
enum {
    MAW_OTHER = 0,
    MAW_BIODOME = 1,
    MAW_REFINERY = 2, // it has a torch
    MAW_DISH_ARRAY = 3,
    MAW_BIG_LANDING = 4,
    MAW_BASE = 5,
    MAW_RAIL = 6,
    MAW_RAIL_HUB = 7
};

struct OBJmawBase : OBJsimple {
    int kind; // see MAW_...
    int torch_effect; // the handle of the fire on a refinery, or -1; so are the next two only for that
    float torch_time; // in seconds, until it starts or ends
    int torch_node; // of its model, where the fire is

    OBJmawBase(int type) : OBJsimple(type), kind(MAW_OTHER) {}
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_update();
};

extern "C" {
void RS_mawTorchInit(OBJmawBase *base); // gives its torch the first values
void RS_mawTorchUpdate(OBJmawBase *base, float seconds); // updates the torch
void RS_mawTorchFree(OBJmawBase *base); // ends it
}

struct OBJds2CoreTower : OBJsimple {
    OBJds2CoreTower(int type) : OBJsimple(type) {}
};

enum { TOW_CABLE_POINTS = 8 }; // where a tow cable can be attached to an object

extern "C" const signed char atat_tow_nodes[TOW_CABLE_POINTS]; // the nodes of the AT-AT's model that these are

// Something that a tow cable can be attached to.
struct TOWcableTarget {
    int has_tow_cable; // one is attached: no other can be

    TOWcableTarget() NAMED(TOWcableTarget__ctor);
    virtual ~TOWcableTarget();
    virtual float RS_getTowPointCount(); // how many points it has for a tow cable, as a float
    virtual int RS_getCameraNode(); // the node of its model that the camera of the tow cable looks at, or -1
    virtual int RS_findTowPoint(const Transform *source, float range, int *nearest_point, int any_direction); // finds the nearest point (OBJaTAT::RS_findTowPoint)
    virtual int RS_getTowPoint(unsigned int index, Vec3 *position); // where a point is in the world. Returns 0 if there is no such point
    virtual void RS_attachTowCable(); // a cable is attached
    virtual void RS_detachTowCable(); // it is off again
    // the cable or a bomb of a snowspeeder (OBJralltiirBombAI::RS_explode) makes it fall; owner_handle: who has done that
    virtual void RS_bringDown(int owner_handle);
    virtual float RS_getTowMaxHeight(); // a snowspeeder that is higher than this loses it
};

struct OBJralltiirBridge : OBJsimple, TOWcableTarget {
    OBJralltiirBridge(int type) : OBJsimple(type) {}
    virtual int RS_findTowPoint(const Transform *source, float range, int *nearest_point, int any_direction);
    virtual float RS_getTowPointCount();
    virtual int RS_getCameraNode();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_showHit(Message *message);
    virtual int RS_getTowPoint(unsigned int index, Vec3 *position);
    virtual float RS_getTowMaxHeight();
};

struct OBJWPNralltiirSDmissile : WPNbasicSingleWeapon {
    WPNCtrlRocket rocket;

    OBJWPNralltiirSDmissile() : rocket(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapon(R3Object *owner) NAMED(OBJWPNralltiirSDmissile__RS_init);
};

struct PHYSICScloth;
struct PHYSICScollisionGame;
struct PHYSICScollisionCylinder;
struct PHYSICSforceSphere;

struct OBJballoonCloth : R3Object, SIMAhandler {
    int unk_174;
    int unk_178;
    PHYSICScloth *cloth; // how it moves; 0 until OBJballoonCloth::RS_makeCloth makes it
    PHYSICScollisionGame *ground; // these two: what the cloth runs into; it does not free them
    PHYSICScollisionCylinder *pole; // around the axis of the cloth, as wide as its first row is at first
    PHYSICSforceSphere *blast; // blows it away for a while, or 0; nothing makes one
    float blast_time; // in seconds
    float life; // the seconds until it is removed
    Vec3 bottom; // where it touches the ground, from its position
    int has_landed;
    Vec3 top;
    Matrix34 **bones; // the matrices of the model's nodes that the cloth moves (balloon_bone_nodes); its own array
    Matrix34 **parent_bones; // the same for the nodes that those hang on (balloon_parent_nodes); 0 if there is none
    int *fire_handles; // objects that move with some of its particles, or 0
    unsigned int fire_count;
    int is_over_nothing; // the level has no ground (PLAYERS_WITHOUT_GROUND)

    OBJballoonCloth(int type) : R3Object(type), SIMAhandler(this) {}
    virtual ~OBJballoonCloth();
    virtual void RS_init();
    virtual void RS_free() NAMED(OBJballoonCloth__RS_free); virtual void RS_reset();
    virtual void RS_start(const Transform *place); // starts it there
    virtual void RS_update();
    void RS_makeCloth() NAMED(OBJballoonCloth__RS_makeCloth); // makes its cloth
    void RS_findBones() NAMED(OBJballoonCloth__RS_findBones); // finds its bones and puts the particles there
    void RS_moveHeldParticles() NAMED(OBJballoonCloth__RS_moveHeldParticles); // moves the particles that are held along with it
    void RS_moveBones() NAMED(OBJballoonCloth__RS_moveBones); // moves its bones to where the particles are
    void RS_moveFires() NAMED(OBJballoonCloth__RS_moveFires); // moves its fires to where the cloth is now
    static OBJballoonCloth *RS_create(int type) NAMED(OBJballoonCloth__RS_create);
    virtual void RS_delete();
    void RS_createModel() NAMED(OBJballoonCloth__RS_createModel); // gives it its model
    void RS_forgetFires() NAMED(OBJballoonCloth__RS_forgetFires); // forgets its fires
};

extern "C" {

// The cloth is a net of 3 rows with 5 particles each, and one more in the middle that they hang on.
enum { BALLOON_CLOTH_ROWS = 3, BALLOON_CLOTH_COLUMNS = 5 };
extern int balloon_bone_nodes[]; // the named nodes of the model that the particles of a balloon's cloth move
extern int balloon_parent_nodes[]; // the ones that those hang on, or -1
extern unsigned int balloon_bone_count; // how many of them
extern const char *balloon_cloth_model_name;
extern const int balloon_fire_particles[]; // the numbers of the particles that the fires of a balloon's cloth move with; -1 at the end
extern const NodeNames balloon_cloth_node_names; // the names for its model
void fn_7F23A5A0(OBJballoonCloth *balloon); // does nothing any more

}

enum { CS_ANIMATION_NONE, CS_ANIMATION_STILL, CS_ANIMATION_PLAYS };

struct OBJcsGeneric : R3Object {
    int animation_mode; // CS_ANIMATION_...
    AnimRange range; // of the animation
    unsigned int loop_count; // of the animation
    float animation_speed;
    float start_frame; // of the animation
    float unk_174; // event 0x8019 sets it
    int unk_178;
    int has_impostor; // CUTSCENE_MAKE_IMPOSTOR changes it
    int stays_on_ground; // CUTEVENT_TYPE_keepObjectOnGround
    int is_level_object; // other_handle is not its own but one of the level
    int was_hidden; // that one was, before the cutscene
    int other_handle; // the object that it stands for, or -1
    Vec3 last_position; // in the last frame
    float last_speeds[6];
    int speed_count; // the next of last_speeds, counted on and on
    int has_engine; // the object that it stands for has one
    unsigned char engine_flags; // what it had before the cutscene
    int spark_handle; // of the ion sparks over it, or -1

    OBJcsGeneric(int type) NAMED(OBJcsGeneric__ctor);
    virtual void RS_init(const struct CSObjectInfo *info, float *first_frame, float *last_frame) NAMED(RS_csObjectInit);

    // Its speed, as the average of the last frames.
    float RS_getAverageSpeed(int count)
    {
        float sum = 0.0f;

        for (int i = 0; i < count; i++)
            sum += last_speeds[i];
        return sum / count;
    }

    virtual void RS_draw(int mode);
};

struct OBJcutsceneMovie : OBJcsGeneric {
    char *movie_name;

    OBJcutsceneMovie(int type) : OBJcsGeneric(type), movie_name(0) {}
    virtual int RS_csSendEvent(const CSEventMessage *event, int *result);
    static OBJcsGeneric *RS_create(int type) NAMED(OBJcutsceneMovie__RS_create); // makes an OBJcutsceneMovie
    virtual void RS_init(const struct CSObjectInfo *info, float *first_frame, float *last_frame);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

// Something that a character can pick up: it jumps out of who has lost it, bounces and stays on the ground. How it does that is in pickup.h.
struct OBJcharacterPickup : R3Object {
    int kind; // PICKUP_..., see pickup.h: which weapon it is
    L3Dobject *l3d_obj; // the level data that it was made from, or 0
    float radius; // of its model: so far above the ground it stays.
    unsigned char is_moving;
    unsigned char has_bounced; // it turns towards the ground from then on
    Vec3 spin_axis;
    float spin_speed; // in degrees per second
    Vec3 ground_normal; // of what it has bounced off
    int bounce_count;

    OBJcharacterPickup(int type) NAMED(OBJcharacterPickup__ctor);
    virtual ~OBJcharacterPickup();
    virtual void RS_init(int kind, const Transform *place) NAMED(OBJcharacterPickup__RS_init); // place may be 0
    virtual void RS_startMoving() NAMED(OBJcharacterPickup__RS_startMoving); // it starts to move
    virtual void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcharacterPickup__RS_initFromLevel);
    virtual void RS_update() NAMED(OBJcharacterPickup__RS_update);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
};

struct OBJcharacterPickupAI : OBJcharacterPickup {
    L3DcharacterPickup *l3d_obj; // the level data that it was made from

    OBJcharacterPickupAI(int type) : OBJcharacterPickup(type) {}
    virtual ~OBJcharacterPickupAI() {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_update();
};

// A shot that bounces between the walls of the trash compactor.
struct BouncingShot {
    int number; // of the laser
    int bounce_count;
};

// Lets shots bounce off an object, up to eight times.
struct WPNLaserDeflect {
    enum { MAX_SHOTS = 32, MAX_BOUNCES = 8 };

    BouncingShot shots[MAX_SHOTS]; // used in a circle
    u16 first;
    u16 end; // the one after the last

    WPNLaserDeflect() NAMED(WPNLaserDeflect__ctor);
};
typedef WPNLaserDeflect ShotDeflector;

extern "C" ShotDeflector saber_shot_deflector; // the shots that light sabers have sent back

// A wall, the floor or a piece of trash of the compactor.
namespace objDSTrashCompactor {

struct OBJDSTrashCompactorChildObject : R3Object, protected ShotDeflector {
    OBJDSTrashCompactorChildObject(int type);
    virtual ~OBJDSTrashCompactorChildObject();
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message) NAMED(objDSTrashCompactor__OBJDSTrashCompactorChildObject__RS_handleMessage);
    virtual void RS_init(const char *model_name);
};

}

struct OBJDSTrashCompactor : R3Object {
    objDSTrashCompactor::OBJDSTrashCompactorChildObject **parts; // ten of them
    AnimRange range; // of its animation
    int is_moving;
    float speed; // 1 over the seconds that its whole way takes
    float progress; // how far it is, from 0 to 1

    OBJDSTrashCompactor(int type) : R3Object(type) {
        parts = new objDSTrashCompactor::OBJDSTrashCompactorChildObject *[10];
        is_moving = 0;
        speed = 1.0f;
        progress = 0.0f;
        for (unsigned int i = 0; i < 10; i++)
            parts[i] = 0;
    }
    virtual ~OBJDSTrashCompactor();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_update();
    static OBJDSTrashCompactor *RS_create(int type) NAMED(OBJDSTrashCompactor__RS_create);
    virtual void RS_delete();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual void RS_draw(int mode);
};

extern "C" int RS_shotDeflectorCountBounce(ShotDeflector *deflector, int number, int *index); // gives the place of a shot in the list; returns 0 if it may not bounce any more
extern "C" void RS_shotDeflectorBounceShot(ShotDeflector *deflector, const Message *message, int handle); // lets a shot bounce; handle: of the object that it has hit
extern "C" void RS_trashCompactorSetMoving(OBJDSTrashCompactor *object, int is_moving);
extern "C" void RS_trashCompactorSetTime(OBJDSTrashCompactor *object, float seconds); // for its whole way

struct OBJWorldDummy : R3Object {
    int (*handlers[4])(const Message *message); // RS_handleMessage hands its messages to them; 0: none

    OBJWorldDummy(int type) : R3Object(type) {}
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
};

extern "C" OBJWorldDummy *world_dummy; // the one that there is, or 0

struct OBJralltiirSDmissile : OBJsimple, OBJWPNralltiirSDmissile {
    float fire_time; // until its next missile, in seconds

    OBJralltiirSDmissile(int type) : OBJsimple(type) {}
    static OBJralltiirSDmissile *RS_create(int type) NAMED(OBJralltiirSDmissile__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_update();
};

// In state of OBJdoor.
enum { DOOR_CLOSED = 0, DOOR_OPENING = 1, DOOR_OPEN = 2, DOOR_CLOSING = 3 };

struct DOORspecfic; // in door.h
struct L3Ddoor;
struct Portal;

struct OBJdoor : R3Object, SIMAhandler {
    DOORspecfic *specific; // what only this kind of door does
    float openness; // 0 to 1
    Portal *portal; // the opening between two rooms that it closes, or 0
    unsigned char is_locked;
    int state; // see DOOR_...
    float opening_speed; // how much of openness in a second
    float closing_speed;

    OBJdoor(int type) : R3Object(type), SIMAhandler(this) {
        object_flags |= OBJECT_IS_SIMPLE;
        specific = 0;
    }
    virtual int RS_open(); // opens it; returns 0 if it can't, because it is locked
    virtual int RS_close(); // closes it, the same way
    void RS_initDoor(const char *model_name, int is_open) NAMED(OBJdoor__RS_initDoor);
    virtual void RS_update() NAMED(OBJdoor__RS_update); // opens or closes it a bit more, for one frame
    static OBJdoor *RS_create(int type) NAMED(OBJdoor__RS_create);
    virtual void RS_delete();
    void RS_free() NAMED(OBJdoor__RS_free); // removes what it has
    virtual int RS_handleMessage(Message *message);
    virtual void RS_showHit(Message *message);
    virtual int RS_csSendEvent(const CSEventMessage *event, int *result);
};

struct OBJdoorAI : OBJdoor {
    L3Ddoor *l3d_door;
    float open_time; // how long it stays open

    OBJdoorAI(int type) : OBJdoor(type), l3d_door(0) {}
    virtual void RS_delete();
    virtual int RS_open();
    virtual int RS_close();
    static OBJdoorAI *RS_create(int type) NAMED(OBJdoorAI__RS_create);
    void RS_initFromLevel(L3Ddoor *l3d_door) NAMED(OBJdoorAI__RS_initFromLevel);
    virtual void RS_update();
};

struct SimpleShape;

enum {
    SHIELD_CORE_PANELS = 32,
    SHIELD_CORE_FLICKERS = 7
};

// The force field between the shield generators around it, in panels from its middle to two neighbors, with a beam to each generator. See
// shield_generator.h.
struct OBJShieldCore : R3Object {
    int count; // how many generators stand around it; there are as many panels
    int spare_count; // so many generators can be off or destroyed before the field is down
    L3Dobject *generators[SHIELD_CORE_PANELS]; // their level data
    int is_down; // too few generators are left
    OBJShieldCore *previous; // in the list that starts with first_shield_core
    OBJShieldCore *next;
    Vec3 beam_place; // where a beam hits the generator, seen from the generator
    int kind; // SHIELD_...
    float beam_size;
    SimpleShape *panels[SHIELD_CORE_PANELS];
    Vec3 corners[SHIELD_CORE_PANELS][3]; // of the panels
    int is_off[SHIELD_CORE_PANELS]; // the generator is off
    int is_flickering[SHIELD_CORE_PANELS]; // the beams of the generator flicker
    float flickers[SHIELD_CORE_FLICKERS]; // random numbers from 0 to 1, new in every frame
    int flicker_index; // the one that is next

    OBJShieldCore(int type) : R3Object(type) {}

    float RS_nextFlicker()
    {
        float flicker = flickers[flicker_index];

        if (++flicker_index == SHIELD_CORE_FLICKERS)
            flicker_index = 0;
        return flicker;
    }

    void RS_init(L3Dobject **ring, int count, const Vec3 *beam_place, int kind, float beam_size, int spare_count) NAMED(OBJShieldCore__RS_init);
    virtual void RS_update();
    virtual void RS_draw(int mode);
    static OBJShieldCore *RS_create(int type) NAMED(OBJShieldCore__RS_create);
    virtual void RS_delete();
    virtual int RS_getCrashDamage();
};

extern "C" {

extern OBJShieldCore *first_shield_core; // the first one
// Whether a line, or a ball that moves along it, hits one of their panels: for RS_collideAddTest.
int RS_rayHitsShieldCores(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
int RS_sweepHitsShieldCores(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit);

}

// In step of OBJmonsterLaser: what it does as soon as step_time is over.
enum {
    MONSTER_LASER_WAITS = 0, // the small lasers fire
    MONSTER_LASER_CHARGES = 1,
    MONSTER_LASER_FIRES = 2, // the big one fires, for as long as step 3 lasts
    MONSTER_LASER_ENDS = 3
};

enum { MONSTER_LASER_SMALL_COUNT = 3 };

// The superlaser of the level W_04_Omega4: a big laser, and up to three small ones that fire at a point in front of it first. All four are objects of
// this class; only the big one does something.
struct OBJmonsterLaser : R3Object {
    int is_big;
    int big_laser; // a small one: the handle of the big one, or -1
    int small_lasers[MONSTER_LASER_SMALL_COUNT]; // the big one: the handles of the small ones, or -1
    Vec3 meeting_point; // where the shots of the small ones meet
    unsigned char has_meeting_point;
    unsigned char waits_for_event; // it only fires when a script says so
    unsigned char is_told_to_fire;
    unsigned char is_off; // a small one: a script has switched it off
    unsigned char is_in_cutscene;
    unsigned char is_drawn;
    int step; // MONSTER_LASER_...
    float step_time; // seconds until the next one

    OBJmonsterLaser(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(OBJmonsterLaser__RS_draw);
    virtual void RS_userEvent(unsigned int event, int value, float number) NAMED(OBJmonsterLaser__RS_userEvent);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJmonsterLaser__RS_initFromLevel);
    virtual void RS_delete();
    virtual void RS_update();
    static OBJmonsterLaser *RS_create(int type) NAMED(OBJmonsterLaser__RS_create);
    int RS_rayHits(const Vec3 *start, const Vec3 *direction, float length, int, GroundHit *hit) NAMED(OBJmonsterLaser__RS_rayHits); // the same for a laser
    int RS_sweepHits(const Vec3 *start, const Vec3 *direction, float length, float, int, GroundHit *hit) NAMED(OBJmonsterLaser__RS_sweepHits);
};

struct OBJwaterfall : R3Object {
    Matrix34 texture_matrices[4]; // how each of its textures lies on it; OBJwaterfall::RS_update moves them on. The last one is for how much it distorts what
                                  // is behind it
    float first_shift;
    float second_shift;
    float third_shift;
    float first_speed;
    float foam_second_speed;
    float foam_third_speed;
    float plain_second_speed;
    float plain_third_speed;
    float first_scale;
    float foam_second_scale;
    float foam_third_scale;
    float plain_second_scale;
    float plain_third_scale;
    float foam_third_offset;
    float plain_third_offset;
    float distortion_shift_x;
    float distortion_shift_y;
    float distortion_angle;
    int has_foam; // it has a second layer of water, with a texture of its own.
    Color color; // multiplied with the light that falls on it
    unsigned char texture_strength; // these three go into the alpha of the graphics chip's color registers
    unsigned char foam_strength; // with the second layer
    unsigned char plain_strength; // without it
    unsigned char spray_count; // how many places its model has for spray
    int effect; // the spray: its handle, or -1

    OBJwaterfall(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(OBJwaterfall__RS_draw);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJwaterfall__RS_initFromLevel);
    virtual void RS_update();
    static OBJwaterfall *RS_create(int type) NAMED(OBJwaterfall__RS_create);
    virtual void RS_delete();
    virtual void RS_setSoundOn(int is_on);
};

// How a light saber starts.
struct LightSaberParams {
    int color; // 0 green, 1 red, 2 blue
    float length; // 0 when it is off
    float width; // half of it
    float light_strength; // of the light that it gives; 0: none
    float light_size;
    const Transform *place;
};

struct WPNLightSaber : R3Object {
    int color; // this and those up to light_size: see LightSaberParams
    float length;
    float width; // half of it
    Color tint; // only its opacity is used
    float noise_place; // where in the noise its picture starts, from 0 to 1
    float light_strength;
    float light_size;
    Matrix34 history[20]; // where it was in the last pictures; for the trail
    unsigned char newest; // which one of history is the newest
    int is_shown;

    WPNLightSaber(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(WPNLightSaber__RS_draw);
    virtual void RS_init(const LightSaberParams *params) NAMED(WPNLightSaber__RS_init); // starts it
    static WPNLightSaber *RS_create(int type) NAMED(WPNLightSaber__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
};

struct PHYSICScloth;
struct PHYSICScollisionGame;
struct PHYSICScollisionCylinder;
struct PHYSICSforceSpring;
struct PHYSICSforceATAT;

// In flags of OBJtowCable.
enum {
    TOW_CABLE_IS_ATTACHED = 1,
    TOW_CABLE_UNK_2 = 2 // set and cleared together with it
};

enum { TOW_CABLE_LEGS = 4 }; // of the walker

// The cable that a snowspeeder winds around the legs of a walker. It is a row of particles with springs between them.
struct OBJtowCable : R3Object {
    PLAYER *player; // who flies the snowspeeder
    int unk_15c;
    int is_hidden;
    int flags; // TOW_CABLE_...
    PHYSICScloth *cloth; // its particles
    PHYSICScollisionGame *ground; // these are what the particles collide with
    PHYSICScollisionCylinder *body; // of the walker; 0: nothing makes it
    PHYSICScollisionCylinder *legs[TOW_CABLE_LEGS];
    float attached_time; // in seconds
    unsigned int max_particle_count;
    unsigned int particle_count; // how many are reeled out
    float segment_length; // between two particles
    float range; // the snowspeeder has to stay this near
    int target_handle; // the walker, or -1
    int *target_points; // for each particle: the point of the walker where it is attached, or -1
    PHYSICSforceSpring **springs; // each one is between a particle and the next
    int spring_count;
    PHYSICSforceATAT *walker_force; // 0: nothing makes it
    Vec3 last_place; // of the newest particle
    Transform last_start; // what RS_getStart gave in the last frame
    unsigned int round_count; // how often the snowspeeder has flown around the walker
    int direction; // 1 or -1: the way that it flies around the walker; 0: not clear yet
    int side; // of the walker: which of four it is at now
    int first_side; // where it started
    float trip_time; // in seconds, until the show of the falling walker is over
    int camera_id; // that shows how the walker falls, or -1
    int is_hint_shown; // that the player is near enough to use it, or has to fly around the walker

    OBJtowCable(int type) : R3Object(type), player(0), is_hint_shown(0) {}
    virtual ~OBJtowCable();
    virtual int RS_init(PLAYER *player);
    virtual void RS_free() NAMED(OBJtowCable__RS_free); // releases what it holds
    virtual void RS_reset(); // it is not attached to anything
    virtual void RS_createRope(); // makes its particles, springs and collision objects
    virtual PLAYER *RS_getOwner(); virtual PLAYER *RS_getPlayer(); // both give player
    virtual int RS_findTarget(); // the handle of the nearest walker that it could be attached to, or -1
    virtual void RS_attachParticle(int particle, int point); // attaches a particle to a point of the walker
    virtual void RS_updateAttachedParticles(); // lets those that are attached follow their points
    virtual void RS_attach(int target_handle, int point); // it is shot at a walker
    virtual void RS_letGo(int is_wound); // lets go of the walker; is_wound: which then falls
    virtual int RS_needsParticle(); // whether the snowspeeder is so far away that it needs one more particle
    virtual void RS_addParticle(); // adds one
    virtual void RS_updateLegs(); // moves the collision objects to the legs of the walker
    virtual void RS_getTargetAngles(Vec3 *angles); // which way the nearest walker is, for the sight
    virtual int RS_hideCable(int hide) NAMED(OBJtowCable__RS_hide); // hides it or shows it again
    virtual void RS_loadMaterial(); // loads its texture and sets up its material
    virtual unsigned int RS_getMaxParticleCount(); // max_particle_count
    virtual unsigned int RS_getParticleCount(); // particle_count
    virtual float RS_getSegmentLength(); // segment_length
    virtual unsigned int RS_getSpringCount(); // spring_count
    virtual Transform *RS_getStart(); // where it comes out of the snowspeeder
    virtual Transform *RS_getLastStart(); // last_start
    virtual int RS_isLowEnough(); // whether the snowspeeder is lower than the highest point of the walker
    virtual int RS_updateRounds(); // looks how far around the walker the snowspeeder is; returns 0 if it must let go
    virtual void RS_updateRope(); // moves the particles for one frame
    virtual void RS_startCamera(); // changes to the camera that shows it
    virtual void obj_unk_1c0(); virtual void RS_endCamera(int unused); // back to the usual camera
    virtual int RS_isWalkerFalling(); // whether it has let go of a walker that falls
    virtual void RS_startWalkerFall(); // starts the show of the falling walker
    virtual void RS_updateWalkerFall(); // for one frame of that
    virtual void RS_endWalkerFall(); // ends it
    virtual void RS_shootAt(int target_handle, int point); // it is shot at a walker, with all particles that it needs to reach it

    int RS_isAttached() { return flags & TOW_CABLE_IS_ATTACHED; }

    // In tow_cable.h.
    inline void RS_enableCollisions(int is_enabled); // with the walker
    inline void RS_freeParticles(); // lets go of all of them, except for the first one
    virtual void RS_update();
    void RS_updateHint() NAMED(OBJtowCable__RS_updateHint); // shows or hides the hint for the player
    void RS_drawRope() NAMED(OBJtowCable__RS_drawRope); // draws the cable as a band
    static OBJtowCable *RS_create(int type) NAMED(OBJtowCable__RS_create);
    virtual void RS_delete();
    void RS_endDraw() NAMED(OBJtowCable__RS_endDraw); // does nothing
    void RS_setupDraw() NAMED(OBJtowCable__RS_setupDraw); // sets up the graphics chip for that
    virtual void RS_draw(int mode);
};

// The same for a snowspeeder that no player flies. It has no player.
struct OBJminiTowCable : OBJtowCable {
    int owner_handle; // the snowspeeder, or -1
    int owner_node; // of its model: where the cable starts
    int has_let_go;

    OBJminiTowCable(int type) : OBJtowCable(type) {}
    virtual void RS_attach(int target_handle, int point);
    virtual void RS_letGo(int is_wound);
    virtual void RS_update();
    // Shoots one from a snowspeeder at a walker. -1 for the node: the first one; for the target and its point: the nearest walker, the best of its points.
    void RS_shoot(int owner_handle, int target_handle, int owner_node, int point) NAMED(OBJminiTowCable__RS_shoot);
    virtual int RS_isWalkerFalling();
    virtual Transform *RS_getStart();
    static OBJminiTowCable *RS_create(int type) NAMED(OBJminiTowCable__RS_create);
    virtual void RS_delete();
    virtual void RS_reset();
    virtual int RS_needsParticle();
    virtual int RS_hideCable(int hide) NAMED(OBJminiTowCable__RS_hide);
};

struct TextureFile;

extern "C" {

extern TextureFile *tow_cable_texture; // the texture of the tow cables, or 0
extern int tow_cable_count; // how many tow cables there are

}

struct OBJbespinGasContainer : OBJsimple {
    OBJbespinGasContainer(int type) : OBJsimple(type) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJbespinBalloon : OBJsimple {
    OBJbespinBalloon(int type) : OBJsimple(type) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJds2Core : OBJsimple {
    OBJds2Core(int type) : OBJsimple(type) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJacademySearchLight : OBJsimple, SIMAhandler {
    OBJacademySearchLight(int type) : OBJsimple(type), SIMAhandler(this) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJacademyShuttlePlatform : OBJsimple, SIMAhandler {
    OBJacademyShuttlePlatform(int type) : OBJsimple(type), SIMAhandler(this) {}
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

extern "C" const NodeNames academy_aa_building_node_names;

struct OBJacademyAABuilding : OBJsimple {
    OBJacademyAABuilding(int type) : OBJsimple(type) { node_names = &academy_aa_building_node_names; }
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

// A piece of a ship that was shot down, or of the wing of a TIE that has broken into pieces.
struct OBJcraftDebris : R3Object {
    int sparks; // the lightning on it, or -1 (RS_ionSparksAdd)
    Vec3 spin_axis;
    float spin_speed; // in degrees per second
    Quaternion turn; // in space: how the way that it flies changes in one frame
    float time_left; // in seconds
    float sparks_time; // the lightning starts when so many seconds are left
    unsigned char unk_184[0x188 - 0x184];
    int is_in_space; // it does not fall

    OBJcraftDebris(int type) : R3Object(type) {}
    virtual void RS_update();
    static OBJcraftDebris *RS_create(int type) NAMED(OBJcraftDebris__RS_create);
    virtual void RS_delete();
    void RS_init(const Transform *place, const char *model_name, float seconds, float sparks_time, int is_in_space, int has_smoke) NAMED(OBJcraftDebris__RS_init);
};

struct OBJtree : R3Object {
    OBJtree(int type) : R3Object(type) {}
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
};

// What happens to an OBJtreeAI that was hit.
enum { TREE_EXPLODES = 0, TREE_FALLS = 1 };

struct OBJtreeAI : OBJtree {
    int has_own_model; // from the level data
    unsigned char is_placed; // it stands there from the start, and nothing here happens to it
    unsigned char is_hit; // it was one of the landscape's trees; OBJtreeAI::RS_onHit decides what happens to it
    u16 tree_number; // of the landscape's kinds of trees: which model it is drawn with
    float height;
    L3Dobject *l3d_obj;
    float time; // until it is gone, in seconds
    unsigned char alpha; // it fades out in the last second
    unsigned char has_hit_player;
    int state; // TREE_...
    union {
        Vec3 explosion_place; // these go upwards
        Vec3 axis; // that it turns around as it falls
    };
    union {
        float explosion_wait; // until the next one
        float angle; // how far it has fallen, in degrees
    };
    float turn_speed;
    int has_landed;

    OBJtreeAI(int type) : OBJtree(type) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJtreeAI__RS_initFromLevel);
    virtual void RS_update();
    void RS_onHit(int tree_number, float height, int kind, Message *message) NAMED(OBJtreeAI__RS_onHit);
    static OBJtreeAI *RS_create(int type) NAMED(OBJtreeAI__RS_create);
    virtual void RS_delete();
    virtual void RS_draw(int mode);
    // makes a tree that was hit into an object
    static void RS_createFromHit(int tree_number, const Vec3 *position, float height, int kind, Message *message) NAMED(OBJtreeAI__RS_createFromHit);
};

// Something that carries a tripod gun.
struct OBJtripodCarry : R3Object {
    OBJtripodCarry(int type) : R3Object(type) {}
    virtual void RS_delete();
    virtual int RS_destroyed(Message *message);
};

struct OBJhothTripodImperialCarry : OBJtripodCarry {
    OBJhothTripodImperialCarry(int type) : OBJtripodCarry(type) {}
};

// The nodes of a model that a StationBeam goes through.
struct StationBeamNodes {
    unsigned int count;
    const int *nodes;
};

struct OBJbakaraSpaceStation;

// A force field of the space station of Bakura: a plane between some nodes of its model, with a beam from each node to the next (RS_stationBeamDraw). Nothing
// can fly through it.
struct StationBeam {
    int is_used;
    const StationBeamNodes *nodes;
    OBJbakaraSpaceStation *station;
    SimpleShape *shape; // the plane; 0 until it is drawn for the first time
    Vec3 points[4]; // where the nodes are

    StationBeam() NAMED(StationBeam__ctor);
    ~StationBeam();

    void RS_set(const StationBeamNodes *new_nodes, OBJbakaraSpaceStation *new_station)
    {
        nodes = new_nodes;
        station = new_station;
        shape = 0;
        is_used = 1;
    }
    void RS_update() {} // nothing
};

enum { STATION_BEAM_COUNT = 4, STATION_OBJECT_COUNT = 20 };

struct OBJbakaraSpaceStation : R3Object {
    Color beam_color;
    StationBeam beams[STATION_BEAM_COUNT];
    int gun_handles[STATION_OBJECT_COUNT]; // handles of objects that belong to it, or -1; probably its guns

    OBJbakaraSpaceStation(int type) : R3Object(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

// Something that the player can pick up to get health back.
struct OBJhealthPack : OBJsimple {
    float reach; // a player nearer than this and his own radius picks it up
    float seconds_since_pickup; // 0: it is still there. It shrinks and goes away after one second.

    OBJhealthPack(int type) : OBJsimple(type) {}
    virtual ~OBJhealthPack();
};

struct OBJhealthPackAI : OBJhealthPack {
    OBJhealthPackAI(int type) : OBJhealthPack(type) {}
    virtual void RS_update();
    virtual void RS_init(L3Dobject *l3d_obj);
};

// What an OBJmpPowerUp gives to a player.
enum {
    POWER_UP_LIFE = 0,
    POWER_UP_HEALTH = 1,
    POWER_UP_WEAPON = 2, // his second weapon is full again
    POWER_UP_WINGMAN = 3,
    POWER_UP_NONE = 4,
    POWER_UP_KIND_COUNT = 4
};

// In step of OBJmpPowerUp.
enum {
    POWER_UP_WAITS = 0, // for its delay
    POWER_UP_SHOWN = 1,
    POWER_UP_ENDS = 2 // it only comes once: it is removed as soon as it has shrunk
};

enum { POWER_UP_PLACE_COUNT = 5 }; // the level data has a list of so many kinds

// Something that a player gets in a game of two players: a place where different things appear in turn, drawn with glowing lines.
struct OBJmpPowerUp : R3Object {
    int kind; // POWER_UP_...
    int next_kind; // it changes to this once it has shrunk
    Color color; // its lines change between this one and other_color
    Color other_color;
    Color core_color; // of the thinner lines in the middle of the others
    float growth; // how large it is, from 0 to 1. Below 0: it shrinks
    float angle; // it turns around
    float size;
    float wait_time; // seconds until the next one appears
    unsigned int index; // the place of the next one in order
    unsigned int shown_count; // how many of them have been shown since the list was started or shuffled
    unsigned char order[POWER_UP_PLACE_COUNT]; // the places in the list of the level data
    int step; // POWER_UP_WAITS...
    unsigned char unk_190[0x198 - 0x190];
    L3DmpPowerUp *record;

    OBJmpPowerUp(int type) : R3Object(type) {}

    inline void RS_clear(); // in OBJmpPowerUpAI::RS_initFromLevel
    void RS_animate() NAMED(OBJmpPowerUp__RS_animate); // lets it grow or shrink, and turns it
    virtual void RS_draw(int mode);
    void RS_shuffle() NAMED(OBJmpPowerUp__RS_shuffle); // shuffles order
};
extern "C" const char *const power_up_model_names[]; // their models, by kind
extern "C" const Color power_up_color; // the three colors of all of them
extern "C" const Color power_up_other_color;
extern "C" const Color power_up_core_color;

struct OBJmpPowerUpAI : OBJmpPowerUp {
    OBJmpPowerUpAI(int type) : OBJmpPowerUp(type) {}
    virtual void RS_update();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJmpPowerUpAI__RS_initFromLevel);
    virtual void RS_delete();
};

// Lightning on an object that an ion weapon has hit, and on tech upgrades.
struct OBJfxIonSparks : OBJfxHull {
    int kind; // see RS_ionSparksAdd
    Vec3 angles[5]; // of its five parts, in degrees
    Vec3 turn_speeds[5]; // in degrees per second
    int is_flickering; // the next two change at random in every frame
    float texture_scale_s; // this and the next one: 0.6 to 0.8 while it flickers, or 0.7
    float texture_scale_t;

    OBJfxIonSparks(int type) : OBJfxHull(type) {}
    virtual void RS_update();
    static OBJfxIonSparks *RS_create(int type) NAMED(OBJfxIonSparks__RS_create);
    virtual int RS_isNeeded(R3Object *object);
    virtual void RS_setupDraw(R3Object *object, Matrix34 matrix);
};

// Values of OBJaudioObject::kind. The texts are the names that the level data gives it.
enum {
    AUDIO_OBJECT_ALWAYS = 1, // its event always runs
    AUDIO_OBJECT_STAIRS = 2, // "audio_Stairs": its areas are stairs
    AUDIO_OBJECT_FOOTSTEP = 3, // "audio_footstep...": says how the ground of its areas sounds
    AUDIO_OBJECT_AREAS = 4, // its event runs while the first player is in one of its areas; only for two names, see OBJaudioObject::RS_onAreasEntered
    AUDIO_OBJECT_AREA_BOX = 5 // "audio_areaBox": like the first one, but waits until the sounds of the level are there
};

struct L3DaudioObject;

// Sounds of a place in the level, and what the ground sounds like there.
struct OBJaudioObject : R3Object {
    L3DaudioObject *first_l3d_obj; // set together with the next one
    L3DaudioObject *l3d_obj;
    int touched_areas; // for each area a bit: the first player is in it (AUDIO_OBJECT_AREAS)
    int kind; // see AUDIO_OBJECT_...
    const char *event_name;
    int is_playing;
    int footstep; // SURFACE_... (audio/events.h), from the name of its event; 0: none

    OBJaudioObject(int type) : R3Object(type) {}
    virtual void RS_setSoundOn(int is_on) NAMED(OBJaudioObject__RS_setSoundOn); // starts or stops its event
    void RS_initFromLevel(L3DaudioObject *l3d_obj) NAMED(OBJaudioObject__RS_initFromLevel);
    virtual void RS_update();
    static OBJaudioObject *RS_create(int type) NAMED(OBJaudioObject__RS_create);
    virtual void RS_delete();
    int RS_onAreasLeft(unsigned char) NAMED(OBJaudioObject__RS_onAreasLeft); // stops what the next one starts
    int RS_onAreasEntered(unsigned char) NAMED(OBJaudioObject__RS_onAreasEntered); // the player is in its areas now: starts the event for that
    int RS_isOnStairs(const Transform *transform) NAMED(OBJaudioObject__RS_isOnStairs); // whether the place is in the area
    // whether a place is in a GRP_FOOTSTEPBOX; surface: gets its SURFACE_...
    int RS_getFootstep(Vec3 place, int *footstep) NAMED(OBJaudioObject__RS_getFootstep);
};

// A part of the AT-AT that hits the ground when it falls: three nodes of its model.
struct AtatFallPoint {
    int node; // where the ground is hit
    int other_nodes[2]; // the dust is thrown from node towards these; or -1
};

enum { ATAT_FALL_POINTS = 12 };

// Base class of the walkers.
struct OBJwalker : R3Object {
    int is_inside; // the player's view is from inside the cockpit

    OBJwalker(int type) : R3Object(type) { object_flags |= OBJECT_ON_GROUND; }
    virtual int RS_getTurnAnimation(); virtual int RS_getTurnBackAnimation(); // two of its animations
    virtual void RS_init();
    virtual void RS_free(); // goes through the weapons and releases what model_handle holds
    virtual void RS_showHit(Message *message);
    virtual void RS_draw(int mode) NAMED(OBJwalker__RS_draw);
    void RS_relaxAim(float *side, float *up) NAMED(OBJwalker__RS_relaxAim); // turns two angles back to 0 by one frame's part
};

struct OBJaTATbase : OBJwalker, ATATWeapons {
    int hidden_node; // this node of its model is not shown, or -1: the head after it has blown up
    int has_hit_ground[ATAT_FALL_POINTS]; // for each of fall_points
    int lies_on_ground;
    const AtatFallPoint *fall_points; // while it falls, or 0
    int fall_point_count;
    int fall_style; // how it falls: 0 to 2, see RS_atatSetFallStyle; 3 at first
    float head_time; // seconds until its head blows up; 0: it does not

    OBJaTATbase(int type) : OBJwalker(type) {}
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_draw(int mode);
    virtual int RS_changeNodeMatrix(NodeCallbackInfo *info);
    virtual void RS_leaveFootprint(int foot, int is_down);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual void RS_playFootSound(int foot, int is_in_water, int is_down);
    virtual void RS_update() NAMED(OBJaTAT__RS_dyingUpdateB);
};

struct OBJcharacterWeaponBasic : WPNbasic {
    int control_count;
    WPNCtrlBase *controls[4];

    OBJcharacterWeaponBasic() : control_count(0) {}
    virtual void RS_initWeapons(R3Object *owner); // sets the weapon up

    void RS_clearControls()
    {
        for (unsigned int i = 0; i < 4; i++)
            controls[i] = 0;
    }
    void RS_addControl(WPNCtrlBase *control) { controls[control_count++] = control; }
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual unsigned int RS_getWeaponCount();
    virtual int RS_fireWeapon(int index);
};

// The settings of the laser that a player gets with a weapon in his hand (RS_playerLaserSetLevelSettings). It makes them new each time.
struct HandLaserSettings {
    WPNPlayerLaser::LevelDamages *damages;
    WPNPlayerLaser::PARABase *settings;
    int *target_types; // that it looks for
    // The same settings for all four levels of the upgrade.
    struct Levels {
        const WPNPlayerLaser::PARABase *levels[4];
    };
    Levels *level_settings;

    void RS_clear()
    {
        damages = 0;
        settings = 0;
        target_types = 0;
        level_settings = 0;
    }
    void RS_delete()
    {
        if (damages) {
            delete damages;
            damages = 0;
        }
        if (settings) {
            delete settings;
            settings = 0;
        }
        if (target_types) {
            delete[] target_types;
            target_types = 0;
        }
        if (level_settings) {
            delete level_settings;
            level_settings = 0;
        }
    }
    void RS_setLevelSettings()
    {
        level_settings = new Levels;
        for (int i = 0; i < 4; i++)
            level_settings->levels[i] = settings;
    }
};

extern const NodeNames character_weapon_parts; // for all weapons that characters hold
extern const char *const character_weapon_model_names[]; // the usual model for each WEAPON_TYPE, such as "grndLukesBlasterGunMED"
extern int hand_laser_target_types[]; // what the lasers of players with such a weapon look for

extern int found_ammo_1; // the least and the most ammo of a weapon that a player finds, probably; which one is which does not matter. -1: not set
extern int found_ammo_2;
// How much ammo a weapon has that a player finds: any number between them, or -1. The same as RS_foundAmmoChoose.
inline int RS_getFoundAmmo()
{
    int ammo = found_ammo_1;
    if (ammo != -1 && found_ammo_2 != -1)
        ammo = RS_randIntRange(found_ammo_2 > ammo ? ammo : found_ammo_2, found_ammo_2 < ammo ? ammo : found_ammo_2);
    return ammo;
}

// A weapon that a character holds. It probably is what RS_characterGetWeapon and RS_characterGetSecondWeapon find.
struct OBJcharacterWeapon : R3Object, OBJcharacterWeaponBasic {
    // The kinds of weapons that characters hold.
    enum WEAPON_TYPE {
        WEAPON_TYPE_BLASTER = 0, // an OBJcharacterWeaponBlaster. Which class each of them is comes from RS_characterMakeWeapon
        WEAPON_TYPE_RIFLE = 1, // an OBJcharacterWeaponRifle
        WEAPON_TYPE_SABER_1 = 2, // an OBJcharacterWeaponLightSaber with a blue blade (OBJcharacterWeaponLightSaber::RS_init)
        WEAPON_TYPE_SABER_2 = 3, // the same with a green one
        WEAPON_TYPE_HARPOON = 4, // an OBJcharacterWeaponHarpoon: RS_hintTowOnModeChange looks for it like this
        WEAPON_TYPE_TROOPER_BLASTER = 5, // OBJcharacterWeaponRebelTrooperBlaster
        WEAPON_TYPE_SNOW_TROOPER = 6, // OBJcharacterWeaponSnowTrooperRifle
        WEAPON_TYPE_REBEL_TROOPER = 7, // OBJcharacterWeaponRebelTrooperRifle
        WEAPON_TYPE_STORM_TROOPER = 8, // OBJcharacterWeaponStormTrooperLongRifle
        WEAPON_TYPE_STUN_RIFLE = 9, // OBJcharacterWeaponStunRifle
        WEAPON_TYPE_GRENADE = 10, // OBJcharacterWeaponGrenadeDummy: only shown in the hand until it is thrown
        WEAPON_TYPE_HAN = 11, // OBJcharacterWeaponHansBlaster
        WEAPON_TYPE_13 = 13
    };

    unsigned char hold_style;
    unsigned char weapon_type; // see WEAPON_TYPE
    unsigned char weapon_state;
    unsigned char unk_177;
    int owner_handle; // the character that holds it
    int node; // of the character's model: where he holds it
    WPNPlayerLaser *player_laser; // what the player who holds it fires, or 0
    HandLaserSettings laser_settings;
    PLAYER *holding_player; // the player who holds it, or 0

    OBJcharacterWeapon(int type) : R3Object(type), owner_handle(-1) {}
    virtual void RS_draw(int mode) NAMED(OBJcharacterWeapon__RS_draw);
    // Sets it up. type: a WEAPON_TYPE; weapon_vector: from RS_characterSetWeaponType, only a light saber looks whether there is one; model_name: 0: the usual one.
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name) NAMED(OBJcharacterWeapon__RS_init);
    virtual void RS_moveToHand() NAMED(OBJcharacterWeapon__RS_moveToHand); // puts it into the hand of its owner
    virtual void RS_putAway() NAMED(OBJcharacterWeapon__RS_putAway); // he gets another weapon
    virtual int RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot); // gives the player's laser its settings
    virtual WPNPlayerBase *RS_giveToPlayer(PLAYER *player, OBJcharacter *character, int slot); // a player gets it; returns what he fires
    virtual int RS_shootsFromModel(); // whether shots start at its model
    virtual void RS_takeFromPlayer(); // it does not belong to a player any more (holding_player)
    virtual void RS_addAmmo(int amount, int is_new_amount);

    int RS_hasHoldingPlayer() { return holding_player ? 1 : 0; }
    virtual void RS_delete() NAMED(OBJcharacterWeapon__RS_delete); // removes what all weapons of characters have
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJblasterLaser : OBJGndBlokeLaser {
    OBJblasterLaser(WPNbasic *weapons, int index) : OBJGndBlokeLaser(weapons, index) {}
};

struct OBJrifleLaser : OBJGndBlokeLaser {
    OBJrifleLaser(WPNbasic *weapons, int index) : OBJGndBlokeLaser(weapons, index) {}
};

struct OBJcharacterWeaponBlaster : OBJcharacterWeapon {
    OBJblasterLaser laser;

    OBJcharacterWeaponBlaster(int type) : OBJcharacterWeapon(type), laser(this, 0) {}
    virtual void RS_initOwnType(const Vec3 *weapon_vector, const char *model_name) NAMED(OBJcharacterWeaponBlaster__RS_initOwnType); // sets it up with its type, as in the other classes
    static OBJcharacterWeaponBlaster *RS_create(int type) NAMED(OBJcharacterWeaponBlaster__RS_create);
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name);
    virtual int RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot);
    virtual int RS_shootsFromModel();
    virtual void RS_initWeapons(R3Object *owner);
    virtual void RS_delete();
    virtual WPNPlayerBase *RS_giveToPlayer(PLAYER *player, OBJcharacter *character, int slot);
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponRebelTrooperBlaster : OBJcharacterWeapon {
    OBJblasterLaser laser;

    OBJcharacterWeaponRebelTrooperBlaster(int type) : OBJcharacterWeapon(type), laser(this, 0) {}
    virtual void RS_initOwnType(const Vec3 *weapon_vector);
    static OBJcharacterWeaponRebelTrooperBlaster *RS_create(int type) NAMED(OBJcharacterWeaponRebelTrooperBlaster__RS_create);
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name);
    virtual int RS_shootsFromModel();
    virtual void RS_initWeapons(R3Object *owner);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponRifle : OBJcharacterWeapon {
    OBJrifleLaser laser;

    OBJcharacterWeaponRifle(int type) : OBJcharacterWeapon(type), laser(this, 0) {}
    virtual void RS_initOwnType(const Vec3 *weapon_vector);
    static OBJcharacterWeaponRifle *RS_create(int type) NAMED(OBJcharacterWeaponRifle__RS_create);
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name);
    virtual int RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot);
    virtual WPNPlayerBase *RS_giveToPlayer(PLAYER *player, OBJcharacter *character, int slot);
    virtual void RS_addAmmo(int amount, int is_new_amount);
    virtual int RS_shootsFromModel();
    virtual void RS_initWeapons(R3Object *owner);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponStunRifle : OBJcharacterWeapon {
    OBJrifleLaser laser;
    WPNCtrlStunGun stun_gun;
    WPNPlayerStunGun *player_stun_gun; // what the player who holds it fires with his second button, or 0

    OBJcharacterWeaponStunRifle(int type) NAMED(OBJcharacterWeaponStunRifle__ctor);
    virtual void RS_initOwnType(const Vec3 *weapon_vector);
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name);
    virtual int RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot);
    virtual WPNPlayerBase *RS_giveToPlayer(PLAYER *player, OBJcharacter *character, int slot);
    virtual int RS_shootsFromModel();
    static OBJcharacterWeaponStunRifle *RS_create(int type) NAMED(OBJcharacterWeaponStunRifle__RS_create);
    virtual void RS_initWeapons(R3Object *owner);
    virtual void RS_delete();
    virtual void RS_addAmmo(int amount, int is_new_amount);
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponSnowTrooperRifle : OBJcharacterWeaponRifle {
    OBJcharacterWeaponSnowTrooperRifle(int type) NAMED(OBJcharacterWeaponSnowTrooperRifle__ctor);
    virtual void RS_initOwnType(const Vec3 *weapon_vector);
    static OBJcharacterWeaponSnowTrooperRifle *RS_create(int type) NAMED(OBJcharacterWeaponSnowTrooperRifle__RS_create);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponRebelTrooperRifle : OBJcharacterWeaponRifle {
    OBJcharacterWeaponRebelTrooperRifle(int type) NAMED(OBJcharacterWeaponRebelTrooperRifle__ctor);
    virtual void RS_initOwnType(const Vec3 *weapon_vector);
    static OBJcharacterWeaponRebelTrooperRifle *RS_create(int type) NAMED(OBJcharacterWeaponRebelTrooperRifle__RS_create);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponStormTrooperLongRifle : OBJcharacterWeaponRifle {
    OBJcharacterWeaponStormTrooperLongRifle(int type) NAMED(OBJcharacterWeaponStormTrooperLongRifle__ctor);
    virtual void RS_initOwnType(const Vec3 *weapon_vector);
    static OBJcharacterWeaponStormTrooperLongRifle *RS_create(int type) NAMED(OBJcharacterWeaponStormTrooperLongRifle__RS_create);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJcharacterWeaponHansBlaster : OBJcharacterWeaponBlaster {
    OBJcharacterWeaponHansBlaster(int type) NAMED(OBJcharacterWeaponHansBlaster__ctor);
    static OBJcharacterWeaponHansBlaster *RS_create(int type) NAMED(OBJcharacterWeaponHansBlaster__RS_create);
};

// What a harpoon gun does, in weapon_state.
enum {
    HARPOON_WAITS = 3, // for a target, then until it points there
    HARPOON_SHOT = 4, // the plug flies to the walker
    HARPOON_STUCK = 5 // the plug sticks in the walker, and its owner hangs at the rope
};

struct OBJcharacterWeaponHarpoon : OBJcharacterWeapon {
    int plug_handle; // its OBJcharacterWeaponHarpoonPlug
    int has_target;
    int walker_handle; // what it is shot at
    int part; // the node of the walker
    int is_aim_shown; // the player's line for aiming
    int hangs_at_walker; // the player does, at the rope
    int pulls; // its owner climbs up the rope
    float aim_time; // seconds since it has a target

    OBJcharacterWeaponHarpoon(int type) : OBJcharacterWeapon(type) {}
    virtual void RS_draw(int mode) NAMED(OBJcharacterWeaponHarpoon__RS_draw);
    virtual void RS_moveToHand();
    static OBJcharacterWeaponHarpoon *RS_create(int type) NAMED(OBJcharacterWeaponHarpoon__RS_create);
    virtual void RS_delete();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

// What a light saber in somebody's hand does, in weapon_state. The arm of the character moves to the pose that belongs to it. When it is there the next one
// follows, but not after SABER_RESTS and SABER_OFF (RS_saberUpdateArm).
enum SaberState {
    SABER_IS_PUT_AWAY = 1, // then it is switched off
    SABER_OFF = 2,
    SABER_STRIKE_RAISED = 3, // these three: a blow against a place
    SABER_STRIKE_SWUNG = 4,
    SABER_STRIKE_FOLLOWS = 5,
    SABER_IS_DRAWN = 6,
    SABER_NEXT_STRIKE_RAISED = 7, // these two: the next blow, if the arm is still on the other side
    SABER_NEXT_STRIKE_SWUNG = 8,
    SABER_RESTS = 9,
    SABER_COMBO_1_RAISED = 10, // these six: up to three blows one after another
    SABER_COMBO_1_SWUNG = 11,
    SABER_COMBO_2_RAISED = 12,
    SABER_COMBO_2_SWUNG = 13,
    SABER_COMBO_3_RAISED = 14,
    SABER_COMBO_3_SWUNG = 15,
    SABER_WAITS_TO_FALL = 16, // a blow from a jump: it comes when he is near the ground
    SABER_STRIKES_FALLING = 17
};

// In strike_side of a light saber: where the place is that it strikes at, seen from it.
enum {
    STRIKE_AT_LEFT = 1, // more than half as far to this side as ahead
    STRIKE_AT_FRONT = 2,
    STRIKE_AT_RIGHT = 4,
    STRIKE_AT_TOP = 8,
    STRIKE_AT_MIDDLE = 16,
    STRIKE_AT_BOTTOM = 32
};

struct OBJcharacterWeaponLightSaber : OBJcharacterWeapon {
    int blade_handle; // of its blade, a WPNLightSaber; -1 at first
    float pose[7]; // the angles of the arm that holds it, in radians: where it moves.
    float pose_speed; // in radians per second, all angles together
    float length; // of the blade, in metres
    float wanted_length;
    unsigned char strike_side; // STRIKE_AT_...
    unsigned char unk_1c5[0x1c8 - 0x1c5];
    Vec3 strike_way; // to the place that it strikes at, turned so that z is ahead
    float arm_angle; // the first angle of the arm as it is now
    int cut_walker_handle; // the handle of the walker that it cuts open, from RS_hintTowUpdate
    unsigned char strike; // which of the four blows of RS_saberStartCombo it does, 0 to 3
    unsigned char unk_1dd[0x1e0 - 0x1dd];

    OBJcharacterWeaponLightSaber(int type) : OBJcharacterWeapon(type), blade_handle(-1) {}
    virtual void RS_draw(int mode) NAMED(OBJcharacterWeaponLightSaber__RS_draw);

    bool RS_isStriking() const { return weapon_state != SABER_RESTS; }

    // The poses. The numbers are angles in radians.
    void RS_takeOut() NAMED(OBJcharacterWeaponLightSaber__RS_takeOut); // it is drawn
    // The first half of a blow against the place in strike_way; and of the next one, if the arm is still on the other side then.
    void RS_strike(); // a part of RS_saberStrikeAt, like the next one
    void RS_strikeAgain();
    void RS_startPutAway() NAMED(OBJcharacterWeaponLightSaber__RS_startPutAway); // it is put away
    void RS_rest() NAMED(OBJcharacterWeaponLightSaber__RS_rest); // he holds it in front of himself
    void RS_raiseComboFirst(); // a part of RS_saberStartCombo
    void RS_swingComboFirst() NAMED(OBJcharacterWeaponLightSaber__RS_swingComboFirst);
    void RS_raiseComboSecond() NAMED(OBJcharacterWeaponLightSaber__RS_raiseComboSecond);
    void RS_swingComboSecond() NAMED(OBJcharacterWeaponLightSaber__RS_swingComboSecond);
    void RS_raiseComboThird() NAMED(OBJcharacterWeaponLightSaber__RS_raiseComboThird);
    void RS_swingComboThird() NAMED(OBJcharacterWeaponLightSaber__RS_swingComboThird);
    void RS_waitToFall(); // a part of RS_saberStartCombo
    void RS_strikeFalling() NAMED(OBJcharacterWeaponLightSaber__RS_strikeFalling);
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name);
    virtual void RS_update();
    virtual void RS_moveToHand();
    virtual int RS_shootsFromModel();
    static OBJcharacterWeaponLightSaber *RS_create(int type) NAMED(OBJcharacterWeaponLightSaber__RS_create);
    virtual void RS_delete();
    virtual void RS_putAway();
    virtual int RS_handleMessage(Message *message);
};

struct OBJcharacterWeaponGrenadeDummy : OBJcharacterWeapon {
    OBJcharacterWeaponGrenadeDummy(int type) : OBJcharacterWeapon(type) {}
    virtual void RS_draw(int mode) NAMED(OBJcharacterWeaponGrenadeDummy__RS_draw);
    virtual int RS_shootsFromModel();
    static OBJcharacterWeaponGrenadeDummy *RS_create(int type) NAMED(OBJcharacterWeaponGrenadeDummy__RS_create);
    virtual void RS_init(int type, const Vec3 *weapon_vector, const char *model_name);
    virtual void RS_delete();
};

// The plug at the end of the harpoon gun's cable.
struct OBJcharacterWeaponHarpoonPlug : R3Object {
    int is_shot;
    int is_stuck; // in the walker
    int harpoon_handle;
    int walker_handle;
    int part; // the node of the walker
    float speed; // metres per second
    float unk_170;
    Vec3 start_direction;

    OBJcharacterWeaponHarpoonPlug(int type) : R3Object(type) {}
    virtual void RS_update();
    static OBJcharacterWeaponHarpoonPlug *RS_create(int type) NAMED(OBJcharacterWeaponHarpoonPlug__RS_create);
    virtual void RS_delete();
};

struct WPNgrenade : R3Object {
    int damage;
    float blast_radius; // in metres
    int owner_handle;
    float time_left; // seconds until it explodes
    CLSNhandler *collision;
    int weapon; // which weapon it comes from, see WPNCtrlBase::weapon_type

    WPNgrenade(int type) : R3Object(type) {}
    virtual void RS_onBounce(); virtual void RS_explode();
    virtual void RS_hurtNearby(const Vec3 *place, float radius);
    virtual void RS_update();
};

struct WPNgrenadeNormal : WPNgrenade {
    WPNgrenadeNormal(int type) : WPNgrenade(type) {}
    virtual void RS_delete();
    void RS_init(const Transform *start, int damage, float blast_radius, int owner_handle, int weapon) NAMED(WPNgrenadeNormal__RS_init);
};

enum { BOMB_TRAIL_POINTS = 10 };

// What a bomb looks like: a light with a trail.
struct WPNBombImage : R3Object {
    int kind; // 0 or 1
    float size;
    float time; // since it was made
    unsigned char unk_164[0x170 - 0x164];
    Vec3 trail[BOMB_TRAIL_POINTS]; // its latest positions, one for each frame
    short next_trail; // which of these is overwritten next

    // transform: its own.
    void RS_setImage(Transform &transform, const Transform *place, float size, int kind)
    {
        this->kind = kind;
        transform = *place;
        transform.scale = 1.0f;
        this->size = size;
        time = 0.0f;
        RS_applyTransform();
    }

    WPNBombImage(int type) : R3Object(type) {}
    virtual void RS_draw(int mode);
    virtual void RS_delete();
};

struct WPNBomb : WPNBombImage {
    float time_left; // seconds until it goes away
    float gravity; // how much of the normal gravity it has
    unsigned char unk_1f4;
    unsigned char is_cluster; // it breaks up into eight others
    unsigned char has_big_explosion; // it calls RS_blastWaveAdd when it explodes. For a player's, at most every 0.8 seconds
    int damage;
    float blast_radius; // in metres
    float blast_radius_squared;
    int owner_handle;
    int weapon; // see WPNCtrlBase::weapon_type

    WPNBomb(int type) : WPNBombImage(type) {}
    virtual void RS_update();
    virtual void RS_delete();
};

// One place on the way of a stun gun's shot.
struct StunGunTrailPoint {
    Transform place;
    float size; // of the shot
    float time_left;
    int is_used;

    StunGunTrailPoint() : is_used(0) {}
};

// The trail of a stun gun's shot.
struct StunGunTrail {
    StunGunTrail *next; // in the list of all of them
    StunGunTrail *previous;
    float point_time; // seconds that a point stays
    int is_shot_gone;
    unsigned int point_count;
    unsigned int first_point; // the points are used in turn: from this one
    unsigned int next_point; // to the one before this
    StunGunTrailPoint *points;

    StunGunTrail(int point_count, float point_time) NAMED(StunGunTrail__ctor);
    ~StunGunTrail(); // takes the trail out of the list of all trails
};

// A trail is drawn as a row of rings, all from the same model (RS_stunShotsInit).
enum { STUN_RING_PARTS = 32, STUN_RING_SIDES = 8 };

extern "C" {
extern LoadedTexture stun_shot_texture; // "weapons/stunGunBlue"
extern Vec3 *stun_ring_points; // the ring's points, each followed by its normal
extern u8 *stun_ring_display_list; // its display list
extern unsigned int stun_ring_display_list_size; // how long that is
extern StunGunTrail *first_stun_trail; // the list of all trails
extern const Vec3 stun_trail_light_place; // the place of their light: that of the camera
extern Color stun_trail_color; // these two: of the trail
extern Color stun_trail_light_color; // and of the light
void RS_stunTrailUpdatePoint(StunGunTrailPoint *point, float seconds); // moves a point on by so many seconds: it is not used any more once its time is over
void RS_stunTrailDrawRing(StunGunTrailPoint *point);
void RS_stunTrailUpdate(StunGunTrail *trail, float seconds); // moves a trail on; deletes it once its shot and all its points are gone, probably
void RS_stunTrailDraw(StunGunTrail *trail);
}

enum { MAX_STUN_HANDLES = 64 };

// The shot of a stun gun. It gets bigger while it flies and hits everything that is near its way.
struct WPNstunGun : R3Object {
    float time_left; // seconds until it goes away
    float nearest_distance; // how near the camera it was in this frame
    float fly_time; // seconds until it goes away, too
    float size; // in metres
    float last_size;
    float size_speed; // per second
    int damage;
    int owner_handle;
    int near_handles[MAX_STUN_HANDLES]; // of the objects that are near it in this frame
    int hit_handles[MAX_STUN_HANDLES]; // of those that it can't hit, or not again
    int hit_count;
    StunGunTrail *trail;

    WPNstunGun(int type) NAMED(WPNstunGun__ctor);
    virtual ~WPNstunGun();
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_draw(int mode);
};

struct WPNbaseRocket : R3Object {
    Transform path; // its transform without path_offset; RS_missileFlight moves it on
    Vec3 path_offset; // how far it is from there, along the axes of path; RS_homingWeave sets it
    int damage;
    int only_target; // handle of the only object that it can hit, or -1
    int handles[4]; // its owner's, its own, and one that WPNCtrlRocket::RS_fire adds; probably the objects that it cannot hit
    int weapon_type;
    unsigned char handle_count;
    unsigned char is_stopped; // RS_missileFlight does nothing
    unsigned char has_path_offset;
    signed char player; // the player who fired it, or -1
    unsigned char cannot_be_shot_down;
    float time_left; // seconds until it explodes
    float acceleration;
    float top_speed; // until it has this speed it accelerates
    float launch_time; // seconds, probably until it is away from its owner; others can hit it from then on

    void RS_addHandle(int handle)
    {
        if (handle != -1 && handle_count < 4)
            handles[handle_count++] = handle;
    }

    void RS_setStopped(int is_stopped) { this->is_stopped = is_stopped; }

    WPNbaseRocket(int type) : R3Object(type) {}
    virtual int RS_onImpact(const GroundHit *hit); // it has hit something, or its time is over; returns whether it goes on
    virtual int RS_handleMessage(Message *message);
};

// The effect behind the shot of an ion cannon.
struct WPNIonRearFX : R3Object {
    float time; // in seconds; it goes away after two
    int owner_handle; // who fired the shot
    float owner_speed; // that one's speed along the shot
    float length; // it grows up to 300
    float size; // probably half its width

    WPNIonRearFX(int type) : R3Object(type) {}
    virtual void RS_update();
    virtual void RS_draw(int mode);
    static WPNIonRearFX *RS_create(int type) NAMED(WPNIonRearFX__RS_create);
    virtual void RS_delete();
};

// A gun that turns to the side and moves up and down. Two parts of its model show how it stands: ctrl_turn and ctrl_pitch. All
// angles are in radians.
struct OBJturret : R3Object, SIMAhandler {
    unsigned char has_turn_from_zero; // the model takes this angle as 0 to 2 pi, not as -pi to pi
    unsigned char has_pitch_from_zero;
    float min_turn;
    float max_turn;
    float turn_speed; // for each second
    float min_pitch;
    float max_pitch;
    float pitch_speed;
    float pitch_factor; // the model gets the pitch times this
    int is_destroyed; // its model is the destroyed one, or nothing (RS_setDestroyedModel)
    float turn; // to the side
    float pitch; // up and down
    int turn_part; // of its model
    int pitch_part;
    float shown_turn; // what the model shows
    float shown_pitch;

    OBJturret(int type) : R3Object(type), SIMAhandler(this) {}
    virtual int RS_handleMessage(Message *message) NAMED(OBJturret__RS_handleMessage); // returns its health
    virtual void RS_setTurn(float angle) NAMED(OBJturret__RS_setTurn); // sets turn, as far as it can turn
    virtual void RS_setPitch(float angle) NAMED(OBJturret__RS_setPitch); // sets pitch, the same way
    // Shows it destroyed. model_name: 0: that of its model with an ending. Returns whether there is such a model.
    virtual int RS_setDestroyedModel(const char *model_name) NAMED(OBJturret__RS_setDestroyedModel);

    void RS_setPitchLimits(float lowest, float highest)
    {
        min_pitch = lowest;
        max_pitch = highest;
    }
    void RS_setTurnLimits(float lowest, float highest)
    {
        min_turn = lowest;
        max_turn = highest;
    }

    void RS_updateModel(int is_forced) NAMED(OBJturret__RS_updateModel); // moves the parts of its model if it stands otherwise now, or if is_forced
    void RS_init(int turn_part, int pitch_part, int is_destroyed) NAMED(OBJturret__RS_init); // sets up what all turrets share
    virtual void RS_delete() NAMED(OBJturret__RS_delete); // releases what all turrets share
    void RS_turnTowards(float angle) NAMED(OBJturret__RS_turnTowards); // turns it to the side towards this angle for one frame
    void RS_pitchTowards(float angle) NAMED(OBJturret__RS_pitchTowards); // the same up and down
    virtual int RS_destroyed(Message *message);
};

struct WPNTurretMissile : WPNCtrlRocketPorts {
    WPNTurretMissile(WPNbasic *weapons, int index, int port_count, const int *ports) NAMED(WPNTurretMissile__ctor);
    virtual void RS_setOwner(R3Object *owner); virtual void RS_update();
    virtual void rocket_unk_70();
    virtual ~WPNTurretMissile();
};

struct WPNturretWeaponsMissile : WPNbasicSingleWeapon {
    WPNTurretMissile rocket;

    WPNturretWeaponsMissile(int port_count, const int *ports) : rocket(this, 0, port_count, ports) {}
    virtual ~WPNturretWeaponsMissile() {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
};

extern "C" const int bakura_missile_tower_ports[2]; // the ports of its rockets

struct WPNbakuraMissileTower : WPNturretWeaponsMissile {
    WPNbakuraMissileTower() : WPNturretWeaponsMissile(2, bakura_missile_tower_ports) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNbakuraMissileTower__RS_init);
};

struct OBJbakuraMissileTower : OBJturret, WPNbakuraMissileTower {
    OBJbakuraMissileTower(int type) : OBJturret(type) {}
    virtual void RS_delete();
    void RS_init() NAMED(OBJbakuraMissileTower__RS_init);
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int hoth_cannon_muzzles[1]; // the muzzle of the cannon's laser

struct OBJHothCannonWeapons : OBJTurretWeapons {
    OBJHothCannonWeapons() : OBJTurretWeapons(1, hoth_cannon_muzzles, 0, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJHothCannonWeapons__RS_init);
};

struct OBJhothCannon : OBJturret, OBJHothCannonWeapons {
    OBJhothCannon(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int hoth_tower_muzzles[1]; // the muzzle of its laser

struct OBJhothObservationTowerWeapons : OBJTurretWeapons {
    OBJhothObservationTowerWeapons() : OBJTurretWeapons(1, hoth_tower_muzzles, 0, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJhothObservationTowerWeapons__RS_init);
};

struct OBJhothObservationTower : OBJturret, OBJhothObservationTowerWeapons {
    OBJhothObservationTower(int type) : OBJturret(type) {}
    static OBJhothObservationTower *RS_create(int type) NAMED(OBJhothObservationTower__RS_create);
    virtual void RS_delete();
    void RS_init() NAMED(OBJhothObservationTower__RS_init);
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int hoth_ion_cannon_muzzles[1]; // the muzzle of its laser
extern "C" const int hoth_ion_cannon_recoil_nodes[1];

struct OBJhothIonCannonWeapons : OBJTurretWeapons {
    OBJhothIonCannonWeapons() : OBJTurretWeapons(1, hoth_ion_cannon_muzzles, hoth_ion_cannon_recoil_nodes, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJhothIonCannonWeapons__RS_init);
};

// The one in cutscenes.
struct OBJhothIonCannonCS : R3Object, OBJhothIonCannonWeapons, SIMAhandler {
    OBJhothIonCannonCS(int type) : R3Object(type), SIMAhandler(this) {}
    static OBJhothIonCannonCS *RS_create(int type) NAMED(OBJhothIonCannonCS__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_init();
    virtual void RS_free();
};

struct OBJmannedTripodGun : OBJturret {
    OBJmannedTripodGun(int type) : OBJturret(type) {}
    virtual void RS_delete() NAMED(OBJmannedTripodGun__RS_delete);
    void RS_init() NAMED(OBJmannedTripodGun__RS_init); // sets up what they share
    virtual void RS_update() NAMED(OBJmannedTripodGun__RS_update); // does nothing
};

extern "C" const NodeNames tripod_gun_node_names; // the names of the models of all guns on a tripod

struct OBJhothImperialTripod : OBJmannedTripodGun, OBJhothImperialTripodWeapons {
    OBJhothImperialTripod(int type) NAMED(OBJhothImperialTripod__ctor);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJhothRebelTripod : OBJmannedTripodGun, OBJhothRebelTripodWeapons {
    OBJhothRebelTripod(int type) NAMED(OBJhothRebelTripod__ctor);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJimperialTripodWeapons : OBJmannedTripodGunWeapons {
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJimperialTripodWeapons__RS_init);
};

struct OBJimperialTripod : OBJmannedTripodGun, OBJimperialTripodWeapons {
    OBJimperialTripod(int type) NAMED(OBJimperialTripod__ctor);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJskiffRailGunner : OBJmannedTripodGun, OBJmannedTripodGunWeapons {
    OBJskiffRailGunner(int type) NAMED(OBJskiffRailGunner__ctor);
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJskiffRailGunner__RS_initWeapons); // sets its weapons up
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int apc_front_gun_muzzles[2]; // the two muzzles of its laser
extern "C" const int apc_front_gun_recoil_nodes[2];

struct WPNaPCfrontGun : OBJTurretWeapons {
    WPNaPCfrontGun() : OBJTurretWeapons(2, apc_front_gun_muzzles, apc_front_gun_recoil_nodes, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNaPCfrontGun__RS_init);
};

struct OBJaPCfrontGun : OBJturret, WPNaPCfrontGun {
    int is_ralltiir; // the level is LEVEL_L_03_Ralltiir

    OBJaPCfrontGun(int type) : OBJturret(type) {}
    virtual void RS_draw(int mode);
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int death_star_gun_muzzles[2]; // the muzzles of its laser
extern "C" const int death_star_gun_recoil_nodes[2];

struct WPNdeathStarGun : OBJTurretWeapons {
    WPNdeathStarGun() : OBJTurretWeapons(2, death_star_gun_muzzles, death_star_gun_recoil_nodes, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNdeathStarGun__RS_init);
};

struct OBJdeathStarGun : OBJturret, WPNdeathStarGun {
    OBJdeathStarGun(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_setDestroyedModel(const char *model_name);
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int death_star_2_turret_muzzles[2]; // the muzzles of its laser
extern "C" const int death_star_2_turret_recoil_nodes[2];

struct WPNdeathStar2Turret : OBJTurretWeapons {
    WPNdeathStar2Turret() : OBJTurretWeapons(2, death_star_2_turret_muzzles, death_star_2_turret_recoil_nodes, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNdeathStar2Turret__RS_init);
};

struct OBJdeathStar2Turret : OBJturret, WPNdeathStar2Turret {
    OBJdeathStar2Turret(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_setDestroyedModel(const char *model_name);
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int water_planet_turret_muzzles[2]; // the muzzles of its laser
extern "C" const int water_planet_turret_recoil_nodes[2];

struct OBJwaterPlanetTurret : OBJturret, OBJTurretWeapons {
    OBJwaterPlanetTurret(int type) : OBJturret(type), OBJTurretWeapons(2, water_planet_turret_muzzles, water_planet_turret_recoil_nodes, 1) {}
    virtual void RS_initWeapons(R3Object *owner); // sets its weapons up
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int star_destroyer_turret_muzzles[8]; // the muzzles of its laser
extern "C" const int star_destroyer_turret_recoil_nodes[8];

struct SDTurretWeapons : OBJTurretWeapons {
    SDTurretWeapons() : OBJTurretWeapons(8, star_destroyer_turret_muzzles, star_destroyer_turret_recoil_nodes, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(SDTurretWeapons__RS_init);
};

struct OBJsdIonCannon : OBJturret, SDTurretWeapons {
    int ship_handle; // probably the star destroyer that it stands on: its explosion moves along with it. -1 at first

    OBJsdIonCannon(int type) : OBJturret(type) { ship_handle = -1; }
    void RS_init() NAMED(OBJsdIonCannon__RS_init); // sets up an ion cannon of a star destroyer
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int gunship_wing_gun_muzzles[1]; // the muzzle of its laser

struct OBJrepublicGunshipWingGun : OBJturret, OBJTurretWeapons {
    int is_left; // it hangs under the left wing

    OBJrepublicGunshipWingGun(int type) : OBJturret(type), OBJTurretWeapons(1, gunship_wing_gun_muzzles, 0, 1) {}
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int gunship_door_gun_muzzles[1]; // the muzzle of its laser

struct OBJrepublicGunshipDoorGun : OBJturret, OBJTurretWeapons {
    int is_left; // it stands in the left door

    OBJrepublicGunshipDoorGun(int type) : OBJturret(type), OBJTurretWeapons(1, gunship_door_gun_muzzles, 0, 1) {}
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int station_gun_muzzles[4]; // the muzzles of its laser

struct OBJbakuraStationGun : OBJturret, OBJTurretWeapons {
    OBJbakuraStationGun(int type) : OBJturret(type), OBJTurretWeapons(4, station_gun_muzzles, 0, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJbakuraStationGun__RS_initWeapons); // sets its weapons up
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int hoth_turret_muzzles[1]; // the muzzle of its laser

struct OBJHothTurretWeapons : OBJTurretWeapons {
    OBJHothTurretWeapons() : OBJTurretWeapons(1, hoth_turret_muzzles, 0, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJHothTurretWeapons__RS_init);
};

struct OBJhothTurret : OBJturret, OBJHothTurretWeapons {
    int has_destroyed_model; // it has got the model of the destroyed turret (OBJhothTurret::RS_setDestroyedModel)

    OBJhothTurret(int type) : OBJturret(type) {}
    void RS_init() NAMED(OBJhothTurret__RS_init);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_setDestroyedModel(const char *model_name);
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int escort_carrier_front_gun_muzzles[1]; // the muzzle of its laser

struct WPNimpEscortCarrierFrontGun : OBJTurretWeapons {
    WPNimpEscortCarrierFrontGun() : OBJTurretWeapons(1, escort_carrier_front_gun_muzzles, 0, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNimpEscortCarrierFrontGun__RS_init);
};

struct OBJimpEscortCarrierFrontGun : OBJturret, WPNimpEscortCarrierFrontGun {
    OBJimpEscortCarrierFrontGun(int type) : OBJturret(type) {}
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int escort_carrier_center_gun_muzzles[1]; // the muzzle of its laser
extern "C" const int escort_carrier_center_gun_recoil_nodes[1];

struct WPNimpEscortCarrierCenterGun : OBJTurretWeapons {
    WPNimpEscortCarrierCenterGun() : OBJTurretWeapons(1, escort_carrier_center_gun_muzzles, escort_carrier_center_gun_recoil_nodes, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNimpEscortCarrierCenterGun__RS_init);
};

struct OBJimpEscortCarrierCenterGun : OBJturret, WPNimpEscortCarrierCenterGun {
    OBJimpEscortCarrierCenterGun(int type) : OBJturret(type) {}
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int escort_carrier_main_gun_muzzles[1]; // the muzzle of its laser
extern "C" const int escort_carrier_main_gun_recoil_nodes[1];

struct WPNimpEscortCarrierMainGun : OBJTurretWeapons {
    WPNimpEscortCarrierMainGun() : OBJTurretWeapons(1, escort_carrier_main_gun_muzzles, escort_carrier_main_gun_recoil_nodes, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNimpEscortCarrierMainGun__RS_init);
};

struct OBJimpEscortCarrierMainGun : OBJturret, WPNimpEscortCarrierMainGun {
    OBJimpEscortCarrierMainGun(int type) : OBJturret(type) {}
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct AIMOVE;

struct OBJcraft : R3Object {
    unsigned char craft_flags; // bit 0: one of the wingmen
    int is_inside; // the player's view is from inside the cockpit

    OBJcraft(int type) : R3Object(type) { object_flags |= OBJECT_GLANCES_OFF; }
    virtual void RS_init() NAMED(OBJcraft__RS_init);
    virtual void RS_free() NAMED(OBJcraft__RS_free); // releases what a ship holds in model_handle
    virtual int RS_hasNoFloorHeight(); // 0 for most; not 0: RS_getFloorHeight does not count (RS_groundGetHeight)
    virtual float RS_getFloorHeight(float x, float z); // how high its floor or its ramp is at this place, for what it carries
    virtual int RS_isInside(float x, float z); // whether this place is on its ramp or inside, if it carries troops
    virtual int RS_isDoorOpen(); // whether its door is open, so that troops can get in or out
    virtual int RS_getPilotCount(); // that are visible in its cockpit
    virtual int RS_getPilotNode(int pilot); // the node of its model where one of them sits, or -1
    virtual AIMOVE *RS_getMove(); // its part that moves it (OBJaPCAI::RS_getMove)
    // The model of a piece of its wings (0: the large one, 1: a small one), or 0: they do not break.
    virtual const char *RS_getBrokenWingModelName(int piece);
    virtual int RS_destroyed(Message *message);
    virtual void RS_showHit(Message *message) NAMED(OBJcraft__RS_showHit); // a ship takes the damage of a hit; the same for all ships
    virtual void RS_ionEnded();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_ionDisabled(Message *message) NAMED(OBJcraft__RS_ionDisabled); // an ion weapon has switched it off: the version of all craft
};

// Of a ship.
struct WINGbase {
    virtual void RS_poseWings(float position); // passes it on to the model
    virtual void RS_playOpenEffect(); virtual void RS_playCloseEffect();
    virtual void RS_openWings(); virtual void RS_closeWings(); // these take a while
    virtual void RS_setWingsOpen(); virtual void RS_setWingsClosed(); // at once
    virtual int RS_areWingsOpen(); virtual int RS_areWingsClosed();
    virtual int RS_areWingsOpening(); virtual int RS_areWingsClosing(); // or have done so already
    virtual float RS_getWingPosition();
    virtual void RS_updateWings(float frame_time);
};

extern "C" const int x_wing_rocket_ports[2]; // the ports of its rockets

struct OBJxWingWeapons : WPNbasic {
    OBJxWingLaser laser;
    WPNCtrlRocketPorts rocket;
    WINGbase *wings; // of the ship: its weapons only fire while they are open; may be 0

    OBJxWingWeapons() : laser(this, 0), rocket(this, 1, 2, x_wing_rocket_ports) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJxWingWeapons__RS_init);
};

struct OBJaPC : OBJcraft, SIMAhandler {
    int front_gun_handles[2]; // its OBJaPCfrontGunAIs, or -1
    int turret_handle; // the gun or the trooper on top, or -1
    int smoke_effect; // while it is badly damaged, or -1

    OBJaPC(int type) : OBJcraft(type), SIMAhandler(this) {}
    virtual void RS_update() NAMED(OBJaPC__RS_update);
    virtual int RS_isInside(float x, float z);
    virtual void RS_init() NAMED(OBJaPC__RS_init);
    virtual void RS_delete();
    virtual float RS_getFloorHeight(float x, float z);
    virtual void RS_free();
};

// Wings that open and close.
struct WINGsimple : WINGbase {
    float wing_position; // 0: closed, 1: open
    float wing_speed; // per second
    float open_time; // seconds that opening takes
    float close_time;
    unsigned char is_wing_changed;

    WINGsimple(int is_open, float open_time, float close_time) NAMED(WINGsimple__ctor);
    virtual void RS_playOpenEffect(); virtual void RS_playCloseEffect();
    virtual void RS_openWings();
    virtual void RS_closeWings();
    virtual void RS_setWingsOpen();
    virtual void RS_setWingsClosed();
    virtual int RS_areWingsOpen();
    virtual int RS_areWingsClosed();
    virtual int RS_areWingsOpening();
    virtual int RS_areWingsClosing();
    virtual float RS_getWingPosition();
    virtual void RS_updateWings(float frame_time);
};

// One flame of a ship's engines.
struct EngineFlame {
    float width; // of each of its triangles
    float length;
    float flicker; // up to so much is added to the length at random
    float radius; // of the ring that the triangles stand on
    float height; // of the ring, where 1 makes it a circle
    float forward; // how far it is moved along the ship
    unsigned char unk_18[0x20 - 0x18];
    float rise_speed; // of its brightness, per second
    float fall_speed;
    float threshold; // it burns brightly when the ship accelerates more than this
    u16 sides; // how many triangles the ring has
    unsigned char unk_2e[3];
    unsigned char node_count;
    const int *nodes; // of the model: where the flames are
    // For no, half and full brightness: the start and the end of the outer triangles, then of the inner ones.
    Color colors[3][4];
};

struct EngineFlames {
    unsigned int count;
    const EngineFlame *flames;
};

enum { ENGINE_ON = 1, ENGINE_DARK = 2 };

struct LightGlow; // in light_glow.h

// The glow of a ship's engines.
struct FXCraftEngineBase {
    int has_glow_node; // whether glow_node was found
    int glow_node; // the part of the model with the attribute that makes the engines shine
    SIMAhandler *sima_handler; // of the craft, or 0; it hears when the glow was changed
    unsigned char glow_flags; // the flags that the model shows now
    R3Object *craft;
    LightGlow *light_glows; // one for each node of the glows that have a light; an array that the destructor deletes
    unsigned char flags; // ENGINE_ON at first

    FXCraftEngineBase(R3Object *craft) NAMED(FXCraftEngineBase__ctor);
    virtual const EngineGlows *RS_getEngineGlows(); virtual const char *RS_getEngineNodeName(); virtual ~FXCraftEngineBase(); virtual void RS_updateEngine(float frame_time); // FXCraftEngineBase's update
    virtual void RS_drawEngine(); virtual void RS_setEngineState(int state, float unused_1, float unused_2); virtual void RS_setEngineFlags(int flags); virtual const EngineFlames *RS_getEngineFlames(); // draws the glows of a ship
};

// The smoke and sparks of a damaged ship, probably.
struct FXCraftDamage {
    int unk_0;
    int state; // CRAFT_DAMAGE_... (craft_damage.h)
    float effect_time; // seconds: while effects are made, then until the next one
    float pause_time; // seconds until it starts again
    R3Object *craft;
    int unk_14;

    FXCraftDamage(R3Object *craft) NAMED(RS_fxCraftDamageInit);
    virtual ~FXCraftDamage(); virtual const CraftDamageSettings *RS_getDamageSettings();
};

struct OBJcapitalShip : R3Object {
    OBJcapitalShip(int type) : R3Object(type) { object_flags |= OBJECT_GLANCES_OFF; }
};

extern "C" const int calamari_cruiser_muzzles[6]; // the muzzles of its laser

// The one weapon of the Mon Calamari cruiser.
struct WPNcalamariCruiser : WPNbasicSingleWeapon {
    WPNCtrlSalvoLaser laser;

    WPNcalamariCruiser() : laser(this, 0, 6, calamari_cruiser_muzzles) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNcalamariCruiser__RS_init);
};

struct OBJcalamariCruiser : OBJcapitalShip, WPNcalamariCruiser, FXCraftEngineBase {
    OBJcalamariCruiser(int type) : OBJcapitalShip(type), FXCraftEngineBase(this) {}
    static OBJcalamariCruiser *RS_create(int type) NAMED(OBJcalamariCruiser__RS_create);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual void RS_delete();
    void RS_init() NAMED(OBJcalamariCruiser__RS_init);
    void RS_free() NAMED(OBJcalamariCruiser__RS_free);
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int calamari_headquarters_muzzles[11]; // the muzzles of its laser

struct WPNcalamariCruiserHQ : WPNbasicSingleWeapon {
    WPNCtrlSalvoLaser laser;

    WPNcalamariCruiserHQ() : laser(this, 0, 11, calamari_headquarters_muzzles) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNcalamariCruiserHQ__RS_init);
};

struct OBJcalamariCruiserHQ : OBJcapitalShip, WPNcalamariCruiserHQ, FXCraftEngineBase {
    OBJcalamariCruiserHQ(int type) : OBJcapitalShip(type), FXCraftEngineBase(this) {}
    static OBJcalamariCruiserHQ *RS_create(int type) NAMED(OBJcalamariCruiserHQ__RS_create);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual void RS_delete();
    void RS_init() NAMED(OBJcalamariCruiserHQ__RS_init);
    void RS_free();
    virtual void RS_update();
};

struct WPNimperialATSTLander : WPNbasic {
    WPNCtrlSalvoLaser first_laser;
    WPNCtrlSalvoLaser second_laser;
    int is_armed; // else it does not use its lasers

    WPNimperialATSTLander() : first_laser(this, 0, 0, 0), second_laser(this, 1, 0, 0), is_armed(0) {}
    void RS_setUpWeapons(R3Object *owner);
    virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
};

struct OBJimperialATSTLander : OBJcraft, WPNimperialATSTLander, SIMAhandler, FXCraftEngineBase {
    OBJimperialATSTLander(int type) NAMED(OBJimperialATSTLander__ctor);
    virtual void RS_init();
    static OBJimperialATSTLander *RS_create(int type) NAMED(OBJimperialATSTLander__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual const EngineGlows *RS_getEngineGlows();
    void RS_initFromLevel();
    virtual void RS_free();
};

struct OBJrebelCruiser : OBJcapitalShip, FXCraftEngineBase {
    OBJrebelCruiser(int type) : OBJcapitalShip(type), FXCraftEngineBase(this) {}
    static OBJrebelCruiser *RS_create(int type) NAMED(OBJrebelCruiser__RS_create);
    virtual void RS_delete();
    void RS_init() NAMED(OBJrebelCruiser__RS_init);
    virtual void RS_update();
    virtual const EngineGlows *RS_getEngineGlows();
    void RS_free();
};

struct OBJrebelCruiserIson : OBJrebelCruiser {
    OBJrebelCruiserIson(int type) : OBJrebelCruiser(type) {}
};

// How much of a rebel transport has been shot to pieces (RS_rebelTransportUpdateFires): one or two more of its engines burn with each step.
enum TransportDamage {
    TRANSPORT_WHOLE = 0,
    TRANSPORT_DAMAGE_1 = 1, // less than half of its health is left
    TRANSPORT_DAMAGE_2 = 2, // less than 30%
    TRANSPORT_DAMAGE_3 = 3, // less than 25%
    TRANSPORT_DAMAGE_4 = 4 // less than 10%
};

enum { MAX_TRANSPORT_FIRES = 4 };

// An engine that burns.
struct TransportFire {
    int effect; // or -1
    char node_name[16]; // where it is on the model: "eng_big_01" or "eng_small_01" and so on
    int is_big;
    int smoke; // the effect of its smoke, or -1
};

struct OBJrebelTransport : OBJcapitalShip, FXCraftEngineBase {
    unsigned int damage; // TRANSPORT_...
    unsigned char burning_small_engines; // these two: one bit for each
    unsigned char burning_big_engines;
    unsigned short fire_count;
    TransportFire fires[MAX_TRANSPORT_FIRES];

    void RS_clearFires()
    {
        burning_small_engines = 0;
        burning_big_engines = 0;
        damage = TRANSPORT_WHOLE;
        fire_count = 0;
        for (int i = 0; i < MAX_TRANSPORT_FIRES; i++) {
            fires[i].smoke = -1;
            fires[i].effect = -1;
        }
    }

    OBJrebelTransport(int type) : OBJcapitalShip(type), FXCraftEngineBase(this) {}
    virtual const EngineGlows *RS_getEngineGlows();
    static OBJrebelTransport *RS_create(int type) NAMED(OBJrebelTransport__RS_create);
    virtual void RS_delete();
    void RS_init() NAMED(OBJrebelTransport__RS_init); // sets up what all rebel transports share
    virtual void RS_update();
    void RS_free();
};

struct OBJimperialTanker : OBJcapitalShip, FXCraftEngineBase {
    OBJimperialTanker(int type) : OBJcapitalShip(type), FXCraftEngineBase(this) {}
    static OBJimperialTanker *RS_create(int type) NAMED(OBJimperialTanker__RS_create);
    virtual void RS_delete();
    void RS_init() NAMED(OBJimperialTanker__RS_init);
    virtual void RS_update();
    virtual const EngineGlows *RS_getEngineGlows();
    void RS_free();
};

struct OBJcrashedStarDestroyer : OBJcapitalShip {
    int ion_cannon_handles[8]; // handles of objects that belong to it, or -1; so are the next ones
    int small_gun_handles[14];
    int target_handles[3]; // its OBJsdBombTargets, or -1
    int is_destroyed; // all of them are

    OBJcrashedStarDestroyer(int type) : OBJcapitalShip(type) {}
    virtual void RS_update() NAMED(OBJcrashedStarDestroyer__RS_update); // updates a crashed one for one frame
    virtual void RS_draw(int mode);
};

struct OBJstarDestroyer : OBJcapitalShip, FXCraftEngineBase {
    // Handles of objects that belong to it, or -1. The nodes of its model where they are: star_destroyer_part_nodes, star_destroyer_ion_cannon_nodes and star_destroyer_small_gun_nodes.
    int part_handles[4];
    int ion_cannon_handles[8]; // the ones whose loss a script condition asks for (OBJstarDestroyerAI::RS_answerCondition)
    int small_gun_handles[42];

    OBJstarDestroyer(int type) : OBJcapitalShip(type), FXCraftEngineBase(this) {}
    void RS_free() NAMED(OBJstarDestroyer__RS_free);
    virtual void RS_setHidden(int is_hidden, int is_in_cutscene);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual void RS_delete();
    void RS_init() NAMED(OBJstarDestroyer__RS_init);
    virtual void RS_draw(int mode);
    virtual void RS_update() NAMED(OBJstarDestroyer__RS_update);
};

// An asteroid that somebody aims at.
struct TrackedAsteroid {
    unsigned short asteroid;
    int tracker; // the handle of its OBJasteroidTracker, or -1
};

// How one searchlight of a landing ship swings.
struct LandingShipSearchlight {
    float angles[2]; // in radians: how far each of its two ways to turn is on its sine
    float speeds[2]; // of the angles, for each second
};

struct OBJimperialLandingShip : OBJcraft, SIMAhandler, FXCraftEngineBase {
    unsigned char has_searchlights; // only in the first part of the Dantooine level
    unsigned char is_posed_at_once; // its update poses the model; the one with an AI does that later by itself
    LandingShipSearchlight searchlights[4];
    float part_1_angle; // goes around once in about three seconds

    OBJimperialLandingShip(int type) : OBJcraft(type), SIMAhandler(this), FXCraftEngineBase(this) {}
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJimperialLandingShip__RS_update); // updates a landing ship for one frame, without its AI
    static OBJimperialLandingShip *RS_create(int type) NAMED(OBJimperialLandingShip__RS_create);
    virtual void RS_delete();
    virtual int RS_isInside(float x, float z);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual float RS_getFloorHeight(float x, float z);
    virtual void RS_free();
};

struct OBJimperialLander : OBJcraft, SIMAhandler, FXCraftEngineBase {
    OBJimperialLander(int type) : OBJcraft(type), SIMAhandler(this), FXCraftEngineBase(this) {}
    static OBJimperialLander *RS_create(int type) NAMED(OBJimperialLander__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual void RS_free();
};

struct WPNimperialSubmarine : WPNbasic {
    WPNCtrlRocket rocket;
    int wake_handles[2]; // the wakes at its two sides, or -1

    WPNimperialSubmarine() : rocket(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNimperialSubmarine__RS_init);
};

struct OBJimperialSubmarine : OBJcraft, SIMAhandler, WPNimperialSubmarine {
    OBJimperialSubmarine(int type) : OBJcraft(type), SIMAhandler(this) {}
    virtual void RS_update() NAMED(OBJimperialSubmarine__RS_update);
    static OBJimperialSubmarine *RS_create(int type) NAMED(OBJimperialSubmarine__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_showHit(Message *message);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJblockadeRunner : OBJcapitalShip, FXCraftEngineBase, FXCraftDamage {
    OBJblockadeRunner(int type) : OBJcapitalShip(type), FXCraftEngineBase(this), FXCraftDamage(this) {}
    virtual const EngineGlows *RS_getEngineGlows();
    virtual void RS_delete();
    void RS_init() NAMED(OBJblockadeRunner__RS_init);
    void RS_free();
};

struct OBJimperialEscortCarrier : OBJcraft, FXCraftEngineBase, FXCraftDamage {
    int gun_handles[6]; // or -1; the first two are its OBJimpEscortCarrierFrontGunAIs

    OBJimperialEscortCarrier(int type) : OBJcraft(type), FXCraftEngineBase(this), FXCraftDamage(this) {}
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual void RS_delete();
    virtual void RS_init() NAMED(OBJimperialEscortCarrier__RS_init);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual void RS_free();
};

struct FXCraftEnginePlasma : FXCraftEngineBase {
    float brightness[2]; // of its flames; 1 at first
    float idle_brightness;
    float last_speed; // of the ship; 1e37 at first
    float lowest_speed;
    float highest_speed;

    FXCraftEnginePlasma(R3Object *craft, float idle_brightness, float lowest_speed, float highest_speed) NAMED(FXCraftEnginePlasma__ctor);
    virtual ~FXCraftEnginePlasma();
    virtual void RS_updateEngine(float frame_time);
    virtual void RS_drawEngine();
    virtual void RS_setEngineFlags(int flags);
    virtual void RS_setEngineState(int state, float unused_1, float unused_2);
};

struct ContrailPart {
    unsigned int id; // of its trail (RS_conTrailAdd): its number, and in the upper half how often that was taken; or 0
    float time; // seconds since it began or ended; below 0: it waits

    ContrailPart() : id(0), time(0.0f) {}
    ~ContrailPart(); // in con_trail.h
};

struct ContrailSettings {
    signed char count;
    const int *nodes; // of the model: where the trails start
    const FXPARAM_ConTrail *params;
    float first_speed; // from here on the ship can make them
    float full_speed; // and here it surely does
};

// The trails behind a ship.
struct FXCraftContrail {
    R3Object *craft;
    const ContrailSettings *settings; // 0 at first: then asked for with RS_getContrailSettings
    Curve strength; // of the trails: goes to 1 when they begin and back to 0
    float time_left; // seconds until they end; 0: they have ended, but the ship is still fast; -1 at first: they can begin
    float last_speed; // of the ship in the last frame
    int always_shows; // not only for players and their wingmen
    float forced_time; // for so many seconds there are trails at any height and speed
    float forced_alpha; // above 0: it counts instead of the humidity
    ContrailPart parts[4]; // one for each node

    FXCraftContrail(R3Object *craft, int always_shows) NAMED(FXCraftContrail__ctor);
    virtual ~FXCraftContrail(); virtual const ContrailSettings *RS_getContrailSettings();
    void RS_force(int is_forced, float seconds) NAMED(FXCraftContrail__RS_force);
};

// Which edges of a ship raise dust.
struct DustSettings {
    signed char count;
    const int *nodes; // of the model: the corners of an outline
    const FXPARAM_CraftSurfaceDust *params;
};

// The dust that a ship raises when it flies low.
struct FXCraftSurfaceDust {
    R3Object *craft;
    const DustSettings *settings; // 0 at first: then asked for with RS_getDustSettings
    CraftDust *dust; // 0 until it first flies low (craft_dust.h)

    FXCraftSurfaceDust(R3Object *craft) NAMED(FXCraftSurfaceDust__ctor);
    virtual ~FXCraftSurfaceDust(); virtual const DustSettings *RS_getDustSettings();
};

struct OBJxWing : OBJcraft, OBJxWingWeapons, WINGsimple, SIMAhandler, FXCraftEnginePlasma, FXCraftContrail, FXCraftSurfaceDust {
    OBJxWing(int type) NAMED(OBJxWing__ctor);
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual void RS_poseWings(float position);
    virtual void RS_init() NAMED(OBJxWing__RS_init);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_update() NAMED(OBJxWing__RS_update); // updates the ship for one frame
    virtual void RS_updateEffects();
    static OBJxWing *RS_create(int type) NAMED(OBJxWing__RS_create);
    virtual void RS_delete();
    virtual void RS_resetModelParts() NAMED(OBJxWing__RS_resetParts);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

extern "C" const int bwing_ion_muzzles[3]; // the muzzles of the B-wing's ion cannon
extern "C" const int bwing_rocket_ports[2]; // the ports of its rockets

struct OBJbWingWeapons : WPNbasic {
    OBJbWingLaser laser;
    WPNCtrlSalvoLaser ion; // probably its ion cannon
    WPNCtrlRocketPorts rocket;
    WINGbase *wings; // of the ship: its weapons only fire while they are open; may be 0

    OBJbWingWeapons() NAMED(OBJbWingWeapons__ctor);
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJbWingWeapons__RS_init);
};

struct OBJbWing : OBJcraft, OBJbWingWeapons, WINGsimple, SIMAhandler, FXCraftEnginePlasma, FXCraftSurfaceDust {
    OBJbWing(int type)
        : OBJcraft(type), WINGsimple(1, 1.2f, 1.2f), SIMAhandler(this), FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f),
          FXCraftSurfaceDust(this)
    {
    }

    static OBJbWing *RS_create(int type) NAMED(OBJbWing__RS_create);
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_poseWings(float position);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJbWing__RS_update);
    virtual void RS_updateEffects();
    virtual void RS_resetModelParts() NAMED(OBJbWing__RS_resetParts);
    virtual void RS_free();
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJcloudCarLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJcloudCarLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJcloudCarLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJcloudCarWeapons : WPNbasic {
    OBJcloudCarLaser laser;

    OBJcloudCarWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJcloudCarWeapons__RS_init);
};

struct OBJcloudCar : OBJcraft, OBJcloudCarWeapons, FXCraftEnginePlasma, FXCraftSurfaceDust {
    OBJcloudCar(int type) NAMED(OBJcloudCar__ctor);
    virtual int RS_destroyed(Message *message) NAMED(OBJcloudCar__RS_destroyed);
    static OBJcloudCar *RS_create(int type) NAMED(OBJcloudCar__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJcloudCar__RS_update);
    virtual void RS_updateEffects();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int snowspeeder_muzzles[2]; // the muzzles of its laser

struct OBJsnowSpeederLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    int shooter_handle; // the object whose muzzle it uses

    OBJsnowSpeederLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJsnowSpeederLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode); virtual void RS_setMuzzle(int object_handle, int muzzle);
};

struct OBJsnowSpeederWeapons : WPNbasic {
    OBJsnowSpeederLaser laser;

    OBJsnowSpeederWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJsnowSpeederWeapons__RS_init);
    // from which object they fire; muzzle: 1
    virtual void RS_setWeaponMuzzle(int object_handle, int muzzle) NAMED(OBJsnowSpeederWeapons__RS_setMuzzle);
};

struct OBJsnowSpeeder : OBJcraft, OBJsnowSpeederWeapons, SIMAhandler, FXCraftContrail, FXCraftSurfaceDust {
    FLAPsimple flap_1;
    FLAPsimple flap_2;
    FLAPsimple flap_3;
    FLAPsimple flap_4;
    int tow_cable_handle; // an OBJminiTowCable while a cutscene shows one, or -1

    OBJsnowSpeeder(int type) NAMED(OBJsnowSpeeder__ctor);
    virtual void RS_resetFlaps(); virtual void RS_updateFlaps(); virtual void RS_setFlapLimits();
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJsnowSpeeder__RS_update); // the same for the snow speeder
    virtual void RS_updateEffects();
    virtual int RS_csSendEvent(const CSEventMessage *event, int *result);
    virtual void RS_resetModelParts() NAMED(OBJsnowSpeeder__RS_resetParts);
    virtual void RS_free();
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJaWingLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJaWingLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJaWingLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

extern "C" const int a_wing_rocket_ports[2]; // the ports of its rockets

struct OBJaWingWeapons : WPNbasic {
    OBJaWingLaser laser;
    WPNCtrlRocketPorts rocket;

    OBJaWingWeapons() : laser(this, 0), rocket(this, 1, 2, a_wing_rocket_ports) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJaWingWeapons__RS_init);
};

struct OBJaWing : OBJcraft, OBJaWingWeapons, SIMAhandler, FXCraftEnginePlasma, FXCraftContrail, FXCraftSurfaceDust {
    FLAPsimple flap;
    float gun_angle; // the value for part 10 of its model
    int is_gun_angle_changed;

    OBJaWing(int type) NAMED(OBJaWing__ctor);
    virtual void RS_resetFlaps(); virtual void RS_updateFlaps();
    virtual void RS_resetParts(); // sets gun_angle to 0
    virtual void RS_poseParts(); // passes gun_angle on to the model
    virtual void RS_setFlapLimits();
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual void RS_resetModelParts();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    static OBJaWing *RS_create(int type) NAMED(OBJaWing__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJaWing__RS_update);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJyWingLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJyWingLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

struct WPNyWingIon : WPNCtrlLaser {
    WPNyWingIon(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual int RS_fire();
};

struct OBJyWingWeapons : WPNbasic {
    OBJyWingLaser laser;
    WPNyWingIon ion;
    WPNCtrlBomb bomb;

    OBJyWingWeapons() : laser(this, 0), ion(this, 2), bomb(this, 1) {}
    virtual int RS_fireWeapon(int index) NAMED(OBJyWingWeapons__RS_fireWeapon);
    virtual WPNCtrlBase *RS_getWeapon(int index) NAMED(OBJyWingWeapons__RS_getWeapon);
        virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJyWingWeapons__RS_init);
};

struct OBJyWing : OBJcraft, OBJyWingWeapons, SIMAhandler, FXCraftEnginePlasma, FXCraftSurfaceDust {
    OBJyWing(int type) NAMED(OBJyWing__ctor);
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual const DustSettings *RS_getDustSettings();
    static OBJyWing *RS_create(int type) NAMED(OBJyWing__RS_create);
    virtual void RS_delete();
    virtual void RS_init() NAMED(OBJyWing__RS_init);
    virtual void RS_update() NAMED(OBJyWing__RS_update);
    virtual void RS_updateEffects();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual void RS_free();
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJimperialShuttleLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJimperialShuttleLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJimperialShuttleLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJimperialShuttleRearLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJimperialShuttleRearLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJimperialShuttleRearLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJimperialShuttleWeapons : WPNbasic {
    OBJimperialShuttleLaser laser;
    OBJimperialShuttleRearLaser rear_laser;

    OBJimperialShuttleWeapons() : laser(this, 0), rear_laser(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJimperialShuttleWeapons__RS_init);
};

struct OBJimperialShuttle : OBJcraft, OBJimperialShuttleWeapons, WINGsimple, SIMAhandler, FXCraftEnginePlasma, FXCraftContrail,
                            FXCraftSurfaceDust {
    int are_gun_parts_changed;
    float gun_part_values[6]; // the values for parts 11 to 16 of its model

    OBJimperialShuttle(int type) NAMED(OBJimperialShuttle__ctor);
    virtual void RS_resetParts(); // sets gun_part_values to 0
    virtual void RS_poseParts(); // passes it on to the model
    virtual void RS_poseWings(float position);
    virtual void RS_resetModelParts();
    static OBJimperialShuttle *RS_create(int type) NAMED(OBJimperialShuttle__RS_create);
    virtual void RS_delete();
    virtual void RS_init() NAMED(OBJimperialShuttle__RS_init);
    virtual void RS_update() NAMED(OBJimperialShuttle__RS_update); // updates the Imperial shuttle for one frame
    virtual void RS_updateEffects();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_free() NAMED(OBJimperialShuttle__RS_free); // removes what the shuttle has
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

// How a TIE falls when it is shot down.
enum {
    TIE_FALL_NONE = 0,
    TIE_FALL_TURN = 1, // it turns away and leaves pieces behind
    TIE_FALL_DROP_DEBRIS = 2, // it drops and leaves pieces behind
    TIE_FALL_DROP = 3
};

template <class BASE>
struct OBJtieCraft : BASE {
    int fall_kind; // TIE_FALL_...
    Quaternion fall_turn; // how its direction changes in one frame, for TIE_FALL_TURN
    Vec3 spin_axis;
    float spin_speed; // in degrees per second
    float unk_184;
    float fall_time; // until it explodes, in seconds
    float debris_time; // until the next piece comes off

    OBJtieCraft(int type);
    virtual ~OBJtieCraft();
    void RS_startFall(int fall_kind);
    void RS_startFallTurning(const EffectPlace *place);
    void RS_startFallWithDebris(const EffectPlace *place);
    virtual int RS_destroyed(Message *message);
    virtual void RS_init();
    virtual void RS_free();
    int RS_isFalling();
};

extern "C" void OBJtieCraft__RS_startFall(OBJtieCraft<OBJcraft> *craft, int fall_kind); // shoots it down: it begins to fall

extern "C" const int tie_fighter_muzzles[2]; // the muzzles of the TIE Fighter's laser

struct TIELaser : WPNCtrlSalvoLaser {
    TIELaser(WPNbasic *weapons, int index) : WPNCtrlSalvoLaser(weapons, index, 2, tie_fighter_muzzles) {}
};

struct TIEWeapons : WPNbasicSingleWeapon {
    TIELaser laser;

    TIEWeapons() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapons(R3Object *owner) NAMED(TIEWeapons__RS_init);
};

struct TIEglow : R3instCallback {
    int unk_4; // set by its RS_onModelChanged
    R3Object *object;

    TIEglow(R3Object *object) NAMED(TIEglow__ctor);
    virtual void RS_onModelChanged();
};

struct TIEtrail : R3instCallback {
    int unk_4; // set by its RS_onModelChanged
    R3Object *object;

    TIEtrail(R3Object *object) NAMED(TIEtrail__ctor);
    virtual void RS_onModelChanged();
};

struct OBJtieFighter : OBJtieCraft<OBJcraft>, TIEWeapons, TIEglow, TIEtrail, FXCraftSurfaceDust {
    OBJtieFighter(int type) NAMED(OBJtieFighter__ctor);
    virtual const DustSettings *RS_getDustSettings();
    static OBJtieFighter *RS_create(int type) NAMED(OBJtieFighter__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_update() NAMED(OBJtieFighter__RS_update);
    virtual void RS_updateEffects();
    virtual const char *RS_getBrokenWingModelName(int piece);
};

extern "C" const int tie_interceptor_muzzles[2]; // the muzzles of the TIE Interceptor's laser: 0 and 1

struct TIEInterceptorLaser : WPNCtrlSalvoLaser {
    TIEInterceptorLaser(WPNbasic *weapons, int index) : WPNCtrlSalvoLaser(weapons, index, 2, tie_interceptor_muzzles) {}
};

struct TIEInterceptorWeapons : WPNbasicSingleWeapon {
    TIEInterceptorLaser laser;

    TIEInterceptorWeapons() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapons(R3Object *owner) NAMED(TIEInterceptorWeapons__RS_init);
};

struct OBJtieInterceptor : OBJtieCraft<OBJcraft>, TIEInterceptorWeapons, FXCraftSurfaceDust {
    OBJtieInterceptor(int type) : OBJtieCraft<OBJcraft>(type), FXCraftSurfaceDust(this) {}
    static OBJtieInterceptor *RS_create(int type) NAMED(OBJtieInterceptor__RS_create);
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update() NAMED(OBJtieInterceptor__RS_update);
    virtual void RS_updateEffects();
    virtual const char *RS_getBrokenWingModelName(int piece);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct TIEBomberLaser : WPNCtrlSalvoLaser {
    TIEBomberLaser(WPNbasic *weapons, int index);
};

struct TIEBomberWeapons : WPNbasic {
    TIEBomberLaser laser;

    TIEBomberWeapons();
    virtual int RS_fireWeapon(int index);
    virtual void RS_initWeapons(R3Object *owner) NAMED(TIEBomberWeapons__RS_init);
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual unsigned int RS_getWeaponCount();
};

struct WPNtieBomber : WPNbasic {
    WPNCtrlRocket rocket;
    WPNCtrlBomb bomb;

    WPNtieBomber() : rocket(this, 0), bomb(this, 1) {}
    virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNtieBomber__RS_init);
};

struct OBJtieBomber : OBJtieCraft<OBJcraft>, WPNtieBomber, FXCraftSurfaceDust {
    OBJtieBomber(int type) : OBJtieCraft<OBJcraft>(type), FXCraftSurfaceDust(this) {}
    static OBJtieBomber *RS_create(int type) NAMED(OBJtieBomber__RS_create);
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_update() NAMED(OBJtieBomber__RS_update); // the ship's own version of this virtual function
    virtual void RS_updateEffects();
};

struct OBJtieHunterLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    WINGbase *wings; // of the ship: its weapons only fire while they are open; may be 0

    OBJtieHunterLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJtieHunterLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

extern "C" const int tie_hunter_ion_muzzles[3]; // the muzzles of the TIE Hunter's ion cannon
extern "C" const int tie_hunter_rocket_ports[2]; // the ports of its rockets

struct OBJtieHunterWeapons : WPNbasic {
    OBJtieHunterLaser laser;
    WPNCtrlSalvoLaser ion; // probably its ion cannon
    WPNCtrlRocketPorts rocket;
    WINGbase *wings; // of the ship: its weapons only fire while they are open; may be 0

    OBJtieHunterWeapons() NAMED(OBJtieHunterWeapons__ctor);
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJtieHunterWeapons__RS_init);
};

struct OBJtieHunter : OBJtieCraft<OBJcraft>, OBJtieHunterWeapons, WINGsimple, SIMAhandler, FXCraftEnginePlasma,
                      FXCraftSurfaceDust {
    OBJtieHunter(int type)
        : OBJtieCraft<OBJcraft>(type), WINGsimple(1, 1.2f, 1.2f), SIMAhandler(this),
          FXCraftEnginePlasma(this, 0.0f, 100.0f, 400.0f), FXCraftSurfaceDust(this)
    {
    }

    static OBJtieHunter *RS_create(int type) NAMED(OBJtieHunter__RS_create);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual void RS_poseWings(float position);
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_resetModelParts() NAMED(OBJtieHunter__RS_moveWingParts);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update() NAMED(OBJtieHunter__RS_update);
    virtual void RS_updateEffects();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJjSFLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJjSFLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJjSFLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJjSFWeapons : WPNbasic {
    OBJjSFLaser laser;
    WPNCtrlRocket rocket;

    OBJjSFWeapons() : laser(this, 0), rocket(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJjSFWeapons__RS_init);
};

struct OBJjSF : OBJcraft, OBJjSFWeapons, FXCraftEnginePlasma, FXCraftContrail, FXCraftSurfaceDust {
    OBJjSF(int type) NAMED(OBJjSF__ctor);
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    static OBJjSF *RS_create(int type) NAMED(OBJjSF__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJjSF__RS_update);
    virtual void RS_updateEffects();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJnSFLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJnSFLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJnSFLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJnSFWeapons : WPNbasic {
    OBJnSFLaser laser;
    WPNCtrlRocket rocket;

    OBJnSFWeapons() : laser(this, 0), rocket(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJnSFWeapons__RS_init);
};

// How many shots the laser of the Millennium Falcon fires at once.
enum {
    FALCON_FIRE_SINGLE = 0,
    FALCON_FIRE_LINKED = 1, // two muzzles
    FALCON_FIRE_ALL = 2 // all eight
};

struct OBJmilleniumFalconLaser : WPNCtrlLaser {
    unsigned char next_muzzle; // of the upper gun, probably; the other one has eight as well
    unsigned char fires_second_gun; // next time: it shoots only half as often
    int is_second_gun_on;
    int is_first_gun_on; // whether the first gun is on: OBJmilleniumFalconPlayer::RS_update sets it
    int fire_mode; // see FALCON_FIRE_...
    WeaponTarget targets[2]; // what the two guns aim at

    OBJmilleniumFalconLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused) NAMED(OBJmilleniumFalconLaser__RS_resetSettings); virtual int RS_fire() NAMED(OBJmilleniumFalconLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode) NAMED(OBJmilleniumFalconLaser__RS_setFireMode);
};

extern "C" const int millenium_falcon_rocket_ports[2]; // the ports of its rockets

struct OBJmilleniumFalconWeapons : WPNbasic {
    OBJmilleniumFalconLaser laser;
    WPNCtrlRocketPorts rocket;

    OBJmilleniumFalconWeapons() : laser(this, 0), rocket(this, 1, 2, millenium_falcon_rocket_ports) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJmilleniumFalconWeapons__RS_init);
};

struct OBJmilleniumFalcon : OBJcraft, OBJmilleniumFalconWeapons, SIMAhandler, FXCraftEnginePlasma, FXCraftSurfaceDust {
    float part_angles[6]; // the values for parts 19 to 24 of its model
    int are_part_angles_changed;

    OBJmilleniumFalcon(int type) NAMED(OBJmilleniumFalcon__ctor);
    virtual void RS_poseParts(); // passes part_angles on to the model
    virtual void RS_resetParts() NAMED(OBJmilleniumFalcon__RS_resetParts); // sets the first four of it to 0
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual void RS_resetModelParts();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJmilleniumFalcon__RS_update); // the ship's own version of this virtual function
    virtual void RS_updateEffects();
    static OBJmilleniumFalcon *RS_create(int type) NAMED(OBJmilleniumFalcon__RS_create);
    virtual void RS_delete();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJslaveLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJslaveLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJslaveLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

extern "C" const int slave_rocket_ports[2]; // the ports of its rockets

struct OBJslaveWeapons : WPNbasic {
    OBJslaveLaser laser;
    WPNCtrlRocketPorts rocket;

    OBJslaveWeapons() : laser(this, 0), rocket(this, 1, 2, slave_rocket_ports) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJslaveWeapons__RS_init);
};

struct OBJslave : OBJcraft, OBJslaveWeapons, WINGsimple, SIMAhandler, FXCraftEnginePlasma, FXCraftSurfaceDust {
    FLAPsimple flap_1;
    FLAPsimple flap_2;
    FLAPsimple flap_3; // moves two parts

    OBJslave(int type) NAMED(OBJslave__ctor);
    virtual void RS_resetFlaps(); virtual void RS_updateFlaps();
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_poseWings(float position);
    static OBJslave *RS_create(int type) NAMED(OBJslave__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    void RS_setFlapLimits() NAMED(OBJslave__RS_setFlapLimits);
    virtual void RS_update() NAMED(OBJslave__RS_update); // for Slave I
    virtual void RS_updateEffects();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual void RS_resetModelParts() NAMED(OBJslave__RS_resetParts);
    virtual void RS_free();
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int tie_vader_muzzles[2]; // the muzzles of the TIE Advanced's laser: 0 and 1
extern "C" const int tie_vader_rocket_ports[2]; // the ports of its rockets: 2 and 3

struct TIEVaderLaser : WPNCtrlSalvoLaser {
    TIEVaderLaser(WPNbasic *weapons, int index) : WPNCtrlSalvoLaser(weapons, index, 2, tie_vader_muzzles) {}
};

struct TIEVaderWeapons : WPNbasic {
    TIEVaderLaser laser;
    WPNCtrlRocketPorts rocket;

    TIEVaderWeapons() : laser(this, 1), rocket(this, 0, 2, tie_vader_rocket_ports) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(TIEVaderWeapons__RS_init);
};

struct OBJtieVader : OBJtieCraft<OBJcraft>, TIEVaderWeapons, FXCraftSurfaceDust {
    OBJtieVader(int type) NAMED(OBJtieVader__ctor);
    virtual const DustSettings *RS_getDustSettings();
    static OBJtieVader *RS_create(int type) NAMED(OBJtieVader__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update() NAMED(OBJtieVader__RS_update); // the ship's own version of this virtual function
    virtual void RS_updateEffects();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJrudisCarLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    WINGbase *wings; // of the car: it only fires while these are open; may be 0

    OBJrudisCarLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJrudisCarLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

extern "C" const int rudis_car_rocket_ports[2]; // the ports of its rockets

struct OBJrudisCarWeapons : WPNbasic {
    OBJrudisCarLaser laser;
    WPNCtrlRocketPorts rocket;

    OBJrudisCarWeapons() : laser(this, 0), rocket(this, 1, 2, rudis_car_rocket_ports) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJrudisCarWeapons__RS_init);
};

struct OBJrudisCar : OBJcraft, OBJrudisCarWeapons, SIMAhandler, WINGsimple, FXCraftEnginePlasma, FXCraftContrail {
    float unk_330; // the value for part 25 of its model

    OBJrudisCar(int type) NAMED(OBJrudisCar__ctor);
    virtual void RS_poseWings(float position);
    virtual void RS_init();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual void RS_update() NAMED(OBJrudisCar__RS_update); // the same for Rudi's car
    virtual void RS_updateEffects();
    virtual void RS_delete();
    virtual void RS_resetModelParts() NAMED(OBJrudisCar__RS_resetParts);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJnSF : OBJcraft, OBJnSFWeapons, FXCraftEnginePlasma, FXCraftContrail, FXCraftSurfaceDust {
    OBJnSF(int type) NAMED(OBJnSF__ctor);
    virtual int RS_getPilotCount();
    virtual int RS_getPilotNode(int pilot);
    static OBJnSF *RS_create(int type) NAMED(OBJnSF__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJnSF__RS_update);
    virtual void RS_updateEffects();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJskyHopperLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJskyHopperLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJskyHopperWeapons : WPNbasic {
    OBJskyHopperLaser laser;

    OBJskyHopperWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index) NAMED(OBJskyHopperWeapons__RS_getWeapon); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJskyHopperWeapons__RS_init);
};

struct OBJskyHopper : OBJcraft, OBJskyHopperWeapons, FXCraftEnginePlasma, FXCraftContrail, FXCraftSurfaceDust {
    OBJskyHopper(int type) NAMED(OBJskyHopper__ctor);
    static OBJskyHopper *RS_create(int type) NAMED(OBJskyHopper__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJskyHopper__RS_update); // updates the ship
    virtual void RS_updateEffects();
    virtual const EngineGlows *RS_getEngineGlows();
    virtual const EngineFlames *RS_getEngineFlames();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct WPNseekerBall : WPNbasicSingleWeapon {
    WPNCtrlLaser laser;

    WPNseekerBall() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
};

struct OBJseekerBall : OBJcraft, WPNseekerBall {
    float last_speed; // in the last frame
    float sound_speed; // it makes a sound when it gets faster than this

    OBJseekerBall(int type) : OBJcraft(type) {}
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJseekerBall__RS_update);
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJmawTrainEngine : OBJcraft {
    unsigned char is_engine; // by the name of its model: not one of the wagons
    unsigned char unk_161[0x168 - 0x161];

    OBJmawTrainEngine(int type) : OBJcraft(type) {}
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
};

struct OBJimperialLanderBox : OBJcraft, SIMAhandler {
    OBJimperialLanderBox(int type) : OBJcraft(type), SIMAhandler(this) {}
    static OBJimperialLanderBox *RS_create(int type) NAMED(OBJimperialLanderBox__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_free();
};

struct OBJprobeDroidLaser : WPNCtrlLaser {
    OBJprobeDroidLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
};

struct OBJprobeDroidWeapons : WPNbasicSingleWeapon {
    OBJprobeDroidLaser laser;

    OBJprobeDroidWeapons() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJprobeDroidWeapons__RS_init);
};

struct OBJprobeDroid;
struct OBJrebelTransport;

extern "C" {
int RS_probedroidStartCrash(OBJprobeDroid *droid, int kind, Message *message); // it is shot down (kind: see PROBE_DROID_...); returns whether it is gone at once
void RS_probedroidUpdateCrash(OBJprobeDroid *droid); // updates it while it crashes
}

// What the probe droid does when it is shot down (RS_probedroidStartCrash).
enum {
    PROBE_DROID_NO_CRASH = 0, // it is not shot down
    PROBE_DROID_EXPLODES = 1, // at once
    PROBE_DROID_CRASH_2 = 2, // it spins and falls until it hits something or its time is up
    PROBE_DROID_CRASH_3 = 3 // the same, but the hit also gives it a push
};

// How the probe droid crashes.
struct ProbeDroidPart {
    int kind; // see PROBE_DROID_...
    float time_left; // until it explodes in the air
    float fall_acceleration; // for each second
    float spin_speed; // in degrees per second
    Vec3 spin_axis;

    ProbeDroidPart() NAMED(ProbeDroidPart__ctor);
};

struct OBJprobeDroid : OBJcraft, OBJprobeDroidWeapons, SIMAhandler {
    float unk_200; // counts from 0 to 2 pi again and again while is_search_light_tilted is set; nothing seems to use it
    unsigned char is_search_light_tilted; // in most parts of the Dantooine level: one part of its model is turned
    unsigned char unk_205[0x208 - 0x205];
    ProbeDroidPart crash;
    int is_shot_down;

    OBJprobeDroid(int type) : OBJcraft(type), SIMAhandler(this) { is_shot_down = 0; }
    virtual int RS_chooseCrash(Message *message); // it is shot down: chooses how it crashes; returns whether it is gone at once
    virtual void RS_init() NAMED(OBJprobeDroid__RS_init); // sets it up, without its AI
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct WPNimperialDrone : WPNbasic {
    WPNCtrlSalvoLaser laser;
    WPNCtrlRocket rocket;

    WPNimperialDrone() : laser(this, 0, 0, 0), rocket(this, 1) {}
    virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    void RS_setUpWeapons(R3Object *owner);
};

template <class BASE, class WEAPONS>
struct OBJimperialDrone : BASE, WEAPONS {
    OBJimperialDrone(int type);
    virtual void RS_init();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual void RS_free();
};

template <class BASE>
struct OBJsailBarge : BASE, SIMAhandler {
    unsigned char unk_17c[0x180 - 0x17c];

    OBJsailBarge(int type) : BASE(type), SIMAhandler(this) {}
    virtual int RS_hasNoFloorHeight();
    virtual int RS_isInside(float x, float z);
    virtual void RS_init();
    virtual void RS_update();
};

template <class BASE>
struct OBJrepublicGunship : BASE {
    int part_handles[8]; // objects of their own that go with it, or -1

    OBJrepublicGunship(int type) : BASE(type) {}
    virtual void RS_update();
    static OBJrepublicGunship *RS_create(int type);
    virtual void RS_free();
    virtual void RS_delete();
    virtual void RS_init();
};

template <class BASE>
struct OBJskiff : BASE {
    OBJskiff(int type) : BASE(type) {}
    virtual void RS_update();
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_init();
    virtual void RS_free();
};

struct OBJmilleniumFalconGunLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJmilleniumFalconGunLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual int RS_fire() NAMED(OBJmilleniumFalconGunLaser__RS_fire);
    virtual void RS_setOwner(R3Object *owner);
    virtual void RS_setFireMode(int fire_mode);
    virtual void RS_resetSettings(int unused);
};

struct OBJmilleniumFalconGunWeapons : WPNbasic {
    OBJmilleniumFalconGunLaser laser;

    OBJmilleniumFalconGunWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJmilleniumFalconGunWeapons__RS_init);
};

struct OBJaTATGun : OBJcraft, OBJaTATGunWeapons, SIMAhandler {
    OBJaTATGun(int type) NAMED(OBJaTATGun__ctor);
    virtual void RS_init() NAMED(OBJaTATGun__RS_init); // sets up the gun on an AT-AT
    void RS_free() NAMED(OBJaTATGun__RS_free);
    virtual void RS_update() NAMED(OBJaTATGun__RS_update); // and for the gun on an AT-AT
    virtual void RS_delete();
    virtual void RS_resetModelParts() NAMED(OBJaTATGun__RS_resetParts);
};

// The guns that a player can sit at. aim_angles are the values for the parts of the model that turn: where he aims, in radians.
struct OBJmilleniumFalconGun : OBJcraft, OBJmilleniumFalconGunWeapons, SIMAhandler {
    float aim_angles[3]; // for parts 8 to 10
    int is_aim_changed;

    OBJmilleniumFalconGun(int type) : OBJcraft(type), SIMAhandler(this) {}
    virtual void RS_poseParts(); virtual void RS_resetParts();
    virtual void RS_resetModelParts();
    virtual void RS_init() NAMED(OBJmilleniumFalconGun__RS_init);
    void RS_setAimPitch(float angle) NAMED(OBJmilleniumFalconGun__RS_setAimPitch);
    virtual void RS_update() NAMED(OBJmilleniumFalconGun__RS_update);
    virtual void RS_delete();
    void RS_free() NAMED(OBJmilleniumFalconGun__RS_free);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJmilleniumFalconMiniGunLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJmilleniumFalconMiniGunLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

extern "C" const int falcon_mini_gun_muzzles[1]; // where the laser fires from: a node of the model

struct OBJmilleniumFalconMiniGunWeapons : WPNbasic {
    OBJmilleniumFalconMiniGunLaser laser;

    OBJmilleniumFalconMiniGunWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJmilleniumFalconMiniGunWeapons__RS_init);
};

struct OBJmilleniumFalconMiniGun : OBJcraft, OBJmilleniumFalconMiniGunWeapons, SIMAhandler {
    float aim_angles[2]; // for parts 1 and 2
    int is_aim_changed;

    OBJmilleniumFalconMiniGun(int type) : OBJcraft(type), SIMAhandler(this) {}
    virtual void RS_poseParts(); virtual void RS_resetParts();
    virtual void RS_resetModelParts();
    virtual void RS_init() NAMED(OBJmilleniumFalconMiniGun__RS_init);
    void RS_setAimPitch(float angle) NAMED(OBJmilleniumFalconMiniGun__RS_setAimPitch);
    virtual void RS_update() NAMED(OBJmilleniumFalconMiniGun__RS_update);
    virtual void RS_delete();
    void RS_free() NAMED(OBJmilleniumFalconMiniGun__RS_free);
};

struct OBJimperialShuttleGunLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;

    OBJimperialShuttleGunLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJimperialShuttleGunLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJimperialShuttleGunWeapons : WPNbasic {
    OBJimperialShuttleGunLaser laser;

    OBJimperialShuttleGunWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJimperialShuttleGunWeapons__RS_init);
};

struct OBJimperialShuttleGun : OBJcraft, OBJimperialShuttleGunWeapons, SIMAhandler {
    float aim_angles[3]; // for parts 2 to 4
    int is_aim_changed;

    OBJimperialShuttleGun(int type) : OBJcraft(type), SIMAhandler(this) {}
    virtual void RS_poseParts(); virtual void RS_resetParts();
    virtual void RS_resetModelParts();
    virtual void RS_init() NAMED(OBJimperialShuttleGun__RS_init);
    void RS_setAimPitch(float angle) NAMED(OBJimperialShuttleGun__RS_setAimPitch);
    virtual void RS_update() NAMED(OBJimperialShuttleGun__RS_update);
    virtual void RS_delete();
    void RS_free() NAMED(OBJimperialShuttleGun__RS_free);
};

struct OBJimperialTripodGunLaser : WPNCtrlSalvoLaser {
    unsigned char unk_90;
    int fire_mode;

    OBJimperialTripodGunLaser(WPNbasic *weapons, int index, int muzzle_count, const int *muzzles)
        : WPNCtrlSalvoLaser(weapons, index, muzzle_count, muzzles)
    {
    }
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

struct WPNimperialTripodGunIon : WPNCtrlLaser {
    WPNimperialTripodGunIon(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual int RS_fire();
};

extern "C" const int imperial_tripod_gun_muzzles[1]; // the muzzle of its laser

struct OBJimperialTripodGunWeapons : WPNbasicSingleWeapon {
    OBJimperialTripodGunLaser laser;
    WPNimperialTripodGunIon ion;

    OBJimperialTripodGunWeapons() : laser(this, 0, 1, imperial_tripod_gun_muzzles), ion(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJimperialTripodGunWeapons__RS_init);
};

struct OBJimperialTripodGun : OBJcraft, OBJimperialTripodGunWeapons, SIMAhandler {
    float aim_angles[2]; // for parts 1 and 2
    int is_aim_changed;

    OBJimperialTripodGun(int type) NAMED(OBJimperialTripodGun__ctor);
    virtual void RS_poseParts(); virtual void RS_resetParts();
    virtual void RS_resetModelParts();
    virtual void RS_init() NAMED(OBJimperialTripodGun__RS_init);
    void RS_setAimPitch(float angle) NAMED(OBJimperialTripodGun__RS_setAimPitch);
    virtual void RS_update() NAMED(OBJimperialTripodGun__RS_update);
    virtual void RS_delete();
    void RS_free() NAMED(OBJimperialTripodGun__RS_free);
};

// What draws one flat picture of a laser.
struct WPNLaserImageServices {
    unsigned char texture; // which one
    unsigned char texture_count;
    Color color;
    float half_width;
    float length;
    float texture_length; // the texture starts again after so much
    float texture_start; // probably always 0: where in the texture it begins

    virtual LoadedTexture *RS_getTexture(int index) = 0;
};

struct WPNLaserImage : WPNLaserImageServices, R3Object {
    float time_left; // in seconds
    float offset; // so far in front of the muzzle
    int object_handle; // whose muzzle it is, or -1
    int model; // the object's model_handle at the start; with another one it goes away
    int muzzle; // a node of that model, or -1

    void RS_init(const Transform &place, unsigned char texture, float half_width, float length);

    WPNLaserImage(int type) : R3Object(type) {}
    virtual ~WPNLaserImage();
    virtual void RS_draw(int mode);
};

// The flash at a muzzle.
struct WPNLaserNozzle : WPNLaserImage {
    WPNLaserNozzle(int type) : WPNLaserImage(type) {}
    virtual ~WPNLaserNozzle();
    virtual LoadedTexture *RS_getTexture(int index);
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_setTransform(const Transform *transform);
};

extern "C" void RS_objectAddType(WObject *object, int type); // gives it another type

inline void WPNLaserImage::RS_init(const Transform &place, unsigned char texture, float half_width, float length)
{
    this->texture = texture;
    texture_count = 6; // LASER_COLOR_COUNT
    this->half_width = half_width;
    this->length = length;
    texture_length = length;
    texture_start = 0.0f;
    color.a = 255;
    RS_objectAddType(this, GRP_LASERS);
    RS_setTransform(&place);
}

struct WPNLaserCustomDraw : WPNLaserImageServices {
    virtual LoadedTexture *RS_getTexture(int index);
};

// A laser that is an object of its own. Nothing in the game seems to make one.
struct OBJlaser : R3Object, WPNLaserCustomDraw {
    unsigned char unk_174[0x17c - 0x174];
    int owner_handle; // it moves along with this object
    unsigned char unk_180[0x1a8 - 0x180];
    float speed;
    unsigned char unk_1ac[0x1c0 - 0x1ac];
    float range_left; // how far it still flies

    OBJlaser(int type) : R3Object(type) {}
    int RS_move() NAMED(OBJlaser__RS_move); // moves it; returns whether it still flies
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

extern "C" {
extern LoadedTexture waterfall_textures[2]; // the water of the waterfalls
extern TextureObject waterfall_dots_texture; // random dots, for them as well
extern unsigned char *waterfall_dots; // the pixels of those
extern int waterfall_count; // how many waterfalls were made; with 0, the textures are not loaded yet
extern const char *waterfall_texture_names[2]; // the names of their textures

int RS_atatHeadNodeDrawCb(NodeCallbackInfo *info); // asks info->user, an AT-AT, with its RS_changeNodeMatrix
int RS_modelInstanceIsMini(int model_handle); // whether it is a mini instance (MiniInstance): not 0, and its lowest bit is not set
void RS_modelInstanceRemove(int model_handle); // releases what an object holds in model_handle
void RS_modelInstanceForgetSphere(int model_handle); // the sphere around it must be worked out again when it is asked for
void RS_fxCraftDamageUpdate(FXCraftDamage &damage, float seconds); // moves on the effects of a damaged ship
void RS_craftBreakWings(OBJcraft *craft); // the wings of a TIE break into pieces, if it has models for them

void RS_weaponsSetOwner(WPNbasic *weapons, R3Object *owner); // sets the owner of every weapon
void RS_weaponsRelease(WPNbasic &weapons); // releases every weapon when the ship is removed
void RS_weaponsUpdate(WPNbasic &weapons); // updates every weapon for one frame
void RS_contrailUpdate(FXCraftContrail &contrail, float frame_time); // updates a ship's contrails
void RS_surfaceDustUpdate(FXCraftSurfaceDust &dust, float frame_time); // updates the dust that a ship raises
OBJcharacterWeapon *RS_characterGetWeapon(R3Object *character); // the weapon in its hand
void RS_characterWeaponSetOwner(OBJcharacterWeapon *weapon, int owner_handle, int node); // puts it into a character's hand
void RS_harpoonInit(OBJcharacterWeaponHarpoon *harpoon, int type);
// Gives it the angles gun_yaw and gun_pitch that a character with one has at first.
void RS_harpoonInitAim(OBJcharacterWeaponHarpoon *harpoon, float *yaw, float *pitch);
int RS_weaponTypeIsRifle(int type); // whether it is a rifle
const char *RS_weaponTypeGetModelName(int type); // the usual model
OBJcharacterWeaponLightSaber *RS_characterGetLightSaber(OBJcharacter *character); // the light saber that it holds, or 0
OBJcharacterWeapon *RS_characterGetSecondWeapon(R3Object *character); // its second weapon
void RS_harpoonUpdateAim(OBJcharacterWeaponHarpoon *harpoon, float *yaw, float *pitch); // does nothing
void RS_harpoonAimAtWalker(OBJcharacterWeaponHarpoon *harpoon, int walker_handle, int part); // shoots it at a part of a walker
void RS_harpoonStartClimb(OBJcharacterWeaponHarpoon *harpoon); // its owner starts to climb up the rope
float RS_harpoonGetPlugDistance(OBJcharacterWeaponHarpoon *harpoon); // how far it is from its plug, or 100000 if it hangs at nothing
extern const Vec3 harpoon_plug_offset; // where the plug sticks, seen from the part of the walker
void RS_harpoonPlugShoot(OBJcharacterWeaponHarpoonPlug *plug, int walker_handle, int part); // shoots the plug
void RS_harpoonPlugInit(OBJcharacterWeaponHarpoonPlug *plug, int harpoon_handle);
void RS_harpoonLetGo(OBJcharacterWeaponHarpoon *harpoon); // lets go of what it hangs at
void RS_saberStrikeAt(OBJcharacterWeaponLightSaber *saber, const Vec3 *place); // strikes at a place
void RS_saberStartCombo(OBJcharacterWeaponLightSaber *saber, int strike); // starts one of the blows of a combination: 0 to 3
void RS_saberFindStrikeSide(OBJcharacterWeaponLightSaber *saber, const Vec3 *place); // finds out on which side a place is
void RS_saberSwing(OBJcharacterWeaponLightSaber *saber); // the second half of a blow
void RS_saberFollowThrough(OBJcharacterWeaponLightSaber *saber); // the arm goes on after it
void RS_saberSwingAgain(OBJcharacterWeaponLightSaber *saber); // the second half of the next blow
// Moves the arm to the pose of the saber; the seven are its angles. Returns whether it has got there.
int RS_saberMoveArm(OBJcharacterWeaponLightSaber *saber, float *angle_0, float *angle_1, float *angle_2, float *angle_3, float *angle_4, float *angle_5, float *angle_6);
void RS_l3dRemoveObject(L3Dobject *l3d_obj, int handle); // takes the object off the list of those made from l3d_obj
void RS_simpleObjectInit(OBJsimple *object, L3Dobject *l3d_obj); // sets up what all simple objects share
int RS_simpleObjectSetDestroyedModel(OBJsimple *object, const char *model); // model: 0 for one called "destroyed" or "dest02" in the object's own model file; returns whether there is one
void RS_l3dGetTransform(Transform *transform, L3Dobject *l3d_obj); // sets it to where the level data puts the object
void RS_recordPlaceAtObject(L3Dobject *l3d_obj, const Transform *transform); // the other way: writes the place into the level data
void RS_objectSetAiMode(R3Object *object, int mode);
int RS_objOwnerPlayerIndex(R3Object *object); // the player that it belongs to, or -1
// These two get the angles of the arm that holds the light saber. The first one moves them for a frame, the second one starts them.
void RS_saberUpdateArm(OBJcharacterWeaponLightSaber *saber, float *angle_0, float *angle_1, float *angle_2, float *angle_3, float *angle_4, float *angle_5,
    float *angle_6);
void RS_saberInitArm(OBJcharacterWeaponLightSaber *saber, float *angle_0, float *angle_1, float *angle_2, float *angle_3, float *angle_4, float *angle_5,
    float *angle_6);
void OBJtieCraft__RS_init(OBJtieCraft<OBJcraft> *craft); // sets up a TIE: the version that they all share
void OBJtieCraft__RS_free(OBJtieCraft<OBJcraft> *craft); // releases what a TIE holds: the version that they all share
int OBJtieCraft__RS_isFalling(OBJtieCraft<OBJcraft> *craft); // not 0: it is shot down and falls; the sound of its engine gets higher then
void RS_tieUpdateFall(OBJtieCraft<OBJcraft> *craft); // moves a TIE that is shot down for one frame: it falls or spins until it explodes
void RS_objectSetOwnerPlayer(R3Object *object, int player); // marks it as that of this player
void RS_starDestroyerSaveLosses(OBJstarDestroyer *destroyer); // remembers in the saved game which of its guns have been destroyed
void RS_objectAddDrawFlags(R3Object *object, int shadows, int flags); // sets these of shadow_flags (SHADOW_...) and of draw_flags (DRAW_...)
int RS_objectHasDrawFlags(R3Object *object, int flags); // whether any of these flags of draw_flags is set
int RS_objectHasShadowFlags(R3Object *object, int shadows); // whether it throws one of these shadows, see SHADOW_...
R3Object *RS_handleGetObject(int handle); // the object with a handle, or 0
void RS_objectClearDrawFlags(R3Object *object, int shadows, int flags); // clears them
void RS_bombInit(WPNBomb *bomb, const Transform *place, float size, int kind, float speed, int damage, float blast_radius, int owner_handle,
    int unk_r8, int is_cluster, float gravity, int weapon); // the same for a bomb
void RS_objectRemoveType(WObject *object, int type); // takes a type away from it
OBJcharacterPickup *RS_pickupCreate(int kind, const Transform *place, int always); // creates one: always or by chance; or 0
extern OBJbakaraSpaceStation *current_space_station; // the space station of the level, or 0
void RS_collideRemoveObject(ObjectTreeItem *item); // takes an object out of the search for hits; item: its tree_item
void RS_collideObjectMoved(R3Object *object, ObjectTreeItem *item); // tells that the object has moved
void RS_modelInstanceFreeImpostor(int model_handle); // frees the impostor of its model instance
// Both give the new value. which 0: the health (health, at most max_health), 1: how much it stands of ion weapons (ion_health, max_ion_health).
int RS_objectSetHealth(R3Object *object, int value, int which);
int RS_objectChangeHealth(R3Object *object, int change, int which); // adds to it
int RS_objectHasType(WObject *object, int type); // 1 if it has this type
void RS_objectDrawModel(R3Object &object, int mode, int model); // draws it with this model; mode as in RS_draw
void RS_rebelTransportUpdateFires(OBJrebelTransport *transport); // lets its engines burn, one after the other, when it loses health
void RS_rebelTransportBurnEngine(OBJrebelTransport *transport, int is_big); // lets one more engine burn, one of the big or of the small ones
void RS_objectRemove(WObject *object); // removes it from the level, or marks it for that
void RS_modelInstanceSetColor(int model_handle, unsigned char r, unsigned char g, unsigned char b, unsigned char a); // sets the color
// Sets up a piece of a wing. has_smoke: smoke comes from it; for the rest see OBJcraftDebris.
void OBJcraftDebris__RS_init(OBJcraftDebris *debris, const Transform *place, const char *model_name, float seconds, float sparks_time,
                 int is_in_space, int has_smoke);
void RS_modelInstanceSetOpacity(int model_handle, unsigned char opacity);
AnimClip *RS_simaFindAnimation(int model_handle); // the animation of a model, or 0
void RS_simaSetAnimation(SIMAhandler &handler, AnimClip *animation); // gives its object another animation: sets it, and its first and last frame
void RS_simaSetFrame(SIMAhandler &handler, float frame); // sets the frame, if it is enabled
void RS_simaSetEnabled(SIMAhandler &handler, int is_enabled);
int RS_modelInstanceSetTrackFrame(int model_handle, int track, float frame); // returns whether the model exists
void RS_modelInstanceUpdatePose(int model_handle);
int RS_levelHistoryGet(int *part, int index); // the number of the level that is played; index 1 to 7: of those before it. part can be 0
void RS_simaSetPart(SIMAhandler &handler, int part, float value); // sets the value of one part, if it is another one
float RS_modelInstanceGetPartValue(int model_handle, int part, int track); // the value of one part
void RS_modelInstanceSetPartValue(int model_handle, int part, float value, int track);
void RS_objectAddCallback(R3Object *object, R3instCallback *callback); // adds it to the object's list, which has room for four
void RS_simaUpdateModel(SIMAhandler &handler);
void RS_muzzleStartRecoil(LaserMuzzle *muzzle); // starts its recoil
void RS_muzzleUpdateRecoil(LaserMuzzle *muzzle, SIMAhandler &handler, int part, float frame_time, float speed); // moves its part on for one frame
void RS_muzzleUpdateWalkerRecoil(LaserMuzzle *muzzle, AstHandler *handler, int part, float frame_time, float speed); // the same for a walker
R3Object *RS_handleToObject(int handle);
void RS_trapSendFlockMember(EndorTrap *trap); // sends a member of its flock to it
// Puts OBJfxIonSparks on an object and gives their handle. kind 0: hit by an ion weapon, 1: a tech upgrade.
int RS_ionSparksAdd(int object_handle, int kind, int is_temporary);
int RS_gameObjSetModel(R3Object *object, int model); // gives it another model instance, 0: none; frees the old one
void RS_simpleObjectRemoveShadow(OBJsimple *object); // for when simple objects are destroyed: takes their shadow out of the lightmaps
int RS_objectFindAimNodes(R3Object *object, int is_new); // finds the nodes of its model that others aim at, those whose names begin with "tar"; is_new: also if it has some already
int RS_objectSetModelByName(R3Object *object, const char *model_name, int track_count, int flags); // gives it a model; returns whether that is loaded
void RS_objectApplyDrawFlags(R3Object *object); // makes its types and its model fit its draw_flags and shadow_flags
void RS_objectTellModelChanged(R3Object *object); // tells its callbacks that it has another model
void RS_objectAddOrRemoveType(WObject *object, int type, int has_type); // gives it a type or takes that away

}

inline void WPNbasic::RS_setOwner(R3Object *owner) { RS_weaponsSetOwner(this, owner); }

inline void RS_setUpTransport(OBJrebelTransport *transport)
{
    transport->node_names = &rebel_transport_node_names;
    RS_objectAddDrawFlags(transport, SHADOW_FAR_DETAIL, DRAW_ENGINES);
    transport->RS_setSoundOn(1);
    transport->RS_clearFires();
}

extern "C" OBJblockadeRunner *RS_blockadeRunnerCtorB(int type);

extern "C" void RS_escortCarrierUpdateB(OBJimperialEscortCarrier *carrier); // updates the ship itself

extern "C" void RS_falconSetBottomGunPitch(OBJmilleniumFalcon *falcon, float angle);

extern "C" void RS_falconSetTopGunPitch(OBJmilleniumFalcon *falcon, float angle);

extern "C" int RS_modelInstanceStopTrack(int model_handle, int track);

extern "C" void RS_rocketRelease(WPNbaseRocket *rocket);

extern "C" OBJsnowSpeeder *RS_snowspeederCreate(int type);

extern "C" void RS_trapSetOff(EndorTrap *trap); // sets it off

#endif

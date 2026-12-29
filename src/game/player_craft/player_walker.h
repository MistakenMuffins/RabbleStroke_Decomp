#ifndef PLAYER_WALKER_H
#define PLAYER_WALKER_H

// The walkers that a player can drive.

#include "globals.h"
#include "models/model.h"
#include "player/player.h"
#include "player_craft/gun_aim.h"

struct ATSTLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    int shooter_handle; // the object whose muzzle it uses

    ATSTLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(ATSTLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode); virtual void RS_setMuzzle(int object_handle, int muzzle);
};

struct ATSTWeapons : WPNbasic {
    ATSTLaser laser;
    WPNCtrlRocket rocket;

    ATSTWeapons() : laser(this, 0), rocket(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(ATSTWeapons__RS_init);
    virtual void RS_setWeaponMuzzle(int object_handle, int muzzle) NAMED(ATSTWeapons__RS_setMuzzle); // the laser's RS_setMuzzle
};

struct AstHandlerWalker : AstHandler {
    AstHandlerWalker(R3Object *object) : AstHandler(object) {}
};

struct OBJaTSTbase : OBJwalker, ATSTWeapons {
    int hidden_node; // this node of its model is not shown, or -1: the head after it has come off

    OBJaTSTbase(int type) : OBJwalker(type) {}
    static OBJaTSTbase *RS_create(int type) NAMED(OBJaTSTbase__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update();
    virtual void RS_leaveFootprint(int foot, int is_down);
    virtual int RS_changeNodeMatrix(NodeCallbackInfo *info);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
    virtual void RS_playFootSound(int foot, int is_in_water, int is_down);
};

struct OBJaTST : OBJaTSTbase, AstHandlerWalker {
    int unk_2a0; // 1 at first
    int feet_crush;
    float gun_angles[2]; // for parts 7 and 8 of its model: how its gun is turned, PLAYERgunHandler::second_angle and first_angle in radians
    int is_gun_turned; // the model does not have them yet
    float foot_times[2]; // for each foot: how long it still crushes what is below it, in seconds

    OBJaTST(int type) NAMED(OBJaTST__ctor);
    virtual void RS_resetParts(); // sets gun_angles to 0
    virtual void RS_poseParts(); // passes it on to the model
    virtual void RS_update() NAMED(OBJaTST__RS_update); // updates an AT-ST for one frame
    void RS_free() NAMED(OBJaTST__RS_free); // the same
    virtual int RS_getTurnAnimation();
    virtual int RS_getTurnBackAnimation();
};

struct OBJaTSTPlayer : PLAYERcraftATST, PLAYERtaggedAiming, OBJaTST, LegIK {
    ActorState walk_state; // what RS_getActorState, RS_setActorState and the others of PLAYER for that use
    int unk_ab0;
    int unk_ab4;
    GunAim aim;
    Vec3 aim_place; // where he aims; x also says how much the walker turns on the spot
    float max_heading; // the limits of its gun, in degrees
    float min_pitch;
    float max_pitch;
    float unk_b5c;
    Transform aim_transform; // where it was when it was set up
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;
    int has_node_callback; // its model calls a function for each node (RS_atstHideHead), after its head has exploded
    mmlFilterVector filter;

    OBJaTSTPlayer(int object_type) : PLAYERcraftATST(this), PLAYERtaggedAiming(this), OBJaTST(object_type) {}
    virtual Vec3 &RS_getGunAngles(); // how far he has turned his gun
    virtual void RS_createGuns();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateActorState(const Transform *transform);
    virtual void RS_selectMuzzles(int is_inside, Transform *result);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateControls(float seconds);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_update();
    virtual void RS_destroy(const GroundHit *hit, Message *message);
    virtual ActorState RS_getActorState();
    virtual Vec3 &RS_getAimPlace();
    static OBJaTSTPlayer *RS_create(int type) NAMED(OBJaTSTPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_initAnimation();
    virtual void RS_freeAnimation();
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags);
    int RS_getLegAnimationKind();
    virtual void RS_applyVelocity();
    virtual void RS_draw(int mode);
    virtual const FootTimes *RS_getFootTimes();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_endDeath();
    virtual int RS_initCraft(int player) NAMED(OBJaTSTPlayer__RS_init);
    virtual void RS_resetActorState(int kind);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
    virtual void RS_playFootSound(int foot, int is_in_water, int is_down);
    virtual void RS_updateGuns(float seconds);
};

struct OBJaTAT : OBJaTATbase, AstHandlerWalker, TOWcableTarget {
    OBJaTAT(int type) NAMED(OBJaTAT__ctor);
    virtual int RS_findTowPoint(const Transform *source, float range, int *nearest_point, int any_direction);
    virtual int RS_destroyed(Message *message);
    virtual int RS_chooseAimPoint(const Vec3 *start, const Vec3 *line);
    virtual float RS_getTowPointCount();
    virtual void RS_update();
    virtual int RS_getAimPoint(int point, Vec3 *position);
    virtual int RS_getTowPoint(unsigned int index, Vec3 *position);
    virtual void RS_attachTowCable();
    virtual void RS_detachTowCable();
    virtual float RS_getTowMaxHeight();
    virtual void RS_delete();
};

struct ATPTLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    int shooter_handle; // the object whose muzzle it uses
    LaserMuzzle recoils[2]; // one for each muzzle
    AstHandler *animation; // of its owner, or 0: then there is no recoil
    int has_fired[2]; // for each muzzle: in this frame

    ATPTLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_update(); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(ATPTLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode); virtual void RS_setMuzzle(int object_handle, int muzzle);
};

extern "C" const int atpt_rocket_ports[2]; // the ports of its rockets

struct ATPTWeapons : WPNbasic {
    ATPTLaser laser;
    WPNCtrlRocketPorts rocket;

    ATPTWeapons() NAMED(ATPTWeapons__ctor);
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(ATPTWeapons__RS_init);
    virtual void RS_setWeaponMuzzle(int unk_r4, int unk_r5) NAMED(ATPTWeapons__RS_setMuzzle);
};

struct OBJaTPTbase : OBJwalker, ATPTWeapons {
    unsigned char has_light; // its lamps are on: in the Maw and on Ralltiir

    OBJaTPTbase(int type) : OBJwalker(type) {}
    virtual void RS_init() NAMED(OBJaTPTbase__RS_init);
    virtual void RS_draw(int mode) NAMED(OBJaTPTbase__RS_draw); // mode: DRAW_LIGHTS and others
    static OBJaTPTbase *RS_create(int type) NAMED(OBJaTPTbase__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
};

struct OBJaTPT : OBJaTPTbase, AstHandlerWalker {
    float gun_angles[2]; // for parts 11 and 12 of its model: how its gun is turned, like those of OBJaTST
    int is_gun_turned; // the model does not have them yet

    OBJaTPT(int type) : OBJaTPTbase(type), AstHandlerWalker(this) {}
    virtual void RS_resetParts(); // sets gun_angles to 0
    virtual void RS_poseParts(); // passes it on to the model
    void RS_free() NAMED(OBJaTPT__RS_free); // removes the walker's things
    virtual void RS_update() NAMED(OBJaTPT__RS_update); // updates an AT-PT for one frame
    virtual int RS_getTurnAnimation();
    virtual int RS_getTurnBackAnimation();
    virtual void RS_playFootSound(int foot, int is_in_water, int is_down);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

// In state of an AIMOVEwalker.
enum {
    WALKER_STANDS = 0,
    WALKER_WALKS = 1,
    WALKER_TURNS = 2, // on the spot, because its bot turns (turn_speed above 0)
    WALKER_TURNS_BACK = 3, // the same to the other side
    WALKER_DESTROYED = 4 // it falls, or lies on the ground
};

// In walker_flags.
enum {
    WALKER_KEEPS_TO_GROUND = 0x1, // it is put on the ground in each frame, also while nothing controls it
    WALKER_LIES_DOWN = 0x2, // the animation of its fall is over
    WALKER_TURN_HALF_DONE = 0x4, // the animation of a turn is in its second half
    WALKER_TURN_DONE = 0x8 // and it has started again since: now the walker can stop turning
};

struct AIMOVEwalker : AIMOVE {
    unsigned char state; // see WALKER_STANDS
    unsigned char is_counted; // not 0: when it is destroyed, that is counted and its script runs (AIMOVEwalker::RS_destroy); 0 at first
    unsigned char walker_flags; // see WALKER_KEEPS_TO_GROUND
    float speed; // how fast it is meant to walk
    float usual_speed; // that it goes back to after a stop
    int unk_54;
    L3DlineWait *wait; // where it has stopped and waits (AIMOVEwalker::RS_onLineEvent), or 0
    float wait_time; // seconds until it goes on
    unsigned char was_hit; // set when something has hit it
    // not 0: it attacks by itself, while it follows its path, does not wait there, and stands on no object (AIMOVEwalker::RS_updateWalk)
    unsigned char unk_61;

    AIMOVEwalker(R3Object *object) : AIMOVE(object)
    {
        state = 0;
        wait = 0;
        was_hit = 0;
    }
    virtual void walker_unk_1e0();
    // From the first distance to the camera on, its animation moves less and less often, until the second one (AIMOVEwalker::RS_updateWalk). In metres.
    virtual void RS_getAnimationRange(float *start, float *end);
    void RS_updateWalk() NAMED(AIMOVEwalker__RS_updateWalk); // moves a walker that the computer controls for one frame: along its path, or as its bot says
    void RS_startState(int state, const Transform *transform, AstHandler *animation) NAMED(AIMOVEwalker__RS_startState); // starts a state, with its animation
    void RS_destroy(int number, float speed, int killer) NAMED(AIMOVEwalker__RS_destroy);
    int RS_isWaitOver() NAMED(AIMOVEwalker__RS_isWaitOver); // whether it can go on, when it waits at a place on its path
    void RS_initFromLevel(L3Dobject *l3d_obj, int flags, int unk_r6, int is_attacking) NAMED(AIMOVEwalker__RS_initFromLevel); // RS_aiMoveInit for a walker; is_attacking: attacks
    void RS_setAttacking(int is_attacking) NAMED(AIMOVEwalker__RS_setAttacking);
    virtual int RS_destroyObject(Message *message);
    virtual void RS_onLineEvent(L3DlineEvent *event);
    virtual int RS_getRoamingFlags();
    virtual int RS_getBotFlags();
    virtual int RS_getBotKind();
    virtual int RS_isStanding();
    void RS_updateWaiting(float) NAMED(AIMOVEwalker__RS_updateWaiting); // updates it while it waits; speed is not used
    void RS_endWaiting() NAMED(AIMOVEwalker__RS_endWaiting); // it goes on
    virtual void RS_setUsualSpeed(float speed);
    virtual int RS_aiMoveGetCrashDamage() NAMED(AIMOVEwalker__RS_getCrashDamage);
};

struct OBJaTSTAI;
struct OBJaTPTAI;

extern "C" {

int RS_atstHeadNodeDrawCb(NodeCallbackInfo *info); // RS_atatHeadNodeDrawCb for the AT-ST
void RS_atstHideHead(OBJaTSTbase *walker); // hides its head
void RS_atstTurnHead(OBJaTST *walker, float side, float up); // turns its head; the angles are in radians
void RS_atstTurnHeadToTarget(OBJaTSTAI &walker); // turns its head towards its target
extern const NodeNames atst_node_names;
extern const char *const atst_animation_names[]; // the names of an AT-ST's animations
extern const char *const atst_other_animation_names[]; // the same for levels that set GAME::has_no_landscape
extern AnimationSet atpt_animations; // these two: the animations of an AT-PT and an AT-ST
extern AnimationSet atst_animations;

void RS_atptInitForSelection(OBJaTPT *walker);
extern const char *const atpt_player_animation_names[]; // the names of the animations of a player's AT-PT
extern const char *const atpt_animation_names[]; // the names of the AT-PT's animations
extern const char *const atpt_other_animation_names[]; // the same for levels that set GAME::has_no_landscape
void RS_atptInitAnimated(OBJaTPT *walker, const char *const *animations, int clips, const char *class_name);
void RS_atptInitForPlayer(OBJaTPT *walker); // calls it for a player's
void RS_atstInitAnimated(OBJaTST *walker, const char *const *animations, int count, const char *class_name);
void RS_atptOnAnimationEvent(AnimEvent *event); // these two: a step of an AT-PT and of an AT-ST
void RS_atstOnAnimationEvent(AnimEvent *event);
void RS_atatOnAnimationEvent(AnimEvent *event); // a step of an AT-AT, or a part of it that hits the ground when it falls
// Dust or water where a part of a falling AT-AT hits the ground: along the way from place to another part of it. height is not used.
void RS_atatThrowUpDust(OBJaTATbase *walker, const Vec3 *place, const Vec3 *way, int is_water, float height);
void RS_atatThrowUpFallDust(OBJaTATbase *walker, int is_over); // looks which of its fall_points have come to the ground. is_over: the fall is, so all of them have
extern const NodeNames atat_node_names;
extern AnimationSet atat_animations; // the animations of an AT-AT
extern const char *const atat_animation_names[]; // their names: 0 it stands, 1 it walks, 2 and 3 a step into a shot and out of it, 4 to 6 its falls (see ATAT_FALL_...)
extern const char *const atat_other_animation_names[]; // the same for levels that set GAME::has_no_landscape
extern const int atat_aim_nodes[5]; // the nodes of its model that others aim at
extern const AtatFallPoint atat_fall_points_0[ATAT_FALL_POINTS]; // of the fall styles 0 to 2
extern const AtatFallPoint atat_fall_points_1[ATAT_FALL_POINTS];
extern const AtatFallPoint atat_fall_points_2[ATAT_FALL_POINTS];
void RS_atatSetFallStyle(OBJaTATbase *walker, int style);
void RS_atatHeadBlowUp(OBJaTATbase *walker);
void RS_atatFallSound(R3Object &walker, int animation);
void RS_atstHeadBlowUp(OBJaTSTAI *walker, int is_small_explosion); // its head blows up; the parameter is not used

// It is destroyed: it falls with this animation, it does not shoot any more, and its script runs. killer: the handle of who did it, or -1.
// An AT-ST is destroyed: its head blows up, or with is_burning it falls with another animation, with sparks and maybe smoke.
void RS_atstFall(OBJaTSTAI &walker, int is_burning, int has_smoke);
void RS_atptTurnGunToTarget(OBJaTPTAI &walker); // turns the AT-PT's gun towards its target

enum { ATST_HEAD_NODE = 18 }; // of its model

extern const int atst_foot_nodes[2]; // the nodes of the AT-ST's feet
extern const int atpt_foot_nodes[2]; // of the AT-PT's
extern const int atat_foot_nodes[4]; // and of the AT-AT's

}

// Whether the model is updated in this frame:
inline int RS_isUpdateDue(const AstHandler &animation)
{
    if (animation.update_interval != 0.0f)
        return animation.update_time - frame_seconds <= 0.0f;
    return 1;
}

// How many seconds one update stands for.
inline float RS_getUpdateTime(const AstHandler &animation)
{
    return animation.update_interval != 0.0f ? animation.update_interval : frame_seconds;
}

// Where a part of an object's model is in the world.
inline void RS_getPartTransform(R3Object *object, Transform *result, int part)
{
    RS_modelInstanceGetPartTransform(result, object->model_handle, object->matrix, part);
}

// How long the head of an AT-AT that falls takes to blow up is over.
inline void RS_updateAtatHeadTime(OBJaTATbase *walker)
{
    if (walker->head_time > 0.0f) {
        walker->head_time -= frame_seconds;
        if (walker->head_time <= 0.0) {
            walker->head_time = 0.0f;
            RS_atatHeadBlowUp(walker);
        }
    }
}

// The animations in which an AT-AT falls.
enum { ATAT_FALL_FORWARD = 4, ATAT_FALL_COLLAPSE = 5, ATAT_FALL_SIDE = 6 };

inline void RS_startAtatFall(OBJaTATbase *walker, int style)
{
    walker->fall_style = style;
    switch (style) {
    case 0:
        walker->fall_points = atat_fall_points_0;
        walker->fall_point_count = ATAT_FALL_POINTS;
        break;
    case 1:
        walker->fall_points = atat_fall_points_1;
        walker->fall_point_count = ATAT_FALL_POINTS;
        break;
    case 2:
        walker->fall_points = atat_fall_points_2;
        walker->fall_point_count = ATAT_FALL_POINTS;
        break;
    default:
        walker->fall_points = 0;
        walker->fall_point_count = 0;
        break;
    }
    RS_memClear(walker->has_hit_ground, sizeof(walker->has_hit_ground));
}

inline void RS_setUpAtat(OBJaTATbase *walker)
{
    walker->node_names = &atat_node_names;
    RS_memClear(walker->has_hit_ground, sizeof(walker->has_hit_ground));
    walker->fall_points = 0;
    walker->fall_point_count = 0;
    walker->lies_on_ground = 0;
    walker->fall_style = 3;
    walker->head_time = 0.0f;
    walker->RS_initWeapons(walker);
    walker->RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(walker, SHADOW_FAR_DETAIL | SHADOW_HAS_BACK, DRAW_REFLECTION);
    walker->hidden_node = -1;
}

inline void RS_hideAtstHead(OBJaTSTbase *walker)
{
    walker->hidden_node = ATST_HEAD_NODE;
    RS_modelInstanceSetNodeCallback(walker->model_handle, 1, 0, RS_atstHeadNodeDrawCb, walker);
}

inline void RS_turnAtstHead(OBJaTST *walker, float side, float up)
{
    if (side > 1.3264502f)
        side = 1.3264502f;
    else if (side < -1.3264502f)
        side = -1.3264502f;
    if (up > 0.6981317f)
        up = 0.6981317f;
    else if (up < -0.80285144f)
        up = -0.80285144f;
    RS_astSetPartValue(*walker, 11, side);
    RS_astSetPartValue(*walker, 12, -up);
}

struct AIMOVEaTST : AIMOVEwalker {
    AIMOVEaTST(R3Object *object) : AIMOVEwalker(object) {}
    virtual AIfire *RS_getMainWeapon();
    virtual float RS_getObstacleHeight();
    virtual void RS_getAnimationRange(float *start, float *end);
    virtual AstHandler *RS_aiGetAnimation() NAMED(AIMOVEaTST__RS_getAnimation);
};

struct OBJaTSTAI : OBJaTST, AIMOVEaTST {
    float aim_angles[2]; // to the side and up, in radians: for parts 11 and 12 of its model
    AIfire weapon;
    int has_blown_up; // its head
    int is_small_explosion; // the sound of that is only a small explosion

    OBJaTSTAI(int type) : OBJaTST(type), AIMOVEaTST(this) {}
    void RS_initFromLevel(L3DaTST *l3d_obj) NAMED(OBJaTSTAI__RS_initFromLevel);
    virtual void RS_update();
    static OBJaTSTAI *RS_create(int type) NAMED(OBJaTSTAI__RS_create);
    virtual void RS_delete();
    virtual int RS_updateInTurn(float seconds);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
    virtual void RS_aiGetMuzzleTransform(Transform *result) NAMED(OBJaTSTAI__RS_getMuzzleTransform);
};

struct AIMOVEaTAT : AIMOVEwalker {
    AIMOVEaTAT(R3Object *object) : AIMOVEwalker(object) {}
    virtual AIfire *RS_getMainWeapon();
    virtual float RS_getObstacleHeight();
    virtual int RS_destroyObject(Message *message);
    virtual void RS_getAnimationRange(float *start, float *end);
    virtual AstHandler *RS_aiGetAnimation() NAMED(AIMOVEaTAT__RS_getAnimation);
};

struct OBJaTATAI : OBJaTAT, AIMOVEaTAT {
    float head_angles[2]; // for parts 17 and 18 of its model
    AIfire weapon;
    unsigned char players_near_hatch; // a bit for each player: he is near the hatch (RS_atatUpdateHatchHints)
    unsigned char players_with_hint; // a bit for each player: he sees the hint for it
    int is_hatch_in_reach; // 1 while the player who climbs up to it is near enough to cut it open with the lightsaber (RS_hintTowUpdate)
    int can_be_boarded;
    int hidden_view; // in this view it is not drawn, that of the player who sits at its gun; -1: none
    float hatch; // for part 26 of its model: how far the hatch is open that the lightsaber cuts (RS_atatOpenHatch), 0 to 1; -1: not at all
    int craft_after_gun; // the PLAYER::PLAYER_TYPE of the craft that the player who sits at its gun gets when he gets off; 31 at first
    int fall_kind; // how it fell over a tow cable, 0 to 2 (RS_atatTowTrip), or -1; 0 is ahead
    int camera_zone; // the place of its CAMERAzone in the list of zones, or -1 (RS_atatAddCameraZone)
    unsigned char unk_3bc[0x3c0 - 0x3bc];

    OBJaTATAI(int type) : OBJaTAT(type), AIMOVEaTAT(this) {}
    void RS_initFromLevel(L3DaTAT *l3d_obj) NAMED(OBJaTATAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int unk_r5, float value);
    virtual int RS_handleMessage(Message *message);
    static OBJaTATAI *RS_create(int type) NAMED(OBJaTATAI__RS_create);
    virtual void RS_delete();
    virtual void RS_draw(int mode);
};

extern "C" {

void RS_atatOpenHatch(OBJaTATAI *walker); // the hole that the lightsaber has cut: its sounds and pieces
void RS_atatTurnHeadToTarget(OBJaTATAI &walker); // turns its head towards its target
void RS_atatUpdateHatchHints(OBJaTATAI *walker); // looks whether a player on foot stands below its hatch, and tells him what to do
void RS_atatAddCameraZone(OBJaTATAI *walker); // makes the camera zone around it
void RS_atatSetGunner(OBJaTATAI *walker, int view, int craft_after_gun);
void RS_atatResetHatchHints(OBJaTATAI *walker);
void RS_atatEnableCameraZone(OBJaTATAI *walker, int is_enabled); // switches its camera zone on or off
void RS_atatSetHarpooned(OBJaTATAI *walker, int is_enabled); // the same, with a sound: somebody hangs at it with a rope, or no longer does

}

// Sets the two angles of its head, in radians, for the parts 17 and 18 of its model.
inline void RS_turnAtatHead(AstHandler &animation, float side, float up)
{
    RS_astSetPartValue(animation, 17, side);
    RS_astSetPartValue(animation, 18, up);
}

struct AIMOVEaTPT : AIMOVEwalker {
    AIMOVEaTPT(R3Object *object) : AIMOVEwalker(object) {}
    virtual AIfire *RS_getMainWeapon();
    virtual int RS_destroyObject(Message *message);
    virtual float RS_getObstacleHeight();
    virtual float RS_getSquadSpacing();
    virtual void RS_getAnimationRange(float *start, float *end);
    virtual AstHandler *RS_aiGetAnimation() NAMED(AIMOVEaTPT__RS_getAnimation);
};

struct OBJaTPTAI : OBJaTPT, AIMOVEaTPT {
    NearbyEntry unk_338;
    AIfire weapon;

    OBJaTPTAI(int type) NAMED(OBJaTPTAI__ctor);
    virtual ~OBJaTPTAI();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJaTPTAI__RS_initFromLevel);
    static OBJaTPTAI *RS_create(int type) NAMED(OBJaTPTAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct PLAYERcraftATPT : PLAYERcraft {
    int is_stopped; // 1 from RS_resetSpeed on, see RS_updateIsStopped
    unsigned char unk_79c[0x7a0 - 0x79c];

    PLAYERcraftATPT(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_ATPT; }
    virtual ~PLAYERcraftATPT();
    virtual void RS_resetSpeed(int kind) NAMED(PLAYERcraftATPT__RS_resetSpeed);
    virtual void RS_updateMovement(float seconds) NAMED(PLAYERcraftATPT__RS_updateMovement);
    virtual int RS_initCraft(int player);
    virtual Vec3 &RS_getGunAngles(); // these two as in PLAYERcraftATST
    virtual Vec3 &RS_getAimPlace();
    virtual void RS_initControls();
    int RS_updateIsStopped();
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_move(float seconds, const Vec3 *way);
    virtual float RS_getCollisionDamage(const Vec3 &direction, const GroundHit *hit);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual int RS_getDeathKind(const Message *message, int kind, Vec3 *place);
};

struct OBJaTPTPlayer : PLAYERcraftATPT, PLAYERtaggedAiming, OBJaTPT {
    ActorState walk_state; // what RS_getActorState, RS_setActorState and the others of PLAYER for that use
    int field_a84; // these two: 0 at first
    int field_a88;
    Vec3 look_angles; // how far he has turned his gun up and to the side, in degrees
    DirectionTurner turner; // starts straight ahead. UNUSED: nothing turns it
    Vec3 aim_place; // where he aims on the screen: x and y from -1 to 1
    float unk_b24[4]; // UNUSED: 60, -40, 50 and 0.5
    Transform aim; // the crosshair is at its place, and its z axis points where he aims
    WPNPlayerLaser *laser;
    WPNplayerRocket *rocket;

    OBJaTPTPlayer(int object_type) NAMED(OBJaTPTPlayer__ctor);
    virtual void RS_initAnimation() NAMED(OBJaTPTPlayer__RS_initAnimation);
    virtual void RS_freeAnimation() NAMED(OBJaTPTPlayer__RS_freeAnimation);
    virtual ActorState RS_getActorState(); // gives walk_state
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags) NAMED(OBJaTPTPlayer__RS_changeActorState);
    virtual void RS_resetActorState(int kind) NAMED(OBJaTPTPlayer__RS_resetActorState); // he stands
    virtual void RS_resetValues(int flags, int reason) NAMED(OBJaTPTPlayer__RS_resetValues);
    virtual void RS_destroy(const GroundHit *hit, Message *message) NAMED(OBJaTPTPlayer__RS_destroy); // he is destroyed
    virtual void RS_endDeath() NAMED(OBJaTPTPlayer__RS_endDeath);
    virtual void RS_setInsideView(int is_inside) NAMED(RS_atptSetInsideView);
    virtual void RS_updateActorState(const Transform *transform) NAMED(OBJaTPTPlayer__RS_updateActorState);
    virtual void RS_updateSpecialControls(float seconds) NAMED(OBJaTPTPlayer__RS_updateSpecialControls); // where he aims, for one frame
    virtual void RS_updateControls(float seconds) NAMED(OBJaTPTPlayer__RS_updateControls);
    virtual Vec3 &RS_getGunAngles(); // gives look_angles
    virtual Vec3 &RS_getAimPlace(); // gives aim_place
    virtual void RS_selectMuzzles(int is_inside, Transform *result) NAMED(OBJaTPTPlayer__RS_selectMuzzles);
    virtual void RS_createGuns();
    virtual void RS_updateWantedSpeed(float seconds);
    static OBJaTPTPlayer *RS_create(int type) NAMED(OBJaTPTPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_updateGuns(float seconds);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual void RS_draw(int mode);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_initCraft(int player) NAMED(OBJaTPTPlayer__RS_init);
    virtual void RS_setSoundOn(int unk_r4);
    virtual void RS_playFootSound(int foot, int is_in_water, int is_down);
};

struct PLAYERcamManATPT : PLAYERcameraManager {
    PLAYERcraftATPT *craft;
    Vec3 look_angles;

    PLAYERcamManATPT() NAMED(PLAYERcamManATPT__ctor);
    virtual ~PLAYERcamManATPT();
    virtual void RS_initFollowCamera(CAMERAfollow *camera);
    virtual void RS_initFollowCloseCamera(CAMERAfollow *camera);
    virtual void RS_initFollowFarCamera(CAMERAfollow *camera);
    virtual PLAYER *RS_getPlayerConst();
    virtual PLAYER *RS_getPlayer();
    virtual void RS_setPlayer(PLAYER *player);
    virtual int RS_hasControllerOffset(int kind);
    virtual void RS_reset();
    virtual void RS_initCockpitCamera(CAMERAfollow *camera);
    virtual PLAYERcamera *RS_createFollowCamera();
    virtual Vec3 *RS_getLookAngles();
};

inline void RS_setUpAtst(OBJaTSTbase *walker)
{
    walker->node_names = &atst_node_names;
    walker->RS_initWeapons(walker);
    walker->RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(walker, SHADOW_FAR_DETAIL, DRAW_REFLECTION);
    walker->hidden_node = -1;
}

#endif

#ifndef ROCKET_H
#define ROCKET_H

// Rockets, torpedoes and mines, and the functions that fire them.

#include "animation/curve.h"
#include "ai/homing.h"
#include "objects/object.h"

struct WPNconcussionMissileEx;
struct WPNgrenadeRocket;
struct WPNprotonTorpedoEx;
struct WPNralltiirSDMissile;
struct WPNsonicMine;
struct FXPARAM_GLOW; // these are in effect_params.h
struct FXPARAM_Shocksphere;
struct FXPARAM_Shockwave3DO;
struct FXPARAM_WaterSplash;

// How a rocket leaves the straight way to its target.
enum {
    ROCKET_WEAVE_NONE = 0,
    ROCKET_WEAVE_SPIRAL = 1,
    ROCKET_WEAVE_JINK = 2 // jumps from side to side
};

// The part of a rocket that steers it towards its target. RS_homingInit sets it up.
struct WPNrocketHoming {
    WPNbaseRocket *rocket; // that this is a part of
    WeaponTarget target; // the handle is -1 without one
    int target_model; // the target's model_handle when its point was chosen; another model gets another point
    signed char target_player; // whose craft the target is, or -1
    unsigned char homing_level; // the launcher's

    void RS_setLevel(int level) { homing_level = level; }

    // Gives the place that it steers at: one of the target's points, chosen again when the target gets another model. Returns 0 if
    // there is no target. RS_homingTargetPoint does the same.
    int RS_getTargetPoint(Vec3 *result)
    {
        R3Object *object;

        if (target.object_handle == -1 || !(object = RS_handleToObject(target.object_handle)))
            return 0;
        if (object->model_handle != target_model) {
            target.point = object->RS_chooseAimPoint(&rocket->transform.position, 0);
            target_model = object->model_handle;
        }
        object->RS_getAimPoint(target.point, result);
        return 1;
    }

    float turn_speed; // in radians per second
    Vec3 drift; // a rocket that no player fired gets off its target by this in the end
    float drift_amount; // 0 to 1: how much of it already
    float drift_speed; // per second
    float accurate_time; // seconds until that begins
    unsigned char unk_30[0x34 - 0x30];
    int weave; // see ROCKET_WEAVE_...
    float weave_size; // in metres
    float fade_in_distance; // see RS_homingSetSpiral
    float fade_out_distance;
    float fade_in; // 0 to 1
    float fade_out;
    union {
        struct {
            float angle; // in degrees
            float speed;
        } spiral;
        struct {
            Vec3 from; // it goes from this place
            Vec3 change; // by so much
            float progress; // 0 to 1
            float rate; // of progress, per second
            float speed; // in metres per second
        } jink;
    };

    WPNrocketHoming(WPNbaseRocket *rocket) : rocket(rocket) {}
};

// The grenade flies straight on at first and then turns to its target.
struct WPNrocketArc : WPNrocketHoming {
    float time; // since it was fired
    float turn_start; // the time when it begins to turn
    float turn_time; // seconds that the turn takes
    Vec3 start_direction;
    float blast_radius; // in metres

    WPNrocketArc(WPNbaseRocket *rocket) : WPNrocketHoming(rocket) {}
};

struct WPNgrenadeRocket : WPNbaseRocket, WPNrocketArc {
    WPNgrenadeRocket(int type) : WPNbaseRocket(type), WPNrocketArc(this) {}
    virtual int RS_onImpact(const GroundHit *hit);
    // These set a rocket up. place: where it starts; target: may be 0.
    void RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target) NAMED(WPNgrenadeRocket__RS_init);
    virtual void RS_delete();
    virtual void RS_update();
    static WPNgrenadeRocket *RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
        NAMED(WPNgrenadeRocket__RS_create);
};

struct WPNprotonTorpedoEx : WPNbaseRocket, WPNrocketHoming {
    float nearest_distance; // how near the camera it has been
    float trail_time; // a random number at first, below 0.0275

    WPNprotonTorpedoEx(int type) : WPNbaseRocket(type), WPNrocketHoming(this) {}
    void RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target) NAMED(WPNprotonTorpedoEx__RS_init);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
    virtual int RS_onImpact(const GroundHit *hit);
    static WPNprotonTorpedoEx *RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
        NAMED(WPNprotonTorpedoEx__RS_create);
};

struct WPNconcussionMissileEx : WPNbaseRocket, WPNrocketHoming {
    WPNconcussionMissileEx(int type) : WPNbaseRocket(type), WPNrocketHoming(this) {}
    // smoke: which kind of trail it gets, 1 to 3, or another number for the usual one
    void RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int smoke) NAMED(WPNconcussionMissileEx__RS_init);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_onImpact(const GroundHit *hit);
    static WPNconcussionMissileEx *RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int smoke, int weapon_type)
        NAMED(WPNconcussionMissileEx__RS_create);
};

// What WPNrocket::RS_getKind returns.
enum {
    ROCKET_KIND_TORPEDO = 0,
    ROCKET_KIND_HOMING_TORPEDO = 1,
    ROCKET_KIND_MISSILE = 2,
    ROCKET_KIND_HOMING_MISSILE = 3,
    ROCKET_KIND_CLUSTER = 4,
    ROCKET_KIND_HOMING_CLUSTER = 5
};

// The older kind of rockets. Of these, WPNCtrlRocket only fires the cluster missiles.
struct WPNrocket : R3Object {
    int damage;
    int owner_handle;
    unsigned char is_stopped; // it does not move any more
    float time_left; // seconds until it explodes
    float unk_168; // 0 at first
    float trail_time; // these two are for the trail behind it: the time until its next part
    float fly_time; // seconds until it goes away
    float nearest_distance; // how near the camera it was in this frame

    WPNrocket(int type) : R3Object(type) {}
    virtual int RS_getKind(); // see ROCKET_KIND_...
    virtual void RS_initHoming(); // when it is made; only for those with a target
    virtual void RS_steer(); // before it moves
    virtual void RS_onMoved(); // after that
    virtual void RS_onHit(); // after it has hit something
    virtual int RS_onTimeOut(); // time_left is over; returns whether it goes on
};

struct WPNconcussionMissile : WPNrocket {
    WPNconcussionMissile(int type) : WPNrocket(type) {}
    virtual int RS_getKind();
    virtual void RS_delete();
    virtual void RS_draw(int mode);
    virtual void RS_onMoved();
};

// This one finds targets by itself.
struct WPNhomingConcussionMissile : WPNconcussionMissile {
    Homing homing;

    WPNhomingConcussionMissile(int type) : WPNconcussionMissile(type) {}
    virtual int RS_getKind();
    virtual void RS_delete();
    virtual void RS_initHoming();
    virtual void RS_steer();
};

struct WPNprotonTorpedo : WPNrocket {
    WPNprotonTorpedo(int type) : WPNrocket(type) {}
    virtual int RS_getKind();
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
    virtual void RS_onMoved();
};

// The same as a torpedo.
struct WPNhomingProtonTorpedo : WPNprotonTorpedo {
    Homing homing;

    WPNhomingProtonTorpedo(int type) : WPNprotonTorpedo(type) {}
    virtual int RS_getKind();
    virtual void RS_delete();
    virtual void RS_initHoming();
    virtual void RS_steer();
};

// Breaks up into concussion missiles.
struct WPNclusterMissile : WPNconcussionMissile {
    unsigned char missile_count; // that it breaks up into

    WPNclusterMissile(int type) : WPNconcussionMissile(type) {}
    virtual void RS_makeMissile(const Transform *place, const WeaponTarget *target); // target may be 0
    virtual const WeaponTarget *RS_findTargets(); // one for each missile, or 0
    virtual int RS_onTimeOut();
    virtual int RS_getKind();
    virtual void RS_delete();
};

// How the missiles that come out of a cluster missile find their targets.
struct ClusterMissileHoming {
    int target_type; // see WPNCtrlRocket
    WeaponTarget target; // the handle is -1 without one
    RocketHomingParams params;
};

enum { CLUSTER_TARGET_COUNT = 6 };

struct WPNhomingClusterMissile : WPNclusterMissile {
    ClusterMissileHoming homing;
    int target_types[2]; // that RS_findTargets looks for: one, and OBJECT_TYPE_COUNT for the end
    unsigned char unk_1a8[0x1ac - 0x1a8];
    WeaponTarget targets[CLUSTER_TARGET_COUNT];

    WPNhomingClusterMissile(int type) : WPNclusterMissile(type) {}
    virtual const WeaponTarget *RS_findTargets();
    virtual void RS_makeMissile(const Transform *place, const WeaponTarget *target);
    virtual int RS_getKind();
    virtual void RS_delete();
};

struct WPNralltiirSDMissile : WPNbaseRocket {
    WPNralltiirSDMissile(int type) : WPNbaseRocket(type) {}
    void RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *target) NAMED(WPNralltiirSDMissile__RS_init);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
    virtual int RS_onImpact(const GroundHit *hit);
    static WPNralltiirSDMissile *RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
        NAMED(WPNralltiirSDMissile__RS_create);
};

// What a sonic mine does, one after the other.
enum SonicMineState {
    SONIC_MINE_FLIES = 0,
    SONIC_MINE_STOPS = 1,
    SONIC_MINE_CHARGES = 2,
    SONIC_MINE_BURSTS = 3,
    SONIC_MINE_SPREADS = 4 // its ring gets bigger
};

enum { SONIC_MINE_MAX_HITS = 64 };

// Flies on for a moment and stops; then a flat ring spreads from it that hits everything it goes through.
struct WPNsonicMine : WPNbaseRocket {
    Sphere sphere; // around the mine; used once its model is gone
    float state_time; // seconds until the next state
    int unk_1f0; // 0 when its sound begins
    Transform sound_place; // where that is heard
    int owner_handle;
    int is_from_jedi_starfighter; // else from Slave I: that one's mine has another sound
    int state; // see SonicMineState
    int has_ring;
    Curve ring_growth; // from 0 to 1
    float start_radius; // of the ring, in metres
    float end_radius;
    float outer_radius; // that it has now; the inner one is half of it
    float ring_height;
    float unk_278[16]; // the start radius at first
    int unk_2b8; // 0 at first
    int hit_handles[SONIC_MINE_MAX_HITS]; // of the objects that it has hit already
    int hit_count;

    WPNsonicMine(int type) : WPNbaseRocket(type) {}
    virtual void RS_update();
    virtual int RS_onImpact(const GroundHit *hit);
    void RS_shellUpdate() NAMED(WPNsonicMine__RS_shellUpdate); // the ring gets bigger and hits what it touches
    void RS_audioDuck(int is_quiet) NAMED(WPNsonicMine__RS_audioDuck); // all other sounds fade out, or come back
    void RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *) NAMED(WPNsonicMine__RS_init);
    virtual void RS_delete();
    virtual const Sphere *RS_getSphere();
    virtual int RS_calcSphere(Sphere *result);
    void RS_startShell(float start_radius, float end_radius, float time, float height) NAMED(WPNsonicMine__RS_startShell); // its ring begins to spread
    void RS_reset() NAMED(WPNsonicMine__RS_reset);
    void RS_stopSound() NAMED(WPNsonicMine__RS_stopSound);
    // Finds the objects of the listed types that a flat ring touches. It lies around place, at right angles to its rotation[1]. Returns how many.
    static int RS_gatherInShell(int *handles, int max_count, const Transform *place, float inner_radius, float outer_radius, const int *types,
                                float half_height) NAMED(WPNsonicMine__RS_gatherInShell);
    static WPNsonicMine *RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
        NAMED(WPNsonicMine__RS_create);
};

extern "C" {

extern FXPARAM_Shocksphere sonic_mine_shocksphere; // from here on the effects of a sonic mine
extern FXPARAM_Shockwave3DO sonic_mine_shockwave;
extern FXPARAM_WaterSplash sonic_mine_water_splash;
extern FXPARAM_GLOW sonic_mine_glow_1; // one after the other
extern FXPARAM_GLOW sonic_mine_glow_2;
extern FXPARAM_GLOW sonic_mine_glow_4;
extern FXPARAM_GLOW sonic_mine_glow_3;
extern const int sonic_mine_hit_types[2]; // the types of objects that a sonic mine's ring hits: GRP_DESTRUCTIBLE and the end

void RS_rocketInit(WPNrocket *rocket, const Transform *place, float speed, int damage, int owner_handle, const char *model_name);
void RS_clusterMissileUpdate(WPNrocket *rocket); // moves it on for one frame
extern int is_cluster_missile_splitting; // not 0 while a cluster missile makes its missiles

// These two make a rocket and set it up. owner_handle: -1: nobody.
void RS_rocketSetSpeed(WPNbaseRocket *rocket, float speed); // gives it another speed, straight ahead

// What all rockets start with. turn_speed: degrees per second.
void RS_missileBaseInit(WPNbaseRocket *rocket, const Transform *place, int damage, int owner_handle, const char *model_name);
void RS_homingInit(WPNrocketHoming &homing, const WeaponTarget *target, float turn_speed); // target may be 0
void RS_grenadeHomingInit(WPNrocketArc &homing, const WeaponTarget *target);

void RS_grenadeHomingUpdate(WPNrocketArc &homing, float seconds); // the grenade's version of RS_homingUpdate
int RS_rocketHit(WPNbaseRocket *rocket, const GroundHit *hit); // a rocket has hit something: hurts it if it is an object

// For one frame: the first two steer it, the last one moves it and looks what it hits.
void RS_homingUpdate(WPNrocketHoming &homing, float seconds);
void RS_homingWeave(WPNrocketHoming *homing, float seconds);
void RS_missileFlight(WPNbaseRocket *rocket);
int RS_homingTargetPoint(WPNrocketHoming *homing, Vec3 *result); // the place that it steers at; returns 0 without a target
void fn_7F30C728(WPNrocketHoming *homing, float seconds); // does nothing
void RS_torpedoTrailAdd(R3Object *rocket); // starts the trail of a torpedo
void RS_missileTrailAdd(R3Object *rocket); // the same for the Ralltiir missile

// How a rocket flies towards its target. fade_in: how far from the start it is before it does so fully, fade_out: the same before
// the target; both in metres.
void RS_homingSetSpiral(WPNrocketHoming *homing, float radius, float speed, float fade_in, float fade_out); // speed: degrees per second
void RS_homingSetJink(WPNrocketHoming *homing, float size, float speed, float fade_in, float fade_out); // jumps from side to side

}

extern "C" WPNclusterMissile *RS_clusterMissileFire(const Transform *place, float speed, int damage, int owner_handle);

extern "C" WPNhomingClusterMissile *RS_clusterMissileCreate(const Transform *place, float speed, int damage, int owner_handle,
                                                 const ClusterMissileHoming *homing);

#endif

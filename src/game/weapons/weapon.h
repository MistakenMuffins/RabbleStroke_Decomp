#ifndef WEAPON_H
#define WEAPON_H

#include "common.h"
#include "math/vector.h"

struct RocketHomingParams;
struct RocketShotParams;
struct PLAYER;
struct OBJcharacter;
struct R3Object;
struct Transform;
struct WPNbasic;
struct WINGbase;
struct WPNBomb;
struct WPNgrenadeNormal;
struct WPNstunGun;
struct Input;
struct WPNCtrlRocket;

// What a weapon aims at.
struct WeaponTarget {
    int object_handle; // or -1
    int point; // one of the object's points to aim at, see R3Object::RS_getAimPoint

    int RS_getPoint() const { return point; }
};

struct WPNCtrlBase;

// The flags of a search: the shape in the low byte, the order of the results in the next one.
enum {
    SEARCH_CONE = 0,
    SEARCH_TUBE = 1,
    SEARCH_SHAPE_MASK = 0xff,
    SEARCH_NEAREST_FIRST = 0x100,
    SEARCH_ORDER_MASK = 0xff00
};

// What the cone and the tube have in common.
struct ObjectSearch {
    int flags;
    float min_distance;

    void RS_setNearestFirst(); // a cone, from ten metres on
};

struct ConeSearch : ObjectSearch {
    float max_cosine;
    float min_cosine;
};

extern u16 target_finder_frame_counts[8]; // how many objects look for targets in each of eight frames
extern u16 ai_fire_frame_counts[8]; // likewise how many look whether they may fire

// Looks for a target within a cone. RS_aiTargetingInit sets it up, RS_targetFinderUpdate updates it.
struct AItargeting {
    float time_left; // until the target is chosen again
    unsigned char prefers_players; // 1: it attacks all objects of the type GRP_AI_REBEL_CRAFTS
    unsigned char update_frame; // looks for one when the frame's number, modulo 8, is this
    unsigned char unk_6[0x8 - 0x6];
    WeaponTarget target; // what it aims at
    R3Object *object; // that it belongs to
    const void *settings_l3d_obj; // a record of the level data with its settings, or 0
    int target_types[9]; // it attacks all objects of these types; OBJECT_TYPE_COUNT after the last one
    int target_handles[5]; // and these objects; NO_HANDLE after the last one
    float max_cosine; // these four as in ConeSearch: the cone in which it looks
    float min_cosine;
    float range; // in metres
    float min_distance;
    const Transform *start; // where it looks from; 0: from the muzzle
    int muzzle; // a node of the model of object, or -1
    unsigned char is_player_target; // it has chosen its target because that is a player
    unsigned char unk_69[0x6c - 0x69];
    float longest_time; // it keeps a target for between
    float shortest_time; // these two, in seconds: the nearer the target, the longer

    ~AItargeting() { target_finder_frame_counts[update_frame & 7]--; }
};
typedef AItargeting TargetFinder;

// In fire_flags of AIfire.
enum {
    AI_FIRE_NEEDS_VIEW = 1 // it fires at a player only when it can be seen (RS_aiFireUpdate)
};

// The kinds of weapons: what WPNCtrlBase::RS_getKind returns.
enum {
    WEAPON_CONTROL_LASER = 0, // a laser, an ion gun or a stun gun
    WEAPON_CONTROL_SALVO_LASER = 1, // WPNCtrlSalvoLaser
    WEAPON_CONTROL_BOMB = 2,
    WEAPON_CONTROL_ROCKET = 3,
    WEAPON_CONTROL_GRENADE = 4,
    WEAPON_CONTROL_NONE = 5 // AIfire::weapon_kind of an object without weapons
};

// How a computer-controlled gun fires.
struct AIfire : TargetFinder {
    int weapon_kind; // of weapon: WEAPON_CONTROL_...
    WPNCtrlBase *weapon;
    float aim_cosine; // the cosine of the biggest angle to the side at which it fires
    float aim_range; // it fires at nothing further away
    unsigned char burst_size; // how many shots a burst has
    unsigned char fire_flags; // AI_FIRE_NEEDS_VIEW; RS_aiSetFlags clears it
    unsigned char unk_86[0x88 - 0x86];
    float shot_gap; // in seconds, between two shots of a burst
    float burst_gap; // between two bursts
    unsigned char shot_count; // of this burst so far
    unsigned char fire_frame; // looks whether it may fire when the frame's number, modulo 8, is this
    unsigned char kind; // which weapon of its object it is, 0 to 2; 1 has the settings for missiles in the level data, the others those for guns
    unsigned char unk_93;
    short ammo; // how often it can still fire; below 0: there is no limit
    unsigned char unk_96[0x98 - 0x96];
    int unk_98; // 0 when it has fired
    unsigned char is_firing; // whether it has a target to fire at
    unsigned char unk_9d[0xa0 - 0x9d];
    float gap_variation; // the gaps are longer by a random share of themselves, up to this one
    float wait_time; // until it may fire again
    AIfire *next; // in the list of its AI

    ~AIfire() { ai_fire_frame_counts[fire_frame & 7]--; }
    void RS_set(R3Object *object, int muzzle, void *unk_record, int kind) NAMED(AIfire__RS_set);
    int RS_getTargetLeadPosition(Vec3 *result, const Vec3 *start) NAMED(AIfire__RS_getTargetLeadPosition);
};

struct GrenadeParams {
    int unk_0[4];
    float unk_10;
    int max_ammo;
};

// What a player's weapons are told (WPNPlayerBase::RS_onEvent).
enum WeaponEvent {
    WEAPON_EVENT_RESET = 0,
    WEAPON_EVENT_FIRED = 1, // one of them has fired
    WEAPON_EVENT_2 = 2,
    WEAPON_EVENT_CHARGED = 3, // one of them has got its full charge
    WEAPON_EVENT_ROCKET_BUTTON = 4, // the button of the rockets is pressed
    WEAPON_EVENT_LOCK_SECOND = 5, // the weapons on the second button may not fire
    WEAPON_EVENT_UNLOCK_SECOND = 6,
    WEAPON_EVENT_LOCK_FIRST = 7, // the same for the first button
    WEAPON_EVENT_UNLOCK_FIRST = 8,
    WEAPON_EVENT_WINGS_CLOSED = 9,
    WEAPON_EVENT_WINGS_OPEN = 10,
    WEAPON_EVENT_11 = 11, // the same as 9
    WEAPON_EVENT_12 = 12 // the same as 10
};

// Kinds of a player's weapons: what WPNPlayerBase::RS_getKind of each class returns.
enum {
    PLAYER_WEAPON_LASER = 0,
    PLAYER_WEAPON_ION = 1, // the stun gun as well
    PLAYER_WEAPON_BOMB = 2,
    PLAYER_WEAPON_ROCKET = 3,
    PLAYER_WEAPON_GRENADE = 4,
    PLAYER_WEAPON_SHIELD = 5
};

struct WPNPlayerBase {
    int is_blocked; // not 0: a secondary weapon does not look at its button, and a laser does not fire
    PLAYER *player;

    WPNPlayerBase(R3Object *ship) NAMED(WPNPlayerBase__ctor); // ship: the object that is also the PLAYER
    virtual int RS_getKind(); // PLAYER_WEAPON_...
    virtual void RS_init(int index); // finds the weapon of its ship with this index, which it fires
    virtual void RS_release();
    virtual void RS_reset(); // no charge
    virtual void RS_update(float seconds); // for one frame: looks at its button
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon) NAMED(WPNPlayerBase__RS_onEvent); // weapon: the one that it came from; may be 0
    virtual void RS_setMuzzleObject(int object_handle); // these five are for the player's guns that a WPNCtrlBase fires
    virtual void RS_ignoreObject(int object_handle); // sets which object their shots don't hit
    virtual int RS_aimAt(const WeaponTarget *target, int kind);
    virtual int RS_aimAtPosition(const Vec3 *position);
    virtual void RS_setLeadsTarget(int leads_target);
    virtual PLAYER *RS_getPlayer(); virtual R3Object *RS_getShip();
};

struct WPNplayerSecondary : WPNPlayerBase {
    Input *input;
    float trigger_time; // how long the button has been held
    int is_released; // the button was let go in this frame
    int ignores_release; // the next one
    int ammo;
    int trigger_kind; // which button fires it: 0: the first (Input::RS_getFirstTrigger), 1: the second (Input::RS_getSecondTrigger).
    int is_second_trigger_off; // these two are set by events for all of the player's weapons (WPNplayerSecondary::RS_onEvent)
    int is_first_trigger_off;

    WPNplayerSecondary(R3Object *ship) NAMED(WPNplayerSecondary__ctor); // ship: the object that is also the PLAYER
    virtual ~WPNplayerSecondary();
    virtual void RS_hudMax();

    bool RS_useAmmo()
    {
        if (ammo <= 0)
            return false;
        ammo--;
        return true;
    }

    virtual PLAYER *RS_getPlayer();
    virtual R3Object *RS_getShip();
    void RS_updateTrigger(float seconds) NAMED(WPNplayer__RS_updateTrigger);
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *source) NAMED(WPNplayer__RS_onEvent);
};

struct WPNCtrlGrenade;
struct PLAYERactor;
struct PLAYERaiming;

struct WPNPlayerGrenade : WPNplayerSecondary {
    R3Object *character; // an OBJcharacter
    PLAYER *owner;
    PLAYERactor *actor; // the same if he is one, or 0
    Input *control_input; // the same as input
    WPNCtrlGrenade *control;
    GrenadeParams params;
    float life_time; // of a grenade that is thrown, in seconds
    unsigned char unk_5c[0x60 - 0x5c];

    // Throws one. start: where it starts and its direction; 0: next to the player. keeps_life_time: else it explodes about when it lands.
    virtual void RS_throw(const Transform *start, int keeps_life_time);
    virtual float RS_getMaxAmmo();
    virtual void RS_setMaxAmmo(int max_ammo);
    virtual void RS_setUnk10(float value); // of params

    WPNPlayerGrenade(OBJcharacter &character, PLAYER *owner, const GrenadeParams *params) NAMED(WPNPlayerGrenade__ctor);
    virtual void RS_init(int index);
    virtual void RS_update(float seconds);
    virtual int RS_getKind();
    virtual void RS_release();
    virtual void RS_reset();
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
};

struct StunGunParams {
    float speed; // these two go to the WPNCtrlStunGun
    int damage;
    float charge_time; // how long the button has to be held for a full shot, in seconds
};

struct WPNCtrlBomb;

// The bombs of a player.
struct PlayerBombParams {
    float speed;
    int damage[4]; // for each level of the upgrade
    float blast_radius; // in metres
    float reload_time; // of one bomb
    int max_ammo;
};

// The bombs of the TIE Bomber, the Y-wing and the Skyhopper. The first press of the button starts the aiming, the next ones let bombs fall.
struct WPNPlayerBomb : WPNplayerSecondary {
    R3Object *ship;
    Input *control_input; // the same as input
    WPNCtrlBomb *control;
    PlayerBombParams params;
    int is_aiming; // the cross shows where a bomb would fall, and the player looks down
    float reload_time_left;

    WPNPlayerBomb(R3Object &ship, const PlayerBombParams *params) NAMED(WPNPlayerBomb__ctor);
    virtual void RS_init(int index);
    virtual void RS_update(float seconds);
    virtual int RS_getKind();
    virtual void RS_release();
    virtual void RS_reset();
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
    void RS_setAiming(int is_on) NAMED(WPNPlayerBomb__RS_setAiming); // starts or ends the aiming
};

struct WPNCtrlStunGun;

// The stun gun that a player holds.
struct WPNPlayerStunGun : WPNplayerSecondary {
    R3Object *character; // the OBJcharacterWeaponStunRifle (OBJcharacterWeaponStunRifle::RS_giveToPlayer)
    PLAYER *owner;
    Input *control_input; // the first button's, the same as input
    WPNCtrlStunGun *control;
    StunGunParams params;
    float held_time;
    float charge; // 0 to 1
    int is_aiming; // the player's line for aiming is shown
    int is_charging;
    int is_empty; // it had no ammo when the button was pressed

    WPNPlayerStunGun(R3Object *character, PLAYER *owner, const StunGunParams *params) NAMED(WPNPlayerStunGun__ctor);
    virtual void RS_shoot(); // with a full charge
    virtual void RS_init(int index);
    virtual void RS_update(float seconds);
    virtual int RS_getKind();
    virtual void RS_release();
    virtual void RS_reset();
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
};

struct WPNCtrlLaser;
struct WPNCtrlSalvoLaser;

// The laser that a player's craft fires. It gets a charge while it does not fire.
struct WPNPlayerLaser : WPNPlayerBase {
    // The damage of one shot.
    struct Damages {
        int normal;
        int first; // the first shot after a pause
        int charged; // with a full charge
    };

    // For each level of the upgrade.
    struct LevelDamages {
        Damages levels[4];
    };

    // Its settings. PARASalvo is below.
    struct PARABase {
        const LevelDamages *damages;
        float speed; // these three as in LaserShotParams
        float acceleration;
        float acceleration_start;
        float aim_limit; // in degrees, see WPNCtrlLaser
        float range; // in metres
        float aim_angle; // in degrees: looks for a target within this angle
        float first_shot_gap; // in seconds: so long since the last shot before the button fires at once
        float shot_gap; // while the button is held; less than 0: it fires only once
        float charge_time; // how long it takes to charge
        float slowest_gap; // the gap is so many times longer when the button is hardly pressed
        float trigger_start; // how far the button has to be pressed, from 0 to 1
        float trigger_end; // from here on it is pressed fully

        const float &RS_getSpeed() const { return speed; }

        PARABase(const LevelDamages *damages, float f1, float f2, float f3, float f4, float f5, float f6, float f7, float f8, float f9,
                 float f10, float f11, float f12)
            : damages(damages), speed(f1), acceleration(f2), acceleration_start(f3), aim_limit(f4), range(f5), aim_angle(f6), first_shot_gap(f7), shot_gap(f8),
              charge_time(f9), slowest_gap(f10), trigger_start(f11), trigger_end(f12)
        {
        }

        virtual int RS_isSalvo();
    };

    // The same for a laser that fires salvos.
    struct PARASalvo : PARABase {
        unsigned char shot_count; // of a salvo
        float shot_gap; // in seconds, between two shots of a salvo

        PARASalvo(const LevelDamages *damages, float f1, float f2, float f3, float f4, float f5, float f6, float f7, float f8,
                  unsigned char shot_count, float shot_gap, float f9, float f10, float f11, float f12)
            : PARABase(damages, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12), shot_count(shot_count), shot_gap(shot_gap)
        {
        }
        virtual int RS_isSalvo();
    };

    R3Object *ship;
    Input *input;
    WPNCtrlLaser *laser;
    WPNCtrlSalvoLaser *salvo_laser; // the same one if it fires salvos, else 0
    const PARABase *const *level_settings; // for each level of the upgrade
    const PARABase *settings; // of this level
    int level;
    WeaponTarget target;
    int muzzle_object_handle; // where the line starts in which it looks for a target; -1: the ship
    int muzzle; // a node of the model of that; -1: none
    int is_second_trigger; // which button fires it, see WPNplayerSecondary::trigger_kind
    const int *target_types; // that it looks for; 0: none
    ConeSearch search;
    float charge_time; // since the last shot
    float wait_time; // the same, but only while the button is held
    unsigned char is_firing;

    const PARABase *const &RS_getLevelSettings(int level) const { return level_settings[level]; }

    // It looks for the nearest target within the aim angle, but not nearer than ten metres.
    void RS_setAimAngle();

    WPNPlayerLaser(R3Object &ship, int muzzle, int muzzle_object_handle, PLAYER *owner) NAMED(WPNPlayerLaser__ctor);
    virtual void RS_init(int index);
    virtual void RS_update(float seconds);
    virtual PLAYER *RS_getPlayer();
    virtual R3Object *RS_getShip();
    virtual int RS_getKind();
    virtual void RS_release();
    virtual void RS_reset();
    virtual void RS_setMuzzleObject(int object_handle);
    virtual void RS_ignoreObject(int object_handle);
    virtual int RS_aimAt(const WeaponTarget *target, int kind);
    virtual int RS_aimAtPosition(const Vec3 *position);
    virtual void RS_setLeadsTarget(int leads_target);
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
};

extern "C" void RS_playerLaserSetSearchMuzzle(WPNPlayerLaser *laser, int muzzle, int object_handle); // sets from where it looks for a target

// The shield that holds while its button is held. The sparks around the ship show it.
struct WPNPlayerShield : WPNplayerSecondary {
    R3Object *ship;
    float use_rate; // how much of the charge a second takes
    float refill_rate; // how much comes back in a second
    int is_on;
    float charge; // 0 to 1
    int sparks_handle; // or -1
    int is_used_up; // it only starts again after the button was let go

    WPNPlayerShield(R3Object *ship); // not written yet
    virtual void RS_update(float seconds);
    virtual int RS_getKind();
    virtual void RS_release();
    virtual void RS_reset();
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
    virtual void RS_init(int index);
};

struct IonParams {
    float speed;
    int damage;
    float charge_time; // in seconds
    float aim_limit; // these three as in WPNPlayerLaser::PARABase
    float range;
    float aim_angle;
};

// The ion cannon of the B-wing, the TIE Hunter and the Skyhopper. It charges while its button is held and fires when that is let go.
struct WPNPlayerIon : WPNPlayerBase {
    R3Object *ship;
    Input *input;
    WPNCtrlLaser *laser;
    IonParams params;
    WeaponTarget target;
    int muzzle_object_handle; // these four as in WPNPlayerLaser
    int muzzle;
    const int *target_types;
    ConeSearch search;
    float charge_time; // how long it has been charging
    float charge; // 0 to 1
    float unk_5c;
    float unk_60;
    unsigned char unk_64;
    int is_second_trigger; // as in WPNPlayerLaser

    // It looks for the nearest target within the aim angle, but not nearer than ten metres.
    void RS_setAimAngle();

    WPNPlayerIon(R3Object &ship) NAMED(WPNPlayerIon__ctor);
    virtual void RS_init(int index);
    virtual void RS_update(float seconds);
    virtual int RS_getKind();
    virtual PLAYER *RS_getPlayer();
    virtual R3Object *RS_getShip();
    virtual void RS_release();
    virtual void RS_reset();
};

struct RocketParams {
    float speed;
    int damage[4];
    int max_ammo;
};

// For a WPNplayerLockingRocket.
struct LockingRocketParams : RocketParams {
    unsigned int salvo_size; // see WPNplayerLockingRocket
    float shot_wait;
    float salvo_wait;
    float reload_time;
};

struct WPNplayerRocket : WPNplayerSecondary {
    R3Object *ship;
    unsigned char unk_30[0x34 - 0x30];
    WPNCtrlRocket *control;
    RocketParams params;
    int homing_level; // the level of its upgrade, 0 to 3; from 2 on it locks on a target
    float reload_time; // of one rocket
    float reload_progress; // in seconds
    int is_locking; // looks for a target; the next press of the button fires

    WPNplayerRocket(R3Object &ship, const RocketParams *params) NAMED(WPNplayerRocket__ctor);
    void RS_resetRegen() NAMED(WPNplayerLockingRocket__RS_resetRegen); // starts the wait for the next one again
    virtual void RS_fireOne();
    virtual void unk_88(int unk_r4);
    virtual void RS_update(float seconds);
    virtual int RS_getKind();
    virtual void RS_release();
    virtual void RS_reset();
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
    virtual void RS_init(int index) NAMED(WPNplayerRocket__RS_setupFromUpgrades);
};

// Settings of a laser. RS_laserSalvoSetSettings copies the values into it.
struct LaserParams {
    float width; // these six go to width, length and color of its LaserShot, flash_half_width, flash_length and flash_offset of WPNCtrlLaser
    float length;
    int color;
    float flash_half_width;
    float flash_length;
    float flash_offset;
};

struct LaserShotParams {
    float speed;
    float acceleration;
    float acceleration_start;
    unsigned char damage;
};

// The same for a laser that fires salvos.
struct SalvoShotParams : LaserShotParams {
    float shot_gap; // of a salvo, and the next one too
    unsigned char shot_count;
};

// Where a shot starts, when RS_getMuzzle gives it.
struct MuzzlePlace {
    Transform transform;
    int owner_handle; // the owner's handle, set but not used
    int object_handle; // these two as in WPNCtrlLaser; -1: no flash
    int muzzle;
};

struct WPNLaserImage;
struct WPNLaserNozzle;

enum { MAX_TIMED_SHOTS = 4 };

// An object that gets shot at when a timer of the level is over.
struct TimedShot {
    int object_handle; // -1: none
    int timer; // which one, see running_script_timers
};

// What RS_laserShotCreate makes a shot from.
struct LaserShot {
    float width; // how wide it is
    float length; // how long it is
    int color; // 2: blue, an ion weapon's
    float speed;
    int damage; // the weapon's damage when it was fired last
    float acceleration;
    float acceleration_start;
};

// Which weapon something was hit by: WPNCtrlBase::weapon_type, Message::weapon.
enum {
    WEAPON_ID_NONE = 0,
    WEAPON_ID_LASER = 1,
    WEAPON_ID_BIG_LASER = 2, // of large ships
    WEAPON_ID_TURRET = 3,
    WEAPON_ID_SMALL_LASER = 4, // of characters and small droids
    WEAPON_ID_TORPEDO = 5,
    WEAPON_ID_CONCUSSION_MISSILE = 6,
    WEAPON_ID_CLUSTER_MISSILE = 7,
    WEAPON_ID_GRENADE_ROCKET = 8,
    WEAPON_ID_SONIC_MINE = 9,
    WEAPON_ID_RALLTIIR_MISSILE = 10,
    WEAPON_ID_WRECK = 11, // a TIE fighter that crashes
    WEAPON_ID_PROBE_DROID = 12, // that blows itself up
    WEAPON_ID_EXPLOSION = 13,
    WEAPON_ID_ROLLING_LOG = 14, // the traps of the Ewoks
    WEAPON_ID_SWINGING_LOG = 15,
    WEAPON_ID_GRENADE_INSIDE = 16 // thrown into the hatch of an AT-AT
};

// Fires one kind of shot.
struct WPNCtrlBase {
    int damage; // of one shot
    R3Object *owner;
    WPNbasic *weapons; // that this is one of
    int index; // which of them
    int is_stopped; // set by RS_stopSalvo, cleared by RS_setOwner; not 0: a salvo does not go on
    float ammo; // its ammo; unlimited_ammo (-69) at first
    int ignored_object_handle; // handle of an object that its shots do not hit either, next to its owner; -1: none
    int weapon_type; // which weapon it is, for its shots: WEAPON_ID_...

    WPNCtrlBase(WPNbasic *weapons, int index)
    {
        this->weapons = weapons;
        this->index = index;
        owner = 0;
        weapon_type = WEAPON_ID_NONE;
    }
    virtual void RS_setOwner(R3Object *owner); // also puts back the settings
    virtual void RS_release(); // when its ship is removed; none of them does anything.
    virtual int RS_getKind(); // WEAPON_CONTROL_...
    virtual void RS_update() NAMED(WPNCtrlBase__RS_update); // for one frame
    virtual void RS_resetSettings(int unused);
    virtual void RS_setDamage(int damage);
    virtual int RS_fire();
    // These two return whether the weapon can do it.
    virtual int RS_aimAt(const WeaponTarget *target, int kind); // kind 0, or no target: straight ahead, 1: at an object
    virtual int RS_aimAtPosition(const Vec3 *position);
    virtual void RS_setLeadsTarget(int leads_target); // whether it aims at where the object is going to be
    // Gives the place to aim at, so that a shot from start hits the target although it moves; returns 0 if the target is gone.
    virtual int RS_leadTarget(Vec3 *result, const Vec3 *start, const WeaponTarget *target);
    virtual void RS_stopSalvo();

    void RS_setWeaponType(int value) { weapon_type = value; }
};

struct WPNCtrlLaser : WPNCtrlBase {
    LaserShot shot; // that it fires, from LaserParams and LaserShotParams
    float flash_half_width; // this and the next two are for the flash at the muzzle
    float flash_length;
    float flash_offset;
    int muzzle; // which one fires next: a node of the model
    int muzzle_object_handle; // the object whose model that is
    float shot_age; // how long the shot has been under way already, in seconds
    int shot_flags; // 2 at first
    WeaponTarget target;
    Vec3 target_position;
    float aim_limit; // a shot turns towards its target by this angle at most, in radians
    unsigned char leads_target; // it aims at where the object is going to be
    unsigned char is_aimed_at_position; // at target_position
    unsigned char is_aimed_at_object; // at target
    unsigned char ignores_owner_speed; // not 0: the owner's speed is not added to the shot's
    unsigned char unk_78[0x7c - 0x78];

    WPNCtrlLaser(WPNbasic *weapons, int index) : WPNCtrlBase(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual int RS_getKind(); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual int RS_aimAt(const WeaponTarget *target, int kind);
    virtual int RS_aimAtPosition(const Vec3 *position); virtual void RS_setLeadsTarget(int leads_target);
    virtual int RS_leadTarget(Vec3 *result, const Vec3 *start, const WeaponTarget *target);
    virtual int RS_getMuzzle(MuzzlePlace *place); // for shots that do not start at a node of a model; returns 0 if they do
    virtual void RS_setFireMode(int fire_mode);
};

// Fires from several muzzles at once, or one after another.
struct WPNCtrlSalvoLaser : WPNCtrlLaser {
    float next_shot_time; // seconds until the next shot
    unsigned char shots_left;
    unsigned char next_muzzle;
    const int *muzzles; // nodes of the model
    float shot_gap; // seconds between two shots
    unsigned char shot_count; // of a salvo
    unsigned char muzzle_count;
    unsigned char has_fired; // in this frame

    // How many seconds the rest of the salvo still takes.
    float RS_getSalvoTime()
    {
        if (shots_left)
            return shots_left * shot_gap - next_shot_time;
        return 0.0f;
    }

    WPNCtrlSalvoLaser(WPNbasic *weapons, int index, int muzzle_count, const int *muzzles)
        : WPNCtrlLaser(weapons, index)
    {
        this->muzzle_count = muzzle_count;
        this->muzzles = muzzles;
    }
    virtual void RS_setOwner(R3Object *owner) NAMED(WPNCtrlSalvoLaser__RS_setOwner);
        virtual int RS_getKind();
        virtual void RS_update();
        virtual int RS_fire() NAMED(WPNCtrlSalvoLaser__RS_fire);
};

// In RocketShotParams::kind.
enum {
    ROCKET_PROTON_TORPEDO = 0,
    ROCKET_CONCUSSION_MISSILE = 1,
    ROCKET_CLUSTER_MISSILE = 2,
    ROCKET_GRENADE = 3,
    ROCKET_RALLTIIR_MISSILE = 4,
    ROCKET_SONIC_MINE = 5
};

// Which rocket it is. WPNCtrlRocket::RS_setKind copies the values.
struct RocketShotParams {
    int kind; // ROCKET_...
    float speed;
    int damage;
};

// How it follows its target.
struct RocketHomingParams {
    float turn_speed; // in degrees per second; 0: it flies straight ahead
    float max_cosine; // these three and the two times as in TargetFinder
    float min_cosine;
    float range;
    float longest_time;
    float shortest_time;
};

struct WPNCtrlRocket : WPNCtrlBase {
    RocketShotParams shot;
    RocketHomingParams homing;
    int is_unguided; // it does not follow a target
    int flight_pattern; // 0: straight, 1 to 3: spirals, 4 to 7: jumps from side to side
    int homing_level; // 1 to 3 with the player's upgrades, or 0
    int smoke; // the trail of a concussion missile, 1 to 4; 0 at first, and RS_fire then chooses 1 or 4 by the side of the owner
    int muzzle; // these two as in WPNCtrlLaser
    int muzzle_object_handle;
    const WeaponTarget *target; // or 0
    int target_type; // it finds a target of this object type by itself; OBJECT_TYPE_COUNT: it does not
    int rocket_handle; // the one that it fired last, or -1

    int RS_canHome() { return homing.turn_speed > 0.0f && !is_unguided; }

    WPNCtrlRocket(WPNbasic *weapons, int index) : WPNCtrlBase(weapons, index) { rocket_handle = -1; }
    virtual void RS_setOwner(R3Object *owner) NAMED(WPNCtrlRocket__RS_setOwner);
        virtual int RS_getKind();
        virtual void RS_resetSettings(int unused);
        virtual int RS_fire() NAMED(WPNCtrlRocket__RS_fire);
    virtual int RS_aimAt(const WeaponTarget *target, int kind);
    virtual int RS_aimAtPosition(const Vec3 *position); virtual int RS_aimAtType(int type);
    void RS_setMuzzleNode(int muzzle) NAMED(WPNCtrlRocket__RS_setMuzzleNode); // sets the muzzle, which belongs to its owner
    void RS_setKind(const RocketShotParams *shot, const RocketHomingParams *homing) NAMED(WPNplayerSecondary__RS_setKind); // either may be 0
};

enum { ROCKET_QUEUE_SIZE = 8 };

enum RocketTapState {
    ROCKET_TAP_READY = 0,
    ROCKET_TAP_WAITING = 1, // the button was pressed so shortly that a single rocket follows
    ROCKET_TAP_FIRED = 2
};

// Locks on targets while its button is held, and fires a rocket at each when it is let go.
struct WPNplayerLockingRocket : WPNplayerRocket {
    int max_locks;
    unsigned int salvo_size; // the longer wait comes after so many
    float shot_wait;
    float salvo_wait;
    float launch_wait; // until the next rocket
    int launch_count;
    int queue_count;
    int was_held;
    WeaponTarget queue[ROCKET_QUEUE_SIZE]; // rockets that still have to be fired
    PLAYERaiming *aiming; // may be 0
    int unk_c4;
    int tap_state;
    float tap_time;

    WPNplayerLockingRocket(R3Object &ship, const LockingRocketParams *params, PLAYERaiming &aiming) NAMED(WPNplayerLockingRocket__ctor);
    void RS_clearLocks() NAMED(WPNplayerLockingRocket__RS_clearLocks); // forgets its targets
    void RS_forgetTargets(); // the same

    int RS_getLockLimit()
    {
        if (ammo < max_locks)
            return ammo;
        return max_locks;
    }

    virtual void RS_update(float seconds);
    virtual void RS_init(int index);
    virtual void RS_release();
    virtual void RS_onEvent(WeaponEvent event, WPNPlayerBase *weapon);
    virtual void RS_hudMax();
};

struct WPNCtrlRocketPorts : WPNCtrlRocket {
    unsigned char next_port;
    unsigned char port_count;
    const int *ports; // nodes of the model

    WPNCtrlRocketPorts(WPNbasic *weapons, int index, int port_count, const int *ports)
        : WPNCtrlRocket(weapons, index)
    {
        this->port_count = port_count;
        this->ports = ports;
        next_port = 0;
    }
    virtual int RS_fire() NAMED(WPNCtrlRocketPorts__RS_fire);
};

struct BombParams {
    int kind; // 0 or 1; they look different
    float size;
    float speed;
    float blast_radius; // in metres
    int damage;
    unsigned char is_cluster; // it breaks up into eight others
    unsigned char unk_15;
};

struct WPNCtrlBomb : WPNCtrlBase {
    BombParams params;
    int muzzle; // these two as in WPNCtrlLaser
    int muzzle_object_handle;
    unsigned char is_turned; // rotation turns the bomb
    Quaternion rotation;

    WPNCtrlBomb(WPNbasic *weapons, int index) : WPNCtrlBase(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual int RS_getKind(); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_getStart(Transform *result); // where the bomb starts
};

struct OBJxWingLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    WINGbase *wings; // it only fires while these are open; may be 0

    OBJxWingLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJxWingLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJbWingLaser : WPNCtrlLaser {
    unsigned char next_muzzle;
    int fire_mode;
    WINGbase *wings; // it only fires while these are open; may be 0

    OBJbWingLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(OBJbWingLaser__RS_fire);
    virtual void RS_setFireMode(int fire_mode);
};

// The laser of a small figure or of a weapon that a character holds.
struct OBJGndBlokeLaser : WPNCtrlLaser {
    int fire_mode;
    int is_character; // the owner is an OBJcharacter

    OBJGndBlokeLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner);
    virtual void RS_resetSettings(int unused);
    virtual int RS_fire() NAMED(OBJGndBlokeLaser__RS_fire);
    virtual int RS_getMuzzle(MuzzlePlace *place);
    virtual void RS_setFireMode(int fire_mode);
};

// What such a shot is like.
struct StunGunShotParams {
    float speed;
    int damage;
    float size; // it grows from this
    float last_size; // to this
    float size_time; // in this many seconds
};

struct WPNCtrlStunGun : WPNCtrlBase {
    StunGunShotParams shot;
    int muzzle; // these two as in WPNCtrlLaser
    int muzzle_object_handle;
    const WeaponTarget *target; // or 0

    WPNCtrlStunGun(WPNbasic *weapons, int index) : WPNCtrlBase(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual int RS_getKind(); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual int RS_aimAt(const WeaponTarget *target, int kind);
    virtual int RS_aimAtPosition(const Vec3 *position);
};

// What a grenade is like.
struct GrenadeShotParams {
    int unk_0;
    float blast_radius; // in metres
    int damage;
    float life_time; // seconds until it explodes
};

struct WPNCtrlGrenade : WPNCtrlBase {
    GrenadeShotParams shot;
    int unk_34; // -1 at first, the next one too
    int unk_38;
    Transform start; // where the grenade starts if has_start is set
    int has_start;

    WPNCtrlGrenade(WPNbasic *weapons, int index) : WPNCtrlBase(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual int RS_getKind(); virtual void RS_resetSettings(int unused); virtual int RS_fire() NAMED(WPNCtrlGrenade__RS_fire);
    virtual void RS_getStart(Transform *result); // where the grenade starts
    virtual void RS_setStart(const Transform *start); // sets start
};

extern "C" {

extern float unlimited_ammo; // -69: the ammo (WPNCtrlBase::ammo) of a weapon that never runs out
void RS_stunGunSetSettings(WPNCtrlStunGun *gun, const StunGunShotParams *params); // sets these; params: may be 0
void RS_stunGunSetMuzzle(WPNCtrlStunGun *gun, int muzzle); // sets the muzzle, which belongs to its owner
extern unsigned int ai_rocket_count; // how many rockets are under way that computer-controlled objects have fired

void RS_weaponBaseSetOwner(WPNCtrlBase *weapon, R3Object *owner); // what RS_setOwner does in all weapons
void RS_laserSetOwner(WPNCtrlLaser *laser, R3Object *owner); // the same for lasers
void RS_laserResetSettings(WPNCtrlLaser *laser, int unk_r4); // puts back the settings all lasers start with
// These two set its settings; any of the pointers may be 0. The first is only for a WPNCtrlSalvoLaser.
void RS_laserSalvoSetSettings(WPNCtrlLaser *laser, const LaserParams *params, const LaserShotParams *shot, const float *aim_limit);
void RS_laserSetSettings(WPNCtrlLaser *laser, const LaserParams *params, const LaserShotParams *shot, const float *aim_limit);
int RS_laserGetMuzzleTransform(WPNCtrlLaser *laser, Transform *result); // where its muzzle is; returns 0 if it has none
void RS_laserSalvoSetMuzzles(WPNCtrlSalvoLaser *laser, int count, const int *muzzles); // sets its muzzles
void RS_laserSalvoUpdate(WPNCtrlSalvoLaser *laser); // RS_update of all lasers with salvos
void RS_laserSetMuzzle(WPNCtrlLaser *weapon, int muzzle); // sets the muzzle, which belongs to its owner
extern const unsigned char ywing_ion_muzzles[2]; // the muzzles of the Y-wing's ion cannon
void RS_laserSetMuzzleObject(WPNCtrlLaser *laser, int object_handle); // sets only the object
void RS_laserSetShotAge(WPNCtrlLaser *laser, float age); // sets shot_age
void RS_laserSetShotFlags(WPNCtrlLaser *laser, int flags); // sets shot_flags
void RS_laserSetMuzzleOfObject(WPNCtrlLaser *weapon, int muzzle, int object_handle); // the same for another object's muzzle
int RS_projectileFire(WPNCtrlLaser *weapon);
extern const int laser_flash_kinds[]; // the kind of flash for each color of a laser
WPNLaserNozzle *RS_laserFlashCreate(int object_handle, int muzzle, int kind, float half_width, float length, float offset); // makes the flash at a muzzle;
    // object_handle -1: at none, RS_laserFlashSetPlace sets the place
void RS_laserFlashSetPlace(WPNLaserImage *flash, const Transform *place); // moves it
extern TimedShot timed_shots[MAX_TIMED_SHOTS];
void RS_timedShotAimAhead(R3Object *target, Transform *place, float shot_speed, float max_angle); // aims at where the target will be
int RS_laserShotCreate(const LaserShot *shot, const Transform *start, int owner_handle, float owner_speed, float age, int flags, int hidden_handle, int weapon); // makes a shot and returns its number, or -1
void RS_grenadesSetSettings(WPNCtrlGrenade *grenade, const GrenadeShotParams *params); // sets what its grenades are like
// These three make a shot. weapon: the weapon's weapon_type.
WPNBomb *RS_bombCreate(const Transform *start, float size, int kind, float speed, int damage, float blast_radius, int owner_handle, int unk_r7, int is_cluster, int weapon);
WPNgrenadeNormal *RS_grenadeThrow(const Transform *start, int damage, float blast_radius, int owner_handle, int weapon);
WPNstunGun *RS_stunShotCreate(const Transform *start, float speed, int damage, float size, int owner_handle, float last_size, float size_time);
void RS_stunShotIgnoreObject(WPNstunGun *shot, int object_handle); // the shot does not hit this object, unless it is -1
void RS_bombsSetSettings(WPNCtrlBomb *bomb, const BombParams *params);
void RS_bombsSetAngles(WPNCtrlBomb *bomb, float pitch, float roll); // turns the bombs against their owner, in degrees; 0, 0: not at all
int RS_bombsFindImpact(WPNCtrlBomb *bomb, Vec3 *place); // where a bomb would fall now; returns 0 if it would hit
                                                        // nothing
// Where a bomb from start would hit the ground; returns 0 if it hits nothing. The bomb gets its owner's velocity as well.
int RS_bombSimulateFall(Vec3 *result, const Transform *start, int owner_handle, int is_kept, float speed); // is_kept: also in bomb_impact_place
void RS_playerShieldSetOn(WPNPlayerShield *shield, int is_on); // turns it on or off, with its sparks
// How to throw something so that it lands at the target after this time. If it has to go up steeper than max_angle (in degrees) it is thrown at that angle and
// takes another time. result: where it starts, its velocity and its direction. Returns the time.
float RS_grenadeCalcThrow(Transform *result, const Vec3 *start, const Vec3 *target, float time, float max_angle);
extern const int bomb_hit_types[1]; // the type of the objects that a bomb hits
extern Vec3 bomb_impact_place; // where the bomb of a player who is aiming would fall; nothing reads it
extern unsigned char has_bomb_impact_place; // whether that is known
extern const unsigned short concussion_missile_damages[4]; // the damage of the rockets in multiplayer levels by the level of the upgrade: concussion missiles
extern const unsigned short cluster_missile_damages[4]; // cluster missiles
extern const unsigned short torpedo_damages[4]; // proton torpedoes and sonic mines
void RS_playerStunGunSetSettings(WPNPlayerStunGun *gun, const StunGunParams *params); // sets it up
int RS_playerStunGunCountAmmo(WPNPlayerStunGun *gun); // counts its ammo again and returns it
void RS_bombsSetNode(WPNCtrlBomb *bomb, int muzzle); // sets the muzzle, which belongs to its owner
void RS_playerLaserSetLevelSettings(WPNPlayerLaser *laser, int unk_r4, const WPNPlayerLaser::PARABase *const *settings);
void RS_playerLaserSetTargetTypes(WPNPlayerLaser *laser, const int *target_types); // sets what it aims at; 0: nothing
WPNCtrlBase *RS_ownerGetWeapon(WPNbasic *weapons, int index); // 0 to 2; 0 if there is none
float RS_playerLaserGetCharge(const WPNPlayerLaser *laser); // how far it is charged, from 0 to 1
void RS_projectileHitCause(WPNPlayerLaser *laser, int is_first, float age); // fires it
void RS_playerIonSetSettings(WPNPlayerIon *ion, const IonParams *params);
void RS_playerIonSetTargetTypes(WPNPlayerIon *ion, const int *target_types); // the same for the ion cannon
int RS_playerIonFire(WPNPlayerIon *ion, int unk_r4, float unk_f1); // fires it

}

extern "C" float RS_playerIonGetChargeTime(const WPNPlayerIon *ion);

#endif

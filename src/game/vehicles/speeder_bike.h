#ifndef SPEEDER_BIKE_H
#define SPEEDER_BIKE_H

#include "vehicles/flap.h"
#include "player/player_rider.h"

extern "C" const int speeder_bike_muzzles[1]; // the muzzle of the bike's laser

struct SPBikeLaser : WPNCtrlSalvoLaser {
    int fire_mode;

    SPBikeLaser(WPNbasic *weapons, int index) : WPNCtrlSalvoLaser(weapons, index, 1, speeder_bike_muzzles) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire(); virtual void RS_setFireMode(int fire_mode);
};

struct SPBikeWeapons : WPNbasicSingleWeapon {
    SPBikeLaser laser;

    SPBikeWeapons() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapons(R3Object *owner) NAMED(SPBikeWeapons__RS_init);
};

struct OBJvehicle : OBJcraft {
    OBJvehicle(int type) : OBJcraft(type) {}
};

struct OBJlandSpeeder : OBJvehicle, SIMAhandler, FXCraftSurfaceDust {
    OBJlandSpeeder(int type) : OBJvehicle(type), SIMAhandler(this), FXCraftSurfaceDust(this) {}
    virtual const DustSettings *RS_getDustSettings();
    static OBJlandSpeeder *RS_create(int type) NAMED(OBJlandSpeeder__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJlandSpeeder__RS_update);
    virtual void RS_updateEffects();
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
};

struct OBJswoopBike : OBJvehicle, SIMAhandler, FXCraftSurfaceDust {
    OBJswoopBike(int type) : OBJvehicle(type), SIMAhandler(this), FXCraftSurfaceDust(this) {}
    virtual const DustSettings *RS_getDustSettings();
    static OBJswoopBike *RS_create(int type) NAMED(OBJswoopBike__RS_create);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_update() NAMED(OBJswoopBike__RS_update); // the same for a swoop bike
    virtual void RS_updateEffects();
    virtual void RS_free();
    virtual void RS_resetModelParts() NAMED(OBJswoopBike__RS_resetParts);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
};

struct OBJspeederBike : OBJvehicle, SPBikeWeapons, SIMAhandler, FXCraftSurfaceDust {
    OBJspeederBike(int type) NAMED(OBJspeederBike__ctor);
    virtual const DustSettings *RS_getDustSettings();
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_update() NAMED(OBJspeederBike__RS_update); // updates the bike for one frame
    virtual void RS_updateEffects();
    virtual void RS_free();
    virtual void RS_resetModelParts() NAMED(OBJspeederBike__RS_resetParts);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct AIMOVEspeederBike : AIMOVE {
    AIMOVEspeederBike(R3Object *object) : AIMOVE(object) {}
    virtual Vec3 *RS_getLean();
    virtual int RS_getRoamingFlags();
    virtual AIfire *RS_getMainWeapon();
    virtual void RS_checkCrash(Transform *transform);
    virtual float RS_getHitSpin();
};

// What an AI needs for something that hovers over the ground.
struct AiMoveFreeRoamingHoverModule {
    Vec3 lean; // how it leans

    AiMoveFreeRoamingHoverModule() NAMED(AiMoveFreeRoamingHoverModule__ctor);
};

struct OBJspeederBikeAI : OBJspeederBike, AIMOVEspeederBike, AiMoveFreeRoamingHoverModule {
    AIfire weapon;
    float shown_lean; // what part 8 of its model shows; it follows the next one.
    float lean;
    unsigned char unk_330[0x338 - 0x330];

    OBJspeederBikeAI(int type) : OBJspeederBike(type), AIMOVEspeederBike(this) {}
    virtual void RS_update();
    static OBJspeederBikeAI *RS_create(int type) NAMED(OBJspeederBikeAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *unk_record) NAMED(OBJspeederBikeAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
};

struct OBJtychoSpeederBike : OBJspeederBike, FXCraftContrail {
    OBJtychoSpeederBike(int type) : OBJspeederBike(type), FXCraftContrail(this, 1) {}
    virtual ~OBJtychoSpeederBike();
    virtual const ContrailSettings *RS_getContrailSettings();
    virtual void RS_updateEffects();
    virtual void RS_userEvent(unsigned int event, int unk_r5, float value);
};

struct OBJtychoSpeederBikeAI : OBJtychoSpeederBike, AIMOVEspeederBike, AiMoveFreeRoamingHoverModule {
    AIfire weapon;
    float shown_lean; // these two as in OBJspeederBikeAI
    float lean;
    unsigned char unk_390[0x398 - 0x390];

    OBJtychoSpeederBikeAI(int type) : OBJtychoSpeederBike(type), AIMOVEspeederBike(this) {}
    static OBJtychoSpeederBikeAI *RS_create(int type) NAMED(OBJtychoSpeederBikeAI__RS_create);
    virtual void RS_update();
    virtual void RS_delete();
    void RS_initFromLevel(void *unk_record) NAMED(OBJtychoSpeederBikeAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
};

struct PLAYERcraftBikeBase : PLAYERcraft {
    int can_ram; // 0: he can not ram anything
    int steered_at_speedup; // whether he steered up or down when the last speed-up started; then its nose moves by itself, see RS_updateAutopilot
    int slide_side; // 2: he slides along a wall to the right, 1: to the left, 0: neither.
    float slide_time; // in seconds since he began to
    float field_7a8; // these two: 0 at first
    float field_7ac;
    // He throws the bike to one side to ram another one.
    float ram_time; // how long it still takes; 0: he does not do it now
    float ram_duration; // how long it takes altogether
    Vec3 ram_direction;
    float ram_speed;
    float ram_roll; // how fast it leans to that side
    float ram_yaw; // and turns
    int has_rammed;
    float high_time; // sets the speeder up
    int is_hint_shown; // by the HUD: that he can ram another one
    float hint_time; // for how many seconds that is no longer right

    PLAYERcraftBikeBase(R3Object *craft) : PLAYERcraft(craft) { is_hint_shown = 0; }
    virtual ~PLAYERcraftBikeBase();
    virtual void RS_initControls() NAMED(PLAYERcraftBikeBase__RS_initControls);
    virtual void RS_initClsnHandler() NAMED(PLAYERcraftBikeBase__RS_initClsnHandler);
    virtual PLAYERclsnHandler *RS_createClsnHandler() NAMED(PLAYERcraftBikeBase__RS_createClsnHandler);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERcraftBikeBase__RS_resetValues);
    virtual float RS_getCeilingHeight() NAMED(PLAYERcraftBikeBase__RS_getCeilingHeight);
    virtual float RS_getCollisionDamageScale(const GroundHit *hit) NAMED(PLAYERcraftBikeBase__RS_getCollisionDamageScale);
    virtual int RS_getDeathKind(const Message *message, int kind, Vec3 *place) NAMED(PLAYERcraftBikeBase__RS_getDeathKind);
    virtual int RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal) NAMED(PLAYERcraftBikeBase__RS_handleCollision);
    virtual int RS_applyForces(float seconds, Vec3 *way, Quaternion *rotation) NAMED(PLAYERcraftBikeBase__RS_applyForces);
    virtual void RS_updateSpecialControls(float seconds) NAMED(PLAYERcraftBikeBase__RS_updateSpecialControls);
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftBikeBase__RS_updateSpeedFactors);
    virtual int RS_avoidsGround() NAMED(PLAYERcraftBikeBase__RS_avoidsGround);
    virtual float RS_getFatalCollisionAngle(const GroundHit *hit) NAMED(PLAYERcraftBikeBase__RS_getFatalCollisionAngle);
    virtual void RS_endSpeedup() NAMED(PLAYERcraftBikeBase__RS_endSpeedup);
    virtual float RS_getHoverRoom() NAMED(PLAYERcraftBikeBase__RS_getHoverRoom);
    virtual void RS_updateAutopilot(float seconds) NAMED(PLAYERcraftBikeBase__RS_updateAutopilot);
    virtual void RS_startSpeedup() NAMED(PLAYERcraftBikeBase__RS_startSpeedup);
    virtual int RS_slideAlongObstacle(float seconds, const Vec3 *velocity, Vec3 *result) NAMED(PLAYERcraftBikeBase__RS_slideAlongObstacle);
    virtual float RS_getNewVelocity(float seconds, const Transform *transform, Vec3 *velocity) NAMED(PLAYERcraftBikeBase__RS_getNewVelocity);
    virtual PLAYERrider *RS_getRider(); virtual const PLAYERrider *RS_getRiderConst(); // who rides on it; 0 in this class
    virtual float RS_getRamTime(); // gives ram_time
    virtual int RS_findObstacle(const Vec3 *velocity, GroundHit *hit) NAMED(PLAYERcraftBikeBase__RS_findObstacle); // whether he runs into something like this
    virtual int RS_findRamSide() NAMED(PLAYERcraftBikeBase__RS_findRamSide); // to which side there is something to ram: below 0, above 0, or 0: nothing
    virtual int RS_updateRam(float seconds) NAMED(PLAYERcraftBikeBase__RS_updateRam); // starts it and carries it on; returns whether he does it now
    virtual void RS_onRammed(int object_handle) NAMED(PLAYERcraftBikeBase__RS_onRammed); // another one has rammed him: he is thrown to the other side
    virtual void RS_playCollisionSound();

    float RS_limitToLevel(float ceiling); // in PLAYERcraftBikeBase::RS_getCeilingHeight: this, or the ceiling of the level if that is lower
    virtual void RS_createCameraManager();
};

struct PLAYERcraftSpeederBike : PLAYERcraftBikeBase {
    PLAYERcraftSpeederBike(R3Object *craft) : PLAYERcraftBikeBase(craft) { type = PLAYER_TYPE_SPEEDER_BIKE; }
    virtual void RS_updateSpeedFactors(float seconds) NAMED(PLAYERcraftSpeederBike__RS_updateSpeedFactors); // its flaps too, for one frame
    virtual void RS_initAnimation() NAMED(PLAYERcraftSpeederBike__RS_initAnimation);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERcraftSpeederBike__RS_resetValues);
    virtual FLAPsimple *RS_getFirstFlapConst();
    virtual FLAPsimple *RS_getSecondFlapConst();
    virtual FLAPsimple *RS_getFirstFlap(); // its two flaps; 0 in this class
    virtual FLAPsimple *RS_getSecondFlap();
    virtual void RS_createCockpit();
};

template <class CRAFT, class VEHICLE, class RIDER, PLAYER::PLAYER_TYPE TYPE>
struct OBJspeederBikeBase : CRAFT, VEHICLE, PLAYERaiming {
    WPNPlayerLaser *laser;
    RIDER *rider;
    FLAPsimple first_flap;
    FLAPsimple second_flap;

    OBJspeederBikeBase(int object_type)
        : CRAFT(this), VEHICLE(object_type), PLAYERaiming(this), first_flap(this, 2), second_flap(this, 3)
    {
        type = TYPE;
    }
    virtual int unk_ad8(int player); // sets the bike up: creates the rider and the laser
    virtual void RS_setChaser(int object_handle); // this object chases him and may ram him: his collision handler gets to know it (OBJspeederBikeBase::RS_setChaser)
    virtual void RS_update();
    static OBJspeederBikeBase *RS_create(int object_type);
    virtual void RS_delete();
    virtual FLAPsimple *RS_getFirstFlapConst();
    virtual FLAPsimple *RS_getFirstFlap();
    virtual FLAPsimple *RS_getSecondFlapConst();
    virtual FLAPsimple *RS_getSecondFlap();
    virtual PLAYERrider *RS_getRider();
    virtual const PLAYERrider *RS_getRiderConst();
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_draw(int mode);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_applyVelocity();
    virtual void RS_userEvent(unsigned int event, int unk_r5, float value);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
    virtual void RS_startSpeedup();
    virtual int RS_destroyed(Message *message);
};

typedef OBJspeederBikeBase<PLAYERcraftSpeederBike, OBJspeederBike, LukeEndorJediRider, PLAYER::PLAYER_TYPE_SPEEDER_BIKE>
    LukeSpeederBikePlayer;
typedef OBJspeederBikeBase<PLAYERcraftSpeederBike, OBJspeederBike, LukeDantooineRider, PLAYER::PLAYER_TYPE_DANTOOINE_BIKE>
    LukeDantooineSpeederBikePlayer;

extern "C" {

void RS_landspeederTurnSteeringWheel(OBJlandSpeeder &speeder, float amount); // turns part 3 of its model, the steering wheel

}

extern "C" OBJspeederBike *RS_speederBikeCreate(int type);

#endif

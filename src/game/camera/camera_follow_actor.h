#ifndef CAMERA_FOLLOW_ACTOR_H
#define CAMERA_FOLLOW_ACTOR_H

// The kinds of player cameras. RS_getDefaultPriority, RS_resetPlayerFlags and RS_reset give each its own first values.

#include "camera/camera.h"

// Looks out of the cockpit. It has no blends: the picture changes at once.
struct PLAYERcameraCockpit : PLAYERcamera {
    PLAYERcameraCockpit()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_COCKPIT;
        player_handle = -1;
    }
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_resetBlendTimes() NAMED(PLAYERcameraCockpit__RS_resetBlendTimes);
    virtual void RS_reset() NAMED(PLAYERcameraCockpit__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraCockpit__RS_update);
    virtual void RS_resetPlayerFlags();
    static PLAYERcameraCockpit *RS_create() NAMED(PLAYERcameraCockpit__RS_create);
};

struct PLAYERcameraTarget : PLAYERcameraCockpit {
    PLAYERcameraTarget()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_TARGET;
        player_handle = -1;
    }
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraTarget__RS_reset);
    static PLAYERcameraTarget *RS_create() NAMED(PLAYERcameraTarget__RS_create);
    virtual void RS_resetPlayerFlags();
};

// Follows the player closely, and is turned like its target.
struct PLAYERcameraFollowClose : PLAYERcameraFollow {
    PLAYERcameraFollowClose();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraFollowClose__RS_reset);
    static PLAYERcameraFollowClose *RS_create() NAMED(PLAYERcameraFollowClose__RS_create);
};

// Follows the player from further away.
struct PLAYERcameraFollowFar : PLAYERcameraFollow {
    PLAYERcameraFollowFar();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraFollowFar__RS_reset);
    static PLAYERcameraFollowFar *RS_create() NAMED(PLAYERcameraFollowFar__RS_create);
};

// Shows the player together with an object behind him: it stays further back than that.
struct PLAYERcameraChase : PLAYERcameraFollow {
    TAGpoint chase_point; // on that object

    PLAYERcameraChase();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraChase__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraChase__RS_update);
    virtual ~PLAYERcameraChase();
    static PLAYERcameraChase *RS_create() NAMED(PLAYERcameraChase__RS_create);
    virtual void RS_resetPlayerFlags();
};

// Shows the player while his tow cable is attached to something.
struct PLAYERcameraCable : PLAYERcameraFollow {
    TAGpoint cable_point; // where the tow cable is attached

    PLAYERcameraCable();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraCable__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraCable__RS_update);
    virtual ~PLAYERcameraCable();
    static PLAYERcameraCable *RS_create() NAMED(PLAYERcameraCable__RS_create);
    virtual void RS_resetPlayerFlags();
};

struct PLAYERcameraBomb : PLAYERcameraFollow {
    PLAYERcameraBomb();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraBomb__RS_reset);
    static PLAYERcameraBomb *RS_create() NAMED(PLAYERcameraBomb__RS_create);
};

// Shows the player when he starts, until he has flown past it or presses A or B.
struct PLAYERcameraStart : PLAYERcameraFollow {
    PLAYERcameraStart();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraStart__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraStart__RS_update);
    static PLAYERcameraStart *RS_create() NAMED(PLAYERcameraStart__RS_create);
};

// Flies straight on and only turns to the player.
struct PLAYERcameraTurnback : PLAYERcameraFollow {
    PLAYERcameraTurnback();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraTurnback__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraTurnback__RS_update);
    static PLAYERcameraTurnback *RS_create() NAMED(PLAYERcameraTurnback__RS_create);
};

struct PLAYERcameraAiming : PLAYERcameraFollow {
    PLAYERcameraAiming();
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraAiming__RS_reset);
    static PLAYERcameraAiming *RS_create() NAMED(PLAYERcameraAiming__RS_create);
};

// Follows a B-Wing. Its two offsets go by how far the wings are open.
struct PLAYERcameraFollowBWing : PLAYERcameraFollow {
    PLAYERcameraFollowBWing()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    virtual ~PLAYERcameraFollowBWing() { }
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_resetPlayerFlags();
    virtual void RS_reset();
    virtual void RS_update(float seconds);
    virtual void RS_setControllerOffset(const Vec3 *offset);
    virtual void RS_setTargetOffset(const Vec3 *offset);
};

// Follows the Millenium Falcon. It goes further away while the player aims with the stick.
struct PLAYERcameraFollowFalcon : PLAYERcameraFollow {
    // These four are what RS_getMinDistanceFactor, RS_getMaxDistanceFactor, RS_getDistanceFactorRise and RS_getDistanceFactorFall give.
    float own_min_distance_factor;
    float own_max_distance_factor; // here: the members of PLAYERcamera for them are not used
    float own_distance_factor_rise;
    float own_distance_factor_fall;

    PLAYERcameraFollowFalcon()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    virtual ~PLAYERcameraFollowFalcon() { }
    virtual CAMERA *RS_clone();
    virtual void RS_update(float seconds) NAMED(PLAYERcameraFollowFalcon__RS_update); // as for other cameras, but it always calls RS_updateDistanceFactor first
    virtual void RS_updateDistanceFactor(float frame_time);
    virtual int RS_getDefaultPriority();
    virtual void RS_resetPlayerFlags();
    virtual float RS_getMinDistanceFactor();
    virtual void RS_setMinDistanceFactor(float factor);
    virtual float RS_getMaxDistanceFactor();
    virtual void RS_setMaxDistanceFactor(float factor);
    virtual float RS_getDistanceFactorRise();
    virtual void RS_setDistanceFactorRise(float rate);
    virtual float RS_getDistanceFactorFall();
    virtual void RS_setDistanceFactorFall(float rate);
    virtual void RS_reset();
};

// Follows a speeder bike. It goes further away the faster that is.
struct PLAYERcameraFollowSpeederBike : PLAYERcameraFollow {
    // These four are what RS_getMinDistanceFactor, RS_getMaxDistanceFactor, RS_getDistanceFactorRise and RS_getDistanceFactorFall give.
    float own_min_distance_factor;
    float own_max_distance_factor; // here: the members of PLAYERcamera for them are not used
    float own_distance_factor_rise;
    float own_distance_factor_fall;

    PLAYERcameraFollowSpeederBike()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    virtual ~PLAYERcameraFollowSpeederBike() { }
    virtual CAMERA *RS_clone();
    virtual void RS_reset() NAMED(PLAYERcameraFollowSpeederBike__RS_reset);
    // As for other cameras, but it always calls RS_updateDistanceFactor first.
    virtual void RS_update(float seconds) NAMED(PLAYERcameraFollowSpeederBike__RS_update);
    virtual void RS_updateDistanceFactor(float frame_time);
    virtual int RS_getDefaultPriority();
    virtual void RS_resetPlayerFlags();
    virtual float RS_getMinDistanceFactor();
    virtual void RS_setMinDistanceFactor(float factor);
    virtual float RS_getMaxDistanceFactor();
    virtual void RS_setMaxDistanceFactor(float factor);
    virtual float RS_getDistanceFactorRise();
    virtual void RS_setDistanceFactorRise(float rate);
    virtual float RS_getDistanceFactorFall();
    virtual void RS_setDistanceFactorFall(float rate);
};

// Follows the land speeder. It goes further away the faster that is.
struct PLAYERcameraFollowLandSpeeder : PLAYERcameraFollow {
    // These four are what RS_getMinDistanceFactor, RS_getMaxDistanceFactor, RS_getDistanceFactorRise and RS_getDistanceFactorFall give.
    float own_min_distance_factor;
    float own_max_distance_factor; // here: the members of PLAYERcamera for them are not used
    float own_distance_factor_rise;
    float own_distance_factor_fall;

    PLAYERcameraFollowLandSpeeder()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    virtual ~PLAYERcameraFollowLandSpeeder() { }
    virtual CAMERA *RS_clone();
    virtual void RS_reset() NAMED(PLAYERcameraFollowLandSpeeder__RS_reset);
    // As for other cameras, but it always calls RS_updateDistanceFactor first.
    virtual void RS_update(float seconds) NAMED(PLAYERcameraFollowLandSpeeder__RS_update);
    virtual void RS_updateDistanceFactor(float frame_time);
    virtual int RS_getDefaultPriority();
    virtual void RS_resetPlayerFlags();
    virtual float RS_getMinDistanceFactor();
    virtual void RS_setMinDistanceFactor(float factor);
    virtual float RS_getMaxDistanceFactor();
    virtual void RS_setMaxDistanceFactor(float factor);
    virtual float RS_getDistanceFactorRise();
    virtual void RS_setDistanceFactorRise(float rate);
    virtual float RS_getDistanceFactorFall();
    virtual void RS_setDistanceFactorFall(float rate);
};

// Follows an AT-ST. It tilts up and down with the player's aim, and comes closer when something is in the way.
struct PLAYERcameraFollowATST : PLAYERcameraFollow {
    int avoids_walls; // 0: something in the way does not bring it closer (PLAYERS_ATST_CAMERA_STAYS)
    Vec3 unk_13ec; // UNUSED: only cleared
    Vec3 tilt_angles; // of its controller's offset, in degrees; only x is used: from -5 to 20

    PLAYERcameraFollowATST()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    virtual ~PLAYERcameraFollowATST(); // switches the two distances for the trees off, that RS_reset sets
    virtual CAMERA *RS_clone();
    virtual void RS_update(float seconds);
    virtual int RS_getDefaultPriority();
    virtual void RS_resetPlayerFlags();
    virtual void RS_reset();
    virtual void RS_setControllerOffset(const Vec3 *offset); // does not take the offset: works out tilt_angles
    virtual void RS_setTargetAngles(const Vec3 *angles); // does not take the angles
};

// The same for an AT-PT.
struct PLAYERcameraFollowATPT : PLAYERcameraFollow {
    Vec3 unk_13e8; // UNUSED: only cleared
    Vec3 tilt_angles; // of its controller's offset, in degrees; only x is used: from -15 to 15
    int avoids_walls; // as for PLAYERcameraFollowATST

    PLAYERcameraFollowATPT()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    virtual ~PLAYERcameraFollowATPT(); // switches the two distances for the trees off, that RS_reset sets
    virtual CAMERA *RS_clone();
    virtual void RS_reset() NAMED(PLAYERcameraFollowATPT__RS_reset);
    virtual void RS_getControllerTransform(Transform *result, int unk_r5);
    virtual void RS_update(float seconds);
    virtual int RS_getDefaultPriority();
    virtual void RS_resetPlayerFlags();
    virtual void RS_setControllerOffset(const Vec3 *offset); // does not take the offset: works out tilt_angles
    virtual void RS_setTargetAngles(const Vec3 *angles); // does not take the angles
};

// Follows a player on foot.
struct PLAYERcameraFollowActor : PLAYERcameraFollow {
    PLAYERcameraFollowActor() NAMED(PLAYERcameraFollowActor__ctor);
    virtual ~PLAYERcameraFollowActor(); // the cameras in the files of the players on foot call it
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraFollowActor__RS_reset); // gives many of its fields their first values
    virtual void RS_getIdealTransform(const Transform *source, Transform *result) NAMED(PLAYERcameraFollowActor__RS_getIdealTransform); // also not behind anything that is in the way there from what it follows
    virtual void RS_getTargetTransform(Transform *result) NAMED(PLAYERcameraFollowActor__RS_getTargetTransform);
    virtual void RS_resetCollisionHandler() NAMED(PLAYERcameraFollowActor__RS_resetCollisionHandler); // makes what finds out where it ends up when it runs into something
    virtual void RS_getControllerTransform(Transform *result, int unk_r5) NAMED(PLAYERcameraFollowActor__RS_getControllerTransform);
    virtual void RS_getOldControllerTransform(Transform *result) NAMED(PLAYERcameraFollowActor__RS_getOldControllerTransform);
};

// Shows a player on foot when he starts: goes around him, until it is almost behind him or he presses A or B.
struct PLAYERcameraFollowActorStart : PLAYERcameraFollowActor {
    PLAYERcameraFollowActorStart() NAMED(PLAYERcameraFollowActorStart__ctor);
    virtual CAMERA *RS_clone() NAMED(PLAYERcameraFollowActorStart__RS_clone);
    virtual int RS_getDefaultPriority() NAMED(PLAYERcameraFollowActorStart__RS_getDefaultPriority);
    virtual void RS_reset() NAMED(PLAYERcameraFollowActorStart__RS_reset);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result) NAMED(PLAYERcameraFollowActorStart__RS_getIdealTransform); // the same, but turned by 135 degrees around the player
    virtual void RS_update(float seconds) NAMED(PLAYERcameraFollowActorStart__RS_update);
    // Goes around its target, if orbits_oncoming_target is set, but doesn't wait for a second like others.
    virtual void RS_orbitOncomingTarget(float seconds, const Transform *transform, const Transform *target, Vec3 *place) NAMED(PLAYERcameraFollowActorStart__RS_orbitOncomingTarget);
    static PLAYERcameraFollowActorStart *RS_create() NAMED(PLAYERcameraFollowActorStart__RS_create); // makes one
};

struct PLAYERcameraFollowDarthVader : PLAYERcameraFollowActor {
    PLAYERcameraFollowDarthVader()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    PLAYERcameraFollowDarthVader(const PLAYERcameraFollowDarthVader &other) : PLAYERcameraFollowActor(other)
    {
        is_ready = 0;
        *this = other;
    }
    void operator=(const PLAYERcameraFollowDarthVader &other) NAMED(__as__28PLAYERcameraFollowDarthVaderRC28PLAYERcameraFollowDarthVader);
    virtual ~PLAYERcameraFollowDarthVader() { }
    virtual CAMERA *RS_clone();
    virtual void RS_reset() NAMED(PLAYERcameraFollowDarthVader__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraFollowDarthVader__RS_update);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result);
    virtual int RS_getDefaultPriority();
};

struct PLAYERcameraFollowLuke : PLAYERcameraFollowActor {
    PLAYERcameraFollowLuke()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    PLAYERcameraFollowLuke(const PLAYERcameraFollowLuke &other) : PLAYERcameraFollowActor(other)
    {
        is_ready = 0;
        *this = other;
    }
    void operator=(const PLAYERcameraFollowLuke &other) NAMED(__as__22PLAYERcameraFollowLukeRC22PLAYERcameraFollowLuke);
    virtual ~PLAYERcameraFollowLuke() { }
    virtual CAMERA *RS_clone();
    virtual void RS_reset() NAMED(PLAYERcameraFollowLuke__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraFollowLuke__RS_update);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result);
    virtual int RS_getDefaultPriority();
};

struct PLAYERcameraFollowTaunTaun : PLAYERcameraFollowActor {
    PLAYERcameraFollowTaunTaun()
    {
        is_ready = 0;
        type = CAMERA_TYPE_PLAYER;
        camera_kind = PLAYER_CAMERA_FOLLOW;
        player_handle = -1;
    }
    PLAYERcameraFollowTaunTaun(const PLAYERcameraFollowTaunTaun &other) : PLAYERcameraFollowActor(other)
    {
        is_ready = 0;
        *this = other;
    }
    void operator=(const PLAYERcameraFollowTaunTaun &other) NAMED(__as__26PLAYERcameraFollowTaunTaunRC26PLAYERcameraFollowTaunTaun);
    virtual ~PLAYERcameraFollowTaunTaun() { }
    virtual CAMERA *RS_clone();
    virtual void RS_reset() NAMED(PLAYERcameraFollowTaunTaun__RS_reset);
    virtual int RS_getDefaultPriority();
};

// Behaves differently in each of the level's zones.
struct PLAYERcameraZone : PLAYERcameraFollow {
    int zone; // the zone that the player is in

    PLAYERcameraZone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraZone__RS_reset);
    virtual void RS_onActivated(CAMERA *previous) NAMED(PLAYERcameraZone__RS_onActivated);
    virtual void RS_getIdealTransform(const Transform *source, Transform *result) NAMED(PLAYERcameraZone__RS_getIdealTransform);
    virtual void RS_onBlendStart(CAMERAblend *blend) NAMED(PLAYERcameraZone__RS_onBlendStart);
    virtual void RS_getTargetTransform(Transform *result) NAMED(PLAYERcameraZone__RS_getTargetTransform);
    virtual void RS_resetCollisionHandler() NAMED(PLAYERcameraZone__RS_resetCollisionHandler); // makes what finds out where it ends up when it runs into something
    // It also goes around its target, until that is between it and its first point.
    virtual void RS_followTarget(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way) NAMED(PLAYERcameraZone__RS_followTarget);
    virtual int RS_getZone();
    virtual void RS_setZone(int new_zone);
    static PLAYERcameraZone *RS_create() NAMED(PLAYERcameraZone__RS_create); // makes one
    virtual CAMERA *RS_clone();
    virtual void RS_resetPlayerFlags();
    virtual void RS_onDeactivated(CAMERA *next);
};

// The camera of a zone around an AT-AT (CAMERAzoneObjectSphere), for a player on foot.
struct PLAYERcameraATAT : PLAYERcameraZone {
    // The two places at the AT-AT that its controller goes between: from the first to the second as the player gets from the height of the one to that of
    // the other.
    TAGpoint low_controller_point;
    TAGpoint high_controller_point;

    PLAYERcameraATAT() NAMED(PLAYERcameraATAT__ctor);
    virtual CAMERA *RS_clone();
    virtual int RS_getDefaultPriority();
    virtual void RS_reset() NAMED(PLAYERcameraATAT__RS_reset);
    virtual void RS_update(float seconds) NAMED(PLAYERcameraATAT__RS_update);
    virtual ~PLAYERcameraATAT();
    virtual void RS_resetPlayerFlags();
    static PLAYERcameraATAT *RS_create() NAMED(PLAYERcameraATAT__RS_create); // makes one
};

#endif

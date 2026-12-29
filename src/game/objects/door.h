#ifndef DOOR_H
#define DOOR_H

// Doors (OBJdoor) and what only one kind of them does.

#include "level_data/level_data.h"
#include "objects/object.h"
#include "portals/portals.h"

// What belongs to one kind of door.
struct DOORspecfic {
    OBJdoor *door;
    int unk_4;
    float openness; // as the model shows it; -1 at first

    DOORspecfic(OBJdoor *new_door)
    {
        door = new_door;
        openness = -1.0f;
    }
    virtual const NodeNames *RS_getParts(); // the parts of the model that move
    virtual int RS_setOpenness(float new_openness); // moves them
    virtual void RS_init();
    virtual void RS_update(float seconds);
    virtual int RS_handleMessage(Message *message); // the door gets a message
    virtual void RS_playMoving(int is_on); // starts or stops the sound of a door that moves
    virtual void RS_playLocked(); // the sound of one that is locked
};

// Where players can open or close a door.
struct DoorBox {
    Vec3 center; // seen from the door
    Vec3 half_size;
};

// Shows the players the hint to open or close a door while they stand next to it.
struct DOORswitchZone {
    OBJdoor *switch_door;
    Matrix34 to_box[2]; // from the world to the middle of the box, for both sides of the door
    unsigned char has_two_sides;
    unsigned char is_on;
    unsigned char players_near; // one bit for each player who has the hint now
    DoorBox box;

    DOORswitchZone(OBJdoor *door) NAMED(DOORswitchZone__ctor);
    int RS_isNear(int player) const { return players_near >> player & 1; }
};

// The doors of the Death Star.
struct DOORds1Standard : DOORspecfic, DOORswitchZone {
    DOORds1Standard(OBJdoor *new_door) : DOORspecfic(new_door), DOORswitchZone(new_door) {}
    virtual void RS_init();
    virtual void RS_update(float seconds);
    virtual void RS_playMoving(int is_on);
    virtual void RS_playLocked();
};

struct DOORds1Cell : DOORspecfic, DOORswitchZone {
    DOORds1Cell(OBJdoor *new_door) : DOORspecfic(new_door), DOORswitchZone(new_door) {}
    virtual void RS_init();
    virtual void RS_update(float seconds);
    virtual void RS_playMoving(int is_on);
    virtual void RS_playLocked();
};

struct DOORyavinAudienceChamber : DOORspecfic, DOORswitchZone {
    DOORyavinAudienceChamber(OBJdoor *new_door) : DOORspecfic(new_door), DOORswitchZone(new_door) {}
    virtual void RS_init();
    virtual void RS_update(float seconds);
    virtual void RS_playMoving(int is_on);
    virtual void RS_playLocked();
};

struct DOORtatooineHomestead : DOORspecfic, DOORswitchZone {
    DOORtatooineHomestead(OBJdoor *new_door) : DOORspecfic(new_door), DOORswitchZone(new_door) {}
    virtual void RS_init();
    virtual void RS_update(float seconds);
};

struct DOORds1Elevator : DOORspecfic {
    DOORds1Elevator(OBJdoor *new_door) : DOORspecfic(new_door) {}
    virtual void RS_init();
    virtual void RS_playMoving(int is_on);
    virtual void RS_playLocked();
};

struct DOORyavinAudienceChamber2 : DOORspecfic {
    DOORyavinAudienceChamber2(OBJdoor *new_door) : DOORspecfic(new_door) {}
    virtual void RS_init();
};

struct DOORtatooineHomestead2 : DOORspecfic {
    DOORtatooineHomestead2(OBJdoor *new_door) : DOORspecfic(new_door) {}
    virtual void RS_init();
};

struct DOORendorInterior : DOORspecfic {
    DOORendorInterior(OBJdoor *new_door) : DOORspecfic(new_door) {}
    virtual const NodeNames *RS_getParts();
};

// A door that only opens for a while when an ion weapon hits it.
struct DOORfondorStation : DOORspecfic {
    float ion_time_left; // in seconds
    int ion_sparks_handle; // its OBJfxIonSparks in that time, or -1

    DOORfondorStation(OBJdoor *new_door) : DOORspecfic(new_door) {}
    virtual void RS_init();
    virtual void RS_update(float seconds);
    virtual int RS_handleMessage(Message *message);
};

// The result of RS_doorMakeSpecific.
struct DoorKindResult {
    DOORspecfic *specific; // action 0
    int unk_4; // action 1: 0 or 1 for each kind
};

extern "C" {

extern const DoorBox ds1_door_switch_box; // of DOORds1Standard
extern const DoorBox cell_door_switch_box; // of DOORds1Cell
extern const DoorBox yavin_door_switch_box; // of DOORyavinAudienceChamber
extern const DoorBox homestead_door_switch_box; // of DOORtatooineHomestead

// Sets a door up. model_name decides which kind it is.
// Makes the special part of a door (action 0), or gives a number about its kind (1). Returns 0 for other actions.
int RS_doorMakeSpecific(const char *model_name, int action, OBJdoor *door, DoorKindResult *result);
int RS_doorFindPlayerInside(OBJdoor *door); // the number of a player who stands in it, or -1
// Finds the opening between two rooms that the door is in and puts it there, on the ground that is not farther below than distance.
// keeps_angle 0: a door that leans is set upright.
// Returns 0 if there is none.
int RS_doorPutInPortal(OBJdoor *door, int keeps_angle, float distance);
void RS_doorSwitchInit(DOORswitchZone &door_switch, const DoorBox *box, int has_two_sides); // switches it on
void RS_doorSwitchUpdate(DOORswitchZone &door_switch); // looks for players who are near, in each frame

}

// What OBJdoor::RS_open does.
inline int RS_doorOpen(OBJdoor *door)
{
    if (door->is_locked || !door->specific) {
        if (door->specific)
            door->specific->RS_playLocked();
        return 0;
    }
    if (door->state != DOOR_OPENING && door->state != DOOR_OPEN) {
        RS_portalSetClosed(door->portal, 0);
        door->state = DOOR_OPENING;
        door->specific->RS_playMoving(1);
    }
    return 1;
}

// What OBJdoor::RS_close does.
inline int RS_doorClose(OBJdoor *door)
{
    if (door->is_locked || !door->specific) {
        if (door->specific)
            door->specific->RS_playLocked();
        return 0;
    }
    if (door->state != DOOR_CLOSED && door->state != DOOR_CLOSING) {
        door->state = DOOR_CLOSING;
        door->specific->RS_playMoving(1);
    }
    return 1;
}

// What OBJdoor::RS_free does.
inline void RS_doorRelease(OBJdoor *door)
{
    if (door->specific && (door->state == DOOR_CLOSING || door->state == DOOR_OPENING))
        door->specific->RS_playMoving(0);
    if (door->specific) {
        delete door->specific;
        door->specific = 0;
    }
    if (door->model_handle) {
        RS_modelInstanceRemove(door->model_handle);
        door->model_handle = 0;
    }
}

inline int RS_doorIsLocked(const OBJdoor *door) { return door->is_locked ? 1 : 0; }

#endif

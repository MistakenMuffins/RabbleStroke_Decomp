#ifndef PDL_MANAGER_H
#define PDL_MANAGER_H

// PDLManager: all particle systems of the game, the order in which they are drawn, and how many there may be. Its members are all
// static.

#include "effects/effect.h"
#include "weapons/laser.h"
#include "graphics/view.h"

// A slot is taken, but its system has not been made yet.
#define PDL_SLOT_RESERVED ((PDLSystem *)1)

enum {
    PDL_INVALID_ID = -1,
    PDL_MAX_DRAW_TYPES = 40,
    PDL_ALL_VIEWS = 255 // in PDLSystem::view_mask and seen_views, which have a bit for each view
};

// A system's id is the number of its slot, and in the upper 16 bits how often that slot has been used.
struct PDLManagerSlot {
    PDLSystem *system; // 0: the slot is free
    u16 slot_usage;
};

// Each system has two nodes: one in the list of priorities and one in the list for drawing.
struct PDLManagerNode {
    PDLManagerNode *previous;
    PDLManagerNode *next;
    int system_id; // -1: the system is gone, and the node will be freed
    union {
        PDLSystem *system;
        PDLManagerNode *draw_node; // in the list of priorities, once the system is gone
    };
    int order; // the priority or the draw type
};

struct PDLManagerVars {
    PDLManagerNode *free_nodes; // a ring; 0: there are none left
    PDLManagerNode *node_pool;
    PDLManagerNode *node_priority_list; // the lowest priority first
    PDLManagerNode *node_draw_list; // the highest draw type first
    int node_count;
    unsigned char is_type_hidden[PDL_MAX_DRAW_TYPES]; // for each draw type; nothing hides any
};

struct PDLLimit {
    int value;
    int is_enabled;
};

struct PDLTimeLimit {
    float value;
    int is_enabled;
};

// What the level allows.
struct PDLManagerParams {
    PDLLimit unused_limit; // set from EffectSettings, but RS_copy leaves it out and nothing reads it
    PDLLimit instances; // how many systems there may be: the number of slots
    PDLTimeLimit milliseconds; // no new systems while an update takes longer
    PDLLimit kilobytes; // nor while the particles need more
    PDLLimit unk_20; // copied, but never set or used

    PDLManagerParams() NAMED(PDLManagerParams__ctor);
    ~PDLManagerParams();
    void RS_copy(const PDLManagerParams *other) NAMED(PDLManagerParams__RS_copy); // copies the limits
    void RS_setInstances(int instances) NAMED(PDLManagerParams__RS_setInstances);
    void RS_setKilobytes(int kilobytes) NAMED(PDLManagerParams__RS_setKilobytes);
    void RS_setMilliseconds(float milliseconds) NAMED(PDLManagerParams__RS_setMilliseconds);
};

extern "C" {

extern PDLManagerSlot *pdl_slots; // one for each system that there may be
extern int pdl_slot_count; // how many slots there are
extern int pdl_system_count; // how many systems there are; nothing reads it
extern int pdl_particle_memory; // how much memory their particles need, in bytes
extern float pdl_update_milliseconds; // how long the last update took, in milliseconds
extern int pdl_is_off; // nothing moves and nothing is drawn; only ever set to 0
extern int pdl_free_memory; // how much memory is free, in bytes; looked up every fourth frame, 0x20000 at first; nothing reads it
extern unsigned char pdl_view_count; // how many views there are
extern unsigned char pdl_last_view_mask; // the view_mask of the system that was drawn last
extern int pdl_fog_is_pushed; // 1 while the fog of a system is in use

// The part of the frame's memory that the display lists of a view come from. With several views each gets PDL_CHUNK_SIZE at a time.
struct PDLViewMemory {
    u8 *start; // of the chunks that lie one behind the other; 0: there is none
    u8 *next; // the next list begins here
    unsigned int free_size; // behind next
    int size; // of all these chunks
};

enum { PDL_CHUNK_SIZE = 0x2000 };

extern PDLViewMemory pdl_view_memory[PDL_MAX_VIEWS];
extern View *pdl_views[4]; // the views themselves; there are only two
extern float pdl_seconds; // how much time the update is for; nothing reads it
extern int pdl_view_number; // the view that is drawn now
extern FrameMemoryMark pdl_memory_mark; // where the display lists of this frame begin in the frame's memory: they stay until the last view has drawn them
extern int pdl_create_override_count; // above 0: new systems are allowed over the limits as well
extern PDLManagerParams pdl_limits;
extern PDLManagerVars pdl_manager_vars;

PDLManagerParams *RS_assignPDLManagerParams(PDLManagerParams *params, const PDLManagerParams *other) NAMED(__as__16PDLManagerParamsRC16PDLManagerParams); // RS_copy, but not onto itself
void RS_pdlSetUnusedLimit(PDLManagerParams *params, int value); // sets unused_limit

int RS_pdlIsGenericSparks(PDLSystem *system); // whether it is one of sparks (FXPDLSparks), for PDLManager::RS_deleteIf; 0 is allowed
void RS_pdlInitViews(); // finds the views again when a level starts

}

// The system with this id, or 0 if it is over.
inline PDLSystem *RS_pdlGetById(int id)
{
    if (id != PDL_INVALID_ID) {
        int slot = id & 0xffff;

        return pdl_slots[slot].slot_usage == (u32)id >> 16 && pdl_slots[slot].system ? pdl_slots[slot].system : 0;
    }
    return 0;
}

// Removes a system: at once if it may be, else as soon as its particles are gone. Returns whether it was removed at once.
inline int RS_pdlRemove(int id)
{
    if (id != PDL_INVALID_ID) {
        int slot = id & 0xffff;

        if (pdl_slots[slot].slot_usage == (u32)id >> 16 && pdl_slots[slot].system && pdl_slots[slot].system->RS_stop()) {
            delete pdl_slots[slot].system;
            return 1;
        }
    }
    return 0;
}

// Sets the position of a matrix, which stands at the end of each row.
inline void RS_setRowEnds(Matrix34 matrix, const Vec3 &position)
{
    float *row_0 = matrix[0];

    row_0[3] = position.u.values[0];

    float *row_1 = matrix[1];

    row_1[3] = position.u.values[1];

    float *row_2 = matrix[2];

    row_2[3] = position.u.values[2];
}

// Makes a new system and enters it, if there is room. Returns its id, or -1.
template <class T>
inline int RS_pdlCreate(int priority, int draw_type, int max_particles)
{
    int id = PDLManager::RS_reserveSlot(priority);

    if (id != PDL_INVALID_ID) {
        T *system = new T(max_particles);

        if (system->RS_allocateParticles() && system->RS_isComplete()) {
            PDLManager::RS_add(id, system, priority, draw_type);
            system->id = id;
        } else {
            system->id = id;
            delete system;
            id = PDL_INVALID_ID;
        }
    }
    return id;
}

#endif

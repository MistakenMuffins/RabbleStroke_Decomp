#include "arcade/arcade.h"
#include "globals.h"
#include "objects/object_table.h"
#include "console.h"
#include "particles/pdl_manager.h"

// What a level allows for particles, no limit used yet.
PDLManagerParams pdl_limits;

// Draws all particle systems in one view, those with the highest draw type first. Systems of the same type share their material: only the
// first one that is really drawn sets it. pass: 1 draws the systems with PDLSYS_FOR_TARGET_COMPUTER, just before
// the picture for the targeting computer is copied, and only while there is one; 0 draws all others. is_only_mark: draws nothing, only takes away the mark that RS_update has set in the frame's memory.
void PDLManager::RS_draw(int pass, int is_only_mark)
{
    if (!is_only_mark) {
        RS_freeNodes();
        PDLSystem *previous = 0;
        pdl_last_view_mask = 0;
        int last_type = -1;
        int is_first;
        for (PDLManagerNode *node = pdl_manager_vars.node_draw_list; node; node = node->next) {
            if (last_type != node->order) {
                is_first = 1;
                last_type = node->order;
            }
            PDLSystem *system = node->system;
            int is_hidden = pdl_manager_vars.is_type_hidden[node->order] || pdl_is_off || system->is_hidden;
            system->RS_draw(&is_first, previous, pass, is_hidden);
            if (!is_first)
                previous = node->system;
        }
        if (previous) {
            previous->RS_postDraw();
            if (pdl_fog_is_pushed) {
                RS_viewportPopFog(current_view->viewport);
                pdl_fog_is_pushed--;
            }
        }
        if (main_renderer->RS_isLastView() && pass != 1)
            RS_frameMemoryRemoveMark(frame_memory, &pdl_memory_mark);
    } else {
        RS_frameMemoryRemoveMark(frame_memory, &pdl_memory_mark);
    }
}

// Whether a system may be removed at once for a new one.
static inline int RS_pdlIsReplaceable(int id)
{
    if (id != PDL_INVALID_ID && pdl_slots[id & 0xffff].slot_usage == (u32)id >> 16 && pdl_slots[id & 0xffff].system) {
        PDLSystem *system = pdl_slots[id & 0xffff].system;

        if (system->RS_isProtected())
            return 0;
        if (system->RS_canBeDeleted())
            return 1;
    }
    return 0;
}

// Makes room for a new particle system: removes the one with the lowest priority that may be deleted at once. Returns whether there was one.
int PDLManager::RS_makeRoom()
{
    PDLManagerNode *node = pdl_manager_vars.node_priority_list;
    PDLManagerNode *next = node->next; // BUG: read before the test for an empty list

    while (node) {
        if (RS_pdlIsReplaceable(node->system_id)) {
            RS_pdlRemove(node->system_id);
            RS_freeNodes();
            return 1;
        }
        node = next;
        if (node)
            next = node->next;
    }
    return 0;
}

// Starts the manager of the particle systems: allocates the slots, and four times as many nodes, of which it makes a ring.
void PDLManager::RS_init(const PDLManagerParams *params)
{
    int i;

    RS_assignPDLManagerParams(&pdl_limits, params);
    pdl_slot_count = params->instances.value;
    pdl_update_milliseconds = 0.0f;
    pdl_free_memory = 0x20000;
    pdl_system_count = 0;
    pdl_particle_memory = 0;
    pdl_create_override_count = 0;
    pdl_slots = (PDLManagerSlot *)RS_memAlloc(pdl_slot_count * sizeof(PDLManagerSlot), 0);
    for (i = 0; i < pdl_slot_count; i++) {
        pdl_slots[i].system = 0;
        pdl_slots[i].slot_usage = 0;
    }

    RS_memClear(&pdl_manager_vars, sizeof(PDLManagerVars));
    pdl_is_off = 0;
    pdl_manager_vars.node_count = params->instances.value * 4;
    pdl_manager_vars.free_nodes = pdl_manager_vars.node_pool = new PDLManagerNode[pdl_manager_vars.node_count];
    pdl_manager_vars.node_priority_list = 0;
    pdl_manager_vars.node_draw_list = 0;
    for (i = 0; i < pdl_manager_vars.node_count; i++) {
        pdl_manager_vars.node_pool[i].next = &pdl_manager_vars.node_pool[i + 1];
        pdl_manager_vars.node_pool[i].previous = &pdl_manager_vars.node_pool[i - 1];
    }
    pdl_manager_vars.node_pool[i - 1].next = pdl_manager_vars.node_pool;
    pdl_manager_vars.node_pool[0].previous = &pdl_manager_vars.node_pool[i - 1];

    pdl_view_count = RS_viewGetCount();
    for (i = 0; i < pdl_view_count; i++) {
        pdl_view_memory[i].free_size = 0;
        pdl_view_memory[i].size = 0;
        pdl_view_memory[i].start = 0;
        pdl_view_memory[i].next = 0;
    }
    RS_pdlInitViews();
}

// Updates all particle systems, and deletes those that are over. A second round updates the new ones, also those that others have made meanwhile in front of the
// place in the list that the first round had reached. A new system that the first round has updated too gets two updates in its first frame.
void PDLManager::RS_update(float seconds)
{
    if (!(current_game->frame & 3))
        pdl_free_memory = RS_memGetFreePhysical();

    u32 time = OSGetTick();

    pdl_seconds = seconds;
    for (unsigned int i = 0; i < pdl_view_count; i++) {
        pdl_view_memory[i].start = 0;
        pdl_view_memory[i].free_size = 0;
    }
    RS_frameMemorySetMark(frame_memory, &pdl_memory_mark);

    if (!pdl_is_off) {
        PDLManagerNode *node;

        for (node = pdl_manager_vars.node_draw_list; node; node = node->next) {
            if (node->system_id != PDL_INVALID_ID && !pdl_manager_vars.is_type_hidden[node->order]) {
                PDLSystem *system = node->system;
                system->RS_setPackedFormats();
                system->RS_startUpdate(seconds);

                bool is_over = system->RS_update(seconds);

                system->RS_endUpdate();
                is_over |= (system->flags & PDLSYS_IS_OVER) != 0;
                if (is_over)
                    delete system;
            }
        }
        for (node = pdl_manager_vars.node_draw_list; node; node = node->next) {
            if (node->system_id != PDL_INVALID_ID && !pdl_manager_vars.is_type_hidden[node->order]) {
                PDLSystem *system = node->system;

                if (system->flags & PDLSYS_NEVER_UPDATED) {
                    system->RS_setPackedFormats();
                    system->RS_startUpdate(seconds);

                    bool is_over = system->RS_update(seconds);

                    system->RS_endUpdate();
                    system->flags &= ~PDLSYS_NEVER_UPDATED;
                    is_over |= (system->flags & PDLSYS_IS_OVER) != 0;
                    if (is_over)
                        delete system;
                }
            }
        }
    }
    RS_freeNodes();
    time = OSGetTick() - time;
    pdl_update_milliseconds = (float)time / (float)(OS_TIMER_CLOCK / 1000);
}

// Reserves a slot for a new particle system and returns its id, or -1. If there are no nodes left, or the systems need too much memory or time, one of them has to
// go for it. If none may go, there is only a slot while pdl_create_override_count allows more and there are nodes.
int PDLManager::RS_reserveSlot(int)
{
    last_effect_handle = PDL_INVALID_ID;

    int is_full;
    if (!pdl_manager_vars.free_nodes || (pdl_limits.kilobytes.is_enabled && pdl_particle_memory >= pdl_limits.kilobytes.value * 1024))
        is_full = 1;
    else
        is_full = pdl_limits.milliseconds.is_enabled && pdl_update_milliseconds >= pdl_limits.milliseconds.value;
    if (is_full && !RS_makeRoom() && (!pdl_manager_vars.free_nodes || !pdl_create_override_count))
        return PDL_INVALID_ID;

    for (int slot = 0; slot < pdl_slot_count; slot++) {
        if (!pdl_slots[slot].system) {
            pdl_slots[slot].slot_usage++;
            pdl_slots[slot].system = PDL_SLOT_RESERVED;
            return pdl_slots[slot].slot_usage << 16 | slot;
        }
    }
    return PDL_INVALID_ID;
}

// Enters a new particle system: gives it two nodes and puts one into the list of priorities, where the lowest one is the first to go,
// and the other into the list for drawing, where the highest draw type comes first.
void PDLManager::RS_add(int id, PDLSystem *system, int priority, int draw_type)
{
    last_effect_handle = id;
    pdl_slots[id & 0xffff].system = system;
    pdl_particle_memory += system->particle_size * system->particle_room;
    pdl_system_count++;

    // The free nodes are a ring: take two of them out.
    // BUG: a pair that PDLManager::RS_freeNodes freed while there were no free nodes is not a ring. Then previous and next are 0 here, and this writes
    // through both.
    PDLManagerNode *priority_node = pdl_manager_vars.free_nodes;
    PDLManagerNode *draw_node = priority_node->next;
    if (draw_node->next != priority_node) {
        pdl_manager_vars.free_nodes = draw_node->next;
        priority_node->previous->next = draw_node->next;
        draw_node->next->previous = priority_node->previous;
    } else {
        pdl_manager_vars.free_nodes = 0;
    }
    priority_node->order = priority;
    draw_node->order = draw_type;
    draw_node->system_id = id;
    priority_node->system_id = id;
    draw_node->system = system;
    priority_node->system = system;

    if (!pdl_manager_vars.node_priority_list) {
        priority_node->next = 0;
        priority_node->previous = 0;
        pdl_manager_vars.node_priority_list = priority_node;
    } else {
        PDLManagerNode *after = pdl_manager_vars.node_priority_list;
        PDLManagerNode *before = 0;
        while (after && priority >= after->order) {
            before = after;
            after = after->next;
        }
        if (!before) {
            priority_node->next = pdl_manager_vars.node_priority_list;
            priority_node->previous = 0;
            pdl_manager_vars.node_priority_list->previous = priority_node;
            pdl_manager_vars.node_priority_list = priority_node;
        } else if (!after) {
            before->next = priority_node;
            priority_node->next = 0;
            priority_node->previous = before;
        } else {
            priority_node->previous = before;
            priority_node->next = after;
            after->previous = priority_node;
            before->next = priority_node;
        }
    }

    if (!pdl_manager_vars.node_draw_list) {
        draw_node->next = 0;
        draw_node->previous = 0;
        pdl_manager_vars.node_draw_list = draw_node;
    } else {
        PDLManagerNode *after = pdl_manager_vars.node_draw_list;
        PDLManagerNode *before = 0;
        while (after && draw_type < after->order) {
            before = after;
            after = after->next;
        }
        if (!before) {
            draw_node->next = pdl_manager_vars.node_draw_list;
            draw_node->previous = 0;
            pdl_manager_vars.node_draw_list->previous = draw_node;
            pdl_manager_vars.node_draw_list = draw_node;
        } else if (!after) {
            before->next = draw_node;
            draw_node->next = 0;
            draw_node->previous = before;
        } else {
            draw_node->previous = before;
            draw_node->next = after;
            after->previous = draw_node;
            before->next = draw_node;
        }
    }

    system->priority_node = priority_node;
    system->draw_node = draw_node;
    system->current_priority = priority;
    system->priority = priority;
    system->draw_type = draw_type;
}

// Takes the nodes of all particle systems that are gone out of both lists and puts them back into the ring of the free ones. If there are no free
// nodes left, they do not become a ring (see the bug below).
void PDLManager::RS_freeNodes()
{
    PDLManagerNode *node = pdl_manager_vars.node_priority_list;

    while (node) {
        if (node->system_id == PDL_INVALID_ID) {
            PDLManagerNode *priority_node = node;
            PDLManagerNode *draw_node = node->draw_node;
            node = node->next;

            // Out of the list of priorities.
            if (!priority_node->previous)
                pdl_manager_vars.node_priority_list = priority_node->next;
            else
                priority_node->previous->next = priority_node->next;
            if (priority_node->next)
                priority_node->next->previous = priority_node->previous;
            else if (priority_node->previous)
                priority_node->previous->next = 0;

            // Out of the list for drawing.
            if (!draw_node->previous)
                pdl_manager_vars.node_draw_list = draw_node->next;
            else
                draw_node->previous->next = draw_node->next;
            if (draw_node->next)
                draw_node->next->previous = draw_node->previous;
            else if (draw_node->previous)
                draw_node->previous->next = 0;

            // Both into the ring, before its first node.
            priority_node->next = draw_node;
            draw_node->previous = priority_node;
            if (!pdl_manager_vars.free_nodes) {
                // BUG: the two nodes should become a ring of their own, but both of its ends are set to 0. The next pair that is freed writes
                // through free_nodes->previous, which is 0 then, and PDLManager::RS_add writes through both ends when it takes this pair. It
                // probably never happens in the game: there are nodes for twice as many systems as there may be (PDLManager::RS_init).
                pdl_manager_vars.free_nodes = priority_node;
                draw_node->next = 0;
                priority_node->previous = 0;
            } else {
                pdl_manager_vars.free_nodes->previous->next = priority_node;
                priority_node->previous = pdl_manager_vars.free_nodes->previous;
                pdl_manager_vars.free_nodes->previous = draw_node;
                draw_node->next = pdl_manager_vars.free_nodes;
            }
        } else {
            node = node->next;
        }
    }
}

// Gives a particle system its new priority, and moves its node in the list of priorities to where it belongs now.
void PDLManager::RS_updatePriority(PDLSystem *system)
{
    PDLManagerNode *node = system->priority_node;
    PDLManagerNode *other;

    node->order = system->current_priority;
    if (node->previous && node->order <= node->previous->order) {
        // Towards the start of the list.
        node->previous->next = node->next;
        if (node->next)
            node->next->previous = node->previous;

        other = node->previous;
        while (other && node->order <= other->order)
            other = other->previous;
        if (!other) {
            node->previous = 0;
            node->next = pdl_manager_vars.node_priority_list;
            pdl_manager_vars.node_priority_list = node;
            if (node->next)
                node->next->previous = node;
        } else {
            node->next = other->next;
            node->previous = other;
            other->next->previous = node;
            other->next = node;
        }
    } else if (node->next && node->order > node->next->order) {
        // Towards its end.
        node->next->previous = node->previous;
        if (node->previous)
            node->previous->next = node->next;
        if (pdl_manager_vars.node_priority_list == node)
            pdl_manager_vars.node_priority_list = node->next;

        PDLManagerNode *before = node->next;
        other = before;
        while (other && node->order > other->order) {
            before = other;
            other = other->next;
        }
        if (!other) {
            node->previous = before;
            node->next = 0;
            before->next = node;
        } else {
            node->next = before->next;
            node->previous = before;
            before->next->previous = node;
            before->next = node;
        }
    }
}

// Constructor of the limits: none of them is in use yet.
PDLManagerParams::PDLManagerParams()
{
    unk_20.is_enabled = 0;
    unused_limit.is_enabled = 0;
    kilobytes.is_enabled = 0;
    milliseconds.is_enabled = 0;
    instances.is_enabled = 0;
}

// Removes a particle system: at once if it may be, else as soon as its particles are gone. Returns whether it was removed at once.
int PDLManager::RS_remove(int effect)
{
    return RS_pdlRemove(effect);
}

// Deletes all particle systems for which a function does not return 0.
void PDLManager::RS_deleteIf(int (*should_delete)(PDLSystem *system))
{
    for (int i = 0; i < pdl_slot_count; i++) {
        if (pdl_slots[i].system && should_delete(pdl_slots[i].system))
            delete pdl_slots[i].system;
    }
}

// Tells all particle systems that an object is gone, and deletes those that move with it.
void PDLManager::RS_deleteAttached(int handle)
{
    if (RS_handleToObject(handle)) {
        for (int i = 0; i < pdl_slot_count; i++) {
            PDLSystem *system = pdl_slots[i].system;
            if (system) {
                system->RS_onObjectRemoved(handle);
                if (system->owner == handle)
                    delete system;
            }
        }
    }
}

// Lets the particle systems that move with an object make no new particles.
void PDLManager::RS_stopAttached(int handle)
{
    if (RS_handleToObject(handle)) {
        for (int i = 0; i < pdl_slot_count; i++) {
            PDLSystem *system = pdl_slots[i].system;
            if (system && system->owner == handle)
                system->RS_stopEmitting();
        }
    }
}

// Allows new particle systems over the limits, or no longer. It counts, so each call with 1 needs one with 0.
void PDLManager::RS_setCreateOverride(int is_allowed)
{
    if (is_allowed)
        pdl_create_override_count++;
    else
        pdl_create_override_count--;
}

// Finds a particle system by its id.
PDLSystem *PDLManager::RS_getPtrById(int effect)
{
    return RS_pdlGetById(effect);
}

// Deletes all particle systems and frees the manager's memory.
void PDLManager::RS_free()
{
    for (int i = 0; i < pdl_slot_count; i++) {
        if (pdl_slots[i].system)
            delete pdl_slots[i].system;
    }
    RS_memFree(pdl_slots);
    delete[] pdl_manager_vars.node_pool;
}

// Takes a particle system out of the manager and frees its slot. Its two nodes stay in their lists until PDLManager::RS_freeNodes frees them.
void PDLManager::RS_takeOut(int id)
{
    if (id != PDL_INVALID_ID) {
        int slot = id & 0xffff;

        if (pdl_slots[slot].slot_usage == (u32)id >> 16) {
            PDLSystem *system = pdl_slots[slot].system;
            if (system && system != PDL_SLOT_RESERVED) {
                pdl_particle_memory -= system->particle_size * system->particle_room;
                pdl_system_count--;

                PDLManagerNode *draw_node = system->draw_node;
                PDLManagerNode *priority_node = system->priority_node;
                draw_node->system_id = PDL_INVALID_ID;
                priority_node->draw_node = draw_node;
                priority_node->system_id = PDL_INVALID_ID;
                system->id = PDL_INVALID_ID;
                pdl_slots[slot].system = 0;
            } else {
                pdl_slots[slot].system = 0;
            }
        }
    }
}

// Destructor of the limits, which have nothing to clean up.
PDLManagerParams::~PDLManagerParams()
{
}

// Copies the limits, but not onto themselves.
PDLManagerParams *RS_assignPDLManagerParams(PDLManagerParams *params, const PDLManagerParams *other)
{
    if (params != other)
        params->RS_copy(other);
    return params;
}

// Copies the limits.
// BUG: unused_limit is not copied. RS_fxInit sets it from the settings of the level, but the manager only has this copy, so it has no effect.
void PDLManagerParams::RS_copy(const PDLManagerParams *other)
{
    instances = other->instances;
    milliseconds = other->milliseconds;
    kilobytes = other->kilobytes;
    unk_20 = other->unk_20;
}

// Sets how many particle systems there may be.
void PDLManagerParams::RS_setInstances(int instances)
{
    this->instances.value = instances;
    this->instances.is_enabled = 1;
}

// Sets how much memory the particles may need until there are no new systems.
void PDLManagerParams::RS_setKilobytes(int kilobytes)
{
    this->kilobytes.value = kilobytes;
    this->kilobytes.is_enabled = 1;
}

// Sets how long the update of all particle systems may take until there are no new ones.
void PDLManagerParams::RS_setMilliseconds(float milliseconds)
{
    this->milliseconds.value = milliseconds;
    this->milliseconds.is_enabled = 1;
}

// Sets a limit that the manager never uses.
void RS_pdlSetUnusedLimit(PDLManagerParams *params, int value)
{
    params->unused_limit.value = value;
    params->unused_limit.is_enabled = 1;
}

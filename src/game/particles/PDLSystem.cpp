// The class PDLSystem.

class type_info;
#pragma implementation "PDLSystem"

#include "arcade/arcade.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "console.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/effect_visibility.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "player/player.h"
#include "portals/portals.h"
#include "system/memory_heap.h"
#include "weapons/laser.h"

// How the locked cache is used here: while one half is worked on, the other one is copied from or to main memory.
struct ParticleCache {
    u8 particles[2][0x1000]; // 32 of them each
    u8 commands[2][0x1000]; // of a display list: what these 32 need in one view
};

#define PARTICLE_CACHE ((ParticleCache *)LOCKED_CACHE)

// How the particles are drawn in a view.
struct ParticleDraw {
    int is_drawn;
    int step; // 2: only every second one, 4: every fourth
    int size; // of so many particles
};

// The part of the memory that the last particle lies in. The graphics chip reads the particles, so what has changed must leave the
// processor's cache: it is flushed when the next particle begins further on.
struct ParticleFlush {
    unsigned int start; // 0: nothing yet
    unsigned int end;

    ParticleFlush() : start(0) {}
    ~ParticleFlush()
    {
        if (start)
            DCFlushRangeNoSync((void *)start, end - start + 31);
    }
};

// Whether any view sees one of the rooms that a sphere is in. In a level without rooms, or without a sphere, it returns 1.
int RS_sphereIsInSeenRoom(const Sphere *sphere)
{
    Portals *portals = current_portals;

    if (portals && sphere && portals->is_enabled) {
        int is_seen;
        RoomList rooms;

        RS_portalLocationInit(&rooms);
        RS_portalLocationFindRooms(portals, &rooms, &sphere->center, sphere->radius < 0.001f ? 0.001f : sphere->radius);
        is_seen = 0;
        if (rooms.count == 0) {
            for (int view = RS_viewGetCount() - 1; view >= 0; view--) {
                if (current_portals->data->views_outside >> view & 1) {
                    is_seen = 1;
                    break;
                }
            }
        } else {
            if (!rooms.is_incomplete) {
                for (unsigned int i = 0; i < rooms.count && !is_seen; i++) {
                    for (int view = RS_viewGetCount() - 1; view >= 0; view--) {
                        if (RS_isRoomVisible(rooms.rooms[i], view)) {
                            is_seen = 1;
                            break;
                        }
                    }
                }
            } else {
                is_seen = 1;
            }
        }
        return is_seen;
    }
    return 1;
}

// Constructor of all particle systems. The memory for the particles is only allocated later, by RS_allocateParticles.
PDLSystem::PDLSystem(int new_particle_size, int new_max_particles)
{
    flags = PDLSYS_NEVER_UPDATED;
    particle_size = new_particle_size;
    particle_step = new_particle_size;
    block_step = new_particle_size * 32;
    max_particles = new_max_particles;
    particle_room = (new_max_particles + 31) & ~31;
    fog = 0;
    particle_count = 0;
    view_mask = PDL_ALL_VIEWS;
    id = -1;
    particles = 0;
    used_particles = 0;
    drawn_particles = 0;
    parent = 0;
    child = 0;
    RS_transformReset(&transform);
    last_position.RS_clear();
    emit_count = 0;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    emit_rest = 0.0f;
    new_life_time_random = 0.0f;
    bounds.radius = 0.0f;
    data = 0;
    lod = 0;
    own_data = 0;
    new_life_time = 1.0f;
    growth_scale = 0.0f;
    bounds_growth = -1.0f;
    seen_views = PDL_ALL_VIEWS;
    owner = -1;
    is_hidden = 0;
    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        views[i].display_list_sizes[0] = 0;
        views[i].display_list_count = 0;
    }
    RS_portalLocationInit(&rooms);
}

// In which views one of the rooms that a particle system is in is seen, one bit for each view. In a level without rooms all bits are set.
int PDLSystem::RS_getViewsOfRooms() const
{
    if (!(flags & PDLSYS_IGNORES_ROOMS) && current_portals && current_portals->is_enabled) {
        unsigned char views = 0;
        int count = RS_viewGetCount();

        for (int view = 0; view < count; view++) {
            if (rooms.count == 0) {
                if (current_portals->data->views_outside >> view & 1)
                    views |= 1 << view;
            } else if (!rooms.is_incomplete) {
                for (unsigned int i = 0; i < rooms.count; i++) {
                    if (RS_isRoomVisible(rooms.rooms[i], view))
                        views |= 1 << view;
                }
            } else {
                views |= 1 << view;
            }
        }
        return views;
    }
    return PDL_ALL_VIEWS;
}

// In which views a sphere is seen, one bit for each; all of them without a sphere.
inline int RS_getViewsOfSphere(const Sphere *sphere)
{
    if (sphere) {
        unsigned char views = 0;
        int count = RS_viewGetCount();

        for (int view = 0; view < count; view++) {
            if (RS_isSphereInView(*sphere, RS_viewGet(view)->camera->planes))
                views |= 1 << view;
        }
        return views;
    }
    return PDL_ALL_VIEWS;
}

// In which views a system is seen.
inline int RS_getSeenViews(PDLSystem *system)
{
    return RS_getViewsOfSphere(system->RS_getBounds()) & system->RS_getViewsOfRooms();
}

// Gets memory for a display list of this frame, or 0. With one view each list gets a piece of the frame's memory of its own. With several views the lists of
// a view are put together in chunks of PDL_CHUNK_SIZE.
inline u8 *RS_allocateDisplayList(PDLViewMemory *memory, unsigned int size)
{
    unsigned int frame;
    u8 *list;

    if (memory->free_size >= size) {
        list = memory->next;
        memory->free_size -= size;
        memory->next = list + size;
    } else if (RS_viewGetCount() == 1) {
        list = memory->start = (u8 *)RS_frameMemoryAlloc(frame_memory, size, &frame);
        if (list) {
            memory->size = size;
            memory->next = list + size;
        } else {
            memory->size = 0;
        }
        memory->free_size = 0;
    } else {
        if (size > PDL_CHUNK_SIZE)
            return 0;

        list = (u8 *)RS_frameMemoryAlloc(frame_memory, PDL_CHUNK_SIZE, &frame);
        if (list) {
            if (!memory->start || memory->start + memory->size != list) {
                memory->start = list;
                memory->next = list + size;
                memory->free_size = PDL_CHUNK_SIZE - size;
                memory->size = PDL_CHUNK_SIZE;
            } else { // it lies right behind the last one
                list = memory->next;
                memory->size += PDL_CHUNK_SIZE;
                memory->free_size = PDL_CHUNK_SIZE - (size - memory->free_size);
                memory->next = list + size;
            }
        } else {
            memory->start = 0;
            memory->free_size = 0;
            memory->size = 0;
        }
    }
    return list;
}

// Lets time pass for a particle system: moves it, makes new particles on the way from its last place to the present one, and moves the old ones. Those that stay
// are also drawn at once, into display lists for each view, unless PDLSYS_DRAWS_EACH is set. This happens in the locked cache, where 32 particles are moved
// while the next 32 are loaded. Returns whether the system is over.
bool PDLSystem::RS_update(float seconds)
{
    if (!particle_count && flags & PDLSYS_IS_STOPPING)
        return true;
    if (flags & PDLSYS_IS_OVER)
        return true;
    if (is_hidden) {
        flags |= PDLSYS_WAS_HIDDEN;
        return false;
    }

    u8 *particle; // one of system->particles, later the first one of 32

    if (this->particle_size) {
        Vec3 movement;
        Vec3 last_position = transform.position;
        Vec3 way;

        if (!RS_updateTransform(seconds))
            return true;
        RS_afterMove(seconds);

        if (!(flags & PDLSYS_MOVED_FROM_OUTSIDE))
            movement.RS_setDifference(last_position, transform.position);
        else
            movement.RS_setDifference(this->last_position, transform.position);
        this->last_position = transform.position;
        if (flags & PDLSYS_WAS_HIDDEN) {
            // BUG: should be &=, this sets all other flags. PDLSYS_IS_OVER is one of them, so PDLManager::RS_update deletes the system after this.
            flags |= ~PDLSYS_WAS_HIDDEN;
            movement.RS_clear();
        }

        emit_rest += (emit_rate + RS_randFloatMax(emit_rate_random)) * seconds;
        emit_rate -= emit_rate_decrease * seconds;
        if (emit_rate < 0.0f)
            emit_rate = 0.0f;
        emit_rate_decrease -= emit_rate_decrease_decrease * seconds;
        if (emit_rate_decrease < 0.0f)
            emit_rate_decrease = 0.0f;

        if (!emit_count) {
            if (!particle_count && !(flags & PDLSYS_STAYS_WHEN_EMPTY) && (!child || !child->particle_count))
                return true;
            emit_rest = 0.0f;
        }
        if (emit_rest > 1.0f) {
            unsigned int count = fn_8003E69C(emit_rest);
            float part = 1.0f / count;

            Mtx43ToMtxScaled(&transform, matrix);

            float done = part; // how much of the way, and of the time, the next one has behind it

            for (unsigned int i = 0; i < count && emit_count; i++) {
                if (emit_count > 0)
                    emit_count--;

                unsigned short index = particle_index = RS_bitsTakeFirstFree(used_particles);

                if (particle_index == 0xffff) {
                    // No room: those that should have come now are left out, but they count.
                    if (emit_count > 0) {
                        emit_count -= count - i;
                        if (emit_count <= 0)
                            emit_count = 0;
                    }
                    break;
                }

                particle = &particles[this->particle_size * particle_index];
                float age = seconds * done;
                int is_over = 0;

                new_particle_age = age;
                way.RS_setScaled(movement, done);
                position.RS_setSum(transform.position, way);
                RS_setRowEnds(matrix, position);
                life_time = new_life_time + RS_randFloatMax(new_life_time_random);
                RS_emit(particle);
                particle_count++;
                if (age > 0.0f && !RS_updateParticle(particle, age)) {
                    particle_index = index;
                    RS_removeParticle();
                    is_over = 1;
                }
                if (!is_over)
                    DCFlushRangeNoSync(particle, this->particle_size);
                done += part;
            }
            emit_rest = RS_floatFraction(emit_rest);
        }
    }

    u8 *list_ends[PDL_MAX_VIEWS];
    for (unsigned int view = 0; view < RS_viewGetCount(); view++) {
        views[view].display_list_sizes[0] = 0;
        views[view].display_list_count = 0;
        list_ends[view] = 0;
    }

    if (particle_count) {
        ParticleDraw draws[PDL_MAX_VIEWS];
        unsigned char seen_views = RS_getSeenViews(this);

        for (unsigned int view = 0; view < RS_viewGetCount(); view++) {
            if (flags & PDLSYS_HAS_VIEW_UPDATE)
                RS_updateView(view);
            unsigned int bit = 1 << view;

            draws[view].is_drawn = seen_views & bit && view_mask >> view & 1;
            if (draws[view].is_drawn) {
                if (!lod) {
                    draws[view].step = 1;
                    draws[view].size = particle_step;
                } else {
                    float distance = RS_vec3DistanceSquared(&transform.position, &RS_viewGet(view)->camera->draw_position); // its square

                    if (distance < lod->distances[0] * lod->distances[0]) {
                        draws[view].step = 1;
                        draws[view].size = particle_step;
                    } else if (distance < lod->distances[1] * lod->distances[1]) {
                        draws[view].step = 2;
                        draws[view].size = particle_step << 1;
                    } else if (distance < lod->distances[2] * lod->distances[2]) {
                        draws[view].step = 4;
                        draws[view].size = particle_step << 2;
                    } else {
                        draws[view].is_drawn = 0;
                    }
                }
            }
        }

        PDLBits *drawn_particles = this->drawn_particles ? this->drawn_particles : used_particles;

        particle = particles;

        for (unsigned int word = 0; word < (unsigned int)particle_room / 32; word++) {
            if (used_particles->RS_getWord(word)) {
                int half = 0;
                int commands_half = 0;
                unsigned int updated_count = 0;

                LCQueueWait(0);
                fn_8001FFE8();
                LCLoadBlocks(PARTICLE_CACHE->particles[0], particle, particle_step & CACHE_COPY_BLOCKS - 1);
                LCQueueWait(0);

                do {
                    LCQueueWait(13); // the last copies may still go on in the background

                    unsigned int next_word = word + 1;
                    u8 *next_block = particle + block_step;

                    // The next 32 that have any particles are loaded into the other half.
                    for (; next_word < (unsigned int)particle_room / 32; next_word++, next_block += block_step) {
                        if (used_particles->RS_getWord(next_word)) {
                            LCLoadBlocks(half ? PARTICLE_CACHE->particles[0] : PARTICLE_CACHE->particles[1], next_block,
                                particle_step & CACHE_COPY_BLOCKS - 1);
                            break;
                        }
                    }

                    unsigned int used = used_particles->RS_getWord(word);
                    int has_particles = 0;
                    unsigned int mask;
                    int bit;

                    if (!parent) {
                        u8 *cached = half ? PARTICLE_CACHE->particles[1] : PARTICLE_CACHE->particles[0];

                        for (mask = 0x80000000, bit = 0; mask; mask >>= 1) {
                            if (used & mask) {
                                int index = word * 32 + bit;

                                particle_index = index;
                                if (!RS_updateParticle(cached, seconds)) {
                                    particle_index = index;
                                    RS_removeParticle();
                                } else {
                                    updated_count++;
                                    has_particles = 1;
                                }
                            }
                            bit++;
                            cached += particle_step;
                        }
                    } else { // the parent moves the particles
                        for (mask = 0x80000000; mask; mask >>= 1) {
                            if (used & mask)
                                updated_count++;
                        }
                        has_particles = 1;
                    }

                    if (has_particles && !(flags & PDLSYS_DRAWS_EACH) && !current_game->is_cutscene_preroll) {
                        used = drawn_particles->RS_getWord(word);
                        for (pdl_view_number = 0; (unsigned int)pdl_view_number < RS_viewGetCount(); pdl_view_number++) {
                            unsigned int size = 0;
                            u8 *cursor = commands_half ? PARTICLE_CACHE->commands[1] : PARTICLE_CACHE->commands[0];

                            if (draws[pdl_view_number].is_drawn) {
                                int step = draws[pdl_view_number].step;
                                int particle_size = draws[pdl_view_number].size;
                                u8 *cached = half ? PARTICLE_CACHE->particles[1] : PARTICLE_CACHE->particles[0];

                                for (mask = 0x80000000; mask; mask >>= step) {
                                    if (used & mask) {
                                        u8 *start = cursor;

                                        RS_drawParticle(cached, &cursor);
                                        size += cursor - start;
                                    }
                                    cached += particle_size;
                                }
                            }
                            if (!parent && pdl_view_number == 0)
                                LCStoreBlocks(particle, half ? PARTICLE_CACHE->particles[1] : PARTICLE_CACHE->particles[0],
                                              particle_step & CACHE_COPY_BLOCKS - 1);
                            LCQueueWait(0);

                            if (size) {
                                unsigned int full_size = size + 31 & ~31; // filled up with zeros, which are no commands

                                if (full_size > size) {
                                    for (unsigned int i = 0; i < full_size - size; i++)
                                        cursor[i] = 0;
                                }

                                u8 *list = RS_allocateDisplayList(&pdl_view_memory[pdl_view_number], full_size);

                                if (list) {
                                    LCStoreBlocks(list, commands_half ? PARTICLE_CACHE->commands[1] : PARTICLE_CACHE->commands[0],
                                        full_size / CACHE_BLOCK_SIZE & CACHE_COPY_BLOCKS - 1);
                                    if (list != list_ends[pdl_view_number]) {
                                        if (views[pdl_view_number].display_list_count < 32) {
                                            unsigned char number = views[pdl_view_number].display_list_count++;

                                            views[pdl_view_number].display_lists[number] = list;
                                            views[pdl_view_number].display_list_sizes[number] = full_size;
                                        }
                                    } else { // it lies right behind the last one: both are one list
                                        views[pdl_view_number].display_list_sizes[views[pdl_view_number].display_list_count - 1] += full_size;
                                    }
                                    list_ends[pdl_view_number] = list + full_size;
                                }
                            }
                            commands_half ^= 1;
                        }
                    } else if (!parent) {
                        LCStoreBlocks(particle, half ? PARTICLE_CACHE->particles[1] : PARTICLE_CACHE->particles[0],
                                      particle_step & CACHE_COPY_BLOCKS - 1);
                        LCQueueWait(0);
                    }

                    half ^= 1;
                    word = next_word;
                    particle = next_block;
                } while (updated_count < (unsigned int)particle_count);

                LCQueueWait(0);
                fn_8001FFE8();
                break;
            }
            particle += block_step;
        }
    }

    RS_updateBounds();

    this->seen_views = RS_getSeenViews(this);
    // In each frame that no view sees it, it gets less important. It has its own priority again when one does.
    if (!this->seen_views) {
        if (current_priority && !(flags & PDLSYS_HAS_PRIORITY)) {
            current_priority--;
            PDLManager::RS_updatePriority(this);
        }
    } else if (current_priority != priority) {
        current_priority = priority;
        PDLManager::RS_updatePriority(this);
    }
    return false;
}

// Runs a new particle system ahead by some seconds, in steps, so that it has its particles from the first frame on.
void PDLSystem::RS_preRoll(float seconds, float step)
{
    if (is_hidden) {
        flags |= PDLSYS_WAS_HIDDEN;
        return;
    }
    if (!particle_count && flags & PDLSYS_IS_STOPPING)
        return;
    if (flags & PDLSYS_IS_OVER)
        return;
    if (!particle_size)
        return;

    RS_setPackedFormats();

    u8 *particle; // one of system->particles

    while (seconds > 0.0f) {
        Vec3 movement;
        Vec3 last_position = transform.position;
        Vec3 way;

        RS_startUpdate(step);
        if (!RS_updateTransform(step))
            return;
        RS_afterMove(step);

        if (!(flags & PDLSYS_MOVED_FROM_OUTSIDE))
            movement.RS_setDifference(last_position, transform.position);
        else
            movement.RS_setDifference(this->last_position, transform.position);
        this->last_position = transform.position;
        if (flags & PDLSYS_WAS_HIDDEN) {
            flags |= ~PDLSYS_WAS_HIDDEN; // BUG: should be &=, as in RS_update. The system is deleted at its next update.
            movement.RS_clear();
        }

        emit_rest += (emit_rate + RS_randFloatMax(emit_rate_random)) * step;
        emit_rate -= emit_rate_decrease * step;
        if (emit_rate < 0.0f)
            emit_rate = 0.0f;
        emit_rate_decrease -= emit_rate_decrease_decrease * step;
        if (emit_rate_decrease < 0.0f)
            emit_rate_decrease = 0.0f;

        if (!emit_count) {
            if (!particle_count && (!child || !child->particle_count))
                return;
            emit_rest = 0.0f;
        }
        if (emit_rest > 1.0f) {
            unsigned int count = fn_8003E69C(emit_rest);
            float part = 1.0f / count;

            Mtx43ToMtxScaled(&transform, matrix);

            float done = part;

            for (unsigned int i = 0; i < count && emit_count; i++) {
                if (emit_count > 0)
                    emit_count--;

                unsigned short index = particle_index = RS_bitsTakeFirstFree(used_particles);

                if (particle_index == 0xffff) {
                    if (emit_count > 0) {
                        emit_count -= count - i;
                        if (emit_count <= 0)
                            emit_count = 0;
                    }
                    break;
                }

                particle = &particles[particle_size * particle_index];
                float age = step * done;

                new_particle_age = age;
                way.RS_setScaled(movement, done);
                position.RS_setSum(transform.position, way);
                RS_setRowEnds(matrix, position);
                life_time = new_life_time + RS_randFloatMax(new_life_time_random);
                RS_emit(particle);
                particle_count++;
                if (age > 0.0f && !RS_updateParticle(particle, age)) {
                    particle_index = index;
                    RS_removeParticle();
                }
                done += part;
            }
            emit_rest = RS_floatFraction(emit_rest);
        }

        unsigned int view;

        for (view = 0; view < RS_viewGetCount(); view++) {
            views[view].display_list_sizes[0] = 0;
            views[view].display_list_count = 0;
        }
        if (particle_count) {
            unsigned int updated_count = 0;

            for (view = 0; view < RS_viewGetCount(); view++) {
                if (flags & PDLSYS_HAS_VIEW_UPDATE)
                    RS_updateView(view);
            }

            unsigned char *block = particles;

            ParticleFlush flush;

            for (unsigned int word = 0; word < (unsigned int)particle_room / 32; word++) {
                unsigned int used = used_particles->RS_getWord(word);

                if (used) {
                    particle = block;
                    int bit = 0;

                    for (unsigned int mask = 0x80000000; mask; mask >>= 1) {
                        if (used & mask) {
                            int index;

                            index = word << 5;
                            index += bit;
                            particle_index = index;

                            int size = particle_size;
                            unsigned int start = (unsigned int)particle & ~31;

                            if (flush.start && start > flush.start) {
                                unsigned int length = flush.end - flush.start;

                                DCFlushRangeNoSync((void *)flush.start, start > flush.end ? length + 31 : length - 31);
                            }
                            flush.start = start;
                            flush.end = (unsigned int)particle + size & ~31;
                            if (!RS_updateParticle(particle, step)) {
                                index = word << 5;
                                index += bit;
                                particle_index = index;
                                RS_removeParticle();
                            } else {
                                updated_count++;
                            }
                            if (updated_count >= (unsigned int)particle_count) {
                                goto updated; // all of them are done.
                            }
                        }
                        bit++;
                        particle += particle_step;
                    }
                }
                block += block_step;
            }
        }
updated:
        seconds -= step;
    }
    RS_updateBounds();
    RS_endUpdate();
}

// Sets everything up for a system, unless the one before it was of the same type and for the same views.
inline void RS_pdlBeginDraw(PDLSystem *system, int *is_first, PDLSystem *previous)
{
    if (*is_first || pdl_last_view_mask != system->view_mask) {
        if (previous) {
            previous->RS_postDraw();
            if (pdl_fog_is_pushed) {
                RS_viewportPopFog(current_view->viewport);
                pdl_fog_is_pushed--;
            }
        }
        system->RS_preDraw();
        if (system->fog) {
            RS_viewportPushFog(current_view->viewport, system->fog->type, system->fog->start, system->fog->end, &system->fog->color);
            pdl_fog_is_pushed++;
        }
        pdl_last_view_mask = system->view_mask;
        *is_first = 0;
    }
    if (system->flags & PDLSYS_HAS_DRAW_UPDATE)
        system->RS_preDrawUpdate();
}

// Draws a particle system in the view that is drawn now, if that sees it. In the first view it is found out which views do. Its particles
// are either in display lists, or each of them is drawn, with only a part of them for a system that is far away. is_first: no system of its draw type
// has been drawn yet, so it has to set the material; it becomes 0 then. previous: the system that was drawn last, or 0. pass: see PDLManager::RS_draw.
void PDLSystem::RS_draw(int *is_first, PDLSystem *previous, int pass, int is_hidden)
{
    pdl_view_number = current_view_number;
    if (is_hidden)
        flags |= PDLSYS_WAS_HIDDEN;

    if (pdl_view_number == 0) {
        seen_views = RS_getSeenViews(this);
    }
    if ((seen_views >> pdl_view_number & 1) == 0)
        return;

    switch (pass) {
    case 0:
        if (flags & PDLSYS_FOR_TARGET_COMPUTER)
            return;
        break;
    case 1:
        if (!(flags & PDLSYS_FOR_TARGET_COMPUTER))
            return;
        break;
    }

    if (!(flags & PDLSYS_DRAWS_EACH)) {
        if (!this->views[pdl_view_number].display_list_sizes[0])
            return;
        RS_pdlBeginDraw(this, is_first, previous);
        if (!is_hidden) {
            for (unsigned char i = 0; i < this->views[pdl_view_number].display_list_count; i++)
                GXCallDisplayList(this->views[pdl_view_number].display_lists[i], this->views[pdl_view_number].display_list_sizes[i]);
        }
    } else {
        if (!particle_count)
            return;
        PDLBits *used_particles = drawn_particles;
        if (!used_particles)
            used_particles = this->used_particles;
        RS_pdlBeginDraw(this, is_first, previous);
        if (!is_hidden) {
            int step;
            int step_size;
            if (!lod) {
                step = 1;
                step_size = particle_step;
            } else {
                float distance = RS_vec3DistanceSquared(&transform.position, &current_view->camera->draw_position);
                if (distance < lod->distances[0] * lod->distances[0]) {
                    step = 1;
                    step_size = particle_step;
                } else if (distance < lod->distances[1] * lod->distances[1]) {
                    step = 2;
                    step_size = particle_step << 1;
                } else if (distance < lod->distances[2] * lod->distances[2]) {
                    step = 4;
                    step_size = particle_step << 2;
                } else {
                    return;
                }
            }

            unsigned char *particles = this->particles;
            unsigned int drawn_count = 0;
            for (unsigned int i = 0; i < particle_room / 32u; i++) {
                unsigned int word = used_particles->RS_getWord(i);
                if (word) {
                    unsigned char *particle = particles;
                    for (unsigned int bit = 0x80000000; bit; bit >>= step) {
                        if (word & bit) {
                            drawn_count++;
                            RS_drawParticle(particle, 0);
                            if (drawn_count >= particle_count)
                                return;
                        }
                        particle += step_size;
                    }
                }
                particles += block_step;
            }
        }
    }
}

// Fixes a particle system to an object, or to a part of its model. Where it is and where it points can be given: with place both, else
// position only; without place points_up says whether it points to where the top of the object is. in_world: these are in the world, not in the
// object's own axes. Returns 0 if the object or its model is gone.
int PDLSystem::RS_attachToPart(int owner_handle, int part, int points_up, const Transform *place, const Vec3 *position, int in_world)
{
    WObject *owner = RS_handleResolve(owner_handle);

    if (owner && (part == -1 || (owner->model_handle && !RS_modelInstanceIsMini(owner->model_handle)))) {
        Matrix34 matrix;
        Matrix34 to_owner;

        this->owner = owner_handle;
        owner_part = part;
        flags |= PDLSYS_IS_ATTACHED;
        owner_model = owner->model_handle;
        if (in_world) {
            Mtx43ToMtxScaled(&owner->transform, matrix);
            RS_mtxInverseNoScale(to_owner, matrix);
        }

        owner_position.RS_clear();
        if (position) {
            if (in_world)
                PSMTXMultVec(&owner_position, to_owner, position);
            else
                owner_position = *position;
        }

        if (place) {
            owner_axis_a = place->rotation[1];
            owner_axis_b = place->rotation[2];
            if (in_world) {
                Vec3 place_position;
                fn_8003E9F8(&place_position, &owner_axis_a, &owner_axis_b, to_owner, &place->position, &owner_axis_a,
                    &owner_axis_b);
                owner_position.RS_add(place_position);
            } else {
                owner_position.RS_add(place->position);
            }
        } else if (!points_up) {
            owner_axis_a.RS_set(0.0f, 1.0f, 0.0f);
            owner_axis_b.RS_set(0.0f, 0.0f, 1.0f);
        } else {
            owner_axis_a.RS_set(0.0f, 0.0f, 1.0f);
            owner_axis_b.RS_set(0.0f, 1.0f, 0.0f);
        }

        RS_updateTransform(0.0f);
        RS_afterMove(0.0f);
        return 1;
    }
    return 0;
}

// Moves a particle system for one frame: with its owner or a part of its model, or by its own velocity. If the owner is gone or his player
// is dead, the system decides itself whether it goes on without him. Returns 0 if it is over.
int PDLSystem::RS_updateTransform(float seconds)
{
    if (flags & PDLSYS_IS_ATTACHED) {
        int is_owner_gone = 0;
        R3Object *owner = RS_handleToObject(this->owner);

        if (!owner) {
            is_owner_gone = 1;
        } else {
            int index = RS_objOwnerPlayerIndex(owner);
            if (index >= 0) {
                PLAYER *player = player_manager->RS_getPlayer(index);
                if (player && RS_playerStateGet(&player->player_state) != PLAYER_PLAYS && RS_playerStateGet(&player->player_state) != PLAYER_FALLS)
                    is_owner_gone = 1;
            }
        }

        if (!is_owner_gone) {
            if (owner_part != -1 && owner->model_handle != owner_model && !RS_onOwnerModelChanged()) {
                flags |= PDLSYS_IS_OVER;
                return 0;
            }
            Matrix34 matrix;
            const Transform *transform = &owner->transform;
            Mtx43ToMtxScaled(transform, matrix);
            if (owner_part != -1)
                RS_modelInstanceGetPartMatrix(matrix, owner->model_handle, matrix, owner_part);
            fn_8003E9F8(&this->transform.position, &this->transform.rotation[1], &this->transform.rotation[2], matrix,
                &owner_position, &owner_axis_a, &owner_axis_b);
            RS_vec3Cross(&this->transform.rotation[0], &this->transform.rotation[1], &this->transform.rotation[2]);
            this->transform.velocity = transform->velocity;
            this->transform.speed = transform->speed;
            return 1;
        }
        if (!RS_onOwnerGone()) {
            flags |= PDLSYS_IS_OVER;
            return 0;
        }
        flags &= ~PDLSYS_IS_ATTACHED;
        return 1;
    }
    if (!(flags & (PDLSYS_MOVED_FROM_OUTSIDE | PDLSYS_MOVES_ITSELF))) {
        this->transform.position.RS_addScaled(this->transform.velocity, seconds);
        return 1;
    }
    if (flags & PDLSYS_MOVES_ITSELF)
        RS_moveEmitter(seconds);
    return 1;
}

// Works out how much room the particles of a system take: the sphere from its data, in the world. It gets larger the faster the owner is,
// probably because the particles are left behind. In a level that is put together from rooms, also finds those that it is in.
void PDLSystem::RS_updateBounds()
{
    const Sphere *sphere = RS_getDataBounds(&growth_scale);

    if (sphere) {
        Matrix34 matrix;
        Mtx43ToMtxScaled(&this->transform, matrix);
        PSMTXMultVec(&bounds.center, matrix, &sphere->center);
        bounds.radius = sphere->radius;

        R3Object *owner = RS_handleToObject(this->owner);
        if (owner) {
            const Transform *transform = &owner->transform;
            // The result is not used.
            fn_8003E6EC(RS_vec3Length(&transform->velocity), transform->speed, 0.1f);
            bounds_growth = transform->speed + 1.0f;
            bounds.radius *= bounds_growth * growth_scale;
        } else if (bounds_growth >= 0.0f) {
            bounds.radius *= bounds_growth * growth_scale;
        }

        if (current_portals)
            RS_findRooms(&bounds);
    }
}

// RS_pdlCreate asks this right after it has made an effect, and deletes one that says 0. The functions from here on are what an effect without its own version
// does: mostly nothing.
int PDLSystem::RS_isComplete()
{
    return 1;
}

void PDLSystem::RS_emit(void *particle)
{
}

void PDLSystem::RS_setPackedFormats()
{
}

void PDLSystem::RS_startUpdate(float seconds)
{
}

void PDLSystem::RS_afterMove(float seconds)
{
}

void PDLSystem::RS_moveEmitter(float seconds)
{
}

void PDLSystem::RS_endUpdate()
{
}

void PDLSystem::RS_preDraw()
{
}

void PDLSystem::RS_preDrawUpdate()
{
}

void PDLSystem::RS_updateView(int view)
{
}

void PDLSystem::RS_postDraw()
{
}

// Whether any view sees a sphere, and the nearest camera is within range of it, unless range is 0; the others may be farther away. A sphere
// without a size counts as seen at any distance. In a level with rooms a view has to see one of the sphere's rooms as well.
int RS_visibleWithinRange(const Sphere *sphere, float range)
{
    int is_visible = 0;

    if (sphere) {
        if (sphere->radius > 0.0f) {
            int count = RS_viewGetCount();

            for (int i = 0; i < count; i++) {
                if (RS_isSphereInView(*sphere, RS_viewGet(i)->camera->planes)) {
                    is_visible = 1;
                    if (range > 0.0f)
                        is_visible = RS_camerasGetNearestZoomedDistanceSquared(&sphere->center) <= range * range;
                    break;
                }
            }
        } else {
            is_visible = 1;
        }
        if (is_visible)
            is_visible = RS_sphereIsInSeenRoom(sphere);
    }
    return is_visible;
}

// Whether the bounds of an effect can be seen.
//
// max_distance: from the camera, or 0 if it doesn't matter. bsphere can be 0.
int RS_fxBoundsAreSeen(const Transform *transform, const BSphere *bsphere, float max_distance)
{
    if (!bsphere)
        return 0;

    Sphere sphere;
    Matrix34 matrix;

    PSMTXMultVec(&sphere.center, *Mtx43ToMtxScaled(transform, matrix), &bsphere->RS_getSphere().center);
    sphere.radius = bsphere->RS_getSphere().radius;
    return RS_isSeen(sphere, max_distance);
}

// Whether an effect at this position can be seen. bounds: around the position; 0 if there are none, then it can't. range: from the camera, or 0 if it doesn't
// matter.
int RS_fxBoundsAreSeenAt(const Vec3 *position, const BSphere *bounds, float range)
{
    if (!bounds)
        return 0;

    Sphere sphere;

    sphere.center.RS_setSum(*position, bounds->RS_getSphere().center);
    sphere.radius = bounds->RS_getSphere().radius;
    return RS_isSeen(sphere, range);
}

// Finds the views for the particle effects, and forgets what the last level left.
void RS_pdlInitViews()
{
    for (unsigned int i = 0; i < RS_viewGetCount(); i++)
        pdl_views[i] = RS_viewGet(i);
    pdl_last_view_mask = 0;
    pdl_seconds = 0.0f;
    pdl_fog_is_pushed = 0;
}

// Allocates the particles of an effect, unless they have no size, and the bits that say which of them are used. Returns whether there was room.
int PDLSystem::RS_allocateParticles()
{
    if (particle_size) {
        particles = (unsigned char *)RS_memAlloc(particle_size * particle_room, MEMORY_FLAG_QUIET | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_PHYSICAL);
        if (!particles)
            return 0;
    }
    used_particles = new PDLBits(max_particles);
    return 1;
}

// Destructor of a particle effect: frees its particles and the two lists of bits that go with them.
PDLSystem::~PDLSystem()
{
    if (own_data)
        RS_memFree(own_data);
    if (particle_size) {
        if (particles)
            RS_memFree(particles);
    }
    delete used_particles;
    delete drawn_particles;
}

// Removes all particles of an effect, and those of its child.
void PDLSystem::RS_removeAllParticles()
{
    particle_count = 0;
    used_particles->RS_clearAll();
    if (child) {
        drawn_particles->RS_clearAll();
        child->used_particles->RS_clearAll();
        child->particle_count = 0;
    }
}

// An object is gone. Most effects have nothing to do then.
void PDLSystem::RS_onObjectRemoved(int handle)
{
}

// Lets an effect make no new particles.
void PDLSystem::RS_stopEmitting()
{
    emit_count = 0;
}

// Gives an effect settings that were allocated for it alone: its destructor frees them.
void PDLSystem::RS_setOwnData(const void *data)
{
    own_data = (void *)data;
}

// Gives an effect a child, which draws the same particles. drawn_particles then has a bit for each of them, too.
void PDLSystem::RS_setChild(PDLSystem *child)
{
    child->parent = this;
    this->child = child;
    child->particles = particles;
    child->particle_step = particle_step;
    child->block_step = block_step;
    drawn_particles = new PDLBits(particle_room);
}

// Finds the rooms that an effect is in from a sphere around it, or none if it is 0, in a level that is put together from rooms.
void PDLSystem::RS_updateRooms(const Sphere *sphere)
{
    if (current_portals)
        RS_findRooms(sphere);
}

// Calls a function for each particle of an effect. particle_index is its number then.
void PDLSystem::RS_forEachParticle(void (*function)(void *particle))
{
    if (particle_count && !parent) {
        int old_index = particle_index;
        unsigned char *block = particles; // of 32 particles

        for (unsigned int i = 0; i < (unsigned int)particle_room >> 5; i++) {
            u32 used = used_particles->RS_getWord(i);

            if (used) {
                unsigned char *particle = block;
                u32 bit = 0x80000000;

                for (int number = 0; bit; bit >>= 1, number++) {
                    if (used & bit) {
                        particle_index = i * 32 + number;
                        function(particle);
                    }
                    particle += particle_step;
                }
            }
            block += block_step;
        }
        particle_index = old_index;
    }
}

// Takes an effect out of the manager.
void PDLSystem::RS_leaveManager()
{
    PDLManager::RS_takeOut(id);
}

// Moves an effect to a place. If it moved with an object, it doesn't any more.
void PDLSystem::RS_setTransform(const Transform *place)
{
    transform = *place;
    transform.scale = 1.0f;
    last_position = transform.position;
    flags &= ~PDLSYS_IS_ATTACHED;
}

// Moves an effect to a place, where it stands still. If it moved with an object, it doesn't any more.
void PDLSystem::RS_setPlace(const Transform *place)
{
    transform = *place;
    transform.velocity.RS_clear();
    transform.speed = 0.0f;
    transform.scale = 1.0f;
    last_position = transform.position;
    flags &= ~PDLSYS_IS_ATTACHED;
}

// Lets an effect move with an object from now on, from where it is: works out where that is, seen from the object.
void PDLSystem::RS_attachToObject(int object_handle)
{
    WObject *object = RS_handleResolve(object_handle);

    if (object) {
        Matrix34 matrix;
        Matrix34 inverse;

        owner = object_handle;
        owner_part = -1;
        flags |= PDLSYS_IS_ATTACHED;
        owner_model = object->model_handle;
        Mtx43ToMtxScaled(&object->transform, matrix);
        RS_mtxInverseNoScale(inverse, matrix);
        fn_8003E9F8(&owner_position, &owner_axis_a, &owner_axis_b, inverse, &transform.position,
            &transform.rotation[1], &transform.rotation[2]);
        RS_updateTransform(0.0f);
        RS_afterMove(0.0f);
    }
}

// Sets the data of the effect with this handle, if it is not over.
void RS_pdlSetData(int effect, const void *data)
{
    PDLSystem *system = PDLManager::RS_getPtrById(effect);

    if (system)
        system->data = (PDLData *)data;
}

// Whether an effect can be deleted at once. If not, it makes no new particles from now on, and is over as soon as the last one is gone.
int PDLSystem::RS_stop()
{
    if (flags & PDLSYS_CAN_BE_DELETED)
        return 1;
    if (flags & PDLSYS_IS_STOPPING)
        return 0;
    flags |= PDLSYS_IS_STOPPING;
    emit_rate = emit_rate_random = 0.0f;
    return 0;
}

// Says whether something else moves an effect. RS_updateTransform then takes the way since its last position as its movement, and its velocity does not move
// it.
void PDLSystem::RS_setMovedFromOutside(int is_moved_from_outside)
{
    if (is_moved_from_outside)
        flags |= PDLSYS_MOVED_FROM_OUTSIDE;
    else
        flags &= ~PDLSYS_MOVED_FROM_OUTSIDE;
}

// Says whether an effect moves itself, with its own version of RS_moveEmitter.
void PDLSystem::RS_setMovesItself(int moves_itself)
{
    if (moves_itself)
        flags |= PDLSYS_MOVES_ITSELF;
    else
        flags &= ~PDLSYS_MOVES_ITSELF;
}

// Whether an effect stays when the object that it belongs to is gone: usually not.
int PDLSystem::RS_onOwnerGone()
{
    return 0;
}

// Whether an effect stays when the object that it belongs to has changed its model: usually not.
int PDLSystem::RS_onOwnerModelChanged()
{
    return 0;
}

// The bounds of an effect, or 0 while their radius is 0.
const Sphere *PDLSystem::RS_getBounds()
{
    if (bounds.radius == 0.0f)
        return 0;
    return &bounds;
}

// The bounds that the data of an effect has, and how much they grow. PDLSystem itself has none.
const Sphere *PDLSystem::RS_getDataBounds(float *growth_scale)
{
    *growth_scale = 0.0f;
    return 0;
}

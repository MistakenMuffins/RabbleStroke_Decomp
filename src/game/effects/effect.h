#ifndef EFFECT_H
#define EFFECT_H

// A field that is named like a field of an FXPARAM_ struct is a copy of it, made by the effect's init function.

#include "math/angle.h"
#include "effects/effect_params.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "shading/texture_priority.h"
#include "shading/tev.h"

// Where a new particle starts, how fast it goes and so on: ranges for random numbers.
struct PDLDomain {
    int needs_update;

    PDLDomain() : needs_update(1) {}
    virtual ~PDLDomain() {}
};

struct PDLDomainValue : PDLDomain {
    float low;
    float high;

    PDLDomainValue() {}

    float RS_getRandom() const { return RS_randRange(low, high); }

    void RS_set(float new_low, float new_high)
    {
        low = new_low;
        high = new_high;
    }
};

// A ring. Only the constructor and the function for a random point use its fields.
struct PDLDomainDisc : PDLDomain {
    Vec3 center;
    Vec3 normal;
    float radius_max;
    float radius_min;
    Vec3 axis_a; // two axes in the plane of the disc
    Vec3 axis_b;

    PDLDomainDisc() NAMED(PDLDomainDisc__ctor);
    void RS_updateAxes() NAMED(PDLDomainDisc__RS_updateAxes); // works out the two axes of a ring
    // These set the limits of new particles: the smallest one first.
    void RS_setRadius(float radius_min, float radius_max) NAMED(PDLDomainDisc__RS_setRadius);
    void RS_getRandomPoint(Vec3 *result) NAMED(PDLDomainDisc__RS_getRandomPoint);
};

struct PDLDomainSphere : PDLDomain {
};

struct PDLDomainCylinder : PDLDomain {
    float radius_max;
    float radius_min;
    float height_min;
    float height_max;

    PDLDomainCylinder() NAMED(PDLDomainCylinder__ctor);
    void RS_setRadius(float radius_min, float radius_max) NAMED(PDLDomainCylinder__RS_setRadius);
    void RS_setHeight(float height_min, float height_max) NAMED(PDLDomainCylinder__RS_setHeight);
    void RS_getRandomPoint(Vec3 *result) NAMED(PDLDomainCylinder__RS_getRandomPoint);
};

// A rectangle.
struct PDLDomainPlane : PDLDomain {
    float x_min;
    float x_max;
    float z_min;
    float z_max;

    PDLDomainPlane() NAMED(PDLDomainPlane__ctor);
    void RS_getRandomPoint(Vec3 *result) NAMED(PDLDomainPlane__RS_getRandomPoint); // its y is 0
    void RS_setSize(float x_min, float x_max, float z_min, float z_max) NAMED(PDLDomainPlane__RS_setSize);
};

// Random directions around the y axis, or away from a point, and a speed.
struct PDLDomainDirVector : PDLDomain {
    float angle_x_max;
    float angle_x_min;
    float angle_z_max;
    float angle_z_min;
    float speed;
    union {
        float speed_range; // up to so much more
        int speed_factor_min; // with has_speed_factor
    };
    int speed_factor_max;
    unsigned char has_speed_factor; // 1: the speed is multiplied by a random whole number instead
    unsigned char both_ways; // the angles can be negative as well
    unsigned char unk_26[2];

    PDLDomainDirVector() NAMED(PDLDomainDirVector__ctor);
    // A random direction around the y axis, or leaning from it towards outward_from, a place as seen from the middle. Returns the speed.
    float RS_getRandomDirection(Vec3 *result, const Vec3 *outward_from) NAMED(PDLDomainDirVector__RS_getRandomDirection);
    // both ways
    void RS_setAngles(float angle_x_min, float angle_x_max, float angle_z_min, float angle_z_max) NAMED(PDLDomainDirVector__RS_setAngles);
    void RS_setSpeed(float speed, float speed_range) NAMED(PDLDomainDirVector__RS_setSpeed);
    // speed is multiplied by a random whole number
    void RS_setSpeedFactor(float speed, int factor_min, int factor_max) NAMED(PDLDomainDirVector__RS_setSpeedFactor);
    void RS_getRandomVelocity(Vec3 *result, const Vec3 *outward_from) NAMED(PDLDomainDirVector__RS_getRandomVelocity);
    float RS_getPackedRandomDirection(signed char *x, signed char *y, signed char *z, short *speed, Matrix34 matrix, const Vec3 *outward_from) NAMED(PDLDomainDirVector__RS_getPackedRandomDirection);
};

struct PDLDomainPoint : PDLDomain {
    Vec3 point;

    PDLDomainPoint() { point.RS_clear(); }
};

// One bit for each particle.
struct PDLBits {
    u16 size; // how many bits there are
    u16 number_of_words;
    u16 count; // how many of them are set
    u16 unk_6;
    u32 *words;

    PDLBits(u16 size) NAMED(PDLBits__ctor);
    ~PDLBits(); // frees words

    void RS_clear(u16 index)
    {
        u32 bit = 0x80000000 >> (index & 31);

        if (words[index >> 5] & bit)
            count--;
        words[index >> 5] &= ~bit;
    }
    void RS_clearAll();
    u32 RS_getWord(u16 number) const { return words[number]; }
};

inline void PDLBits::RS_clearAll()
{
    RS_memClear(words, number_of_words * sizeof(u32));
    count = 0;
}

extern "C" int RS_bitsTakeFirstFree(PDLBits *bits); // sets the first bit that is not set, and returns its index or 0xffff

// A particle effect.
struct DebrisPiece;
struct EffectPlace;
struct PlacedVolume;
struct SmokeStart;
struct TextureFile;
struct DebrisManagerSettings;
struct VegetationBundle;
struct Message;

// In PDLSystem::flags.
#define PDLSYS_IS_STOPPING 0x1 // it makes no new particles, and is removed when its last one is gone
#define PDLSYS_IS_OVER 0x2 // it is removed in this frame
#define PDLSYS_MAKES_OTHERS 0x4 // while it starts another effect, which must not take its place
#define PDLSYS_IS_PROTECTED 0xc // two flags: neither may be set if it is to be removed for a new one
#define PDLSYS_FLAG_REALLY_DELETE_PROTECTED 0x8 // the second of them, from its data's pProtected
#define PDLSYS_IS_ATTACHED 0x10 // it moves with its owner
#define PDLSYS_MOVED_FROM_OUTSIDE 0x20 // the first of two ways in which it does not move by itself
#define PDLSYS_MOVES_ITSELF 0x40 // RS_moveEmitter moves it
#define PDLSYS_DRAWS_EACH 0x80 // RS_drawParticle draws each particle; without it the update has made display lists
#define PDLSYS_CAN_BE_DELETED 0x100 // at once; else it has to stop first
#define PDLSYS_HAS_DRAW_UPDATE 0x200 // RS_preDrawUpdate is called
#define PDLSYS_HAS_VIEW_UPDATE 0x400 // RS_updateView is called for each view before the particles are moved
#define PDLSYS_STAYS_WHEN_EMPTY 0x800 // it stays when it has no particles and makes no more
#define PDLSYS_IGNORES_ROOMS 0x1000 // it is drawn in whatever room it is
#define PDLSYS_HAS_PRIORITY 0x2000 // its data says how important it is
#define PDLSYS_FOR_TARGET_COMPUTER 0x1000000 // PDLManager::RS_draw only draws it with pass 1, for the picture of the targeting computer; nothing sets it
#define PDLSYS_WAS_HIDDEN 0x40000000 // it was hidden, so it must not make the particles for that time now
#define PDLSYS_NEVER_UPDATED 0x80000000 // it is new

enum {
    PDL_MAX_VIEWS = 2
};

struct PDLManagerNode;
struct PDLManagerParams;

// The fog in which a system is drawn.
struct PDLFog {
    int enable; // enable in the registry: whether there is one
    float start; // how far away it starts and ends
    float end;
    Color color;
    unsigned char type;
};

// What a system keeps for each view: how its particles are drawn there, without PDLSYS_DRAWS_EACH.
struct PDLSystemView {
    void *display_lists[32]; // made by the update of the particles: each has the commands for 32 particles or, if they lie one behind the other, for more
    int display_list_sizes[32];
    unsigned char display_list_count;
};

struct PDLSystem {
    int flags; // flags, PDLSYS_...
    PDLData *data;
    const LevelOfDetail *lod; // or 0
    Sphere bounds; // where all its particles are, in the world; a radius of 0: not known
    float growth_scale; // BSphere::growth_scale of its data: the radius is multiplied by this and by bounds_growth
    float bounds_growth; // the speed of its owner + 1; below 0: it has had none yet, and the bounds don't grow
    int owner; // handle of the object that it moves with, or -1
    int owner_part; // the part of the owner's model that it moves with, or -1
    int owner_model; // the model that this is a part of
    Vec3 owner_position; // where it is, from the owner or that part
    Vec3 owner_axis_a; // and two of its axes
    Vec3 owner_axis_b;
    int particle_size; // in bytes
    int particle_room; // how many there is memory for: max_particles, rounded up to a multiple of 32
    u16 particle_step; // particle_size again
    u16 block_step; // the size of 32 of them
    RoomList rooms; // that it is in, in a level that is put together from rooms
    const PDLFog *fog; // or 0
    Transform transform;
    Vec3 last_position; // in the last frame
    int particle_count; // how many there are now
    int emit_count; // how many it still makes; -1: no limit
    float emit_rate; // new particles per second
    float emit_rate_random; // up to so many more
    float emit_rate_decrease; // per second
    float emit_rate_decrease_decrease; // how much less that becomes per second
    float new_life_time; // of new particles, in seconds
    float new_life_time_random; // up to so much more
    PDLBits *used_particles;
    unsigned char view_mask; // in which views it is drawn, one bit for each
    PDLBits *drawn_particles;
    unsigned char *particles;
    float emit_rest; // the part of a particle that is left over for the next frame
    PDLSystem *child; // or 0
    PDLSystem *parent; // whose child it is, or 0
    int particle_index; // of the particle that is made or moved now
    void *own_data; // memory, freed with it
    int max_particles;
    Vec3 position; // of a new particle
    Matrix34 matrix;
    float life_time; // of a new particle, in seconds
    float new_particle_age; // how long ago in this frame it came
    int id; // for PDLManager; -1: it is not in there
    int priority; // as it was given: when there are too many, those with the lowest go first
    int current_priority; // the one that counts now: 1 less in each frame that no view sees it, without PDLSYS_HAS_PRIORITY
    int draw_type; // the highest is drawn first
    PDLManagerNode *priority_node;
    PDLManagerNode *draw_node;
    unsigned char seen_views; // in which views bounds is seen, one bit for each
    int is_hidden; // it is neither drawn nor moved
    PDLSystemView views[PDL_MAX_VIEWS];

    PDLSystem(int particle_size, int max_particles) NAMED(PDLSystem__ctor);
    virtual ~PDLSystem();
    virtual int RS_isComplete(); // RS_pdlCreate asks it after RS_allocateParticles, and deletes the system if it returns 0
    virtual const Sphere *RS_getBounds(); // bounds, or 0 if they are not known
    virtual const Sphere *RS_getDataBounds(float *growth_scale); // the same as its data has them; 0: there are none
    virtual void RS_updateBounds() NAMED(PDLSystem__RS_updateBounds); // works out bounds and rooms
    virtual void RS_onObjectRemoved(int handle); // an object is gone
    virtual int RS_allocateParticles() NAMED(PDLSystem__RS_allocateParticles); // allocates the particles; returns whether there was room
    virtual void RS_emit(void *particle); // sets up a new one
    virtual void RS_setPackedFormats(); // sets the formats for the particles' numbers
    virtual void RS_startUpdate(float seconds); // the first part of the update
    virtual void RS_afterMove(float seconds); // called after it has moved
    virtual void RS_moveEmitter(float seconds); // moves it, with PDLSYS_MOVES_ITSELF
    virtual int RS_updateParticle(void *particle, float time); // returns whether it stays
    virtual void RS_endUpdate(); // the last part of the update
    virtual void RS_preDraw();
    virtual void RS_preDrawUpdate();
    virtual void RS_updateView(int view);
    virtual void RS_drawParticle(void *particle, u8 **cursor); // draws one: adds its commands to a display list, whose end moves on
    virtual void RS_postDraw();
    virtual int RS_onOwnerGone(); // its owner is gone; returns whether it stays
    virtual int RS_onOwnerModelChanged(); // its owner has changed its model; returns whether it stays

    void RS_findRooms(const Sphere *sphere); // sets rooms (portals.h)
    void RS_setEmitRateSteady() { emit_rate_decrease = emit_rate_decrease_decrease = 0.0f; }
    void RS_setNoLifeTime() { new_life_time_random = new_life_time = 0.0f; } // it stays until all its particles are gone
    // From now on it makes so many particles per second. Their life time is left out: they have one of their own, or live as long as something else in them.
    void RS_setSteadyRate(float rate)
    {
        emit_rate = rate;
        emit_rate_random = emit_rate_decrease = emit_rate_decrease_decrease = new_life_time = new_life_time_random = 0.0f;
    }
    int RS_isProtected() const { return flags & PDLSYS_IS_PROTECTED; }
    int RS_canBeDeleted() const { return flags & PDLSYS_CAN_BE_DELETED; }
    void *RS_newParticle(); // 0 if there is no room
    void *RS_addParticle(); // the same without calling RS_setPackedFormats
    void RS_removeParticle()
    {
        used_particles->RS_clear(particle_index);
        particle_count--;
    }

    // in which views one of its rooms is seen, one bit for each; 255 if there are no rooms
    int RS_getViewsOfRooms() const NAMED(PDLSystem__RS_getViewsOfRooms);
    bool RS_update(float seconds) NAMED(PDLSystem__RS_update); // the main part of the update of one; returns whether it is over
    void RS_preRoll(float seconds, float step) NAMED(PDLSystem__RS_preRoll); // lets time pass for it, in steps of so many seconds
    void RS_draw(int *is_first, PDLSystem *previous, int pass, int is_hidden) NAMED(PDLSystem__RS_draw);
    // Fixes a system to an object, or to a part of its model (-1: to none); place and position can be 0. Returns whether the object is still there.
    int RS_attachToPart(int owner_handle, int part, int points_up, const Transform *place, const Vec3 *position, int in_world)
        NAMED(PDLSystem__RS_attachToPart);
    int RS_updateTransform(float seconds) NAMED(PDLSystem__RS_updateTransform); // moves an effect, with its owner or by itself; returns whether it stays
    void RS_removeAllParticles() NAMED(PDLSystem__RS_removeAllParticles); // removes all its particles
    void RS_stopEmitting() NAMED(PDLSystem__RS_stopEmitting); // it makes no new particles
    void RS_setOwnData(const void *data) NAMED(PDLSystem__RS_setOwnData); // its destructor frees these settings: they were allocated for it alone
    void RS_setChild(PDLSystem *child) NAMED(PDLSystem__RS_setChild); // the child draws the same particles
    void RS_updateRooms(const Sphere *sphere) NAMED(PDLSystem__RS_updateRooms); // finds the rooms that it is in from a sphere, or none for 0
    // calls a function for each particle; particle_index is its number then
    void RS_forEachParticle(void (*function)(void *particle)) NAMED(PDLSystem__RS_forEachParticle);
    void RS_leaveManager() NAMED(PDLSystem__RS_leaveManager); // takes an effect out of PDLManager's list; the destructors of all effects call it
    void RS_setTransform(const Transform *place) NAMED(PDLSystem__RS_setTransform); // moves an effect
    void RS_setPlace(const Transform *place) NAMED(PDLSystem__RS_setPlace); // moves an effect that stands still from now on
    void RS_attachToObject(int object_handle) NAMED(PDLSystem__RS_attachToObject); // the effect moves along with this object from now on
    int RS_stop() NAMED(PDLSystem__RS_stop); // whether it can be deleted at once; if not, it starts to stop
    void RS_setMovedFromOutside(int is_moved_from_outside) NAMED(PDLSystem__RS_setMovedFromOutside); // sets or takes away PDLSYS_MOVED_FROM_OUTSIDE
    void RS_setMovesItself(int moves_itself) NAMED(PDLSystem__RS_setMovesItself); // the same for PDLSYS_MOVES_ITSELF
};

// Particles keep most of their numbers in 16 bits, in two formats: 6 for speeds and lengths, 7 for fractions, angles and
// times.

// Turns to one of both sides.
inline float RS_randSign(float value) { return RS_randInt() & 1 ? value : -value; }

// The value with a sign by chance.
inline float RS_randSide(float value)
{
    if (RS_randInt() & 1)
        return value;
    return -value;
}

inline void *PDLSystem::RS_newParticle()
{
    particle_index = RS_bitsTakeFirstFree(used_particles);
    if (particle_index == 0xffff)
        return 0;
    particle_count++;
    RS_setPackedFormats();
    return &particles[particle_size * particle_index];
}

inline void *PDLSystem::RS_addParticle()
{
    particle_index = RS_bitsTakeFirstFree(used_particles);
    if (particle_index == 0xffff)
        return 0;
    particle_count++;
    return &particles[particle_size * particle_index];
}

struct Spark {
    Vec3 position;
    PackedVec3 velocity;
    PackedVec3 line; // from one end to the other
    short life_time;
    unsigned char length; // in fifths
    unsigned char frame_count;
    short color; // 0 to 1: which of the colors of its palette
    short color_speed;
    short alpha;
    short alpha_speed;
};

struct FXPDLSparks : PDLSystem {
    const FXPARAM_GenericSparks *params;
    PDLDomainPoint positions;
    PDLDomainDirVector directions;
    Vec3 acceleration;
    const Color *colors; // 15 of them, for the life of a spark
    unsigned char line_width_min; // in sixths of a pixel, as GXSetLineWidth wants them
    unsigned char line_width_max;
    float relative_point_size; // to the width of the lines

    FXPDLSparks(int max_particles) NAMED(FXPDLSparks__ctor);
    virtual ~FXPDLSparks();
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual void RS_preDrawUpdate();
    virtual int RS_onOwnerGone();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats() NAMED(FXPDLSparks__RS_setPackedFormats);
    virtual void RS_emit(void *particle);
};

struct L3DSpark {
    Vec3 position;
    float speed;
    PackedDirection direction;
    unsigned char color; // which of the three pairs
    short life_time;
    short length;
    short alpha;
    short alpha_speed;

    // Where the line of the spark ends: line_length behind it.
    void RS_getEnd(Vec3 &end, const float line_length) const
    {
        Pair way_xy;
        float way_z;

        RS_LOAD_PACKED_PARTS(way_xy, way_z, direction);
        end.u.parts.xy.pair = position.u.parts.xy.pair - __builtin_ps_muls0(way_xy, line_length);
        end.u.parts.z = position.u.parts.z - way_z * line_length;
    }
};

struct FXPDLL3DSparks : PDLSystem {
    const FXPARAM_L3DCustomSparks *params;
    PDLDomainCylinder positions;
    PDLDomainDirVector directions;
    float emitter_life_time; // as in its parameters
    float pause; // the same after each burst
    Color glow_color; // new in each frame
    int has_sparks_in_burst; // 1 once there was a spark in this burst: only then it glows
    int drawn_counts[PDL_MAX_VIEWS]; // how many are drawn in each view in this frame: the glow comes with the first one
    int has_matrix; // from_world is worked out
    Matrix34 from_world; // to its own axes, for sparks that have their places in them

    FXPDLL3DSparks(int max_particles) NAMED(FXPDLL3DSparks__ctor);
    virtual ~FXPDLL3DSparks();
    virtual void RS_startUpdate(float seconds);
    virtual void RS_emit(void *particle);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual int RS_onOwnerGone();
    virtual const Sphere *RS_getDataBounds(float *growth_scale) NAMED(FXPDLL3DSparks__RS_getDataBounds);
    virtual void RS_setPackedFormats();
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_preDrawUpdate();
    void RS_init(R3Object *object, const EffectPlace *place, const FXPARAM_L3DCustomSparks *params) NAMED(FXPDLL3DSparks__RS_init);
};

struct PlasmaBlob {
    Vec3 position;
    Color color;
    short life_time;
};

struct FXPDLExhaustPlasmaBlobs : PDLSystem {
    int unk_384;
    PDLDomainCylinder positions;

    FXPDLExhaustPlasmaBlobs(int max_particles) NAMED(FXPDLExhaustPlasmaBlobs__ctor);
    virtual ~FXPDLExhaustPlasmaBlobs();
    void RS_init(R3Object *object) NAMED(FXPDLExhaustPlasmaBlobs__RS_init);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual int RS_onOwnerGone();
};

// The settings of FXPDLSpaceStuff, fxusrprm_space_stuff.
struct SpaceStuffSettings {
    PDL_DATA_FIELDS
    int count;
    float speed;
    float life_time;
    float unk_3c;
    float unk_40;
    float density;
    float half_width;
    float size_min;
    float size_max;
    unsigned char flag_chance; // in percent: how many particles get flag 2
};

struct SpaceStuffParticle {
    short distance;
    PackedVec2 place; // left or right, and up or down
    short size;
    short life_time;
    unsigned char flags;
};

struct SpaceStuffGlobals {
    int systems[4]; // the FXPDLSpaceStuff of each view, by its handle, or -1
    int is_drawn;
};

struct FXPDLSpaceStuff : PDLSystem {
    PDLDomainPlane places;
    float unk_39c;
    float unk_3a0;
    float speed;
    short life_time_packed;
    Transform view; // where the particles are, and which way they come from
    Transform start; // the same at first; after that only its axes are used
    float line_length; // times the size of a particle
    float scale;
    float strength; // 0: nothing is drawn
    Curve strength_curve;
    Vec3 direction; // that they come from
    int view_index; // the view that it is drawn in, which is also the number of its player

    FXPDLSpaceStuff(int max_particles) NAMED(FXPDLSpaceStuff__ctor);
    virtual ~FXPDLSpaceStuff();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    void RS_followCamera(int view, float seconds) NAMED(FXPDLSpaceStuff__RS_followCamera); // moves it with the player of its view
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_emit(void *particle);
    virtual void RS_setPackedFormats();
    virtual int RS_updateParticle(void *particle, float time);
    int RS_isHidden() NAMED(FXPDLSpaceStuff__RS_isHidden); // whether it is hidden now, because of what its player does
};

struct ElectroSpark {
    Vec3 position;
    PackedRate frame; // of its animation
    PackedRate size;
    PackedRate angle; // in radians
    PackedRate alpha;
};

struct FXPDLElectroSparks : PDLSystem {
    const FXPARAM_ElectricDischargeIon *params;
    PDLDomainDisc positions;
    PDLDomainValue size;
    PDLDomainValue size_grow;

    FXPDLElectroSparks(int max_particles) NAMED(FXPDLElectroSparks__ctor);
    virtual ~FXPDLElectroSparks();
    virtual void RS_emit(void *particle);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_preDrawUpdate();
    virtual void RS_postDraw();
};

struct ConcussionBlob {
    Vec3 position;
    PackedRate frame; // of its animation
    PackedRate size;
    PackedRate angle; // in radians
    PackedRate alpha;
    unsigned char channel_step; // 0 to 3; one more each frame
};

struct FXPDLConcussionBlobs : PDLSystem {
    const FXPARAM_ConcussionHit *params;
    PDLDomainCylinder positions;
    PDLDomainValue size;
    PDLDomainValue size_grow;

    FXPDLConcussionBlobs(int max_particles) NAMED(FXPDLConcussionBlobs__ctor);
    virtual ~FXPDLConcussionBlobs();
    virtual void RS_emit(void *particle);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_startUpdate(float seconds);
    virtual int RS_updateParticle(void *particle, float time) NAMED(FXPDLConcussionBlobs__RS_updateParticle);
    virtual void RS_preDrawUpdate();
    virtual void RS_postDraw();
};

struct CraftDustParticle {
    Vec3 position;
    PackedVec3 velocity;
    short life_time;
    Color color;
    PackedRate size;
    PackedRate alpha;
    short angle; // in radians
};

struct FXPDLCraftDustSurface : PDLSystem {
    const FXPARAM_CraftSurfaceDust *params;
    Vec3 acceleration;
    float min_height; // a particle that gets below it disappears
    int has_color; // what the search for the effect's color returned last

    FXPDLCraftDustSurface(int max_particles) NAMED(FXPDLCraftDustSurface__ctor);
    virtual ~FXPDLCraftDustSurface();
    void RS_addDust(const Vec3 *position, const Vec3 *velocity, int over_water, const Color *color, float time) NAMED(FXPDLCraftDustSurface__RS_addDust);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
    virtual void RS_postDraw();
};

struct DirtSplashParticle {
    PackedVec3 position; // from the effect's own
    PackedVec3 velocity;
    short life_time;
    unsigned char color; // which of the 16
    unsigned char alpha;
};

struct FXPDLDirtSplash : PDLSystem {
    PDLDomainCylinder positions;
    Vec3 gravity;
    Color colors[16];
    const FXPARAM_SurfacePointSplash *params;
    float ground_height; // of the ground or the water below it
    unsigned char cause_water_ripples;
    int ripple_countdown; // no ripples as long as it is above 0
    int ripple_interval;
    int additive_blending;

    FXPDLDirtSplash(int max_particles) NAMED(FXPDLDirtSplash__ctor);
    virtual ~FXPDLDirtSplash();
    void RS_init(const Message *message, const FXPARAM_SurfacePointSplash *params, int color_source) NAMED(FXPDLDirtSplash__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    void RS_loadPointSizeAndMatrix() NAMED(FXPDLDirtSplash__RS_loadPointSizeAndMatrix); // the size of its points by the distance, and its matrix
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
    virtual void RS_postDraw();
};

// How an effect is drawn in one of the views.
struct PDLViewDetail {
    float scale; // 1 close to the camera, down to 0.25 far away
    Matrix34 matrix; // from its particles' places to the world, facing the camera
};

struct ExploStreakParticle {
    PackedVec3 position;
    PackedVec3 velocity;
    short size;
    short life_time;
    short color; // how far it is between the two colors of its tint
    short alpha;
    short color_speed;
    short alpha_decrease;
    short size_grow;
    unsigned char tint; // which of the four
    unsigned char is_line;
};

// What all particles that tumble start with: where it is, two of its own axes, which way it flies and what it turns around.
struct TumblingParticle {
    Vec3 position;
    PackedDirection axis_a;
    PackedDirection axis_b;
    PackedDirection direction;
    PackedDirection spin_axis;
};

// In collision of a piece of debris.
#define DEBRIS_COLLIDES 1
#define DEBRIS_IN_WATER 0x80 // it sinks slowly

// A part of a battle droid that flies away.
struct BDroidDebrisParticle : TumblingParticle {
    int model; // as in R3Object::model_handle
    float speed;
    float spin_speed; // in degrees per second, or below 0: so many degrees for each unit that it flies
    short life_time; // the rest of it, in seconds
    short age; // in seconds
    short size;
    unsigned char collision; // DEBRIS_..., or 0 if it flies through everything
    unsigned char bounces; // how many are left
    int trail; // handle of the effect that it pulls along, or -1
};

struct FXPDLBDroidDebris : PDLSystem {
    PDLSystem *trail; // that of the piece that is moved now, or 0
    const FXPARAM_BattleDroid *settings;
    int emitted_count;
    float height_min; // below it a piece disappears
    Vec3 emitter_velocity;
    BoundingBox box; // around all pieces
    int has_box;
    PDLDomainCylinder positions;
    PDLDomainDirVector directions;

    FXPDLBDroidDebris(int max_particles) NAMED(FXPDLBDroidDebris__ctor);
    virtual ~FXPDLBDroidDebris();
    void RS_addParts() NAMED(FXPDLBDroidDebris__RS_addParts); // makes the seven parts of a battle droid
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_emit(void *particle);
    virtual void RS_updateBounds();
    virtual void RS_setPackedFormats();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDrawUpdate();
    virtual void RS_preDraw();
    void RS_init(R3Object *object, const EffectPlace *place, const FXPARAM_BattleDroid *settings) NAMED(FXPDLBDroidDebris__RS_init);
    static void RS_freeParticle(void *particle) NAMED(FXPDLBDroidDebris__RS_freeParticle);
    virtual void RS_startUpdate(float seconds);
};

// A piece of rock or metal that flies around.
struct DebrisParticle : TumblingParticle {
    unsigned char model; // which of the models in debris_models
    unsigned char collision; // DEBRIS_..., or 0 if it flies through everything
    unsigned char bounces; // how many are left
    unsigned char mark_delay; // it leaves a mark where it hits at 1; above that it is one less with each frame, 0: never
    float speed;
    float spin_speed; // in degrees per second, or below 0: so many degrees for each unit that it flies (FXPDLDebris: 2, whatever it is)
    short life_time; // the rest of it, in seconds
    short age; // in seconds
    short size;
    // 1 for the models that the settings of FXPDLNewDebris call Round; 0 for Twist, and always in the other classes. Only round pieces stay on the ground after
    // their last bounce (unless die_after_bounce is set), the others are gone then. In FXPDLNewDebris only round ones can have a trail.
    unsigned char is_round;
    union {
        unsigned char event_chance; // of 256: whether a bounce counts as a hit (FXPDLNewDebris)
        unsigned char color; // of FXPDLDebrisManager's colors, or 255
    };
    int trail; // handle of the effect that it pulls along, or -1
};

// The debris of FXPDLDebris: its settings are copied into it.
struct FXPDLDebris : PDLSystem {
    PDLSystem *trail; // that of the piece that is moved now, or 0
    PDLDomainCylinder positions;
    PDLDomainDirVector directions;
    PDLDomainValue spin_speed;
    int spin_by_speed; // the pieces turn faster the faster they fly
    Vec3 gravity;
    float bounce_friction_scale;
    float bounce_spin_decay;
    PDLDomainValue size;
    // How many pieces have a trail of each kind, and its settings: 0 fire and smoke, 1 fire, 2 smoke.
    short trail_percentages[3];
    int use_emit_shape; // positions is used
    int emit_outward_only;
    const void *trail_params[3];
    float height_min; // below it a piece disappears
    float fade_out; // in seconds before the end of their life
    float light_radius; // lights that reach this far are used
    float speed_decay_after_time;
    float speed_decay_up_to_time;
    float speed_decay_minimum;
    float speed_decay; // per second
    int die_after_bounce;
    int bounce_every; // only every so many pieces bounce
    short bounces_min;
    short bounces_max;
    bool create_marks; // on what they hit
    int mark_kind;
    float mark_scale;
    const Color *mark_color_a;
    const Color *mark_color_b;
    float mark_duration;
    int trail_kind; // which kind of its trail it uses, or -1 as long as it has none
    float size_scale; // of new pieces, from the settings and the model

    FXPDLDebris(int max_particles) NAMED(FXPDLDebris__ctor);
    virtual ~FXPDLDebris();
    virtual void RS_emit(void *particle);
    void RS_onBounce(DebrisParticle *particle, const GroundHit *hit, const Vec3 *velocity) NAMED(FXPDLDebris__RS_onBounce);
    virtual int RS_updateParticle(void *particle, float time) NAMED(FXPDLDebris__RS_updateParticle); // moves a piece; returns whether it stays
    virtual void RS_drawParticle(void *particle, u8 **cursor) NAMED(FXPDLDebris__RS_drawParticle); // draws a piece, if the camera can see it. cursor is not used
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
    virtual void RS_preDraw();
    void RS_fillVolumes(const FXPARAM_ShapeDebris *settings, const Vec3 *velocity, const PlacedVolume *volumes, int volume_count, float total_volume,
                        float piece_volume, float max_scale, int min_one_per_volume, const PDLDomainValue *boost) NAMED(FXPDLDebris__RS_fillVolumes);
    static void RS_freeParticle(void *particle) NAMED(FXPDLDebris__RS_freeParticle);
};

#define DEBRIS_COLORS 64

// The pieces that other code asks for one by one, see DebrisPiece.
struct FXPDLDebrisManager : FXPDLDebris {
    Color colors[DEBRIS_COLORS]; // of the latest pieces that got their own
    unsigned char next_color;

    FXPDLDebrisManager(int max_particles) NAMED(FXPDLDebrisManager__ctor);
    virtual ~FXPDLDebrisManager();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    void RS_addPiece(const DebrisPiece *piece) NAMED(FXPDLDebrisManager__RS_addPiece); // adds a piece, if there is room
};

// Debris that can start an effect where it hits something.
struct FXPDLDebrisWithClsn : FXPDLDebris {
    float end_height; // below it a piece disappears
    float hit_height; // it looks for something to hit only below this
    int hits_when_falling; // and not on its way up
    int stays_after_hit;
    const char *hit_event; // or 0

    FXPDLDebrisWithClsn(int max_particles) NAMED(FXPDLDebrisWithClsn__ctor);
    virtual ~FXPDLDebrisWithClsn();
    virtual int RS_updateParticle(void *particle, float time);
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
};

// A splinter of a window.
struct GlassParticle : TumblingParticle {
    unsigned char picture; // 0 to 3
    unsigned char bounces; // how many are left
    short life_time; // the rest of it, in seconds
    float speed;
    float spin_speed; // in degrees per second
    short size;
    unsigned char alpha;
    signed char friction; // it keeps so much of its speed when it bounces
};

// The pictures of splinters of glass.
struct GlassPictures {
    LoadedTexture textures[4];
    void *pixels[4]; // of each of them
    int is_loaded;
};

struct FXPDLBreakingGlass : PDLSystem {
    const FXPARAM_BreakingGlass *params;
    int owner_handle; // the object that it breaks, or -1
    PDLDomainDirVector directions;

    FXPDLBreakingGlass(int max_particles) NAMED(FXPDLBreakingGlass__ctor);
    virtual ~FXPDLBreakingGlass();
    void RS_init(R3Object *object, const Transform *place, const FXPARAM_BreakingGlass *params, const Message *message) NAMED(FXPDLBreakingGlass__RS_init);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual void RS_emit(void *particle);
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
};

struct AsteroidDebrisParticle : TumblingParticle {
    signed char model; // which of the last six in debris_models
    unsigned char color; // 0 to 15
    float speed;
    float spin_speed; // in degrees per second
    short life_time; // the rest of it, in seconds
    short age; // in seconds
    float size;
};

// Pieces of an asteroid.
struct FXPDLAsteroidDebris : PDLSystem {
    PDLDomainCylinder positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue spin_speed;
    int cylindrical; // positions has a height
    int emit_outward_only;
    float fade_out; // in seconds before the end of their life
    float light_radius; // lights that reach this far are used
    float speed_decay_after_time;
    float speed_decay_up_to_time;
    float speed_decay_min;
    float speed_decay;
    signed char model_count;
    Color colors[16]; // the first is that of its settings, or one for the level; the others are nearly the same

    FXPDLAsteroidDebris(int max_particles) NAMED(FXPDLAsteroidDebris__ctor);
    virtual ~FXPDLAsteroidDebris();
    void RS_init(const FXPARAM_ASTEROID_DEBRIS *params) NAMED(FXPDLAsteroidDebris__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
    virtual void RS_preDraw();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    static void RS_freeParticle(void *particle) NAMED(FXPDLAsteroidDebris__RS_freeParticle);
};

struct FXPDLNewDebris : PDLSystem {
    PDLSystem *trail; // that of the piece that is moved now, or 0
    const FXPARAM_FinalDebris *settings;
    int odds; // all seven of its settings together
    int emitted_count;
    float height_min; // below it a piece disappears
    Vec3 emitter_velocity;
    int marks_left; // how many it still may make
    int trail_kind; // which kind of its trail it uses, or -1 as long as it has none
    BoundingBox box; // around all pieces
    int has_box;
    PDLDomainCylinder positions;
    PDLDomainDirVector directions;
    Color color; // of new pieces, with enable_tint
    int enable_tint;

    FXPDLNewDebris(int max_particles) NAMED(FXPDLNewDebris__ctor);
    virtual ~FXPDLNewDebris();
    void RS_chooseModel(DebrisParticle *particle) NAMED(FXPDLNewDebris__RS_chooseModel); // chooses its model
    virtual void RS_emit(void *particle);
    void RS_startHitEvents(const DebrisParticle *particle, const GroundHit *hit, const Vec3 *velocity, int is_in_water) NAMED(FXPDLNewDebris__RS_startHitEvents);
    void RS_onBounce(DebrisParticle *particle, const GroundHit *hit, const Vec3 *velocity) NAMED(FXPDLNewDebris__RS_onBounce);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_updateBounds();
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
    virtual void RS_preDraw();
    void RS_fillVolumes(const PlacedVolume *volumes, int volume_count, float total_volume, float max_scale, Matrix34 matrix)
        NAMED(FXPDLNewDebris__RS_fillVolumes);
    void RS_init(R3Object *object, const EffectPlace *place, const FXPARAM_FinalDebris *settings, int count, const PlacedVolume *volumes,
                 int volume_count, int sets_data, float total_volume, float max_scale) NAMED(FXPDLNewDebris__RS_init);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    static void RS_freeParticle(void *particle) NAMED(FXPDLNewDebris__RS_freeParticle);
    virtual void RS_startUpdate(float seconds);
};

struct FXPDLLeaves : PDLSystem {
    FXPDLLeaves(int max_particles) NAMED(FXPDLLeaves__ctor);
    virtual ~FXPDLLeaves();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual int RS_updateParticle(void *particle, float time);
    void RS_spawn(const Vec3 *position, const Transform *owner, const FXPARAM_TreeLeaf *params) NAMED(FXPDLLeaves__RS_spawn); // adds a falling leaf, if there is room
    virtual void RS_setPackedFormats();
    virtual void RS_preDraw();
};

struct FXPDLExploStreak : PDLSystem {
    const FXPARAM_ExploStreak *params;
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    float gravity;
    float scale; // of everything
    Sphere scaled_bounds; // its data's bsphere, scaled
    PDLViewDetail view_details[4]; // one for each view; there are only two

    FXPDLExploStreak(int max_particles) NAMED(FXPDLExploStreak__ctor);
    virtual ~FXPDLExploStreak();
    void RS_init(const FXPARAM_ExploStreak *params, float scale) NAMED(FXPDLExploStreak__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_updateView(int view);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
};

struct TwisterParticle {
    Vec3 position;
    PackedVec3 velocity; // once it has left the twister
    short radius_scale;
    short angle; // in radians; later the time that it has left
    short rotation_speed; // later its alpha
    short rise_speed; // later how fast its alpha goes down
    short height;
    short size;
    short color; // how far it is between the two colors of its tint
    short color_speed;
    short size_grow;
    unsigned char tint; // which of the four
    unsigned char alpha;
    unsigned char line_length; // in frames, 0 if it is not a line
    unsigned char has_left;
};

// One of the rings that a twister is made of. Each moves from one random place to another around its middle, and leans the way
// it goes.
struct TwisterRing {
    Transform rest; // upright and in the middle
    Transform transform;
    Matrix34 matrix; // from places on it to the world, smoothed with the rings next to it
    Vec3 last_position;
    Vec3 previous_place;
    Vec3 place; // where it goes now
    Vec3 next_place;
    Vec3 velocity;
    float displace_scale; // how far from the middle it can go
    float tilt_scale;
    float tilt_max; // in degrees
    float place_time; // 0 to 1, then there is a new place
    float places_per_second;
    float displace_speed;

    // Chooses another place for it to go to, at random.
    void RS_setNextPlace()
    {
        Vec3 offset;

        offset.u.values[1] = 0.0f;
        offset.u.values[2] = RS_sinCos(&offset.u.values[0], RS_randRange(-3.1415927f, 3.1415927f));
        offset.RS_scale(RS_randFloatMax(displace_scale));

        previous_place = place;
        place = next_place;
        next_place.RS_setSum(rest.position, offset);
    }
    void RS_update(float seconds) NAMED(TwisterRing__RS_update); // moves one
};

struct FXPDLExploArray : PDLSystem {
    const FXPARAM_EXPLO_ARRAY *params;

    FXPDLExploArray(int max_particles) NAMED(FXPDLExploArray__ctor);
    virtual ~FXPDLExploArray();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_emit(void *particle);
    virtual void RS_startUpdate(float seconds);
    virtual int RS_updateParticle(void *particle, float time);
};

struct FXPDLTwister : PDLSystem {
    const FXPARAM_TwisterTest *params;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    PDLDomainValue rise_speed;
    PDLDomainValue rotation_speed;
    PDLDomainValue exit_life_time;
    float scale;
    float gravity; // of particles that have left it; below 0: down
    Vec3 fall; // what gravity adds to their speed in this frame
    float strength; // 0 to 1: how much of the alpha of its particles is left
    PDLViewDetail view_details[4]; // one for each view; there are only two
    int number_of_rings;
    float height_per_ring;
    float rotation_decay;
    float rotation_minimum;
    float radius_scale_min;
    float radius_scale_max;
    TwisterRing *rings;

    FXPDLTwister(int max_particles) NAMED(FXPDLTwister__ctor);
    virtual ~FXPDLTwister();
    void RS_updateRingMatrices() NAMED(FXPDLTwister__RS_updateRingMatrices); // works out the matrices of its rings
    void RS_init(const FXPARAM_TwisterTest *params, float scale) NAMED(FXPDLTwister__RS_init); // the same for a twister
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_startUpdate(float seconds);
    virtual void RS_updateView(int view);
};

struct FireBurstParticle {
    Vec3 position;
    PackedDirection direction;
    signed char tint; // which of the 16
    float speed;
    short size;
    short frame; // of its animation
    short size_grow;
    short frame_speed;
    short size_squish;
    short unk_1e;
    PackedRate angle; // in radians
};

struct FXPDLFireBurst : PDLSystem {
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    PDLDomainValue frame_speed;
    PDLDomainValue size_squish;
    int emit_outward_only;
    short rotation_min; // degrees per second
    short rotation_max;
    float gravity; // how much slower it gets upwards per second; 0: not at all.
    int enable_tint;
    Color tints[16];

    FXPDLFireBurst(int max_particles) NAMED(FXPDLFireBurst__ctor);
    virtual ~FXPDLFireBurst();
    void RS_init(const FXPARAM_FireBurst *params) NAMED(FXPDLFireBurst__RS_init); // these two set an effect up from its settings
    virtual void RS_emit(void *particle);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_startUpdate(float seconds);
    virtual int RS_updateParticle(void *particle, float time);
    void RS_createLight(float radius, int) NAMED(FXPDLFireBurst__RS_createLight);
    virtual int RS_onOwnerGone();
};

// What FireSmokeParticle::state is.
enum {
    FIRE_SMOKE_IS_FIRE = 0,
    FIRE_SMOKE_IS_BOTH = 1, // the smoke comes up in the fire
    FIRE_SMOKE_IS_SMOKE = 2
};

struct FireSmokeParticle {
    Vec3 position;
    PackedDirection direction;
    unsigned char state;
    float speed;
    short size;
    short smoke_size;
    short frame; // of its animation
    short smoke_frame;
    short size_grow;
    short smoke_size_grow;
    short frame_speed;
    short smoke_frame_speed;
    short smoke_color; // 0 to 1: how far it is from the first color to the second
    short smoke_color_speed;
    short smoke_alpha; // 0 to 1
    short smoke_alpha_decrease;
    unsigned char smoke_tint; // which of the 16 first colors, and which of the 16 second ones
    unsigned char tint; // which of the 16
    short size_squish;
    PackedRate angle; // in radians
};

struct FXPDLFireSmoke : PDLSystem {
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    PDLDomainValue frame_speed;
    int emit_outward_only;
    float first_frame;
    float transition_frame;
    float last_frame;
    float transition_scale;
    float size_squish_min;
    float size_squish_max;
    short rotation_min; // degrees per second
    short rotation_max;
    Color fire_tints[16];
    Color smoke_start_tints[16];
    Color smoke_end_tints[16];
    int smoke_effect; // -1 at first

    FXPDLFireSmoke(int max_particles) NAMED(FXPDLFireSmoke__ctor);
    FXPDLFireSmoke(int max_particles, int unk_r5) NAMED(FXPDLFireSmoke__ctor2); // makes no room for particles
    virtual ~FXPDLFireSmoke();
    virtual int RS_allocateParticles();
    void RS_init(const FXPARAM_FIRE_SMOKE *params) NAMED(FXPDLFireSmoke__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual int RS_isComplete();
    void RS_createLight(float radius, int) NAMED(FXPDLFireSmoke__RS_createLight);
    virtual void RS_setPackedFormats();
    virtual int RS_onOwnerGone();
};

struct _FXPDLFireSmoke : FXPDLFireSmoke {
    _FXPDLFireSmoke(int max_particles) NAMED(_FXPDLFireSmoke__ctor);
    virtual ~_FXPDLFireSmoke();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual int RS_allocateParticles();
    virtual void RS_postDraw();
    virtual int RS_isComplete();
};

struct MissileSmokeParticle {
    Vec3 position;
    float speed;
    PackedDirection direction;
    unsigned char color; // which of the 16
    short size;
    short frame; // of its animation
    short size_grow;
    short frame_speed;
    short alpha;
    short angle; // in radians
    float rise_speed;
};

struct SurfaceSmokeParticle {
    Vec3 position;
    float speed;
    PackedDirection direction;
    unsigned char color; // which of the 16
    short size;
    short frame; // of its animation
    short size_grow;
    short frame_speed;
    signed char alpha;
    PackedTurn turn;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    short rise_speed;
};

// Brings an angle back between -pi and pi.
inline float RS_wrapRadians(float angle)
{
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    return angle;
}

// alpha: 0 to 1.
inline void RS_setAlpha(Color *color, float alpha)
{
    color->a = (u8)(alpha * 255.0f);
}

// The functions of all particles with a position and with their own axes in 8 bits, side, length and normal: these to a Transform and back.
#define RS_PARTICLE_TRANSFORM_FUNCTIONS \
    void RS_getTransform(Transform &transform) const \
    { \
        transform.position = position; \
        RS_LOAD_PACKED_VECTOR(transform.rotation[0], side); \
        RS_LOAD_PACKED_VECTOR(transform.rotation[1], length); \
        RS_LOAD_PACKED_VECTOR(transform.rotation[2], normal); \
        transform.velocity.RS_set(0.0f, 0.0f, 0.0f); \
        transform.speed = 0.0f; \
        transform.scale = 1.0f; \
    } \
\
    /* For drawing its model, so much bigger along its own axes. */ \
    void RS_getMatrix(Matrix34 matrix, float width, float height, float depth) const \
    { \
        Vec3 axis; \
\
        RS_setPosition(matrix, position); \
        RS_LOAD_PACKED_VECTOR(axis, side); \
        matrix[0][0] = axis.u.values[0] * width; \
        matrix[1][0] = axis.u.values[1] * width; \
        matrix[2][0] = axis.u.values[2] * width; \
        RS_LOAD_PACKED_VECTOR(axis, length); \
        matrix[0][1] = axis.u.values[0] * height; \
        matrix[1][1] = axis.u.values[1] * height; \
        matrix[2][1] = axis.u.values[2] * height; \
        RS_LOAD_PACKED_VECTOR(axis, normal); \
        matrix[0][2] = axis.u.values[0] * depth; \
        matrix[1][2] = axis.u.values[1] * depth; \
        matrix[2][2] = axis.u.values[2] * depth; \
    } \
\
    /* The same with a vector, whose numbers are read again for each axis (PDLShocksphereManager__RS_drawParticle). */ \
    void RS_getMatrix(Matrix34 matrix, const Vec3 &size) const \
    { \
        Vec3 axis; \
\
        RS_setPosition(matrix, position); \
        RS_LOAD_PACKED_VECTOR(axis, side); \
        matrix[0][0] = axis.u.values[0] * size.u.values[0]; \
        matrix[1][0] = axis.u.values[1] * size.u.values[0]; \
        matrix[2][0] = axis.u.values[2] * size.u.values[0]; \
        RS_LOAD_PACKED_VECTOR(axis, length); \
        matrix[0][1] = axis.u.values[0] * size.u.values[1]; \
        matrix[1][1] = axis.u.values[1] * size.u.values[1]; \
        matrix[2][1] = axis.u.values[2] * size.u.values[1]; \
        RS_LOAD_PACKED_VECTOR(axis, normal); \
        matrix[0][2] = axis.u.values[0] * size.u.values[2]; \
        matrix[1][2] = axis.u.values[1] * size.u.values[2]; \
        matrix[2][2] = axis.u.values[2] * size.u.values[2]; \
    } \
\
    void RS_setAxes(const Transform &transform) \
    { \
        RS_STORE_PACKED_VECTOR(side, transform.rotation[0]); \
        RS_STORE_PACKED_VECTOR(length, transform.rotation[1]); \
        RS_STORE_PACKED_VECTOR(normal, transform.rotation[2]); \
    } \
\
    void RS_setTransform(const Transform &transform) \
    { \
        position = transform.position; \
        RS_setAxes(transform); \
    }

// How strong the color still is of a particle that fades from a part of its growth on (0 to 1).
inline float RS_getFade(float growth, float fade_start)
{
    if (fade_start < 1.0f)
        return (1.0f - growth) / (1.0f - fade_start);
    return 0.0f;
}

struct LeafParticle {
    const FXPARAM_TreeLeaf *params;
    Vec3 position;
    PackedDirection side; // its own axes
    PackedDirection length;
    PackedDirection normal;
    PackedDirection direction;
    float speed;
    Color color;
    PackedVec2 size;
    short life_time;
    PackedRate alpha; // 0 to 1, and how much it loses per second
    PackedDirection spin_axis;
    short spin_speed;

    RS_PARTICLE_TRANSFORM_FUNCTIONS

    // From the leaf, with its size as 1, to the world.
    void RS_getMatrix(Matrix34 matrix) const
    {
        Vec3 axis;
        float width;
        float height;

        matrix[0][3] = position.u.values[0];
        matrix[1][3] = position.u.values[1];
        matrix[2][3] = position.u.values[2];
        RS_LOAD_SHORT_PAIR(width, height, size);
        RS_LOAD_PACKED_VECTOR(axis, side);
        matrix[0][0] = axis.u.values[0] * width;
        matrix[1][0] = axis.u.values[1] * width;
        matrix[2][0] = axis.u.values[2] * width;
        RS_LOAD_PACKED_VECTOR(axis, length);
        matrix[0][1] = axis.u.values[0] * height;
        matrix[1][1] = axis.u.values[1] * height;
        matrix[2][1] = axis.u.values[2] * height;
        RS_LOAD_PACKED_VECTOR(axis, normal);
        matrix[0][2] = axis.u.values[0];
        matrix[1][2] = axis.u.values[1];
        matrix[2][2] = axis.u.values[2];
    }
};

struct SmokeParticle {
    Vec3 position;
    float size;
    float frame; // of its animation
    Color color;
    PackedTurn turn;
    signed char size_scale;
    signed char size_squish; // times 4 is the width / the height
    float speed;
    PackedDirection direction;
    unsigned char is_ending; // it no longer waits in the first frames
    short life_time;
    short alpha; // 0 to 1
    short angle; // in radians
    short angle_speed;
    u16 frame_speed;
    u16 size_grow;
};

// The one of PDLSmokeManager.
struct ManagedSmokeParticle {
    Vec3 position;
    float size;
    float frame; // of its animation; below 0 it still waits, for so many seconds
    Color color;
    PackedTurn turn;
    signed char size_scale;
    signed char size_squish; // times 4 is the width / the height
    Vec3 velocity;
    short angle; // in radians
    short angle_speed;
    u16 frame_speed;
    unsigned char color_count;
    unsigned char alpha; // of the color, without the strength
    const Color *colors; // that it goes through
    short size_grow;
    u16 first_frame;
    Vec3 acceleration;
    float strength_decrease;
    float strength; // from 1 to 0, when it disappears
    int (*callback)(void *callback_data, const Vec3 *position, float size, float progress); // as in SmokeStart
    void *callback_data;
    unsigned char stays_visible; // it does not fade when it covers too much of the view
};

struct WaterSmokeParticle {
    Vec3 position;
    float speed;
    PackedDirection direction;
    PackedTurn turn;
    signed char alpha;
    short size;
    short frame; // of its animation
    short size_grow;
    short frame_speed;
    signed char alpha_decrease;
    Color tint; // its a is how strong the smoke is
};

struct WaterDropParticle {
    Vec3 position;
    float speed;
    PackedDirection direction;
    signed char alpha;
    PackedRate angle; // in radians
    PackedRate size;
    signed char alpha_decrease;
    Color tint;
};

struct WaterfallParticle {
    Vec3 position;
    float speed;
    PackedDirection direction;
    unsigned char unk_13;
    PackedDirection side; // the axes of the place that it falls from
    PackedDirection up;
    short life_time;
    short frame; // of its animation
    unsigned char unk_1e[2];
    float frame_speed;
    float gravity;
    float size;
    float size_grow;
    PackedRate angle; // in radians
    PackedRate alpha;
    Color tint;
};

struct WaterWakeParticle {
    Vec3 position;
    PackedDirection up;
    PackedDirection forward;
    short side_offset; // As in FXPARAM_WaterWake: xDisplace
    short front_lead;
    short skew; // in radians
    PackedRate length;
    PackedRate height;
    PackedRate frame; // of its animation
    PackedRate alpha;
    PackedRate tilt; // in radians
    short tilt_end;
    short life_time;
    Color tint;
};

struct FXPDLMissileSmokeTrail : PDLSystem {
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    PDLDomainValue frame_speed;
    PDLDomainValue rise_speed;
    float rotation_speed;
    float alpha_decrease;
    Color colors[16];
    int last_color;
    int camera_relative;
    int light_scatter; // its corners have a second color, and the haze of the air is added

    FXPDLMissileSmokeTrail(int max_particles) NAMED(FXPDLMissileSmokeTrail__ctor);
    virtual ~FXPDLMissileSmokeTrail();
    // the same for a trail
    void RS_init(const FXPARAM_MissileSmokeTrail *params, const Color *colors, int color_count) NAMED(FXPDLMissileSmokeTrail__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual int RS_onOwnerGone();
    virtual void RS_preDrawUpdate();
};

struct FXPDLSurfaceSmokeTrail : PDLSystem {
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    PDLDomainValue frame_speed;
    PDLDomainValue rise_speed;
    float alpha_decrease;
    Color colors[16];
    int last_color; // below 0: they take the color of the ground instead
    int camera_relative;
    int follows_ground;
    int unk_47c;

    FXPDLSurfaceSmokeTrail(int max_particles) NAMED(FXPDLSurfaceSmokeTrail__ctor);
    virtual ~FXPDLSurfaceSmokeTrail();
    void RS_init(const FXPARAM_SurfaceDigIn *params, const Color *colors, int color_count) NAMED(FXPDLSurfaceSmokeTrail__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_moveEmitter(float seconds);
    virtual int RS_onOwnerGone();
};

// The smoke that levels and objects make. There is no table of names for its settings; they are copied into it.
struct FXPDLSmoke : PDLSystem {
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    float size;
    float size_range;
    float end_size;
    float end_size_range;
    float speed;
    float speed_range;
    float rise; // added to the height each second, times rise_scale
    float rise_scale;
    float size_scale;
    float size_scale_grow; // each second
    float size_squish_min;
    float size_squish_max;
    short rotation_min; // degrees per second
    short rotation_max;
    float frame_speed;
    float frame_speed_range;
    float alpha_decrease; // each second, at the end of its life
    const FXPARAM_Smoke *params;
    int stops_without_owner;
    int stops_looping_early; // its animation no longer starts over once its life time is over; 0: it does until it has nearly faded
    int additive_blend;
    Color start_color;
    Color end_color;
    int linked_effect; // the handle of an effect that fades with it, or -1
    int light_scatter; // its corners have a second color, and the haze of the air is added
    int drawn_count; // particles this time

    FXPDLSmoke(int max_particles) NAMED(FXPDLSmoke__ctor);
    // For classes that come from it: they set the flags themselves.
    FXPDLSmoke(int max_particles, int particle_size) : PDLSystem(particle_size, max_particles) { linked_effect = -1; }
    virtual ~FXPDLSmoke();
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual void RS_postDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual int RS_onOwnerGone();
    virtual void RS_afterMove(float seconds);
    virtual void RS_setPackedFormats();
    virtual void RS_updateView(int view);
    virtual void RS_preDrawUpdate();
    void RS_init(const Transform *transform, R3Object *object, const EffectPlace *place, const FXPARAM_Smoke *params) NAMED(FXPDLSmoke__RS_init);
};

struct FXPDLSmokeBlend : FXPDLSmoke {
    FXPDLSmokeBlend(int max_particles) NAMED(FXPDLSmokeBlend__ctor);
    virtual ~FXPDLSmokeBlend();
    virtual void RS_preDraw();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_postDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_preDrawUpdate();
};

struct FXPDLWaterSmoke : PDLSystem {
    const FXPARAM_WaterSmoke *params;
    PDLDomainDisc positions;
    PDLDomainDirVector directions;
    PDLDomainValue size;
    PDLDomainValue size_grow;
    PDLDomainValue frame_speed;
    int light_scatter; // its corners have a second color, and the haze of the air is added

    FXPDLWaterSmoke(int max_particles) NAMED(FXPDLWaterSmoke__ctor);
    virtual ~FXPDLWaterSmoke();
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
};

struct FXPDLWaterParticles : PDLSystem {
    int light_scatter; // its corners have a second color, and the haze of the air is added
    const FXPARAM_WaterParticles *params;
    PDLDomainDisc positions;
    PDLDomainDirVector directions;

    FXPDLWaterParticles(int max_particles) NAMED(FXPDLWaterParticles__ctor);
    virtual ~FXPDLWaterParticles();
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_preDrawUpdate();
};

#define WATERFALL_PLACES 64

// A part of the edge that the water falls over, from one place to the next.
struct WaterfallLine {
    unsigned char from;
    unsigned char to;
};

struct FXPDLWaterfallSpray : PDLSystem {
    const FXPARAM_WaterfallSpray *params;
    unsigned char line_count;
    Transform places[WATERFALL_PLACES]; // along the edge; velocity is the way to the next one
    WaterfallLine lines[WATERFALL_PLACES]; // a new particle takes one by chance

    FXPDLWaterfallSpray(int max_particles) NAMED(FXPDLWaterfallSpray__ctor);
    virtual ~FXPDLWaterfallSpray();
    void RS_init(int object_handle, const FXPARAM_WaterfallSpray *params) NAMED(FXPDLWaterfallSpray__RS_init);
    virtual void RS_emit(void *particle);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual void RS_setPackedFormats();
    virtual void RS_startUpdate(float seconds);
    virtual void RS_preDrawUpdate();
    virtual void RS_postDraw();
};

struct FXPDLWaterWake : PDLSystem {
    float emit_time; // from emitTime of its settings; how long it still makes new particles, in seconds; 0: no limit
    int particles_left; // it stops after that many, if above 0
    float surface; // the height of the water
    int has_surface; // there is water
    int is_scattering; // the haze of the air is added now
    const FXPARAM_WaterWake *params;

    FXPDLWaterWake(int max_particles) NAMED(FXPDLWaterWake__ctor);
    virtual ~FXPDLWaterWake();
    void RS_init(int object_handle, const FXPARAM_WaterWake *params, const Transform *place) NAMED(FXPDLWaterWake__RS_init);
    virtual void RS_emit(void *particle);
    virtual void RS_startUpdate(float seconds);
    virtual void RS_preDraw();
    virtual const Sphere *RS_getDataBounds(float *growth_scale);
    virtual int RS_onOwnerGone();
    virtual void RS_setPackedFormats();
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_preDrawUpdate();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_postDraw();
};

struct GlowParticle {
    Vec3 position;
    PackedVec3 velocity;
    short size;
    short size_speed;
    short alpha;
    short alpha_speed;
    PackedVec2 turn; // sine and cosine of its angle
    short life_time;
    Color color;
    short delay; // before it starts, in seconds
    unsigned char texture; // 0: the usual one
    int attached_to; // as in GlowSettings, also the next one
    float distance_fade;
};

// The settings of a new glow; most of it comes from an FXPARAM_GLOW.
struct GlowSettings {
    const Vec3 *position;
    const Vec3 *velocity; // 0 if it does not move
    int color; // which of glow_colors, or 3 for custom_color
    const Color *custom_color;
    float life_time;
    float size;
    float size_speed;
    float alpha_speed;
    float delay;
    float distance_fade; // how much alpha it loses for each unit of distance to the camera
    int attached_to; // handle of the effect that it moves with, or -1

    void RS_setCustomColor(const Color *new_color)
    {
        custom_color = new_color;
        color = 3;
    }

    void RS_reset()
    {
        color = 0;
        delay = 0.0f;
        distance_fade = 0.0f;
        attached_to = -1;
    }

    // One that stays where it is, in the second color (orange).
    void RS_setStill(const Vec3 *new_position, float new_life_time, float new_size, float new_size_speed, float new_alpha_speed)
    {
        position = new_position;
        life_time = new_life_time;
        size = new_size;
        size_speed = new_size_speed;
        alpha_speed = new_alpha_speed;
        velocity = 0;
        color = 1;
    }

    // The same with another color.
    void RS_setStill(const Vec3 *new_position, float new_life_time, float new_size, float new_size_speed, float new_alpha_speed, int new_color)
    {
        position = new_position;
        life_time = new_life_time;
        size = new_size;
        size_speed = new_size_speed;
        alpha_speed = new_alpha_speed;
        velocity = 0;
        color = new_color;
    }
};

struct ExploParticle {
    Vec3 position;
    Vec3 velocity;
    float size; // from the middle to an edge
    float animation_speed;
    float frame; // of its animation; below 0 it has not started yet
    PackedRate angle; // in radians
    short whole_frame;
    unsigned char create_light;
    unsigned char create_detail;
    int owner; // handle of the object that it moves with, or -1
    Vec3 owner_position; // its place from there
    int detail; // handle of the effect with its detail
    float detail_size; // at first the same as size
    // Each frame, until it returns 0. progress: 0 to 1.
    int (*callback)(void *callback_data, const Vec3 *position, float size, float progress);
    void *callback_data;
};

struct FXPARAM_L3DCustomDebris;
struct FXPARAM_ShapeDebris;
struct FXPARAM_L3DCustomExplo;
struct DebrisPiece;
struct PlacedVolume;
struct FXPARAM_FireBurst;
struct FXPARAM_FIRE_SMOKE;
struct FXPARAM_FireBurstShape;
struct FXPARAM_ScorchMark;
struct FXPARAM_Debris;
struct FXPARAM_Shockwave3DO;
struct FXPARAM_Shocksphere;
struct FXPARAM_SurfacePointSplash;
struct FXPARAM_WaterSplash;
struct FXPARAM_WaterRipple;
struct FXPARAM_WaterWake;
struct R3Object;

// The piece of debris that has hit something, for the effect of that.
struct DebrisHit {
    float size;
    int is_in_water;
};

// Where an effect starts.
struct EffectPlace {
    const Transform *transform;
    int owner; // handle of the object that it belongs to, or -1
    const Message *message; // the hit that it is for, or 0
    const DebrisHit *debris_hit; // or 0

    EffectPlace() {}

    // Only a place.
    EffectPlace(const Transform *new_transform)
    {
        transform = new_transform;
        owner = -1;
        message = 0;
        debris_hit = 0;
    }

    EffectPlace(const R3Object *object) NAMED(RS_fxAttachFromObject); // where the object is, without a hit

    void RS_set(const Transform *new_transform, int new_owner, const Message *new_message, const DebrisHit *new_debris_hit)
    {
        transform = new_transform;
        owner = new_owner;
        message = new_message;
        debris_hit = new_debris_hit;
    }

    void RS_clear()
    {
        transform = 0;
        owner = -1;
        message = 0;
        debris_hit = 0;
    }
};

struct PDLExploManager : PDLSystem {
    PDLExploManager(int max_particles) NAMED(PDLExploManager__ctor);
    virtual ~PDLExploManager();
    void RS_addL3DExplosions(R3Object *owner, const EffectPlace *place, const FXPARAM_L3DCustomExplo *params) NAMED(PDLExploManager__RS_addL3DExplosions);
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual void RS_postDraw();
    virtual void RS_setPackedFormats();
    virtual void RS_onObjectRemoved(int handle);
};

struct PDLGlowManager : PDLSystem {
    PDLGlowManager(int max_particles) NAMED(PDLGlowManager__ctor);
    virtual ~PDLGlowManager();
    void RS_add(const GlowSettings *settings, unsigned char texture) NAMED(PDLGlowManager__RS_add); // texture 0: the usual one
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    void RS_drawAll() NAMED(PDLGlowManager__RS_drawAll); // sets up the graphics chip for glows, but not their picture
    virtual void RS_setPackedFormats();
    virtual void RS_preDraw();
};

struct PDLImageGlowManager : PDLGlowManager {
    PDLImageGlowManager(int max_particles) NAMED(PDLImageGlowManager__ctor);
    virtual ~PDLImageGlowManager();
    virtual void RS_preDraw();
};

struct PDLSmokeManager : PDLSystem {
    // How fast smoke turns that has no speed of its own, in degrees per second.
    short rotation_speed_min;
    short rotation_speed_max;

    PDLSmokeManager(int max_particles) NAMED(PDLSmokeManager__ctor);
    virtual ~PDLSmokeManager();
    virtual int RS_updateParticle(void *particle, float time);
    virtual void RS_drawParticle(void *particle, u8 **cursor);
    virtual void RS_preDraw();
    virtual void RS_postDraw();
    virtual void RS_setPackedFormats();
    void RS_spawn(const Vec3 *position, float diameter, float diameter_add, float ani_speed, float ani_speed_add, float growth, float rotation_speed,
                  float delay, float start_frame, float fade_out, int color_count, const Color *colors, const Vec3 *velocity, const Vec3 *acceleration, const SmokeStart *start) NAMED(PDLSmokeManager__RS_spawn);
    static void RS_init(const int *max_particles) NAMED(PDLSmokeManager__RS_init); // what every system of smoke shares
    static void RS_getFrames(TextureObject **textures, void ***pixels, int *texture_count, int *frame_count) NAMED(PDLSmokeManager__RS_getFrames);
};

// Its numbers in 16 bits have no sign.
struct ShockwaveParticle {
    Vec3 position;
    PackedDirection side; // its own axes
    PackedDirection length;
    PackedDirection normal;
    unsigned char tint_is_range; // it goes from tint_a to tint_b
    PackedVec2 start_size; // x: the size, y: the height
    PackedVec2 end_size;
    short owner_offset[3]; // only used with an owner
    float size;
    float height;
    Color tint_a;
    Color tint_b;
    const Color *tints; // 16 of them, or 0: tint_a and tint_b
    int owner; // handle of the object that it moves with, or -1
    Curve growth; // from 0 to 1
    float fade_start; // the growth from which it fades
    float spin; // in degrees per second
    Color color;
    Vec3 velocity;

    RS_PARTICLE_TRANSFORM_FUNCTIONS
};

// Its numbers in 16 bits have no sign.
struct WaterSplashParticle {
    Vec3 position;
    PackedDirection side; // its own axes
    PackedDirection length;
    PackedDirection normal;
    unsigned char tint_is_range; // it goes from tint_a to tint_b
    PackedVec3 start_size;
    PackedVec3 end_size;
    unsigned char unk_22[0x28 - 0x22];
    Vec3 size;
    Color tint_a;
    Color tint_b;
    Curve growth; // from 0 to 1
    float fade_start; // the growth from which it fades
    Color color;
    PackedDirection direction; // that it moves to
    u16 speed;

    RS_PARTICLE_TRANSFORM_FUNCTIONS
};

// What PDLWaterSplashManager::RS_add makes a splash from.
struct WaterSplashSettings {
    Vec3 start_size;
    Vec3 end_size;
    float time; // in seconds
    float start_progress; // of the growth
    float fade_start;
    Color tint_a;
    Color tint_b;
    int tint_is_range;
};

// Its numbers in 16 bits have no sign.
struct WaterRippleParticle {
    Vec3 position;
    PackedDirection side; // its own axes
    PackedDirection length;
    PackedDirection normal;
    unsigned char tint_is_range; // it goes from tint_a to tint_b
    PackedVec2 start_size; // x: the size, y: the height
    PackedVec2 end_size;
    unsigned char unk_1e[0x24 - 0x1e];
    float size;
    float height;
    Color tint_a;
    Color tint_b;
    Curve growth; // from 0 to 1
    float fade_start; // the growth from which it fades
    Color color;
    float delay; // in seconds, before it appears
    unsigned char alpha;

    RS_PARTICLE_TRANSFORM_FUNCTIONS
};

struct ShocksphereParticle {
    Vec3 position;
    Vec3 start_shape; // its size along its own axes
    Vec3 end_shape;
    Curve growth; // from 0 to 1
    Color tint_a;
    Color tint_b;
    Color color;
    const Color *tints; // 16 of them, or 0: tint_a and tint_b
    float spin; // in degrees per second
    PackedDirection side; // its own axes
    PackedDirection length;
    PackedDirection normal;
    unsigned char tint_is_range; // it goes from tint_a to tint_b
    signed char fade_start; // the growth from which it fades
    PackedDirection spin_axis;
    unsigned char expands_and_retracts;
    unsigned char unk_67;
    Vec3 velocity;
    float texture; // goes round from 8 to 17
    float texture_speed; // how much that grows per second
    unsigned char has_animated_texture;

    RS_PARTICLE_TRANSFORM_FUNCTIONS
};

struct PDLShockwaveManager : PDLSystem {
    PDLShockwaveManager(int max_particles) NAMED(PDLShockwaveManager__ctor);
    virtual ~PDLShockwaveManager();
    static void RS_init(int max_particles) NAMED(PDLShockwaveManager__RS_init);
    virtual int RS_updateParticle(void *particle, float time);
    void RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_Shockwave3DO *params) NAMED(PDLShockwaveManager__RS_spawn);
    virtual void RS_setPackedFormats();
    virtual void RS_preDraw();
    virtual void RS_drawParticle(void *particle, u8 **cursor) NAMED(PDLShockwaveManager__RS_drawParticle);
};

struct PDLShocksphereManager : PDLSystem {
    int unk_384;

    PDLShocksphereManager(int max_particles) NAMED(PDLShocksphereManager__ctor);
    virtual ~PDLShocksphereManager();
    static void RS_init(int max_particles) NAMED(PDLShocksphereManager__RS_init);
    virtual int RS_updateParticle(void *particle, float time);
    void RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_Shocksphere *params) NAMED(PDLShocksphereManager__RS_spawn);
    virtual void RS_setPackedFormats();
    virtual void RS_preDraw();
    virtual void RS_drawParticle(void *particle, u8 **cursor) NAMED(PDLShocksphereManager__RS_drawParticle);
};

struct PDLWaterSplashManager : PDLSystem {
    PDLWaterSplashManager(int max_particles) NAMED(PDLWaterSplashManager__ctor);
    virtual ~PDLWaterSplashManager();
    static void RS_init(int max_particles) NAMED(PDLWaterSplashManager__RS_init);
    virtual int RS_updateParticle(void *particle, float time);
    void RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_WaterSplash *params) NAMED(PDLWaterSplashManager__RS_spawn);
    void RS_add(const Transform *transform, const WaterSplashSettings *settings) NAMED(PDLWaterSplashManager__RS_add);
    virtual void RS_setPackedFormats();
    virtual void RS_preDraw();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
};

struct PDLWaterRippleManager : PDLSystem {
    PDLWaterRippleManager(int max_particles) NAMED(PDLWaterRippleManager__ctor);
    virtual ~PDLWaterRippleManager();
    static void RS_init(int max_particles) NAMED(PDLWaterRippleManager__RS_init);
    virtual int RS_updateParticle(void *particle, float time);
    void RS_spawn(R3Object *owner, const EffectPlace *place, const FXPARAM_WaterRipple *params) NAMED(PDLWaterRippleManager__RS_spawn);
    virtual void RS_setPackedFormats();
    virtual void RS_preDraw();
    virtual void RS_drawParticle(void *particle, u8 **cursor);
};

// What an effect has for all its particles together; manager is 0 if the level does not need it.
struct PDLExploGlobals {
    PDLExploManager *manager;
    TextureObject flash_texture; // of the usual glows
};

// The same for smoke.
struct PDLSmokeGlobals {
    TextureFile *file; // with all of them
    TextureObject textures[20]; // the frames of the animation of smoke
    void *pixels[20]; // of each of them
    int unk_2d4;
    PDLSmokeManager *manager;
};

// The pictures of smoke, as PDLSmokeManager::RS_getFrames gives them.
struct SmokePictures {
    TextureObject *textures; // the frames of the animation
    void **pixels; // of each of them
    int texture_count;
    int frame_count; // 7 for some
};

// The same with one more picture for another effect.
struct SmokePicturesAndMore {
    SmokePictures smoke;
    TextureObject texture;
};

// The pictures of electric sparks and of the blobs of a concussion.
struct DischargePictures {
    int is_loaded;
    TextureFile *spark_file; // with all of the sparks
    TextureObject spark_textures[8]; // the frames of the animation
    void *spark_pixels[8]; // of each of them
    TextureFile *blob_file;
    TextureObject blob_textures[6];
    void *blob_pixels[6];
};

struct GlowPicture {
    TextureObject texture;
    void *pixels; // of it
};

struct PDLGlowGlobals {
    PDLGlowManager *manager;
    GlowPicture pictures[1]; // of glows with a number of a texture that is not 0
    PDLImageGlowManager *image_manager; // for those
};

// What the twisters share.
struct TwisterGlobals {
    enum { SINE_QUARTER = 180, SINE_COUNT = 5 * SINE_QUARTER + 4 }; // a quarter of a turn more, so that the cosines are in it too

    TextureObject texture;
    float *sines; // of every half degree
};

// What the generic sparks have.
struct SparkGlobals : TextureObject {
    const Color (*palettes)[16]; // 8 of them, for the life of a spark
    // Frames of the game (Global_800A0908::frame) from which on there may be another one.
    unsigned int next_glow_frame;
    unsigned int next_flash_frame; // of a hit by a player
    unsigned int next_frame; // sparks that are not from a player
    unsigned int last_frame; // when the last ones were made
};

// The pictures that explosions and others use, and what explosions and glows have.
struct FXeventGlobals {
    int is_loaded;
    TextureFile *file; // with all frames of an explosion
    TextureObject textures[39]; // these frames; RS_fxTextureGet gives one of the first 25
    void *explosion_pictures[39]; // the pixels of each frame of an explosion
    SmokePictures smoke;
    PDLExploGlobals explosions;
    PDLGlowGlobals glows;
};

enum { DEBRIS_FIRST_ASTEROID = 14 }; // the number of the first piece of an asteroid in DebrisModels

// The models of debris. All of them are drawn out of one bundle.
struct DebrisModels {
    MiniInstance *models[7]; // "DebrisGeneral01" and so on
    MiniInstance *small_models[7]; // "DebrisGeneralSmall01"
    VegetationBundle *bundle;
    FXPDLDebrisManager *manager;
    MiniInstance *asteroid_models[6]; // "DebrisAsteroid01"
    float radius[20]; // of all these models
};

// What RS_leavesCreate sets up for the leaves.
struct PDLLeafGlobals {
    FXPDLLeaves *leaves;
    TextureObject texture;
    Material material;
};

struct PDLShockwaveGlobals {
    PDLShockwaveManager *manager;
    MiniInstance *model; // its model, as in R3Object::model_handle
    VegetationBundle *bundle; // the same model for drawing; RS_modelBundleFree frees it
};

struct PDLShocksphereGlobals {
    PDLShocksphereManager *manager;
    MiniInstance *model; // its model, as in R3Object::model_handle
    VegetationBundle *bundle; // the same model for drawing; RS_modelBundleFree frees it
    Material material;
};

struct PDLWaterSplashGlobals {
    PDLWaterSplashManager *manager;
    MiniInstance *model; // its model, as in R3Object::model_handle
    VegetationBundle *bundle; // the same model for drawing
};

enum { WATER_WAKE_FRAMES = 6 };

// The pictures of FXPDLWaterWake.
struct PDLWaterWakeGlobals {
    TextureFile *file; // with all of them
    TextureObject textures[WATER_WAKE_FRAMES]; // the frames of its animation
    void *pixels[WATER_WAKE_FRAMES]; // of each of them
};

struct PDLWaterRippleGlobals {
    PDLWaterRippleManager *manager;
    MiniInstance *model; // its model, as in R3Object::model_handle
    VegetationBundle *bundle; // the same model for drawing
};

// What RS_fxSpawnCrashSmoke makes the smoke of something that crashes or burns from.
struct CrashSmokeParams {
    int object_handle; // that the smoke belongs to, or -1
    float release_per_second; // how many particles
    float size; // at the start
    float size_random; // up to so much more
    float growth; // how much bigger it gets while it lives, as a part of size
    float frame_speed; // of its animation: the faster, the shorter it lives
    float frame_speed_random; // up to so much more
    float emit_angle_min;
    float emit_angle_max;
    float emit_radius_min;
    float emit_radius_max;
    float speed_min;
    float speed_max;
    const Color *color_1;
    const Color *color_2; // or 0
    float rise_min;
    float rise_max;
};

// How a puff of smoke starts.
struct SmokeStart {
    unsigned char stays_visible; // as in ManagedSmokeParticle
    int (*callback)(void *callback_data, const Vec3 *position, float size, float progress); // as in ExploParticle; or 0
    void *callback_data;
    float age; // in seconds: how much of its life is over already

    SmokeStart()
    {
        stays_visible = 0;
        callback = 0;
        callback_data = 0;
        age = 0.0f;
    }
};

// The list of all effects: their handles, their limits and the order in which they are drawn.
struct PDLManager {
    static int RS_makeRoom() NAMED(PDLManager__RS_makeRoom); // makes room for a new system; returns whether it could
    static int RS_reserveSlot(int priority) NAMED(PDLManager__RS_reserveSlot); // reserves a slot and returns the new id, or -1. priority is not used
    static void RS_add(int id, PDLSystem *system, int priority, int draw_type) NAMED(PDLManager__RS_add); // enters a system
    static void RS_update(float seconds) NAMED(PDLManager__RS_update); // updates all systems
    static void RS_freeNodes() NAMED(PDLManager__RS_freeNodes); // frees the nodes of the systems that are gone
    static void RS_updatePriority(PDLSystem *system) NAMED(PDLManager__RS_updatePriority); // moves it in the list after a change of its priority
    // deletes all for which this function does not return 0
    static void RS_deleteIf(int (*should_delete)(PDLSystem *system)) NAMED(PDLManager__RS_deleteIf);
    static void RS_deleteAttached(int handle) NAMED(PDLManager__RS_deleteAttached); // an object is gone: deletes the systems that move with it
    static void RS_stopAttached(int handle) NAMED(PDLManager__RS_stopAttached); // the systems that move with this object make no new particles
    // allows systems over the limits, or no longer; can be used several times
    static void RS_setCreateOverride(int is_allowed) NAMED(PDLManager__RS_setCreateOverride);
    static void RS_free() NAMED(PDLManager__RS_free); // deletes all
    static void RS_takeOut(int id) NAMED(PDLManager__RS_takeOut); // takes a system out; called by its destructor
    static void RS_init(const PDLManagerParams *params) NAMED(PDLManager__RS_init); // starts the manager with these limits
    // Draws all systems in the right order. pass: 1: only those for the targeting computer, before the landscape and most other things;
    // 0: all others. is_only_mark: draws nothing, only takes away the mark of RS_update in the frame's memory.
    static void RS_draw(int pass, int is_only_mark) NAMED(PDLManager__RS_draw);
    static PDLSystem *RS_getPtrById(int effect) NAMED(PDLManager__RS_getPtrById); // finds an effect by its handle; 0 if it is over
    // Removes an effect: at once if it may be, else as soon as its particles are gone. Returns whether it was removed at once.
    static int RS_remove(int effect) NAMED(PDLManager__RS_remove);
};

extern "C" {

// Adds one puff of smoke to smoke_globals.manager, if there is one and it has room. The names of its numbers come from FXPARAM_EXPLO_ARRAY: those that
// end in add are the most that is added at random, ani_speed is in frames per second. color_count: how many colors it goes through; may be 0.
void RS_fxSpawnSmokePuff(const Vec3 *position, float diameter, float diameter_add, float growth, float ani_speed, float ani_speed_add, float start_frame,
    float delay, float fade_out, int color_count, const Color *colors, const Vec3 *velocity, const Vec3 *acceleration);
// Both make a splash of water for object; without one, where place says.
void RS_fxSpawnWaterParticles(R3Object *object, const EffectPlace *place, const FXPARAM_WaterParticles *params);
void RS_fxSpawnWaterSplash(R3Object *object, const EffectPlace *place, const FXPARAM_WaterSplash *params);
void RS_explosionRemoveWithOwner(void *particle); // removes an explosion (ExploParticle) if its owner is explosion_removed_owner
// Both throw the debris of an object that is destroyed. The second one starts it all over the shape of its model.
void RS_fxSpawnDebris(R3Object *object, const EffectPlace *place, const FXPARAM_Debris *params);
void RS_fxSpawnShapeDebris(R3Object *object, const EffectPlace *place, const FXPARAM_ShapeDebris *params);
// Makes fire with smoke at an object, where something was hit, or at a place. is_allocated: params is freed with the effect. points_up: whatever way
// the object turns, also for the trails of a ship in space. Returns its handle, or -1.
int RS_fxSpawnFireSmoke(R3Object *object, const EffectPlace &place, const FXPARAM_FIRE_SMOKE *params, int is_allocated, int points_up);
void RS_fxSpawnFireBurstShape(R3Object *object, const EffectPlace *place, const FXPARAM_FireBurstShape *params); // several from places all over the object's model
void RS_fxSpawnScorchMark(R3Object *object, const EffectPlace *place, const FXPARAM_ScorchMark *params); // a burnt place on the ground below, or where it was hit
// Makes an explosion. object: may be 0. params: an FXPARAM_EXPLO_AT_CLSN_P if it is at the place of a hit, else an FXPARAM_EXPLO_AT_OBJ_CENTER.
void RS_fxSpawnExplosions(R3Object *object, const EffectPlace &place, const void *params, int is_at_hit);
void RS_twisterSetStrength(int effect, float strength); // how strong a twister is, from 0 to 1
void RS_fxSpawnWaterRipple(R3Object *object, const EffectPlace *place, const FXPARAM_WaterRipple *params); // the same for a ripple
// PDLWaterSplashManager::RS_add for the level's manager, if there is one
void RS_waterSplashAdd(const Transform *transform, const WaterSplashSettings *settings);
// Makes the streaks of an explosion, unless no view sees them. Returns the effect's handle, or -1.
// The settings of those streaks, all of them for a size of 1. scale: how big it is.
int RS_fxSpawnExploStreak(const Vec3 *position, const FXPARAM_ExploStreak *params, float scale);
extern const Color glow_colors[3]; // of glows
// Sets it up from its settings.
int RS_fxSpawnTwister(R3Object *object, const EffectPlace *place, const FXPARAM_TwisterTest *params); // makes a twister. Returns the effect's handle, or -1
void RS_fxSpawnWaterSmoke(R3Object *object, const EffectPlace *place, const FXPARAM_WaterSmoke *params); // makes smoke of water
int RS_fxSpawnCustomSparks(R3Object *object, const EffectPlace &place, const FXPARAM_L3DCustomSparks *params); // makes sparks. Returns the effect's handle, or -1
// Make fire with smoke or fire alone, for something that burns and flies. They return the effect's handle, or -1. rises: it goes up, not in a random direction.
int RS_fxSpawnFireSmokeAt(const Vec3 *position, const FXPARAM_FIRE_SMOKE *params, int rises);
int RS_fxSpawnFireBurst(R3Object *object, const EffectPlace *place, const FXPARAM_FireBurst *params, int is_allocated, const Vec3 *velocity, float gravity);
int RS_fxSpawnFireBurstAt(const Vec3 *position, const FXPARAM_FireBurst *params, const Vec3 *velocity, float gravity); // a burst of fire that moves
void RS_pdlSetData(int effect, const void *data); // sets the data of the effect with this handle: any settings that start with PDL_DATA_FIELDS
// Works out how much debris an object makes: returns 0 for none.
int RS_newDebrisCountPieces(R3Object *object, const FXPARAM_FinalDebris *settings, PlacedVolume **volumes, int *volume_count, float *total_volume, float *max_scale);
int RS_shapeDebrisCountPieces(R3Object *object, const FXPARAM_ShapeDebris *settings, PlacedVolume **volumes, int *volume_count, float *total_volume, float *max_scale); // for older debris
void RS_fxSpawnExhaustPlasmaBlobs(int object_handle); // gives an object such blobs
// Fills the volumes with pieces of debris. matrix: turns their directions, or 0.
// The same for FXPDLDebris. velocity: is added to that of each piece; boost: only to its height, with gravity.
int RS_fxL3DDebris(const Transform *transform, const Transform *box, const FXPARAM_L3DCustomDebris *params);
// Whether any view sees an effect with these bounds, and a camera is within range of it (0: that does not matter).
int RS_fxBoundsAreSeenAt(const Vec3 *position, const BSphere *bounds, float range);
// Sets up smoke from the ground from its settings. colors: color_count of them, 0: none; color_count -1: those of the settings.
void RS_fxSpawnSurfaceSmoke(const Message *message, const Color *colors, int color_count, float speed, const FXPARAM_SurfaceDigIn *params);
void RS_fxSpawnDirtSplash(const Message *message, const FXPARAM_SurfacePointSplashScale *scale, float size, int color_source);
void RS_fxSpawnDebrisDirtSplash(R3Object *object, const EffectPlace *place, const FXPARAM_SurfacePointSplashScale *scale);
// Tell the world that a piece of debris has hit it.
// The same, and leave a mark there, unless the piece did that a moment ago.
float RS_fxGetLowestHeight(); // the height below which pieces of debris disappear, if the ground does not matter
void fn_7F514810(); // does nothing
void RS_fxDebrisFree(); // frees them
void RS_fxDebrisInit(const DebrisManagerSettings *settings); // loads the models of debris and makes the FXPDLDebrisManager
// Three of the choices of FXPDLNewDebris::RS_chooseModel, as numbers of DebrisModels: 0 to 6 are DebrisGeneral, 7 to 13 DebrisGeneralSmall and 14 to 19 DebrisAsteroid.
extern unsigned char large_twisted_debris_models[5]; // large twisted metal: 0, 1, 4, 5 and 6
extern unsigned char small_round_debris_models[3]; // small round metal: 8, 12 and 13
extern unsigned char small_twisted_debris_models[4]; // small twisted metal: 7, 9, 10 and 11
// Sets how fast a piece of debris turns: faster the faster it flies, or a speed of its own.
#define RS_SET_SPIN_SPEED(particle, is_by_speed, by_speed_scale, own_speed) \
    do { \
        float new_spin_speed; \
        if (is_by_speed) \
            new_spin_speed = -(by_speed_scale); \
        else \
            new_spin_speed = (own_speed); \
        (particle)->spin_speed = new_spin_speed; \
    } while (0)
// Called for each piece of debris that is left when its effect ends: they remove the trail that it pulls, and its model.
void FXPDLBDroidDebris__RS_freeParticle(void *particle); // of FXPDLBDroidDebris
void FXPDLDebris__RS_freeParticle(void *particle); // of FXPDLDebris
void FXPDLAsteroidDebris__RS_freeParticle(void *particle); // of FXPDLAsteroidDebris; does nothing
void FXPDLNewDebris__RS_freeParticle(void *particle); // of FXPDLNewDebris
// Make their light, with lightSetting.
void RS_materialRestoreState(int unk_r3); // sets the graphics chip back to the usual settings after an effect; 1: all stages, 0: only those that were in use
// The same for any manager; also smoke that hits something. rotation_speed: in degrees per second, or SMOKE_RANDOM_ROTATION and above.
#define SMOKE_RANDOM_ROTATION 100000.0f
extern Color default_smoke_color; // of smoke that gets none
extern int last_effect_handle; // the handle of the effect that was started last, or -1
// Changes the color of a new particle to suit the level. kind: a VfxColorEffect; message: a hit on the ground, whose place is used then, or 0.
int RS_vfxColorGetAtHit(Color *color, int kind, const Message *message); // returns what RS_vfxColorGet returns
int RS_fxBoundsAreSeen(const Transform *place, const BSphere *sphere, float range); // whether any view sees this sphere at the place, and is within range
int RS_sphereIsInSeenRoom(const Sphere *sphere); // whether any view sees one of the rooms that a sphere is in; 1 if there are no rooms
// Whether any view sees a sphere, and the nearest camera is within range of it (0: that does not matter).
int RS_visibleWithinRange(const Sphere *sphere, float range);
int RS_fxSpawnCrashSmoke(const CrashSmokeParams *params, const Transform *place); // place: if there is no object, else 0. Returns the effect's handle, or -1

struct FXPARAM_BreakingGlass;
int RS_fxSpawnBreakingGlass(R3Object *object, const Transform *place, const Message *message, const FXPARAM_BreakingGlass *params); // the splinters of a window that breaks. Returns the effect's handle, or -1
extern const FXPARAM_WaterRipple fxparam_dagobah_swamp_creature_ripples;
// Starts the wake of an object on the water; place: where it is on the object. Returns the effect's handle, or -1.
int RS_fxSpawnWaterWake(int object_handle, const Transform *place, int unk_r5, const FXPARAM_WaterWake *params);
extern const FXPARAM_WaterWake fxparam_dagobah_swamp_creature_tail_wake;

extern FXeventGlobals fx_textures;
extern DischargePictures electric_pictures;
extern SmokePicturesAndMore dirt_pictures; // of FXPDLSurfaceSmokeTrail, and of dirt and water that is thrown up
extern SmokePicturesAndMore missile_smoke_pictures; // of FXPDLMissileSmokeTrail, and of FXPDLExhaustPlasmaBlobs
extern SmokePictures waterfall_spray_pictures; // of FXPDLWaterfallSpray
extern SmokePictures water_smoke_pictures; // of FXPDLWaterSmoke
extern int explosion_removed_owner; // for RS_explosionRemoveWithOwner: the handle of the object that is gone, and the manager
extern PDLExploManager *explosion_removing_manager;
void RS_fxTexturesFree(); // frees them
void RS_fxTexturesLoad(const int *max_explosions); // loads the pictures of explosions and glows, and makes the managers for them
void RS_fxElectricInit(const int *unk_r3); // loads the pictures of electric sparks and of the blobs of a concussion; it does not use the number
TextureObject *RS_fxTextureGet(int picture); // one of the first 25 textures of fx_textures
extern TextureObject craft_dust_texture; // of the dust below a craft
extern TextureObject water_drop_texture; // of FXPDLWaterParticles
extern SparkGlobals spark_globals;
// From white over orange and brown to black: the light of an explosion in the frames 1 to 16 of its animation, and sparks whose settings have no palette.
extern const Color explosion_light_colors[16];
extern TwisterGlobals twister_globals;
extern PDLWaterWakeGlobals water_wake_pictures;
extern Vec3 water_wake_corners[4]; // the corners of a half of a wake, before it gets its size; the last one is moved ahead by frontLead
extern int missile_smoke_light_scatter; // the light_scatter of the FXPDLMissileSmokeTrail, FXPDLSmoke, FXPDLSmokeBlend, FXPDLWaterParticles and FXPDLWaterSmoke that is drawn now
extern int smoke_light_scatter;
extern int smoke_blend_light_scatter;
extern int water_particles_light_scatter;
extern int water_smoke_light_scatter;
const PDLFog *RS_vfxFogGet(int kind); // one of the fogs for effects, or 0 if that one is off
extern PDLSmokeGlobals smoke_globals;
// Gives the pictures of smoke, which the level loads once for all effects.
extern PDLGlowGlobals glow_globals;
extern SpaceStuffGlobals space_stuff_globals;
extern Color space_stuff_colors[4]; // of the particles of space: the front and the tail of the usual ones, then those of the others
extern const Color default_space_stuff_colors[4]; // the same for a level that has none of its own
extern const Color indoor_portal_smoke_color; // of the smoke that RS_fxSpawnIndoorPortalHit makes
extern Color fire_burst_color; // of a burst of fire without tints
extern TextureObject explo_streak_texture; // of the streaks of explosions
void RS_modelBundleFree(VegetationBundle *bundle); // frees the bundle of the next two, and gives its models back their own vertices
// The type of object that a kind of debris hits, or flies through: of the parts of battle droids, of glass, and of other debris.
extern const int bdroid_debris_hit_types, glass_hit_types, debris_hit_types, new_debris_hit_types;
extern const char *const glass_texture_names[4]; // the names of the next ones
extern GlassPictures glass_pictures;
extern Color glass_color; // of the splinters of glass; their alpha is their own
extern DebrisModels debris_models;
// The colors of the models of effects that have only one: FXPDLDebris, FXPDLDebrisManager, FXPDLAsteroidDebris, leaves, shock waves, water splashes and ripples.
extern PDLLeafGlobals leaf_globals;
struct FXPARAM_TreeLeaf;
void RS_fxSpawnLeaf(const Vec3 *position, const Transform *owner, const FXPARAM_TreeLeaf *params); // a leaf flies away from a tree that owner passes, if there is room
void RS_fxLeavesFree(); // removes what they need
extern const FXPARAM_TreeLeaf fxparam_tree_leaf;
extern Color debris_model_color;
extern Color debris_default_color; // of FXPDLDebrisManager's pieces without a color of their own
extern Color debris_mark_color_a; // the two colors of the marks that the pieces of FXPDLDebrisManager leave
extern Color debris_mark_color_b;
extern Color debris_manager_model_color;
extern Color asteroid_debris_model_color;
extern Color leaf_model_color;
extern Color shockwave_model_color;
extern Color shocksphere_model_color;
extern Color water_splash_model_color;
extern Color water_ripple_model_color;
enum { VFX_FOG_EXPLOSION, VFX_FOG_GLOW, VFX_FOG_SMOKE, VFX_FOG_FIRE, VFX_FOG_SPARKS, VFX_FOG_COUNT };
extern PDLFog vfx_fogs[VFX_FOG_COUNT]; // the fogs for effects
extern const char *const vfx_fog_names[VFX_FOG_COUNT]; // their names in the registry, under vfxFog
void RS_vfxFogLoadParams(); // reads them
extern PDLShockwaveGlobals shockwave_globals;
extern const Color default_shockwave_tints[16]; // of a shock wave without its own tints
extern PDLShocksphereGlobals shocksphere_globals;
extern PDLWaterSplashGlobals water_splash_globals;
extern PDLWaterRippleGlobals water_ripple_globals;

// Fills in where an effect starts: at an object, which may be 0, or 0 if that is new and has no place yet. message: the hit, or 0.
EffectPlace *RS_fxSourceInit(EffectPlace *place, const R3Object *object, const Message *message);
// Make effects of their manager: at an object, which may be 0, or at a place.
void RS_fxAttachToObject(R3Object *owner, const EffectPlace &place, const FXPARAM_EXPLO_CLUSTER *params);
void RS_particleMgrStartAttached(PDLExploManager *manager, R3Object *owner, const EffectPlace *place, const FXPARAM_EXPLO_CLUSTER *params);
void RS_fxSpawnCustomExplo(R3Object *owner, const EffectPlace *place, const FXPARAM_L3DCustomExplo *params); // the same for this kind
// Adds an explosion. owner: handle of the object that it moves with, or -1. The diameter is in units, the speed in frames of its
// animation, the rotation in degrees per second; each of them can have a random part. callback may be 0.
// Adds an explosion that turns slowly. owner: a handle, or -1.
int RS_fxSpawnPlumeExplo(const Transform *place, float extra_time); // an explosion with pieces of fire that fly away; returns its handle, or -1
void RS_fxSpawnExplo(int owner, const Vec3 *position, float diameter, float diameter_add, float speed, float speed_add, float delay,
                     bool create_light, bool create_glow);
// The same with a rotation of its own, and with the detail of the explosion if wanted.
void RS_fxSpawnExploWithRotation(int owner, const Vec3 *position, float diameter, float diameter_add, float speed, float speed_add, int rotation_min, int rotation_max,
                 float delay, bool create_light, bool create_glow, bool create_detail);
void RS_explosionAdd(PDLExploManager *manager, int owner, const Vec3 *position, float diameter, float diameter_add, float speed,
                 float speed_add, int rotation_min, int rotation_max, float delay, bool create_light, bool create_detail, bool create_glow,
                 int (*callback)(void *callback_data, const Vec3 *position, float size, float progress), void *callback_data);
void RS_glowAdd(const GlowSettings *settings); // adds a glow

// A random velocity, as a direction and a speed in 16 bits; matrix turns it, and it points away from outward_from if there is one. Returns the speed.
float PDLDomainDirVector__RS_getPackedRandomDirection(PDLDomainDirVector *domain, signed char *x, signed char *y, signed char *z, short *speed, Matrix34 matrix,
                  const Vec3 *outward_from);
float RS_landscapeGetLowestHeight(); // the lowest height of the landscape, where falling leaves disappear; 0 without a landscape
void RS_fxSpaceStuffInit(); // before the first one is made: no view has any, and the colors come from the registry of the level
void RS_fxSpawnSpaceStuff(int view, const Vec3 *direction); // makes the one of a view
void RS_fxSpaceStuffFree(); // removes all of them
void RS_fxSpaceStuffUpdate(float seconds); // moves all of them; every frame
void RS_bitsSet(PDLBits *bits, u16 index); // sets one
float RS_camerasGetNearestZoomedDistance(const Vec3 *position); // how far away the nearest camera is, made shorter by its zoom

extern const Color plasma_blob_color_a; // new plasma blobs have a color between these two
extern const Color plasma_blob_color_b;

}

extern "C" int RS_fxWaterfallSprayIsAllowed(); // whether a waterfall may have its effect now: always, except in the second part of level 23

#endif

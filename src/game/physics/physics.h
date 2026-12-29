#ifndef PHYSICS_H
#define PHYSICS_H

// Particles, the springs between them, the forces that move them, and the objects in their way.

#include "system/array.h"
#include "models/model.h"
#include "math/vector.h"

struct PHYSICScollisionObject;

// One vector for each particle.
struct PHYSICSlargeVector {
    Vec3 *items;
    unsigned int count;

    PHYSICSlargeVector(unsigned int count) NAMED(PHYSICSlargeVector__ctor);
    virtual ~PHYSICSlargeVector();

    Vec3 &operator[](unsigned int index) { return items[index]; }
    const Vec3 &operator[](unsigned int index) const { return items[index]; }

    unsigned int RS_getCount() const { return count; }

    void RS_clear() NAMED(PHYSICSlargeVector__RS_clear); // makes it all 0
    void RS_resize(unsigned int new_count, int keeps_items) NAMED(PHYSICSlargeVector__RS_resize);
    // Becomes (a + b) * one number of scales for each particle. axis: which of the three numbers. Returns 0 if the sizes differ.
    int RS_setScaledSum(const PHYSICSlargeVector &a, const PHYSICSlargeVector &b, const PHYSICSlargeVector &scales, unsigned int axis) NAMED(PHYSICSlargeVector__RS_setScaledSum);
    // Becomes (a - b) * scale. Returns 0 if the sizes differ.
    int RS_setScaledDifference(const PHYSICSlargeVector &a, const PHYSICSlargeVector &b, float scale) NAMED(PHYSICSlargeVector__RS_setScaledDifference);
    // Becomes start + direction * scale.
    void RS_setAlong(const PHYSICSlargeVector &start, const PHYSICSlargeVector &direction, float scale) NAMED(PHYSICSlargeVector__RS_setAlong);
};

// A spring that pulls one number.
struct PHYSICSspring1D {
    float unk_0;
    float unk_4;
    float unk_8;
    float unk_c;
    float unk_10;
    float unk_14;
    float unk_18;
    float unk_1c;
    float unk_20;

    PHYSICSspring1D(float new_unk_0 = 1.0f, float new_unk_4 = 1.0f, float new_unk_8 = 1.0f, float new_unk_c = 0.0f, float new_unk_10 = 1.0f,
                    float new_unk_14 = 0.0f, float new_unk_18 = 1.0f, float new_unk_1c = 0.0f, float new_unk_20 = 0.0f)
        : unk_0(new_unk_0), unk_4(new_unk_4), unk_8(new_unk_8), unk_c(new_unk_c), unk_10(new_unk_10), unk_14(new_unk_14), unk_18(new_unk_18),
          unk_1c(new_unk_1c), unk_20(new_unk_20)
    {
    }
    virtual ~PHYSICSspring1D();
};

// Where a particle touches a collision object.
struct PHYSICScollision {
    unsigned short index; // of the particle
    const PHYSICScollisionObject *object;
    Vec3 normal;
    float depth; // how far it is inside
    float time; // when it gets there: 0 is the start of its way, 1 the end

    void RS_reset()
    {
        index = 0;
        object = 0;
        normal.RS_clear();
        depth = 0.0f;
        time = 1.0f;
    }
};

// Two particles that are connected.
struct PHYSICSedge {
    unsigned char particle_a;
    unsigned char particle_b;
};

// The base class: one that nothing touches.
struct PHYSICScollisionObject {
    Vec3 box_low; // a box around the object
    Vec3 box_high;
    int has_box; // whether RS_updateBox has worked it out
    float friction;
    float bounce; // 0: a particle stops at the surface, 1: it flies away as fast as it came
    Vec3 position;
    Vec3 velocity;
    int is_enabled;
    int unk_40;
    int unk_44;
    int unk_48;
    int unk_4c;

    PHYSICScollisionObject() NAMED(PHYSICScollisionObject__ctor);
    virtual ~PHYSICScollisionObject();
    virtual int RS_isPointNear(const Vec3 &point, float margin) const; // whether it is inside, or at most this far outside
    virtual int RS_boxIntersects(const Vec3 &low, const Vec3 &high) const; // whether another box touches the box around the object
    // Whether a point is inside. always_sets: sets collision also if it is not, with a depth of 0.
    virtual int RS_pointIntersects(const Vec3 &point, PHYSICScollision &collision, int always_sets) const;
    virtual int RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const;
    virtual void RS_updateBox(float seconds); // seconds: always 0, and no class uses it
    // Looks where the particles run into the object in this time. Each one that does so earlier than what is in collisions gets a new entry there.
    virtual int RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                                  PHYSICScollision *collisions) const;
    // Lets the ends of the edges that run into the object bounce off it.
    virtual int RS_collideEdges(float seconds, const Array<PHYSICSedge> &edges, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
                                PHYSICSlargeVector &velocities) const;
    virtual int obj_unk_48() const;
    virtual int RS_pushOut(float strength, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &points);
    // Where a line goes into the object and out of it, as times its direction.
    virtual int RS_findLineTimes(const Vec3 &start, const Vec3 &direction, float &enter_time, float &leave_time) const;
    virtual void RS_move(const Vec3 &distance);
    virtual void RS_rotate(const Quaternion &rotation);
    virtual const Vec3 &RS_getPosition() const NAMED(PHYSICScollisionObject__RS_getPositionConst);
    virtual Vec3 &RS_getPosition() NAMED(PHYSICScollisionObject__RS_getPosition);
    virtual void RS_setPosition(const Vec3 &new_position) NAMED(PHYSICScollisionObject__RS_setPosition);
    virtual const Vec3 &RS_getVelocity() const NAMED(PHYSICScollisionObject__RS_getVelocity);
    virtual void RS_setVelocity(const Vec3 &new_velocity) NAMED(PHYSICScollisionObject__RS_setVelocity);
    virtual void RS_draw(float seconds); // does nothing in any class
};

// Whether two boxes touch.
inline int RS_boxesTouch(const Vec3 &low_a, const Vec3 &high_a, const Vec3 &low_b, const Vec3 &high_b)
{
    if (low_a.u.values[0] > high_b.u.values[0] || low_b.u.values[0] > high_a.u.values[0])
        return 0;
    if (low_a.u.values[1] > high_b.u.values[1] || low_b.u.values[1] > high_a.u.values[1])
        return 0;
    if (low_a.u.values[2] > high_b.u.values[2] || low_b.u.values[2] > high_a.u.values[2])
        return 0;
    return 1;
}

// The smallest box that holds two points.
inline void RS_boxAround(Vec3 &low, Vec3 &high, const Vec3 &a, const Vec3 &b)
{
    if (a.u.values[0] < b.u.values[0]) {
        low.u.values[0] = a.u.values[0];
        high.u.values[0] = b.u.values[0];
    } else {
        low.u.values[0] = b.u.values[0];
        high.u.values[0] = a.u.values[0];
    }
    if (a.u.values[1] < b.u.values[1]) {
        low.u.values[1] = a.u.values[1];
        high.u.values[1] = b.u.values[1];
    } else {
        low.u.values[1] = b.u.values[1];
        high.u.values[1] = a.u.values[1];
    }
    if (a.u.values[2] < b.u.values[2]) {
        low.u.values[2] = a.u.values[2];
        high.u.values[2] = b.u.values[2];
    } else {
        low.u.values[2] = b.u.values[2];
        high.u.values[2] = a.u.values[2];
    }
}

// It has no ends.
struct PHYSICScollisionCylinder : PHYSICScollisionObject {
    float radius;
    Vec3 axis; // 1 long

    PHYSICScollisionCylinder() NAMED(PHYSICScollisionCylinder__ctor);
    virtual ~PHYSICScollisionCylinder();
    virtual int RS_isPointNear(const Vec3 &point, float margin) const NAMED(PHYSICScollisionCylinder__RS_isPointNear);
    virtual int RS_boxIntersects(const Vec3 &low, const Vec3 &high) const NAMED(PHYSICScollisionCylinder__RS_boxIntersects);
    virtual int RS_pointIntersects(const Vec3 &point, PHYSICScollision &collision, int always_sets) const NAMED(PHYSICScollisionCylinder__RS_pointIntersects);
    virtual int RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const NAMED(PHYSICScollisionCylinder__RS_lineIntersects);
    virtual void RS_updateBox(float seconds) NAMED(PHYSICScollisionCylinder__RS_updateBox);
    virtual int RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                                  PHYSICScollision *collisions) const NAMED(PHYSICScollisionCylinder__RS_findCollisions);
    virtual int RS_collideEdges(float seconds, const Array<PHYSICSedge> &edges, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
                                PHYSICSlargeVector &velocities) const NAMED(PHYSICScollisionCylinder__RS_collideEdges);
    virtual int RS_findLineTimes(const Vec3 &start, const Vec3 &direction, float &enter_time, float &leave_time) const NAMED(PHYSICScollisionCylinder__RS_findLineTimes);
    virtual void RS_move(const Vec3 &distance) NAMED(PHYSICScollisionCylinder__RS_move);
    virtual void RS_rotate(const Quaternion &rotation);
    virtual void RS_draw(float seconds);
    virtual int RS_pushOut(float strength, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &points);
};

// Everything on one side of a flat surface.
struct PHYSICScollisionPlane : PHYSICScollisionObject {
    Vec3 normal; // 1 long
    float distance; // from the surface to the middle of the world, along the normal

    void RS_setPlane(const Vec3 &direction, const Vec3 &place) // the surface goes through place, at right angles to direction
    {
        RS_setPosition(place);
        normal = direction;
        distance = -place.RS_dot(direction);
    }

    virtual ~PHYSICScollisionPlane();
    virtual int RS_isPointNear(const Vec3 &point, float margin) const NAMED(PHYSICScollisionPlane__RS_isPointNear);
    virtual int RS_boxIntersects(const Vec3 &low, const Vec3 &high) const NAMED(PHYSICScollisionPlane__RS_boxIntersects);
    virtual void RS_move(const Vec3 &distance) NAMED(PHYSICScollisionPlane__RS_move);
    virtual void RS_rotate(const Quaternion &rotation) NAMED(PHYSICScollisionPlane__RS_rotate);
    virtual void RS_draw(float seconds);
};

struct PHYSICScollisionSphere : PHYSICScollisionObject {
    float radius;

    PHYSICScollisionSphere() NAMED(PHYSICScollisionSphere__ctor);
    virtual ~PHYSICScollisionSphere();
    virtual int RS_isPointNear(const Vec3 &point, float margin) const NAMED(PHYSICScollisionSphere__RS_isPointNear);
    virtual int RS_boxIntersects(const Vec3 &low, const Vec3 &high) const NAMED(PHYSICScollisionSphere__RS_boxIntersects);
    virtual int RS_pointIntersects(const Vec3 &point, PHYSICScollision &collision, int always_sets) const NAMED(PHYSICScollisionSphere__RS_pointIntersects);
    virtual int RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const NAMED(PHYSICScollisionSphere__RS_lineIntersects);
    virtual void RS_updateBox(float seconds) NAMED(PHYSICScollisionSphere__RS_updateBox);
    virtual int RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                                  PHYSICScollision *collisions) const NAMED(PHYSICScollisionSphere__RS_findCollisions);
    virtual int RS_collideEdges(float seconds, const Array<PHYSICSedge> &edges, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
                                PHYSICSlargeVector &velocities) const NAMED(PHYSICScollisionSphere__RS_collideEdges);
    virtual void RS_move(const Vec3 &distance) NAMED(PHYSICScollisionSphere__RS_move);
    virtual void RS_rotate(const Quaternion &rotation); // it looks the same from all sides
    virtual void RS_draw(float seconds);
    virtual int RS_pushOut(float strength, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &points);
};

struct PHYSICScollisionGame : PHYSICScollisionObject {
    float radius; // that a particle has
    int unk_58;
    int uses_height_only; // looks only for the ground below, with RS_playerFindGroundHeight
    int *ground_types; // the types of the objects that count as ground; its own array
    int ground_type_count;

    PHYSICScollisionGame() NAMED(PHYSICScollisionGame__ctor);
    virtual ~PHYSICScollisionGame();
    virtual int RS_isPointNear(const Vec3 &point, float margin) const NAMED(PHYSICScollisionGame__RS_isPointNear);
    virtual int RS_boxIntersects(const Vec3 &low, const Vec3 &high) const NAMED(PHYSICScollisionGame__RS_boxIntersects);
    virtual int RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const NAMED(PHYSICScollisionGame__RS_lineIntersects);
    virtual int RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                                  PHYSICScollision *collisions) const NAMED(PHYSICScollisionGame__RS_findCollisions);
};

struct PHYSICSsymmetricMatrix;

// Something that pushes the particles of a system.
struct PHYSICSforce {
    int constrains;
    int is_drawn;
    int is_enabled;

    PHYSICSforce() NAMED(PHYSICSforce__ctor);
    virtual ~PHYSICSforce();
    virtual void RS_addToMatrix(PHYSICSsymmetricMatrix &matrix) const; // only springs do
    // Adds what it does to each particle to one of the two sums: spring_forces or other_forces. normals may be 0.
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const;
    // Keeps the particles where the force allows them to be; only springs do. If keeps_positions is set, only the velocities are corrected: what
    // leads away from there is taken out. Else the positions are, and the velocities stay. Returns whether something changed.
    virtual int RS_constrain(int keeps_positions, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities) const;
    virtual void RS_draw(float seconds, const PHYSICSlargeVector &positions) const; // draws nothing
};

// The legs of an AT-AT pull on a cable that is wound around them.
struct PHYSICSforceATAT : PHYSICSforce {
    int object_handle; // of the AT-AT

    virtual ~PHYSICSforceATAT();
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const NAMED(PHYSICSforceATAT__RS_apply);
};

// Slows particles down.
struct PHYSICSforceDrag : PHYSICSforce {
    float drag; // for each unit of speed

    PHYSICSforceDrag(float drag) NAMED(PHYSICSforceDrag__ctor);
    virtual ~PHYSICSforceDrag();
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const NAMED(PHYSICSforceDrag__RS_apply);
};

struct PHYSICSforceGravity : PHYSICSforce {
    Vec3 acceleration;

    PHYSICSforceGravity(const Vec3 &acceleration) NAMED(PHYSICSforceGravity__ctor);
    virtual ~PHYSICSforceGravity();
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const NAMED(PHYSICSforceGravity__RS_apply);
};

// Pushes particles away from a place, less the further away they are.
struct PHYSICSforceSphere : PHYSICSforce {
    Vec3 center;
    float strength;
    float radius; // where it ends

    const Vec3 &RS_getCenter() const { return center; }

    virtual ~PHYSICSforceSphere();
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const NAMED(PHYSICSforceSphere__RS_apply);
};

struct PHYSICSforceWind : PHYSICSforce {
    Vec3 velocity;
    float strength;

    PHYSICSforceWind(const Vec3 &velocity, float strength) NAMED(PHYSICSforceWind__ctor);
    virtual ~PHYSICSforceWind();
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const NAMED(PHYSICSforceWind__RS_apply);
};

// What a spring of a cloth connects.
enum SpringKind {
    SPRING_NEIGHBOURS = 0, // two particles next to each other
    SPRING_DIAGONAL = 1, // two that are next to each other across the corner
    SPRING_BEND = 2 // two with another one between them, against folding
};

// Between two particles.
struct PHYSICSforceSpring : PHYSICSforce {
    int kind; // a SpringKind
    int damps_along; // 1: the damping only works along the spring
    unsigned int particles[2];
    float stiffness;
    float damping;
    float rest_length;
    float max_length;

    unsigned int RS_getParticle(int index) const { return particles[index]; }
    void RS_connect(int new_kind, unsigned int from, unsigned int to)
    {
        kind = new_kind;
        particles[0] = from;
        particles[1] = to;
    }

    PHYSICSforceSpring() NAMED(PHYSICSforceSpring__ctor);
    virtual ~PHYSICSforceSpring();
    virtual void RS_addToMatrix(PHYSICSsymmetricMatrix &matrix) const NAMED(PHYSICSforceSpring__RS_addToMatrix);
    virtual void RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions, const PHYSICSlargeVector &velocities,
                          const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const NAMED(PHYSICSforceSpring__RS_apply);
    virtual int RS_constrain(int keeps_positions, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities) const NAMED(PHYSICSforceSpring__RS_constrain);
    virtual void RS_draw(float seconds, const PHYSICSlargeVector &positions) const NAMED(PHYSICSforceSpring__RS_draw);
    virtual float RS_getStretch(const Vec3 &a, const Vec3 &b) const NAMED(PHYSICSforceSpring__RS_getStretch); // how much longer it is than its rest length: 0.5 is half as much again
};

// Only one half of the matrix is kept: element (row, column) is the same as (column, row).
struct PHYSICSsymmetricMatrix {
    unsigned int size; // how many rows and columns
    unsigned int element_count;
    float *elements;

    PHYSICSsymmetricMatrix(unsigned int size) NAMED(PHYSICSsymmetricMatrix__ctor);
    virtual ~PHYSICSsymmetricMatrix();

    unsigned int RS_getSize() const { return size; }
    // Where an element is; the row must not be larger than the column.
    unsigned int RS_getIndex(unsigned int row, unsigned int column) const { return row * size - row * (row - 1) / 2 + column - row; }

    // Where the row would start in elements, if it had all its columns.
    unsigned int RS_getRowStart(unsigned int row) const { return row * size - row * (row - 1) / 2 - row; }

    // Gives the memory back, but for one element.
    void RS_free()
    {
        if (size > 1)
            RS_resize(1);
    }

    int RS_invert() NAMED(PHYSICSsymmetricMatrix__RS_invert); // returns whether that is possible
    // result = this * vector. Returns 0 if the sizes differ.
    int RS_multiply(const PHYSICSlargeVector &vector, PHYSICSlargeVector &result) const NAMED(PHYSICSsymmetricMatrix__RS_multiply);
    float &RS_get(unsigned int row, unsigned int column) NAMED(PHYSICSsymmetricMatrix__RS_get);
    void RS_resize(unsigned int new_size) NAMED(PHYSICSsymmetricMatrix__RS_resize); // makes it all 0, too
    void RS_clear() NAMED(PHYSICSsymmetricMatrix__RS_clear); // makes it all 0
    void RS_setIdentity() NAMED(PHYSICSsymmetricMatrix__RS_setIdentity);
    int RS_subtract(const PHYSICSsymmetricMatrix &other) NAMED(PHYSICSsymmetricMatrix__RS_subtract); // returns 0 if the sizes differ
    void RS_scale(float scale) NAMED(PHYSICSsymmetricMatrix__RS_scale);
};

// How a particle system works out where its particles go.
enum PhysicsMethod {
    PHYSICS_EXPLICIT = 0, // from the forces where the particles are now
    PHYSICS_IMPLICIT = 1 // solves all springs together with a matrix: stays calm with stiff springs, too
};

// Particles that forces and collision objects move.
struct PHYSICSparticleSystem {
    int method; // a PhysicsMethod
    int constraint_passes; // how often it goes through the forces to correct the places
    unsigned int particle_count;
    float mass; // of each particle
    PHYSICSlargeVector positions;
    PHYSICSlargeVector velocities;
    PHYSICSlargeVector masses; // the same number three times
    PHYSICSlargeVector inverse_masses; // 0 for a particle that does not move
    PHYSICSlargeVector normals; // only one while they are not used, see RS_setHasNormals
    Array<PHYSICSforce *> forces;
    PHYSICSlargeVector spring_forces; // the sums of the forces on each particle
    PHYSICSlargeVector other_forces;
    int has_normals;
    int keeps_positions; // for PHYSICSforce::RS_constrain: 1 corrects only the velocities, 0 the positions
    Vec3 center;
    Vec3 box_low;
    Vec3 box_high;
    unsigned char unk_a0[0xb0 - 0xa0];
    int first_move_collides; // these two: whether RS_moveParticles looks for collisions, the first and the second time
    int second_move_collides;
    int alternates_order; // every other pass goes through the forces the other way round
    int starts_forwards; // 0: the first pass goes from the last force to the first
    int pushes_out; // whether the collision objects push out what is inside them, after everything else
    Array<PHYSICScollisionObject *> collision_objects;
    Array<PHYSICSedge> edges; // UNUSED: never filled
    PHYSICScollision *collisions; // one for each particle
    PHYSICSlargeVector new_positions;
    PHYSICSlargeVector accelerations;
    PHYSICSsymmetricMatrix spring_matrix; // the springs between the particles, for the frame time below
    PHYSICSsymmetricMatrix step_matrix; // the inverse of 1 - spring_matrix
    float matrix_time; // the frame time that the matrices were made for

    PHYSICSparticleSystem(unsigned int particle_count) NAMED(PHYSICSparticleSystem__ctor);
    virtual ~PHYSICSparticleSystem();

    void RS_setPositions(const PHYSICSlargeVector &new_positions) // one for each particle
    {
        if (&positions != &new_positions)
            RS_memCopy(positions.items, new_positions.items, positions.count * sizeof(Vec3));
    }

    void RS_reserveForces(int capacity) { forces.RS_reserve(capacity); }
    void RS_reserveCollisionObjects(int capacity) { collision_objects.RS_reserve(capacity); }
    void RS_addCollisionObject(PHYSICScollisionObject *object) { collision_objects.RS_add(object); }

    unsigned int RS_getParticleCount() const { return particle_count; }
    Vec3 &RS_getPosition(unsigned int particle) { return positions[particle]; }

    // These two are for one particle. With a mass of 0 it stays where it is.
    void RS_setParticleMass(unsigned int particle, float new_mass)
    {
        masses[particle].RS_set(new_mass, new_mass, new_mass);
        if (new_mass > 0.0f) {
            mass = new_mass;
            inverse_masses[particle].RS_set(1.0f / new_mass, 1.0f / new_mass, 1.0f / new_mass);
        } else {
            inverse_masses[particle].RS_set(0.0f, 0.0f, 0.0f);
        }
    }
    void RS_holdParticle(unsigned int particle) { RS_setParticleMass(particle, 0.0f); }
    void RS_freeParticle(unsigned int particle) { RS_setParticleMass(particle, mass); } // it moves again

    void RS_makeMatrices() NAMED(PHYSICSparticleSystem__RS_makeMatrices); // from the springs; needed after a change of the forces or masses
    int RS_constrain(PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities) NAMED(PHYSICSparticleSystem__RS_constrain); // returns whether something changed
    void RS_stepExplicit(float seconds) NAMED(PHYSICSparticleSystem__RS_stepExplicit);
    void RS_stepImplicit(float seconds) NAMED(PHYSICSparticleSystem__RS_stepImplicit);
    void RS_updateBox(float seconds) NAMED(PHYSICSparticleSystem__RS_updateBox); // the box holds everything that the particles touch in this time
    // Moves the particles from start by their velocities for this time.
    void RS_moveParticles(float seconds, PHYSICSlargeVector &result, const PHYSICSlargeVector &start, PHYSICSlargeVector &velocities, int uses_collisions) NAMED(PHYSICSparticleSystem__RS_moveParticles);
    void RS_draw(float seconds) NAMED(PHYSICSparticleSystem__RS_draw); // draws nothing
    void RS_setHasNormals(int new_has_normals) NAMED(PHYSICSparticleSystem__RS_setHasNormals);
    void RS_step(float seconds) NAMED(PHYSICSparticleSystem__RS_step);
    void RS_setMatrixTime(float seconds) NAMED(PHYSICSparticleSystem__RS_setMatrixTime);
    void RS_addForce(PHYSICSforce *force) { forces.RS_add(force); }
    void RS_clearForces(int deletes_them) NAMED(PHYSICSparticleSystem__RS_clearForces);
    void RS_clearCollisionObjects(int deletes_them) NAMED(PHYSICSparticleSystem__RS_clearCollisionObjects);
};

// A piece of cloth. The system has its particles and springs.
struct PHYSICScloth {
    PHYSICSparticleSystem system;
    PHYSICSlargeVector start_positions;
    Vec3 grid_size;
    float neighbour_stiffness;
    float neighbour_damping_part;
    float diagonal_stiffness;
    float diagonal_damping_part;
    float bend_stiffness;
    float bend_damping_part;
    float max_stretch;
    PHYSICSforceGravity *gravity; // these three are 0 until they are set
    PHYSICSforceWind *wind;
    PHYSICSforceDrag *drag;
    int *particle_ids; // a number for each particle, -1 at first; 0 until one is set
    Transform transform;
    int unk_1b0;
    int is_drawn; // with RS_draw

    PHYSICScloth(unsigned int particle_count) NAMED(PHYSICScloth__ctor);
    virtual ~PHYSICScloth();

    void RS_setGridSize(const Vec3 &vector) NAMED(PHYSICScloth__RS_setGridSize);
    void RS_setDefaults() NAMED(PHYSICScloth__RS_setDefaults); // the method, and the numbers from neighbour_stiffness to max_stretch
    void RS_setPositions(const PHYSICSlargeVector &positions) NAMED(PHYSICScloth__RS_setPositions); // also where it starts
    void RS_setGravity(const Vec3 &acceleration) NAMED(PHYSICScloth__RS_setGravity);
    void RS_setDrag(float amount) NAMED(PHYSICScloth__RS_setDrag);
    void RS_setWind(const Vec3 &velocity) NAMED(PHYSICScloth__RS_setWind);
    void RS_setWindDirection(const Vec3 &direction, float speed) NAMED(PHYSICScloth__RS_setWindDirection);
    void RS_setMass(float mass) NAMED(PHYSICScloth__RS_setMass); // of every particle
    void RS_moveTo(Matrix34 matrix, int stops) NAMED(PHYSICScloth__RS_moveTo); // from where its transform says; stops: without any speed
    void RS_reset() NAMED(PHYSICScloth__RS_reset); // back to where it started
    void RS_setParticleId(unsigned int particle, int id) NAMED(PHYSICScloth__RS_setParticleId);
    int RS_findParticle(int id) const NAMED(PHYSICScloth__RS_findParticle); // the particle with this number, or -1
    void RS_move(const Vec3 &distance) NAMED(PHYSICScloth__RS_move);
    void RS_draw(float seconds) NAMED(PHYSICScloth__RS_draw);
    void RS_makeSprings(int has_neighbours, int has_diagonals, int has_bends, const PHYSICSlargeVector *places) NAMED(PHYSICScloth__RS_makeSprings);
    void RS_makeMatrices() NAMED(PHYSICScloth__RS_makeMatrices);
    void RS_step(float seconds) NAMED(PHYSICScloth__RS_step); // moves it for this time
};

inline PHYSICSparticleSystem &RS_getClothSystem(PHYSICScloth *cloth) { return cloth->system; }

inline void RS_setStart(PHYSICScloth &cloth)
{
    if (&cloth.start_positions != &cloth.system.positions)
        RS_memCopy(cloth.start_positions.items, cloth.system.positions.items, cloth.start_positions.count * sizeof(Vec3));
}

extern "C" {

// How far a point is from a line without ends, and where on it the nearest place is, as times its direction. along may be 0.
float RS_physicsDistanceToLine(const Vec3 &point, const Vec3 &start, const Vec3 &direction, float *along);
// The same for a line that ends where start + direction is.
float RS_physicsDistanceToSegment(const Vec3 &point, const Vec3 &start, const Vec3 &direction, float *along);
// Lets a particle bounce off what it has run into, and slows it down along the surface. Returns whether it was on its way into the object.
int RS_physicsBounceParticle(float seconds, const PHYSICScollision &collision, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
    PHYSICSlargeVector &velocities);

}

// Whether a line from start to start + way runs into a sphere. time: gets where, from 0 to 1.
extern "C" int RS_sphereGetHitTime(float &time, const Vec3 &start, const Vec3 &way, const Vec3 &center, float radius);

extern "C" bool fn_8003E6EC(float a, float b, float tolerance); // are they nearly equal?
extern "C" int fn_8003E6C4(float value); // rounds up

// Whether a number is nearly 0.

inline int RS_isNearZero(float value, float tolerance = 0.000001f)
{
    return fn_8003E6EC(value, 0.0f, tolerance);
}

inline int RS_isNear(float a, float b, float tolerance = 0.000001f)
{
    return fn_8003E6EC(a, b, tolerance);
}

// These compare two numbers too, but a millionth makes no difference.
inline int RS_isAtMost(float value, float limit, float tolerance = 0.000001f) { return value <= limit + tolerance; }
inline int RS_isAtLeast(float value, float limit, float tolerance = 0.000001f) { return value >= limit - tolerance; }
inline int RS_isNotBelowZero(float value, float tolerance = 0.000001f) { return value >= -tolerance; }

inline int RS_isZero(const Vec3 &vector) { return vector.u.values[0] == 0.0f && vector.u.values[1] == 0.0f && vector.u.values[2] == 0.0f; }

inline int RS_isNear(const Vec3 &a, const Vec3 &b, float tolerance = 0.000001f)
{
    return fn_8003E6EC(a.u.values[0], b.u.values[0], tolerance) && fn_8003E6EC(a.u.values[1], b.u.values[1], tolerance)
        && fn_8003E6EC(a.u.values[2], b.u.values[2], tolerance);
}

// Whether a vector is nearly 0.
inline int RS_isNearZero(const Vec3 &vector, float tolerance = 0.000001f) { return RS_isNear(vector, zero_vector, tolerance); }

// How far apart two places are.
inline float RS_distance(const Vec3 &a, const Vec3 &b)
{
    Vec3 difference;

    difference.RS_setDifference(a, b);
    if (RS_isNear(difference, zero_vector))
        return 0.0f;
    return RS_vec3Length(&difference);
}

// How long a vector is; 0 if it is nearly 0. The second half of RS_distance.
inline float RS_getLength(const Vec3 &vector)
{
    if (RS_isNear(vector, zero_vector))
        return 0.0f;
    return RS_vec3Length(&vector);
}

#endif

// The class PHYSICScloth.

class type_info;
#pragma implementation "PHYSICScloth"

#include "models/model.h"
#include "physics/physics.h"
#include "system/array.h"
#include "system/array_code.h"

// Makes the springs of a cloth that is a closed tube: rows of particles, and the last one of a row is next to the first one. places: where the
// particles are when the springs are relaxed; 0: where they are now. The springs against folding miss one in each row, between the last particle
// and the second one.
void PHYSICScloth::RS_makeSprings(int has_neighbours, int has_diagonals, int has_bends, const PHYSICSlargeVector *places)
{
    if (!places)
        places = &system.positions;

    float neighbour_stiffness = this->neighbour_stiffness;
    float neighbour_damping = this->neighbour_stiffness * neighbour_damping_part;
    float diagonal_stiffness = this->diagonal_stiffness;
    float diagonal_damping = this->diagonal_stiffness * diagonal_damping_part;
    float bend_stiffness = this->bend_stiffness;
    float bend_damping = this->bend_stiffness * bend_damping_part;
    float stretch = max_stretch;
    unsigned int rows = (unsigned int)grid_size.u.values[1];
    unsigned int columns = (unsigned int)grid_size.u.values[0];

    Vec3 way;
    float length;

    for (unsigned int i = 0; i < rows; i++) {
        for (unsigned int j = 0; j < columns; j++) {
            if (has_neighbours) {
                if (i > 0) {
                    PHYSICSforceSpring *spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_NEIGHBOURS, (i - 1) * columns + j, i * columns + j);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = neighbour_stiffness;
                    spring->damping = neighbour_damping;
                    spring->is_drawn = 1;
                    system.RS_addForce(spring);
                }
                if (j > 0) {
                    PHYSICSforceSpring *spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_NEIGHBOURS, i * columns + j - 1, i * columns + j);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = neighbour_stiffness;
                    spring->damping = neighbour_damping;
                    spring->is_drawn = 1;
                    system.RS_addForce(spring);
                } else {
                    PHYSICSforceSpring *spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_NEIGHBOURS, i * columns + columns - 1, i * columns);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = neighbour_stiffness;
                    spring->damping = neighbour_damping;
                    spring->is_drawn = 1;
                    system.RS_addForce(spring);
                }
            }
            if (has_diagonals) {
                PHYSICSforceSpring *spring;

                if (i > 0) {
                    if (j > 0) {
                        spring = new PHYSICSforceSpring;

                        spring->RS_connect(SPRING_DIAGONAL, (i - 1) * columns + j - 1, i * columns + j);

                        const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                        const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                        way.RS_setDifference(b, a);
                        length = RS_vec3Length(&way);
                        spring->constrains = 1;
                        spring->rest_length = length;
                        spring->max_length = length * stretch;
                        spring->stiffness = diagonal_stiffness;
                        spring->damping = diagonal_damping;
                        system.RS_addForce(spring);
                        if (i < rows - 1) {
                            spring = new PHYSICSforceSpring;

                            spring->RS_connect(SPRING_DIAGONAL, (i + 1) * columns + j - 1, i * columns + j);

                            const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                            const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                            way.RS_setDifference(b, a);
                            length = RS_vec3Length(&way);
                            spring->constrains = 1;
                            spring->rest_length = length;
                            spring->max_length = length * stretch;
                            spring->stiffness = diagonal_stiffness;
                            spring->damping = diagonal_damping;
                            system.RS_addForce(spring);
                        }
                    } else {
                        spring = new PHYSICSforceSpring;

                        spring->RS_connect(SPRING_DIAGONAL, (i - 1) * columns + columns - 1, i * columns);

                        const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                        const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                        way.RS_setDifference(b, a);
                        length = RS_vec3Length(&way);
                        spring->constrains = 1;
                        spring->rest_length = length;
                        spring->max_length = length * stretch;
                        spring->stiffness = diagonal_stiffness;
                        spring->damping = diagonal_damping;
                        system.RS_addForce(spring);
                        if (i < rows - 1) {
                            spring = new PHYSICSforceSpring;

                            spring->RS_connect(SPRING_DIAGONAL, (i + 1) * columns + columns - 1, i * columns);

                            const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                            const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                            way.RS_setDifference(b, a);
                            length = RS_vec3Length(&way);
                            spring->constrains = 1;
                            spring->rest_length = length;
                            spring->max_length = length * stretch;
                            spring->stiffness = diagonal_stiffness;
                            spring->damping = diagonal_damping;
                            system.RS_addForce(spring);
                        }
                    }
                } else if (j > 0) {
                    spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_DIAGONAL, (i + 1) * columns + j - 1, i * columns + j);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = diagonal_stiffness;
                    spring->damping = diagonal_damping;
                    system.RS_addForce(spring);
                }
            }
            if (has_bends) {
                if (i < rows - 2) {
                    PHYSICSforceSpring *spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_BEND, i * columns + j, (i + 2) * columns + j);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = bend_stiffness;
                    spring->damping = bend_damping;
                    system.RS_addForce(spring);
                }
                if (j < columns - 2) {
                    PHYSICSforceSpring *spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_BEND, i * columns + j, i * columns + j + 2);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = bend_stiffness;
                    spring->damping = bend_damping;
                    system.RS_addForce(spring);
                } else if (j < columns - 1) {
                    PHYSICSforceSpring *spring = new PHYSICSforceSpring;

                    spring->RS_connect(SPRING_BEND, i * columns + j, i * columns);

                    const Vec3 &a = (*places)[spring->RS_getParticle(0)];
                    const Vec3 &b = (*places)[spring->RS_getParticle(1)];

                    way.RS_setDifference(b, a);
                    length = RS_vec3Length(&way);
                    spring->constrains = 1;
                    spring->rest_length = length;
                    spring->max_length = length * stretch;
                    spring->stiffness = bend_stiffness;
                    spring->damping = bend_damping;
                    system.RS_addForce(spring);
                }
            }
        }
    }
}

// Sets the wind from its direction and its strength. The first time it makes the force and gives it to the system.
void PHYSICScloth::RS_setWindDirection(const Vec3 &direction, float speed)
{
    if (wind) {
        wind->velocity.RS_setScaled(direction, speed);
    } else {
        float strength = 1.0f;
        PHYSICSforceWind *force = new PHYSICSforceWind(direction, strength);
        wind = force;
        system.forces.RS_add(force);
        wind->velocity.RS_setScaled(direction, speed);
    }
}

// Gives all particles the same mass. With 0 they don't move.
void PHYSICScloth::RS_setMass(float mass)
{
    for (unsigned int i = 0; i < system.particle_count; i++) {
        system.masses[i].RS_set(mass, mass, mass);
        if (mass > 0.0f) {
            float inverse_mass = 1.0f / mass;

            system.mass = mass;
            system.inverse_masses[i].RS_set(inverse_mass, inverse_mass, inverse_mass);
        } else {
            system.inverse_masses[i].RS_set(0.0f, 0.0f, 0.0f);
        }
    }
}

// Moves the cloth from the place of its transform to another one.
void PHYSICScloth::RS_moveTo(Matrix34 matrix, int stops)
{
    Matrix34 inverse;

    Mtx43ToMtxScaled(&transform, inverse);
    RS_mtxInverse(inverse, inverse);
    for (unsigned int i = 0; i < system.particle_count; i++) {
        PSMTXMultVec(&system.positions.items[i], inverse, &system.positions.items[i]);
        PSMTXMultVec(&system.positions.items[i], matrix, &system.positions.items[i]);
    }
    if (stops)
        system.velocities.RS_clear();
}

PHYSICScloth::PHYSICScloth(unsigned int particle_count) : system(particle_count), start_positions(particle_count)
{
    is_drawn = 0;
    gravity = 0;
    drag = 0;
    wind = 0;
    particle_ids = 0;
    unk_1b0 = 0;
}

// Destructor of a piece of cloth: frees the numbers of the particles.
PHYSICScloth::~PHYSICScloth()
{
    if (particle_ids) {
        delete[] particle_ids;
        particle_ids = 0;
    }
}

// Sets how many particles the cloth has: x in a row, y rows.
void PHYSICScloth::RS_setGridSize(const Vec3 &vector)
{
    grid_size = vector;
}

// How cloth is worked out: method and passes for the system, and how stiff and how damped its three kinds of
// springs are.
void PHYSICScloth::RS_setDefaults()
{
    system.method = PHYSICS_IMPLICIT;
    system.constraint_passes = 10;
    neighbour_stiffness = 10000.0f;
    neighbour_damping_part = 0.001f;
    diagonal_stiffness = 10000.0f;
    diagonal_damping_part = 0.01f;
    bend_stiffness = 10000.0f;
    bend_damping_part = 0.01f;
    max_stretch = 1.01f;
}

// Sets where all particles are, which is also where RS_reset puts them.
void PHYSICScloth::RS_setPositions(const PHYSICSlargeVector &positions)
{
    system.RS_setPositions(positions);
    if (&start_positions != &positions)
        RS_memCopy(start_positions.items, positions.items, start_positions.count * sizeof(Vec3));
}

// Sets the gravity. The first time it makes the force and gives it to the system.
void PHYSICScloth::RS_setGravity(const Vec3 &acceleration)
{
    if (gravity) {
        gravity->acceleration = acceleration;
    } else {
        PHYSICSforceGravity *force = new PHYSICSforceGravity(acceleration);
        gravity = force;
        system.forces.RS_add(force);
    }
}

// Sets how much the air holds the cloth back. The first time it makes the force and gives it to the system.
void PHYSICScloth::RS_setDrag(float amount)
{
    if (drag) {
        drag->drag = amount;
    } else {
        PHYSICSforceDrag *force = new PHYSICSforceDrag(amount);
        drag = force;
        system.forces.RS_add(force);
    }
}

// Sets the wind. The first time it makes the force and gives it to the system.
void PHYSICScloth::RS_setWind(const Vec3 &velocity)
{
    if (wind) {
        wind->velocity = velocity;
    } else {
        float strength = 1.0f;
        PHYSICSforceWind *force = new PHYSICSforceWind(velocity, strength);
        wind = force;
        system.forces.RS_add(force);
        wind->velocity = velocity;
    }
}

// Makes the matrices of the cloth's springs.
void PHYSICScloth::RS_makeMatrices()
{
    system.RS_makeMatrices();
}

// Moves the particles of the cloth on by this time.
void PHYSICScloth::RS_step(float seconds)
{
    system.RS_step(seconds);
}

// Puts the cloth back where it started, without any speed.
void PHYSICScloth::RS_reset()
{
    system.RS_setPositions(start_positions);
    system.velocities.RS_clear();
}

// Gives a particle a number of its own, so that RS_findParticle finds it.
void PHYSICScloth::RS_setParticleId(unsigned int particle, int id)
{
    if (!particle_ids) {
        particle_ids = new int[system.particle_count];
        for (unsigned int i = 0; i < system.particle_count; i++)
            particle_ids[i] = -1;
    }
    particle_ids[particle] = id;
}

// The particle with this number, or -1 if there is none.
int PHYSICScloth::RS_findParticle(int id) const
{
    if (!particle_ids)
        return -1;
    for (unsigned int i = 0; i < system.particle_count; i++) {
        if (particle_ids[i] == id)
            return i;
    }
    return -1;
}

// Moves the whole cloth.
void PHYSICScloth::RS_move(const Vec3 &distance)
{
    for (unsigned int i = 0; i < system.particle_count; i++)
        system.positions[i].RS_add(distance);
}

// Lets the system draw itself if it should.
void PHYSICScloth::RS_draw(float seconds)
{
    if (is_drawn)
        system.RS_draw(seconds);
}

// An item of a growable array that must not be changed.
template PHYSICSforce * const &Array<PHYSICSforce *>::operator[](int index) const;

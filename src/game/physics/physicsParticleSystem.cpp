// The class PHYSICSparticleSystem.

class type_info;
#pragma implementation "PHYSICSparticleSystem"

#include "math_asm.h"
#include "physics/physics.h"
#include "system/array_code.h"

// Constructor of a system of particles, all with a mass of 1.
PHYSICSparticleSystem::PHYSICSparticleSystem(unsigned int particle_count)
    : positions(particle_count), velocities(particle_count), masses(particle_count), inverse_masses(particle_count), normals(1),
      forces(0), spring_forces(particle_count), other_forces(particle_count), collision_objects(0), edges(0),
      new_positions(particle_count), accelerations(particle_count), spring_matrix(1), step_matrix(1)
{
    this->particle_count = particle_count;
    method = PHYSICS_IMPLICIT;
    constraint_passes = 10;
    forces.RS_clear();
    collision_objects.RS_clear();
    mass = 1.0f;
    for (unsigned int i = 0; i < particle_count; i++) {
        masses[i].RS_set(1.0f, 1.0f, 1.0f);
        inverse_masses[i].RS_set(1.0f, 1.0f, 1.0f);
    }
    spring_forces.RS_clear();
    other_forces.RS_clear();
    RS_setHasNormals(0);
    alternates_order = 1;
    starts_forwards = 1;
    second_move_collides = 1;
    keeps_positions = 0;
    first_move_collides = 0;
    pushes_out = 0;
    collisions = new PHYSICScollision[particle_count];
    matrix_time = 1.0f;
}

// Destructor of a system of particles: its forces and the objects they run into belong to it.
PHYSICSparticleSystem::~PHYSICSparticleSystem()
{
    RS_clearForces(1);
    RS_clearCollisionObjects(1);
    edges.RS_clear();
    delete[] collisions;
}

// Makes the matrices from the springs, for a sixtieth of a second. The explicit method does without: then they only give their memory back.
void PHYSICSparticleSystem::RS_makeMatrices()
{
    if (method != PHYSICS_EXPLICIT) {
        if (spring_matrix.RS_getSize() != particle_count)
            spring_matrix.RS_resize(particle_count);
        if (step_matrix.RS_getSize() != particle_count)
            step_matrix.RS_resize(particle_count);

        spring_matrix.RS_clear();
        for (unsigned int i = 0; i < forces.RS_getCount(); i++)
            forces.RS_get(i)->RS_addToMatrix(spring_matrix);

        if (method == PHYSICS_IMPLICIT) {
            step_matrix.RS_setIdentity();
            spring_matrix.RS_scale(1.0f / mass);
            for (unsigned int i = 0; i < spring_matrix.size; i++) {
                if (inverse_masses[i].u.values[0] == 0.0f)
                    spring_matrix.RS_get(i, i) = 0.0f;
            }
            step_matrix.RS_subtract(spring_matrix);
            step_matrix.RS_invert();
        }
        RS_setMatrixTime(1.0f / 60.0f);
    } else {
        spring_matrix.RS_free();
        step_matrix.RS_free();
    }
}

// Moves the particles for this time, with the forces that they feel at its start.
void PHYSICSparticleSystem::RS_stepExplicit(float seconds)
{
    for (float time = 0.0f; time < seconds; time += RS_abs(seconds)) {
        RS_updateBox(seconds);
        spring_forces.RS_clear();
        other_forces.RS_clear();
        for (unsigned int i = 0; i < forces.RS_getCount(); i++)
            forces.RS_get(i)->RS_apply(seconds, masses, positions, velocities, has_normals ? &normals : 0, spring_forces, other_forces);

        accelerations.RS_setScaledSum(spring_forces, other_forces, inverse_masses, 0);
        velocities.RS_setAlong(velocities, accelerations, seconds);
        RS_moveParticles(seconds, new_positions, positions, velocities, 0);
        int has_changed;
        if (!keeps_positions)
            has_changed = RS_constrain(new_positions, velocities);
        else
            has_changed = RS_constrain(positions, velocities);
        if (!keeps_positions && has_changed)
            velocities.RS_setScaledDifference(new_positions, positions, 1.0f / seconds);
        RS_updateBox(seconds);
        RS_moveParticles(seconds, positions, positions, velocities, 1);
        if (pushes_out) {
            for (unsigned int i = 0; i < collision_objects.RS_getCount(); i++)
                collision_objects.RS_get(i)->RS_pushOut(seconds, inverse_masses, positions);
        }
    }
}

// Moves the particles for this time. The springs work with the forces that they will have at its end, so that stiff ones do not make the particles
// fly apart: that is what the matrices are for.
void PHYSICSparticleSystem::RS_stepImplicit(float seconds)
{
    for (float time = 0.0f; time < seconds; time += RS_abs(seconds)) {
        RS_updateBox(seconds);
        Vec3 old_center = center; // UNUSED
        if (seconds != matrix_time) {
            step_matrix.RS_setIdentity();
            spring_matrix.RS_scale(seconds * seconds / matrix_time / matrix_time);
            step_matrix.RS_subtract(spring_matrix);
            step_matrix.RS_invert();
            matrix_time = seconds;
        }
        spring_forces.RS_clear();
        other_forces.RS_clear();
        for (unsigned int i = 0; i < forces.RS_getCount(); i++)
            forces.RS_get(i)->RS_apply(seconds, masses, positions, velocities, has_normals ? &normals : 0, spring_forces, other_forces);

        step_matrix.RS_multiply(spring_forces, accelerations);
        Vec3 zero; // UNUSED
        zero.RS_clear();
        accelerations.RS_setScaledSum(accelerations, other_forces, inverse_masses, 0);
        velocities.RS_setAlong(velocities, accelerations, seconds);
        RS_moveParticles(seconds, new_positions, positions, velocities, first_move_collides);
        int has_changed;
        if (!keeps_positions)
            has_changed = RS_constrain(new_positions, velocities);
        else
            has_changed = RS_constrain(positions, velocities);
        if (!keeps_positions && has_changed)
            velocities.RS_setScaledDifference(new_positions, positions, 1.0f / seconds);
        RS_moveParticles(seconds, positions, positions, velocities, second_move_collides);
    }
}

// Goes through the forces several times and lets them correct the particles: their places, or only their velocities (keeps_positions). It stops
// as soon as nothing changes any more. Returns whether something did. Every other pass can go through the forces the other way round, so that
// no force always has the last word.
int PHYSICSparticleSystem::RS_constrain(PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities)
{
    int change_count = 0;
    int is_backwards = starts_forwards;
    is_backwards ^= 1;

    for (unsigned int pass = 0; pass < constraint_passes; pass++) {
        int has_changed = 0;
        for (unsigned int i = 0; i < forces.RS_getCount(); i++) {
            unsigned int index = is_backwards ? forces.RS_getCount() - 1 - i : i;
            if (forces.RS_get(index)->RS_constrain(keeps_positions, inverse_masses, positions, velocities))
                has_changed = 1;
        }
        if (!has_changed)
            break;
        change_count++;
        if (alternates_order)
            is_backwards ^= 1;
    }
    return change_count != 0;
}

// Works out the middle of all particles and the box that holds everything that they can touch in this time.
void PHYSICSparticleSystem::RS_updateBox(float seconds)
{
    center.RS_clear();
    box_low.RS_set(1e37f, 1e37f, 1e37f);
    box_high.RS_set(-1e37f, -1e37f, -1e37f);
    Vec3 lowest_velocity;
    Vec3 highest_velocity;
    lowest_velocity.RS_clear();
    highest_velocity.RS_clear();

    for (unsigned int i = 0; i < positions.count; i++) {
        center.RS_setSum(positions[i], center);
        box_low.u.values[0] = RS_minPlain(box_low.u.values[0], positions[i].u.values[0]);
        box_high.u.values[0] = RS_maxPlain(box_high.u.values[0], positions[i].u.values[0]);
        box_low.u.values[1] = RS_minPlain(box_low.u.values[1], positions[i].u.values[1]);
        box_high.u.values[1] = RS_maxPlain(box_high.u.values[1], positions[i].u.values[1]);
        box_low.u.values[2] = RS_minPlain(box_low.u.values[2], positions[i].u.values[2]);
        box_high.u.values[2] = RS_maxPlain(box_high.u.values[2], positions[i].u.values[2]);
        if (velocities[i].u.values[0] < 0.0f)
            lowest_velocity.u.values[0] = RS_minPlain(lowest_velocity.u.values[0], velocities[i].u.values[0]);
        else
            highest_velocity.u.values[0] = RS_maxPlain(highest_velocity.u.values[0], velocities[i].u.values[0]);
        if (velocities[i].u.values[1] < 0.0f)
            lowest_velocity.u.values[1] = RS_minPlain(lowest_velocity.u.values[1], velocities[i].u.values[1]);
        else
            highest_velocity.u.values[1] = RS_maxPlain(highest_velocity.u.values[1], velocities[i].u.values[1]);
        if (velocities[i].u.values[2] < 0.0f)
            lowest_velocity.u.values[2] = RS_minPlain(lowest_velocity.u.values[2], velocities[i].u.values[2]);
        else
            highest_velocity.u.values[2] = RS_maxPlain(highest_velocity.u.values[2], velocities[i].u.values[2]);
    }
    box_low.RS_addScaled(lowest_velocity, seconds);
    box_high.RS_addScaled(highest_velocity, seconds);
    center.RS_scale(1.0f / positions.count);

    for (unsigned int i = 0; i < collision_objects.RS_getCount(); i++) {
        if (collision_objects[i])
            collision_objects[i]->RS_updateBox(0.0f);
    }
}

// Moves the particles from start by their velocities for this time. With uses_collisions those that run into something bounce off there, but
// only once, and else what they end up in pushes them out.
void PHYSICSparticleSystem::RS_moveParticles(float seconds, PHYSICSlargeVector &result, const PHYSICSlargeVector &start,
                                             PHYSICSlargeVector &velocities, int uses_collisions)
{
    if (!uses_collisions) {
        result.RS_setAlong(start, velocities, seconds);
        for (unsigned int i = 0; i < collision_objects.RS_getCount(); i++)
            collision_objects.RS_get(i)->RS_pushOut(seconds, inverse_masses, result);
        return;
    }

    for (unsigned int i = 0; i < result.count; i++)
        collisions[i].RS_reset();

    int has_hit = 0;
    for (unsigned int i = 0; i < collision_objects.RS_getCount(); i++) {
        if (collision_objects.RS_get(i)->RS_boxIntersects(box_low, box_high)
            && collision_objects.RS_get(i)->RS_findCollisions(seconds, inverse_masses, start, velocities, collisions))
            has_hit = 1;
    }
    if (!has_hit) {
        result.RS_setAlong(start, velocities, seconds);
        return;
    }

    for (unsigned int i = 0; i < result.count; i++) {
        float time;
        float time_left = seconds;
        collisions[i].index = i;
        if (collisions[i].time > 0.0f) {
            time = time_left * collisions[i].time;
            result[i].RS_setAlong(start[i], velocities[i], time);
            time_left -= time_left * collisions[i].time;
            time_left = RS_clamp(time_left, 0.0f, seconds);
            if (collisions[i].time == 1.0f)
                continue;
        }
        for (unsigned int bounce_count = 0; bounce_count < 1; bounce_count++) {
            if (!RS_physicsBounceParticle(seconds, collisions[i], inverse_masses, result, velocities))
                break;
        }
        result[i].RS_addScaled(velocities[i], time_left);
    }
}

// Lets the forces and the collision objects draw themselves, which none of them does. The middle of the particles is worked out for nothing.
void PHYSICSparticleSystem::RS_draw(float seconds)
{
    for (unsigned int i = 0; i < particle_count; i++) {
        // UNUSED: this loop does nothing.
    }
    for (unsigned int i = 0; i < forces.RS_getCount(); i++)
        forces.RS_get(i)->RS_draw(seconds, positions);
    for (unsigned int i = 0; i < collision_objects.RS_getCount(); i++)
        collision_objects.RS_get(i)->RS_draw(seconds);

    Vec3 middle; // UNUSED: never read
    middle.RS_clear();
    for (unsigned int i = 0; i < positions.count; i++)
        middle.RS_setSum(positions[i], middle);
    middle.RS_scale(1.0f / positions.count);
}

// Turns the normals of the particles on or off. They only take memory once they have been on.
void PHYSICSparticleSystem::RS_setHasNormals(int new_has_normals)
{
    if (new_has_normals) {
        PHYSICSlargeVector *resized = &normals;
        if (normals.count != positions.count)
            resized->RS_resize(positions.count, 0);
    }
    has_normals = new_has_normals;
}

// Moves the particles for this time.
void PHYSICSparticleSystem::RS_step(float seconds)
{
    switch (method) {
    case PHYSICS_EXPLICIT:
        RS_stepExplicit(seconds);
        break;
    case PHYSICS_IMPLICIT:
        RS_stepImplicit(seconds);
        break;
    }
}

// Makes the matrices fit another frame time: the springs count by its square.
void PHYSICSparticleSystem::RS_setMatrixTime(float seconds)
{
    step_matrix.RS_setIdentity();
    spring_matrix.RS_scale(seconds * seconds / matrix_time / matrix_time);
    step_matrix.RS_subtract(spring_matrix);
    step_matrix.RS_invert();
    matrix_time = seconds;
}

// Takes all forces out of the system.
void PHYSICSparticleSystem::RS_clearForces(int deletes_them)
{
    if (deletes_them) {
        for (unsigned int i = 0; i < forces.RS_getCount(); i++) {
            if (forces[i]) {
                delete forces[i];
                forces[i] = 0;
            }
        }
    }
    forces.RS_clear();
}

// Takes all collision objects out of the system.
void PHYSICSparticleSystem::RS_clearCollisionObjects(int deletes_them)
{
    if (deletes_them) {
        for (unsigned int i = 0; i < collision_objects.RS_getCount(); i++) {
            if (collision_objects[i]) {
                delete collision_objects[i];
                collision_objects[i] = 0;
            }
        }
    }
    collision_objects.RS_clear();
}

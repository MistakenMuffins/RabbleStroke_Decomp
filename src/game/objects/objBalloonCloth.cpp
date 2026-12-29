
class type_info;
#pragma implementation "OBJballoonCloth"

#include "hud/target_computer.h"
#include "models/model.h"
#include "objects/balloon_cloth.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "system/array.h"
#include "system/array_code.h"
#include "tiles/tile_map.h"

extern "C" {

// Sets up the cloth of a balloon. The cloth itself is only made when it gets its place (OBJballoonCloth::RS_start).
int OBJballoonCloth__RS_init(OBJballoonCloth *balloon)
{
    balloon->unk_178 = 0;
    balloon->node_names = &balloon_cloth_node_names;
    RS_transformReset(&balloon->RS_changeTransform());
    balloon->RS_applyTransform();
    balloon->model_handle = 0;
    balloon->RS_createModel();
    balloon->cloth = 0;
    balloon->ground = 0;
    balloon->pole = 0;
    balloon->blast = 0;
    balloon->blast_time = 2.0f;
    RS_objectAddType(balloon, GRP_HARMLESS);
    RS_objectAddType(balloon, GRP_DRAW_NOT_IN_TGT_COMP);
    balloon->is_over_nothing = 0;
    if (player_manager)
        balloon->is_over_nothing = player_manager->RS_hasFlag(PLAYERS_WITHOUT_GROUND) ? 1 : 0;
    if (balloon->is_over_nothing)
        balloon->life = 6.0f;
    else
        balloon->life = 12.0f;
    balloon->bottom.RS_set(0.0f, -balloon->RS_getSphere()->radius * 0.7f, 0.0f);
    balloon->top.RS_set(0.0f, balloon->RS_getSphere()->radius * 0.8f, 0.0f);
    balloon->has_landed = 0;
    balloon->bones = 0;
    balloon->parent_bones = 0;
    balloon->fire_handles = 0;
    balloon->fire_count = 0;
    return 1;
}

}

// Takes a force out of a system and deletes it.
static inline void RS_removeForce(PHYSICSparticleSystem &system, PHYSICSforce *force)
{
    for (unsigned int i = 0; i < system.forces.RS_getCount(); i++) {
        if (system.forces[i] != force)
            continue;
        system.forces.RS_removeAt(i);
        delete force;
        break;
    }
}

// Moves the cloth of a balloon for one frame: it falls, slides along what it falls on, and is removed after a while.
void OBJballoonCloth::RS_update()
{
    if (cloth) {
        Transform &transform = RS_changeTransform();
        Vec3 way;

        RS_moveHeldParticles();
        transform.velocity.RS_addScaled(y_vector, frame_seconds * -78.4f);
        way.RS_setScaled(transform.velocity, frame_seconds);
        if (!RS_isNear(way, zero_vector, 0.0001f)) {
            Vec3 direction = way;
            float length = RS_vec3Normalize(&direction);
            GroundHit hit;
            Vec3 start;

            start.RS_setSum(transform.position, bottom);
            if (RS_collideSweepRef(start, direction, length, 1.0f, RAY_USUAL, &hit, 0, 0, 0, 0)
                || RS_collideRay(&start, &direction, length, RAY_USUAL, &hit, 0, 0, 0, 0)) {
                const Vec3 &normal = hit.normal;
                Vec3 &velocity = transform.velocity;
                float speed = normal.RS_dot(velocity);
                if (speed < 0.0f) {
                    Vec3 into = normal; // the part of its velocity that goes into the ground
                    into.RS_scale(speed);
                    Vec3 along = velocity;
                    along.RS_subtract(into);
                    into.RS_scale(0.0f);
                    along.RS_scale(0.8f);
                    velocity.RS_setDifference(along, into);

                    Vec3 gravity;
                    gravity.RS_set(0.0f, -2940.0f, 0.0f);
                    cloth->RS_setGravity(gravity);
                    if (!has_landed)
                        has_landed = 1;
                }
            }
        }

        transform.speed = RS_vec3Length(&transform.velocity);
        transform.position.RS_addScaled(transform.velocity, frame_seconds);
        if (pole)
            pole->RS_setPosition(transform.position);
        if (!balloon_bone_count) {
            for (unsigned int i = 0; i < cloth->system.RS_getParticleCount(); i++) {
                if (cloth->system.inverse_masses[i].u.values[0] == 0.0f)
                    cloth->system.positions[i] = this->transform.position;
            }
        }
        cloth->RS_step(1.0f / 60.0f);
        if (model_handle)
            RS_modelInstanceUpdatePose(model_handle);
        RS_moveBones();
        RS_moveFires();
        cloth->transform = this->transform;
        if (blast) {
            blast_time -= frame_seconds;
            if (blast_time <= 0.0f) {
                RS_removeForce(cloth->system, blast);
                blast = 0;
            } else {
                blast->strength += blast->strength * frame_seconds;
            }
        }
    }

    life -= frame_seconds;
    if (is_over_nothing && life < 3.0f && !fire_handles)
        fn_7F23A5A0(this);
    if (life <= 0.0f) {
        RS_forgetFires();
        RS_objectRemove(this);
    }
}

// Makes the cloth of a balloon: a net whose first row and middle are held by the model, the springs in it, its gravity, the ground that it
// falls on and the pole that it hangs around.
void OBJballoonCloth::RS_makeCloth()
{
    unsigned int rows = BALLOON_CLOTH_ROWS;
    unsigned int columns = BALLOON_CLOTH_COLUMNS;
    float width = 100.0f;

    cloth = new PHYSICScloth(rows * columns + 1);

    // At first the net lies flat.
    PHYSICSlargeVector start(rows * columns + 1);
    Vec3 middle;
    Vec3 size;
    middle.RS_set(0.0f, 0.0f, 0.0f);
    size.RS_set(columns, rows, 1.0f);
    cloth->RS_setGridSize(size);
    unsigned int particle = 0;
    for (unsigned int row = 0; row < rows; row++) {
        for (unsigned int column = 0; column < columns; column++) {
            start[particle].u.values[0] = middle.u.values[0] + ((float)column / (float)(columns - 1) - 0.5f) * width;
            start[particle].u.values[1] = 0.0f;
            start[particle].u.values[2] = middle.u.values[2] + (0.5f - (float)row / (float)(rows - 1)) * width;
            particle++;
        }
    }
    start[rows * columns].u.values[0] = width * 0.5f;
    start[rows * columns].u.values[1] = 0.0f;
    start[rows * columns].u.values[2] = width * 0.5f;
    cloth->RS_setPositions(start);

    cloth->RS_setMass(10.0f);
    for (unsigned int row = 0; row < rows; row++) {
        for (unsigned int column = 0; column < columns; column++)
            RS_getClothSystem(cloth).RS_setParticleMass(row * columns + column, row * 10.0f + 10.0f);
    }
    RS_getClothSystem(cloth).RS_holdParticle(rows * columns);
    for (unsigned int column = 0; column < columns; column++)
        RS_getClothSystem(cloth).RS_holdParticle(column);

    cloth->RS_setDefaults();
    cloth->system.method = PHYSICS_EXPLICIT;
    cloth->system.RS_reserveForces(rows * columns * 5 + columns + 2);
    cloth->neighbour_stiffness = 100.0f;
    cloth->neighbour_damping_part = 0.1f;
    cloth->diagonal_stiffness = 100.0f;
    cloth->diagonal_damping_part = 0.1f;
    cloth->bend_stiffness = 100.0f;
    cloth->bend_damping_part = 0.1f;
    cloth->max_stretch = 1.1f;
    RS_findBones();

    // The springs are nearly as long as they would be if the columns were straight and flat.
    Vec3 center = cloth->system.positions[balloon_bone_count - 1];
    Vec3 direction;
    PHYSICSlargeVector rest(cloth->system.particle_count);
    rest[balloon_bone_count - 1] = center;
    for (unsigned int column = 0; column < columns; column++) {
        direction.RS_setDifference(cloth->system.positions[column], center);
        direction.u.values[1] = 0.0f;
        RS_vec3Normalize(&direction);

        Vec3 before = center;
        float length = 0.0f;
        for (unsigned int row = 0; row < rows; row++) {
            Vec3 position = cloth->system.positions[row * columns + column];
            length += RS_distance(before, position);

            Vec3 flat;
            flat.RS_setAlong(center, direction, length);
            flat.RS_setLerp(position, flat, 0.8f);
            rest[row * columns + column] = flat;
            before = position;
        }
    }
    cloth->RS_makeSprings(1, 1, 1, &rest);

    Vec3 pull;
    pull.RS_set(0.0f, -343.0f, 0.0f);
    cloth->RS_setGravity(pull);
    pull.RS_set(0.0f, 1000.0f, 0.0f); // never read
    cloth->RS_makeMatrices();
    cloth->is_drawn = 1;
    cloth->unk_1b0 = 1;

    // It was made around the middle of the world.
    Transform place;
    RS_transformReset(&place);
    cloth->transform = place;
    Matrix34 matrix;
    Mtx43ToMtxScaled(&transform, matrix);
    cloth->RS_moveTo(matrix, 1);

    cloth->system.RS_reserveCollisionObjects(2);
    ground = new PHYSICScollisionGame;
    ground->friction = -0.5f;
    ground->bounce = 0.2f;
    ground->unk_44 = 0;
    ground->unk_40 = 1;
    ground->radius = 1.0f;
    ground->unk_58 = 1;
    cloth->system.first_move_collides = 1;
    cloth->system.RS_addCollisionObject(ground);

    pole = new PHYSICScollisionCylinder;
    pole->friction = -1.0f;
    pole->bounce = 0.0f;
    pole->unk_44 = 1;
    pole->unk_40 = 1;
    pole->radius = RS_distance(cloth->system.positions[0], cloth->system.positions[balloon_bone_count - 1]);
    pole->RS_setPosition(transform.position);
    pole->axis = transform.rotation[1];
    cloth->system.RS_addCollisionObject(pole);
}

// Finds the bones of a balloon's cloth in its model, connects them with the particles and puts those where the bones are.
void OBJballoonCloth::RS_findBones()
{
    for (unsigned int i = 0; i < cloth->system.RS_getParticleCount(); i++)
        cloth->RS_setParticleId(i, -1);

    if (!balloon_bone_count || !model_handle)
        return;

    bones = new Matrix34 *[balloon_bone_count];
    parent_bones = new Matrix34 *[balloon_bone_count];
    for (unsigned int i = 0; i < balloon_bone_count; i++) {
        bones[i] = RS_getBone(model_handle, balloon_bone_nodes[i]);
        if (balloon_parent_nodes[i] != -1)
            parent_bones[i] = RS_getBone(model_handle, balloon_parent_nodes[i]);
        else
            parent_bones[i] = 0;
    }

    for (unsigned int i = 0; i < balloon_bone_count; i++)
        cloth->RS_setParticleId(i, balloon_bone_nodes[i]);

    for (unsigned int i = 0; i < balloon_bone_count; i++) {
        int particle = cloth->RS_findParticle(balloon_bone_nodes[i]);
        if (particle != -1) {
            Vec3 position;
            Matrix34 next; // where the balloon will be in the next frame

            RS_getPosition(position, *bones[i]);
            Transform moved = transform;
            moved.position.RS_addScaled(moved.velocity, frame_seconds);
            Mtx43ToMtxScaled(&moved, next); // the places stay in the model's own space here
            cloth->system.positions[particle] = position;
        }
    }
}

// Gives the particles of a balloon's cloth that are held the velocity that takes them to their bones within one frame.
void OBJballoonCloth::RS_moveHeldParticles()
{
    if (!balloon_bone_count || !model_handle)
        return;

    for (unsigned int i = 0; i < balloon_bone_count; i++) {
        int particle = cloth->RS_findParticle(balloon_bone_nodes[i]);
        if (particle != -1 && cloth->system.inverse_masses[particle].u.values[0] == 0.0f) {
            Vec3 position;
            Matrix34 next; // where the balloon will be in the next frame
            RS_getPosition(position, *bones[i]);
            Transform moved = transform;
            moved.position.RS_addScaled(moved.velocity, frame_seconds);
            Mtx43ToMtxScaled(&moved, next);
            PSMTXMultVec(&position, next, &position);

            Vec3 velocity;
            velocity.RS_setDifference(position, cloth->system.positions[particle]);
            velocity.RS_scale(60.0f);
            cloth->system.velocities[particle] = velocity;
        }
    }
}

// Moves the bones of a balloon's cloth to the particles that move freely, and turns the bones above them so that they point there.
void OBJballoonCloth::RS_moveBones()
{
    if (!balloon_bone_count || !model_handle)
        return;

    for (unsigned int i = 0; i < balloon_bone_count; i++) {
        int particle = cloth->RS_findParticle(balloon_bone_nodes[i]);
        if (particle == -1 || cloth->system.inverse_masses[particle].u.values[0] == 0.0f)
            continue;

        Vec3 position = cloth->system.positions[particle];
        Matrix34 next; // where the balloon will be in the next frame

        Transform moved = this->transform;
        moved.position.RS_addScaled(moved.velocity, frame_seconds);
        Mtx43ToMtxScaled(&moved, next);
        RS_mtxInverse(next, next);
        PSMTXMultVec(&position, next, &position);
        (*bones[i])[0][3] = position.u.values[0];
        (*bones[i])[1][3] = position.u.values[1];
        (*bones[i])[2][3] = position.u.values[2];
        if (parent_bones[i] && parent_bones[i] != bones[balloon_bone_count - 1]) {
            Matrix34 *parent = parent_bones[i];
            Vec3 from;
            Vec3 direction;
            Transform transform;

            RS_getPosition(from, *parent);
            direction.RS_setDifference(position, from);
            RS_vec3Normalize(&direction);
            RS_transformFromMtx(&transform, *parent);
            RS_transformAimAxis(&transform, &direction, 0);
            Mtx43ToMtxScaled(&transform, *parent);
        }
    }

    // The last row has nothing to point at: it points where the row above it does.
    unsigned int count = BALLOON_CLOTH_ROWS * BALLOON_CLOTH_COLUMNS;
    for (unsigned int i = (BALLOON_CLOTH_ROWS - 1) * BALLOON_CLOTH_COLUMNS; i < count; i++) {
        if (parent_bones[i] && parent_bones[i] != bones[balloon_bone_count - 1]) {
            Matrix34 *bone = bones[i];
            Vec3 position; // never read
            Vec3 direction;
            Transform transform;

            RS_getPosition(position, *bone);
            direction.RS_set((*parent_bones[i])[0][0], (*parent_bones[i])[1][0], (*parent_bones[i])[2][0]);
            RS_transformFromMtx(&transform, *bone);
            RS_transformAimAxis(&transform, &direction, 0);
            Mtx43ToMtxScaled(&transform, *bone);
        }
    }
}

// Moves the fires on the cloth of a balloon to where their particles of it are now.
void OBJballoonCloth::RS_moveFires()
{
    if (!fire_handles || !fire_count)
        return;

    for (unsigned int i = 0; i < fire_count; i++) {
        if (fire_handles[i] == -1)
            continue;

        WObject *fire = RS_handleResolve(fire_handles[i]);
        if (!fire) {
            fire_handles[i] = -1;
        } else {
            int particle = cloth->RS_findParticle(balloon_fire_particles[i]);

            fire->RS_changeTransform().position = cloth->system.positions[particle];
            fire->RS_applyTransform();
        }
    }
}

// Destructor of the cloth of a balloon: frees all that belongs to it.
OBJballoonCloth::~OBJballoonCloth()
{
    RS_free();
}

// Creates the cloth of a balloon and sets it up.
OBJballoonCloth *OBJballoonCloth::RS_create(int type)
{
    OBJballoonCloth *cloth = new OBJballoonCloth(type);
    cloth->RS_init();
    return cloth;
}

void OBJballoonCloth::RS_delete()
{
    delete this;
}

// Gives the cloth of a balloon its model, if it has one.
void OBJballoonCloth::RS_createModel()
{
    if (!balloon_cloth_model_name)
        return;
    model_handle = RS_modelInstanceCreate(balloon_cloth_model_name, 1, 0, (ModelNameEntry *)&balloon_cloth_node_names);
    RS_modelInstanceUpdatePose(model_handle);
}

// It does not move.
static inline void RS_stopTransform(Transform &transform)
{
    transform.velocity.RS_setAll(0.0f);
    transform.speed = 0.0f;
}

// Puts the cloth of a balloon in a place, where it hangs still, and makes it.
void OBJballoonCloth::RS_start(const Transform *place)
{
    Transform &transform = RS_changeTransform();

    transform = *place;
    RS_stopTransform(transform);
    RS_applyTransform();
    RS_makeCloth();
}

// Frees all that belongs to the cloth of a balloon.
void OBJballoonCloth::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (cloth) {
        delete cloth;
        cloth = 0;
    }
    if (bones) {
        delete[] bones;
        bones = 0;
    }
    if (parent_bones) {
        delete[] parent_bones;
        parent_bones = 0;
    }
    if (fire_handles)
        RS_forgetFires();
    RS_objectRemoveType(this, GRP_HARMLESS);
    RS_objectRemoveType(this, GRP_DRAW_NOT_IN_TGT_COMP);
}

// Puts the balloon's cloth back to how it was at the start, around where its transform is now.
void OBJballoonCloth::RS_reset()
{
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    cloth->RS_reset();
    cloth->RS_move(transform.position);
}

// Goes through the particles that the fires of a balloon's cloth move with, and does nothing with them.
void fn_7F23A5A0(OBJballoonCloth *)
{
    unsigned int count = 0;

    while (balloon_fire_particles[count] != -1)
        count++;
}

// Forgets the fires on the cloth of a balloon. They go on burning.
void OBJballoonCloth::RS_forgetFires()
{
    if (!fire_handles || !fire_count)
        return;

    for (unsigned int i = 0; i < fire_count; i++) {
        if (fire_handles[i] != -1 && !RS_handleResolve(fire_handles[i]))
            fire_handles[i] = -1;
    }
    delete[] fire_handles;
    fire_count = 0;
}


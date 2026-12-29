// The class CLOTH.

class type_info;
#pragma implementation "CLOTH"

#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/cloth.h"
#include "system/array.h"
#include "system/array_code.h"

enum { MAX_NODE_PATH = 128 };

// Makes the particles, springs and colliders for a piece of cloth from the model of the object, and lets it hang as in the animation.
void CLOTH::RS_init(ClothShape *new_shape)
{
    shape = new_shape;
    stiffness = 1.0f;
    hold = 0.0f;
    moves_along = 0;
    limits_hold = 1;
    transform = object->transform;
    RS_modelInstanceUpdatePose(object->model_handle);

    vertex_count = RS_collectVertices(vertices);
    cloth = new PHYSICScloth(vertex_count);
    cloth->RS_setDefaults();
    cloth->RS_setMass(10.0f);
    cloth->system.method = PHYSICS_EXPLICIT;
    cloth->system.RS_reserveForces(vertex_count * 5 + 7);
    cloth->neighbour_stiffness = stiffness * 100.0f;
    cloth->neighbour_damping_part = 0.1f;
    cloth->diagonal_stiffness = stiffness * 100.0f;
    cloth->diagonal_damping_part = 0.1f;
    cloth->bend_stiffness = stiffness * 100.0f;
    cloth->bend_damping_part = 0.1f;
    cloth->max_stretch = 1.1f;
    cloth->system.RS_setHasNormals(1);

    Vec3 vector;
    vector.RS_set(0.0f, -19.6f, 0.0f);
    cloth->RS_setGravity(vector);
    cloth->RS_setDrag(3.0f);
    vector.RS_setScaled(transform.rotation[2], -1.0f);
    cloth->RS_setWindDirection(vector, 0.0f);
    cloth->wind->strength = 0.05f;
    follows_object = 1;

    for (unsigned int i = 0; i < vertex_count; i++) {
        if (vertices[i].hold == 1.0f)
            cloth->system.RS_holdParticle(i);
    }

    RS_findNodes();
    RS_setParticleIds();
    RS_placeParticles();
    RS_setStart(*cloth);
    RS_findNeighbours(neighbours);
    RS_makeSprings();
    cloth->RS_makeMatrices();
    cloth->unk_1b0 = 1;

    // The places are still those in the model: from there to where the object is.
    Transform start;
    RS_transformReset(&start);
    cloth->transform = start;
    Matrix34 matrix;
    Mtx43ToMtxScaled(&transform, matrix);
    cloth->RS_moveTo(matrix, 1);
    RS_makeColliders();
}

// Puts the cloth back to where the animation has it and lets it swing for a sixth of a second, so that it hangs right at once.
void CLOTH::RS_reset()
{
    transform = object->transform;
    RS_setSpeed(transform, 0.0f);
    transform.velocity.RS_clear();
    RS_placeParticles();
    cloth->system.velocities.RS_clear();

    Transform start;
    RS_transformReset(&start);
    cloth->transform = start;
    Matrix34 matrix;
    Mtx43ToMtxScaled(&transform, matrix);
    cloth->RS_moveTo(matrix, 1);

    int old_limits_hold = limits_hold;
    float old_hold = hold;
    limits_hold = 0;
    hold = 0.0f;
    for (unsigned int i = 0; i < 10; i++)
        RS_step(1.0f / 60.0f);
    limits_hold = old_limits_hold;
    hold = old_hold;
}

// Collects the vertices of a cloth from its edges, each of them once.
int CLOTH::RS_collectVertices(Array<ClothVertex> &result) const
{
    result.RS_clear();
    result.RS_reserve(shape->link_count);
    for (unsigned int i = 0; i < shape->link_count; i++) {
        int node_a = shape->links[i].a.node;
        int node_b = shape->links[i].b.node;
        int has_a = 0;
        int has_b = 0;

        for (unsigned int j = 0; j < result.RS_getCount(); j++) {
            if (node_a == result[j].node)
                has_a = 1;
            else if (node_b == result[j].node)
                has_b = 1;
        }
        if (!has_a)
            result.RS_add(shape->links[i].a);
        if (!has_b)
            result.RS_add(shape->links[i].b);
    }
    return result.RS_getCount();
}

// Whether the ways from one particle to two others point in different directions, so that they give a normal. If they are opposite, or one of
// the ways has no length, they don't.
int CLOTH::RS_isCorner(int middle, int a, int b) const
{
    PHYSICScloth *particles = cloth;
    Vec3 way_a;
    Vec3 way_b;

    way_a.RS_setDifference(particles->system.positions[a], particles->system.positions[middle]);
    way_b.RS_setDifference(particles->system.positions[b], particles->system.positions[middle]);
    if (RS_isNearZero(way_a) || RS_isNearZero(way_b))
        return 0;
    RS_vec3Normalize(&way_a);
    RS_vec3Normalize(&way_b);
    return !RS_isNear(RS_abs(way_a.RS_dot(way_b)), 1.0f);
}

// Finds two neighbours for each vertex, for its normal: the first one that it is connected to, and the first after it that is not in one line
// with both.
void CLOTH::RS_findNeighbours(Array<ClothNeighbours> &result) const
{
    result.RS_clear();
    result.RS_reserve(vertex_count);
    for (unsigned int i = 0; i < vertex_count; i++) {
        ClothNeighbours none;
        none.a = -1;
        none.b = -1;
        result.RS_add(none);
    }

    for (unsigned int i = 0; i < shape->link_count; i++) {
        unsigned short node_b = shape->links[i].b.node;
        unsigned short a = cloth->RS_findParticle(shape->links[i].a.node);
        unsigned short b = cloth->RS_findParticle(node_b);

        if (result[a].a == -1)
            result[a].a = b;
        else if (result[a].b == -1 && RS_isCorner(a, (unsigned short)result[a].a, b))
            result[a].b = b;
        if (result[b].a == -1)
            result[b].a = a;
        else if (result[b].b == -1 && RS_isCorner(b, (unsigned short)result[b].a, a))
            result[b].b = a;
    }
}

// Finds the matrices of the vertices' nodes and of the nodes that these hang on in the model. From that it works out which vertex hangs on
// which, and which ones have nothing below them.
void CLOTH::RS_findNodes()
{
    matrices = new Matrix34 *[vertex_count];
    parent_matrices = new Matrix34 *[vertex_count];

    unsigned short *path = new unsigned short[MAX_NODE_PATH];
    int path_length = 0;
    AnimState *animation = RS_modelInstanceGetAnimation(object->model_handle);

    for (unsigned int i = 0; i < RS_getVertexCount(); i++) {
        matrices[i] = RS_modelInstanceGetNodeMatrix(object->model_handle, vertices[i].node - 1, 0);
        parent_matrices[i] = 0;
        path_length = MAX_NODE_PATH;
        if (RS_animGetParentNodes(animation, path, &path_length, vertices[i].node) && path_length)
            parent_matrices[i] = RS_modelInstanceGetNodeMatrix(object->model_handle, path[path_length - 1] - 1, 0);
    }

    leaves.RS_clear();
    leaves.RS_reserve(vertex_count / 2);
    for (unsigned int i = 0; i < RS_getVertexCount(); i++) {
        int is_parent = 0;

        for (unsigned int j = 0; j < RS_getVertexCount(); j++) {
            if (i == j)
                continue;
            if (RS_getMatrix(i) == RS_getParentMatrix(j)) {
                is_parent = 1;
                break;
            }
        }
        if (!is_parent)
            leaves.RS_add(i);
    }

    parents.RS_clear();
    parents.RS_reserve(vertex_count);
    for (unsigned int i = 0; i < RS_getVertexCount(); i++) {
        int has_parent = 0;

        for (unsigned int j = 0; j < RS_getVertexCount(); j++) {
            if (i == j)
                continue;
            if (RS_getParentMatrix(i) == RS_getMatrix(j)) {
                has_parent = 1;
                parents.RS_add(j);
                break;
            }
        }
        if (!has_parent)
            parents.RS_add(-1);
    }

    delete[] path;
}

// Puts the particles to where the animation has their nodes, seen from the object, and gives them the y axes of the nodes as normals.
void CLOTH::RS_placeParticles()
{
    for (unsigned int i = 0; i < vertex_count; i++) {
        int particle = cloth->RS_findParticle(vertices[i].node);
        if (particle != -1) {
            Matrix34 &matrix = *matrices[i];
            Vec3 vector;

            vector.RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
            cloth->system.positions[particle] = vector;
            RS_mtxGetColumn(&vector, 1, matrix);
            cloth->system.normals[particle] = vector;
        }
    }
}

// Makes a spring for each edge of the cloth, as long as the edge is now.
void CLOTH::RS_makeSprings()
{
    float spring_stiffness = cloth->neighbour_stiffness;
    float damping = spring_stiffness * cloth->neighbour_damping_part;
    float stretch = cloth->max_stretch;

    for (unsigned int i = 0; i < shape->link_count; i++) {
        unsigned short node_b = shape->links[i].b.node;
        unsigned short a = cloth->RS_findParticle(shape->links[i].a.node);
        unsigned short b = cloth->RS_findParticle(node_b);
        PHYSICSforceSpring *spring = new PHYSICSforceSpring;
        Vec3 way;

        spring->RS_connect(SPRING_NEIGHBOURS, a, b);

        const Vec3 &from = cloth->system.positions[spring->RS_getParticle(0)];
        const Vec3 &to = cloth->system.positions[spring->RS_getParticle(1)];
        way.RS_setDifference(to, from);
        float length = RS_vec3Length(&way);
        spring->constrains = 1;
        spring->rest_length = length;
        spring->max_length = length * stretch;
        spring->stiffness = spring_stiffness;
        spring->damping = damping;
        spring->is_drawn = 1;
        cloth->system.RS_addForce(spring);
    }
}

// Makes what the cloth can't go through: the balls of the object's model, and the ground.
void CLOTH::RS_makeColliders()
{
    balls = new ModelBalls(object->model_handle, 6);
    if (balls && balls->count == 0) {
        delete balls;
        balls = 0;
    } else {
        spheres.RS_resize(balls->count, 1);
        for (int i = 0; i < balls->RS_getCount(); i++) {
            Sphere ball;
            balls->RS_getBall(&ball, i, object->matrix);

            PHYSICScollisionSphere *sphere = new PHYSICScollisionSphere;
            sphere->friction = -0.5f;
            sphere->bounce = 0.0f;
            sphere->unk_44 = 0;
            sphere->unk_40 = 1;
            sphere->radius = ball.radius;
            cloth->system.RS_addCollisionObject(sphere);
            sphere->unk_4c = 1;
            spheres.RS_add(sphere);
        }
    }

    PHYSICScollisionGame *game = new PHYSICScollisionGame;
    game->friction = -0.1f;
    game->bounce = 0.0f;
    game->unk_44 = 0;
    game->unk_40 = 1;
    game->radius = 0.0f;
    game->uses_height_only = 1;
    ground = game;
    cloth->system.RS_addCollisionObject(game);
}

// One number of a matrix, by its row and its column.
inline float RS_getEntry(const Matrix34 &matrix, int row, int column) { return matrix[row][column]; }

// Moves the nodes of the model to where the particles are, and turns each node so that its x axis points at the one that hangs on it.
void CLOTH::RS_poseModel()
{
    for (unsigned int i = 0; i < vertex_count; i++) {
        int particle = cloth->RS_findParticle(vertices[i].node);
        if (particle == -1 || cloth->system.inverse_masses[particle].u.values[0] == 0.0f)
            continue;

        Vec3 position = cloth->system.positions[particle];
        Matrix34 matrix;
        Matrix34 inverse;
        Transform place = transform;
        Vec3 home;

        Mtx43ToMtxScaled(&place, matrix);
        RS_mtxInverse(inverse, matrix);
        PSMTXMultVec(&position, inverse, &position);
        RS_mtxGetPosition(&home, *matrices[i]);

        float vertex_hold = RS_larger(vertices[i].hold, hold);
        if (!limits_hold) {
            float distance = RS_distance(home, position);
            vertex_hold = distance > hold ? (distance - hold) / distance : 0.0f;
        }
        position.RS_setLerp(position, home, vertex_hold);
        PSMTXMultVec(&cloth->system.positions[particle], matrix, &position);
        (*matrices[i])[0][3] = position.u.values[0];
        (*matrices[i])[1][3] = position.u.values[1];
        (*matrices[i])[2][3] = position.u.values[2];

        if (parent_matrices[i] && parents[i] != -1 && parents[parents[i]] != -1) {
            Matrix34 &parent = *parent_matrices[i];
            Vec3 from;
            Vec3 way;

            from.RS_set(RS_getEntry(parent, 0, 3), RS_getEntry(parent, 1, 3), RS_getEntry(parent, 2, 3));
            way.RS_setDifference(position, from);
            if (!RS_isNearZero(way)) {
                Transform turned;

                RS_vec3Normalize(&way);
                RS_transformFromMtx(&turned, parent);
                RS_transformAimAxis(&turned, &way, 0);
                Mtx43ToMtxScaled(&turned, parent);
            }
        }
    }

    // A node at an end has none after it that could give it a direction, so it takes over that of the node it hangs on.
    for (unsigned int i = 0; i < leaves.RS_getCount(); i++) {
        int leaf = leaves[i];
        if (parent_matrices[leaf]) {
            Matrix34 &matrix = *matrices[leaf];
            Vec3 position;
            Vec3 way;
            Transform turned;

            // position is never read.
            position.RS_set(RS_getEntry(matrix, 0, 3), RS_getEntry(matrix, 1, 3), RS_getEntry(matrix, 2, 3));
            Matrix34 &parent = *parent_matrices[leaf];
            way.RS_set(RS_getEntry(parent, 0, 0), RS_getEntry(parent, 1, 0), RS_getEntry(parent, 2, 0));
            RS_transformFromMtx(&turned, matrix);
            RS_transformAimAxis(&turned, &way, 0);
            Mtx43ToMtxScaled(&turned, matrix);
        }
    }
}

// Puts the particles without a mass, which hold the cloth, to where the animation has their nodes.
void CLOTH::RS_moveHeldParticles()
{
    if (RS_isNearZero(RS_larger(retrace_seconds, frame_seconds)))
        return;

    for (unsigned int i = 0; i < vertex_count; i++) {
        int particle = cloth->RS_findParticle(vertices[i].node);
        if (particle != -1 && cloth->system.inverse_masses[particle].u.values[0] == 0.0f) {
            Matrix34 &node = *matrices[i];
            Vec3 position;

            position.RS_set(node[0][3], node[1][3], node[2][3]);
            Matrix34 matrix;
            Transform place = transform;
            Mtx43ToMtxScaled(&place, matrix);
            PSMTXMultVec(&position, matrix, &position);

            // the velocity that takes it there is worked out, but then it is set to 0.
            Vec3 velocity;
            velocity.RS_setDifference(position, cloth->system.positions[particle]);
            velocity.RS_scale(1.0f / RS_larger(retrace_seconds, frame_seconds));
            velocity.RS_clear();
            cloth->system.velocities[particle] = zero_vector;
            cloth->system.positions[particle] = position;
        }
    }
}

// Works out the normals of the particles: at right angles to the ways to two neighbours, or if that is not possible, the y axis of the node.
void CLOTH::RS_updateNormals()
{
    for (unsigned int i = 0; i < vertex_count; i++) {
        RS_mtxGetColumn(&cloth->system.normals[i], 1, *matrices[i]);
        if (neighbours[i].a != -1 && neighbours[i].b != -1) {
            Vec3 way_a;
            Vec3 way_b;

            way_a.RS_setDifference(RS_getClothSystem(cloth).positions[neighbours[i].a], RS_getClothSystem(cloth).positions[i]);
            way_b.RS_setDifference(RS_getClothSystem(cloth).positions[neighbours[i].b], RS_getClothSystem(cloth).positions[i]);
            if (!RS_isNearZero(way_a) && !RS_isNearZero(way_b)) {
                RS_vec3Normalize(&way_a);
                RS_vec3Normalize(&way_b);
                if (!RS_isNear(RS_abs(way_a.RS_dot(way_b)), 1.0f))
                    RS_vec3Cross(&cloth->system.normals[i], &way_a, &way_b);
            }
        }
    }
}

// Lets the cloth move for this time. A vertex must not swing past the one at the top of its row: it stays on the side of the object where it
// hung at the start.
void CLOTH::RS_step(float seconds)
{
    Vec3 wind;

    RS_moveSpheres();
    if (RS_isNearZero(transform.speed) || RS_isNearZero(transform.velocity))
        wind.RS_setScaled(transform.rotation[2], 1.0f);
    else
        wind.RS_setNegative(transform.velocity);
    cloth->RS_setWind(wind);
    RS_moveHeldParticles();
    RS_updateNormals();
    cloth->RS_step(seconds);

    for (unsigned int i = 0; i < vertex_count; i++) {
        int particle = cloth->RS_findParticle(vertices[i].node);
        if (particle == -1 || cloth->system.inverse_masses[particle].u.values[0] == 0.0f)
            continue;

        Vec3 start = cloth->start_positions[particle];
        Vec3 position = cloth->system.positions[particle];
        Matrix34 matrix;
        Matrix34 inverse;
        Transform place = transform;
        place.position.RS_addScaledBy(place.velocity, RS_larger(retrace_seconds, frame_seconds));
        if (dynamic_cast<LukeCharacter *>(object)) {
            Transform node; // Luke's cloth stays on one side of this node
            RS_modelGetNodeTransform(&node, object->model_handle, &place, 40);
            place = node;
        }

        Mtx43ToMtxScaled(&place, matrix);
        RS_mtxInverse(inverse, matrix);
        PSMTXMultVec(&position, inverse, &position);

        int top = i;
        while (parents[top] != -1)
            top = parents[top];

        Vec3 top_position = start;
        int top_particle = cloth->RS_findParticle(vertices[top].node);
        if (particle != -1) { // BUG: always true here; it does not look whether there is a top_particle
            top_position = cloth->system.positions[top_particle];
            PSMTXMultVec(&top_position, inverse, &top_position);
        }
        if (start.u.values[2] > 0.0f && position.u.values[2] < top_position.u.values[2]) {
            position.u.values[2] = top_position.u.values[2];
            PSMTXMultVec(&position, matrix, &position);
            cloth->system.positions[particle] = position;
        } else if (start.u.values[2] < 0.0f && position.u.values[2] > top_position.u.values[2]) {
            position.u.values[2] = top_position.u.values[2];
            PSMTXMultVec(&position, matrix, &position);
            cloth->system.positions[particle] = position;
        }
    }
    RS_poseModel();
}

// Moves the balls that the cloth falls on to where the model has them now. They always count as standing still.
void CLOTH::RS_moveSpheres()
{
    if (balls && spheres.RS_getCount()) {
        Matrix34 matrix;

        Mtx43ToMtxScaled(&transform, matrix);
        for (int i = 0; i < balls->RS_getCount(); i++) {
            Sphere ball;

            balls->RS_getBall(&ball, i, matrix);
            spheres[i]->RS_setPosition(ball.center);
            spheres[i]->RS_setVelocity(zero_vector);
        }
    }
}

// The update of a cloth for one frame. If the object has jumped somewhere else or has turned very quickly, the cloth starts again from the
// animation; those of the players never do.
void CLOTH::RS_update()
{
    Transform old = transform;

    transform = object->transform;
    if (follows_object) {
        if (RS_objOwnerPlayerIndex(object) < 0) {
            if (RS_getSpeed(transform) > 7.0f || RS_distance(old.position, transform.position) > 0.2f
                || RS_abs(RS_toDegrees(RS_acos(transform.rotation[2].RS_dot(old.rotation[2])))) > 20.0f) {
                RS_reset();
                return;
            }
        }
        if ((RS_objOwnerPlayerIndex(object) < 0 && RS_distance(old.position, transform.position) > 1.0f) || moves_along) {
            Matrix34 matrix;

            Mtx43ToMtxScaled(&transform, matrix);
            cloth->RS_moveTo(matrix, 0);
        }
    }
    RS_step(RS_larger(retrace_seconds, frame_seconds));
    cloth->RS_draw(RS_larger(retrace_seconds, frame_seconds));
    cloth->transform = transform;
}

// Constructor of the cloth of an object. RS_open makes the rest.
CLOTH::CLOTH(R3Object *object) : object(object), vertices(0), leaves(0), parents(0), neighbours(0), spheres(0), unk_ac(0)
{
    cloth = 0;
    matrices = 0;
    parent_matrices = 0;
    balls = 0;
    ground = 0;
    RS_transformReset(&transform);
}

// Removes a piece of cloth: everything that was made for it, and then its arrays, which free their items by themselves.
CLOTH::~CLOTH()
{
    RS_free();
}

// Removes everything that RS_open has made, except the colliders themselves.
void CLOTH::RS_free()
{
    if (cloth) {
        delete cloth;
        cloth = 0;
    }
    if (matrices) {
        delete[] matrices;
        matrices = 0;
    }
    if (parent_matrices) {
        delete[] parent_matrices;
        parent_matrices = 0;
    }
    if (balls) {
        delete balls;
        balls = 0;
    }
}

// Sets how much the air slows the cloth down.
void CLOTH::RS_setDrag(float amount)
{
    cloth->RS_setDrag(amount);
}

// Sets how strongly the wind pushes the cloth.
void CLOTH::RS_setWindStrength(float strength)
{
    cloth->wind->strength = strength;
}

// Gives each particle the number of its node, by which RS_findParticle finds it.
void CLOTH::RS_setParticleIds()
{
    for (unsigned int i = 0; i < vertex_count; i++)
        cloth->RS_setParticleId(i, vertices[i].node);
}

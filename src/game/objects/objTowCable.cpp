// The classes OBJtowCable and OBJminiTowCable.

class type_info;
#pragma implementation "OBJtowCable"
#pragma implementation "OBJminiTowCable"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/target_computer.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "objects/tow_cable.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "system/array_code.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

extern Transform tow_cable_start; // the answer
extern TextureObject tow_cable_texture_object;
extern Material tow_cable_material;
extern Transform mini_tow_cable_start; // the answer

// Sets it up for a player. Always returns 1.
int OBJtowCable::RS_init(PLAYER *player)
{
    this->player = player;
    flags = 0;
    cloth = 0;
    target_points = 0;
    springs = 0;
    spring_count = 0;
    ground = 0;
    body = 0;
    for (unsigned int i = 0; i < TOW_CABLE_LEGS; i++)
        legs[i] = 0;
    walker_force = 0;
    segment_length = 0.7f;
    max_particle_count = 200;
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    tow_cable_texture = 0;
    RS_loadMaterial();
    RS_createRope();
    RS_reset();
    RS_objectAddType(this, GRP_TOWCABLE);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    return 1;
}

// It is not attached to anything, and nothing of it is reeled out.
void OBJtowCable::RS_reset()
{
    attached_time = 0.0f;
    particle_count = 0;
    is_hidden = 0;
    target_handle = NO_HANDLE;
    flags &= ~(TOW_CABLE_IS_ATTACHED | TOW_CABLE_UNK_2);

    if (target_points) {
        for (unsigned int i = 0; i < RS_getMaxParticleCount(); i++)
            target_points[i] = -1;
    }
    if (cloth) {
        for (unsigned int i = 0; i < RS_getClothSystem(cloth).particle_count; i++)
            RS_getClothSystem(cloth).RS_holdParticle(i);
        for (unsigned int i = 0; i < RS_getSpringCount(); i++)
            springs[i]->is_enabled = 0;
    }
    if (walker_force)
        walker_force->object_handle = NO_HANDLE;

    last_place.RS_clear();
    round_count = 0;
    side = first_side = -1;
    range = 0.0f;
    direction = 0;
    trip_time = 0.0f;
    camera_id = -1;
}

// Makes its particles, the springs between them, and what they collide with: the ground and the legs of the walker.
void OBJtowCable::RS_createRope()
{
    cloth = new PHYSICScloth(RS_getMaxParticleCount());

    PHYSICSlargeVector start(RS_getMaxParticleCount());
    Vec3 place;
    place.RS_set(0.0f, 0.0f, 0.0f);

    Vec3 size;
    size.RS_set(RS_getMaxParticleCount(), 1.0f, 1.0f);
    cloth->RS_setGridSize(size);
    for (unsigned int i = 0; i < RS_getMaxParticleCount(); i++) {
        start[i].u.values[0] = place.u.values[0];
        start[i].u.values[1] = place.u.values[1];
        start[i].u.values[2] = place.u.values[2] + i * RS_getSegmentLength();
    }
    cloth->RS_setPositions(start);
    cloth->RS_setMass(100.0f);
    for (unsigned int i = 0; i < RS_getMaxParticleCount(); i++) {
        RS_getClothSystem(cloth).RS_holdParticle(i);
        RS_getClothSystem(cloth).velocities[i] = zero_vector;
    }

    RS_getClothSystem(cloth).RS_reserveForces(RS_getMaxParticleCount() + 1);
    cloth->RS_setDefaults();
    RS_getClothSystem(cloth).method = PHYSICS_EXPLICIT;
    cloth->neighbour_stiffness = 500.0f;
    cloth->neighbour_damping_part = 0.1f;
    cloth->diagonal_stiffness = 1000.0f;
    cloth->diagonal_damping_part = 0.1f;
    cloth->bend_stiffness = 1000.0f;
    cloth->bend_damping_part = 0.1f;
    cloth->max_stretch = 1.1f;
    RS_getClothSystem(cloth).constraint_passes = 1;

    float damping = cloth->neighbour_stiffness * cloth->neighbour_damping_part;
    spring_count = 0;
    springs = new PHYSICSforceSpring *[RS_getMaxParticleCount()];
    RS_memClear(springs, RS_getMaxParticleCount());
    for (unsigned int i = 0; i < RS_getMaxParticleCount() - 1; i++) {
        PHYSICSforceSpring *spring = new PHYSICSforceSpring;
        spring->particles[1] = i + 1;
        spring->particles[0] = i;
        spring->kind = SPRING_NEIGHBOURS;

        Vec3 way;
        way.RS_setDifference(RS_getClothSystem(cloth).RS_getPosition(spring->RS_getParticle(1)),
                             RS_getClothSystem(cloth).RS_getPosition(spring->RS_getParticle(0)));
        spring->rest_length = RS_vec3Length(&way);
        spring->max_length = spring->rest_length * cloth->max_stretch;
        spring->constrains = 1;
        spring->stiffness = cloth->neighbour_stiffness;
        spring->damping = damping;
        spring->is_drawn = 0;
        spring->is_enabled = 0;
        springs[spring_count++] = spring;
        RS_getClothSystem(cloth).RS_addForce(spring);
    }

    cloth->RS_makeMatrices();
    cloth->is_drawn = 0;
    cloth->unk_1b0 = 1;
    cloth->transform = transform;
    target_points = new int[RS_getMaxParticleCount()];
    for (unsigned int i = 0; i < RS_getMaxParticleCount(); i++)
        target_points[i] = -1;

    RS_getClothSystem(cloth).first_move_collides = 0;
    RS_getClothSystem(cloth).second_move_collides = 1;
    RS_getClothSystem(cloth).pushes_out = 1;
    RS_getClothSystem(cloth).RS_reserveCollisionObjects(1 + TOW_CABLE_LEGS);

    ground = new PHYSICScollisionGame;
    ground->friction = -0.1f;
    ground->bounce = 0.0f;
    ground->unk_44 = 0;
    ground->unk_40 = 1;
    ground->radius = 0.0f;
    ground->uses_height_only = 1;
    RS_getClothSystem(cloth).RS_addCollisionObject(ground);

    for (unsigned int i = 0; i < TOW_CABLE_LEGS; i++) {
        legs[i] = new PHYSICScollisionCylinder;
        legs[i]->friction = -0.1f;
        legs[i]->bounce = 0.0f;
        legs[i]->unk_44 = 1;
        legs[i]->unk_40 = 1;
        RS_getClothSystem(cloth).RS_addCollisionObject(legs[i]);
    }
}

// Moves the collision objects to where the legs of the walker are now. Each leg is a cylinder in the middle between two of the points for the cable.
void OBJtowCable::RS_updateLegs()
{
    if (target_handle != NO_HANDLE) {
        R3Object *object = RS_handleToObject(target_handle);
        if (object) {
            TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
            if (target) {
                if (body) {
                    body->RS_setPosition(object->RS_getSphere()->center);

                    Vec3 velocity;
                    velocity.RS_clear();
                    body->RS_setVelocity(velocity);
                }
                for (int i = 0; i < TOW_CABLE_LEGS; i++) {
                    if (legs[i]) {
                        Vec3 front;
                        Vec3 back;
                        Vec3 place;

                        target->RS_getTowPoint(i, &front);
                        target->RS_getTowPoint(i + TOW_CABLE_LEGS, &back);
                        place.RS_setLerp(front, back, 0.5f);

                        Vec3 old_place = legs[i]->RS_getPosition();
                        legs[i]->RS_setPosition(place);

                        Vec3 velocity;
                        velocity.RS_setScaledDifference(place, old_place, 60.0f);
                        legs[i]->RS_setVelocity(velocity);
                    }
                }
            }
        }
    }
}

// It is shot at a walker. The first particle is attached there, and as many more as it takes to reach the snowspeeder are added in a line.
void OBJtowCable::RS_shootAt(int target_handle, int point)
{
    RS_attach(target_handle, point);
    RS_addParticle();
    RS_attachParticle(0, point);

    Transform *start = RS_getStart();
    float distance = RS_distance(RS_getClothSystem(cloth).RS_getPosition(RS_getParticleCount() - 1), start->position);
    if (distance > RS_getSegmentLength() * 1.5f) {
        unsigned int count = fn_8003E6C4(distance / (RS_getSegmentLength() * 1.5f));

        for (unsigned int i = 0; i < count; i++) {
            if (!RS_needsParticle())
                return;

            Vec3 place;
            place.RS_setDifference(RS_getStart()->position, RS_getClothSystem(cloth).RS_getPosition(RS_getParticleCount() - 1));
            RS_vec3Normalize(&place);
            place.RS_setAlong(RS_getClothSystem(cloth).RS_getPosition(RS_getParticleCount() - 1), place, RS_getSegmentLength() * 1.5f);
            RS_addParticle();
            RS_getClothSystem(cloth).RS_getPosition(RS_getParticleCount() - 1) = place;
            last_place = place;
        }
    }
}

// Attaches a particle to a point of the walker. It does not move by itself any more.
void OBJtowCable::RS_attachParticle(int particle, int point)
{
    target_points[particle] = point;
    cloth->system.RS_holdParticle(particle);
    if (target_handle != NO_HANDLE) {
        TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(RS_handleResolve(target_handle));
        if (target) {
            Vec3 place;

            target->RS_getTowPoint(point, &place);
            cloth->system.positions[particle] = place;
            if (particle == 0)
                last_place = place;
        }
    }
}

// Lets the particles that are attached to the walker follow their points.
void OBJtowCable::RS_updateAttachedParticles()
{
    if (target_handle != NO_HANDLE) {
        TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(RS_handleResolve(target_handle));
        if (target) {
            for (unsigned int i = 0; i < RS_getParticleCount(); i++) {
                if (target_points[i] >= 0) {
                    Vec3 place;
                    Vec3 velocity;

                    target->RS_getTowPoint(target_points[i], &place);
                    velocity.RS_setDifference(place, cloth->system.positions[i]);
                    velocity.RS_scale(60.0f);
                    cloth->system.velocities[i] = velocity;
                }
            }
        }
    }
}

// It is shot at a walker, and all of its particles are still where it comes out of the snowspeeder.
void OBJtowCable::RS_attach(int target_handle, int point)
{
    if (flags & TOW_CABLE_IS_ATTACHED)
        return;

    if (!0)
        RS_reset();
    flags |= TOW_CABLE_IS_ATTACHED | TOW_CABLE_UNK_2;
    this->target_handle = target_handle;
    last_start = *RS_getStart();
    for (unsigned int i = 0; i < RS_getMaxParticleCount(); i++)
        cloth->system.positions[i] = RS_getStart()->position;
    if (walker_force)
        walker_force->object_handle = target_handle;

    WObject *object = RS_handleResolve(target_handle);
    if (object) {
        RS_enableCollisions(1);
        if (body) {
            body->axis = object->transform.rotation[1];
            body->radius = object->RS_getSphere()->radius * 0.2f;
        }
        for (int i = 0; i < TOW_CABLE_LEGS; i++) {
            if (legs[i]) {
                legs[i]->axis = object->transform.rotation[1];
                legs[i]->radius = 1.05f * 3.0f;
            }
        }
    }

    Vec3 gravity;
    gravity.RS_set(0.0f, -0.0f, 0.0f);
    cloth->RS_setGravity(gravity);
    cloth->RS_setDrag(1.0f);

    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
    target->RS_attachTowCable();
    range = object->RS_getSphere()->radius * 1.6f;
    round_count = 0;
    direction = 0;
    side = first_side = point % 4;
    RS_updateLegs();
    if (!0)
        RS_startCamera();
}

// Lets go of the walker. If the cable was wound around it, it falls now.
void OBJtowCable::RS_letGo(int is_wound)
{
    if (flags & TOW_CABLE_IS_ATTACHED) {
        if (RS_getPlayer()->RS_isInCockpitView())
            RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_cable_out_int");
        else
            RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_cable_out_ext");

        if (!is_wound) {
            WObject *object = RS_handleResolve(target_handle);
            if (object)
                dynamic_cast<TOWcableTarget *>(object)->RS_detachTowCable();
            RS_endCamera(0);
            RS_reset();
        } else {
            WObject *object = RS_handleResolve(target_handle);
            if (object) {
                dynamic_cast<TOWcableTarget *>(object)->RS_bringDown(RS_getPlayer()->RS_getObject()->handle);
                RS_startWalkerFall();
            }
        }
    }
}

// Looks at which side of the walker the snowspeeder is, and counts the rounds. Returns 0 if the cable must let go: the snowspeeder is too far away or too high,
// or has turned round.
int OBJtowCable::RS_updateRounds()
{
    WObject *object = RS_handleResolve(target_handle);
    if (object) {
        int side;

        if (dynamic_cast<TOWcableTarget *>(object)->RS_findTowPoint(RS_getPlayer()->RS_getTransform(), range, &side, 1) && RS_isLowEnough()) {
            side %= 4;
            if (side == this->side)
                return 1;
            if (direction == 0) {
                int next = first_side == 3 ? 0 : first_side + 1;
                int previous = first_side == 0 ? 3 : first_side - 1;

                if (side == next) {
                    direction = 1;
                    return 1;
                }
                if (side == previous) {
                    direction = -1;
                    return 1;
                }
            } else {
                int next = this->side + direction;

                if (next < 0)
                    next = 3;
                else if (next > 3)
                    next = 0;
                if (side == next) {
                    this->side = side;
                    if (side == first_side)
                        round_count++;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Whether it needs one more particle, because the snowspeeder has flown away from the last one.
int OBJtowCable::RS_needsParticle()
{
    if (!RS_getParticleCount())
        return 1;
    if (RS_getParticleCount() >= RS_getMaxParticleCount() - 1)
        return 0;
    return RS_distance(last_place, RS_getStart()->position) >= RS_getSegmentLength() * 1.5f;
}

// Adds a particle, right behind the place where the cable comes out of the snowspeeder.
void OBJtowCable::RS_addParticle()
{
    unsigned int particle = RS_getParticleCount();

    if (particle < RS_getMaxParticleCount()) {
        cloth->system.RS_freeParticle(particle);
        cloth->system.positions[particle].RS_setAlong(RS_getStart()->position, RS_getStart()->rotation[2], RS_getSegmentLength());
        last_place = RS_getStart()->position;
        if (particle < RS_getMaxParticleCount() - 1)
            springs[particle]->is_enabled = 1;
        particle_count++;
    }
}

// Starts the show of the falling walker. The player stops, a camera looks at the walker from a random side of it, and the cable is let go of.
void OBJtowCable::RS_startWalkerFall()
{
    WObject *object = RS_handleResolve(target_handle);

    if (object) {
        int last_side = 4;

        trip_time = 5.0f;
        RS_getPlayer()->RS_resetValues(PLAYER_RESET_RUMBLE, 4);

        OBJaTATAI *walker = dynamic_cast<OBJaTATAI *>(object);
        float distance = object->RS_getSphere()->radius * 2.0f;
        if (walker && walker->fall_kind == 0) {
            last_side = 1;
            distance *= 1.3f;
        }

        const Transform &transform = object->transform;
        Vec3 place;
        Matrix34 matrix;
        Matrix34 inverse;
        Vec3 seen_place;
        Vec3 look_at;

        place.RS_setScaled(transform.rotation[2], distance);
        RS_rotateAroundAxisDeg(place, place, y_vector, RS_randIntMax(last_side) * 90.0f - 45.0f);
        place.RS_add(transform.position);
        place.u.values[1] = RS_groundFindHeightNear(&place, 0, 0) + 10.0f;

        Mtx43ToMtxScaled(&transform, matrix);
        RS_mtxInverse(inverse, matrix);
        PSMTXMultVec(&seen_place, inverse, &place);
        if (walker) {
            switch (walker->fall_kind) {
            case 1:
                if (seen_place.u.values[0] > 0.0f)
                    seen_place.u.values[0] = -seen_place.u.values[0];
                break;
            case 2:
                if (seen_place.u.values[0] < 0.0f)
                    seen_place.u.values[0] = -seen_place.u.values[0];
                break;
            }
        }
        PSMTXMultVec(&place, matrix, &seen_place);

        look_at.RS_set(0.0f, object->RS_getSphere()->radius * 0.5f, 0.0f);
        camera_id = RS_getPlayer()->RS_getCameraManager()->RS_createShotCamera(target_handle, &seen_place, &look_at)->id;
        RS_getPlayer()->RS_stopPlaying();
        RS_addParticle();
        RS_freeParticles();
        RS_enableCollisions(0);

        Vec3 gravity;
        gravity.RS_set(0.0f, -39.2f, 0.0f);
        cloth->RS_setGravity(gravity);
        cloth->RS_setDrag(0.1f);
    }
}

// Ends the show of the falling walker. The player goes on, above the walker if it is below him.
void OBJtowCable::RS_endWalkerFall()
{
    CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, camera_id);

    if (camera) {
        camera->RS_setPriority(0);
        camera_id = -1;
    }

    WObject *object = RS_handleResolve(target_handle);
    if (object) {
        GroundHit hit;
        float height = RS_groundFindHeightNear(&RS_getPlayer()->RS_getTransform()->position, &hit, 0);

        height += object->RS_getSphere()->radius * 2.0f;
        if (RS_getPlayer()->RS_getTransform()->position.u.values[1] < height) {
            Vec3 place = RS_getPlayer()->RS_getTransform()->position;
            place.u.values[1] = height;

            Transform transform = *RS_getPlayer()->RS_getTransform();
            transform.position = place;
            RS_getPlayerManager()->RS_getInfo(RS_getPlayer()->player)->RS_moveTo(&transform, 1, 1);
        }
    }
    if (!RS_gamehubIsStopped())
        RS_getPlayer()->RS_resumePlaying(0);
    RS_reset();
}

// Moves the particles for one frame. Those that are not reeled out yet stay at the snowspeeder.
void OBJtowCable::RS_updateRope()
{
    for (unsigned int i = RS_getParticleCount() - 1; i < RS_getMaxParticleCount(); i++) {
        if (cloth->system.inverse_masses[i].u.values[0] == 0.0f) {
            Vec3 place = RS_getStart()->position;
            Vec3 velocity;

            velocity.RS_setDifference(place, cloth->system.positions[i]);
            velocity.RS_scale(60.0f);
            cloth->system.velocities[i] = velocity;
        }
    }
    RS_updateAttachedParticles();
    if (RS_needsParticle())
        RS_addParticle();
    if (RS_getParticleCount())
        cloth->RS_step(1.0f / 60.0f);
}

// The update of a tow cable. While it is free the player can shoot it at a walker; then it is reeled out behind the snowspeeder until it is wound around the
// walker three times, or lost.
void OBJtowCable::RS_update()
{
    if (is_hidden)
        return;
    if (RS_isWalkerFalling()) {
        RS_updateWalkerFall();
        return;
    }
    if (RS_playerStateGet(&RS_getPlayer()->player_state)) {
        RS_letGo(0);
        return;
    }

    RS_setTransform(RS_getPlayer()->RS_getTransform());
    PLAYERcraftSnowSpeeder *speeder = dynamic_cast<PLAYERcraftSnowSpeeder *>(RS_getPlayer());
    if (!RS_isAttached()) {
        if (speeder && speeder->RS_hasBomb()) {
            last_start = *RS_getStart();
            return;
        }
        RS_getPlayer()->RS_getInput()->RS_setUseOtherButtons(11, 1);
        if ((RS_getPlayer()->RS_getInput())->RS_getFirstTrigger() != 0.0f) {
            int is_shot = 0;
            int handle = RS_findTarget();

            if (handle != NO_HANDLE) {
                R3Object *object = RS_handleToObject(handle);
                if (object) {
                    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
                    float range = object->RS_getSphere()->radius * 2.0f;
                    int point;

                    if (target->RS_findTowPoint(RS_getPlayer()->RS_getTransform(), range, &point, 0)) {
                        RS_shootAt(handle, point);
                        if (RS_getPlayer()->RS_isInCockpitView())
                            RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_int");
                        else
                            RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_ext");
                        is_shot = 1;
                    }
                }
            }
            if (!is_shot)
                RS_eventPlayAtPlace(RS_getPlayer()->RS_getTransform(), "player_snowspeeder_harpune_error");
        }
    } else {
        if (target_handle != NO_HANDLE && !RS_handleResolve(target_handle)) {
            RS_letGo(0);
            return;
        }
        if ((RS_getPlayer()->RS_getInput())->RS_getFirstTrigger() != 0.0f && attached_time > 1.0f) {
            RS_letGo(0);
            return;
        }
        if (!RS_updateRounds()) {
            RS_letGo(0);
            return;
        }
        if (round_count > 2) {
            RS_letGo(1);
            return;
        }
        RS_updateLegs();
        RS_updateRope();
        obj_unk_1c0();
        attached_time += frame_seconds;
    }
    RS_updateHint();
    last_start = *RS_getStart();
}

// Shows the player the hint that he has to fly around the walker while he is near enough to shoot his tow cable at one, and takes it away again.
void OBJtowCable::RS_updateHint()
{
    int is_near = 0;

    if (!RS_isAttached()) {
        int handle = RS_findTarget();

        if (handle != NO_HANDLE) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
                float range = object->RS_getSphere()->radius * 2.0f;
                int point;

                if (target->RS_findTowPoint(RS_getPlayer()->RS_getTransform(), range, &point, 0))
                    is_near = 1;
            }
        }
    }
    if (!is_hint_shown) {
        if (is_near) {
            is_hint_shown = 1;
            RS_hintsShowCircleWalker(&hints_switch, RS_getPlayer()->player);
        }
    } else {
        if (!is_near) {
            is_hint_shown = 0;
            RS_hintsHideCircleWalker(&hints_switch, RS_getPlayer()->player);
        }
    }
}

// How far up and to the side the walker is that the cable could be attached to, seen from the snowspeeder. Once it is attached, the same for the last particle.
// In degrees; all are 0 if there is nothing.
void OBJtowCable::RS_getTargetAngles(Vec3 *angles)
{
    Transform start = *RS_getStart();
    Vec3 place;
    Vec3 way;
    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 seen;
    Vec3 flat;

    angles->RS_clear();

    int handle = RS_findTarget();
    if (handle == NO_HANDLE)
        return;

    R3Object *object = RS_handleToObject(handle);
    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
    if (!RS_isAttached() || !RS_getParticleCount()) {
        if (!object)
            return;

        float range = object->RS_getSphere()->radius * 2.0f;
        int point;
        if (!target->RS_findTowPoint(RS_getPlayer()->RS_getTransform(), range, &point, 0) || point == -1)
            return;
        target->RS_getTowPoint(point, &place);
    } else {
        place = RS_getClothSystem(cloth).RS_getPosition(RS_getParticleCount() - 1);
    }

    way.RS_setDifference(place, start.position);
    RS_vec3Normalize(&way);
    Mtx43ToMtxScaled(&start, matrix);
    RS_mtxInverse(inverse, matrix);
    PSMTXMultVec(&seen, inverse, &place);
    if (RS_isNear(seen, zero_vector))
        return;

    RS_vec3Normalize(&seen);
    flat = seen;
    flat.u.values[1] = 0.0f;
    if (RS_isNear(flat, zero_vector)) {
        angles->u.values[0] = -90.0f;
        if (seen.u.values[1] < 0.0f)
            angles->u.values[0] *= -1.0f;
        return;
    }

    RS_vec3Normalize(&flat);
    if (seen.u.values[1] < 0.0f)
        seen = flat;
    angles->u.values[1] = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));
    if (x_vector.RS_dot(flat) < 0.0f)
        angles->u.values[1] = -angles->u.values[1];
    angles->u.values[0] = RS_toDegrees(RS_acos(seen.RS_dot(flat)));
    if (seen.u.values[1] < 0.0f)
        angles->u.values[0] = -angles->u.values[0];
}

// Changes to the camera that shows the tow cable. In the cockpit it only does so if the player has the setting for it.
void OBJtowCable::RS_startCamera()
{
    if (RS_getPlayer()->RS_isInCockpitView()) {
        if (!RS_hasSetting(GAME_SETTING_COCKPIT))
            return;
        RS_getPlayer()->RS_getCameraManager()->RS_toggleCockpit(0);
        RS_cameraViewportChooseCamera(current_camera_manager->viewports[RS_getPlayer()->RS_getCameraManager()->viewport_index]);
    }

    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(RS_handleResolve(target_handle));
    RS_getPlayer()->RS_getCameraManager()->RS_startCableCamera(target_handle, target->RS_getCameraNode());
}

// Draws the particles of a tow cable as one band. All of it gets the same light.
void OBJtowCable::RS_drawRope()
{
    const Vec3 &forward = current_view->camera->forward[0];
    Vec3 normal;

    normal.u.values[0] = -forward.u.values[0];
    normal.u.values[1] = 0.2f - forward.u.values[1];
    normal.u.values[2] = -forward.u.values[2];
    RS_vec3Normalize(&normal);

    unsigned short count = RS_getParticleCount();
    if (!RS_isWalkerFalling())
        count++;
    GXBegin(176, 0, count);

    unsigned char t = 0;
    for (unsigned int i = 0; i < RS_getParticleCount(); i++) {
        Vec3 place = cloth->system.positions[i];

        RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
        RS_writeFloatNormal(normal.u.values[0], normal.u.values[1], normal.u.values[2]);
        RS_writeTexCoord(0, t);
        t ^= 1;
    }
    if (!RS_isWalkerFalling()) {
        Vec3 place = RS_getStart()->position;

        RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
        RS_writeFloatNormal(normal.u.values[0], normal.u.values[1], normal.u.values[2]);
        RS_writeTexCoord(0, t);
    }
}

// The same as OBJtowCable::RS_attach, without the hint and the camera.
void OBJminiTowCable::RS_attach(int target_handle, int point)
{
    if (flags & TOW_CABLE_IS_ATTACHED)
        return;

    if (!1)
        RS_reset();
    flags |= TOW_CABLE_IS_ATTACHED | TOW_CABLE_UNK_2;
    this->target_handle = target_handle;
    last_start = *RS_getStart();
    for (unsigned int i = 0; i < RS_getMaxParticleCount(); i++)
        cloth->system.positions[i] = RS_getStart()->position;
    if (walker_force)
        walker_force->object_handle = target_handle;

    WObject *object = RS_handleResolve(target_handle);
    if (object) {
        RS_enableCollisions(1);
        if (body) {
            body->axis = object->transform.rotation[1];
            body->radius = object->RS_getSphere()->radius * 0.2f;
        }
        for (int i = 0; i < TOW_CABLE_LEGS; i++) {
            if (legs[i]) {
                legs[i]->axis = object->transform.rotation[1];
                legs[i]->radius = 1.05f * 3.0f;
            }
        }
    }

    Vec3 gravity;
    gravity.RS_set(0.0f, -0.0f, 0.0f);
    cloth->RS_setGravity(gravity);
    cloth->RS_setDrag(1.0f);

    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
    target->RS_attachTowCable();
    range = object->RS_getSphere()->radius * 1.6f;
    round_count = 0;
    direction = 0;
    side = first_side = point % 4;
    RS_updateLegs();
    if (!1)
        RS_startCamera();
}

// Lets go of the walker, which falls now.
void OBJminiTowCable::RS_letGo(int)
{
    if (flags & TOW_CABLE_IS_ATTACHED) {
        if (RS_getPlayer()) {
            if (RS_getPlayer()->RS_isInCockpitView())
                RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_cable_out_int");
            else
                RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_cable_out_ext");
        } else {
            RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_cable_out_int");
        }

        WObject *object = RS_handleResolve(target_handle);
        if (object)
            dynamic_cast<TOWcableTarget *>(object)->RS_bringDown(owner_handle);

        RS_addParticle();
        RS_freeParticles();
        RS_enableCollisions(0);
        trip_time = 1.0f;

        Vec3 gravity;
        gravity.RS_set(0.0f, -39.2f, 0.0f);
        cloth->RS_setGravity(gravity);
        cloth->RS_setDrag(0.1f);
        has_let_go = 1;
    }
}

// The update of an OBJminiTowCable. It goes away together with its snowspeeder or the walker.
void OBJminiTowCable::RS_update()
{
    if (!RS_handleResolve(owner_handle) || !RS_handleResolve(target_handle)) {
        RS_objectRemoveByHandle(handle);
        return;
    }

    WObject *owner = RS_handleResolve(owner_handle);
    RS_setTransform(&owner->transform);
    if (target_handle != NO_HANDLE && !RS_handleResolve(target_handle)) {
        RS_letGo(0);
        return;
    }
    if (round_count > 2) {
        RS_letGo(1);
        return;
    }
    RS_updateLegs();
    RS_updateRope();
    attached_time += frame_seconds;
    last_start = *RS_getStart();
}

// Shoots a small tow cable from a snowspeeder at a walker. owner_node: of the model of the snowspeeder, where the cable starts. target_handle and point can
// be -1: then it is the nearest walker, and the best of its points.
void OBJminiTowCable::RS_shoot(int owner_handle, int target_handle, int owner_node, int point)
{
    RS_reset();
    this->owner_handle = owner_handle;
    if (owner_node == -1)
        this->owner_node = 0;
    else
        this->owner_node = owner_node;
    if (target_handle == NO_HANDLE)
        target_handle = RS_findTarget();

    WObject *object = RS_handleResolve(target_handle);
    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
    if (point == -1) {
        float range = object->RS_getSphere()->radius * 2.0f;
        int best_point;

        if (target->RS_findTowPoint(RS_getStart(), range, &best_point, 1)) {
            RS_shootAt(target_handle, best_point);
            if (RS_getPlayer()) {
                if (RS_getPlayer()->RS_isInCockpitView())
                    RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_int");
                else
                    RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_ext");
            } else {
                RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_int");
            }
        }
    } else {
        RS_shootAt(target_handle, point);
        if (RS_getPlayer()) {
            if (RS_getPlayer()->RS_isInCockpitView())
                RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_int");
            else
                RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_ext");
        } else {
            RS_eventPlayAtPlace(RS_getStart(), "player_snowspeeder_harpune_int");
        }
    }
}

// How far one control is pressed: the largest of a button (0 or 1) and the sizes of two axes.
float Input::RS_getFirstTrigger()
{
    float button = RS_getButton(11);
    float first = RS_abs(RS_getAxisValue(12));
    float second = RS_abs(RS_getAxisValue(13));

    if (button > first)
        return second < button ? button : second;
    return second < first ? first : second;
}

// The player that a tow cable belongs to.
PLAYER *OBJtowCable::RS_getOwner()
{
    return player;
}

// The same as RS_getOwner.
PLAYER *OBJtowCable::RS_getPlayer()
{
    return player;
}

// Whether the walker that it was wound around is falling now.
int OBJtowCable::RS_isWalkerFalling()
{
    return trip_time > 0.0f;
}

// How many particles its rope can have.
unsigned int OBJtowCable::RS_getMaxParticleCount()
{
    return max_particle_count;
}

// How many particles its rope has now.
unsigned int OBJtowCable::RS_getParticleCount()
{
    return particle_count;
}

// How long the piece between two particles is.
float OBJtowCable::RS_getSegmentLength()
{
    return segment_length;
}

// How many springs its rope has.
unsigned int OBJtowCable::RS_getSpringCount()
{
    return spring_count;
}

// Where it came out of the snowspeeder in the last frame.
Transform *OBJtowCable::RS_getLastStart()
{
    return &last_start;
}

// Hides it, or shows it again. Hiding it also ends the show of a falling walker. Always returns 1.
int OBJtowCable::RS_hideCable(int hide)
{
    if (hide) {
        if (flags & TOW_CABLE_IS_ATTACHED) {
            if (RS_isWalkerFalling())
                trip_time = 0.00001f;
        }
        is_hidden = 1;
    } else {
        is_hidden = 0;
    }
    return 1;
}

// Whether it has let go of a walker that falls.
int OBJminiTowCable::RS_isWalkerFalling()
{
    return has_let_go;
}

int OBJminiTowCable::RS_hideCable(int)
{
    return 1;
}

// Where it comes out of the snowspeeder, which is the first node of its model.
Transform *OBJtowCable::RS_getStart()
{
    int model = RS_getOwner()->RS_getObjectConst()->model_handle;

    RS_modelGetNodeTransform(&tow_cable_start, model, RS_getOwner()->RS_getTransform(), 0);
    return &tow_cable_start;
}

// Releases what it holds.
OBJtowCable::~OBJtowCable()
{
    RS_free();
}

// Releases what it holds. The texture goes away with the last cable.
void OBJtowCable::RS_free()
{
    if (cloth)
        delete cloth;
    if (target_points)
        delete[] target_points;
    if (springs)
        delete[] springs;
    tow_cable_count--;
    if (tow_cable_count == 0) {
        if (tow_cable_texture)
            tow_cable_texture = 0;
    }
    RS_objectRemoveType(this, GRP_TOWCABLE);
    RS_objectRemoveType(this, GRP_FX_POST_RENDER);
}

// The first cable loads the texture and sets up the material that all of them use.
void OBJtowCable::RS_loadMaterial()
{
    model_handle = 0;
    unk_15c = 0;
    tow_cable_count++;
    if (!tow_cable_texture) {
        tow_cable_texture = RS_packagesFindFile("weapons/towCable", 0);
        RS_textureInitFromFile(&tow_cable_texture_object, 0, tow_cable_texture, 0, 1, 0.0f);
        RS_memClear(&tow_cable_material, sizeof(Material));
        RS_materialAddTexture(&tow_cable_material, 0, 0, &tow_cable_texture_object);
        tow_cable_material.kind = 2;
        tow_cable_material.flags = MATERIAL_BLENDED;
        tow_cable_material.color.r = 255;
        tow_cable_material.color.g = 255;
        tow_cable_material.color.b = 255;
        tow_cable_material.color.a = 255;
    }
}

OBJtowCable *OBJtowCable::RS_create(int type)
{
    return new OBJtowCable(type);
}

void OBJtowCable::RS_delete()
{
    delete this;
}

// The handle of the nearest walker that it could be attached to, or -1.
int OBJtowCable::RS_findTarget()
{
    int handles[10];
    int types[] = {GRP_AI_TOWCABLE, OBJECT_TYPE_COUNT};

    return RS_objectFindNearestOfTypes(handles, 10, RS_getStart(), types) > 0 ? handles[0] : NO_HANDLE;
}

// Whether the snowspeeder is low enough to keep it attached to the walker.
int OBJtowCable::RS_isLowEnough()
{
    WObject *object = RS_handleResolve(target_handle);

    if (object) {
        float height = dynamic_cast<TOWcableTarget *>(object)->RS_getTowMaxHeight();
        if (RS_getStart()->position.u.values[1] >= height)
            return 0;
    } else {
        return 0;
    }
    return 1;
}

// One frame of the show of the falling walker.
void OBJtowCable::RS_updateWalkerFall()
{
    trip_time -= frame_seconds;
    if (trip_time <= 0.0f)
        RS_endWalkerFall();
    else
        RS_updateRope();
}

// Draws the tow cable, as a flat band.
void OBJtowCable::RS_draw(int)
{
    if (flags & TOW_CABLE_IS_ATTACHED) {
        if (RS_getParticleCount() && !is_hidden) {
            RS_setupDraw();
            RS_drawRope();
            RS_endDraw();
        }
    }
}

// Prepares the graphics chip for drawing a cable as lines: the cable's material, the camera's view matrix, and a position, normal and texture coordinate per vertex.
void OBJtowCable::RS_setupDraw()
{
    ViewCamera *camera = current_view->camera;

    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();
    RS_materialSetupDraw(&tow_cable_material, &tow_cable_material.color, 0, 0, 0, 0, 0.0f, 0);

    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(camera->view_matrix[0], 0);
    GXLoadNrmMtxImm(camera->view_matrix[0], 0);

    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(10, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 10, 0, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);

    GXEnableTexOffsets(0, 1, 0);
    GXSetLineWidth(12, 5);
}

extern "C" {

void fn_7F2DDE2C(OBJtowCable *object)
{
}

}

// The player gets his usual camera back.
void OBJtowCable::RS_endCamera(int)
{
    RS_getPlayer()->RS_getCameraManager()->RS_endCableCamera();
}

// Called after the drawing of a tow cable.
void OBJtowCable::RS_endDraw()
{
}

// Where it comes out of the snowspeeder that it belongs to.
Transform *OBJminiTowCable::RS_getStart()
{
    WObject *owner = RS_handleResolve(owner_handle);

    RS_modelGetNodeTransform(&mini_tow_cable_start, owner->model_handle, &owner->transform, owner_node);
    return &mini_tow_cable_start;
}

// Creates a small tow cable and sets it up.
OBJminiTowCable *OBJminiTowCable::RS_create(int type)
{
    OBJminiTowCable *cable = new OBJminiTowCable(type);
    cable->RS_init(0);
    return cable;
}

void OBJminiTowCable::RS_delete()
{
    delete this;
}

// It is not attached to anything, and belongs to no snowspeeder.
void OBJminiTowCable::RS_reset()
{
    OBJtowCable::RS_reset();
    owner_handle = NO_HANDLE;
    owner_node = -1;
    has_let_go = 0;
}

// Whether it needs one more particle. Not once it has let go.
int OBJminiTowCable::RS_needsParticle()
{
    return has_let_go ? 0 : OBJtowCable::RS_needsParticle();
}

// Gives one of the axes of a controller, with the rounder values of its sticks; 0 for index 0xffff.
float Input::RS_getRoundAxis(int index)
{
    if (index == 0xffff)
        return 0.0f;
    return round_axes[index];
}

// Gives one of the axes of a controller, the main stick from the filter that makes it smooth; 0 for index 0xffff.
float Input::RS_getSmoothAxis(int index)
{
    if (index == 0xffff)
        return 0.0f;
    return smooth_axes[index];
}

// Whether an axis of the controls counts as 0.
int Input::RS_isAxisOff(int axis)
{
    return axis_off[axis];
}

// Whether an axis of the controls is read from round_axes, with Input::RS_getRoundAxis.
int Input::RS_isAxisRound(int axis)
{
    return is_axis_round[axis];
}

// Whether an axis of the controls is read from smooth_axes, with Input::RS_getSmoothAxis.
int Input::RS_isAxisSmooth(int axis)
{
    return is_axis_smooth[axis];
}

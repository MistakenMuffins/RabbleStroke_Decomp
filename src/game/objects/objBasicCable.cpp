
class type_info;
#pragma implementation "OBJbasicCable"

#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model_queue.h"
#include "objects/cable.h"
#include "system/array.h"
#include "system/array_code.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

// Deletes a cable, with its cloth and the lists of its springs. After the last one the next cable finds the texture again.
void OBJbasicCable::RS_delete()
{
    if (cloth) {
        delete cloth;
        cloth = 0;
    }
    if (springs) {
        delete[] springs;
        springs = 0;
    }
    if (bend_springs) {
        delete[] bend_springs;
        bend_springs = 0;
    }
    cable_count--;
    if (cable_count == 0 && cable_texture)
        cable_texture = 0;
    RS_objectRemoveType(this, GRP_TOWCABLE);
    RS_objectRemoveType(this, GRP_FX_POST_RENDER);
    delete this;
}

// Makes the particles of a cable, in a straight line along z, and the springs between them.
void OBJbasicCable::RS_makeCloth()
{
    cloth = new PHYSICScloth(RS_getSegmentCount());

    PHYSICSlargeVector start(RS_getSegmentCount());
    Vec3 place;
    Vec3 size;
    Vec3 gravity;

    place.RS_set(0.0f, 0.0f, 0.0f);
    size.RS_set(RS_getSegmentCount(), 1.0f, 1.0f);
    cloth->RS_setGridSize(size);
    for (unsigned int i = 0; i < RS_getSegmentCount(); i++) {
        start[i].u.values[0] = place.u.values[0];
        start[i].u.values[1] = place.u.values[1];
        start[i].u.values[2] = i * RS_getSegmentLength() + place.u.values[2];
    }
    cloth->RS_setPositions(start);

    cloth->RS_setMass(100.0f);
    for (unsigned int i = 0; i < RS_getSegmentCount(); i++) {
        cloth->system.RS_holdParticle(i);
        cloth->system.velocities.RS_clear();
    }

    PHYSICSparticleSystem &system = cloth->system;
    system.RS_reserveForces(RS_getSegmentCount() + 1);
    cloth->RS_setDefaults();
    gravity.RS_set(0.0f, -39.2f, 0.0f);
    cloth->RS_setGravity(gravity);
    cloth->RS_setDrag(0.5f);
    cloth->system.method = PHYSICS_EXPLICIT;
    cloth->neighbour_stiffness = 1000.0f;
    cloth->neighbour_damping_part = 0.01f;
    cloth->diagonal_stiffness = 1000.0f;
    cloth->diagonal_damping_part = 0.01f;
    cloth->bend_stiffness = 1000.0f;
    cloth->bend_damping_part = 0.1f;
    cloth->max_stretch = 1.001f;
    cloth->system.constraint_passes = 10;

    float damping = cloth->neighbour_stiffness * cloth->neighbour_damping_part;

    spring_count = RS_getSegmentCount() - 1;
    springs = new PHYSICSforceSpring *[spring_count];
    RS_memClear(springs, spring_count * sizeof(PHYSICSforceSpring *));

    float length = RS_getSegmentLength();

    for (unsigned int i = 0; i < spring_count; i++) {
        PHYSICSforceSpring *spring = new PHYSICSforceSpring;

        spring->kind = SPRING_NEIGHBOURS;
        spring->particles[0] = i;
        spring->particles[1] = i + 1;
        spring->rest_length = length;
        spring->max_length = length * cloth->max_stretch;
        spring->constrains = 1;
        spring->stiffness = cloth->neighbour_stiffness;
        spring->damping = damping;
        spring->is_drawn = 1;
        spring->is_enabled = 0;
        springs[i] = spring;
        cloth->system.RS_addForce(spring);
    }

    bend_spring_count = RS_getSegmentCount() - 2;
    length = RS_getSegmentLength() * 2.0f;
    damping = cloth->diagonal_stiffness * cloth->diagonal_damping_part;
    bend_springs = new PHYSICSforceSpring *[bend_spring_count];
    RS_memClear(bend_springs, bend_spring_count); // BUG: only clears a quarter of it

    for (unsigned int i = 0; i < bend_spring_count; i++) {
        PHYSICSforceSpring *spring = new PHYSICSforceSpring;

        spring->kind = SPRING_DIAGONAL; // not SPRING_BEND, though there is another particle between the two
        spring->particles[0] = i;
        spring->particles[1] = i + 2;
        spring->rest_length = length;
        spring->max_length = length * cloth->max_stretch;
        spring->constrains = 1;
        spring->stiffness = cloth->diagonal_stiffness;
        spring->damping = damping;
        spring->is_drawn = 0;
        spring->is_enabled = 0;
        bend_springs[i] = spring;
        cloth->system.RS_addForce(spring);
    }

    cloth->RS_makeMatrices();
    cloth->is_drawn = 0;
    cloth->unk_1b0 = 1;
    cloth->transform = transform;
    cloth->system.first_move_collides = 0;
    cloth->system.second_move_collides = 1;

    cloth->system.collision_objects.RS_reserve(1);
    ground = new PHYSICScollisionGame;
    ground->friction = -0.5f;
    ground->bounce = 0.0f;
    ground->unk_44 = 0;
    ground->unk_40 = 1;
    ground->radius = 0.0f;
    ground->uses_height_only = 1;
    cloth->system.RS_addCollisionObject(ground);
}

// Pulls a cable in again: holds all its particles and turns off its springs.
void OBJbasicCable::RS_reset()
{
    particle_count = 0;
    cable_flags &= ~(CABLE_IS_OUT | CABLE_UNK_2);
    if (cloth) {
        for (unsigned int i = 0; i < cloth->system.RS_getParticleCount(); i++)
            cloth->system.RS_holdParticle(i);
        for (unsigned int i = 0; i < RS_getSpringCount(); i++)
            springs[i]->is_enabled = 0;
    }
    last_place.RS_clear();
    tears_off_start = 0;
    tears_off_end = 0;
    start_tear_stretch = 2.0f;
    end_tear_stretch = 2.0f;
}

// Draws a cable: a line from particle to particle and on to its start, while that holds it. All of it is lit from the camera's side and a little from
// above.
void OBJbasicCable::RS_drawLines()
{
    const Vec3 &forward = current_view->camera->forward[0];
    Vec3 normal;

    normal.u.values[0] = -forward.u.values[0];
    normal.u.values[1] = 0.2f - forward.u.values[1];
    normal.u.values[2] = -forward.u.values[2];
    RS_vec3Normalize(&normal);

    unsigned short count = RS_getParticleCount();
    if (RS_cableIsStartHeld(this) && RS_getParticleCount() > 1)
        count++;
    unsigned char t = 0; // goes from one side of the texture to the other with each particle
    GXBegin(176, 0, count);
    for (unsigned int i = 0; i < RS_getParticleCount(); i++) {
        Vec3 position = cloth->system.positions[i];

        RS_writePosition(position.u.values[0], position.u.values[1], position.u.values[2]);
        RS_writePosition(normal.u.values[0], normal.u.values[1], normal.u.values[2]);
        GXWGFifo[0].as_u8 = 0;
        GXWGFifo[0].as_u8 = t;
        t ^= 1;
    }
    if (RS_cableIsStartHeld(this) && RS_getParticleCount() > 1) {
        Vec3 position = start.RS_getTransform().position;

        RS_writePosition(position.u.values[0], position.u.values[1], position.u.values[2]);
        RS_writePosition(normal.u.values[0], normal.u.values[1], normal.u.values[2]);
        GXWGFifo[0].as_u8 = 0;
        GXWGFifo[0].as_u8 = t;
    }
}

inline void RS_runNoChecks()
{
    for (int i = 0; i < 0; i++) {
    }
    for (int i = 0; i < 0; i++) {
    }
    for (int i = 0; i < 0; i++) {
    }
    for (int i = 0; i < 0; i++) {
    }
    for (int i = 0; i < 0; i++) {
    }
    for (int i = 0; i < 0; i++) {
    }
    for (int i = 0; i < 0; i++) {
    }
}

// Ties a cable to its start and end: the particles that are not out yet stay at the start, and those that hang free go along with half its speed.
void OBJbasicCable::RS_tieEnds()
{
    if (RS_getParticleCount() && RS_cableIsEndHeld(this))
        cloth->system.positions[0] = end.RS_getTransform().position;

    for (unsigned int i = RS_getParticleCount() - 1; i < RS_getSegmentCount(); i++) {
        RS_runNoChecks();
        if (cloth->system.inverse_masses[i].u.values[0] == 0.0f)
            cloth->system.positions[i] = start.RS_getTransform().position;
    }
    for (unsigned int i = 0; i < RS_getParticleCount(); i++) {
        RS_runNoChecks();
        if (cloth->system.inverse_masses[i].u.values[0] != 0.0f)
            cloth->system.positions[i].RS_addScaled(start.RS_getTransform().velocity, frame_seconds * 0.5f);
    }
}

// Whether the next particle of a cable can come out: there is one left, and the start is far enough away from where the newest one came out.
int OBJbasicCable::RS_canGrow()
{
    if (RS_getParticleCount() == 0)
        return 1;
    if (!RS_cableIsStartHeld(this))
        return 0;
    if (unk_618) {
        if (RS_getParticleCount() >= RS_getSegmentCount())
            return 0;
    } else {
        if (RS_getParticleCount() >= RS_getSegmentCount() - 1)
            return 0;
    }
    return RS_distance(last_place, start.transform.position) >= RS_getSegmentLength() * 1.5f;
}

// Lets the next particle of a cable out: puts it a segment in front of the start, but not into the ground, and turns on its springs.
void OBJbasicCable::RS_grow()
{
    unsigned int particle = RS_getParticleCount();

    if (particle < RS_getSegmentCount()) {
        if (particle != 0)
            cloth->system.RS_setParticleMass(particle, cloth->system.mass);

        Vec3 place;
        place.RS_setAlong(start.RS_getTransform().position, start.RS_getTransform().rotation[2], RS_getSegmentLength());
        float ground_height = RS_groundFindHeightNear(&place, 0, 0) + 0.05f;
        if (place.u.values[1] < ground_height)
            place.u.values[1] = ground_height;
        cloth->system.positions[particle] = place;
        last_place = start.RS_getTransform().position;

        if (particle < RS_getSegmentCount() - 1)
            springs[particle]->is_enabled = 1;
        if (RS_getParticleCount() > 2)
            bend_springs[particle - 2]->is_enabled = 1;
        particle_count++;
    }
}

// Puts all particles of a cable at its start, if it is not out yet.
void OBJbasicCable::RS_moveToStart()
{
    if ((cable_flags & CABLE_IS_OUT) == 0) {
        RS_reset();
        cable_flags |= CABLE_IS_OUT | CABLE_UNK_2;
        for (unsigned int i = 0; i < RS_getSegmentCount(); i++)
            cloth->system.positions[i] = start.RS_getTransform().position;
    }
}

// Gives a cable a new start and a new end, and lets out as many particles as the way to the end needs.
void OBJbasicCable::RS_pullOut(const TAGpoint &new_start, const TAGpoint &new_end)
{
    start.RS_copy(new_start);
    end.RS_copy(new_end);
    RS_tagPointUpdate(&start, 0.0f, 0);
    RS_tagPointUpdate(&end, 0.0f, 0);
    RS_moveToStart();
    RS_grow();

    const Transform &end_transform = end.RS_getTransform();
    Vec3 way;

    way.RS_setDifference(RS_getNewestPosition(), end_transform.position);

    float distance = RS_getLength(way);

    if (distance > RS_getSegmentLength() * 1.5f) {
        unsigned int count = fn_8003E6C4(distance / (RS_getSegmentLength() * 1.5f));

        for (unsigned int i = 0; i < count; i++) {
            if (!RS_canGrow())
                return;

            way.RS_setDifference(start.RS_getTransform().position, RS_getNewestPosition());
            RS_vec3Normalize(&way);
            way.RS_setAlong(RS_getNewestPosition(), way, RS_getSegmentLength() * 1.5f);
            RS_grow();
            RS_getNewestPosition() = way;
            last_place = way;
        }
    }
}

// Lets the last particle of a cable go, which its start holds: it gets the mass of the others.
void RS_cableLetGoStart(OBJbasicCable *cable)
{
    PHYSICScloth *cloth = cable->cloth;

    cloth->system.RS_setParticleMass(cable->RS_getSegmentCount() - 1, cloth->system.mass);
}

// Lets the first particle of a cable go, which its end holds: it gets the mass of the others.
void RS_cableLetGoEnd(OBJbasicCable *cable)
{
    cable->cloth->system.RS_setParticleMass(0, cable->cloth->system.mass);
}

// Takes the object that hangs on a cable along: it goes to where the first particle is, with the speed of that, and turns along the cable.
void RS_cableCarryObject(OBJbasicCable *cable, int moves_object)
{
    if (cable->carries_object) {
        WObject *object = RS_handleToObject(cable->end.RS_getTarget());

        if (object) {
            Transform &transform = object->RS_changeTransform();
            Transform place = transform;

            if (!RS_isNearZero(frame_seconds)) {
                const Vec3 &position = cable->RS_getParticleCount() ? cable->cloth->system.positions[0] : cable->end.transform.position;
                Vec3 way;

                way.RS_setDifference(position, place.position);
                place.velocity.RS_setScaled(way, 1.0f / frame_seconds);
                if (!RS_isNear(place.velocity, zero_vector)) {
                    place.speed = RS_vec3Length(&place.velocity);
                } else {
                    place.velocity.RS_clear();
                    place.speed = 0.0f;
                }
            } else {
                place.velocity.RS_clear();
                place.speed = 0.0f;
            }
            place.position = cable->RS_getParticleCount() ? cable->cloth->system.positions[0] : cable->end.transform.position;
            if (cable->RS_getParticleCount() > 1) {
                Vec3 direction;

                direction.RS_setDifference(cable->cloth->system.positions[1], cable->cloth->system.positions[0]);
                if (!RS_isNear(direction, zero_vector)) {
                    RS_vec3Normalize(&direction);
                    RS_transformAimAxis(&place, &direction, 1);
                }
            }
            if (!moves_object) {
                transform = place;
                object->RS_applyTransform();
            } else {
                object->RS_setTransform(&place);
                cable->cloth->system.positions[0] = object->transform.position;
            }
        }
    }
}

// Where a particle is; back: 1 is the newest one. OBJbasicCable::RS_getNewestPosition is the same for that.
static inline const Vec3 &RS_getLastPosition(OBJbasicCable *cable, int back)
{
    const PHYSICSparticleSystem &system = cable->cloth->system;

    return system.positions[cable->RS_getParticleCount() - back];
}

// The same as RS_cableIsStartHeld.
static inline int RS_isEndHeld(OBJbasicCable *cable)
{
    const PHYSICSparticleSystem &system = cable->cloth->system;

    return system.inverse_masses[cable->RS_getSegmentCount() - 1].u.values[0] == 0.0f;
}

// Lets a cable tear off its start or its end, if it can: when the spring there is pulled too long. Only once more than 6 of its particles are out.
void RS_cableCheckTear(OBJbasicCable *cable)
{
    if (cable->RS_getParticleCount() <= 6)
        return;

    if (RS_isEndHeld(cable) && cable->tears_off_start) {
        Vec3 from = RS_getLastPosition(cable, 2);
        Vec3 to = RS_getLastPosition(cable, 1);

        if (RS_clamp(cable->springs[cable->RS_getParticleCount() - 2]->RS_getStretch(from, to), 1.0f, 2.0f) >= cable->start_tear_stretch)
            RS_cableLetGoStart(cable);
    }
    if (cable->cloth->system.inverse_masses[0].u.values[0] == 0.0f && cable->tears_off_end) {
        Vec3 from = cable->cloth->system.positions[0];
        Vec3 to = cable->cloth->system.positions[1];

        if (RS_clamp(cable->springs[0]->RS_getStretch(from, to), 1.0f, 2.0f) >= cable->end_tear_stretch)
            RS_cableLetGoEnd(cable);
    }
}

// How far the first spring of a cable is stretched, the one at its end (PHYSICSforceSpring::RS_getStretch). 1 if there is none yet.
float RS_cableGetEndStretch(OBJbasicCable *cable)
{
    float stretch;

    if (cable->RS_getParticleCount() > 1) {
        Vec3 from = cable->cloth->system.positions[1];
        Vec3 to = cable->cloth->system.positions[0];

        stretch = cable->springs[0]->RS_getStretch(from, to);
    } else {
        stretch = 1.0f;
    }
    return stretch;
}

// How many segments the cable has.
unsigned int OBJbasicCable::RS_getSegmentCount()
{
    return segment_count;
}

// How many of the cable's particles are out.
unsigned int OBJbasicCable::RS_getParticleCount()
{
    return particle_count;
}

// How long a segment of the cable is.
float OBJbasicCable::RS_getSegmentLength()
{
    return segment_length;
}

// How many springs the cable has.
unsigned int OBJbasicCable::RS_getSpringCount()
{
    return spring_count;
}

// Creates a cable of a number of segments and sets it up.
OBJbasicCable *OBJbasicCable::RS_create(int type, unsigned int segment_count, float length)
{
    OBJbasicCable *cable = new OBJbasicCable(type);
    cable->RS_init(segment_count, length);
    return cable;
}

// Sets a cable up: makes its material and its cloth. length: of the whole cable.
int OBJbasicCable::RS_init(unsigned int new_segment_count, float length)
{
    RS_changeTransform();
    cable_flags = 0;
    cloth = 0;
    springs = 0;
    spring_count = 0;
    bend_springs = 0;
    bend_spring_count = 0;
    ground = 0;
    carries_object = 0;
    unk_618 = 0;
    segment_count = new_segment_count;
    segment_length = length / segment_count;
    RS_transformReset(&transform);
    RS_applyTransform();
    cable_texture = 0;
    RS_initMaterial();
    RS_makeCloth();
    RS_reset();
    RS_objectAddType(this, GRP_TOWCABLE);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    return 1;
}

// Finds the texture of the cables and makes the material that all of them are drawn with, unless there is one already.
void OBJbasicCable::RS_initMaterial()
{
    model_handle = 0;
    cable_count++;
    if (cable_texture)
        return;

    cable_texture = RS_packagesFindFile("weapons/towCable", 0);
    RS_textureInitFromFile(&cable_texture_object, 0, cable_texture, 0, 1, 0.0f);
    RS_memClear(&cable_material, sizeof(Material));
    RS_materialAddTexture(&cable_material, 0, 0, &cable_texture_object);
    cable_material.kind = 2;
    cable_material.flags = MATERIAL_BLENDED;
    cable_material.color.r = 255;
    cable_material.color.g = 255;
    cable_material.color.b = 255;
    cable_material.color.a = 255;
}

// Sets the gravity of a cable's cloth.
void RS_cableSetGravity(OBJbasicCable *cable, float gravity)
{
    Vec3 acceleration;

    acceleration.u.values[0] = acceleration.u.values[2] = 0.0f;
    acceleration.u.values[1] = gravity;
    cable->cloth->RS_setGravity(acceleration);
}

// Where the end of a cable is: its first particle, or the point that it hangs on as long as none is out.
const Vec3 &OBJbasicCable::RS_getEnd()
{
    const Vec3 *place;

    if (!RS_getParticleCount())
        place = &end.transform.position;
    else
        place = &cloth->system.positions[0];
    return *place;
}

// Updates a cable that is out for one frame: it goes where its start is, may tear off, and moves on; what hangs on it is taken along before and after that.
void OBJbasicCable::RS_update()
{
    if (cable_flags & CABLE_IS_OUT) {
        RS_tagPointUpdate(&start, frame_seconds, 0);
        RS_tagPointUpdate(&end, frame_seconds, 0);
        RS_cableCarryObject(this, 1);
        RS_setTransform(&start.RS_getTransform());
        RS_cableCheckTear(this);
        RS_updateCloth();
        RS_cableCarryObject(this, 1);
    }
}

// Draws a cable that is out, in mode 2.
void OBJbasicCable::RS_draw(int mode)
{
    if ((cable_flags & CABLE_IS_OUT) && RS_getParticleCount() && mode == 2) {
        OBJbasicCable::RS_setupDraw();
        RS_drawLines();
        cloth->RS_draw(frame_seconds);
    }
}

// Prepares the graphics chip for drawing a cable as lines: the cable's material, the camera's view matrix, and a position,
// normal and texture coordinate per vertex.
void OBJbasicCable::RS_setupDraw()
{
    ViewCamera *camera = current_view->camera;

    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();
    RS_materialSetupDraw(&cable_material, &cable_material.color, 0, 0, 0, 0, 0.0f, 0);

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

int OBJbasicCable::RS_handleMessage(Message *)
{
    return -1;
}

// Moves a cable on by a frame.
void OBJbasicCable::RS_updateCloth()
{
    RS_tieEnds();
    if (RS_canGrow())
        RS_grow();
    if (RS_getParticleCount())
        cloth->RS_step(cloth->system.method == PHYSICS_EXPLICIT ? frame_seconds : 1.0f / 60.0f);
}

// Pulls a cable in again if it is out.
void OBJbasicCable::RS_pullIn()
{
    if (cable_flags & CABLE_IS_OUT)
        RS_reset();
}

// Moves a whole cable, so that its place becomes another one. It leaves the place itself as it is.
void OBJbasicCable::RS_moveTo(const Vec3 &position)
{
    Vec3 distance;

    distance.RS_setDifference(position, transform.position);
    cloth->RS_move(distance);
}

// Whether the last particle of a cable is held.
int RS_cableIsStartHeld(OBJbasicCable *cable)
{
    const PHYSICSparticleSystem &system = cable->cloth->system;

    return system.inverse_masses[cable->RS_getSegmentCount() - 1].u.values[0] == 0.0f;
}

// Whether the first particle of a cable is held.
int RS_cableIsEndHeld(OBJbasicCable *cable) { return cable->cloth->system.inverse_masses[0].u.values[0] == 0.0f; }

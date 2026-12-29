// The classes OBJShieldGen and OBJShieldCore.

class type_info;
#pragma implementation "OBJShieldGen"
#pragma implementation "OBJShieldCore"

#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "effects/ion_sparks.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "level_data/point_lights.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "objects/shield_generator.h"
#include "tiles/tile_map.h"

// Sets up a shield generator. The first one of its kind also makes the shields.
void OBJShieldGen::RS_init(L3Dobject *record)
{
    L3DshieldGenerator *l3d_obj = static_cast<L3DshieldGenerator *>(record);
    L3DpickupPart *part = l3d_obj->RS_getPickupPart();
    float min_dot;

    kind = l3d_obj->kind;
    state = l3d_obj->state;
    switch (kind) {
    case 0:
        is_switched = 0;
        core_kind = SHIELD_KIND_0;
        core_spare_count = 3;
        min_dot = 0.95f;
        beam_size = 4.7f;
        break;
    case 1:
    case 3:
    case 4:
        is_switched = 1;
        core_kind = SHIELD_WITHOUT_BEAMS;
        core_spare_count = 3;
        min_dot = 0.95f;
        beam_size = 4.7f;
        break;
    case 2:
        is_switched = 1;
        core_kind = SHIELD_KIND_2;
        core_spare_count = 2;
        min_dot = -2.0f;
        beam_size = 0.3f;
        break;
    default:
        min_dot = 0.0f;
        break;
    }
    if (is_switched != 2)
        part->health = 0x7fffffff;
    node_names = &shield_gen_node_names;
    OBJsimpleAI::RS_init(l3d_obj);

    Matrix34 identity;
    int i;

    RS_mtxIdentity(identity);
    beam_place.RS_clear();
    for (i = 0; i < shield_gen_beam_counts[kind]; i++) {
        Matrix34 matrix;
        RS_modelInstanceGetPartMatrix(matrix, model_handle, identity, shield_gen_beam_nodes[kind][i]);
        beam_place.u.values[0] += matrix[0][3];
        beam_place.u.values[1] += matrix[1][3];
        beam_place.u.values[2] += matrix[2][3];
    }
    beam_place.u.values[0] /= (float)shield_gen_beam_counts[kind];
    beam_place.u.values[1] /= (float)shield_gen_beam_counts[kind];
    beam_place.u.values[2] /= (float)shield_gen_beam_counts[kind];

    if (shield_gen_counts[kind] == 0)
        RS_shieldGensCreateCores(this, min_dot);
    shield_gen_counts[kind]++;
    for (i = 0; i < shield_gen_beam_counts[kind]; i++) {
        others[i] = RS_l3dObjectFromHandle(l3d_obj->links[i]);
        is_drawn[i] = 0;
    }
    for (; i < SHIELD_GEN_BEAMS; i++) {
        others[i] = 0;
        is_drawn[i] = 0;
    }
    is_gone = 0;
    RS_setSoundOn(1);
}

// Draws the beams of a shield generator to the ones next to it. A beam between two that both work is only drawn by the first of them.
void RS_shieldGenDrawBeams(OBJShieldGen *generator)
{
    const Transform &transform = generator->transform;

    for (int i = 0; i < shield_gen_beam_counts[generator->kind]; i++) {
        if (generator->is_drawn[i] || !generator->others[i] || !generator->RS_works()) {
            generator->is_drawn[i] = 0;
            continue;
        }

        int handle = RS_recordObjectIterFirst(generator->others[i], 0);
        if (handle == -1)
            continue;

        WObject *object = RS_handleResolve(handle);
        if (!object)
            continue;

        OBJShieldGen *other = dynamic_cast<OBJShieldGen *>(object);
        if (!other)
            continue;

        Vec3 start;
        Vec3 end;
        if (!RS_shieldGenFindBeamEnd(other, generator->AI::l3d_obj, &end))
            continue;

        RS_modelGetNodePosition(&start, generator->model_handle, &transform, shield_gen_beam_nodes[generator->kind][i]);

        float size;
        if (generator->state == SHIELD_GEN_FLICKERS_NOW)
            size = generator->beam_size * (generator->RS_nextFlicker() * 5.0f + 1.0f);
        else
            size = generator->beam_size;
        RS_ionBeamAdd(&start, &end, size);
    }
}

// Follows the beams between shield generators, always to the next one on the same side, until it is back at the second one of the ring or
// finds no other. ring has the first count of them; returns how many it has now.
int RS_shieldGenFollowRing(OBJShieldGen *generator, L3Dobject **ring, int count, const Vec3 *up)
{
    while (count < SHIELD_CORE_PANELS) {
        L3Dobject *before = ring[count - 2];
        L3DshieldGenerator *at = static_cast<L3DshieldGenerator *>(ring[count - 1]);
        L3Dobject *links[SHIELD_GEN_BEAMS];
        int i;

        for (i = 0; i < shield_gen_beam_counts[generator->kind]; i++)
            links[i] = RS_l3dObjectFromHandle(at->links[i]);

        for (i = 0; i < shield_gen_beam_counts[generator->kind]; i++) {
            Vec3 back;
            Vec3 ahead;
            Matrix34 matrix;
            Vec3 places[3];

            if (!links[i] || links[i] == before)
                continue;

            RS_l3dGetMatrix(matrix, before);
            PSMTXMultVec(&places[0], matrix, &generator->beam_place);
            RS_l3dGetMatrix(matrix, at);
            PSMTXMultVec(&places[1], matrix, &generator->beam_place);
            RS_l3dGetMatrix(matrix, links[i]);
            PSMTXMultVec(&places[2], matrix, &generator->beam_place);
            back.RS_setDifference(places[0], places[1]);
            ahead.RS_setDifference(places[2], places[1]);
            RS_vec3Cross(&back, &back, &ahead);
            if (back.RS_dot(*up) > 0.0f)
                break;
        }
        if (i >= shield_gen_beam_counts[generator->kind])
            return count;

        // Which corner is between the way that it came and the one that it goes on.
        int corner;

        for (corner = 0; corner < shield_gen_beam_counts[generator->kind] - 1; corner++) {
            if ((i == corner && links[(i + 1) % shield_gen_beam_counts[generator->kind]] == before)
                || (i == (corner + 1) % shield_gen_beam_counts[generator->kind] && links[corner] == before))
                break;
        }
        at->used_corners |= 1 << corner;
        if (links[i] == ring[1])
            return count;
        ring[count] = links[i];
        count++;
    }
    return count;
}

// 0 for no object.
inline int RS_getNumber(const L3Dobject *l3d_obj)
{
    if (!l3d_obj)
        return 0;
    return l3d_obj->number;
}

// Finds out which shield generators of the level have beams to each other, and makes a shield core for each closed ring of them. A generator
// has beams to the nearest others: with min_dot only to those that one of its beams points at, by the dot product of the directions;
// with -1 to any.
void RS_shieldGensCreateCores(OBJShieldGen *generator, float min_dot)
{
    unsigned int handle;
    unsigned int other_handle;
    L3Dobject *object;
    L3Dobject *start; // where a ring starts
    L3Dobject *other;
    L3Dobject *links[SHIELD_GEN_BEAMS];
    Transform beams[SHIELD_GEN_BEAMS];
    Vec3 way;
    Vec3 direction;
    Vec3 up;
    Vec3 side;
    float distances[SHIELD_GEN_BEAMS];
    L3Dobject *ring[SHIELD_CORE_PANELS];
    Matrix34 matrix;
    Vec3 place;
    int i;

    // Goes through all shield generators without doing anything with them.
    handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, 0);
    while ((other = RS_l3dObjectFromHandle(handle)) != 0)
        handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, handle);

    for (handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, 0); (object = RS_l3dFromHandle(handle)) != 0;
         handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, handle)) {
        if (static_cast<L3DshieldGenerator *>(object)->kind != generator->kind)
            continue;

        static_cast<L3DshieldGenerator *>(object)->used_corners = 0;
        RS_l3dGetMatrix(matrix, object);
        PSMTXMultVec(&place, matrix, &generator->beam_place);
        for (i = 0; i < shield_gen_beam_counts[generator->kind]; i++) {
            links[i] = 0;
            RS_modelInstanceGetPartTransform(&beams[i], generator->model_handle, matrix, RS_getBeamNode(generator, i));
        }

        for (other_handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, 0); (other = RS_l3dObjectFromHandle(other_handle)) != 0;
             other_handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, other_handle)) {
            if (other_handle == handle || static_cast<L3DshieldGenerator *>(other)->kind != generator->kind)
                continue;

            RS_l3dGetMatrix(matrix, other);
            PSMTXMultVec(&way, matrix, &generator->beam_place);
            way.RS_subtract(place);
            VecNormalize(&direction, &way);
            if (min_dot > -1.0f) {
                for (i = 0; i < shield_gen_beam_counts[generator->kind]; i++) {
                    int j;

                    if (beams[i].rotation[2].RS_dot(direction) < min_dot)
                        continue;
                    if (links[i] && distances[i] < RS_vec3Length(&way))
                        continue;

                    for (j = 0; j < shield_gen_beam_counts[generator->kind] && (links[j] != other || j == i); j++) {
                    }
                    if (j == shield_gen_beam_counts[generator->kind]) {
                        links[i] = other;
                        distances[i] = RS_vec3Length(&way);
                    }
                }
            } else {
                float distance = RS_vec3Length(&way);
                float longest = -1e37f;
                int farthest = -1;

                for (i = 0; i < shield_gen_beam_counts[generator->kind]; i++) {
                    if (!links[i]) {
                        links[i] = other;
                        distances[i] = distance;
                        break;
                    }
                    if (longest < distances[i] && distances[i] > distance) {
                        longest = distances[i];
                        farthest = i;
                    }
                }
                if (i == shield_gen_beam_counts[generator->kind] && farthest != -1) {
                    links[farthest] = other;
                    distances[farthest] = distance;
                }
            }
        }

        for (i = 0; i < shield_gen_beam_counts[generator->kind]; i++)
            static_cast<L3DshieldGenerator *>(object)->links[i] = RS_getNumber(links[i]);
    }

    for (handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, 0); (start = RS_l3dObjectFromHandle(handle)) != 0;
         handle = RS_l3dFindByClass(L3D_CLASS_SHIELD_GENERATOR, handle)) {
        if (static_cast<L3DshieldGenerator *>(start)->kind != generator->kind)
            continue;

        int first;

        for (first = 0; first < shield_gen_beam_counts[generator->kind]; first++)
            links[first] = RS_l3dObjectFromHandle(static_cast<L3DshieldGenerator *>(start)->links[first]);

        for (first = 0; first < shield_gen_beam_counts[generator->kind] && !links[first]; first++) {
        }
        if (first >= shield_gen_beam_counts[generator->kind] - 1)
            continue;

        for (i = first + 1; i < shield_gen_beam_counts[generator->kind]; i++) {
            Matrix34 matrix;
            Vec3 places[3];
            int corner;

            if (!links[i])
                continue;

            for (corner = 0; corner < shield_gen_beam_counts[generator->kind] - 1; corner++) {
                if ((first == corner && i == (first + 1) % shield_gen_beam_counts[generator->kind])
                    || (i == corner && first == (i + 1) % shield_gen_beam_counts[generator->kind]))
                    break;
            }
            int corner_bit = 1 << corner;
            if (static_cast<L3DshieldGenerator *>(start)->used_corners & corner_bit)
                continue;

            RS_l3dGetMatrix(matrix, links[first]);
            PSMTXMultVec(&places[0], matrix, &generator->beam_place);
            RS_l3dGetMatrix(matrix, start);
            PSMTXMultVec(&places[1], matrix, &generator->beam_place);
            RS_l3dGetMatrix(matrix, links[i]);
            PSMTXMultVec(&places[2], matrix, &generator->beam_place);
            up.RS_setDifference(places[0], places[1]);
            side.RS_setDifference(places[2], places[1]);
            RS_vec3Cross(&up, &up, &side);

            ring[0] = links[first];
            ring[1] = start;
            ring[2] = links[i];
            int count = RS_shieldGenFollowRing(generator, ring, 3, &up) - 1;
            if (ring[0] == ring[count]) {
                OBJShieldCore *core = OBJShieldCore::RS_create(GRP_ROCKETS);

                core->RS_init(ring, count, &generator->beam_place, generator->core_kind, generator->beam_size, generator->core_spare_count);
            }
        }
    }
}

// Sets up a shield core in the middle of a ring of generators, with a panel for each two neighbors. The first core also lets the search for
// hits look at their panels.
void OBJShieldCore::RS_init(L3Dobject **ring, int count, const Vec3 *beam_place, int kind, float beam_size, int spare_count)
{
    Transform &transform = RS_changeTransform();
    Vec3 center;
    Vec3 around[SHIELD_CORE_PANELS]; // where the beams hit the generators
    int i;

    affiliation = 0;
    model_handle = 0;
    RS_transformReset(&transform);
    this->beam_place = *beam_place;
    this->spare_count = spare_count;
    this->kind = kind;
    this->beam_size = beam_size;

    center.RS_clear();
    for (i = 0; i < count; i++) {
        Vec3 place;
        Matrix34 matrix;

        generators[i] = ring[i];
        RS_l3dGetMatrix(matrix, generators[i]);
        PSMTXMultVec(&place, matrix, beam_place);
        center.RS_add(place);
        around[i] = place;
    }
    this->count = count;
    transform.position.RS_setScaled(center, 1.0f / count);
    is_down = 0;
    flicker_index = 0;
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);

    for (i = 0; i < this->count; i++) {
        corners[i][0] = transform.position;
        corners[i][1] = around[i];
        corners[i][2] = around[(i + 1) % this->count];
        switch (this->kind) {
        case SHIELD_KIND_0:
            panels[i] = RS_postInstanceCreate(0, 0, 2, corners[i], 3, around, this->count);
            break;
        case SHIELD_WITHOUT_BEAMS:
            panels[i] = RS_postInstanceCreate(0, 0, 5, corners[i], 3, around, this->count);
            break;
        case SHIELD_KIND_2:
            panels[i] = RS_postInstanceCreate(0, 0, 5, corners[i], 3, around, this->count);
            break;
        }
    }

    next = first_shield_core;
    if (next)
        next->previous = this;
    previous = 0;
    first_shield_core = this;
    if (!next)
        RS_collideAddTest(RS_rayHitsShieldCores, RS_sweepHitsShieldCores);
    RS_applyTransform();
}

// The update of a shield core. It looks which of its generators still work.
void OBJShieldCore::RS_update()
{
    int working_count = 0;

    for (int i = 0; i < count; i++) {
        is_off[i] = 0;
        is_flickering[i] = 0;

        int handle = RS_recordObjectIterFirst(generators[i], 0);
        if (handle == -1)
            continue;

        WObject *object = RS_handleResolve(handle);
        if (!object)
            continue;

        OBJShieldGen *generator = dynamic_cast<OBJShieldGen *>(object);
        if (!generator)
            continue;

        if (!generator->RS_works()) {
            is_off[i] = 1;
            continue;
        }
        if (generator->state == SHIELD_GEN_FLICKERS_NOW)
            is_flickering[i] = 1;
        working_count++;
    }

    if (frame_seconds != 0.0f) {
        for (int i = 0; i < SHIELD_CORE_FLICKERS; i++)
            flickers[i] = RS_randFloat();
    }
    is_down = working_count < count - spare_count;
}

// Draws the force field between shield generators: a panel for each two neighbors that are left, and beams from the middle to the generators.
// Panels and beams flicker next to a generator that is about to go.
void OBJShieldCore::RS_draw(int mode)
{
    flicker_index = 0;
    if (mode != 1)
        return;

    for (int i = 0; i < count; i++) {
        if (is_off[i])
            continue;

        int next = (i + 1) % count;

        if (!is_off[next]) {
            const Color *color;
            float near_distance; // from here on it fades out
            float far_distance;
            float opacity;

            switch (kind) {
            case SHIELD_KIND_0:
                color = &shield_panel_color_0;
                near_distance = 8000.0f;
                far_distance = 8500.0f;
                break;
            case SHIELD_WITHOUT_BEAMS:
                color = &shield_panel_color_without_beams;
                near_distance = 14000.0f;
                far_distance = 14500.0f;
                break;
            case SHIELD_KIND_2:
                color = &shield_panel_color_2;
                near_distance = 8000.0f;
                far_distance = 8500.0f;
                break;
            default:
                color = 0;
                near_distance = 8000.0f;
                far_distance = 8500.0f;
                break;
            }
            if (is_flickering[i] || is_flickering[next]) {
                if (color)
                    opacity = (float)color->a * (RS_nextFlicker() * 0.5f + 0.5f);
                else
                    opacity = RS_nextFlicker() * 127.0f;
            } else {
                opacity = color ? (float)color->a : 127.0f;
            }

            SimpleShape *panel = panels[i];
            float distance = RS_vec3Distance(&transform.position, &current_view->camera->draw_position);
            float nearness = 1.0f - (RS_clamp(distance, near_distance, far_distance) - near_distance) / (far_distance - near_distance);
            RS_postInstanceAdd(panel, (unsigned char)(nearness * opacity), color, 0, 0);
        }
        if (kind != 1) {
            Matrix34 matrix;
            Vec3 start;
            Vec3 end;
            Vec3 place;
            Vec3 next_place;
            float size;

            RS_l3dGetMatrix(matrix, generators[i]);
            PSMTXMultVec(&start, matrix, &beam_place);
            if (is_flickering[i] || is_flickering[next])
                size = beam_size * (RS_nextFlicker() * 5.0f + 1.0f);
            else
                size = beam_size;
            RS_ionBeamAdd(&transform.position, &start, size);

            if (is_flickering[i] || is_flickering[next]) {
                // Lightning on the panel.
                RS_l3dGetMatrix(matrix, generators[next]);
                PSMTXMultVec(&end, matrix, &beam_place);
                size = beam_size * (RS_nextFlicker() * 1.5f + 0.5f);
                RS_vec3Lerp(&place, &start, &end, RS_nextFlicker());
                RS_vec3Lerp(&place, &place, &transform.position, RS_nextFlicker());
                for (unsigned int j = 0; j < 5; j++) {
                    RS_vec3Lerp(&next_place, &start, &end, RS_nextFlicker());
                    RS_vec3Lerp(&next_place, &next_place, &transform.position, RS_nextFlicker());
                    RS_ionBeamAdd(&place, &next_place, size);
                    place = next_place;
                }
            }
        }
    }
}

// Tests a line against one side of a triangle (the algorithm of Moller and Trumbore). It gives the distance along the line, the two barycentric coordinates and
// the triangle's normal.
int RS_shieldCoreRayHitsTriangle(const Vec3 *start, const Vec3 *direction, const Vec3 *corner_0, const Vec3 *corner_1, const Vec3 *corner_2,
                float *distance, float *u, float *v, Vec3 *normal)
{
    Vec3 edge_1;
    Vec3 edge_2;
    Vec3 offset;
    Vec3 p;
    Vec3 q;

    edge_1.RS_setDifference(*corner_2, *corner_0);
    edge_2.RS_setDifference(*corner_1, *corner_0);

    RS_vec3Cross(&p, direction, &edge_2);

    float determinant = edge_1.RS_dot(p);

    if (RS_abs(determinant) < 0.000001f)
        return 0;

    float inverse = 1.0f / determinant;

    offset.RS_setDifference(*start, *corner_0);

    float hit_u = offset.RS_dot(p) * inverse;

    if (hit_u < 0.0f || hit_u > 1.0f)
        return 0;

    RS_vec3Cross(&q, &offset, &edge_1);

    float hit_v = direction->RS_dot(q) * inverse;

    if (hit_v < 0.0f || hit_u + hit_v > 1.0f)
        return 0;

    float hit_distance = edge_2.RS_dot(q) * inverse;

    RS_vec3CrossNormalized(normal, &edge_1, &edge_2);
    *distance = hit_distance;
    *u = hit_u;
    *v = hit_v;
    return hit_distance >= 0.0f;
}

// Whether a line hits a panel of a shield core that is up, and where: the first one that it goes through. flags: HIT_SHIELDS, HIT_WANTS_SHAPE.
int RS_rayHitsShieldCores(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    if (!(flags & HIT_SHIELDS))
        return 0;

    for (OBJShieldCore *core = first_shield_core; core; core = core->next) {
        if (core->is_down)
            continue;

        const Transform &transform = core->transform;

        for (int i = 0; i < core->count; i++) {
            Vec3 normal;
            Vec3 place;
            Vec3 near_normal; // on the side that the line comes from
            float hit_distance;
            float u;
            float v;

            if (!RS_shieldCoreRayHitsTriangle(start, direction, &transform.position, &core->corners[i][1], &core->corners[i][2], &hit_distance, &u,
                                              &v, &normal))
                continue;

            float distance = hit_distance;
            if (distance > length)
                continue;

            place.RS_setAlong(*start, *direction, distance);

            int is_behind = direction->RS_dot(normal) > 0.0f;
            if (is_behind == 1)
                near_normal.RS_setNegative(normal);
            else
                near_normal = normal;

            if (flags & HIT_WANTS_SHAPE) {
                hit->RS_setPlace(place, near_normal, hit_distance / length, hit_distance, 0, 4, core->handle);

                Vec3 *corners = last_hit_shape.corners;

                last_hit_shape.corner_count = 3;
                last_hit_shape.shape = HIT_SHAPE_POLYGON;
                corners[0] = transform.position;
                if (!is_behind) {
                    corners[1] = core->corners[i][1];
                    corners[2] = core->corners[i][2];
                } else {
                    corners[2] = core->corners[i][1];
                    corners[1] = core->corners[i][2];
                }
            } else {
                hit->RS_setPlace(place, near_normal, hit_distance / length, hit_distance, 0, 1, core->handle);
            }
            return 1;
        }
    }
    return 0;
}

OBJShieldGen *OBJShieldGen::RS_create(int type)
{
    return new OBJShieldGen(type);
}

// A shield generator is removed.
void OBJShieldGen::RS_delete()
{
    RS_setSoundOn(0);
    shield_gen_counts[kind]--;
    OBJsimple::RS_delete();
}

extern "C" {

int RS_mawshieldgenDestroyed(OBJShieldGen *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_mawshieldgenXplo");
    RS_eventPlayFromHitAtObject(object, message, "maw_shield_generator_xplo");
    return 1;
}

}

// The update of a shield generator. An ion weapon switches it off for a while.
void OBJShieldGen::RS_update()
{
    OBJsimpleAI::RS_update();
    if (frame_seconds != 0.0f) {
        for (unsigned int i = 0; i < SHIELD_GEN_FLICKERS; i++)
            flickers[i] = RS_randFloat();
    }
    if (!is_switched) {
        int state = SHIELD_GEN_WORKS;

        if (object_flags & OBJECT_ION_DISABLED)
            state = SHIELD_GEN_IS_OFF;
        this->state = state;
    }
}

extern "C" {

void RS_mawshieldgenSetEngineEffect(OBJShieldGen *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "generic_generator");
    else
        RS_eventTurnOffAtObject(*object, "generic_generator");
}

}

// An event of the level: it switches the generator off (0), on again (1), or lets it flicker (2).
void OBJShieldGen::RS_userEvent(unsigned int event, int number, float value)
{
    switch (event) {
    case 0:
        if (is_switched == 1) {
            state = SHIELD_GEN_IS_OFF;
            RS_eventTurnOffAtObject(*this, "generic_generator");
        }
        break;
    case 1:
        state = SHIELD_GEN_WORKS;
        RS_eventTurnOnAtObject(*this, "generic_generator");
        break;
    case 2:
        state = SHIELD_GEN_FLICKERS_NOW;
        break;
    default:
        R3Object::RS_userEvent(event, number, value);
        break;
    }
}

// Draws a shield generator, and then its beams.
void OBJShieldGen::RS_draw(int mode)
{
    flicker_index = 0;
    if (is_gone)
        return;
    RS_objectDrawModel(*this, mode, model_handle);
    if (mode == 1)
        RS_shieldGenDrawBeams(this);
}

// Looks whether another shield generator can have a beam to this one. If so, it gives the place where the beam ends, and this one does not draw
// the same beam again.
int RS_shieldGenFindBeamEnd(OBJShieldGen *generator, const L3Dobject *other, Vec3 *place)
{
    if (!generator->RS_works())
        return 0;

    const Transform &transform = generator->transform;

    for (int i = 0; i < shield_gen_beam_counts[generator->kind]; i++) {
        if (generator->others[i] == other) {
            generator->is_drawn[i] = 1;
            RS_modelGetNodePosition(place, generator->model_handle, &transform, shield_gen_beam_nodes[generator->kind][i]);
            return 1;
        }
    }
    return 0;
}

// A shield generator is destroyed. It always stays in the level, but is not drawn any more if it has no model for that.
int OBJShieldGen::RS_destroyObject(Message *message)
{
    state = SHIELD_GEN_IS_OFF;
    if (!OBJsimpleAI::RS_destroyObject(message)) {
        is_gone = 1;
        RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    }
    return 1;
}

OBJShieldCore *OBJShieldCore::RS_create(int type)
{
    return new OBJShieldCore(type);
}

// A shield core is removed. With the last one, the search for hits does not look at them any more.
void OBJShieldCore::RS_delete()
{
    if (!previous)
        first_shield_core = next;
    else
        previous->next = next;
    if (next)
        next->previous = previous;
    if (!first_shield_core)
        RS_collideRemoveTest(RS_rayHitsShieldCores, RS_sweepHitsShieldCores);

    for (int i = 0; i < count; i++)
        RS_postInstanceFree(panels[i]);
    delete this;
}

// Whether a ball that moves along a line hits a panel of a shield core. The ball's radius does not count.
int RS_sweepHitsShieldCores(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    return RS_rayHitsShieldCores(start, direction, length, flags, hit);
}

// The core of a shield without beams gives 1000. Most objects give 0 (R3Object::RS_getCrashDamage), the gas container on Bespin 50.
int OBJShieldCore::RS_getCrashDamage()
{
    if (kind == SHIELD_WITHOUT_BEAMS)
        return 1000;
    return R3Object::RS_getCrashDamage();
}

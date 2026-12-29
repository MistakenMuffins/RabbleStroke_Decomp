// The classes OBJbakaraSpaceStation, OBJbakuraStationGun, OBJbakuraStationGunAI and OBJbakaraSpaceStationAI.

class type_info;
#pragma implementation "OBJbakaraSpaceStation"
#pragma implementation "OBJbakuraStationGun"
#pragma implementation "OBJbakuraStationGunAI"
#pragma implementation "OBJbakaraSpaceStationAI"

#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/fx.h"
#include "effects/ion_sparks.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/point_lights.h"
#include "math/vector.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "objects/space_station.h"
#include "tiles/tile_map.h"

extern const LaserParams station_gun_laser_params;
extern const SalvoShotParams station_gun_shot_params;
extern const float station_gun_aim_limit;
extern const NodeNames station_gun_node_names;

// Draws a force field of the space station: a beam from each of its nodes to the next one, and the plane between them, which fades out from 8000 to
// 8500 units away. It also notes where the nodes are.
void RS_stationBeamDraw(StationBeam *beam, int mode)
{
    if (mode == 1 && RS_modelInstanceGetVisibleViews(beam->station->model_handle) & 1 << current_view_number) {
        const Transform &transform = beam->station->RS_seeTransform();
        Transform ends[2]; // of a beam; they take turns
        int last = 0;

        RS_modelGetNodeTransform(&ends[0], beam->station->model_handle, &transform, beam->nodes->nodes[0]);
        beam->points[0] = ends[0].position;
        for (unsigned int i = 1; i <= beam->nodes->count; i++) {
            int next = last ^ 1;

            RS_modelGetNodeTransform(&ends[next], beam->station->model_handle, &beam->station->transform, beam->nodes->nodes[i % beam->nodes->count]);
            if (i < beam->nodes->count)
                beam->points[i] = ends[next].position;
            RS_ionBeamAdd(&ends[last].position, &ends[next].position, 4.7f);
            last = next;
        }
        if (!beam->shape)
            beam->shape = RS_postInstanceCreate(2, 0, 5, beam->points, (unsigned short)beam->nodes->count, 0, 0);

        SimpleShape *shape = beam->shape;
        float opacity = beam->station->beam_color.a;
        float distance = RS_vec3Distance(&transform.position, &current_view->camera->draw_position);
        float nearness = 1.0f - (RS_clamp(distance, 8000.0f, 8500.0f) - 8000.0f) / (8500.0f - 8000.0f);
        RS_postInstanceAdd(shape, (unsigned char)(nearness * opacity), &beam->station->beam_color, 0, 0);
    }
}

// Tests a line against one side of a triangle (the algorithm of Moller and Trumbore). It gives the distance along the line, the two barycentric coordinates and the
// triangle's normal.
int RS_spaceStationRayHitsTriangle(const Vec3 *start, const Vec3 *direction, const Vec3 *corner_0, const Vec3 *corner_1, const Vec3 *corner_2,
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

// Whether a line hits a force field of the space station, and where: the first triangle of it that it goes through.
int RS_stationBeamRayHits(StationBeam *beam, const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    if (!beam->shape)
        return 0;

    for (unsigned int i = 1; i < beam->nodes->count; i++) {
        Vec3 normal;
        Vec3 place;
        Vec3 hit_normal;
        float distance;
        float u;
        float v;

        if (!RS_spaceStationRayHitsTriangle(start, direction, &beam->points[0], &beam->points[i % beam->nodes->count],
                                            &beam->points[(i + 1) % beam->nodes->count], &distance, &u, &v, &normal) || distance > length)
            continue;

        place.RS_setAlong(*start, *direction, distance);
        int is_from_behind = direction->RS_dot(normal) > 0.0f;
        if (is_from_behind == 1)
            hit_normal.RS_setNegative(normal);
        else
            hit_normal = normal;

        if (flags & HIT_WANTS_SHAPE) {
            hit->RS_setPlace(place, hit_normal, distance / length, distance, 0, 4, beam->station->handle);
            Vec3 *corners = last_hit_shape.corners;
            last_hit_shape.corner_count = 3;
            last_hit_shape.shape = HIT_SHAPE_POLYGON;
            corners[0] = beam->points[0];
            if (!is_from_behind) {
                corners[1] = beam->points[i % beam->nodes->count];
                corners[2] = beam->points[(i + 1) % beam->nodes->count];
            } else {
                corners[2] = beam->points[i % beam->nodes->count];
                corners[1] = beam->points[(i + 1) % beam->nodes->count];
            }
        } else {
            hit->RS_setPlace(place, hit_normal, distance / length, distance, 0, 1, beam->station->handle);
        }
        return 1;
    }
    return 0;
}

// Sets up the space station of Bakura from the level data, with its force fields, the parts that turn and the bays where ships dock.
template <> void BakaraSpaceStationAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    node_names = &space_station_node_names;
    for (unsigned int i = 0; i < STATION_OBJECT_COUNT; i++)
        gun_handles[i] = NO_HANDLE;
    current_space_station = this;
    for (int i = 0; i < STATION_BEAM_COUNT; i++)
        beams[i].RS_set(&station_beam_nodes[i], this);
    RS_collideAddTest(RS_rayHitsStationBeams, RS_sweepHitsStationBeams);
    RS_setSoundOn(1);
    beam_color.r = 90;
    beam_color.g = 70;
    beam_color.b = 10;
    beam_color.a = 70;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_modelInstanceChangeFlags(model_handle, 8, 0);
    RS_modelInstanceChangeFlags(model_handle, 2, 0);
    for (int i = 0; i < STATION_TURNING_PART_COUNT; i++) {
        StationTurningPart *part = &turning_parts[i];

        part->angle = 0.0f;
        part->speed = 0.0f;
        part->time = 0.0f;
    }
    for (int i = 0; i < STATION_BAY_COUNT; i++) {
        bays[i].object_handle = NO_HANDLE;
        bays[i].state = STATION_BAY_FREE;
        bays[i].opening = 0.0f;
    }
    RS_objectsCreateAtNodes(gun_handles, ((L3DbakuraSpaceStation *)l3d_obj)->objects, model_handle, &transform,
                            station_gun_nodes, STATION_OBJECT_COUNT);
}

// Updates the space station for one frame: turns its parts, opens the bays of ships that leave, and moves everything that belongs to it.
template <> void BakaraSpaceStationAI::RS_update()
{
    int i;

    for (i = 0; i < STATION_BEAM_COUNT; i++)
        beams[i].RS_update();
    RS_aiUpdate(frame_seconds);

    SIMAhandler &handler = *this;
    for (i = 0; i < STATION_TURNING_PART_COUNT; i++) {
        StationTurningPart *part = &turning_parts[i];

        if (part->time != 0.0f) {
            part->time -= frame_seconds;
            if (part->time <= 0.0f) {
                part->time = 0.0f;
                part->speed = part->target_speed;
            } else {
                part->speed += part->acceleration * frame_seconds;
            }
        }
        part->angle += part->speed * frame_seconds;
        if (part->angle < 0.0f)
            part->angle += 1.0f;
        else if (part->angle >= 1.0f)
            part->angle -= 1.0f;
    }
    RS_simaSetPart(handler, 28, turning_parts[0].angle);
    RS_simaUpdateModel(handler);

    for (i = 0; i < STATION_BAY_COUNT; i++) {
        StationBay *bay = &bays[i];

        if (bay->state == STATION_BAY_OPENS) {
            bay->opening += frame_seconds;
            if (bay->opening >= 4.0f) {
                WObject *ship = RS_handleResolve(bay->object_handle);
                if (ship)
                    RS_roamStart(dynamic_cast<AIMOVE *>(ship));
                bay->state = STATION_BAY_FREE;
            }
            RS_simaSetPart(handler, i * 2, bay->opening);
        }
        if (bay->state == STATION_BAY_DOCKED || bay->state == STATION_BAY_OPENS) {
            R3Object *ship = RS_handleToObject(bay->object_handle);
            if (ship) {
                RS_modelGetNodeTransform(&ship->RS_changeTransform(), model_handle, &transform, i * 2 + 1);
                ship->RS_applyTransform();
            } else {
                bay->state = STATION_BAY_FREE;
            }
        }
    }
    RS_objectsMoveToNodes(gun_handles, model_handle, &transform, station_gun_nodes, STATION_OBJECT_COUNT);
}

OBJbakuraStationGunAI::OBJbakuraStationGunAI(int type) : OBJbakuraStationGun(type), AIturret(this)
{
}

int OBJbakuraStationGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Whether a line hits one of the force fields of a space station.
int RS_rayHitsStationBeams(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    if (current_space_station) {
        for (unsigned int i = 0; i < STATION_BEAM_COUNT; i++) {
            if (RS_stationBeamRayHits(&current_space_station->beams[i], start, direction, length, flags, hit))
                return 1;
        }
    }
    return 0;
}

// The same as RS_rayHitsStationBeams for something with a radius, which is ignored: whether it hits one of the force fields of a space station.
int RS_sweepHitsStationBeams(const Vec3 *start, const Vec3 *direction, float length, float, int flags, GroundHit *hit)
{
    if (current_space_station) {
        for (unsigned int i = 0; i < STATION_BEAM_COUNT; i++) {
            if (RS_stationBeamRayHits(&current_space_station->beams[i], start, direction, length, flags, hit))
                return 1;
        }
    }
    return 0;
}

// Deletes a space station, with its model and the objects that belong to it.
void OBJbakaraSpaceStation::RS_delete()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    for (unsigned int i = 0; i < STATION_OBJECT_COUNT; i++) {
        if (gun_handles[i] != NO_HANDLE)
            RS_objectRemoveByHandle(gun_handles[i]);
    }
    current_space_station = 0;
    delete this;
}

// The update of the Bakura space station for one frame. It does nothing: only an empty loop is left in it.
void OBJbakaraSpaceStation::RS_update()
{
    for (int i = 0; i < 4; i++) {
    }
}

// Draws a space station and its beams.
void OBJbakaraSpaceStation::RS_draw(int mode)
{
    for (unsigned int i = 0; i < STATION_BEAM_COUNT; i++)
        RS_stationBeamDraw(&beams[i], mode);
    RS_objectDrawModel(*this, mode, model_handle);
}

extern "C" {

void RS_bakuraSpacestationSetEngineEffect(OBJbakaraSpaceStation *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "bakura_spacestation_engine");
    else
        RS_eventTurnOffAtObject(*object, "bakura_spacestation_engine");
}

}

template struct OBJbakaraSpaceStationAI<OBJbakaraSpaceStation, AI>;

extern "C" {

// Makes a space station.
OBJbakaraSpaceStationAI<OBJbakaraSpaceStation, AI> *RS_spaceStationCreate(int type)
{
    return new OBJbakaraSpaceStationAI<OBJbakaraSpaceStation, AI>(type);
}

}

template <> int BakaraSpaceStationAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

// Sets how fast a part of the space station turns: at once, or some seconds from now.
void RS_spaceStationTurnPart(BakaraSpaceStationAI *station, int part, float speed, float seconds)
{
    StationTurningPart *turning = &station->turning_parts[part];
    float turns = speed * (1.0f / 360.0f);

    if (seconds != 0.0f) {
        turning->target_speed = turns;
        turning->time = seconds;
        turning->acceleration = (turns - turning->speed) / seconds;
    } else {
        turning->speed = turns;
    }
}

// Docks a ship in a bay of the space station, which carries it from now on.
template <> void BakaraSpaceStationAI::RS_pickUpObject(int object_handle, int bay)
{
    WObject *object = RS_handleResolve(object_handle);

    if (object) {
        AIMOVE *ship = dynamic_cast<AIMOVE *>(object);

        ship->control = 4;
        ship->ground_handle = RS_getHandle();
        bays[bay].object_handle = object_handle;
        bays[bay].state = STATION_BAY_DOCKED;
        bays[bay].opening = 0.0f;
        RS_simaSetPart(*this, bay * 2, 0.0f);
    }
}

// Lets a ship leave the bay of the space station that it is docked in: the bay opens.
//
// BUG: if the ship is in no bay, this writes behind the last one.
template <> void BakaraSpaceStationAI::RS_releaseCargo(AIMOVE *ship)
{
    int handle = ship->object->handle;
    int i;

    for (i = 0; i < STATION_BAY_COUNT; i++) {
        if (bays[i].state == STATION_BAY_DOCKED && bays[i].object_handle == handle)
            break;
    }
    bays[i].state = STATION_BAY_OPENS;
    ship->control = 5;
}

// Marks the object of the space station's level data when the level is loaded, so that it is not made on its own. Returns 0.
int RS_spaceStationDisableGunCreate(L3Dobject *l3d_obj)
{
    L3Dobject *object = RS_l3dFromHandle(((L3DbakuraSpaceStation *)l3d_obj)->objects);

    if (object) {
        L3Dcommon *common = object->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_NEVER_FAR;
    }
    return 0;
}

// Sets up its laser.
void OBJbakuraStationGun::RS_initWeapons(R3Object *owner)
{
    RS_setOwner(owner);
    RS_laserSalvoSetSettings(&laser, &station_gun_laser_params, &station_gun_shot_params, &station_gun_aim_limit);
}

void OBJbakuraStationGun::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJbakuraStationGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

extern "C" {

int RS_mawguntowerDestroyed_7F2C92A0(OBJbakuraStationGun *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "generic_xplo_small");
    RS_eventPlayFromHitAtObject(object, message, "VFX_mawguntowerXplo");
    return 1;
}

}

// The laser of a gun on the space station of Bakura fires: plays its sound, but only for the first of its muzzles.
void OBJbakuraStationGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    const Transform *muzzle = (const Transform *)sound_object;
    Transform first_muzzle;

    RS_modelGetNodeTransform(&first_muzzle, model_handle, &transform, station_gun_muzzles[0]);
    if (RS_vec3IsNear(&first_muzzle.position, &muzzle->position))
        RS_eventPlayAtPlace(muzzle, "bakura_spacestation_laser");
}

OBJbakuraStationGunAI *OBJbakuraStationGunAI::RS_create(int type)
{
    return new OBJbakuraStationGunAI(type);
}

void OBJbakuraStationGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// What a gun of the station has without its AI.
static inline void RS_setUpStationGun(OBJbakuraStationGun *gun)
{
    gun->node_names = &station_gun_node_names;
    gun->RS_initWeapons(gun);
    gun->RS_init(4, 5, 0);
    gun->min_turn = -1.5707964f; // -90 degrees
    gun->max_turn = 1.5707964f;
}

// Sets up a gun of the space station of Bakura from the level data.
void OBJbakuraStationGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpStationGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, 2);
    RS_objectSetHealth(this, 32767, 1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJbakuraStationGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

template <class STATION, class STATION_AI>
OBJbakaraSpaceStationAI<STATION, STATION_AI>::OBJbakaraSpaceStationAI(int type) : STATION(type), STATION_AI(this), SIMAhandler(this)
{
}

// Constructor of the space station of Bakura.
template OBJbakaraSpaceStationAI<OBJbakaraSpaceStation, AI>::OBJbakaraSpaceStationAI(int type);

// Constructor of a beam of a space station.
StationBeam::StationBeam()
{
    is_used = 0;
}

// Destructor of a force field of the space station: frees its plane.
StationBeam::~StationBeam()
{
    if (is_used) {
        if (shape)
            RS_postInstanceFree(shape);
        is_used = 0;
    }
}

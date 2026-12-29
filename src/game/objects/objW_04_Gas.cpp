// The classes OBJenergyBar, OBJmonsterLaser and OBJgasCollectorAI.

class type_info;
#pragma implementation "OBJenergyBar"
#pragma implementation "OBJmonsterLaser"
#pragma implementation "OBJgasCollectorAI"
#pragma implementation "OBJgeneric"

#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/ion_sparks.h"
#include "effects/laser_blast.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/object_create.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/monster_laser.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "weapons/laser.h"

// Sets up an energy bar from the level data.
void OBJenergyBar::RS_initFromLevel(L3Dobject *l3d_obj)
{
    part_count = ((L3DenergyBar *)l3d_obj)->has_four_parts ? 4 : 1;
    node_names = part_count == 1 ? &energy_bar_one_part_node_names : &energy_bar_four_part_node_names;
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common) {
        RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml)
            RS_objectSetModelByName(this, common->vrml, 0, 0);
    }
    for (unsigned int i = 0; i < part_count; i++) {
        for (unsigned int j = 0; j < ENERGY_BAR_BEAMS; j++)
            parts[i].beams[j].look = energy_bar_beam_look;
    }
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    if (part_count == 1) {
        RS_objectAddType(this, GRP_DESTRUCTIBLE);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
    RS_objectAddType(this, GRP_HARMLESS);
}

// Updates an energy bar: finds the ends of its beams, which are at nodes of its model.
void OBJenergyBar::RS_update()
{
    WObject::RS_update();
    if (part_count == 1) {
        RS_modelGetNodeTransform(&parts[0].ends[0], model_handle, &transform, 0);
        RS_modelGetNodeTransform(&parts[0].ends[1], model_handle, &transform, 1);
        parts[0].is_new_frame = 1;
        return;
    }
    for (unsigned int i = 0; i < part_count; i++) {
        RS_modelGetNodeTransform(&parts[i].ends[0], model_handle, &transform, energy_bar_end_nodes[i][0]);
        RS_modelGetNodeTransform(&parts[i].ends[1], model_handle, &transform, energy_bar_end_nodes[i][1]);
        parts[i].is_new_frame = 1;
    }
}

// Whether a part of an energy bar is in view. It fades out between 1400 and 1600 metres from the camera.
int OBJenergyBar::RS_isPartVisible(const EnergyBarPart *part, unsigned char *alpha)
{
    Vec3 middle;
    middle.RS_setScaledSum(part->ends[0].position, part->ends[1].position, 0.5f);
    float radius = RS_vec3Distance(&part->ends[0].position, &part->ends[1].position) * 0.5f;
    ViewCamera *camera = current_view->camera;
    float distance = RS_vec3DistanceSquared(&camera->draw_position, &middle);

    if (distance > 1600.0f * 1600.0f)
        return 0;
    distance = RS_estimateSqrt(distance);
    *alpha = (unsigned char)((1.0f - RS_clamp((distance - 1400.0f) * 0.005f, 0.0f, 1.0f)) * 255.0f);
    return RS_sphereInView(&middle, radius, &camera->planes);
}

// Draws the beams of an energy bar.
void OBJenergyBar::RS_draw(int mode)
{
    unsigned char alpha;

    switch (mode) {
    case 1:
        for (unsigned int i = 0; i < part_count; i++) {
            if (!OBJenergyBar::RS_isPartVisible(&parts[i], &alpha))
                continue;
            if (parts[i].is_new_frame) {
                for (unsigned int j = 0; j < ENERGY_BAR_BEAMS; j++)
                    RS_energyBeamUpdate(&parts[i].beams[j], frame_seconds);
                parts[i].is_new_frame = 0;
            }
            RS_ionBeamAdd(&parts[i].ends[0].position, &parts[i].ends[1].position, 1.1f);
            RS_ionBeamAdd(&parts[i].ends[1].position, &parts[i].ends[0].position, 1.1f);
        }
        break;
    case 2:
        for (unsigned int i = 0; i < part_count; i++) {
            int last_alpha = 0xffff; // BUG: this is set again for each part, so the graphics chip is set up again for each one too
            if (!OBJenergyBar::RS_isPartVisible(&parts[i], &alpha))
                continue;
            if (last_alpha != alpha) {
                RS_energyBeamsSetupDraw(alpha);
                last_alpha = alpha;
            }
            for (unsigned int j = 0; j < ENERGY_BAR_BEAMS; j++)
                RS_energyBeamDraw(&parts[i].beams[j], &parts[i].ends[0].position, &parts[i].ends[1].position);
        }
        break;
    }
}

// Sets up a part of the superlaser from the level data.
void OBJmonsterLaser::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DmonsterLaser *record = (L3DmonsterLaser *)l3d_obj;

    is_big = record->is_big ? 1 : 0;
    node_names = is_big ? &big_monster_laser_node_names : &small_monster_laser_node_names;
    RS_l3dGetTransform(&RS_changeTransform(), record);
    RS_applyTransform();
    L3Dcommon *common = record->RS_getCommon();
    if (common) {
        RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml)
            RS_objectSetModelByName(this, common->vrml, 0, 0);
    }
    if (!dynamic_cast<LEVEL_W_04_Omega4 *>(current_level)) {
        RS_eventTurnOnAtObject(*this, "atmo_w03_sub2");
        is_drawn = 1;
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
        RS_objectAddType(this, GRP_DESTRUCTIBLE);
    } else {
        is_drawn = 0;
    }
    RS_objectAddType(this, GRP_HARMLESS);
    big_laser = NO_HANDLE;
    for (unsigned int i = 0; i < MONSTER_LASER_SMALL_COUNT; i++)
        small_lasers[i] = NO_HANDLE;
    has_meeting_point = 0;
    step_time = 3.0f;
    step = MONSTER_LASER_WAITS;
    is_told_to_fire = 0;
    waits_for_event = record->waits_for_event ? 1 : 0;
    is_off = 0;
    is_in_cutscene = current_level->RS_isPlaying();
    if (is_big) {
        big_monster_laser = this;
        RS_collideAddTest(RS_rayHitsMonsterLaser, RS_sweepHitsMonsterLaser);
    }
}

// Removes a part of the superlaser. A small one also takes itself out of the list of the big one.
void OBJmonsterLaser::RS_delete()
{
    if (!dynamic_cast<LEVEL_W_04_Omega4 *>(current_level))
        RS_eventTurnOffAtObject(*this, "atmo_w03_sub2");
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (!is_big) {
        R3Object *object = RS_handleToObject(big_laser);
        if (object) {
            OBJmonsterLaser *big = dynamic_cast<OBJmonsterLaser *>(object);
            for (unsigned int i = 0; i < MONSTER_LASER_SMALL_COUNT; i++) {
                if (big->small_lasers[i] == RS_getHandle()) {
                    big->small_lasers[i] = NO_HANDLE;
                    break;
                }
            }
        }
    } else {
        RS_collideRemoveTest(RS_rayHitsMonsterLaser, RS_sweepHitsMonsterLaser);
        big_monster_laser = 0;
    }
    delete this;
}

// Updates a part of the superlaser. A small laser only looks for the big one and adds itself to its list. The big one works out where the shots of the
// first two small ones meet, lets them fire, fires its own shot through that point a little later, and shows flashes there and in front of itself.
void OBJmonsterLaser::RS_update()
{
    WObject::RS_update();
    if (!is_big) {
        if (big_laser == NO_HANDLE) {
            ObjectIterator iterator;
            for (int handle = RS_objectIterFirst(GRP_HARMLESS, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
                R3Object *object = RS_handleToObject(handle);
                if (!object)
                    continue;
                OBJmonsterLaser *big = dynamic_cast<OBJmonsterLaser *>(object);
                if (big && big->is_big) {
                    big_laser = handle;
                    for (unsigned int i = 0; i < MONSTER_LASER_SMALL_COUNT; i++) {
                        if (big->small_lasers[i] == NO_HANDLE) {
                            big->small_lasers[i] = RS_getHandle();
                            break;
                        }
                    }
                    break;
                }
            }
        } else if (!RS_handleToObject(big_laser)) {
            big_laser = NO_HANDLE;
        }
        return;
    }

    OBJmonsterLaser *small[MONSTER_LASER_SMALL_COUNT];
    Transform muzzles[MONSTER_LASER_SMALL_COUNT];
    Transform muzzle;
    int working_count = 0;

    for (unsigned int i = 0; i < MONSTER_LASER_SMALL_COUNT; i++) {
        if (small_lasers[i] == NO_HANDLE)
            continue;
        R3Object *object = RS_handleToObject(small_lasers[i]);
        if (!object)
            break;
        small[i] = dynamic_cast<OBJmonsterLaser *>(object);
        if (!small[i]->is_off) {
            RS_modelGetNodeTransform(&muzzles[i], small[i]->model_handle, &small[i]->transform, 0);
            working_count++;
        } else {
            small_lasers[i] = NO_HANDLE;
            small[i] = 0;
        }
    }
    RS_modelGetNodeTransform(&muzzle, model_handle, &transform, 0);

    // BUG: the second handle is compared with 0, but it is -1 when there is no second laser.
    if (!has_meeting_point && small_lasers[0] != NO_HANDLE && small_lasers[1]) {
        float distance = (muzzles[0].rotation[2].u.values[1] * (muzzles[0].position.u.values[0] - muzzles[1].position.u.values[0])
                          + muzzles[0].rotation[2].u.values[0] * (muzzles[1].position.u.values[1] - muzzles[0].position.u.values[1]))
            / (muzzles[1].rotation[2].u.values[0] * muzzles[0].rotation[2].u.values[1]
               - muzzles[0].rotation[2].u.values[0] * muzzles[1].rotation[2].u.values[1]);
        has_meeting_point = 1;
        meeting_point.RS_setAlong(muzzles[1].position, muzzles[1].rotation[2], distance);
    }

    int is_in_cutscene = current_level->RS_isPlaying();
    int was_in_cutscene = this->is_in_cutscene ? 1 : 0;
    if (is_in_cutscene != was_in_cutscene) {
        this->is_in_cutscene = is_in_cutscene;
        if (!is_in_cutscene) {
            step = MONSTER_LASER_WAITS;
            step_time = 3.0f;
        }
    }

    step_time -= frame_seconds;
    if (step_time <= 0.0f) {
        switch (step) {
        case MONSTER_LASER_WAITS:
            for (unsigned int i = 0; i < MONSTER_LASER_SMALL_COUNT; i++) {
                if (small_lasers[i] != NO_HANDLE) {
                    RS_laserShotCreate(&small_monster_laser_shot, &muzzles[i], small_lasers[i], 0.0f, 0.0f, 0, -1, 0);
                    RS_eventPlayAtPlace(&muzzles[i], "superlaser_supportlaser_fire");
                }
            }
            step = MONSTER_LASER_CHARGES;
            step_time = 0.7f;
            break;
        case MONSTER_LASER_CHARGES:
            step = MONSTER_LASER_FIRES;
            step_time = 3.5f;
        case MONSTER_LASER_FIRES: {
            RS_laserShotCreate(&big_monster_laser_shot, &muzzle, RS_getHandle(), 0.0f, 0.0f, 0, -1, 0);
            float usual_time = laser_seconds;
            laser_seconds = 4.0f;
            RS_laserShotCreate(&big_monster_laser_glow, &muzzle, RS_getHandle(), 0.0f, 0.0f, 0, -1, 0);
            laser_seconds = usual_time;
            RS_eventPlayAtPlace(&muzzle, "superlaser_fire");
            step = MONSTER_LASER_ENDS;
            step_time = 3.5f;
            break;
        }
        case MONSTER_LASER_ENDS:
            step = MONSTER_LASER_WAITS;
            step_time = 6.0f;
            break;
        }
    } else {
        switch (step) {
        case MONSTER_LASER_WAITS:
            if (waits_for_event) {
                if (is_told_to_fire) {
                    is_told_to_fire = 0;
                    step_time = 0.0f;
                } else {
                    step_time = 10000.0f;
                }
            }
            break;
        case MONSTER_LASER_FIRES:
        case MONSTER_LASER_ENDS: {
            if (has_meeting_point && working_count)
                RS_laserBlastAdd(0, &meeting_point, 255, RS_randRange(0.0f, 15.0f) + 115.0f, current_level->far_distance);
            Vec3 place = muzzle.position;
            place.RS_addScaled(muzzle.rotation[2], 15.0f);
            RS_laserBlastAdd(0, &place, 255, RS_randRange(0.0f, 8.0f) + 40.0f, current_level->far_distance);
            break;
        }
        }
    }
}

// Prepares for an energy bar when the level is loaded: the first one makes the texture of the beams. Returns 1.
int OBJenergyBar::RS_load(L3Dobject *l3d_obj)
{
    if (energy_bar_count == 0)
        RS_energyBeamsInit();
    energy_bar_count++;
    return 1;
}

OBJenergyBar *OBJenergyBar::RS_create(int type)
{
    return new OBJenergyBar(type);
}

// Deletes an energy bar with its model. The last one frees the texture of the beams.
void OBJenergyBar::RS_delete()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (--energy_bar_count == 0)
        RS_energyBeamsFree();
    delete this;
}

OBJmonsterLaser *OBJmonsterLaser::RS_create(int type)
{
    return new OBJmonsterLaser(type);
}

// What a script can tell the laser. 0: a small one is off from now on. 1: the big one fires. 2: whether the big one waits for event 1, or fires again
// and again by itself.
void OBJmonsterLaser::RS_userEvent(unsigned int event, int value, float)
{
    switch (event) {
    case 0:
        if (!is_big)
            is_off = 1;
        break;
    case 1:
        if (is_big)
            is_told_to_fire = 1;
        break;
    case 2:
        if (is_big) {
            waits_for_event = value ? 1 : 0;
            if (step == MONSTER_LASER_WAITS)
                step_time = waits_for_event ? 10000.0f : 0.0f;
        }
        break;
    }
}

// Draws the laser. In the level W_04_Omega4 there is nothing to draw: it is a part of something bigger there.
void OBJmonsterLaser::RS_draw(int mode)
{
    if (is_drawn)
        RS_objectDrawModel(*this, mode, model_handle);
}

// Whether a line hits the point where the shots of the big laser's small ones meet.
int RS_rayHitsMonsterLaser(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    return big_monster_laser->RS_rayHits(start, direction, length, flags, hit);
}

// Whether a line hits the point where the shots of the small lasers meet: a ball of 40 units, while the big laser gets ready and fires.
int OBJmonsterLaser::RS_rayHits(const Vec3 *start, const Vec3 *direction, float length, int, GroundHit *hit)
{
    GroundHit ball_hit;

    if (!has_meeting_point || step == MONSTER_LASER_WAITS || !RS_rayHitsSphere(&ball_hit, start, direction, length, &meeting_point, 40.0f, 0))
        return 0;
    const GroundHit &found = ball_hit;
    hit->RS_setPlace(found.position, found.normal, found.fraction, found.distance, 0, 64, RS_getHandle());
    return 1;
}

// The same as RS_rayHitsMonsterLaser for something with a radius.
int RS_sweepHitsMonsterLaser(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    return big_monster_laser->RS_sweepHits(start, direction, length, radius, flags, hit);
}

// The same as OBJmonsterLaser::RS_rayHits for something with a radius, but the radius makes no difference.
// BUG: it always returns 0, also when it has filled in hit. OBJmonsterLaser::RS_rayHits returns 1 then.
int OBJmonsterLaser::RS_sweepHits(const Vec3 *start, const Vec3 *direction, float length, float, int, GroundHit *hit)
{
    GroundHit ball_hit;

    if (has_meeting_point && step != MONSTER_LASER_WAITS && RS_rayHitsSphere(&ball_hit, start, direction, length, &meeting_point, 40.0f, 0))
        hit->RS_setPlace(ball_hit.RS_getPosition(), ball_hit.RS_getNormal(), ball_hit.fraction, ball_hit.distance, 0, 64, RS_getHandle());
    return 0;
}

template <> GasCollectorAI *GasCollectorAI::RS_create(int type)
{
    return new GasCollectorAI(type);
}

// Sets up a gas collector from the level data.
template <> void GasCollectorAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    AI &ai = *this;

    RS_objectInitHealth(&ai, l3d_obj, AI_SETS_ALL, 0);
    is_always_destructible = 0;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

template <> AI *GasCollectorAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

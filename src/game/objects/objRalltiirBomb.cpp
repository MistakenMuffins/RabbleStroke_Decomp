// The classes CLSNhandlerRalltiirBomb, OBJralltiirBomb and OBJralltiirBombAI.

class type_info;
#pragma implementation "CLSNhandlerRalltiirBomb"
#pragma implementation "OBJralltiirBomb"
#pragma implementation "OBJralltiirBombAI"

#include "audio/events.h"
#include "globals.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "objects/placed_bombs.h"
#include "physics/physics.h"
#include "system/array.h"
#include "system/array_code.h"
#include "weapons/laser.h"

template void Array<GroundHit>::RS_resize(unsigned int new_capacity, int keep);

extern "C" {

void RS_ralltiirBombFree(R3Object *object);

}

// Sets up the bomb on Ralltiir, from the level data.
void OBJralltiirBombAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DaiModePart *ai_mode = l3d_obj->RS_getAiModePart();
    if (ai_mode) {
        ai_mode->side = L3D_SIDE_NEUTRAL;
        ai_mode->radar_color = 4; // no color
    }
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    for (unsigned int i = 0; i < 2; i++) {
        can_lift[i] = 0;
        has_hint[i] = 0;
    }
    is_lifted = 0;

    CLSNhandlerRalltiirBomb *collision = new CLSNhandlerRalltiirBomb;
    this->collision = collision;
    collision->CLSNhandler::RS_init();
    collision->object_handle = WObject::handle;
    collision->RS_setObject(WObject::handle);
    collision->RS_hideObject(WObject::handle);
    collision->RS_addHitType(GRP_DESTRUCTIBLE);
    collision->flags = RAY_USUAL;
    collision->RS_setObject(WObject::handle);
    collision->tries_whole_ball = 0;
    player = -1;
    collision->avoids_being_inside = 1;
    collision->restitution = 0.5f;
    collision->friction = -0.1f;
    has_hit = 0;
    hit_handle = -1;
    RS_modelInstanceSetCounterScale(model_handle, 100.0f);
}

// Updates the bomb on Ralltiir for one frame. It explodes when it has hit something, or when the cable that it hangs on is stretched too far. While it lies on
// the ground, it shows each player who is near it the hint for lifting it.
void OBJralltiirBombAI::RS_update()
{
    if (is_lifted) {
        OBJsnowSpeederPlayer *speeder = dynamic_cast<OBJsnowSpeederPlayer *>(player_manager->RS_getPlayer(player));
        if (speeder && RS_snowspeederIsBombTooFar(speeder)) {
            RS_explode(-1);
            return;
        }
    }
    if (has_hit) {
        RS_explode(hit_handle);
        return;
    }

    if (RS_gamehubGetFrame() != ralltiir_bomb_search_frame) {
        RS_ralltiirBombsFindNearest(this);
        ralltiir_bomb_search_frame = RS_gamehubGetFrame();
    }
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        if (can_lift[i] && !is_lifted) {
            const Transform *transform = player_manager->RS_getPlayer(i)->RS_getTransform();
            const L3DralltiirBomb *l3d_bomb = static_cast<L3DralltiirBomb *>(l3d_obj);
            Vec3 way;
            way.RS_setDifference(this->transform.position, transform->position);
            float distance = RS_vec3Normalize(&way);
            float cosine = transform->rotation[2].RS_dot(way);
            if (!has_hint[i]) {
                if (cosine < -l3d_bomb->lift_cosine && distance >= 20.0f && distance <= l3d_bomb->lift_range) {
                    has_hint[i] = 1;
                    RS_hintsShowBomb(&hints_switch, i, WObject::handle);
                }
            } else if (cosine > -(l3d_bomb->lift_cosine * 0.9f) || distance < 20.0f || distance > l3d_bomb->lift_range * 1.1f) {
                has_hint[i] = 0;
                RS_hintsHideBomb(&hints_switch, i, WObject::handle);
            }
        } else if (has_hint[i]) {
            has_hint[i] = 0;
            RS_hintsHideBomb(&hints_switch, i, WObject::handle);
        }
    }
}

// Finds the nearest of the bombs on Ralltiir for each player: he can lift that one, and his radar shows it as his goal until he has lifted one.
void RS_ralltiirBombsFindNearest(OBJralltiirBombAI *)
{
    L3Dobject *nearest_l3d_objects[2];
    // Never read: every round of the loop sets it again first.
    float nearest_distance = 1.0e37f;

    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        R3Object *nearest = 0;
        nearest_l3d_objects[i] = 0;
        nearest_distance = 1.0e37f;
        int has_lifted = 0;
        const Vec3 &place = player_manager->RS_getPlayer(i)->RS_getTransform()->position;

        // first finds the nearest one, then tells all of them
        for (unsigned int pass = 0; pass < 2; pass++) {
            L3Dobject *l3d_obj;
            for (unsigned int handle = RS_l3dFindByClass(L3D_CLASS_RALLTIIR_BOMB, 0); (l3d_obj = RS_l3dFromHandle(handle)) != 0;
                 handle = RS_l3dFindByClass(L3D_CLASS_RALLTIIR_BOMB, handle)) {
                int object_handle = RS_recordObjectIterFirst(l3d_obj, 0);
                if (object_handle == -1)
                    continue;
                R3Object *object = RS_handleToObject(object_handle);
                if (!object)
                    continue;
                OBJralltiirBombAI *bomb = dynamic_cast<OBJralltiirBombAI *>(object);
                if (!bomb)
                    continue;
                if (pass == 0) {
                    if (bomb->is_lifted)
                        has_lifted = 1;
                    float distance = RS_vec3DistanceSquared(&place, &object->transform.position);
                    if (distance < nearest_distance) {
                        nearest_distance = distance;
                        nearest = object;
                    }
                } else if (object == nearest) {
                    bomb->RS_setCanLift(i, 1);
                    nearest_l3d_objects[i] = l3d_obj;
                } else {
                    bomb->RS_setCanLift(i, 0);
                }
            }
        }
        if (!has_lifted && nearest_l3d_objects[i])
            RS_radarsSetGoalPlace(&radars_switch, i, &nearest_l3d_objects[i]->position);
        else
            RS_radarsSetGoalPlace(&radars_switch, i, 0);
    }
}

// Moves the bomb on Ralltiir to a place: only as far as there is nothing in the way.
void OBJralltiirBombAI::RS_setTransform(const Transform *place)
{
    if (!collision) {
        R3Object::RS_setTransform(place);
        return;
    }

    Vec3 velocity;
    velocity.RS_setDifference(place->position, transform.position);
    if (!RS_isNear(velocity, zero_vector)) {
        Vec3 new_position;
        Vec3 new_velocity;
        velocity.RS_scale(1.0f / frame_seconds);
        collision->RS_prepareSearch();
        collision->RS_move(&transform, &velocity, frame_seconds, &new_position, &new_velocity);
        RS_changeTransform() = *place;
        RS_changeTransform().position = new_position;
        if (RS_isNear(new_velocity, zero_vector)) {
            RS_changeTransform().velocity = zero_vector;
            RS_changeTransform().speed = 0.0f;
        } else {
            RS_changeTransform().velocity = new_velocity;
            RS_changeTransform().speed = RS_vec3Length(&new_velocity);
        }
        if (!(flags & OBJECT_UPDATING))
            RS_applyTransform();
    }
}

// The bomb on Ralltiir explodes: it tells the bridge or other thing that it has hit, hurts everything around it, and runs its script.
void OBJralltiirBombAI::RS_explode(int handle)
{
    PLAYER *player_object = player_manager->RS_getPlayer(player);
    OBJsnowSpeederPlayer *speeder = dynamic_cast<OBJsnowSpeederPlayer *>(player_object);
    WObject *object = RS_handleResolve(handle);
    OBJralltiirBridgeAI *bridge = dynamic_cast<OBJralltiirBridgeAI *>(object);

    if (object && (bridge || RS_objectHasType(object, GRP_AI_TOWCABLE))) {
        TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
        if (target)
            target->RS_bringDown(player_object->RS_getObject()->handle);
    }
    RS_hurtNearby(handle);

    if (l3d_obj) {
        L3DpickupPart *pickup = l3d_obj->RS_getPickupPart();
        if (pickup && pickup->pickup_script)
            RS_scriptRunByHandle(l3d_obj->RS_getAddress(pickup->pickup_script), 1, l3d_obj, WObject::handle);
    }
    RS_eventPlayAtObject(*this, "VFX_ralltiirBombXplo");
    RS_eventPlayAtObject(*this, "generic_big_xplo");
    RS_objectRemove(this);
    speeder->RS_dropBomb();
}

// Hurts what the bomb on Ralltiir has hit, and every other destructible object within 50 of it: the further away, the less. The snow speeder that has
// carried it is spared.
void OBJralltiirBombAI::RS_hurtNearby(int handle)
{
    OBJsnowSpeederPlayer *speeder = dynamic_cast<OBJsnowSpeederPlayer *>(player_manager->RS_getPlayer(player));
    int damage = 1000;
    float radius = 50.0f;
    float radius_squared = radius * radius;
    const Transform &place = RS_seeTransform();
    int speeder_handle = speeder->WObject::handle;
    Message message;
    message.RS_setHit(WObject::handle, speeder->affiliation, speeder_handle, MESSAGE_EXPLOSION, damage, &place.rotation[2], 0);

    R3Object *object = RS_handleToObject(handle);
    if (object)
        RS_objectSendMessage(&message, object);

    message.shot_handle = -1;
    ObjectIterator iterator;
    for (int other = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); other != NO_HANDLE; other = RS_objectIterNext(&iterator)) {
        if (other == speeder_handle || other == WObject::handle || other == handle)
            continue;
        object = RS_handleToObject(other);
        if (!object)
            continue;
        if (RS_modelInstanceExists(object->model_handle)) {
            const Sphere *sphere = object->RS_getSphere();
            Vec3 way;
            way.RS_setDifference(sphere->center, place.position);
            float distance = RS_vec3Length(&way);
            if (distance > 0.00001f) {
                float reach = sphere->radius + radius;
                if (distance < reach) {
                    float share = RS_clamp(reach - distance, 0.0f, reach) / reach;
                    if (share > 0.0f) {
                        message.damage = (int)(damage * share);
                        RS_objectSendMessage(&message, object);
                    }
                }
            } else {
                message.damage = damage;
                RS_objectSendMessage(&message, object);
            }
        } else {
            Vec3 way;
            way.RS_setDifference(object->transform.position, place.position);
            float rest = radius_squared - way.RS_lengthSquared();
            if (rest > 0.0f) {
                message.damage = (int)(damage * (rest / radius_squared));
                if (message.damage > 0)
                    RS_objectSendMessage(&message, object);
            }
        }
    }
}

CLSNhandlerRalltiirBomb::~CLSNhandlerRalltiirBomb()
{
}

// The bomb on Ralltiir hits something: passes it on to the bomb. Returns whether it goes on.
int CLSNhandlerRalltiirBomb::RS_onHit(const Vec3 *movement, const GroundHit *hit, int explodes)
{
    OBJralltiirBombAI *bomb = dynamic_cast<OBJralltiirBombAI *>(RS_handleResolve(object_handle));
    if (bomb)
        return RS_ralltiirBombOnHit(bomb, movement, hit, explodes);
    return 1;
}

// The bomb on Ralltiir has hit something. It explodes in the next frame if that is the bridge or if explodes is set; otherwise it goes on, with a
// trail of dust if it drags over the ground. Returns whether it goes on.
int RS_ralltiirBombOnHit(OBJralltiirBombAI *bomb, const Vec3 *, const GroundHit *hit, int explodes)
{
    if (bomb->has_hit)
        return 0;
    if (!explodes && hit->object_handle != -1) {
        R3Object *object = RS_handleToObject(hit->object_handle);
        if (object) {
            OBJralltiirBridgeAI *bridge = dynamic_cast<OBJralltiirBridgeAI *>(object);
            if (bridge) {
                bomb->has_hit = 1;
                bomb->hit_handle = bridge->WObject::handle;
                return 0;
            }
        }
    }
    if (explodes) {
        bomb->has_hit = 1;
        bomb->hit_handle = hit->object_handle;
        return 0;
    }
    if (hit->kind == HIT_KIND_LANDSCAPE) {
        Transform place;
        RS_transformReset(&place);
        place.position = bomb->transform.position;
        RS_eventPlayAtPlace(&place, "VFX_ralltiirBombDrag");
    }
    return 1;
}

void OBJralltiirBomb::RS_delete()
{
    RS_ralltiirBombFree(this);
    delete this;
}

extern "C" {

// Takes the model away from an object.
void RS_ralltiirBombFree(R3Object *object)
{
    RS_gameObjSetModel(object, 0);
}

}

// Removes the bomb on Ralltiir with its collision handler and its model.
void OBJralltiirBombAI::RS_delete()
{
    if (collision)
        delete collision;
    RS_gameObjSetModel(this, 0);
    delete this;
}

// A player's snow speeder lifts the bomb on Ralltiir: it hangs on his cable from now on, and its script runs.
void RS_ralltiirBombLift(OBJralltiirBombAI *bomb, int player)
{
    OBJsnowSpeederPlayer *speeder = dynamic_cast<OBJsnowSpeederPlayer *>(player_manager->RS_getPlayer(player));
    if (speeder) {
        speeder->RS_takeBomb(bomb->WObject::handle);
        L3DralltiirBomb *l3d_bomb = static_cast<L3DralltiirBomb *>(bomb->l3d_obj);
        bomb->is_lifted = 1;
        bomb->player = player;
        if (l3d_bomb && l3d_bomb->lift_script)
            RS_scriptRunByHandle(l3d_bomb->RS_getAddress(l3d_bomb->lift_script), 1, l3d_bomb, bomb->WObject::handle);
    }
}

// Creates the bomb for the snow speeder on Ralltiir at a place. Returns its handle, or -1.
int RS_ralltiirBombCreate(const Transform *place)
{
    L3Dobject *l3d_obj = RS_l3dAddOfClass(L3D_CLASS_RALLTIIR_BOMB, 0);
    RS_recordPlaceAtObject(l3d_obj, place);
    return RS_objectCreateFromRecord(l3d_obj);
}


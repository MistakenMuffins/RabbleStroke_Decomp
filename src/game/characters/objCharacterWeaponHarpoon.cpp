// The classes OBJcharacterWeaponHarpoon and OBJcharacterWeaponHarpoonPlug.

class type_info;
#pragma implementation "OBJcharacterWeaponHarpoon"
#pragma implementation "OBJcharacterWeaponHarpoonPlug"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/tag_point.h"
#include "player_craft/player_walker.h"

// Where the plug of the harpoon sticks in a walker, seen from the node that it was shot at.
const Vec3 harpoon_plug_offset = VEC3(-0.9f, 0.38f, 0.35f);

// Moves a harpoon gun along with the hand of its owner, then does what comes next: with a target it shoots as soon as it points there, or after a second at the
// latest; when the plug sticks in the walker, it hangs the player at the rope. Moves the plug, too.
void OBJcharacterWeaponHarpoon::RS_moveToHand()
{
    Vec3 place;
    Vec3 way;
    R3Object *object = RS_handleToObject(plug_handle);
    OBJcharacterWeaponHarpoonPlug *plug = object ? dynamic_cast<OBJcharacterWeaponHarpoonPlug *>(object) : 0;
    if (pulls) {
        // While he climbs, the gun is at node 1 of its owner, a little above it, and points the same way whatever his hand does.
        Transform &transform = RS_changeTransform();
        object = RS_handleToObject(owner_handle);
        Matrix34 matrix;
        Matrix34 turn;
        Vec3 hand;
        RS_modelGetNodePosition(&hand, object->model_handle, &object->transform, 1);
        Mtx43ToMtxScaled(&object->transform, matrix);
        matrix[0][3] = hand.u.values[0];
        matrix[1][3] = hand.u.values[1];
        matrix[2][3] = hand.u.values[2];
        RS_mtxFromRotX(turn, -90.0f);
        fn_8003ED90(turn, 0.0f, 0.1f, 0.0f);
        PSMTXConcat(matrix, matrix, turn);
        RS_transformReset(&transform);
        RS_transformFromMtx(&transform, matrix);
        RS_applyTransform();
    } else {
        OBJcharacterWeapon::RS_moveToHand();
    }
    switch (weapon_state) {
    case HARPOON_WAITS:
        if (!has_target || !(object = RS_handleToObject(walker_handle))) {
            aim_time = 0.0f;
            break;
        }
        aim_time += frame_seconds;
        RS_modelGetNodePosition(&place, object->model_handle, &object->transform, part);
        way.RS_setDifference(place, this->transform.position);
        RS_vec3Normalize(&way);
        if (way.RS_dot(this->transform.rotation[2]) >= 0.75f || aim_time >= 1.0f) {
            RS_harpoonPlugShoot(plug, walker_handle, part);
            weapon_state = HARPOON_SHOT;
        }
        break;
    case HARPOON_SHOT:
        RS_modelGetNodePosition(&place, model_handle, &this->transform, 0); // nothing uses it
        if (plug->is_stuck) {
            TAGpoint point;
            object = RS_handleToObject(owner_handle);
            if (!object)
                break;
            PLAYERactor *actor = dynamic_cast<PLAYERactor *>(object);
            point.RS_setTarget(walker_handle, part, harpoon_plug_offset);
            actor->RS_takeRope(point);
            hangs_at_walker = 1;
            weapon_state = HARPOON_STUCK;
            object = RS_handleToObject(walker_handle);
            if (object) {
                OBJaTATAI *atat = dynamic_cast<OBJaTATAI *>(object);
                if (atat)
                    RS_atatSetHarpooned(atat, 1);
            }
        }
        break;
    }
    if (plug)
        plug->RS_update();
}

// A harpoon gun lets go of the walker that its owner hangs at, and the player no longer aims with it.
void RS_harpoonLetGo(OBJcharacterWeaponHarpoon *harpoon)
{
    R3Object *owner = RS_handleToObject(harpoon->owner_handle);
    PLAYER *player = owner ? dynamic_cast<PLAYER *>(owner) : 0;
    PLAYERactor *actor = player ? dynamic_cast<PLAYERactor *>(player) : 0;
    if (harpoon->weapon_state == HARPOON_STUCK) {
        R3Object *walker = RS_handleToObject(harpoon->walker_handle);
        if (walker) {
            OBJaTATAI *atat = dynamic_cast<OBJaTATAI *>(walker);
            if (atat)
                RS_atatSetHarpooned(atat, 0);
        }
    }
    if (harpoon->is_aim_shown) {
        if (player)
            player->RS_setAimPointUsed(0);
        harpoon->is_aim_shown = 0;
    }
    if (harpoon->hangs_at_walker) {
        if (actor)
            actor->RS_letGoOfRope();
        harpoon->hangs_at_walker = 0;
    }
}

// Moves the plug of a harpoon gun for one frame: it sits in the gun, flies to the part of the walker that it was shot at, or sticks there. It follows the
// walker on its way, so it always hits. Without its gun it removes itself.
// BUG: if the walker is removed after the shot, there is no check for that.
void OBJcharacterWeaponHarpoonPlug::RS_update()
{
    R3Object *harpoon = RS_handleToObject(harpoon_handle);
    if (!harpoon) {
        RS_objectRemove(this);
        return;
    }
    Transform &transform = RS_changeTransform();
    Transform place;
    if (!is_shot) {
        RS_modelGetNodeTransform(&place, harpoon->model_handle, &harpoon->transform, 0);
        transform = place;
    } else {
        R3Object *walker = RS_handleToObject(walker_handle);
        RS_modelGetNodeTransform(&place, walker->model_handle, &walker->transform, part);
        place.position.RS_addScaled(place.rotation[0], harpoon_plug_offset.u.values[0]);
        place.position.RS_addScaled(place.rotation[1], harpoon_plug_offset.u.values[1]);
        place.position.RS_addScaled(place.rotation[2], harpoon_plug_offset.u.values[2]);
        if (!is_stuck) {
            Vec3 way;
            way.RS_setDifference(place.position, this->transform.position);
            float distance = RS_vec3Normalize(&way);
            RS_transformAimAxis(&transform, &way, 2);
            float step = speed * frame_seconds;
            if (distance < step) {
                is_stuck = 1;
            } else {
                transform.position.RS_addScaled(transform.rotation[2], step);
                transform.speed = speed;
                transform.velocity.RS_setScaled(transform.rotation[2], speed);
            }
        }
        if (is_stuck) {
            transform = place;
            RS_mtxRotateLocalAxisDeg(&transform, 0, 180.0f);
        }
    }
    RS_applyTransform();
}

OBJcharacterWeaponHarpoon *OBJcharacterWeaponHarpoon::RS_create(int type)
{
    return new OBJcharacterWeaponHarpoon(type);
}

// Deletes a harpoon gun, with its model and the plug at the end of its cable.
void OBJcharacterWeaponHarpoon::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_objectRemoveByHandle(plug_handle);
    delete this;
}

// Sets up a harpoon gun that a character gets, with its plug.
void RS_harpoonInit(OBJcharacterWeaponHarpoon *harpoon, int type)
{
    harpoon->OBJcharacterWeapon::RS_init(type, 0, 0);
    harpoon->has_target = 0;
    harpoon->is_aim_shown = 0;
    harpoon->hangs_at_walker = 0;
    harpoon->pulls = 0;
    harpoon->weapon_state = HARPOON_WAITS;
    OBJcharacterWeaponHarpoonPlug *plug = OBJcharacterWeaponHarpoonPlug::RS_create(harpoon->priority);
    RS_harpoonPlugInit(plug, harpoon->WObject::handle);
    harpoon->plug_handle = plug->WObject::handle;
    harpoon->aim_time = 0.0f;
}

// The angles gun_yaw and gun_pitch of a character that gets a harpoon gun: 150 and -50 degrees.
void RS_harpoonInitAim(OBJcharacterWeaponHarpoon *harpoon, float *yaw, float *pitch)
{
    *yaw = 2.6179938f;
    *pitch = -0.87266463f;
}

// Does nothing. A character with a harpoon gun calls it in each frame, with its gun_yaw and gun_pitch.
void RS_harpoonUpdateAim(OBJcharacterWeaponHarpoon *, float *, float *)
{
}

// Aims a harpoon gun at a part of a walker; it shoots as soon as it points there (OBJcharacterWeaponHarpoon::RS_moveToHand). A player's line for aiming
// points at that part.
void RS_harpoonAimAtWalker(OBJcharacterWeaponHarpoon *harpoon, int walker_handle, int part)
{
    harpoon->walker_handle = walker_handle;
    harpoon->part = part;
    R3Object *owner = RS_handleToObject(harpoon->owner_handle);
    if (owner) {
        PLAYER *player = dynamic_cast<PLAYER *>(owner);
        if (player) {
            TAGpoint aim;
            aim.RS_setTarget(walker_handle, part, zero_vector);
            player->RS_setAimPoint(&aim);
            player->RS_setAimPointUsed(1);
            harpoon->is_aim_shown = 1;
        }
    }
    harpoon->has_target = 1;
}

// The owner of a harpoon gun begins to climb up its rope: a player no longer aims with it.
void RS_harpoonStartClimb(OBJcharacterWeaponHarpoon *harpoon)
{
    R3Object *owner = RS_handleToObject(harpoon->owner_handle);
    if (owner) {
        PLAYER *player = dynamic_cast<PLAYER *>(owner);
        if (player && harpoon->is_aim_shown) {
            player->RS_setAimPointUsed(0);
            harpoon->is_aim_shown = 0;
        }
    }
    harpoon->pulls = 1;
}

// How far a harpoon gun is from its plug, while its owner hangs at the rope. At any other time 100000.
float RS_harpoonGetPlugDistance(OBJcharacterWeaponHarpoon *harpoon)
{
    R3Object *plug;
    if (harpoon->weapon_state != HARPOON_STUCK || !(plug = RS_handleToObject(harpoon->plug_handle)))
        return 100000.0f;
    Vec3 place;
    RS_modelGetNodePosition(&place, harpoon->model_handle, &harpoon->transform, 0);
    return RS_vec3Distance(&place, &plug->transform.position);
}

// The sound of the shot is the same for every kind.
void OBJcharacterWeaponHarpoon::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "player_harpoon_shot");
}

// Draws a harpoon gun, and its cable as a line to the plug, once that has been shot.
void OBJcharacterWeaponHarpoon::RS_draw(int mode)
{
    if (mode == DRAW_NORMAL) {
        RS_modelInstanceDraw(model_handle, 0, 0, matrix, 0, 0.0f, 0);
        if (weapon_state == HARPOON_SHOT || weapon_state == HARPOON_STUCK) {
            R3Object *plug = RS_handleToObject(plug_handle);
            if (plug) {
                Vec3 start;
                RS_modelGetNodePosition(&start, model_handle, &transform, 0);
                RS_lineDraw(&start, &plug->transform.position, 0, 0, 0);
            }
        }
    }
}

OBJcharacterWeaponHarpoonPlug *OBJcharacterWeaponHarpoonPlug::RS_create(int type)
{
    return new OBJcharacterWeaponHarpoonPlug(type);
}

void OBJcharacterWeaponHarpoonPlug::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up the plug of a harpoon gun, which still sits in the gun.
void RS_harpoonPlugInit(OBJcharacterWeaponHarpoonPlug *plug, int harpoon_handle)
{
    plug->harpoon_handle = harpoon_handle;
    plug->is_stuck = 0;
    plug->is_shot = 0;
    RS_transformReset(&plug->RS_changeTransform());
    plug->RS_applyTransform();
    RS_objectSetModelByName(plug, "grndLukesCableHarpoonPlug", 0, 0);
    RS_objectAddType(plug, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(plug, GRP_HARMLESS);
    plug->tree_item = RS_collideAddObject(plug);
    RS_objectFindRooms(plug);
}

// Shoots the plug of a harpoon gun at a part of a walker, if it isn't on its way already.
void RS_harpoonPlugShoot(OBJcharacterWeaponHarpoonPlug *plug, int walker_handle, int part)
{
    if (plug->is_shot)
        return;
    plug->walker_handle = walker_handle;
    plug->part = part;
    plug->speed = 100.0f; // metres per second
    plug->unk_170 = 0.0f;
    plug->start_direction = plug->transform.rotation[2];
    plug->is_shot = 1;
}

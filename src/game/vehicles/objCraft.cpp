// The classes OBJcraftAI, OBJcraft, WPNimperialDrone, OBJimperialDrone, OBJtieCraft and more.

class type_info;
#pragma implementation "OBJcraftAI"
#pragma implementation "WPNimperialDrone"
#pragma implementation "OBJcraft"
#pragma implementation "OBJimperialDrone"
#pragma implementation "OBJrepublicGunship"
#pragma implementation "OBJskiff"
#pragma implementation "OBJtieCraft"
#pragma implementation "OBJsailBarge"
#pragma implementation "OBJskyHopperAI"
#pragma implementation "OBJtieVaderAI"
#pragma implementation "OBJnSFAI"
#pragma implementation "OBJjSFAI"
#pragma implementation "OBJseekerBallAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/impact.h"
#include "globals.h"
#include "objects/object.h"
#include "player/player.h"
#include "vehicles/hangar_craft.h"

// The wings of a TIE break into pieces: for each one a large piece and one to four small ones, which fly away to its side. Only those of a
// TIE that has models for them.
void RS_craftBreakWings(OBJcraft *craft)
{
    if (!craft->RS_getBrokenWingModelName(0))
        return;

    int is_in_space = current_game->in_space;
    const Transform &transform = craft->transform;
    for (int side = 0; side < 2; side++) {
        Vec3 way;
        if (side == 0)
            way = transform.rotation[0];
        else
            way.RS_setNegative(transform.rotation[0]);
        Transform place = transform;

        for (int piece = 0; piece < 2; piece++) {
            int count = piece == 0 ? 1 : RS_randIntRange(1, 4);

            for (int i = 0; i < count; i++) {
                OBJcraftDebris *debris = OBJcraftDebris::RS_create(GRP_AI);

                RS_randDirectionNear(&place.velocity, &way, 30.0f);
                place.velocity.RS_scale(transform.speed * RS_randRange(0.8f, 1.1f));
                place.speed = RS_vec3Length(&place.velocity);
                float seconds = RS_randIntRange(3, 8) * 0.5f;
                const char *model_name = craft->RS_getBrokenWingModelName(piece);
                int has_smoke;
                if (is_in_space)
                    has_smoke = 0;
                else
                    has_smoke = RS_randIntMax(100) < (piece == 0 ? 50 : 30);
                debris->RS_init(&place, model_name, seconds, seconds, is_in_space, has_smoke);
                RS_eventPlayAtObject(*debris, "VFX_craftdebrisFire");
            }
        }
    }
}

template <class SELF, class CRAFT, class MOVE>
OBJcraftAI<SELF, CRAFT, MOVE>::OBJcraftAI(int type) : CRAFT(type), MOVE(this)
{
}

template <> int OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE>::RS_getWeaponKind(void *);
template <> int OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE>::RS_getWeaponKind(void *);

void OBJimperialDroneAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJrepublicGunshipAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJskiffAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJskiffAI, Skiff, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJskyHopperAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJnSFAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJjSFAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJseekerBallAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

void OBJsailBargeAI::RS_initCraftAI(void *unk_record)
{
    OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE> *craft = this;

    craft->RS_init();
    craft->RS_aiInit(unk_record, AI_SETS_ALL, 0);
    craft->weapon.RS_set(craft, -1, unk_record, craft->RS_getWeaponKind(unk_record));
    craft->RS_addWeapon(&craft->weapon);
    RS_modelInstanceUpdatePose(craft->model_handle);
    RS_objectAddType(craft, GRP_DESTRUCTIBLE);
    RS_objectAddType(craft, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(craft) && !RS_objectHasType(craft, GRP_CHASE_CAM))
        RS_objectAddType(craft, GRP_CHASE_CAM);
    craft->tree_item = RS_collideAddObject(craft);
    RS_objectFindRooms(craft);
}

int OBJcraft::RS_getPilotCount()
{
    return 0;
}

int OBJcraft::RS_getPilotNode(int pilot)
{
    return -1;
}

WPNCtrlBase *WPNimperialDrone::RS_getWeapon(int index)
{
    return index == 1 ? static_cast<WPNCtrlBase *>(&rocket) : &laser;
}

unsigned int WPNimperialDrone::RS_getWeaponCount()
{
    return 2;
}

// A ship is set up: it is no wingman.
void OBJcraft::RS_init()
{
    craft_flags = 0;
}

void OBJcraft::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// A ship is destroyed: the usual explosion, and its wings break if it has models for that.
int OBJcraft::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_craftXplo");
    RS_craftBreakWings(this);
    return 1;
}

// A ship takes the damage of a hit: the sound and the effect of that. Nothing makes a sound for flak, and a player's ship has effects of its own.
void OBJcraft::RS_showHit(Message *message)
{
    if (message->type != MESSAGE_FLAK)
        RS_hitPlaySound(message);
    if (RS_objOwnerPlayerIndex(this) >= 0)
        RS_craftStartHitEffects(this, message);
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHit");
}

AIMOVE *OBJcraft::RS_getMove()
{
    return 0;
}

// The effect of an ion weapon on a ship is over: if it roams, two of the numbers for that are as at first again.
void OBJcraft::RS_ionEnded()
{
    AIMOVE *move = RS_getMove();

    if (move && move->free_roaming)
        RS_roamStartDrift(move->free_roaming);
}

// A ship gets a message: its AI takes the damage of the hit if it has one, else the ship itself. Returns the health that is left.
int OBJcraft::RS_handleMessage(Message *message)
{
    AIMOVE *move = RS_getMove();

    if (move)
        return move->RS_takeHit(message, 0);
    return R3Object::RS_handleMessage(message);
}

// The model of a piece of a craft's wings: most craft have none.
const char *OBJcraft::RS_getBrokenWingModelName(int piece)
{
    return 0;
}

// 0 for most; not 0: RS_getFloorHeight does not count (RS_groundGetHeight).
int OBJcraft::RS_hasNoFloorHeight()
{
    return 0;
}

// How high its floor is at this place: 0, most craft carry nobody.
float OBJcraft::RS_getFloorHeight(float, float)
{
    return 0.0f;
}

// Whether this place is on its ramp or inside, if it carries troops.
int OBJcraft::RS_isInside(float, float)
{
    return 0;
}

// Whether its door is open, so that troops can get in or out.
int OBJcraft::RS_isDoorOpen()
{
    return 0;
}

// An ion weapon has switched a ship off: what moves it stops. Always returns 0: it still needs the sparks and the sound of that.
int OBJcraft::RS_ionDisabled(Message *message)
{
    AIMOVE *move = RS_getMove();

    if (move)
        move->RS_slowToStop(message);
    return 0;
}

// Finds where one of the pilots of a ship sits, in the world. Returns result, or 0 if the ship has no pilots or no model.
Transform *RS_craftGetPilotPlace(OBJcraft *ship, Transform *result, int pilot)
{
    if (ship->node_names && ship->model_handle) {
        RS_modelGetNodeTransform(result, ship->model_handle, &ship->transform, ship->RS_getPilotNode(pilot));
        return result;
    }
    return 0;
}

OBJimperialDroneAI *OBJimperialDroneAI::RS_create(int type)
{
    return new OBJimperialDroneAI(type);
}

template <> void OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>::RS_update()
{
    OBJimperialDrone__RS_update(*this);
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>::RS_getMove()
{
    return this;
}

OBJrepublicGunshipAI *OBJrepublicGunshipAI::RS_create(int type)
{
    return new OBJrepublicGunshipAI(type);
}

template <> void OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE>::RS_update()
{
    OBJrepublicGunship__RS_update(*this);
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE>::RS_getMove()
{
    return this;
}

OBJskiffAI *OBJskiffAI::RS_create(int type)
{
    return new OBJskiffAI(type);
}

template <> void OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>::RS_update()
{
    OBJskiff__RS_update(*this);
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>::RS_getMove()
{
    return this;
}

OBJskyHopperAI *OBJskyHopperAI::RS_create(int type)
{
    return new OBJskyHopperAI(type);
}

template <> void OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE>::RS_update()
{
    OBJskyHopper::RS_update();
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE>::RS_getMove()
{
    return this;
}

OBJtieHunterAI *OBJtieHunterAI::RS_create(int type)
{
    return new OBJtieHunterAI(type);
}

template <> void OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

void OBJtieHunterAI::RS_initCraftAI(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, RS_getWeaponKind(unk_record));
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(this) && !RS_objectHasType(this, GRP_CHASE_CAM))
        RS_objectAddType(this, GRP_CHASE_CAM);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

template <> void OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE>::RS_update()
{
    OBJtieHunter::RS_update();
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE>::RS_getMove()
{
    return this;
}

OBJtieVaderAI *OBJtieVaderAI::RS_create(int type)
{
    return new OBJtieVaderAI(type);
}

template <> void OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

void OBJtieVaderAI::RS_initCraftAI(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, RS_getWeaponKind(unk_record));
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    if (dynamic_cast<OBJtieCraft<OBJcraft> *>(this) && !RS_objectHasType(this, GRP_CHASE_CAM))
        RS_objectAddType(this, GRP_CHASE_CAM);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

template <> void OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE>::RS_update()
{
    OBJtieVader::RS_update();
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE>::RS_getMove()
{
    return this;
}

OBJnSFAI *OBJnSFAI::RS_create(int type)
{
    return new OBJnSFAI(type);
}

template <> void OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE>::RS_update()
{
    OBJnSF::RS_update();
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE>::RS_getMove()
{
    return this;
}

OBJjSFAI *OBJjSFAI::RS_create(int type)
{
    return new OBJjSFAI(type);
}

template <> void OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE>::RS_update()
{
    OBJjSF::RS_update();
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE>::RS_getMove()
{
    return this;
}

OBJseekerBallAI *OBJseekerBallAI::RS_create(int type)
{
    return new OBJseekerBallAI(type);
}

template <> void OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE>::RS_update()
{
    OBJseekerBall::RS_update();
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE>::RS_getMove()
{
    return this;
}

OBJsailBargeAI *OBJsailBargeAI::RS_create(int type)
{
    return new OBJsailBargeAI(type);
}

template <> void OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE>::RS_delete()
{
    RS_free();
    delete this;
}

template <> int OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE>::RS_getWeaponKind(void *)
{
    return 0;
}

template <> void OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE>::RS_update()
{
    OBJsailBarge__RS_update(*this);
    RS_aiUpdate(frame_seconds);
}

template <> AIMOVE *OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE>::RS_getMove()
{
    return this;
}

int OBJtieVaderAI::RS_destroyObject(Message *message)
{
    return RS_destroyed(message) == 0;
}

// The weapons that characters hold in their hands: OBJcharacterWeapon and the classes for blasters, rifles, light sabers and grenades. The harpoon has a file
// of its own.

class type_info;
#pragma implementation "OBJcharacterWeaponHansBlaster"
#pragma implementation "OBJcharacterWeaponBasic"
#pragma implementation "OBJcharacterWeapon"
#pragma implementation "OBJcharacterWeaponBlaster"
#pragma implementation "OBJcharacterWeaponSnowTrooperRifle"
#pragma implementation "OBJcharacterWeaponRifle"
#pragma implementation "OBJcharacterWeaponRebelTrooperRifle"
#pragma implementation "OBJcharacterWeaponStormTrooperLongRifle"
#pragma implementation "WPNPlayerLaser"
#pragma implementation "OBJGndBlokeLaser"
#pragma implementation "OBJblasterLaser"
#pragma implementation "OBJcharacterWeaponRebelTrooperBlaster"
#pragma implementation "OBJrifleLaser"
#pragma implementation "OBJcharacterWeaponStunRifle"
#pragma implementation "OBJcharacterWeaponLightSaber"
#pragma implementation "OBJcharacterWeaponGrenadeDummy"
#pragma implementation "OBJgenericStaticInvisible"
#pragma implementation "OBJgeneric"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "tiles/tile_map.h"
#include "weapons/weapon.h"

extern const StunGunParams player_stun_gun_params;
extern const int saber_hit_type; // the object type that it can hit
extern const LaserParams blaster_laser_params;
extern const LaserShotParams blaster_shot_params;
extern const float blaster_laser_aim_limit;
extern const LaserParams rebel_blaster_laser_params;
extern const LaserShotParams rebel_blaster_shot_params;
extern const float rebel_blaster_laser_aim_limit;
extern const LaserParams rifle_laser_params;
extern const LaserShotParams rifle_shot_params;
extern const float rifle_laser_aim_limit;
extern const LaserParams stun_rifle_laser_params;
extern const LaserShotParams stun_rifle_shot_params;
extern const float stun_rifle_laser_aim_limit;
extern const StunGunShotParams stun_rifle_stun_params;

// The shots that light sabers have sent back, none yet.
ShotDeflector saber_shot_deflector;

// What RS_init of all weapons that characters hold begins with: the place, the model (the usual one for the type if no name is given), and the state. The
// weapon belongs to no player yet.
inline void RS_startCharacterWeapon(OBJcharacterWeapon *weapon, int type, const char *model_name)
{
    weapon->weapon_type = type;
    RS_transformReset(&weapon->RS_changeTransform());
    weapon->RS_applyTransform();
    weapon->node_names = &character_weapon_parts;
    if (model_name)
        RS_objectSetModelByName(weapon, model_name, 0, 0);
    else
        RS_objectSetModelByName(weapon, character_weapon_model_names[type], 0, 0);
    weapon->tree_item = RS_collideAddObject(weapon);
    RS_objectFindRooms(weapon);
    RS_objectAddType(weapon, GRP_HARMLESS);
    RS_objectAddType(weapon, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(weapon, GRP_AI);
    weapon->weapon_state = 0;
    weapon->player_laser = 0;
    weapon->holding_player = 0;
    weapon->laser_settings.RS_clear();
    weapon->RS_initWeapons(weapon);
}

// Removes a weapon that a character holds, with the laser of the player who holds it and its settings.
void OBJcharacterWeapon::RS_delete()
{
    if (player_laser) {
        if (player_laser->RS_getPlayer())
            player_laser->RS_getPlayer()->RS_removeWeapon(player_laser);
        delete player_laser;
    }
    laser_settings.RS_delete();
    holding_player = 0;
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Puts a weapon into the hand of the character that holds it: where the node of its model is, moved a little for a light saber, and for others by hold_style
// (0: not moved). Its speed is the part of its owner's that goes the way it points.
void OBJcharacterWeapon::RS_moveToHand()
{
    OBJcharacter *owner = (OBJcharacter *)RS_handleToObject(owner_handle);
    if (!owner)
        return;
    Transform &transform = RS_changeTransform();
    if (!owner->RS_keepsWeaponDirection())
        RS_modelGetNodeTransform(&transform, owner->model_handle, &owner->RS_seeTransform(), node);
    else
        RS_modelGetNodePosition(&this->transform.position, owner->model_handle, &owner->RS_seeTransform(), node);
    if (RS_weaponTypeIsLightSaber(weapon_type)) {
        Vec3 offset;
        offset.u.values[1] = -0.032666f;
        offset.u.values[2] = -0.096668f;
        transform.position.RS_addScaled(transform.rotation[2], offset.u.values[2]);
        transform.position.RS_addScaled(transform.rotation[1], offset.u.values[1]);
        RS_mtxRotateLocalAxisDeg(&transform, 0, -90.0f);
    } else if (weapon_type != OBJcharacterWeapon::WEAPON_TYPE_HARPOON) {
        if (hold_style == 1) {
            float distance = -0.06f;
            transform.position.RS_addScaled(transform.rotation[1], distance);
            if (weapon_type != OBJcharacterWeapon::WEAPON_TYPE_BLASTER && weapon_type != OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER) {
                distance = 0.08f;
                transform.position.RS_addScaled(transform.rotation[2], distance);
            }
        } else if (hold_style == 2) {
            float distance = 0.06f;
            transform.position.RS_addScaled(transform.rotation[1], distance);
            if (weapon_type != OBJcharacterWeapon::WEAPON_TYPE_BLASTER && weapon_type != OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER) {
                distance = 0.08f;
                transform.position.RS_addScaled(transform.rotation[2], distance);
            }
        }
    }
    float part = transform.rotation[2].RS_dot(owner->transform.rotation[2]);
    transform.velocity.RS_setScaled(owner->RS_seeTransform().velocity, part);
    transform.speed = owner->RS_seeTransform().speed * part;
    RS_applyTransform();
}

inline int RS_throwsGrenade(const OBJcharacter *character) { return character->throw_state != THROW_NONE; }

// Draws the weapon in the hand of a character. It is not drawn while a camera shot shows what its player does, while his object is not shown, or
// while he throws a grenade.
void OBJcharacterWeapon::RS_draw(int mode)
{
    if (holding_player) {
        if (RS_playerStateGet(&holding_player->player_state) == PLAYER_IN_SHOT && holding_player->shot_state == PLAYER_SHOT_ANIMATION)
            return;
        if (!holding_player->RS_isVisible())
            return;
    }
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner) {
        OBJcharacter *character = dynamic_cast<OBJcharacter *>(owner);
        if (character && RS_throwsGrenade(character) && character->throw_state > THROW_WAITING)
            return;
    }
    RS_objectDrawModel(*this, mode, model_handle);
}

OBJcharacterWeaponBlaster *OBJcharacterWeaponBlaster::RS_create(int type)
{
    return new OBJcharacterWeaponBlaster(type);
}

// Sets up a blaster that a character holds, and how much damage its laser does.
void OBJcharacterWeaponBlaster::RS_init(int type, const Vec3 *, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
    RS_getWeapon(0)->RS_setDamage(10);
}

// The laser that a player gets with a blaster in his hand: gives it its settings. On foot its shots are slower: 200 metres per second, else 300.
int OBJcharacterWeaponBlaster::RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot)
{
    laser_settings.damages = new WPNPlayerLaser::LevelDamages;
    WPNPlayerLaser::LevelDamages damages = {{{2, 2, 5}, {3, 3, 6}, {3, 3, 6}, {3, 3, 6}}};
    *laser_settings.damages = damages;
    if (player->is_on_foot == 1)
        laser_settings.settings = new WPNPlayerLaser::PARABase(laser_settings.damages, 200.0f, 3000.0f, 50.0f, 15.0f, 2000.0f, 7.62f, 0.06f, -1.0f,
                                                               1.0f, 2.5f, 0.9f, 0.95f);
    else
        laser_settings.settings = new WPNPlayerLaser::PARABase(laser_settings.damages, 300.0f, 3000.0f, 50.0f, 15.0f, 2000.0f, 7.62f, 0.06f, -1.0f,
                                                               1.0f, 2.5f, 0.9f, 0.95f);
    laser_settings.RS_setLevelSettings();
    laser_settings.target_types = new int[2]; // the second one, for the end of the list, is never set; a WPNPlayerLaser only looks whether there is a list
    laser_settings.target_types[0] = hand_laser_target_types[0];
    RS_ownerSetWeaponSlot(player, slot, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, laser_settings.level_settings->levels);
    RS_playerLaserSetTargetTypes(laser, laser_settings.target_types);
    RS_objectSetOwnerPlayer(this, player->player);
    return 1;
}

OBJcharacterWeaponRebelTrooperBlaster *OBJcharacterWeaponRebelTrooperBlaster::RS_create(int type)
{
    return new OBJcharacterWeaponRebelTrooperBlaster(type);
}

// Like OBJcharacterWeaponBlaster::RS_init.
void OBJcharacterWeaponRebelTrooperBlaster::RS_init(int type, const Vec3 *, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
    RS_getWeapon(0)->RS_setDamage(10);
}

OBJcharacterWeaponRifle *OBJcharacterWeaponRifle::RS_create(int type)
{
    return new OBJcharacterWeaponRifle(type);
}

// Like OBJcharacterWeaponBlaster::RS_init.
void OBJcharacterWeaponRifle::RS_init(int type, const Vec3 *, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
    RS_getWeapon(0)->RS_setDamage(10);
}

// The laser that a player gets with a rifle in his hand: gives it its settings. On a tauntaun he fires more slowly.
int OBJcharacterWeaponRifle::RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot)
{
    laser_settings.damages = new WPNPlayerLaser::LevelDamages;
    WPNPlayerLaser::LevelDamages damages = {{{2, 2, 5}, {3, 3, 6}, {3, 3, 6}, {3, 3, 6}}};
    *laser_settings.damages = damages;
    if (player->type == PLAYER::PLAYER_TYPE_TAUNTAUN)
        laser_settings.settings = new WPNPlayerLaser::PARABase(laser_settings.damages, 200.0f, 3000.0f, 50.0f, 5.0f, 2000.0f, 7.62f, 0.022499999f,
                                                               0.17f, 1.0f, 2.5f, 0.9f, 0.95f);
    else
        laser_settings.settings = new WPNPlayerLaser::PARABase(laser_settings.damages, 200.0f, 3000.0f, 50.0f, 5.0f, 2000.0f, 7.62f, 0.022499999f,
                                                               0.089999996f, 1.0f, 2.5f, 0.9f, 0.95f);
    laser_settings.RS_setLevelSettings();
    laser_settings.target_types = new int[2]; // the second one, for the end of the list, is never set; a WPNPlayerLaser only looks whether there is a list
    laser_settings.target_types[0] = hand_laser_target_types[0];
    RS_ownerSetWeaponSlot(player, slot, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, laser_settings.level_settings->levels);
    RS_playerLaserSetTargetTypes(laser, laser_settings.target_types);
    laser->RS_setLeadsTarget(1);
    RS_objectSetOwnerPlayer(this, player->player);
    return 1;
}

// A player gets a rifle: makes the laser that he fires then, and gives it its ammo. On a tauntaun that never runs out. In slot 1 it is fired with the first
// button, not with the second.
WPNPlayerBase *OBJcharacterWeaponRifle::RS_giveToPlayer(PLAYER *player, OBJcharacter *, int slot)
{
    holding_player = player;
    RS_ownerSetWeaponSlot(player, slot, 0, slot);
    WPNPlayerLaser *laser = new WPNPlayerLaser(*this, 0, -1, player);
    RS_setupPlayerLaser(laser, player, slot);
    if (slot == 1)
        laser->is_second_trigger = 0;
    player_laser = laser;
    if (holding_player && holding_player->type == PLAYER::PLAYER_TYPE_TAUNTAUN) {
        RS_setAmmo(0, unlimited_ammo);
    } else {
        int ammo = RS_getFoundAmmo();
        if (ammo == -1)
            ammo = 99;
        RS_setAmmo(0, ammo);
    }
    return player_laser;
}

inline int RS_atLeast(int value, int least)
{
    if (value < least)
        value = least;
    return value;
}

// A rifle gets ammo: so much more, but not over 99, or exactly that much. -1: as much as one that a player finds, but at least 10. On a tauntaun it never runs
// out.
void OBJcharacterWeaponRifle::RS_addAmmo(int amount, int is_new_amount)
{
    if (holding_player && holding_player->type == PLAYER::PLAYER_TYPE_TAUNTAUN) {
        RS_setAmmo(0, unlimited_ammo);
        return;
    }
    float ammo;
    if (amount == -1) {
        ammo = RS_atLeast(RS_getFoundAmmo(), 10);
    } else if (is_new_amount) {
        ammo = amount;
    } else {
        ammo = amount + RS_getAmmo(0);
        if (ammo > 99.0f)
            ammo = 99.0f;
    }
    RS_setAmmo(0, ammo);
}

// Sets up a stun rifle that a character holds, and how much damage its laser does.
void OBJcharacterWeaponStunRifle::RS_init(int type, const Vec3 *, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
    player_stun_gun = 0;
    RS_getWeapon(0)->RS_setDamage(10);
}

// The laser and the stun gun that a player gets with a stun rifle in his hand: gives them their settings.
int OBJcharacterWeaponStunRifle::RS_setupPlayerLaser(WPNPlayerLaser *laser, PLAYER *player, int slot)
{
    laser_settings.damages = new WPNPlayerLaser::LevelDamages;
    WPNPlayerLaser::LevelDamages damages = {{{2, 2, 5}, {3, 3, 6}, {3, 3, 6}, {3, 3, 6}}};
    *laser_settings.damages = damages;
    laser_settings.settings = new WPNPlayerLaser::PARABase(laser_settings.damages, 200.0f, 3000.0f, 50.0f, 5.0f, 2000.0f, 7.62f, 0.022499999f,
                                                           0.089999996f, 1.0f, 2.5f, 0.9f, 0.95f);
    laser_settings.RS_setLevelSettings();
    laser_settings.target_types = new int[2]; // the second one, for the end of the list, is never set; a WPNPlayerLaser only looks whether there is a list
    laser_settings.target_types[0] = hand_laser_target_types[0];
    RS_ownerSetWeaponSlot(player, slot, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, laser_settings.level_settings->levels);
    RS_playerLaserSetTargetTypes(laser, laser_settings.target_types);
    RS_ownerSetWeaponSlot(player, 1, player_stun_gun, 2);
    RS_playerStunGunSetSettings(player_stun_gun, &player_stun_gun_params);
    RS_objectSetOwnerPlayer(this, player->player);
    return 1;
}

// A player gets a stun rifle: makes the laser and the stun gun that he fires then, and gives it its ammo. The buttons are as for a rifle.
WPNPlayerBase *OBJcharacterWeaponStunRifle::RS_giveToPlayer(PLAYER *player, OBJcharacter *, int slot)
{
    holding_player = player;
    RS_ownerSetWeaponSlot(player, slot, 0, slot);
    WPNPlayerLaser *laser = new WPNPlayerLaser(*this, 0, -1, player);
    player_stun_gun = new WPNPlayerStunGun(this, player, 0);
    RS_setupPlayerLaser(laser, player, slot);
    if (slot == 1)
        laser->is_second_trigger = 0;
    player_laser = laser;
    laser->RS_setLeadsTarget(1);
    int ammo = RS_getFoundAmmo();
    if (ammo == -1)
        ammo = 99;
    RS_setAmmo(0, ammo);
    return player_laser;
}

// Sets up a light saber that a character holds, and creates its blade, which is off at first. With a weapon_vector the character begins with the pose for
// drawing it, else with that for resting.
void OBJcharacterWeaponLightSaber::RS_init(int type, const Vec3 *weapon_vector, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
    LightSaberParams blue;
    blue = (LightSaberParams){2, 0.0f, 0.03f, 1.61f, 0.55f, &transform};
    LightSaberParams green;
    green = (LightSaberParams){0, 0.0f, 0.03f, 1.61f, 0.55f, &transform};
    WPNLightSaber *blade = WPNLightSaber::RS_create(priority);
    if (type == OBJcharacterWeapon::WEAPON_TYPE_SABER_1)
        blade->RS_init(&blue);
    else
        blade->RS_init(&green);
    blade->RS_applyTransform();
    blade_handle = blade->handle;
    length = 0.0f;
    wanted_length = 0.9f;
    cut_walker_handle = NO_HANDLE;
    arm_angle = 0.0f;
    if (!weapon_vector)
        RS_rest();
    else
        RS_takeOut();
}

// Updates a light saber that a character holds: in some states of a blow, while it is drawn, and in every strike of its owner, it hits what the blade touches.
// It does not hurt the rebels' side.
void OBJcharacterWeaponLightSaber::RS_update()
{
    if (!RS_handleToObject(owner_handle))
        RS_objectRemove(this);
    RS_weaponsUpdate(*this);
    if (length > 0.4f) {
        bool can_hit = false;
        if (weapon_state == SABER_COMBO_1_SWUNG || weapon_state == SABER_COMBO_2_SWUNG || weapon_state == SABER_STRIKES_FALLING
            || weapon_state == SABER_STRIKE_SWUNG || weapon_state == SABER_STRIKE_FOLLOWS || weapon_state == SABER_IS_DRAWN) {
            can_hit = true;
        } else {
            OBJcharacter *owner = (OBJcharacter *)RS_handleToObject(owner_handle);
            if (owner && owner->RS_isStriking())
                can_hit = true;
        }
        if (can_hit) {
            GroundHit hit;
            int hidden_handles[3];
            hidden_handles[0] = WObject::handle;
            hidden_handles[1] = owner_handle;
            hidden_handles[2] = cut_walker_handle;
            if (RS_collideSweep(&transform.position, &transform.rotation[2], length, 0.29999998f, RAY_USUAL, &hit, &saber_hit_type, 1, hidden_handles,
                                cut_walker_handle != NO_HANDLE ? 3 : 2)) {
                if (hit.RS_isTree() && !RS_isStriking())
                    return;
                R3Object *object = hit.RS_getObject();
                if (object && object->affiliation != SIDE_REBEL) {
                    if (!dynamic_cast<OBJgenericStaticInvisible<OBJgeneric<R3Object>, AI> *>(object))
                        RS_eventPlayAtPlace(&transform, "player_lightsaber_hit");
                    Message message;
                    message.RS_setHit(WObject::handle, 0, owner_handle, MESSAGE_CLOSE_HIT, 20, 0, &hit);
                    RS_objectSendMessage(&message, object);
                }
            }
        }
    }
}

// Puts a light saber into the hand of its owner, and its blade with it.
void OBJcharacterWeaponLightSaber::RS_moveToHand()
{
    OBJcharacterWeapon::RS_moveToHand();
    R3Object *blade = RS_handleToObject(blade_handle);
    if (blade) {
        Transform &transform = blade->RS_changeTransform();
        transform = this->transform;
        transform.position.RS_addScaled(transform.rotation[2], 0.1f);
        blade->RS_applyTransform();
    }
}

// Moves the arm that holds a light saber, which gets its seven angles here (see RS_saberMoveArm), and starts the next pose when it is there. Also makes the
// blade longer or shorter, by 8 metres in a second.
void RS_saberUpdateArm(OBJcharacterWeaponLightSaber *saber, float *angle_0, float *angle_1, float *angle_2, float *angle_3, float *angle_4,
                       float *angle_5, float *angle_6)
{
    unsigned char is_there = RS_saberMoveArm(saber, angle_0, angle_1, angle_2, angle_3, angle_4, angle_5, angle_6);
    if (is_there) {
        switch (saber->weapon_state) {
        case SABER_STRIKE_RAISED:
            RS_saberSwing(saber);
            RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            break;
        case SABER_STRIKE_SWUNG:
            RS_saberFollowThrough(saber);
            RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            break;
        case SABER_NEXT_STRIKE_RAISED:
            RS_saberSwingAgain(saber);
            RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            break;
        case SABER_IS_PUT_AWAY:
            saber->weapon_state = SABER_OFF;
            RS_eventTurnOffAtObject(*saber, "player_lightsaber_engine");
            RS_eventPlayAtObject(*saber, "player_lightsaber_off");
            break;
        case SABER_COMBO_1_RAISED:
            saber->RS_swingComboFirst();
            RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            break;
        case SABER_COMBO_1_SWUNG:
            if (saber->strike != 0) {
                saber->RS_raiseComboSecond();
                RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            } else {
                saber->RS_rest();
            }
            break;
        case SABER_COMBO_2_RAISED:
            saber->RS_swingComboSecond();
            RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            break;
        case SABER_COMBO_2_SWUNG:
            if (saber->strike != 1) {
                saber->RS_raiseComboThird();
                RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            } else {
                saber->RS_rest();
            }
            break;
        case SABER_COMBO_3_RAISED:
            saber->RS_swingComboThird();
            RS_eventPlayAtPlace(&saber->transform, "player_lightsaber_wave");
            break;
        case SABER_IS_DRAWN:
            saber->RS_rest();
            break;
        case SABER_STRIKE_FOLLOWS:
        case SABER_NEXT_STRIKE_SWUNG:
        case SABER_COMBO_3_SWUNG:
            saber->RS_rest();
            break;
        case SABER_WAITS_TO_FALL: {
            OBJcharacter *owner = (OBJcharacter *)RS_handleToObject(saber->owner_handle);
            if (owner->rise_speed < 0.0f && owner->transform.position.u.values[1] < owner->ground_height + 1.0f)
                saber->RS_strikeFalling();
            break;
        }
        case SABER_STRIKES_FALLING:
            saber->RS_rest();
            break;
        case SABER_OFF:
        case SABER_RESTS:
            break;
        }
    }
    if (saber->length != saber->wanted_length) {
        float step = frame_seconds * 8.0f;
        if (saber->length < saber->wanted_length) {
            saber->length += step;
            if (saber->length > saber->wanted_length)
                saber->length = saber->wanted_length;
        } else {
            saber->length -= step;
            if (saber->length < saber->wanted_length)
                saber->length = saber->wanted_length;
        }
        WPNLightSaber *blade = (WPNLightSaber *)RS_handleToObject(saber->blade_handle);
        if (blade)
            blade->length = saber->length;
    }
}

// Finds out where a place is, seen from a light saber: right, ahead or left, and up, straight or down. Ahead and straight are up to half as far to the side or
// up as it is ahead. With has_simple_saber_strikes it always is ahead and down.
void RS_saberFindStrikeSide(OBJcharacterWeaponLightSaber *saber, const Vec3 *place)
{
    if (!current_game->has_simple_saber_strikes) {
        saber->strike_side = 0;
        float heading = RS_transformGetHeading(&saber->transform);
        saber->strike_way.RS_setDifference(*place, saber->transform.position);
        RS_rotateAroundAxisDeg(saber->strike_way, saber->strike_way, y_vector, heading * 57.29578f);
        RS_vec3Normalize(&saber->strike_way);
        if (RS_abs(saber->strike_way.u.values[0]) > saber->strike_way.u.values[2] * 0.5f) {
            if (saber->strike_way.u.values[0] > 0.0f)
                saber->strike_side |= STRIKE_AT_LEFT;
            else
                saber->strike_side |= STRIKE_AT_RIGHT;
        } else {
            saber->strike_side |= STRIKE_AT_FRONT;
        }
        if (RS_abs(saber->strike_way.u.values[1]) > saber->strike_way.u.values[2] * 0.5f) {
            if (saber->strike_way.u.values[1] > 0.0f)
                saber->strike_side |= STRIKE_AT_TOP;
            else
                saber->strike_side |= STRIKE_AT_BOTTOM;
        } else {
            saber->strike_side |= STRIKE_AT_MIDDLE;
        }
    } else {
        saber->strike_side = STRIKE_AT_FRONT | STRIKE_AT_BOTTOM;
    }
}

// The second half of a blow with a light saber: the arm goes to the side where the place is that it strikes at. This and the functions like it set the pose
// that the arm moves to: the angles, which are in radians and in the order of RS_saberMoveArm, and the state that goes with it.
void RS_saberSwing(OBJcharacterWeaponLightSaber *saber)
{
    if (saber->strike_side & STRIKE_AT_FRONT) {
        saber->pose[0] = 0.0f;
        saber->pose[1] = RS_randRange(-0.6981317f, 0.0f);
        saber->pose[2] = 0.0f;
        saber->pose[3] = 0.0f;
        saber->pose[4] = 0.0f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = RS_randRange(-1.3962634f, -1.0471976f);
    } else if (saber->strike_side & STRIKE_AT_RIGHT) {
        saber->pose[0] = RS_randRange(-0.87266463f, -0.5235988f);
        saber->pose[1] = RS_randRange(-0.6981317f, 0.0f);
        saber->pose[2] = 0.0f;
        saber->pose[3] = 0.0f;
        saber->pose[4] = 0.0f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    } else {
        saber->pose[0] = 0.34906584f;
        saber->pose[1] = -0.6981317f;
        saber->pose[2] = -1.0471976f;
        saber->pose[3] = 0.17453292f;
        saber->pose[4] = 0.0f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    }
    saber->pose_speed = 20.943951f;
    saber->weapon_state = SABER_STRIKE_SWUNG;
    saber->wanted_length = 0.9f;
}

// After a blow with a light saber the arm goes on a little. The numbers are angles in radians.
void RS_saberFollowThrough(OBJcharacterWeaponLightSaber *saber)
{
    if (saber->strike_side & STRIKE_AT_FRONT) {
        saber->pose[0] = 0.17453292f;
        saber->pose[1] = -0.87266463f;
        saber->pose[2] = -0.87266463f;
        saber->pose[3] = 0.6981317f;
        saber->pose[4] = 0.0f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    } else if (saber->strike_side & STRIKE_AT_RIGHT) {
        saber->pose[0] = -0.6981317f;
        saber->pose[1] = -1.0471976f;
        saber->pose[2] = 0.0f;
        saber->pose[3] = 0.0f;
        saber->pose[4] = 0.0f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    } else {
        saber->pose[0] = 0.34906584f;
        saber->pose[1] = -1.0471976f;
        saber->pose[2] = -1.0471976f;
        saber->pose[3] = 0.17453292f;
        saber->pose[4] = 0.0f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    }
    saber->pose_speed = 20.943951f;
    saber->weapon_state = SABER_STRIKE_FOLLOWS;
    saber->wanted_length = 0.9f;
}

// The second half of the next blow with a light saber. The numbers are angles in radians.
void RS_saberSwingAgain(OBJcharacterWeaponLightSaber *saber)
{
    if (saber->strike_side & STRIKE_AT_FRONT) {
        saber->pose[0] = -1.0471976f;
        saber->pose[1] = 0.0f;
        saber->pose[2] = 0.0f;
        saber->pose[3] = 0.0f;
        saber->pose[4] = -1.5707964f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    } else if (saber->strike_side & STRIKE_AT_RIGHT) {
        saber->pose[0] = -1.9198622f;
        saber->pose[1] = 0.0f;
        saber->pose[2] = 0.0f;
        saber->pose[3] = 0.0f;
        saber->pose[4] = -1.5707964f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    } else {
        saber->pose[0] = 0.17453292f;
        saber->pose[1] = 1.5707964f;
        saber->pose[2] = -0.87266463f;
        saber->pose[3] = 0.0f;
        saber->pose[4] = -1.9198622f;
        saber->pose[5] = 0.0f;
        saber->pose[6] = -1.2217305f;
    }
    saber->pose_speed = 20.943951f;
    saber->weapon_state = SABER_NEXT_STRIKE_SWUNG;
    saber->wanted_length = 0.9f;
}

// Moves the arm that holds a light saber towards the pose of the saber for one frame, all angles at the same time so that they get there together.
// Returns whether it is there. The angles are those of the right shoulder around z, y and x, of the elbow, and of the wrist around x, y and z. In a pose the
// first one is a quarter turn less than in the arm.
int RS_saberMoveArm(OBJcharacterWeaponLightSaber *saber, float *angle_0, float *angle_1, float *angle_2, float *angle_3, float *angle_4,
                    float *angle_5, float *angle_6)
{
    float ways[7];
    float angles[7];
    int is_there = true;
    angles[0] = *angle_0 - 1.5707964f;
    angles[1] = *angle_1;
    angles[2] = *angle_2;
    angles[3] = *angle_3;
    angles[4] = *angle_4;
    angles[5] = *angle_5;
    angles[6] = *angle_6;
    float step = saber->pose_speed * frame_seconds;
    float length = 0.0f;
    int i;
    for (i = 0; i < 7; i++) {
        ways[i] = RS_abs(RS_angleDistance(angles[i], saber->pose[i]));
        length += ways[i] * ways[i];
    }
    length = RS_sqrt(length);
    if (length == 0.0f)
        length = 1.0f;
    for (i = 0; i < 7; i++) {
        angles[i] = RS_angleStepSigned(angles[i], saber->pose[i], step * ways[i] / length);
        if (angles[i] != saber->pose[i])
            is_there = false;
    }
    saber->arm_angle = angles[0];
    *angle_0 = angles[0] + 1.5707964f;
    *angle_1 = angles[1];
    *angle_2 = angles[2];
    *angle_3 = angles[3];
    *angle_4 = angles[4];
    *angle_5 = angles[5];
    *angle_6 = angles[6];
    return is_there;
}

// The first half of a blow. The numbers are angles in radians.
inline void OBJcharacterWeaponLightSaber::RS_strike()
{
    pose[0] = -1.7453293f;
    pose[1] = RS_randRange(-0.34906584f, 0.34906584f);
    pose[2] = 0.0f;
    pose[3] = RS_randRange(1.2217305f, 1.9198622f);
    pose[4] = 1.5707964f;
    pose[5] = 0.0f;
    pose[6] = RS_randRange(0.0f, 0.5235988f);
    pose_speed = 15.707963f;
    weapon_state = SABER_STRIKE_RAISED;
    wanted_length = 0.9f;
}

// The first half of the next blow, if the arm is still on the other side.
inline void OBJcharacterWeaponLightSaber::RS_strikeAgain()
{
    pose[0] = 0.17453292f;
    pose[1] = -0.87266463f;
    pose[2] = -0.87266463f;
    pose[3] = 0.6981317f;
    pose[4] = -1.9198622f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 15.707963f;
    weapon_state = SABER_NEXT_STRIKE_RAISED;
    wanted_length = 0.9f;
}

// A character strikes at a place with its light saber: from above, or, if the arm is still on the other side from the last blow, straight back. While a
// blow is still going on, this only tells the player's other weapons that it wants to.
void RS_saberStrikeAt(OBJcharacterWeaponLightSaber *saber, const Vec3 *place)
{
    if (saber->weapon_state == SABER_IS_PUT_AWAY || saber->weapon_state == SABER_RESTS) {
        if (saber->holding_player)
            RS_ownerBroadcastWeaponEvent(saber->holding_player, WEAPON_EVENT_FIRED, 0);
        if (!current_game->has_simple_saber_strikes) {
            if (saber->arm_angle > 0.0f) {
                RS_saberFindStrikeSide(saber, place);
                saber->RS_strikeAgain();
            } else {
                RS_saberFindStrikeSide(saber, place);
                saber->RS_strike();
            }
        } else {
            RS_saberFindStrikeSide(saber, place);
            saber->RS_strike();
        }
    } else if (saber->holding_player) {
        RS_ownerBroadcastWeaponEvent(saber->holding_player, WEAPON_EVENT_ROCKET_BUTTON, 0);
    }
}

// Raises the arm for the first blow of a combination. The numbers are angles in radians.
inline void OBJcharacterWeaponLightSaber::RS_raiseComboFirst()
{
    pose[0] = -1.5707964f;
    pose[1] = 0.31415927f;
    pose[2] = 1.5707964f;
    pose[3] = 1.5707964f;
    pose[4] = 0.31415927f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 15.707963f;
    weapon_state = SABER_COMBO_1_RAISED;
    wanted_length = 0.9f;
}

// The first half of the blow from a jump: it goes on when he comes down.
inline void OBJcharacterWeaponLightSaber::RS_waitToFall()
{
    pose[0] = -0.5026548f;
    pose[1] = 1.3264502f;
    pose[2] = 1.1938052f;
    pose[3] = 0.94247776f;
    pose[4] = -1.1868238f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 15.707963f;
    weapon_state = SABER_WAITS_TO_FALL;
    wanted_length = 0.9f;
}

// Raises the arm for the third blow of a combination.
void OBJcharacterWeaponLightSaber::RS_raiseComboThird()
{
    pose[0] = -0.5026548f;
    pose[1] = 1.3264502f;
    pose[2] = 1.1938052f;
    pose[3] = 0.94247776f;
    pose[4] = -1.1868238f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 15.707963f;
    weapon_state = SABER_COMBO_3_RAISED;
    wanted_length = 0.9f;
}

// Raises the arm for the second blow of a combination.
void OBJcharacterWeaponLightSaber::RS_raiseComboSecond()
{
    pose[0] = 0.2443461f;
    pose[1] = 0.31415927f;
    pose[2] = 0.0f;
    pose[3] = 0.69115037f;
    pose[4] = -1.3823007f;
    pose[5] = 0.0f;
    pose[6] = -0.56548673f;
    pose_speed = 15.707963f;
    weapon_state = SABER_COMBO_2_RAISED;
    wanted_length = 0.9f;
}

// Starts one of the blows of a light saber combination: 0 to 2 follow each other, 3 is the one from a jump. The next one only comes if strike of the saber was
// raised meanwhile (PLAYERactor::RS_strikeWithSaber). While a blow is still going on, this only tells the player's other weapons that he wants to.
void RS_saberStartCombo(OBJcharacterWeaponLightSaber *saber, int strike)
{
    if (saber->weapon_state == SABER_IS_PUT_AWAY || saber->weapon_state == SABER_RESTS) {
        if (saber->holding_player)
            RS_ownerBroadcastWeaponEvent(saber->holding_player, WEAPON_EVENT_FIRED, 0);
        saber->strike = strike;
        if (strike == 0)
            saber->RS_raiseComboFirst();
        else if (strike == 1)
            saber->RS_raiseComboSecond();
        else if (strike == 2)
            saber->RS_raiseComboThird();
        else if (strike == 3)
            saber->RS_waitToFall();
    } else if (saber->holding_player) {
        RS_ownerBroadcastWeaponEvent(saber->holding_player, WEAPON_EVENT_ROCKET_BUTTON, 0);
    }
}

int WPNPlayerLaser::PARABase::RS_isSalvo()
{
    return 0;
}

// A weapon that a character holds does not belong to a player any more.
void OBJcharacterWeapon::RS_takeFromPlayer()
{
    holding_player = 0;
}

void OBJcharacterWeapon::RS_addAmmo(int, int)
{
}

void OBJcharacterWeapon::RS_playWeaponSound(int, void *, int)
{
}

// Sets up a blaster that a character holds.
void OBJcharacterWeaponBlaster::RS_initOwnType(const Vec3 *weapon_vector, const char *model_name)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_BLASTER, weapon_vector, model_name);
}

int OBJcharacterWeaponBlaster::RS_shootsFromModel()
{
    return 1;
}

void OBJcharacterWeaponRebelTrooperBlaster::RS_initOwnType(const Vec3 *weapon_vector)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER, weapon_vector, 0);
}

int OBJcharacterWeaponRebelTrooperBlaster::RS_shootsFromModel()
{
    return 1;
}

void OBJcharacterWeaponRifle::RS_initOwnType(const Vec3 *weapon_vector)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_RIFLE, weapon_vector, 0);
}

int OBJcharacterWeaponRifle::RS_shootsFromModel()
{
    return 1;
}

OBJcharacterWeaponSnowTrooperRifle::OBJcharacterWeaponSnowTrooperRifle(int type) : OBJcharacterWeaponRifle(type)
{
}

void OBJcharacterWeaponSnowTrooperRifle::RS_initOwnType(const Vec3 *weapon_vector)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_SNOW_TROOPER, weapon_vector, 0);
}

OBJcharacterWeaponRebelTrooperRifle::OBJcharacterWeaponRebelTrooperRifle(int type) : OBJcharacterWeaponRifle(type)
{
}

void OBJcharacterWeaponRebelTrooperRifle::RS_initOwnType(const Vec3 *weapon_vector)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_REBEL_TROOPER, weapon_vector, 0);
}

OBJcharacterWeaponStormTrooperLongRifle::OBJcharacterWeaponStormTrooperLongRifle(int type) : OBJcharacterWeaponRifle(type)
{
}

void OBJcharacterWeaponStormTrooperLongRifle::RS_initOwnType(const Vec3 *weapon_vector)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_STORM_TROOPER, weapon_vector, 0);
}

// Constructor of the rifle that also has a stun gun, as its third weapon.
OBJcharacterWeaponStunRifle::OBJcharacterWeaponStunRifle(int type) : OBJcharacterWeapon(type), laser(this, 0), stun_gun(this, 2)
{
}

void OBJcharacterWeaponStunRifle::RS_initOwnType(const Vec3 *weapon_vector)
{
    RS_init(OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE, weapon_vector, 0);
}

int OBJcharacterWeaponStunRifle::RS_shootsFromModel()
{
    return 1;
}

int OBJcharacterWeaponLightSaber::RS_shootsFromModel()
{
    return 0;
}

int OBJcharacterWeaponGrenadeDummy::RS_shootsFromModel()
{
    return 0;
}

// How much ammo a weapon has that a player gets: any number from found_ammo_1 to found_ammo_2. If only the first one is set, just
// that; -1 if it is not set.
int RS_foundAmmoChoose()
{
    return RS_getFoundAmmo();
}

// The model that such a weapon usually has.
const char *RS_weaponTypeGetModelName(int type)
{
    return character_weapon_model_names[type];
}

// RS_setOwner of the laser of a small figure or of a weapon that a character holds: also finds out whether the owner is a character.
void OBJGndBlokeLaser::RS_setOwner(R3Object *owner)
{
    if (owner && dynamic_cast<OBJcharacter *>(owner))
        is_character = 1;
    else
        is_character = 0;
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

// Puts back the settings of the laser of a small figure or of a hand weapon.
void OBJGndBlokeLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    fire_mode = 0;
}

inline void RS_useAmmo(WPNCtrlBase *weapon, float amount)
{
    if (weapon->ammo != unlimited_ammo)
        weapon->ammo -= amount;
}

// Fires the laser of a small figure or of a hand weapon, always from its first muzzle. It uses up one of its ammo.
int OBJGndBlokeLaser::RS_fire()
{
    switch (fire_mode) {
    case 0:
    case 1:
    case 2:
        RS_laserSetMuzzle(this, 0);
        RS_useAmmo(this, 1.0f);
        return RS_projectileFire(this);
    }
    return 0;
}

// Sets how it fires: 0: as usual, 1: the first shot after a pause, 2: with a full charge (WPNPlayerLaser). It fires the same in all three.
void OBJGndBlokeLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
}

// RS_getMuzzle of the laser of a small figure or of a hand weapon. The shots of a character that has no model at the moment start where RS_characterGetMuzzle
// says; returns 0 for all others: they start at the muzzle of the model.
int OBJGndBlokeLaser::RS_getMuzzle(MuzzlePlace *place)
{
    if (!is_character)
        return 0;

    OBJcharacter *character = static_cast<OBJcharacter *>(owner);
    if (character->model_state != CHARACTER_HIDDEN)
        return 0;
    RS_characterGetMuzzle(character, place);
    return 1;
}

// The weapons of something that a character holds, before it is set up: none.
void OBJcharacterWeaponBasic::RS_initWeapons(R3Object *)
{
    RS_clearControls();
}

// One of the weapons in something that a character holds, or 0.
WPNCtrlBase *OBJcharacterWeaponBasic::RS_getWeapon(int index)
{
    return (unsigned int)index < control_count ? controls[index] : 0;
}

// How many weapons are in something that a character holds.
unsigned int OBJcharacterWeaponBasic::RS_getWeaponCount()
{
    return (unsigned char)control_count;
}

// Fires one of the weapons in something that a character holds, if it has that many.
int OBJcharacterWeaponBasic::RS_fireWeapon(int index)
{
    return !RS_getWeapon((unsigned char)index) ? 0 : RS_getWeapon((unsigned char)index)->RS_fire();
}

// Sets up a weapon that a character holds, without anything of its own.
void OBJcharacterWeapon::RS_init(int type, const Vec3 *, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
}

// Updates the weapon of a character for one frame, and removes it when nobody holds it any more.
void OBJcharacterWeapon::RS_update()
{
    if (!RS_handleToObject(owner_handle))
        RS_objectRemove(this);
    RS_weaponsUpdate(*this);
}

// Puts a weapon into the hand of a character: node is the one of its model where it is. The shots of the weapon then come from the character.
void RS_characterWeaponSetOwner(OBJcharacterWeapon *weapon, int owner_handle, int node)
{
    weapon->owner_handle = owner_handle;
    weapon->node = node;
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner) {
        weapon->affiliation = owner->affiliation;
        weapon->RS_moveToHand();
        for (unsigned int i = 0; i < weapon->RS_getWeaponCount(); i++) {
            if (weapon->RS_getWeapon((unsigned char)i))
                weapon->RS_getWeapon((unsigned char)i)->ignored_object_handle = owner_handle;
        }
    }
}

// The character that holds this weapon is to get another one.
void OBJcharacterWeapon::RS_putAway()
{
    weapon_state = 2;
}

// Gives the player's laser its settings.
int OBJcharacterWeapon::RS_setupPlayerLaser(WPNPlayerLaser *, PLAYER *, int)
{
    return 0;
}

// A player gets this weapon. The base class has nothing that he could fire.
WPNPlayerBase *OBJcharacterWeapon::RS_giveToPlayer(PLAYER *player, OBJcharacter *, int)
{
    holding_player = player;
    return 0;
}

// Whether the shots of a character's weapon start at its model.
int OBJcharacterWeapon::RS_shootsFromModel()
{
    return RS_weaponTypeIsGun(weapon_type);
}

// Whether the shots of such a weapon start at its model: of all blasters and rifles.
int RS_weaponTypeIsGun(int type)
{
    switch (type) {
    case OBJcharacterWeapon::WEAPON_TYPE_BLASTER:
    case OBJcharacterWeapon::WEAPON_TYPE_RIFLE:
    case OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER:
    case OBJcharacterWeapon::WEAPON_TYPE_SNOW_TROOPER:
    case OBJcharacterWeapon::WEAPON_TYPE_REBEL_TROOPER:
    case OBJcharacterWeapon::WEAPON_TYPE_STORM_TROOPER:
    case OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE:
    case OBJcharacterWeapon::WEAPON_TYPE_HAN:
        return 1;
    }
    return 0;
}

// Whether this type of weapon is a light saber.
int RS_weaponTypeIsLightSaber(int type)
{
    return type == OBJcharacterWeapon::WEAPON_TYPE_SABER_1 || type == OBJcharacterWeapon::WEAPON_TYPE_SABER_2;
}

// Whether this type of weapon is a rifle.
int RS_weaponTypeIsRifle(int type)
{
    switch (type) {
    case OBJcharacterWeapon::WEAPON_TYPE_RIFLE:
    case OBJcharacterWeapon::WEAPON_TYPE_SNOW_TROOPER:
    case OBJcharacterWeapon::WEAPON_TYPE_REBEL_TROOPER:
    case OBJcharacterWeapon::WEAPON_TYPE_STORM_TROOPER:
    case OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE:
        return 1;
    }
    return 0;
}

// Sets up the laser of a blaster that a character holds.
void OBJcharacterWeaponBlaster::RS_initWeapons(R3Object *owner)
{
    RS_clearControls();
    RS_addControl(&laser);
    RS_setOwner(owner);
    RS_laserSetSettings(&laser, &blaster_laser_params, &blaster_shot_params, &blaster_laser_aim_limit);
    laser.RS_setWeaponType(WEAPON_ID_SMALL_LASER);
}

void OBJcharacterWeaponBlaster::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterWeapon::RS_delete();
}

// A player gets a blaster: makes the laser that he fires then.
WPNPlayerBase *OBJcharacterWeaponBlaster::RS_giveToPlayer(PLAYER *player, OBJcharacter *, int slot)
{
    holding_player = player;
    RS_ownerSetWeaponSlot(player, slot, 0, slot);
    WPNPlayerLaser *laser = new WPNPlayerLaser(*this, 0, -1, player);
    RS_setupPlayerLaser(laser, player, slot);
    if (slot == 1)
        laser->is_second_trigger = 0;
    player_laser = laser;
    laser->RS_setLeadsTarget(1);
    return player_laser;
}

OBJcharacterWeaponHansBlaster *OBJcharacterWeaponHansBlaster::RS_create(int type)
{
    return new OBJcharacterWeaponHansBlaster(type);
}

// Plays the sound of a hand weapon firing: another one if a player holds it.
void OBJcharacterWeaponBlaster::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_blaster_laser");
    else
        RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

void OBJcharacterWeaponBlaster::RS_update()
{
    if (!RS_handleToObject(owner_handle))
        RS_objectRemove(this);
    RS_weaponsUpdate(*this);
}

void OBJcharacterWeaponRebelTrooperBlaster::RS_initWeapons(R3Object *owner)
{
    RS_clearControls();
    RS_addControl(&laser);
    RS_setOwner(owner);
    RS_laserSetSettings(&laser, &rebel_blaster_laser_params, &rebel_blaster_shot_params, &rebel_blaster_laser_aim_limit);
    laser.RS_setWeaponType(WEAPON_ID_SMALL_LASER);
}

void OBJcharacterWeaponRebelTrooperBlaster::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterWeapon::RS_delete();
}

void OBJcharacterWeaponRebelTrooperBlaster::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_ret_blaster_laser");
    else
        RS_eventPlayAtPlace(sound_object, "ret_blaster_laser");
}

void OBJcharacterWeaponRebelTrooperBlaster::RS_update()
{
    if (!RS_handleToObject(owner_handle))
        RS_objectRemove(this);
    RS_weaponsUpdate(*this);
}

void OBJcharacterWeaponRifle::RS_initWeapons(R3Object *owner)
{
    RS_clearControls();
    RS_addControl(&laser);
    RS_setOwner(owner);
    RS_laserSetSettings(&laser, &rifle_laser_params, &rifle_shot_params, &rifle_laser_aim_limit);
    laser.RS_setWeaponType(WEAPON_ID_SMALL_LASER);
}

void OBJcharacterWeaponRifle::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterWeapon::RS_delete();
}

// Updates a weapon that a character holds for one frame: removes it once its owner is gone, updates what it fires, and tells the player who holds it
// when it has no ammo left.
void OBJcharacterWeaponRifle::RS_update()
{
    if (!RS_handleToObject(owner_handle))
        RS_objectRemove(this);
    RS_weaponsUpdate(*this);
    if (holding_player && RS_getAmmo(0) <= 0.0f) {
        PLAYERactor *player = dynamic_cast<PLAYERactor *>(holding_player);
        if (player)
            player->RS_removeHeldWeapon(weapon_type);
    }
}

void OBJcharacterWeaponRifle::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_rifle_laser");
    else
        RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

OBJcharacterWeaponSnowTrooperRifle *OBJcharacterWeaponSnowTrooperRifle::RS_create(int type)
{
    return new OBJcharacterWeaponSnowTrooperRifle(type);
}

void OBJcharacterWeaponSnowTrooperRifle::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_snt_rifle_laser");
    else
        RS_eventPlayAtPlace(sound_object, "snt_rifle_laser");
}

OBJcharacterWeaponRebelTrooperRifle *OBJcharacterWeaponRebelTrooperRifle::RS_create(int type)
{
    return new OBJcharacterWeaponRebelTrooperRifle(type);
}

void OBJcharacterWeaponRebelTrooperRifle::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_ret_rifle_laser");
    else
        RS_eventPlayAtPlace(sound_object, "ret_rifle_laser");
}

OBJcharacterWeaponStormTrooperLongRifle *OBJcharacterWeaponStormTrooperLongRifle::RS_create(int type)
{
    return new OBJcharacterWeaponStormTrooperLongRifle(type);
}

void OBJcharacterWeaponStormTrooperLongRifle::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_stt_longrifle_laser");
    else
        RS_eventPlayAtPlace(sound_object, "stt_longrifle_laser");
}

OBJcharacterWeaponStunRifle *OBJcharacterWeaponStunRifle::RS_create(int type)
{
    return new OBJcharacterWeaponStunRifle(type);
}

// Sets up the laser and the stun gun of a stun rifle. Like OBJcharacterWeaponBlaster::RS_initWeapons.
void OBJcharacterWeaponStunRifle::RS_initWeapons(R3Object *owner)
{
    RS_clearControls();
    control_count = 3; // there is no second one
    controls[0] = &laser;
    controls[2] = &stun_gun;
    RS_setOwner(owner);
    RS_laserSetSettings(&laser, &stun_rifle_laser_params, &stun_rifle_shot_params, &stun_rifle_laser_aim_limit);
    laser.RS_setWeaponType(WEAPON_ID_SMALL_LASER);
    RS_stunGunSetSettings(&stun_gun, &stun_rifle_stun_params);
    RS_stunGunSetMuzzle(&stun_gun, 0);
    stun_gun.RS_setWeaponType(WEAPON_ID_SMALL_LASER);
}

// Removes a stun rifle: its weapons, the stun gun of the player who holds it, and then what every such weapon has.
void OBJcharacterWeaponStunRifle::RS_delete()
{
    RS_weaponsRelease(*this);
    if (player_stun_gun) {
        if (player_stun_gun->RS_getPlayer())
            player_stun_gun->RS_getPlayer()->RS_removeWeapon(player_stun_gun);
        delete player_stun_gun;
    }
    OBJcharacterWeapon::RS_delete();
}

// A stun rifle gets ammo: so much more, but not over 99, or exactly that much. -1: 50.
void OBJcharacterWeaponStunRifle::RS_addAmmo(int amount, int is_new_amount)
{
    float ammo;
    if (amount == -1) {
        ammo = 50.0f;
    } else if (is_new_amount) {
        ammo = amount;
    } else {
        ammo = amount + RS_getAmmo(0);
        if (ammo > 99.0f)
            ammo = 99.0f;
    }
    RS_setAmmo(0, ammo);
}

// The same as OBJcharacterWeaponRifle::RS_update.
void OBJcharacterWeaponStunRifle::RS_update()
{
    if (!RS_handleToObject(owner_handle))
        RS_objectRemove(this);
    RS_weaponsUpdate(*this);
    if (holding_player && RS_getAmmo(0) <= 0.0f) {
        PLAYERactor *player = dynamic_cast<PLAYERactor *>(holding_player);
        if (player)
            player->RS_removeHeldWeapon(weapon_type);
    }
}

void OBJcharacterWeaponStunRifle::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (RS_hasHoldingPlayer())
        RS_eventPlayAtPlace(sound_object, "player_rifle_laser");
    else
        RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

OBJcharacterWeaponLightSaber *OBJcharacterWeaponLightSaber::RS_create(int type)
{
    return new OBJcharacterWeaponLightSaber(type);
}

// Removes a light saber that a character holds, with its blade.
void OBJcharacterWeaponLightSaber::RS_delete()
{
    RS_objectRemoveByHandle(blade_handle);
    OBJcharacterWeapon::RS_delete();
}

// The character that holds a light saber is to get another weapon: he puts it away first.
void OBJcharacterWeaponLightSaber::RS_putAway()
{
    RS_startPutAway();
}

// A character begins to use its light saber: where its arm is at first, and the sound of the blade. The numbers are angles in radians.
void RS_saberInitArm(OBJcharacterWeaponLightSaber *saber, float *angle_0, float *angle_1, float *angle_2, float *angle_3, float *angle_4,
                     float *angle_5, float *angle_6)
{
    *angle_0 = 1.7453293f;
    *angle_1 = -0.87266463f;
    *angle_2 = -0.87266463f;
    *angle_3 = 0.6981317f;
    *angle_4 = -1.9198622f;
    *angle_5 = 0.0f;
    *angle_6 = 0.0f;
    RS_eventTurnOnAtObject(*saber, "player_lightsaber_engine");
    RS_eventPlayAtObject(*saber, "player_lighsaber_on");
}

// A character draws its light saber: the pose for that, and the blade starts to grow. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_takeOut()
{
    pose[0] = -0.6981317f;
    pose[1] = 1.5707964f;
    pose[2] = -0.87266463f;
    pose[3] = 0.0f;
    pose[4] = -1.9198622f;
    pose[5] = 0.0f;
    pose[6] = -1.2217305f;
    pose_speed = 20.943951f;
    weapon_state = SABER_IS_DRAWN;
    wanted_length = 0.9f;
}

// A character puts its light saber away: the pose for that, and the blade gets shorter. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_startPutAway()
{
    pose[0] = 0.17453292f;
    pose[1] = -0.87266463f;
    pose[2] = -0.87266463f;
    pose[3] = 0.6981317f;
    pose[4] = -1.9198622f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 5.2359877f;
    weapon_state = SABER_IS_PUT_AWAY;
    wanted_length = 0.0f;
}

// A character holds its light saber in front of itself again, each time a little differently. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_rest()
{
    pose[0] = RS_randRange(-0.34906584f, 0.34906584f);
    pose[1] = RS_randRange(-0.87266463f, -0.5235988f);
    pose[2] = 0.0f;
    pose[3] = RS_randRange(0.34906584f, 0.6981317f);
    pose[4] = 0.0f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 10.471975f;
    weapon_state = SABER_RESTS;
    wanted_length = 0.9f;
}

// The second half of the first blow of a light saber combination. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_swingComboFirst()
{
    pose[0] = -0.06283185f;
    pose[1] = -0.81681406f;
    pose[2] = 0.0f;
    pose[3] = 0.75398225f;
    pose[4] = 1.3823007f;
    pose[5] = -0.81681406f;
    pose[6] = -1.8849555f;
    pose_speed = 20.943951f;
    weapon_state = SABER_COMBO_1_SWUNG;
    wanted_length = 0.9f;
}

// The second half of the second blow of a light saber combination. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_swingComboSecond()
{
    pose[0] = -1.2566371f;
    pose[1] = -0.18849556f;
    pose[2] = 0.0f;
    pose[3] = 0.0f;
    pose[4] = 0.0f;
    pose[5] = 0.0f;
    pose[6] = -1.5079645f;
    pose_speed = 20.943951f;
    weapon_state = SABER_COMBO_2_SWUNG;
    wanted_length = 0.9f;
}

// The second half of the last blow of a light saber combination. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_swingComboThird()
{
    pose[0] = 0.0f;
    pose[1] = -0.5026548f;
    pose[2] = 0.0f;
    pose[3] = 0.0f;
    pose[4] = 0.0f;
    pose[5] = 0.0f;
    pose[6] = -1.5707964f;
    pose_speed = 20.943951f;
    weapon_state = SABER_COMBO_3_SWUNG;
    wanted_length = 0.9f;
}

// A blow with a light saber from a jump, just before the character is on the ground. The numbers are angles in radians.
void OBJcharacterWeaponLightSaber::RS_strikeFalling()
{
    pose[0] = -0.1256637f;
    pose[1] = -0.69115037f;
    pose[2] = 1.1938052f;
    pose[3] = 0.0f;
    pose[4] = -1.5707964f;
    pose[5] = 0.0f;
    pose[6] = 0.0f;
    pose_speed = 17.453293f;
    weapon_state = SABER_STRIKES_FALLING;
    wanted_length = 0.9f;
}

// Something hits a light saber: the shot bounces off, and it counts for the player who holds the saber.
int OBJcharacterWeaponLightSaber::RS_handleMessage(Message *message)
{
    RS_eventPlayAtPlace(&transform, "player_lightsaber_hit");
    RS_shotDeflectorBounceShot(&saber_shot_deflector, message, owner_handle);
    R3Object *owner = RS_handleToObject(owner_handle);
    if (RS_objOwnerPlayerIndex(owner) >= 0)
        RS_statsOnSaberHit(&level_stats, RS_objOwnerPlayerIndex(owner));
    return -1;
}

// Draws the handle of a light saber, unless the view does not show the player who holds it; then the blade is not shown either.
void OBJcharacterWeaponLightSaber::RS_draw(int mode)
{
    WPNLightSaber *blade = 0;
    R3Object *object = RS_handleToObject(blade_handle);
    if (object)
        blade = (WPNLightSaber *)object;
    if (holding_player && !holding_player->RS_isVisible()) {
        if (blade)
            blade->is_shown = 0;
        return;
    }
    if (blade)
        blade->is_shown = 1;
    RS_objectDrawModel(*this, mode, model_handle);
}

OBJcharacterWeaponGrenadeDummy *OBJcharacterWeaponGrenadeDummy::RS_create(int type)
{
    return new OBJcharacterWeaponGrenadeDummy(type);
}

// Sets up the grenade that a character is about to throw.
void OBJcharacterWeaponGrenadeDummy::RS_init(int type, const Vec3 *, const char *model_name)
{
    RS_startCharacterWeapon(this, type, model_name);
}

// Removes what the grenade in the hand of a character has.
void OBJcharacterWeaponGrenadeDummy::RS_delete()
{
    OBJcharacterWeapon::RS_delete();
}

// Draws the grenade in the hand of a character, while he throws it.
void OBJcharacterWeaponGrenadeDummy::RS_draw(int mode)
{
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner) {
        OBJcharacter *character = dynamic_cast<OBJcharacter *>(owner);
        if (character && (!RS_throwsGrenade(character) || character->throw_state < THROW_STARTED || character->throw_state > THROW_RELEASED))
            return;
    }
    if (holding_player && !holding_player->RS_isVisible())
        return;
    RS_objectDrawModel(*this, mode, model_handle);
}

OBJcharacterWeaponHansBlaster::OBJcharacterWeaponHansBlaster(int type) : OBJcharacterWeaponBlaster(type)
{
}

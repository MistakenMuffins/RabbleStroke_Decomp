// The classes OBJimperialTripodGunLaser, WPNimperialTripodGunIon, OBJimperialTripodGunWeapons, OBJimperialTripodGun and OBJimperialTripodGunAI.

class type_info;
#pragma implementation "OBJimperialTripodGunLaser"
#pragma implementation "WPNimperialTripodGunIon"
#pragma implementation "OBJimperialTripodGunWeapons"
#pragma implementation "OBJimperialTripodGun"
#pragma implementation "OBJimperialTripodGunAI"

#include "audio/events.h"
#include "characters/character.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "objects/object.h"
#include "player/input.h"
#include "player/player.h"
#include "weapons/weapon.h"

extern const NodeNames imperial_tripod_gun_node_names;
extern const int imperial_tripod_gun_aim_nodes[]; // node 4
extern const LaserParams imperial_tripod_gun_laser_params;
extern const SalvoShotParams imperial_tripod_gun_laser_shot_params;
extern const float imperial_tripod_gun_laser_aim_limit;
extern const LaserParams imperial_tripod_gun_ion_laser_params;
extern const LaserShotParams imperial_tripod_gun_ion_shot_params;
extern const float imperial_tripod_gun_ion_aim_limit;

// Sets up a tripod gun that stands in the level: its nodes, weapons, place, model and types. OBJimperialTripodGun::RS_init does the first half for a
// player who sits at one.
void OBJimperialTripodGunAI::RS_initFromLevel(L3DtripodGun *l3d_obj)
{
    node_names = &imperial_tripod_gun_node_names;
    RS_setAimNodes(imperial_tripod_gun_aim_nodes, 1);
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    is_aim_changed = 1;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    RS_resetParts();
    this->l3d_obj = l3d_obj;
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectSetModelByName(this, this->l3d_obj->model_name, 0, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    is_taken = 0;
    player = -1;
    near_players = 0;
}

// Updates a tripod gun that stands in the level for one frame. While nobody sits at it, each player on foot who comes near gets the hint that he can
// use it. The player who does sits there until he presses the button to leave it, or has no health left.
void OBJimperialTripodGunAI::RS_update()
{
    switch (is_taken) {
    case 0:
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            PLAYER *player = player_manager->RS_getPlayer(i);
            float distance = RS_vec3Distance(&transform.position, &player->RS_getTransform()->position);

            if (!near_players && distance < 2.0f && player->is_on_foot == 1 && player->type != PLAYER::PLAYER_TYPE_TAUNTAUN) {
                RS_hintsShowTripod(&hints_switch, i, WObject::handle);
                this->player = i;
                near_players |= 1 << i;
            } else if ((near_players >> i & 1) && distance > 2.5f) {
                RS_hintsHideTripod(&hints_switch, i, WObject::handle);
                near_players &= ~(1 << i);
                this->player = -1;
            }
        }
        break;
    case 1:
        PLAYER *player = player_manager->RS_getPlayer(this->player);

        if (!player || player->RS_getInput()->RS_getButton(17) != 0.0f || RS_playerStateGet(&player->player_state) == PLAYER_FALLS
            || RS_playerStateGet(&player->player_state) == PLAYER_IS_DESTROYED)
            RS_tripodGunDismount(this);
        break;
    }
}

// The player who is near climbs on a tripod gun: he becomes one in its place and keeps his own health, and the gun of the level is hidden. What he was and where
// he stood is remembered for RS_tripodGunDismount, which lets him leave it again. Runs the level's script for that.
void RS_tripodGunMount(OBJimperialTripodGunAI *gun)
{
    if (gun->player < 0 || gun->player >= player_manager->RS_getCount())
        return;

    PLAYERmanager *players = player_manager;
    PLAYER *found = players->entries[gun->player].player;
    player_manager = players;
    PLAYER *walker = found;
    found = 0;

    int is_on_foot = walker->is_on_foot == 1;
    float health = walker->RS_getHealth();
    float max_health = walker->RS_getMaxHealth();
    gun->old_transform = *walker->RS_getTransform();
    gun->old_player_type = walker->type;
    RS_playerManagerSwapCraft(player_manager, walker->player, PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN, &gun->transform, 0);
    PLAYER *player = player_manager->RS_getPlayer(gun->player);
    if (player && is_on_foot) {
        player->RS_getConfig()->health = max_health;
        player->RS_setHealth(health);
    }

    if (gun->tree_item) {
        RS_collideRemoveObject(gun->tree_item);
        gun->tree_item = 0;
    }
    RS_objectRemoveType(gun, GRP_DESTRUCTIBLE);
    RS_objectRemoveType(gun, GRP_AI_AVOID);
    RS_objectSetModelByName(gun, 0, 0, 0);
    // BUG (probably): player was tested above, so it can be 0, but from here on it is used without a test.
    RS_hintsHideTripod(&hints_switch, player->player, gun->WObject::handle);
    RS_hintsShowLeaveTripod(&hints_switch, player->player);
    gun->near_players = 0;
    gun->is_taken = 1;
    RS_eventPlayAtObject(*gun, "player_character_mount_tripodgun");
    if (gun->l3d_obj && gun->l3d_obj->player_script)
        RS_scriptRunByHandle(gun->l3d_obj->RS_getAddress(gun->l3d_obj->player_script), 1, gun->l3d_obj, player->RS_getObject()->handle);
}

// The player leaves a tripod gun: he stands behind it, is what he was before again, and has the same health. If he had none left, he falls or is destroyed
// there. The gun of the level is back, and the level's script runs.
void RS_tripodGunDismount(OBJimperialTripodGunAI *gun)
{
    if (gun->player < 0 || gun->player >= player_manager->RS_getCount())
        return;

    RS_eventPlayAtObject(*gun, "player_character_release_tripodgun");
    Transform place = gun->transform;
    place.rotation[1] = y_vector;
    RS_transformStraighten(&place);
    place.position.RS_setBehind(place.position, place.rotation[2], 1.3f);
    place.position.u.values[1] += 0.4f;

    PLAYER *player = player_manager->RS_getPlayer(gun->player);
    int is_destroyed = 0;
    if (RS_playerStateGet(&player->player_state) == PLAYER_IS_DESTROYED || RS_playerStateGet(&player->player_state) == PLAYER_FALLS)
        is_destroyed = 1;
    float health = player->RS_getHealth();
    if (gun->l3d_obj && gun->l3d_obj->player_script)
        RS_scriptRunByHandle(gun->l3d_obj->RS_getAddress(gun->l3d_obj->player_script), 1, gun->l3d_obj, player->RS_getObject()->handle);

    RS_objectAddType(gun, GRP_DESTRUCTIBLE);
    RS_objectSetModelByName(gun, gun->l3d_obj->model_name, 0, 0);
    gun->tree_item = RS_collideAddObject(gun);
    RS_objectFindRooms(gun);
    RS_playerManagerSwapCraft(player_manager, gun->player, gun->old_player_type, &place, 0);
    if (is_destroyed)
        player_manager->RS_getPlayer(gun->player)->RS_die(0, 1);
    else
        player_manager->RS_getPlayer(gun->player)->RS_setHealth(health);
    RS_objectAddType(gun, GRP_AI_AVOID);
    gun->is_taken = 0;
    RS_hintsHideLeaveTripod(&hints_switch, gun->player);
    gun->player = -1;
}

// Constructor of the gun on three legs, which has a laser and an ion cannon.
OBJimperialTripodGun::OBJimperialTripodGun(int type) : OBJcraft(type), SIMAhandler(this)
{
}

// Whether a button of the game counts as up, whatever the player does.
int RS_inputIsButtonOff(Input *input, int button)
{
    return input->button_off[button];
}

void OBJimperialTripodGunLaser::RS_setOwner(R3Object *owner)
{
    WPNCtrlSalvoLaser::RS_setOwner(owner);
    RS_resetSettings(0);
}

// RS_resetSettings of the laser of an Imperial tripod gun.
void OBJimperialTripodGunLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    unk_90 = 0;
    fire_mode = 0;
}

// Fires the laser of the tripod gun.
int OBJimperialTripodGunLaser::RS_fire()
{
    unk_90 = 0;
    RS_laserSetMuzzle(this, imperial_tripod_gun_muzzles[0]);
    RS_projectileFire(this);
    has_fired = 1;
    return 1;
}

// Sets how the laser of the tripod gun fires. In two of the modes it begins a new salvo.
void OBJimperialTripodGunLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    switch (fire_mode) {
    case 1:
        unk_90 = 0;
        break;
    case 2:
        unk_90 = 0;
        break;
    }
}

// Fires the ion cannon of the tripod gun. Returns whether it did.
int WPNimperialTripodGunIon::RS_fire()
{
    RS_laserSetMuzzle(this, 0);
    if (!RS_projectileFire(this))
        return 0;
    return 1;
}

// Sets up the laser and the ion cannon of the tripod gun.
void OBJimperialTripodGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlSalvoLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &imperial_tripod_gun_laser_params, &imperial_tripod_gun_laser_shot_params, &imperial_tripod_gun_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_SMALL_LASER;

    WPNCtrlLaser &ion = this->ion;
    RS_laserSetSettings(&ion, &imperial_tripod_gun_ion_laser_params, &imperial_tripod_gun_ion_shot_params, &imperial_tripod_gun_ion_aim_limit);
    ion.weapon_type = WEAPON_ID_SMALL_LASER;
}

// The weapons of the tripod gun: 0 is its laser, any other its ion cannon.
WPNCtrlBase *OBJimperialTripodGunWeapons::RS_getWeapon(int index)
{
    WPNCtrlBase *weapon = &ion;
    if (index == 0)
        weapon = &laser;
    return weapon;
}

// How many weapons there are.
unsigned int OBJimperialTripodGunWeapons::RS_getWeaponCount()
{
    return 3;
}

static inline int RS_fireLaser(OBJimperialTripodGunLaser &laser)
{
    laser.unk_90 = 0;
    RS_laserSetMuzzle(&laser, imperial_tripod_gun_muzzles[0]);
    RS_projectileFire(&laser);
    laser.has_fired = 1;
    return 1;
}

// Fires one of the weapons of the tripod gun: only its laser can be fired this way. Returns whether it is the laser.
int OBJimperialTripodGunWeapons::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return RS_fireLaser(laser);
}

// Turns the tripod gun to where it aims: two parts of its model.
void OBJimperialTripodGun::RS_resetModelParts()
{
    SIMAhandler &parts = *this;

    RS_simaSetPart(parts, 1, aim_angles[0]);
    RS_simaSetPart(parts, 2, aim_angles[1]);
}

// Sets up the gun of an Imperial tripod for a player: the names of the nodes of its model, the node that others aim at, its weapons and
// the parts that turn.
void OBJimperialTripodGun::RS_init()
{
    node_names = &imperial_tripod_gun_node_names;
    RS_setAimNodes(imperial_tripod_gun_aim_nodes, 1);
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    is_aim_changed = 1;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    RS_resetParts();
}

// Removes what a gun has that a player can sit at: releases its weapons and its model.
void OBJimperialTripodGun::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Sets the first of the two or three angles at which one of the player's guns aims. He does it once per frame.
void OBJimperialTripodGun::RS_setAimPitch(float angle)
{
    if (aim_angles[0] != angle) {
        aim_angles[0] = angle;
        is_aim_changed = 1;
    }
}

// RS_resetParts of the guns with two parts that turn: aims straight ahead.
void OBJimperialTripodGun::RS_resetParts()
{
    aim_angles[0] = 0.0f;
    aim_angles[1] = 0.0f;
    is_aim_changed = 1;
}

// RS_poseParts of the guns with two parts that turn: passes on where the player aims, if that has changed.
void OBJimperialTripodGun::RS_poseParts()
{
    if (is_aim_changed) {
        RS_simaSetPart(*this, 1, aim_angles[0]);
        RS_simaSetPart(*this, 2, aim_angles[1]);
        is_aim_changed = 0;
    }
}

// Moves the model, turns the parts that aim and updates the weapons for one frame.
void OBJimperialTripodGun::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
    RS_weaponsUpdate(*this);
}

// The guns that a player can sit at. Removes the gun: its weapon and its model.
void OBJimperialTripodGun::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Marks a tripod gun in the level data as there from the start. Always returns 0.
int OBJimperialTripodGunAI::RS_load(L3Dobject *l3d_obj)
{
    L3DpickupPart *part = l3d_obj->RS_getPickupPart();
    if (part)
        part->is_held = 0;
    return 0;
}

// Removes a tripod gun that stands in the level: its weapons, its model and its level data, if that was only made for it.
void OBJimperialTripodGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (l3d_obj->number >> 15)
        RS_l3dOnObjectRemoved(l3d_obj);
    delete this;
}

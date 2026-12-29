// The class WPNPlayerIon.

class type_info;
#pragma implementation "WPNPlayerIon"

#include "characters/character.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "objects/object_search.h"
#include "player/input.h"
#include "player/player.h"
#include "weapons/weapon.h"

// Finds what a player's ion cannon needs: the controller and the weapon of its ship with this index.
void WPNPlayerIon::RS_init(int index)
{
    if (!player)
        return;
    if (!(input = player->RS_getInput()))
        return;
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(ship);
    if (!weapons)
        return;
    WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, index);
    if (!weapon)
        return;
    if (!(laser = dynamic_cast<WPNCtrlLaser *>(weapon)))
        return;

    RS_reset();
    RS_playerIonSetTargetTypes(this, 0);
    RS_laserSetShotFlags(laser, 3);
}

// Fires a player's ion cannon at the nearest target in front of it, or straight ahead.
int RS_playerIonFire(WPNPlayerIon *ion, int unk_r4, float unk_f1)
{
    if (ion->target_types) {
        R3Object *object = ion->muzzle_object_handle != NO_HANDLE ? RS_handleToObject(ion->muzzle_object_handle) : ion->ship;
        Vec3 line;
        Transform muzzle;
        const Transform *start;
        if (ion->muzzle == -1) {
            start = &ion->ship->transform;
        } else {
            RS_modelGetNodeTransform(&muzzle, object->model_handle, &object->transform, ion->muzzle);
            start = &muzzle;
        }

        line.RS_setScaled(start->rotation[2], ion->params.range);
        if (RS_targetFindInShape(&ion->target, 1, start, &line, &ion->search, ion->target_types)) {
            ion->laser->RS_aimAt(&ion->target, 1);
        } else {
            ion->laser->RS_aimAt(0, 0);
            ion->target.object_handle = NO_HANDLE;
        }
    } else {
        ion->target.object_handle = NO_HANDLE;
    }
    return ion->laser->RS_fire();
}

// Updates a player's ion cannon for one frame. It charges while its button is held; when that is let go it fires, if it was charged fully.
void WPNPlayerIon::RS_update(float seconds)
{
    if (!laser)
        return;

    float trigger = is_second_trigger ? input->RS_getSecondTrigger() : input->RS_getFirstTrigger();
    if (trigger > 0.5f) {
        if (charge_time >= player->RS_getIonChargeDelay() && !player->RS_isIonOn())
            player->RS_startIonCharge();
        if (charge_time < params.charge_time) {
            charge_time += seconds;
            if (charge_time >= params.charge_time)
                RS_ownerBroadcastWeaponEvent(player, WEAPON_EVENT_CHARGED, this);
        }
        charge = charge_time / params.charge_time;
        if (charge > 1.0f)
            charge = 1.0f;
        if (charge > 0.9f)
            RS_targetCompSetCharged(&target_computer_switch, player->player, 1);
        RS_crosshairsSetCharge(&crosshairs_switch, player->player, charge);
    } else {
        if (player->RS_isIonOn())
            player->RS_endIonCharge();
        if (charge >= 1.0f)
            RS_playerIonFire(this, 0, 0.0f);
        charge = 0.0f;
        charge_time = 0.0f;
        RS_targetCompSetCharged(&target_computer_switch, player->player, 0);
        RS_crosshairsSetCharge(&crosshairs_switch, player->player, 0.0f);
    }
}

int WPNPlayerIon::RS_getKind()
{
    return PLAYER_WEAPON_ION;
}

PLAYER *WPNPlayerIon::RS_getPlayer()
{
    return player;
}

// The object that the weapon belongs to.
R3Object *WPNPlayerIon::RS_getShip()
{
    return ship;
}

WPNPlayerIon::WPNPlayerIon(R3Object &ship) : WPNPlayerBase(&ship)
{
    this->ship = &ship;
    laser = 0;
    muzzle_object_handle = -1;
    muzzle = -1;
    target.object_handle = -1;
    charge = 0.0f;
    charge_time = 0.0f;
    is_second_trigger = 0;
}

void WPNPlayerIon::RS_release()
{
}

// Sets what a player's ion cannon and its shots are like.
void RS_playerIonSetSettings(WPNPlayerIon *ion, const IonParams *params)
{
    if (!ion->laser)
        return;

    LaserShotParams shot;
    float aim_limit;
    ion->params = *params;
    shot.speed = params->speed;
    shot.damage = params->damage;
    shot.acceleration = 0.0f;
    shot.acceleration_start = 0.0f;
    aim_limit = params->aim_limit * 0.017453292f;
    RS_laserSetSettings(ion->laser, 0, &shot, &aim_limit);
    ion->RS_setAimAngle();
}

// Sets which types of objects a player's ion cannon aims at by itself; 0: none, it fires straight ahead.
void RS_playerIonSetTargetTypes(WPNPlayerIon *ion, const int *target_types)
{
    ion->target_types = target_types;
    if (!target_types) {
        ion->laser->RS_aimAt(0, 0);
        ion->target.object_handle = NO_HANDLE;
    } else {
        ion->RS_setAimAngle();
    }
}

// Puts a player's ion cannon back: it has no charge, and the crosshair does not show one.
void WPNPlayerIon::RS_reset()
{
    unk_64 = 0;
    unk_5c = 1e37f;
    unk_60 = 0.0f;
    RS_targetCompSetCharged(&target_computer_switch, player->player, 0);
    RS_crosshairsSetCharge(&crosshairs_switch, player->player, 0.0f);
}

// How long the ion cannon of a player takes to charge.
float RS_playerIonGetChargeTime(const WPNPlayerIon *ion)
{
    return ion->params.charge_time;
}

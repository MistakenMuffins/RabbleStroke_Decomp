#include "characters/character.h"
#include "hud/target_computer.h"
#include "player/player.h"

// Starts the aiming of a player: he aims with the first weapon of his object, and with the third one if it is for lasers. mode: that of his
// targeting computer.
void RS_aimingStart(PLAYERaiming &aiming, int mode)
{
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(aiming.owner->RS_getObject());

    aiming.first_weapon = RS_ownerGetWeapon(weapons, 0);
    aiming.second_weapon = 0;

    int player = aiming.owner->player;

    aiming.player = player;
    switch (mode) {
    case TARGET_COMPUTER_CRAFT:
        RS_targetCompTurnOn(&target_computer_switch, aiming.player, TARGET_COMPUTER_CRAFT);
        break;
    case TARGET_COMPUTER_GUN:
        RS_targetCompTurnOn(&target_computer_switch, aiming.player, TARGET_COMPUTER_GUN);
        break;
    case TARGET_COMPUTER_SPEEDER_BIKE:
        RS_targetCompTurnOn(&target_computer_switch, aiming.player, TARGET_COMPUTER_SPEEDER_BIKE);
        break;
    case TARGET_COMPUTER_WALKER:
        RS_targetCompTurnOn(&target_computer_switch, aiming.player, TARGET_COMPUTER_WALKER);
        break;
    case TARGET_COMPUTER_TIE_BOMBER:
        RS_targetCompTurnOn(&target_computer_switch, aiming.player, TARGET_COMPUTER_TIE_BOMBER);
        break;
    }

    WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, 2);

    if (weapon)
        aiming.second_weapon = dynamic_cast<WPNCtrlLaser *>(weapon);
}

// Updates a player's aiming for one frame: looks up the player's target and gives it to one or both weapons, or clears theirs if there is none.
void RS_aimingUpdateTarget(PLAYERaiming &aiming)
{
    if (aiming.first_weapon) {
        const WeaponTarget *target = RS_targetCompGetTarget(&target_computer_switch, aiming.player);

        if (target) {
            aiming.first_weapon->RS_aimAt(target, 1);
            if (aiming.second_weapon)
                aiming.second_weapon->RS_aimAt(target, 1);
        } else {
            aiming.first_weapon->RS_aimAt(0, 0);
            if (aiming.second_weapon)
                aiming.second_weapon->RS_aimAt(0, 0);
        }
    }
}

PLAYERaiming::PLAYERaiming(PLAYER *owner)
{
    this->owner = owner;
    player = 0;
    second_weapon = 0;
}

// Destructor of a player's aiming: turns his targeting computer off.
PLAYERaiming::~PLAYERaiming()
{
    RS_targetCompTurnOff(&target_computer_switch, player);
}

// A player stops aiming with his targeting computer.
void PLAYERaiming::RS_stop()
{
    RS_targetCompTurnOff(&target_computer_switch, player);
    first_weapon = 0;
}

// Whether a player aims with his targeting computer.
int PLAYERaiming::RS_isAiming()
{
    if (!first_weapon || !RS_targetCompIsOn(&target_computer_switch, player))
        return 0;
    return 1;
}

// Updates a player's aiming for one frame: looks up the player's target and gives it to one or both weapons, or clears
// theirs if there is none.
void RS_aimingUpdate(PLAYERaiming &aiming)
{
    if (aiming.first_weapon) {
        const WeaponTarget *target = RS_targetCompGetTarget(&target_computer_switch, aiming.player);

        if (target) {
            aiming.first_weapon->RS_aimAt(target, 1);
            if (aiming.second_weapon)
                aiming.second_weapon->RS_aimAt(target, 1);
        } else {
            aiming.first_weapon->RS_aimAt(0, 0);
            if (aiming.second_weapon)
                aiming.second_weapon->RS_aimAt(0, 0);
        }
    }
}

// Puts the crosshair of the targeting computer on a place, or takes it away (0).
void PLAYERaiming::RS_setCrosshair(const Vec3 *place)
{
    RS_targetCompSetCrosshairPlace(&target_computer_switch, player, place);
}

// Sets where the targeting computer aims from: a node of a model that moves with the player, or the player himself.
void PLAYERaiming::RS_setOrigin(int unk_bc, int node)
{
    if (!unk_bc) {
        RS_targetCompSetAimTransform(&target_computer_switch, player, 0);
    } else {
        Transform transform;

        RS_modelGetNodeTransform(&transform, unk_bc, owner->RS_getTransform(), node);
        RS_targetCompSetAimTransform(&target_computer_switch, player, &transform);
    }
}

// Starts the aiming of a craft: only calls RS_aimingStart.
void PLAYERaiming::RS_start(int mode)
{
    RS_aimingStart(*this, mode);
}

// Tells the targeting computer how much damage one of the player's rockets does.
void PLAYERaiming::RS_setDamagePerLock(int damage)
{
    RS_targetCompSetDamagePerLock(&target_computer_switch, player, damage);
}

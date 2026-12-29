#define Transform ST

#include "characters/character.h"
#include "globals.h"
#include "math/angle.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/input.h"
#include "player/player.h"

// A player on foot gets the weapons that he starts with, all without a limit for their ammo. If only weapons that are thrown are
// among them, the buttons are for those.
void PLAYERactor::RS_giveStartWeapons()
{
    RS_getWeaponTypes()->RS_clear();
    for (int i = 0; (int)RS_getStartWeapons(player)[i] != ACTOR_NO_WEAPON; i++)
        RS_addWeaponType(RS_getStartWeapons(player)[i], -1);

    for (unsigned int j = 0; j < ACTOR_WEAPON_COUNT; j++)
        amounts[j] = -1;
    if (RS_getBestGun() == ACTOR_NO_WEAPON && RS_getLightSaberType() != ACTOR_NO_WEAPON) {
        RS_setWeaponButtons(1, 1);
    } else {
        RS_setWeaponButtons(0, 0);
        RS_setHeldWeapon(RS_getBestGun());
    }
}

int PLAYERactor::RS_hasWeapon(int weapon_type)
{
    mmlConstListItr<OBJcharacterWeapon::WEAPON_TYPE> type;

    for (type = RS_getWeaponTypesConst()->RS_begin(); type != RS_getWeaponTypesConst()->RS_end(); ++type) {
        if (*type == weapon_type)
            return 1;
    }
    return 0;
}

// A player on foot gets a weapon, with so much ammo; -1: without a limit. If he has it already he only gets the ammo.
// Then he takes the best weapon that he has in his hand, if he does not hold one that is thrown.
void PLAYERactor::RS_addWeaponType(OBJcharacterWeapon::WEAPON_TYPE weapon_type, int amount)
{
    if (!RS_hasWeapon(weapon_type)) {
        RS_getWeaponTypes()->RS_addLast(weapon_type);
        amounts[weapon_type] = amount;
        if (RS_weaponTypeIsGun(RS_getHeldWeaponType()))
            RS_selectWeapon(RS_getBestGun());
    } else if (weapon_type == RS_getHeldWeaponType()) {
        if (RS_characterGetWeapon(RS_getCharacter())) {
            if (amount != -1) {
                RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo(amount, 1);
                amounts[weapon_type] = amount;
            } else {
                amount = RS_foundAmmoChoose();
                RS_characterGetWeapon(RS_getCharacter())->RS_addAmmo(amount, 0);
                amounts[weapon_type] = amount;
            }
        }
    } else if (RS_weaponTypeIsGun(RS_getHeldWeaponType())) {
        RS_selectWeapon(RS_getBestGun());
    }
}

// A player on foot loses a weapon. If he held it, he takes the best one that he has left.
void PLAYERactor::RS_removeWeaponType(OBJcharacterWeapon::WEAPON_TYPE weapon_type)
{
    RS_getWeaponTypes()->RS_removeAll(weapon_type);
    if (RS_getHeldWeaponType() == weapon_type) {
        if (RS_characterGetWeapon(RS_getCharacter())) {
            int held_type = RS_characterGetWeapon(RS_getCharacter())->weapon_type;

            if (held_type == weapon_type)
                amounts[held_type] = -1;
        }
        RS_selectWeapon(RS_getBestGun());
    }
}

// A player on foot takes a weapon in his hand, if he has it. The ammo that is left in the old one is noted.
void PLAYERactor::RS_selectWeapon(int weapon_type)
{
    if (weapon_type != ACTOR_NO_WEAPON && RS_hasWeapon(weapon_type)) {
        if (RS_characterGetWeapon(RS_getCharacter()) && RS_getHeldWeaponType() == RS_characterGetWeapon(RS_getCharacter())->weapon_type)
            amounts[RS_getHeldWeaponType()] = (int)RS_characterGetWeapon(RS_getCharacter())->RS_getAmmo(0);
        RS_setHeldWeapon(weapon_type);
    }
}

// The best weapon of those that shoot that a player on foot has: the one with the highest type.
int PLAYERactor::RS_getBestGun()
{
    if (RS_getWeaponTypesConst()->RS_getCount()) {
        mmlConstListItr<OBJcharacterWeapon::WEAPON_TYPE> type;
        int best = 0;
        int is_found = 0;

        for (type = RS_getWeaponTypesConst()->RS_begin(); type != RS_getWeaponTypesConst()->RS_end(); ++type) {
            if (RS_weaponTypeIsGun(*type)) {
                if (*type > best)
                    best = *type;
                is_found = 1;
            }
        }
        if (is_found)
            return best;
    }
    return ACTOR_NO_WEAPON;
}

// The light saber that a player on foot has, or ACTOR_NO_WEAPON.
int PLAYERactor::RS_getLightSaberType()
{
    if (!RS_getWeaponTypesConst()->RS_getCount())
        return ACTOR_NO_WEAPON;

    mmlConstListItr<OBJcharacterWeapon::WEAPON_TYPE> type;

    for (type = RS_getWeaponTypesConst()->RS_begin(); type != RS_getWeaponTypesConst()->RS_end(); ++type) {
        if (RS_weaponTypeIsLightSaber(*type))
            return *type;
    }
    return ACTOR_NO_WEAPON;
}

// A player on foot takes the next weapon that shoots; after the last one the first of his weapons.
void PLAYERactor::RS_selectNextGun()
{
    if (RS_getWeaponTypes()->RS_getCount()) {
        mmlConstListItr<OBJcharacterWeapon::WEAPON_TYPE> type;

        for (type = RS_getWeaponTypes()->RS_begin(); type != RS_getWeaponTypes()->RS_end(); ++type) {
            if (*type == RS_getHeldWeaponType()) {
                ++type;
                break;
            }
        }
        if (type != RS_getWeaponTypes()->RS_end()) {
            for (; type != RS_getWeaponTypes()->RS_end(); ++type) {
                if (RS_weaponTypeIsGun(*type)) {
                    RS_selectWeapon(*type);
                    break;
                }
            }
        } else {
            RS_selectWeapon(*RS_getWeaponTypes()->RS_begin());
        }
    }
}

// A player on foot strikes with his light saber. place: what he strikes at, how high it is chooses the strike; 0: his target. strike: only for
// one on a rope, 4: the next one.
void PLAYERactor::RS_strikeWithSaber(const Vec3 *place, int strike)
{
    WeaponTarget target;
    Vec3 point;

    if (!place && targeting->RS_getTarget(&target)) {
        R3Object *object = RS_handleToObject(target.object_handle);

        if (object) {
            object->RS_getAimPoint(target.point, &point);
            place = &point;
        }
    }

    OBJcharacterWeaponLightSaber *saber = RS_characterGetLightSaber(RS_getCharacter());

    if (saber) {
        if (RS_getActorState() == ACTOR_CLIMBS) {
            int next = strike == 4 ? 0 : strike;

            if (saber->RS_isStriking() && strike == 4) {
                next = 4;
                if (RS_getInput()->button_up_times[BUTTON_SABER] <= 0.2f) {
                    switch (saber->strike) {
                    case 0:
                        next = 1;
                        break;
                    case 1:
                        next = 2;
                        break;
                    }
                }
                if (next != 4)
                    saber->strike = next;
            } else {
                RS_saberStartCombo(saber, next);
            }
        } else {
            const Transform &transform = RS_getCharacter()->transform;
            float height;
            int animation;

            if (place)
                height = place->u.values[1] - transform.position.u.values[1];
            else
                height = 0.8f;

            int is_moving = 1;

            if (RS_getActorState() == ACTOR_STANDS || (RS_getActorState() == ACTOR_WALKS && RS_getTransform()->speed <= RS_getWalkSpeed()))
                is_moving = 0;
            if (is_moving) {
                if (height > 1.0f)
                    animation = STRIKE_MOVING_HIGH;
                else if (height > 0.7f)
                    animation = STRIKE_MOVING_MIDDLE_1 + (RS_randInt() & 1);
                else
                    animation = STRIKE_LOW;
            } else {
                if (height > 1.0f)
                    animation = STRIKE_STANDING_HIGH;
                else if (height > 0.7f)
                    animation = STRIKE_STANDING_MIDDLE_1 + (RS_randInt() & 1);
                else
                    animation = STRIKE_LOW;
            }
            RS_getCharacter()->RS_startStrike(animation, is_moving);
            if (RS_getCharacter()->RS_isStriking() && !RS_getCharacter()->strike_is_on_top)
                RS_setActorState(ACTOR_STRIKES);
        }
    }
}

// Whether a player on foot can hold his weapon up now: not while he has none, strikes, or rolls; on a rope and while he falls not if he holds one
// that shoots.
int PLAYERactor::RS_canAim()
{
    if (RS_getHeldWeaponType() == ACTOR_NO_WEAPON || RS_getCharacterConst()->RS_isStriking() || RS_getCharacterConst()->RS_hasState()
        || RS_getActorState() == ACTOR_ROLLS || RS_getActorState() == ACTOR_IS_DESTROYED || RS_isSwitchingCraft() || ((RS_getActorState() == ACTOR_CLIMBS || RS_getActorState() == ACTOR_FALLS) && RS_weaponTypeIsGun(RS_getHeldWeaponType())))
        return 0;
    return 1;
}

// The buttons for the weapons of a player on foot, for one frame: he changes between one that shoots and his light saber, strikes with it or blocks
// shots, or holds his weapon up.
void PLAYERactor::RS_updateWeaponButtons()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        int type = RS_characterGetWeapon(RS_getCharacter())->weapon_type;

        amounts[type] = (int)RS_characterGetWeapon(RS_getCharacter())->RS_getAmmo(0);
    }
    if (RS_getInput()->RS_getButton(BUTTON_CHANGE_WEAPON) != 0.0f) {
        if (RS_weaponTypeIsGun(RS_getHeldWeaponType())) {
            if (RS_getLightSaberType() != ACTOR_NO_WEAPON)
                RS_setWeaponButtons(1, 1);
        } else if (RS_getBestGun() != ACTOR_NO_WEAPON) {
            RS_setWeaponButtons(0, 1);
        }
    }

    int other_type = RS_getLightSaberType();
    OBJcharacterType2 *with_cloth = dynamic_cast<OBJcharacterType2 *>(RS_getCharacter());

    if (with_cloth)
        with_cloth->RS_stopBlocking();
    if (other_type != ACTOR_NO_WEAPON) {
        if (with_cloth && RS_getInput()->RS_getButtonTime(BUTTON_BLOCK) > 0.4f) {
            with_cloth->RS_startBlocking();
        } else if (RS_inputGetSaberButton(RS_getInput()) != 0.0f) {
            if (RS_getHeldWeaponType() != other_type) {
                RS_selectWeapon(other_type);
                RS_setAiming(1);
            } else {
                RS_strikeWithSaber(0, 4);
            }
        } else if (RS_getHeldWeaponType() == other_type && RS_actorGetAimButton(RS_getInput()) > 0.2f) {
            RS_selectWeapon(RS_getBestGun());
        }
    }
    if (!RS_canAim())
        RS_setAiming(0);

    OBJcharacterWeaponLightSaber *saber = RS_characterGetLightSaber(RS_getCharacter());

    if (saber && !saber->RS_isStriking())
        RS_setAiming(0);
    if (!RS_getCharacter()->RS_hasState() && !RS_getCharacter()->RS_isStriking() && !RS_getIdleState()) {
        if (RS_isAiming())
            RS_getCharacter()->RS_startAiming();
        else
            RS_getCharacter()->RS_stopAiming();
    }
}

// A player on foot: whether he can fire now. Not while he rolls, strikes, or changes to another craft.
int PLAYERactor::RS_canFire()
{
    if (RS_getCharacter()->RS_hasState() || RS_getCharacter()->RS_isStriking() || RS_isSwitchingCraft())
        return 0;

    ActorState now = RS_getActorState();

    if (now == ACTOR_ROLLS || now == ACTOR_IS_DESTROYED)
        return 0;
    return RS_getCharacter()->RS_canFire();
}

// Where a player on foot shoots from: the end of his weapon, or a node of his own model. Without one it is his own place.
void PLAYERactor::RS_getMuzzle(Transform *place)
{
    if (RS_getMuzzleNode() < 0) {
        *place = *RS_getTransform();
    } else {
        OBJcharacterWeapon *weapon = RS_characterGetWeapon(RS_getCharacter());

        if (weapon && weapon->RS_shootsFromModel()) {
            RS_modelInstanceGetPartTransform(place, weapon->model_handle, weapon->matrix, 0);
        } else {
            RS_modelGetNodeTransform(place, RS_getObject()->model_handle, RS_getTransform(), RS_getMuzzleNode());
            place->rotation[2] = RS_getTransform()->rotation[2];
            RS_transformStraighten(place);
        }
    }
}

// Whether the player on foot presses button 12 or 13, which strike with the light saber.
float RS_inputGetSaberButton(Input *input)
{
    float first = input->RS_getButton(BUTTON_SABER);
    float second = input->RS_getButton(BUTTON_OTHER_SABER);

    return second >= first ? second : first;
}

// A player on foot loses all his weapons.
void PLAYERactor::RS_removeAllWeaponTypes()
{
    if (RS_characterGetWeapon(RS_getCharacter()))
        RS_characterGetWeapon(RS_getCharacter())->RS_takeFromPlayer();
    RS_getWeaponTypes()->RS_clear();
    RS_setHeldWeapon(ACTOR_NO_WEAPON);
}

// A player on foot takes the best weapon that he has.
void PLAYERactor::RS_selectBestWeapon(int flags, int reason)
{
    if (RS_getBestGun() == ACTOR_NO_WEAPON && RS_getLightSaberType() != ACTOR_NO_WEAPON) {
        RS_setWeaponButtons(1, 1);
    } else {
        RS_setWeaponButtons(0, 0);
        RS_setHeldWeapon(RS_getBestGun());
    }
}

// A player on foot loses all weapons that shoot but the first one, if his settings say so.
void PLAYERactor::RS_removeExtraGuns()
{
    if (RS_getActorConfig()->loses_weapons) {
        for (int i = 0; i < ACTOR_WEAPON_COUNT; i++) {
            if (RS_weaponTypeIsGun(i) && i) {
                List<OBJcharacterWeapon::WEAPON_TYPE> *types = RS_getWeaponTypes();
                OBJcharacterWeapon::WEAPON_TYPE weapon_type = (OBJcharacterWeapon::WEAPON_TYPE)i;

                types->RS_removeAll(weapon_type);
                amounts[i] = -1;
            }
        }
    }
}

// A player on foot: takes the weapon that he holds away from him, if it is of this type.
void PLAYERactor::RS_removeHeldWeapon(int weapon_type)
{
    int held_type = RS_getHeldWeaponType();

    if (held_type == weapon_type)
        RS_removeWeaponType((OBJcharacterWeapon::WEAPON_TYPE)held_type);
}

// A player on foot strikes with his light saber, but not while he jumps.
void PLAYERactor::RS_strikeOnGround(int unk_r4, int animation)
{
    if (RS_characterGetLightSaber(RS_getCharacter())) {
        int strike = 0;

        if (animation != NO_STRIKE)
            strike = animation;
        if (!RS_getCharacter()->RS_isStriking())
            RS_getCharacter()->RS_startStrike(strike, 1);
    }
}

// A player on foot gets a weapon of this type in his hand.
void PLAYERactor::RS_setHeldWeapon(int weapon_type)
{
    held_weapon_type = weapon_type;
    RS_characterSetWeaponType(RS_getCharacter(), weapon_type, 0);
}

// A player on foot: aims his character by two angles, which are in degrees here and in radians there.
void PLAYERactor::RS_aimByAngles(float yaw, float pitch)
{
    RS_getCharacter()->RS_aimInDirection(RS_toRadians(yaw), RS_toRadians(pitch));
}

// A player on foot: aims his character at a place.
void PLAYERactor::RS_aimAtPoint(const Vec3 &point)
{
    RS_getCharacter()->RS_aimAt(point);
}

// A player on foot: turns his character by two angles, which are in degrees here and in radians there.
void PLAYERactor::RS_lookByAngles(float yaw, float pitch)
{
    RS_getCharacter()->RS_lookAngles(RS_toRadians(yaw), RS_toRadians(pitch));
}

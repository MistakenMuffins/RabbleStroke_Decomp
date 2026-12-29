// The classes OBJstormTrooperPadCharacterAI, OBJtrooperCharacterAI and OBJstormTrooperPadCharacter.

class type_info;
#pragma implementation "OBJstormTrooperPadCharacterAI"
#pragma implementation "OBJstormTrooperPadCharacter"
#pragma implementation "OBJtrooperCharacterAI"
#pragma implementation "OBJtrooperCharacter"

#include "characters/character.h"
#include "globals.h"
#include "level_data/object_create.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJstormTrooperPadCharacter<TrooperCharacter>;
template struct OBJtrooperCharacterAI<StormTrooperPadCharacterAI, L3D_ai_ImperialStormTrooperPadBot, OBJstormTrooperPadCharacter<TrooperCharacter>, OBJcharacterWeapon::WEAPON_TYPE_13, WPNgenericTrooper, AIMOVEcharacterType1>;
template struct OBJstormTrooperPadCharacterAI<L3D_ai_ImperialStormTrooperPadBot, OBJstormTrooperPadCharacter<TrooperCharacter> >;

// The flags that the bot of a storm trooper on a pad has at first: it throws grenades and does not shoot, or it shoots with the stun gun.
template <> int StormTrooperPadCharacterAI::RS_getBotFlags()
{
    if (armament == TROOPER_PAD_GRENADES)
        return BOT_HOLDS_FIRE | BOT_HAS_GRENADES;
    return BOT_USES_WEAPON_2;
}

// Gives the weapon that the computer fires.
template <> AIfire *StormTrooperPadCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

// How a storm trooper on a pad is animated: with both hands on his stun rifle, or without a weapon if he throws grenades.
template <> int StormTrooperPadCharacterAI::RS_getGrip()
{
    if (armament != TROOPER_PAD_STUN_GUN)
        return TYPE1_UNARMED;
    return TYPE1_TWO_HANDED;
}

template <> void OBJstormTrooperPadCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

// Sets up a storm trooper on a pad from the level data. That says what he fights with, or it is left to chance.
template <> void StormTrooperPadCharacterAI::RS_initWithArmament(L3Dobject *l3d_obj)
{
    armament = ((L3DstormTrooperPad *)l3d_obj)->armament;
    if (armament == TROOPER_PAD_ANY)
        armament = (RS_randInt() >> 7 & 1) + TROOPER_PAD_STUN_GUN;
    OBJstormTrooperPadCharacterAI__RS_initFromLevel(this, l3d_obj);
}

// Gives a storm trooper on a pad what he needs, and his stun rifle if he fights with that.
template <> void StormTrooperPadCharacterAI::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
    if (armament == TROOPER_PAD_STUN_GUN)
        RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE, 0);
}

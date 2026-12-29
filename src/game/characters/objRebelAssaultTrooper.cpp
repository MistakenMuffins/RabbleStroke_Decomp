// The classes OBJrebelAssaultTrooperCharacterAI and OBJrebelAssaultTrooperCharacter.

class type_info;
#pragma implementation "OBJrebelAssaultTrooperCharacterAI"
#pragma implementation "OBJrebelAssaultTrooperCharacter"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJtrooperCharacterAI"

#include "characters/character.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJrebelAssaultTrooperCharacter<TrooperCharacter>;
template struct OBJtrooperCharacterAI<RebelAssaultTrooperCharacterAI, L3D_ai_RebelAssaultTrooperBot, OBJrebelAssaultTrooperCharacter<TrooperCharacter>, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, WPNgenericTrooper, AIMOVEcharacterType1>;
template struct OBJrebelAssaultTrooperCharacterAI<L3D_ai_RebelAssaultTrooperBot, OBJrebelAssaultTrooperCharacter<TrooperCharacter> >;

template <> AIfire *RebelAssaultTrooperCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

// Sets up a rebel assault trooper as all troopers.
template <> void OBJrebelAssaultTrooperCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_REBEL_ASSAULT_TROOPER;
}

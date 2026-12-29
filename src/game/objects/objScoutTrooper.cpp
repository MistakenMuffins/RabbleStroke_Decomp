// The classes OBJscoutTrooperCharacterAI and OBJscoutTrooperCharacter.

class type_info;
#pragma implementation "OBJscoutTrooperCharacterAI"
#pragma implementation "OBJscoutTrooperCharacter"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJtrooperCharacterAI"

#include "audio/events.h"
#include "characters/character.h"
#include "objects/object.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJscoutTrooperCharacter<TrooperCharacter>;
template struct OBJtrooperCharacterAI<ScoutTrooperCharacterAI, L3D_ai_ImperialScoutTrooperBot, OBJscoutTrooperCharacter<TrooperCharacter>, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, WPNgenericTrooper, AIMOVEcharacterType1>;
template struct OBJscoutTrooperCharacterAI<L3D_ai_ImperialScoutTrooperBot, OBJscoutTrooperCharacter<TrooperCharacter> >;

template <> void OBJscoutTrooperCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int kind)
{
    OBJcharacterWeapon *held = weapon == 0 ? RS_characterGetWeapon(this) : RS_characterGetSecondWeapon(this);

    if (held)
        held->RS_playWeaponSound(weapon, sound_object, kind);
    else
        RS_eventPlayAtPlace(sound_object, "stt_longrifle_laser");
}

template <> int OBJscoutTrooperCharacter<TrooperCharacter>::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "scouttrooper_die");
    return 1;
}

template <> AIfire *ScoutTrooperCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

template <> void OBJscoutTrooperCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

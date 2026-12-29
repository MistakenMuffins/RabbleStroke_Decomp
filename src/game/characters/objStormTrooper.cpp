// The classes OBJstormTrooperCharacterAI and OBJstormTrooperCharacter.

class type_info;
#pragma implementation "OBJstormTrooperCharacterAI"
#pragma implementation "OBJstormTrooperCharacter"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJtrooperCharacterAI"

#include "audio/events.h"
#include "characters/character.h"
#include "graphics/side_pictures.h"
#include "objects/object.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJstormTrooperCharacter<TrooperCharacter>;
template struct OBJtrooperCharacterAI<StormTrooperCharacterAI, L3D_ai_ImperialStormTrooperBot, StormTrooperCharacter, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, WPNgenericTrooper, AIMOVEcharacterType1>;
template struct OBJstormTrooperCharacterAI<L3D_ai_ImperialStormTrooperBot, StormTrooperCharacter>;

template <> int StormTrooperCharacter::RS_getPicture()
{
    return CHARACTER_PICTURE_STORM_TROOPER;
}

// The weapon that he holds plays its own sound. Without one it is that of a long rifle.
template <> void StormTrooperCharacter::RS_playWeaponSound(int weapon, void *sound_object, int kind)
{
    OBJcharacterWeapon *held = weapon == 0 ? RS_characterGetWeapon(this) : RS_characterGetSecondWeapon(this);

    if (held)
        held->RS_playWeaponSound(weapon, sound_object, kind);
    else
        RS_eventPlayAtPlace(sound_object, "stt_longrifle_laser");
}

template <> int StormTrooperCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

// Gives the weapon that the computer fires.
template <> AIfire *StormTrooperCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

template <> void StormTrooperCharacter::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

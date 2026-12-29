// The class OBJbobaFettCharacter, and OBJtrooperCharacter for the troopers with a WPNgenericTrooper.

class type_info;
#pragma implementation "OBJbobaFettCharacter"
#pragma implementation "OBJtrooperCharacter"

#include "audio/events.h"
#include "characters/character.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJbobaFettCharacter<TrooperCharacter>;

template <> void OBJbobaFettCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

template <> void OBJbobaFettCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

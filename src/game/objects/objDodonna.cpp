
class type_info;
#pragma implementation "OBJdodonnaCharacter"
#pragma implementation "OBJtrooperCharacter"

#include "audio/events.h"
#include "characters/character.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJdodonnaCharacter<TrooperCharacter>;

template <> void OBJdodonnaCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

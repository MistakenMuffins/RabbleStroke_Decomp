
class type_info;
#pragma implementation "OBJtychoCharacter"

#include "audio/events.h"
#include "characters/character.h"

template struct OBJtychoCharacter<TrooperCharacter>;

template <> void OBJtychoCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

template <> void OBJtychoCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

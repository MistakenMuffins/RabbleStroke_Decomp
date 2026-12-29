
class type_info;
#pragma implementation "OBJniktoCharacter"
#pragma implementation "OBJtrooperCharacter"

#include "audio/events.h"
#include "characters/character.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJniktoCharacter<TrooperCharacter>;

template <> void OBJniktoCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

template <> void OBJniktoCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "barge_gunner_laser");
}

template <> int OBJniktoCharacter<TrooperCharacter>::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

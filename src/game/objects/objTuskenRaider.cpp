
class type_info;
#pragma implementation "OBJtuskenRaiderCharacter"

#include "audio/events.h"
#include "characters/character.h"

template <> int TuskenRaiderCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TUSKEN_RAIDER;
}

template struct OBJtuskenRaiderCharacter<TrooperCharacter>;

template <> void OBJtuskenRaiderCharacter<TrooperCharacter>::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

template <> void OBJtuskenRaiderCharacter<TrooperCharacter>::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

template <> int OBJtuskenRaiderCharacter<TrooperCharacter>::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

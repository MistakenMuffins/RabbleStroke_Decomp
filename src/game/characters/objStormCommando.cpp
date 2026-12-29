// The classes OBJstormCommandoCharacterAI, OBJtrooperCharacterAI and OBJstormCommandoCharacter.

class type_info;
#pragma implementation "OBJstormCommandoCharacterAI"
#pragma implementation "OBJstormCommandoCharacter"
#pragma implementation "OBJtrooperCharacterAI"
#pragma implementation "OBJtrooperCharacter"

#include "audio/events.h"
#include "characters/character.h"
#include "graphics/side_pictures.h"

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJstormCommandoCharacter<TrooperCharacter>;
template struct OBJtrooperCharacterAI<StormCommandoCharacterAI, L3D_ai_StormCommandoBot, StormCommandoCharacter, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, WPNgenericTrooper, AIMOVEcharacterType1>;
template struct OBJstormCommandoCharacterAI<L3D_ai_StormCommandoBot, StormCommandoCharacter>;

template <> int StormCommandoCharacter::RS_getPicture()
{
    return CHARACTER_PICTURE_STORM_COMMANDO;
}

// Sets up a storm commando as all troopers. The flat picture that stands for him from far away counts as one of a storm trooper.
template <> void StormCommandoCharacter::RS_init()
{
    OBJtrooperCharacter__RS_init(this);
    picture_kind = BLOKE_STORMTROOPER;
}

// His shots always have the sound of a rifle, whatever he holds.
template <> void StormCommandoCharacter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "rifle_laser");
}

template <> int StormCommandoCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "stormtrooper_die");
    return 1;
}

// The flags that the bot of a storm commando has at first: the usual ones, and it plays animations while it attacks.
template <> int StormCommandoCharacterAI::RS_getBotFlags()
{
    return AIMOVE::RS_getBotFlags() | BOT_PLAYS_IN_ATTACK;
}

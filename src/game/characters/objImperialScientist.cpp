// The class OBJimperialScientistCharacter.

class type_info;
#pragma implementation "OBJimperialScientistCharacter"

#include "characters/character.h"

template struct OBJimperialScientistCharacter<OBJcharacterType1>;

// Sets up an imperial scientist, who never has a weapon.
template <> void OBJimperialScientistCharacter<OBJcharacterType1>::RS_init()
{
    OBJcharacterType1::RS_init();
    picture_kind = BLOKE_STORMTROOPER;
    character_flags |= CHARACTER_FLAG_UNARMED;
}

template <> int OBJimperialScientistCharacter<OBJcharacterType1>::RS_getGrip()
{
    return TYPE1_UNARMED;
}

// The classes OBJrebelHothTrooperCharacterAI and OBJrebelHothTrooperCharacter.

class type_info;
#pragma implementation "OBJrebelHothTrooperCharacterAI"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJrebelHothTrooperCharacter"
#pragma implementation "OBJtrooperCharacterAI"

#include "characters/character.h"
#include "graphics/side_pictures.h"

template <> int OBJrebelHothTrooperCharacter<TrooperCharacter>::RS_getPicture()
{
    return CHARACTER_PICTURE_REBEL_SNOW_TROOPER;
}

template <> AIfire *RebelHothTrooperCharacterAI::RS_getMainWeapon()
{
    return &weapon;
}

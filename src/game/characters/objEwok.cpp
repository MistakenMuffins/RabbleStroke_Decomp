// The classes OBJewokCharacter and OBJewokCharacterAI, an Ewok that the computer controls.

class type_info;
#pragma implementation "OBJewokCharacterAI"
#pragma implementation "OBJewokCharacter"
#pragma implementation "OBJcharacterEwokSuperset"
#pragma implementation "OBJcharacterEwokSupersetAI"

#include "characters/character.h"
#include "graphics/side_pictures.h"

extern unsigned char next_ewok_model; // which one is next

int OBJewokCharacter::RS_getPicture()
{
    return CHARACTER_PICTURE_EWOK;
}

// The model of an Ewok: each new one gets the next of three.
const char *OBJewokCharacterAI::RS_getOwnModelName()
{
    unsigned int number = next_ewok_model;
    if (next_ewok_model == 2)
        next_ewok_model = 0;
    else
        next_ewok_model++;

    const char *model_names[3] = { "grndEwokBrown", "grndEwokGrey", "grndEwokStripe" };
    return model_names[number];
}

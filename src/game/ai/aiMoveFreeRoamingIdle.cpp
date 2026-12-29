#include "characters/character.h"
#include "globals.h"

// A roaming character that stands still starts its second animation for standing once a second. Only a character of type 1 does it.
void RS_roamUpdateIdleAnimation(AIMOVEfreeRoaming *roaming, OBJcharacter *)
{
    roaming->state_data.stand.animation_time -= frame_seconds;
    if (roaming->state_data.stand.animation_time <= 0.0f) {
        roaming->state_data.stand.animation_time = 1.0f;
        OBJcharacter *character = roaming->move->RS_getType1Character();
        if (character)
            RS_astPlay(*character, TYPE1_ANIMATION_IDLE_2, 1.0f, 0);
    }
}

// The classes OBJlandoCharacterIK and OBJlandoCharacterIKAI, a Lando that the computer controls. He has the same weapons as Han.

class type_info;
#pragma implementation "OBJlandoCharacterIK"
#pragma implementation "OBJlandoCharacterIKAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "player/player.h"

extern const char *const lando_animation_names[];
extern const FootTimes lando_foot_times[];
extern const NodeNames lando_node_names;

static const char lando_class_name[] = "lando";

template <class CHARACTER, class MOVE>
OBJlandoCharacterIKAI<CHARACTER, MOVE>::OBJlandoCharacterIKAI(int type) : CHARACTER(type), MOVE(this)
{
}

template <> const char *const *LandoCharacter::RS_getAnimationNames()
{
    return lando_animation_names;
}

// Whose animations Lando has, by the name of his class and the number of his AstClips.
template <> void LandoCharacter::RS_getAnimationClass(const char **class_name, int *clips)
{
    *class_name = lando_class_name;
    *clips = 54;
}

template <> const FootTimes *LandoCharacter::RS_getAllFootTimes()
{
    return lando_foot_times;
}

// Lando's foot touches the ground: plays a footstep at the node of his model that RS_getFootNode gives, or at himself if there is none. Only some of the
// animations have footsteps.
template <> void LandoCharacter::RS_playFootstep(int foot, int unused, int is_down)
{
    if (is_down) {
        Transform node_transform;
        const Transform *place;
        int node = RS_getFootNode(foot);
        if (node == -1) {
            place = &transform;
        } else {
            RS_modelGetNodeTransform(&node_transform, model_handle, &transform, node);
            place = &node_transform;
        }
        switch (current_animation) {
        case 4: // walks ahead
        case 5: // walks back
        case 9: // turns left
        case 10: // turns right
            RS_footstepPlay(place, 0, 0, 1);
            break;
        case 7: // jogs back
        case 8: // runs
            RS_footstepPlay(place, 0, 0, 0);
            break;
        }
    }
}

// Sets up Lando without an AI: what all such characters share, his weapon and his object types.
inline void RS_setUpCharacter(LandoCharacter *character)
{
    character->RS_initShared();
    character->RS_initWeapons(character);
    RS_objectAddType(character, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(character, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    character->uses_leg_ik = 1;
}

template <> void LandoCharacter::RS_init()
{
    RS_setUpCharacter(this);
}

template <> void LandoCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
}

// Updates Lando for one frame when the computer does not control him: the character, then his weapons.
template <> void LandoCharacter::RS_update()
{
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

// Lando holds another weapon: his laser fires from the muzzle of that.
template <> void LandoCharacter::RS_setMuzzleObject(int handle)
{
    OBJcharacterType2::RS_setMuzzleObject(handle);
    OBJHanWeapons::RS_setMuzzleObject(handle);
}

template <> void LandoCharacter::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

template <> const NodeNames *LandoCharacter::RS_getParts()
{
    return &lando_node_names;
}

// Creates Lando with an AI.
template <> LandoCharacterAI *LandoCharacterAI::RS_create(int type)
{
    return new LandoCharacterAI(type);
}

template <> void LandoCharacterAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJcharacterType2::RS_free();
    delete this;
}

// Sets up Lando when the computer controls him: the character itself, his AI, his animation and his weapon, a blaster.
template <> void LandoCharacterAI::RS_initFromLevel(void *record)
{
    RS_setUpCharacter(this);
    RS_aiInit(record, AI_SETS_ALL, 4);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_astStartPlaying(*this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_BLASTER, 0);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_FRIEND);
    RS_createCape();
}

template <> void LandoCharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJcharacterType2::RS_updateShared();
    RS_weaponsUpdate(*this);
}

template <> int LandoCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

template <> AIMOVE *LandoCharacterAI::RS_getAi()
{
    return this;
}

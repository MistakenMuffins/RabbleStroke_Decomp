// The classes OBJtaunTaunCharacter, AIMOVEtaunTaunCharacter, OBJtaunTaunCharacterAI, OBJtaunTaunLukeCharacter, AIMOVEtaunTaunLukeCharacter and more.

class type_info;
#pragma implementation "OBJtaunTaunCharacter"
#pragma implementation "AIMOVEtaunTaunCharacter"
#pragma implementation "OBJtaunTaunCharacterAI"
#pragma implementation "OBJtaunTaunLukeCharacter"
#pragma implementation "AIMOVEtaunTaunLukeCharacter"
#pragma implementation "OBJtaunTaunLukeCharacterAI"

#include "animation/animation.h"
#include "audio/atmosphere.h"
#include "audio/events.h"
#include "characters/character.h"
#include "characters/tauntaun.h"
#include "globals.h"
#include "objects/object.h"
#include "player/player_kinds.h"

extern const NodeNames tauntaun_node_names;
extern AnimationSet tauntaun_animations; // of a tauntaun without a rider: only one, for standing
extern const char *const tauntaun_animation_names[];
extern const char *const tauntaun_luke_player_animation_names[];
extern const NodeNames tauntaun_luke_node_names;
extern const AnimationSet tauntaun_luke_animations;
extern const int tauntaun_luke_aim_nodes[]; // the node of his model that others aim at
extern const int tauntaun_foot_nodes[2]; // the left foot, then the right one
extern const char *const tauntaun_luke_ai_animation_names[];

OBJtaunTaunLukeCharacter *OBJtaunTaunLukeCharacter::RS_create(int type)
{
    return new OBJtaunTaunLukeCharacter(type);
}

// A step in the animation of the tauntaun with Luke: the sound of the foot that is put down, and its print.
void RS_taunTaunLukeOnStep(AnimEvent *event)
{
    OBJtaunTaunLukeCharacter *character = static_cast<OBJtaunTaunLukeCharacter *>(event->player->handler);
    unsigned char foot = (unsigned char)*(const float *)event->values;
    Transform foot_place; // only written
    int node = character->RS_getFootNode(foot);

    if (node == -1)
        foot_place = character->transform;
    else
        RS_modelGetNodeTransform(&foot_place, character->model_handle, &character->transform, node);

    switch (event->number) {
    case ANIMATION_EVENT_FOOT_DOWN:
        character->RS_playFootstep(foot, 0, 1);
        character->RS_leaveFootprint(foot, 1);
        break;
    }
}

// Updates Luke on his tauntaun for one frame when the computer controls him. On its path the tauntaun stays on the ground, or jumps until it is down there
// again.
void OBJtaunTaunLukeCharacterAI::RS_update()
{
    AIMOVE &move = *this;

    RS_aiUpdate(frame_seconds);
    if (move.control == 0) {
        Transform &transform = RS_changeTransform();
        float height;

        RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &height, 0);
        if (!AIMOVEtaunTaunLukeCharacter::is_jumping) {
            transform.position.u.values[1] = height;
        } else {
            AIMOVEtaunTaunLukeCharacter::jump_height += jump_speed * frame_seconds
                + jump_acceleration * 0.5f * frame_seconds * frame_seconds;
            jump_speed += jump_acceleration * frame_seconds;
            if (AIMOVEtaunTaunLukeCharacter::jump_height <= height) {
                AIMOVEtaunTaunLukeCharacter::jump_height = height;
                AIMOVEtaunTaunLukeCharacter::is_jumping = 0;
            }
            transform.position.u.values[1] = AIMOVEtaunTaunLukeCharacter::jump_height;
        }
    }
    RS_tauntaunLukeUpdate(*this);
}

// Constructor of Luke on a tauntaun when the computer controls him.
OBJtaunTaunLukeCharacterAI::OBJtaunTaunLukeCharacterAI(int type)
    : OBJtaunTaunLukeCharacter(type), AIMOVEtaunTaunLukeCharacter(this)
{
}

void OBJtaunTaunCharacter::RS_delete()
{
    RS_free();
    delete this;
}

// Gives a tauntaun without a rider its values and animations.
void OBJtaunTaunCharacter::RS_init()
{
    OBJcharacter::RS_init();
    node_names = &tauntaun_node_names;
    RS_astLoadAnimations(*this, 42, &tauntaun_animations, "tauntaunCharacter", tauntaun_animation_names, tauntaun_animations.name_count, 0);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
}

void OBJtaunTaunCharacter::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// A tauntaun without a rider takes no damage from a hit.
void OBJtaunTaunCharacter::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
}

// Updates a tauntaun without a rider for one frame.
void OBJtaunTaunCharacter::RS_update()
{
    OBJcharacter::RS_update();
}

int OBJtaunTaunCharacter::RS_getStandAnimation()
{
    return 0;
}

int OBJtaunTaunCharacter::RS_getWalkAnimation()
{
    return 0;
}

int OBJtaunTaunCharacter::RS_getRunAnimation()
{
    return 0;
}

int OBJtaunTaunCharacter::RS_getMoveAnimation(int *flags)
{
    *flags = 0;
    return 0;
}

// The names of its animations are only given when they are loaded, in RS_init.
const char *const *OBJtaunTaunCharacter::RS_getAnimationNames()
{
    return 0;
}

OBJcharacter *AIMOVEtaunTaunCharacter::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

OBJtaunTaunCharacterAI *OBJtaunTaunCharacterAI::RS_create(int type)
{
    return new OBJtaunTaunCharacterAI(type);
}

void OBJtaunTaunCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a tauntaun without a rider from the level data.
void OBJtaunTaunCharacterAI::RS_initFromLevel(L3Dobject *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 2);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a tauntaun for one frame: the character, then its AI.
void OBJtaunTaunCharacterAI::RS_update()
{
    OBJcharacter::RS_update();
    RS_aiUpdate(frame_seconds);
}

int OBJtaunTaunCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

void OBJtaunTaunLukeCharacter::RS_delete()
{
    RS_free();
    delete this;
}

// Gives Luke on his tauntaun the model, the animations and the weapon that he has as a player.
void OBJtaunTaunLukeCharacter::RS_initForPlayer()
{
    RS_initWithAnimations(tauntaun_luke_player_animation_names, 40, "taunTaunLukeCharacterPly");
}

// Releases what Luke on his tauntaun holds.
void OBJtaunTaunLukeCharacter::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Luke on his tauntaun takes no damage from a hit, only its sound is played.
void OBJtaunTaunLukeCharacter::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
}

// Updates Luke on his tauntaun for one frame.
void OBJtaunTaunLukeCharacter::RS_update()
{
    RS_tauntaunLukeUpdate(*this);
}

// The nodes of a tauntaun's feet.
int OBJtaunTaunLukeCharacter::RS_getFootNode(int foot)
{
    return tauntaun_foot_nodes[foot];
}

// The noise of a tauntaun's step, for its animations of walking and running.
void OBJtaunTaunLukeCharacter::RS_playFootstep(int, int, int)
{
    switch (current_animation) {
    case TAUNTAUN_ANIMATION_WALK:
    case TAUNTAUN_ANIMATION_TROT:
    case TAUNTAUN_ANIMATION_TURN:
        RS_eventPlayAtPlace(&transform, "footstep_tauntaun_walk_snow");
        break;
    case TAUNTAUN_ANIMATION_GALLOP:
        RS_eventPlayAtPlace(&transform, "footstep_tauntaun_run_snow");
        break;
    }
}

// A foot of the tauntaun with Luke is put down: it leaves a print.
void OBJtaunTaunLukeCharacter::RS_leaveFootprint(int foot, int is_down)
{
    if (is_down) {
        Transform place;

        RS_modelGetNodeTransform(&place, model_handle, &transform, RS_getFootNode(foot));
        RS_characterGetUprightAxes(this, place.rotation);
        RS_eventPlayAtPlace(&place, "VFX_footprintTaunTaun");
    }
}

int OBJtaunTaunLukeCharacter::RS_getDeathAnimation(Message *)
{
    return TAUNTAUN_ANIMATION_DEATH;
}

extern "C" {

// RS_setSoundOn for Luke on his tauntaun: starts or stops his sound.
void RS_wingmenTauntaunSetEngineEffect(OBJtaunTaunLukeCharacter *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "wingmen_tauntaun_engine");
    else
        RS_eventTurnOffAtObject(*object, "wingmen_tauntaun_engine");
}

}

int OBJtaunTaunLukeCharacter::RS_getStandAnimation()
{
    return TAUNTAUN_ANIMATION_STAND;
}

int OBJtaunTaunLukeCharacter::RS_getWalkAnimation()
{
    return TAUNTAUN_ANIMATION_TROT;
}

int OBJtaunTaunLukeCharacter::RS_getRunAnimation()
{
    return TAUNTAUN_ANIMATION_TROT;
}

// Which of its animations fits how fast it is: it stands, walks, or trots from 6 units per second on. The computer's tauntaun gallops then.
int OBJtaunTaunLukeCharacter::RS_getMoveAnimation(int *flags)
{
    const Transform *transform = &this->transform;

    int result;

    if (transform->speed != 0.0f) {
        *flags = ANIMATION_SPEED_AHEAD;
        result = TAUNTAUN_ANIMATION_WALK;
        if (!(transform->speed < 6.0f))
            result = TAUNTAUN_ANIMATION_TROT;
    } else {
        *flags = 0;
        result = TAUNTAUN_ANIMATION_STAND;
    }
    return result;
}

const char *const *OBJtaunTaunLukeCharacter::RS_getAnimationNames()
{
    return tauntaun_luke_ai_animation_names;
}

// Makes the weapon that a character is to get, in its usual hand.
void OBJcharacterType2::RS_makeWeapon()
{
    RS_characterMakeWeapon(this, 0);
}

// Luke on his tauntaun begins to aim.
void OBJtaunTaunLukeCharacter::RS_startAiming()
{
    RS_characterBlendInAiming(this, TAUNTAUN_ANIMATION_AIM, TAUNTAUN_ANIMATION_AIM);
}

// Luke on his tauntaun aims and looks this way, by two angles in radians.
void OBJtaunTaunLukeCharacter::RS_aimAngles(float yaw, float pitch)
{
    RS_lookAngles(yaw, pitch);
    yaw = yaw + 1.57079637f;
    gun_yaw = yaw;
    gun_pitch = pitch;
}

// Turns the arm of Luke on his tauntaun so that his weapon points to a place.
void OBJtaunTaunLukeCharacter::RS_aimAt(const Vec3 &place)
{
    R3Object *weapon = RS_handleToObject(weapon_handle);

    if (weapon)
        RS_aimNodeAtPlace(0, weapon->model_handle, &weapon->transform, &place, &gun_yaw, &gun_pitch, 3.1415927f, 0.0f, 1.5707964f, -1.5707964f,
            34.906586f, frame_seconds, 0);
}

// Sets where Luke on his tauntaun looks, by two angles in radians.
void OBJtaunTaunLukeCharacter::RS_lookAngles(float yaw, float pitch)
{
    head_yaw = yaw;
    head_pitch = -pitch;
}

// Luke on his tauntaun now holds another object: his laser fires from that.
void OBJtaunTaunLukeCharacter::RS_setMuzzleObject(int object_handle)
{
    OBJLukeWeapons &weapons = *this;

    RS_lukeWeaponsSetMuzzleObject(&weapons, object_handle);
}

// A tauntaun starts to jump to a place on the ground, unless it stands. It is there after the time that it needs with the speed that it has. gravity: 0: 10.
void AIMOVEtaunTaunLukeCharacter::RS_jumpToPlace(const Vec3 *place, float gravity)
{
    R3Object *object = this->object;
    Transform *transform = &object->transform;

    if (transform->speed != 0.0f) {
        is_jumping = 1;
        if (gravity == 0.0f)
            gravity = 10.0f;

        Vec3 end;
        end.u.values[0] = place->u.values[0];
        end.u.values[2] = place->u.values[2];
        RS_landscapeSampleHeight(end.u.values[0], end.u.values[2], &end.u.values[1], 0);

        float seconds = RS_vec3Distance(&object->transform.position, &end) / transform->speed;
        float height = transform->position.u.values[1];

        jump_height = height;
        jump_acceleration = -gravity;
        jump_speed = (end.u.values[1] - height) / seconds + gravity * 0.5f * seconds;
    }
}

OBJcharacter *AIMOVEtaunTaunLukeCharacter::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

// The weapon of Luke on his tauntaun.
AIfire *AIMOVEtaunTaunLukeCharacter::RS_getMainWeapon()
{
    return &static_cast<OBJtaunTaunLukeCharacterAI *>(object)->weapon;
}

// Makes Luke on his tauntaun, controlled by the computer.
OBJtaunTaunLukeCharacterAI *OBJtaunTaunLukeCharacterAI::RS_create(int type)
{
    return new OBJtaunTaunLukeCharacterAI(type);
}

// Deletes Luke on his tauntaun, with his weapons and his model.
void OBJtaunTaunLukeCharacterAI::RS_delete()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up Luke on his tauntaun from the level data, for the computer to control him.
void OBJtaunTaunLukeCharacterAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJtaunTaunLukeCharacter::RS_initWithAnimations(tauntaun_luke_ai_animation_names, 41, "taunTaunLukeCharacterAI");
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    weapon.RS_set(this, -1, l3d_obj, 0);
    RS_addWeapon(&weapon);
    RS_astStartPlaying(*this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_BLASTER, 0);
    RS_makeWeapon();
    AIMOVEtaunTaunLukeCharacter::is_jumping = 0;
    has_no_aim = 1;
}

// Sets up what Luke on his tauntaun has as a player and with an AI: his animations, his weapons and his object types.
// names: of his animations; clips: which AstClips; class_name: whose animations they are.
void OBJtaunTaunLukeCharacter::RS_initWithAnimations(const char *const *names, int clips, const char *class_name)
{
    OBJcharacter::RS_init();
    node_names = &tauntaun_luke_node_names;
    RS_setAimNodes(tauntaun_luke_aim_nodes, 1);
    RS_astLoadAnimations(*this, clips, &tauntaun_luke_animations, class_name, names, tauntaun_luke_animations.name_count, AST_BLENDS);
    RS_astSetEventCallback(*this, RS_taunTaunLukeOnStep);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_BLASTER, 0);
    RS_setSoundOn(1);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    has_no_aim = 0;
}

int OBJtaunTaunLukeCharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

void OBJtaunTaunLukeCharacterAI::RS_startAiming()
{
}

void OBJtaunTaunLukeCharacterAI::RS_aimAt(const Vec3 &)
{
}

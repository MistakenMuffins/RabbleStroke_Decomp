// The classes OBJsnowTrooperCharacter, AIMOVEsnowTrooperCharacter and OBJsnowTrooperCharacterAI.

class type_info;
#pragma implementation "OBJsnowTrooperCharacter"
#pragma implementation "AIMOVEsnowTrooperCharacter"
#pragma implementation "OBJsnowTrooperCharacterAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "characters/character_arms.h"
#include "characters/pickup.h"
#include "characters/trooper_bot.h"
#include "globals.h"
#include "graphics/side_pictures.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"

// The nodes and the parts of his model, by their places in snowtrooper_node_names.
enum {
    SNOW_NODE_MUZZLE = 0,
    SNOW_NODE_HEAD = 1,
    SNOW_NODE_HAND = 3, // the right one, which holds the rifle
    SNOW_PART_TORSO_TURN = 4,
    SNOW_PART_TORSO_TILT = 5,
    SNOW_PART_TORSO_UPRIGHT = 6,
    SNOW_PART_HEAD_TURN = 7,
    SNOW_PART_HEAD_TILT = 8, // the table gives it the name of the part before it, probably by mistake
    SNOW_PART_MOVE_X = 9, // these three move with the animations and say how those move him
    SNOW_PART_MOVE_Y = 10,
    SNOW_PART_MOVE_Z = 11
};

// His animations. The set for the model with little detail has the one for standing also in the place of the one for walking backwards.
enum {
    SNOW_ANIMATION_IDLE = 0,
    SNOW_ANIMATION_WALK = 1,
    SNOW_ANIMATION_WALK_BACKWARD = 2,
    SNOW_ANIMATION_RUN = 3,
    SNOW_ANIMATION_DEATH_1 = 4,
    SNOW_ANIMATION_DEATH_2 = 5
};

enum { SNOW_CLIPS_HIGH = 19, SNOW_CLIPS_LOW = 20 }; // AstHandler::clips for much and for little detail

extern const NodeNames snowtrooper_node_names;
extern const AnimationSet snowtrooper_low_animations;
extern const char *const snowtrooper_low_animation_names[];
extern const AnimationSet snowtrooper_high_animations;
extern const int snowtrooper_aim_nodes[]; // the node of his model that others aim at

// Keeps an angle within limit to both sides.
static inline void RS_limitAngle(float &angle, float limit)
{
    if (angle > limit)
        angle = limit;
    else if (angle < -limit)
        angle = -limit;
}

// Updates a snowtrooper for one frame: the parts of his model that turn when he aims and looks, what OBJcharacter::RS_update does for all characters, and his weapons.
// BUG: those parts never turn, because model_state never becomes CHARACTER_LOADING. RS_aimAt does nothing for the same reason.
void OBJsnowTrooperCharacter::RS_update()
{
    if (action == CHARACTER_IS_DEAD) {
        RS_MOVE_TOWARDS(gun_yaw, 0.0f, frame_seconds)
        if (character_flags & CHARACTER_FLAG_DEATH_OVER) {
            if (distance_factor < 1.0f) {
                distance_factor += frame_seconds;
                if (distance_factor > 1.0f)
                    distance_factor = 1.0f;
            }
        } else {
            if (distance_factor > 0.0f) {
                distance_factor -= frame_seconds * 5.0f;
                if (distance_factor < 0.0f)
                    distance_factor = 0.0f;
            }
        }
    } else if (model_state == CHARACTER_LOADING) {
        Transform node;
        float roll;
        float pitch;
        float heading;

        float turn = gun_yaw;
        float tilt = gun_pitch;
        RS_astSetPartValue(*this, SNOW_PART_TORSO_TURN, turn);
        RS_astSetPartValue(*this, SNOW_PART_TORSO_TILT, tilt);
        turn = head_yaw;
        tilt = head_pitch;
        RS_astSetPartValue(*this, SNOW_PART_HEAD_TURN, turn);
        RS_astSetPartValue(*this, SNOW_PART_HEAD_TILT, -tilt);

        // This part turns against the roll of his head, so that he stays upright.
        RS_modelGetNodeTransform(&node, model_handle, &transform, SNOW_NODE_HEAD);
        RS_transformGetAngles(&node, &roll, &pitch, &heading);
        if (roll > 3.1415927f)
            roll -= 6.2831855f;
        RS_limitAngle(roll, 3.4906585f); // 200 degrees, so this never does anything
        upright_turn -= roll;
        if (upright_turn > 3.1415927f)
            upright_turn -= 6.2831855f;
        else if (upright_turn < -3.1415927f)
            upright_turn += 6.2831855f;
        RS_astSetPartValue(*this, SNOW_PART_TORSO_UPRIGHT, upright_turn);
    }

    OBJcharacter::RS_update();
    OBJcharacterWeapon *weapon = (OBJcharacterWeapon *)RS_handleToObject(weapon_handle);
    if (weapon)
        weapon->RS_moveToHand();
    RS_weaponsUpdate(*this);
}

// Sets up a snowtrooper: his state, his AI and, if he has no bot, his weapon.
void OBJsnowTrooperCharacterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(this, RS_getModelName(), 4, 0);
    RS_initHighAnimation();
    RS_characterLoadModel(this);

    if (!bot) {
        weapon.RS_set(this, -1, record, 0);
        RS_addWeapon(&weapon);
    }

    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_characterSetWeaponType(this, OBJcharacterWeapon::WEAPON_TYPE_SNOW_TROOPER, 0);
    RS_characterLoadPictures(this);
    RS_aiCollisionAddFlags(nearby, NEARBY_CHARACTER | NEARBY_ENEMY);
}

// Constructor of the character.
OBJsnowTrooperCharacter::OBJsnowTrooperCharacter(int type) : OBJcharacter(type)
{
}

// Sets up a snowtrooper.
void OBJsnowTrooperCharacter::RS_init()
{
    OBJcharacter::RS_init();
    node_names = &snowtrooper_node_names;
    RS_initWeapon(this);
    picture_kind = BLOKE_IMPERIAL_SNOW_TROOPER;
    aims_weapon = 1;
    upright_turn = 0.0f;
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
    RS_objectAddType(this, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    distance_factor = 1.0f;
}

void OBJsnowTrooperCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacter::RS_free();
}

void OBJsnowTrooperCharacter::RS_playWeaponSound(int weapon, void *sound_object, int kind)
{
    OBJcharacterWeapon *held = weapon == 0 ? RS_characterGetWeapon(this) : RS_characterGetSecondWeapon(this);

    if (held)
        held->RS_playWeaponSound(weapon, sound_object, kind);
    else
        RS_eventPlayAtPlace(sound_object, "snt_rifle_laser");
}

int OBJsnowTrooperCharacter::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "snowtrooper_die");
    return 1;
}

int OBJsnowTrooperCharacter::RS_getStandAnimation()
{
    return SNOW_ANIMATION_IDLE;
}

int OBJsnowTrooperCharacter::RS_getWalkAnimation()
{
    return SNOW_ANIMATION_WALK;
}

int OBJsnowTrooperCharacter::RS_getRunAnimation()
{
    return SNOW_ANIMATION_RUN;
}

// Which of his animations fits how he moves: he stands, goes backwards if he moves more than 135 degrees away from where he looks, runs from 2.5 units
// per second on, or walks.
int OBJsnowTrooperCharacter::RS_getMoveAnimation(int *flags)
{
    const Transform *transform = &this->transform;

    if (transform->speed == 0.0f) {
        *flags = ANIMATION_SPEED_AHEAD;
        return SNOW_ANIMATION_IDLE;
    }
    *flags = ANIMATION_SPEED_AHEAD;

    float way = RS_directionGetHeading(transform->velocity.u.values[0], transform->velocity.u.values[2]);
    float heading = RS_directionGetHeading(transform->rotation[2].u.values[0], transform->rotation[2].u.values[2]);
    float difference = RS_angleDifference(way, heading);
    if (!(RS_abs(difference) < 2.3561945f))
        return SNOW_ANIMATION_WALK_BACKWARD;

    int result = SNOW_ANIMATION_WALK;
    if (transform->speed >= 2.5f)
        result = SNOW_ANIMATION_RUN;
    return result;
}

// The animation with which a snowtrooper dies: one of two, by chance.
int OBJsnowTrooperCharacter::RS_getDeathAnimation(Message *message)
{
    int chance = (unsigned char)RS_randInt();

    return chance < 144 ? SNOW_ANIMATION_DEATH_1 : SNOW_ANIMATION_DEATH_2;
}

int OBJsnowTrooperCharacter::RS_getUsualDeathAnimation()
{
    return SNOW_ANIMATION_DEATH_1;
}

// The animation for a hit: he has none of his own for that, so it is one of the two with which he dies, by chance.
int OBJsnowTrooperCharacter::RS_getHitAnimation(Message *message)
{
    int chance = (unsigned char)RS_randInt();

    return chance < 128 ? SNOW_ANIMATION_DEATH_1 : SNOW_ANIMATION_DEATH_2;
}

// Gives a snowtrooper his animations, those for the model with little detail. Nobody aims at a node of that one.
void OBJsnowTrooperCharacter::RS_initLowAnimation()
{
    RS_astLoadAnimations(*this, SNOW_CLIPS_LOW, &snowtrooper_low_animations, "snowTrooperCharacterLowDetailAI", snowtrooper_low_animation_names,
                         snowtrooper_low_animations.name_count, 0);
    RS_astSetVelocityParts(*this, SNOW_PART_MOVE_X, SNOW_PART_MOVE_Y, SNOW_PART_MOVE_Z);
    RS_setAimNodes(0, 0);
}

// Gives a snowtrooper his animations, those for the model with much detail, and the node that others aim at.
void OBJsnowTrooperCharacter::RS_initHighAnimation()
{
    RS_astLoadAnimations(*this, SNOW_CLIPS_HIGH, &snowtrooper_high_animations, "snowTrooperCharacterHighDetailAI", snowtrooper_high_animation_names,
                         snowtrooper_high_animations.name_count, 0);
    RS_astSetVelocityParts(*this, SNOW_PART_MOVE_X, SNOW_PART_MOVE_Y, SNOW_PART_MOVE_Z);
    RS_setAimNodes(snowtrooper_aim_nodes, 1);
}

// Gives a snowtrooper the animations for his second model, for that with little detail.
void OBJsnowTrooperCharacter::RS_initSecondLowAnimation()
{
    RS_astAddSecondModel(*this, SNOW_CLIPS_LOW, "snowTrooperCharacterLowDetailAI", snowtrooper_low_animation_names, snowtrooper_low_animations.name_count,
                         &far_model_instance);
}

// Gives a snowtrooper the animations for his second model, for that with much detail.
void OBJsnowTrooperCharacter::RS_initSecondHighAnimation()
{
    RS_astAddSecondModel(*this, SNOW_CLIPS_HIGH, "snowTrooperCharacterHighDetailAI", snowtrooper_high_animation_names, snowtrooper_high_animations.name_count,
                         &far_model_instance);
}

const char *const *OBJsnowTrooperCharacter::RS_getAnimationNames()
{
    return snowtrooper_high_animation_names;
}

// What the animation of a snowtrooper shows, for the pictures that stand for his model from far away.
int OBJsnowTrooperCharacter::RS_getAnimationKind()
{
    int animation = current_animation;

    if (animation == RS_getStandAnimation())
        return FIGURE_STANDS;
    else if (animation == RS_getWalkAnimation())
        return FIGURE_WALKS;
    else if (animation == RS_getRunAnimation())
        return FIGURE_RUNS;
    else if (animation == SNOW_ANIMATION_DEATH_1 || animation == SNOW_ANIMATION_DEATH_2)
        return FIGURE_DIES;
    else
        return FIGURE_STANDS;
}

int OBJsnowTrooperCharacter::RS_getPicture()
{
    return CHARACTER_PICTURE_SNOW_TROOPER;
}

// From how far away the model of a snowtrooper is shown: from everywhere 0.2 seconds after he has begun to fall down dead. When he lies there it goes back to
// the usual within a second.
float OBJsnowTrooperCharacter::RS_getModelDistanceFactor()
{
    return distance_factor;
}

// Makes the weapon that a snowtrooper is to get, for his right hand.
void OBJsnowTrooperCharacter::RS_makeWeapon()
{
    RS_characterMakeWeapon(this, SNOW_NODE_HAND);
}

// Lets him aim and look this way, by two angles in radians.
void OBJsnowTrooperCharacter::RS_aimAngles(float yaw, float pitch)
{
    RS_lookAngles(yaw, pitch);
    yaw = 1.57079637f - yaw;
    gun_yaw = yaw;
    gun_pitch = pitch;
}

// Turns a snowtrooper towards a place that he aims at, by 100 degrees per second at most. If he cannot turn so far (90 degrees to a side, 30 up or down) he
// goes back towards aiming straight ahead.
void OBJsnowTrooperCharacter::RS_aimAt(const Vec3 &point)
{
    if (model_state == CHARACTER_LOADING) {
        float yaw = gun_yaw;
        float pitch = gun_pitch;

        if (!RS_aimNodeAtPlace(SNOW_NODE_MUZZLE, model_handle, &transform, &point, &gun_yaw, &gun_pitch, 1.5707964f, -1.5707964f, 0.5235988f,
                -0.5235988f, 1.7453293f, frame_seconds, 0)) {
            gun_yaw = yaw;
            gun_pitch = pitch;
            RS_relaxAim();
        }
    }
}

void OBJsnowTrooperCharacter::RS_lookAngles(float yaw, float pitch)
{
    head_yaw = -yaw;
    head_pitch = -pitch;
}

// Gives the transform of the end of his rifle, or his own without a model.
void OBJsnowTrooperCharacter::RS_getRootTransform(Transform *result)
{
    if (model_handle)
        RS_modelGetNodeTransform(result, model_handle, &transform, SNOW_NODE_MUZZLE);
    else
        *result = transform;
}

OBJcharacter *AIMOVEsnowTrooperCharacter::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

// The weapon of a snowtrooper.
AIfire *AIMOVEsnowTrooperCharacter::RS_getMainWeapon()
{
    return &static_cast<OBJsnowTrooperCharacterAI *>(object)->weapon;
}

OBJsnowTrooperCharacterAI *OBJsnowTrooperCharacterAI::RS_create(int type)
{
    return new OBJsnowTrooperCharacterAI(type);
}

void OBJsnowTrooperCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

// Updates a snowtrooper for one frame: the character, then his AI.
void OBJsnowTrooperCharacterAI::RS_update()
{
    RS_updateDetail();
    OBJsnowTrooperCharacter::RS_update();
    RS_aiUpdate(frame_seconds);
}

const char *OBJsnowTrooperCharacterAI::RS_getLevelModelName()
{
    return 0;
}

const char *OBJsnowTrooperCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

// Something has hit a snowtrooper. When he dies from it he leaves a rifle to pick up, in one of five cases.
int OBJsnowTrooperCharacterAI::RS_handleMessage(Message *message)
{
    int was_dead = 0;
    if (this->health <= 0)
        was_dead = 1;

    int health = RS_takeHit(message, 0);
    if (!health && !was_dead)
        RS_pickupCreate(PICKUP_RIFLE, &transform, 0);
    return health;
}

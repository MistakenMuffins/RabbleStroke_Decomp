#ifndef CHARACTER_H
#define CHARACTER_H

#include "models/anim_range.h"
#include "system/array.h"
#include "objects/object_search.h"
#include "level_data/level_data.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "math/path_line.h"
#include "weapons/weapon.h"

// The other structs of the animations are in animation.h.
struct CLOTHmanager;
struct FootTimes; // in leg_ik.h
struct OBJacademyAABuildingAI;
struct AstPlayer;
struct AnimEvent;
struct BoundingBox; // in model.h

enum { AST_FADE = 0, AST_THROUGH = 1 };

// In AstTransition::value, for AST_THROUGH.
#define AST_SAME_SPEED 0.0f // as fast as the animation before
#define AST_NEW_SPEED -1000.0f // as fast as the animation after it

// How to get from one animation to another.
struct AstTransition {
    unsigned char from;
    unsigned char to;
    unsigned char kind; // AST_FADE, or AST_THROUGH: another animation comes in between
    unsigned char through; // that one
    float value; // AST_FADE: how many seconds; AST_THROUGH: the speed of the other one, or AST_SAME_SPEED or AST_NEW_SPEED
};

// The animations of one kind of character.
struct AnimationSet {
    unsigned char name_count;
    unsigned char transition_count;
    const unsigned char *const *groups; // of animations that do the same: how many, and then their numbers
    const AstTransition *transitions;
};

// AnimEvent::number of the events that the animations of characters and walkers pass on; its value is which foot, as a float.
enum { ANIMATION_EVENT_FOOT_DOWN, ANIMATION_EVENT_FOOT_UP };

struct AstHandler;

extern "C" float RS_astGetProgress(AstHandler *animation); // how much of the animation is over, from 0 to 1

// Plays animations.
struct AstHandler {
    const int *model_instance; // the object's model_handle
    const int *second_model_instance; // of a second model that moves with the first one, or 0
    const AnimationSet *animations;
    AstPlayer *ast_player; // or 0
    AstPlayer *second_player; // of the second model
    unsigned char clips; // which AstClips; NO_AST_CLIPS: none
    unsigned char second_clips;
    unsigned char player_kind; // see AST_BLENDS
    unsigned char velocity_parts[3]; // three parts of the model that say how the animation moves the object, or NO_VELOCITY_PARTS: the clip does
    unsigned char current_animation; // which animation plays
    unsigned char next_animation; // the one that comes after it, or NO_ANIMATION
    unsigned char animation_group; // the AnimationSet's group that it was taken from, or NO_ANIMATION_GROUP
    unsigned char overlay; // the second animation, or NO_ANIMATION
    unsigned char next_flags;
    unsigned char unused;
    float next_speed;
    float update_interval; // it moves on after so many seconds; 0: each frame
    float update_time; // until the next time
    float *part_weights[3]; // for each joint and then each node of the model, 0 or 1: three lists for animations that only move some of the parts
    const AstTransition *default_transition; // or 0: usual_ast_transition
    void (*event_callback)(AnimEvent *event); // for the events of its animations, or 0

    int RS_getAnimation() const { return current_animation; }
    float RS_getProgress() { return RS_astGetProgress(this); }
    inline void RS_deletePlayer();
    inline void RS_deleteSecondPlayer();
    int RS_hasPlayer() const { return ast_player ? 1 : 0; }
    float *RS_getPartWeights(int list) const { return part_weights[list]; }
    inline int RS_findTransition(int to) const; // from the animation that plays; returns the count if there is none

    AstHandler(R3Object *object) NAMED(AstHandler__ctor);
    virtual ~AstHandler();
    // These three: how the animation moves the object, in units per second: x to its side, z ahead.
    virtual Vec3 RS_getAnimationVelocity(); // as the clips that play say (RS_astGetAnimationVelocity)
    virtual Vec3 RS_getAnimationMotion(); // worked out from velocity_parts if it has them, else as the clips say (RS_astGetPartsVelocity)
    // as the first animation says, without the second one (RS_astGetFirstAnimationVelocity); LegIK takes the length of the steps from it
    virtual Vec3 RS_getFirstAnimationVelocity();
};

extern "C" void RS_astInit(AstHandler *handler, const int *model_instance); // gives it its first values

enum {
    NEARBY_GOES_FIRST = 0x1, // the others do not wait for each other because of it; walkers with two legs have it
    NEARBY_CHARACTER = 0x2, // all characters
    NEARBY_FRIEND = 0x4, // Han, Leia, Lando, Wedge and Yoda have it, among others; nothing looks for it
    NEARBY_ENEMY = 0x8, // all troopers, Gamorrean guards, banthas and the dagobah spider have it: a bot may attack from behind these (BOT_HIDES)
    NEARBY_BLOCKER = 0x10, // the OBJaiCollisionBlocker, that is, the camera (RS_collisionBlockerInit)

    // In touch_flags.
    NEARBY_TOUCHES_BLOCKER = 0x1,
    NEARBY_TOUCHES = 0x2, // anything
    NEARBY_STAYS = 0x4 // it is not pushed away from the others (RS_aiCollisionPushOut)
};

struct AIcollisionNode;

// For RS_aiInit: what an object of the AI gets from its level data. All get their place and their health.
enum {
    AI_SETS_MODEL = 1,
    AI_SETS_SIDE = 2, // the side, and the types that go with it
    AI_SETS_ALL = AI_SETS_MODEL | AI_SETS_SIDE,
    AI_MODEL_NO_EXTRA = 4, // INSTANCE_NO_EXTRA
    AI_MODEL_MINI = 0x10 // INSTANCE_MINI
};

// In ai_flags of an AI.
enum {
    AI_APPEARS = 1, // it gets less transparent until it is there, because a spawner has made it (RS_aiHide)
    AI_FIRES_UNSEEN = 2 // its main weapon also fires at players who can not see it (RS_aiSetFlags)
};

// The kinds of bots: which numbers of bot_kinds they have. AIMOVE::RS_getBotKind gives them.
enum {
    BOT_TYPE_USUAL = 0,
    BOT_TYPE_TROOPER = 1,
    BOT_TYPE_PROBE_DROID = 2,
    BOT_TYPE_INTERROGATOR_DROID = 3,
    BOT_TYPE_WALKER = 4,
    BOT_TYPE_GAMORREAN_GUARD = 5,
    BOT_TYPE_BANTHA = 6,
    BOT_TYPE_TUSKEN_RAIDER = 7,
    BOT_TYPE_YODA = 8,
    BOT_TYPE_DAGOBAH_SPIDER = 9,
    BOT_TYPE_SMALL = 10, // an Ewok, a jawa or an Ugnaught
    BOT_TYPE_COUNT = 11
};

// What the animation of a character shows (OBJcharacter::RS_getAnimationKind), for the pictures that stand for his model.
enum { FIGURE_STANDS = 0, FIGURE_WALKS = 1, FIGURE_RUNS = 2, FIGURE_DIES = 3 };

// What each character has for finding those near it. See ai_collision.h.
struct NearbyEntry {
    AIcollisionNode *x_node; // its places in the two lists, or 0
    AIcollisionNode *z_node;
    unsigned char is_waiting; // 1: it touches another one that goes first: a bot stands still then (RS_botWalk)
    unsigned char touch_flags; // what it touches, see NEARBY_TOUCHES
};

// In character_flags of an OBJcharacter.
enum {
    CHARACTER_FLAG_1 = 1, // set for C-3PO and the rebel pilots; nothing looks at it
    CHARACTER_FLAG_UNARMED = 8, // it never gets a weapon
    CHARACTER_FLAG_DEAD_IN_VIEW = 0x10, // it is dead and in view, and counts for AIshared::max_dead_count (RS_aiSharedUpdate)
    CHARACTER_FLAG_DEATH_OVER = 0x20, // the animation of its death is over
    CHARACTER_FLAG_LOOKS = 0x40, // see RS_startLooking; while it is set the head still turns when the weapon is lowered
    CHARACTER_FLAG_HAS_AI = 0x80, // an AI moves it; it then turns its body less far to its target
    CHARACTER_FLAG_HIDDEN = 0x100 // hidden for a cutscene; its weapon is, too
};

// In weapon_type and next_weapon_type of an OBJcharacter, besides the numbers of the weapons.
enum { NO_WEAPON = 12, NO_WEAPON_YET = 13 };

// In roll_side of a character.
enum { ROLL_LEFT = 1, ROLL_FORWARD, ROLL_RIGHT }; // to the left, forward and to the right

// The values of model_state: whether a character has its model. It is 0 until that is known.
enum { CHARACTER_HIDDEN = 1, CHARACTER_SHOWN = 2, CHARACTER_LOADING = 3 }; // the last one is never set

// The values of action: what a character does, which decides its animation (RS_characterSetAction).
enum {
    CHARACTER_STANDS = 0,
    CHARACTER_STANDS_READY = 1, // its bot has a target
    CHARACTER_TURNS_LEFT = 2, // it stands and turns, turn_speed of its bot is above 0
    CHARACTER_TURNS_RIGHT = 3, // the other way round
    CHARACTER_WALKS = 4, // or runs
    CHARACTER_CROUCHES = 5, // see BOT_CROUCHES
    CHARACTER_PLAYS = 6, // an animation that its AI has started
    CHARACTER_IS_HIT = 7, // the animation for that, which pushes it away
    CHARACTER_IS_DEAD = 8
};

// crouch_state of a character.
enum { CROUCH_NONE = 0, CROUCH_STARTS = 1, CROUCH_STAYS = 2, CROUCH_ENDS = 3 };

// jump_state of a character.
enum { JUMP_NONE = 0, JUMP_IN_AIR = 1, JUMP_LANDS = 2 }; // lands: it plays the animation for that

// The states of a character that throws a grenade (its member throw_state).
enum { THROW_NONE, THROW_WAITING, THROW_STARTED, THROW_RELEASED, THROW_ENDING };

// In strike_state of a character.
enum { STRIKE_NONE = 0, STRIKE_WAITS = 1, STRIKE_PLAYS = 2 }; // waits: until the animation that plays on top has ended

// In strike of a character: which strike with the light saber. From SABER_FIRST_BLOCK on they are the ways to block, SABER_POSES of them.
// high, middle and low: where the target is (PLAYERactor::RS_strikeWithSaber).
enum {
    STRIKE_FIRST = 0, // RS_strikeOnGround starts it
    STRIKE_MOVING_HIGH = 2, // these four on top of the animation for walking or running
    STRIKE_MOVING_MIDDLE_1 = 3,
    STRIKE_MOVING_MIDDLE_2 = 4,
    STRIKE_LOW = 5, // while he stands, too
    STRIKE_READY_TO_BLOCK = 6, // it holds the light saber up and waits for lasers
    STRIKE_STANDING_HIGH = 18,
    STRIKE_STANDING_MIDDLE_1 = 19,
    STRIKE_STANDING_MIDDLE_2 = 20,
    STRIKE_STANDING_LOW = 21, // nothing starts it
    NO_STRIKE = 22
};

struct OBJcharacter : R3Object, AstHandler {
    int grenade_handle;
    unsigned char strike; // which strike with the light saber: the number that RS_startStrike got, or NO_STRIKE
    unsigned char strike_state; // whether the arm with the light saber strikes, see STRIKE_NONE
    unsigned char strike_is_on_top; // whether the animation for that plays on top of the usual one, so that only some of the parts move
    int strike_outlasts_animation; // 1: the end of that animation does not end the strike
    int has_struck; // 1 when a strike begins; when a jump begins: whether it strikes then
    float last_animation_place; // how much of its animation was over in the last frame, from 0 to 1
    Vec3 last_animation_move; // the place that the animation had moved the model to then
    Vec3 animation_velocity; // how the animation moves it in this frame, per second (RS_characterUpdateAnimationVelocity)
    float head_yaw; // where the head turns to, in radians
    float head_pitch;
    float gun_yaw; // two more such angles, for the way that he shoots or looks
    float gun_pitch;
    Vec3 push_direction; // which way a hit pushes it
    NearbyEntry nearby;
    float time_until_gone; // once it is dead: goes from 1 to 0 in a second while it fades, then it is removed; it starts when hit_time is 0
    // After a hit: the seconds until it goes on, 0.15 to 0.2 at first; the longer, the harder it is pushed. Dead: -1 until RS_characterEndHitPush.
    float hit_time;
    unsigned char action; // what it does, see CHARACTER_STANDS
    unsigned char jump_state; // see JUMP_NONE
    unsigned char jump_height; // 1 to 3 from how far the button is pressed; 4: RS_characterJumpWithSpeed gives the speed.
    unsigned char second_jump_state; // of a jump: 1: the button is no longer held as far as for the highest jump, so it can jump a second time in the air; 2: it has
    unsigned char can_jump; // or only the fourth argument of RS_characterJump lets it
    unsigned char jump_kind; // 0 to 2: which animation
    unsigned char unk_1fe[0x200 - 0x1fe];
    float rise_speed; // how fast it moves up while it jumps
    float rise_acceleration; // how much rise_speed changes in a second
    float jump_seconds; // for how long it has been in the air, in seconds; then how long the animation for landing still goes on
    float fall_height; // how high it was above the ground when it began to play the animation for falling; -100: it has not yet
    unsigned char crouch_state; // not 0: it crouches, see CROUCH_...
    unsigned char roll_side; // not 0: it rolls over the ground, see ROLL_...
    unsigned char throw_state; // how far it is with throwing a grenade, see THROW_...
    unsigned char unk_213; // 127 for a player; else 1 from when it gets its model until its next update, then 0
    unsigned char weapon_type; // which weapon it holds, NO_WEAPON at first
    unsigned char next_weapon_type; // the one that RS_makeWeapon makes next; NO_WEAPON_YET: none
    unsigned char second_weapon_type; // the same for its second weapon
    unsigned char has_weapon_vector; // whether there is the next one
    Vec3 weapon_vector; // from RS_characterSetWeaponType; the weapon gets it. Only whether there is one counts
    int weapon_handle; // the handle of its weapon, -1 at first
    int second_weapon_handle; // the handle of its second weapon, or -1
    unsigned char aims_weapon; // whether it aims; while it does not, RS_update calls RS_relaxAim
    unsigned char model_state; // CHARACTER_HIDDEN, CHARACTER_SHOWN or CHARACTER_LOADING
    unsigned char far_model_state; // what stands for its model: 0: nothing, 1: a picture, 2: far_model_instance
    unsigned char picture_kind; // BLOKE_...: the kind that RS_figurePicturesAdd gets for its picture
    unsigned char model_opacity; // how opaque its model is; 255: fully
    unsigned char far_model_opacity; // the same for the picture that stands for it
    unsigned char hidden_animation; // which animation played when its model was taken away; never read
    unsigned char unk_233;
    float far_step; // goes round from 0 to 16 as it moves far away; never read
    int far_model_instance; // like model_handle
    float animation_place; // how much of its animation has been played, from 0 to 1; for the pictures (RS_characterDraw)
    float last_step_place;
    short character_flags; // CHARACTER_FLAG_...
    unsigned char unk_246[0x248 - 0x246];
    float ground_height; // how high the ground is under it, set by its bot (RS_botUpdate)

    OBJcharacter(int type) NAMED(OBJcharacter__ctor);
    virtual ~OBJcharacter();
    virtual void RS_draw(int mode) NAMED(OBJcharacter__RS_draw);
    virtual int RS_calcSphere(Sphere *result) NAMED(OBJcharacter__RS_calcSphere);
    virtual int RS_calcBox(Transform *result) NAMED(OBJcharacter__RS_calcBox);
    virtual int RS_chooseAimPoint(const Vec3 *start, const Vec3 *line) NAMED(OBJcharacter__RS_chooseAimPoint);
    virtual Vec3 RS_getFirstAnimationVelocity() NAMED(OBJcharacter__RS_getFirstAnimationVelocity);
    virtual int RS_getFootNode(int foot); // a node of its model, or -1
    virtual void RS_init() NAMED(OBJcharacter__RS_init); // gives it its model and all that belongs to that
    virtual void RS_free() NAMED(OBJcharacter__RS_free);
    virtual int RS_getStandAnimation();
    virtual int RS_getReadyAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags); // the animation for moving as fast as it does now; flags: gets those for RS_astPlay
    virtual int RS_getJumpAnimation();
    virtual int RS_getForwardJumpAnimation();
    virtual int RS_getForwardRiseAnimation();
    virtual int RS_getForwardFallAnimation();
    virtual int RS_getForwardLandAnimation();
    virtual int RS_getBackwardJumpAnimation();
    virtual int RS_getDoubleJumpAnimation();
    virtual int RS_getFallAnimation(); // for falling: how far it is played says how near the ground is
    virtual int RS_getLandAnimation();
    virtual int RS_getDeathAnimation(Message *message);
    virtual int RS_getUsualDeathAnimation();
    virtual int RS_getHitAnimation(Message *message); // the animation for a hit, or -1
    virtual int RS_getCrouchAnimation(); // 0: it cannot crouch
    virtual int RS_getStandUpAnimation();
    virtual int RS_getCrouchedAnimation(); // for CHARACTER_CROUCHES
    virtual int RS_getRollLeftAnimation(); // 0: it cannot roll to the sides
    virtual int RS_getRollForwardAnimation();
    virtual int RS_getRollRightAnimation();
    virtual int RS_getDodgeLeftAnimation(); // it plays one of the dodges now and then when it attacks (RS_botUpdateAttack)
    virtual int RS_getDodgeForwardAnimation();
    virtual int RS_getDodgeRightAnimation();
    virtual int RS_getGrenadeStartAnimation();
    virtual int RS_getGrenadeHoldAnimation();
    virtual int RS_getGrenadeThrowAnimation();
    virtual int RS_getTurnLeftAnimation(); // for CHARACTER_TURNS_LEFT
    virtual int RS_getTurnRightAnimation(); // for CHARACTER_TURNS_RIGHT
    virtual int RS_getMeleeAnimation();
    virtual int RS_getSecondMeleeAnimation(); // for a second time right after that
    virtual int RS_getFaceObjectAnimation(); // see BOT_FACE_OBJECT
    virtual int RS_getPlaceBombAnimation(); // for kind 2 of PLAYER::RS_startCameraShot
    virtual int RS_getChargeNode(); // the node of its model that holds a detonator charge (OBJdetonatorChargeAI::RS_place)
    virtual float RS_getLeastWalkSpeed(); // from which speed on it walks
    virtual const char *RS_getBlasterModelName() NAMED(OBJcharacter__RS_getBlasterModelName); // the model of its blaster, or 0: the usual one
    virtual int RS_canBeHeard(); // whether the bots near it hear it (RS_aiPlayerInfoUpdateEveryHalfSecond)
    virtual void RS_takeGrenade(); // it begins to throw a grenade
    virtual void RS_removeGrenade();
    virtual void RS_startStrike(int animation, int is_on_top); // strikes with its light saber. is_on_top: see strike_is_on_top
    virtual void RS_updateStrike();
    virtual void RS_endStrike() NAMED(OBJcharacter__RS_endStrike);

    virtual int RS_isActive(); // whether it blocks with its light saber
    virtual void RS_fallDead(Message *message, int animation); // animation: -1: RS_getDeathAnimation chooses
    virtual int RS_isMovedByAnimation(unsigned char animation); // whether animation_velocity is how this animation moves it
    virtual Vec3 RS_getAnimationPlace() NAMED(OBJcharacter__RS_getAnimationPlace); // the place that the animation has moved the model to
    virtual Vec3 RS_getAnimationStep(); // the way from last_animation_move to that
    virtual void RS_resetLegs();
    virtual float RS_getSpeedFactor(); // a factor for how fast its animations move it
    virtual void RS_updateDetail(); // shows its model when it is near and a picture when it is far away
    virtual void RS_onWeaponChanged(); // it has got another weapon
    virtual void RS_startAiming();
    virtual void RS_stopAiming() NAMED(OBJcharacter__RS_stopAiming);
    virtual int RS_canFire(); // whether its weapon can fire
    virtual void RS_aimAngles(float yaw, float pitch);
    virtual void RS_aimInDirection(float yaw, float pitch);
    virtual void RS_aimAt(const Vec3 &point);
    virtual void RS_relaxAim();
    virtual void RS_lookAngles(float yaw, float pitch);
    virtual void RS_lookAt(const Vec3 &point);
    virtual void RS_startLooking() NAMED(OBJcharacter__RS_startLooking);
    virtual void RS_stopLooking() NAMED(OBJcharacter__RS_stopLooking);
    virtual int RS_keepsWeaponDirection(); // 1: its weapons keep the way that they point, they only move to its hand (OBJcharacterWeapon::RS_moveToHand)
    virtual void RS_getMuzzleTransform(Transform *result); // where its first node is, for a battle droid
    virtual void RS_getRootTransform(Transform *result); // its transform, a little higher
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    // which picture stands for it from far away, also for a flock of them; CHARACTER_PICTURE_NONE: none, it always has its model
    virtual int RS_getPicture();
    virtual void RS_undoLegOffset(); // takes LegIK::height_offset away from its height again
    virtual void RS_setGroundHeight(float height); // its legs start again from this height (LegIK::last_height)
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_makeWeapon();
    virtual void RS_setMuzzleObject(int handle); // the object that it holds now has this handle; -1: not one that fires
    virtual void RS_onGotSaber(OBJcharacterWeapon *weapon); // it has got a light saber
    virtual void RS_updateSaberArm(R3Object *saber); // moves the arm with the light saber
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual void RS_initLowAnimation();
    virtual void RS_initHighAnimation();
    virtual void RS_initSecondLowAnimation();
    virtual void RS_initSecondHighAnimation();
    virtual float RS_getModelDistanceFactor(); // from how far away its model is shown: 1: as usual, less: from further
    virtual int RS_getAnimationKind(); // what its animation shows: FIGURE_...

    int RS_getState() { return throw_state; }
    bool RS_hasState() const { return throw_state; }
    bool RS_isCrouching() const { return crouch_state; }
    bool RS_isRolling() const { return roll_side; }
    bool RS_isStriking() const { return strike_state; }
    bool RS_isInAir() const { return jump_state; }
    // updates it for one frame: the version for those who are neither of type 1 nor of type 2
    virtual void RS_update() NAMED(OBJcharacter__RS_update);
    virtual void RS_showHit(Message *message);
    virtual Vec3 RS_getAnimationVelocity();
    virtual void RS_setHidden(int is_hidden, int is_in_cutscene);
    virtual int RS_getAimPoint(int point, Vec3 *position);
    virtual const Sphere *RS_getSphere();
    virtual void RS_leaveFootprint(int foot, int is_down);
    virtual int RS_answerSoundQuestion(int question, AUD::ServiceAnswer *answer);
    virtual void RS_setSoundOn(int is_on);
};

enum { TYPE1_ANIMATION_IDLE_2 = 7 }; // in type1_animation_names: the second one for standing

// How an OBJcharacterType1 holds its weapon, which decides its animations: in weapon_grip.
enum { TYPE1_TWO_HANDED = 0, TYPE1_ONE_HANDED = 1, TYPE1_UNARMED = 2, TYPE1_COUNT = 3 };

struct AI;

struct OBJcharacterType1 : OBJcharacter {
    float model_distance_factor; // 1 at first; dead: goes to 0 while it falls, and back to 1 when that animation is over
    float unk_250; // 0; nothing reads it
    unsigned char weapon_grip; // from RS_getGrip, see TYPE1_TWO_HANDED

    OBJcharacterType1(int type) : OBJcharacter(type) {}
    virtual int RS_handleMessage(Message *message) NAMED(OBJcharacterType1__RS_handleMessage);
    virtual int RS_getDeathAnimation(Message *message) NAMED(OBJcharacterType1__RS_getDeathAnimation);
    virtual int RS_getHitAnimation(Message *message) NAMED(OBJcharacterType1__RS_getHitAnimation);
    virtual void RS_makeWeapon() NAMED(OBJcharacterType1__RS_makeWeapon);
    virtual int RS_getMoveAnimation(int *flags) NAMED(OBJcharacterType1__RS_getMoveAnimation);
    virtual void RS_startAiming() NAMED(OBJcharacterType1__RS_startAiming);
    virtual void RS_aimAt(const Vec3 &point) NAMED(OBJcharacterType1__RS_aimAt);
    virtual void RS_lookAt(const Vec3 &point) NAMED(OBJcharacterType1__RS_lookAt);
    virtual void RS_initHighAnimation() NAMED(OBJcharacterType1__RS_initHighAnimation);
    virtual const char *const *RS_getAnimationNames() NAMED(OBJcharacterType1__RS_getAnimationNames);
    virtual float RS_getModelDistanceFactor() NAMED(OBJcharacterType1__RS_getModelDistanceFactor);
    virtual int RS_getAnimationKind() NAMED(OBJcharacterType1__RS_getAnimationKind);
    virtual AI *RS_getAi() NAMED(OBJcharacterType1__RS_getAi); // its AI, or 0
    virtual int RS_getGrip() NAMED(OBJcharacterType1__RS_getGrip);
    virtual void RS_update() NAMED(OBJcharacterType1__RS_update);
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_init() NAMED(OBJcharacterType1__RS_init); // sets up what all characters of this kind share
    virtual int RS_getStandAnimation();
    virtual int RS_getReadyAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getUsualDeathAnimation();
    virtual int RS_getCrouchAnimation();
    virtual int RS_getCrouchedAnimation();
    virtual int RS_getStandUpAnimation();
    virtual int RS_getDodgeLeftAnimation();
    virtual int RS_getDodgeForwardAnimation();
    virtual int RS_getDodgeRightAnimation();
    virtual int RS_getTurnLeftAnimation();
    virtual int RS_getTurnRightAnimation();
    virtual int RS_getGrenadeThrowAnimation();
    virtual void RS_lookAngles(float yaw, float pitch);
    virtual void RS_getRootTransform(Transform *result);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual void RS_aimAngles(float yaw, float pitch);
};

struct LightSaber;
struct AsteroidTrackers;
struct SimpleShape;

// Places the legs of a character or a walker so that the feet stand on the ground. IK: inverse kinematics.
struct LegIK {
    // How one leg is bent: the first five go to the parts of the model that do it.
    struct LegAngles {
        float side; // how far the foot is moved to the side
        float height; // how far it is lifted, because the ground is higher there than under the lower foot
        float forward;
        float pitch; // how the foot is turned to stand on a slope, in radians
        float roll;
        // How much farther forward or to the side the foot is than the steps say: when their length changes, a foot on the ground stays where it is.
        // Goes back to 0 while the foot is in the air.
        float slip;
    };

    LegAngles angles[2];
    float height_offset; // how much higher the object is put so that its lower foot reaches the ground, below 0: lower; it changes slowly
    float last_height; // of the object in the last frame, without height_offset
    float step_size; // how long its steps are; 1: as in the animation
    unsigned char leg_model; // which numbers the parts of the model have, see leg_parts: 0 for people, 1 for walkers

    void RS_setLegModel(int value) { leg_model = value; }

    LegIK() NAMED(LegIK__ctor);
    void RS_alignFoot(int leg, const Transform *transform, const Vec3 *normal) NAMED(LegIK__RS_alignFoot); // turns a foot so that it lies on the ground
    // Looks for the ground below both feet (heights) and where they will step (next_heights), and a bit ahead of the object (height_ahead).
    // is_along: it goes forward or back, not to the side; is_positive: which of the two directions.
    void RS_findGround(const Transform *transform, int model, const float *step_size, float *heights, float *next_heights, GroundHit *hits,
                       float *height_ahead, const Vec3 *movement, int is_along, int is_positive) NAMED(LegIK__RS_findGround);
    void RS_applyLeg(int leg, AstHandler *handler) NAMED(LegIK__RS_applyLeg); // gives the angles of a leg to the model
    // while it stands
    void RS_updateStanding(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times)
        NAMED(LegIK__RS_updateStanding);
    // While it walks, forward or back. shortens: makes the steps shorter on a slope.
    void RS_updateWalking(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times, int shortens,
                          int is_forward) NAMED(LegIK__RS_updateWalking);
    // while it runs
    void RS_updateRunning(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times, int is_forward)
        NAMED(LegIK__RS_updateRunning);
    // while it goes to the side
    void RS_updateSidestep(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times, int direction)
        NAMED(LegIK__RS_updateSidestep);
    // lets the legs go back to normal
    void RS_updateFree(AstHandler *animation, Transform *transform, int model, float *result, const FootTimes *times) NAMED(LegIK__RS_updateFree);
    // Makes the steps shorter: size is 1 for the usual ones. from_middle: around the middle of a step.
    void RS_changeStepSize(AstHandler *animation, float *result, Transform *transform, const FootTimes *times, int from_middle, float size)
        NAMED(LegIK__RS_changeStepSize);
    // Changes how the legs are bent, so that both feet stand on the ground, and moves the object up or down for it. kind: a LegMode.
    // result: how long the steps are now, 1: as in the animation. ground_height is not used.
    void RS_update(AstHandler &animation, Transform *transform, int model, int kind, float *result, const FootTimes *times, float ground_height)
        NAMED(LegIK__RS_update);
};

struct CLOTH; // in cloth.h

// Moves the cloth of an object, such as a cape.
struct CLOTHmanager {
    R3Object *object;
    Array<CLOTH *> cloths; // one for each piece of cloth in the model
    Array<bool> are_moved; // whether CLOTHmanager::RS_update updates it, for each of them.

    CLOTHmanager(R3Object *object) NAMED(CLOTHmanager__ctor);
    virtual ~CLOTHmanager();
    void RS_reset() NAMED(CLOTHmanager__RS_reset); // lets it hang as in the animation; after its object was put somewhere else
    void RS_setDrag(float amount) NAMED(CLOTHmanager__RS_setDrag); // how much the air slows it down
    void RS_setWindStrength(float strength) NAMED(CLOTHmanager__RS_setWindStrength); // how strongly the wind pushes it
    void RS_setFollowsObject(int follows_object) NAMED(CLOTHmanager__RS_setFollowsObject); // whether it looks at how the object moves
    void RS_setGroundEnabled(int is_enabled) NAMED(CLOTHmanager__RS_setGroundEnabled); // whether the ground stops it
    void RS_update(float frame_time) NAMED(CLOTHmanager__RS_update); // updates the cloth for one frame
    static CLOTHmanager *RS_create(R3Object *object) NAMED(CLOTHmanager__RS_create); // makes the cloth of an object; returns 0 if its model has none
};

// Where the parts of the model that the angles of a leg turn are in a row of leg_parts: that of the first leg, right after it that of the second.
// The first two are nodes: LegIK::RS_findGround looks for the ground below them.
enum {
    LEG_NODE_FOOT = 0, // where the foot is
    LEG_NODE_STEP = 2, // where the foot will step
    LEG_PART_SIDE = 4,
    LEG_PART_HEIGHT = 6,
    LEG_PART_FORWARD = 8,
    LEG_PART_PITCH = 10,
    LEG_PART_ROLL = 12,
    LEG_PART_COUNT = 14
};

extern "C" {
extern const unsigned char leg_parts[2][LEG_PART_COUNT]; // by LegIK::leg_model
}

// How an arm of an OBJcharacterType2 is held.
enum {
    ARM_FREE = 0, // the animation moves it
    ARM_SABER = 1, // it holds a light saber
    ARM_REACHES = 2, // the hand is at a place
    ARM_AIMS = 3, // with a weapon
    ARM_CHANGES = 4, // from one to the other, see CharacterArm::wanted_state
    ARM_NO_CHANGE = 6 // in next_state
};

// An arm of an OBJcharacterType2.
struct CharacterArm {
    Vec3 place; // where the hand is for ARM_REACHES
    Vec3 elbow_direction;
    Vec3 offset; // see is_beside
    float values[2]; // of the two parts
    unsigned char state; // see ARM_FREE
    unsigned char next_state; // from the next frame on, or ARM_NO_CHANGE
    unsigned char wanted_state; // what ARM_CHANGES leads to
    unsigned char hand; // the named node of the hand
    unsigned char direction_part; // the part of the model for elbow_direction
    // Two parts of the model: how much the arm is moved by angles of the program instead of the animation, and by the place for the hand.
    unsigned char parts[2];
    unsigned char is_beside; // place is always offset from the character
};

// How an OBJcharacterType2 holds its weapon, in aim_state.
enum { AIM_NONE = 0, AIM_BEGINS = 1, AIM_STAYS = 3, AIM_ENDS = 4, AIM_ENDED = 5 };

struct OBJcharacterType2 : OBJcharacter, LegIK, protected R3instCallback {
    unsigned char uses_leg_ik; // whether its legs are turned so that they stand on the ground (LegIK::RS_update)
    unsigned char unk_291[0x294 - 0x291];
    float body_turn; // how far the body is turned, in radians: a quarter turn is added when something hits the player
    float wanted_turn; // what body_turn goes to
    float rifle_pitch; // how far the left arm is raised to hold a rifle, in radians: the angle of its shoulder
    float speed_factor; // for LegIK::RS_update, 1 at first
    CharacterArm arms[2];
    unsigned char is_looking; // 1: look_weight goes to 1, 0: to 0
    float look_weight; // 0: the animation turns the head, 1: head_yaw and head_pitch do
    unsigned char aim_state; // see AIM_NONE
    unsigned char is_weapon_up; // goes to hold_style of its weapon, as 2 for Wedge
    unsigned char is_blocking; // it blocks with its light saber
    unsigned char unk_317[0x320 - 0x317];
    float unk_320; // 0; nothing reads it
    float arm_angles[5]; // of the arm that holds the weapon; gun_yaw and gun_pitch are the two before them
    float unk_338; // is added to how far the right arm is raised; always 0
    CLOTHmanager *cape; // or 0
    unsigned char is_wedge;
    unsigned char unk_341[0x344 - 0x341];

    OBJcharacterType2(int type) : OBJcharacter(type) {}
    virtual void RS_leaveFootprint(int foot, int is_down) NAMED(OBJcharacterType2__RS_leaveFootprint);
    virtual int RS_getMoveAnimation(int *flags) NAMED(OBJcharacterType2__RS_getMoveAnimation);
    virtual int RS_getDeathAnimation(Message *message) NAMED(OBJcharacterType2__RS_getDeathAnimation);
    virtual int RS_canBeHeard() NAMED(OBJcharacterType2__RS_canBeHeard);
    virtual void RS_takeGrenade() NAMED(OBJcharacterType2__RS_takeGrenade);
    virtual void RS_startStrike(int animation, int is_on_top) NAMED(OBJcharacterType2__RS_startStrike);
    virtual void RS_updateStrike() NAMED(OBJcharacterType2__RS_updateStrike);
    virtual int RS_isActive() NAMED(OBJcharacterType2__RS_isActive);
    virtual Vec3 RS_getAnimationPlace() NAMED(OBJcharacterType2__RS_getAnimationPlace);
    virtual void RS_resetLegs() NAMED(OBJcharacterType2__RS_resetLegs); // its legs start again from where it is now
    virtual float RS_getSpeedFactor() NAMED(OBJcharacterType2__RS_getSpeedFactor);
    virtual void RS_startAiming() NAMED(OBJcharacterType2__RS_startAiming); // it begins to aim
    virtual void RS_stopAiming() NAMED(OBJcharacterType2__RS_stopAiming); // it ends that
    virtual int RS_canFire() NAMED(OBJcharacterType2__RS_canFire);
    virtual void RS_aimAt(const Vec3 &point) NAMED(OBJcharacterType2__RS_aimAt);
    virtual void RS_lookAt(const Vec3 &point) NAMED(OBJcharacterType2__RS_lookAt);
    virtual void RS_startLooking() NAMED(OBJcharacterType2__RS_startLooking);
    virtual void RS_stopLooking() NAMED(OBJcharacterType2__RS_stopLooking);
    virtual int RS_keepsWeaponDirection() NAMED(OBJcharacterType2__RS_keepsWeaponDirection);
    virtual void RS_undoLegOffset() NAMED(OBJcharacterType2__RS_undoLegOffset);
    virtual void RS_setGroundHeight(float height) NAMED(OBJcharacterType2__RS_setGroundHeight);
    virtual void RS_makeWeapon() NAMED(OBJcharacterType2__RS_makeWeapon);
    virtual void RS_setMuzzleObject(int handle) NAMED(OBJcharacterType2__RS_setMuzzleObject);
    virtual void RS_onGotSaber(OBJcharacterWeapon *weapon) NAMED(OBJcharacterType2__RS_onGotSaber);
    virtual void RS_updateSaberArm(R3Object *saber) NAMED(OBJcharacterType2__RS_updateSaberArm);
    virtual void RS_createCape() NAMED(OBJcharacterType2__RS_createCape); // makes its cape
    virtual void RS_resetCape() NAMED(OBJcharacterType2__RS_resetCape); // the cape hangs as at first again
    virtual void RS_freeCape() NAMED(OBJcharacterType2__RS_freeCape); // deletes the cape
    virtual void RS_startBlocking() NAMED(OBJcharacterType2__RS_startBlocking); // begins to block with its light saber
    virtual void RS_stopBlocking() NAMED(OBJcharacterType2__RS_stopBlocking); // ends that
    virtual int RS_partHandleMessage(Message *message, int *handled) NAMED(OBJcharacterType2__RS_partHandleMessage);
    virtual LightSaber *RS_getSaberBlock() NAMED(OBJcharacterType2__RS_getSaberBlock); // or 0
    virtual const FootTimes *RS_getFootTimes() NAMED(OBJcharacterType2__RS_getFootTimes); // of the animation that plays, for both feet
    virtual CLOTHmanager *RS_getCape() NAMED(OBJcharacterType2__RS_getCape); // its cape, or 0
    virtual CLOTHmanager *RS_getCapeConst();
    virtual void RS_getAnimationClass(const char **class_name, int *clips); // whose animations it has; see RS_astLoadAnimations
    // of all animations for moving, two each; the order: OBJcharacterType2::RS_getFootTimes
    virtual const FootTimes *RS_getAllFootTimes() NAMED(OBJcharacterType2__RS_getAllFootTimes);
    virtual const NodeNames *RS_getParts() NAMED(OBJcharacterType2__RS_getParts); // what is written into its node_names
    virtual void RS_onModelChanged() NAMED(OBJcharacterType2__RS_onModelChanged);

    void RS_initShared() NAMED(OBJcharacterType2__RS_init); // sets up what all characters of this kind share.
    void RS_updateShared() NAMED(OBJcharacterType2__RS_update);
    void RS_raiseWeapon() NAMED(OBJcharacterType2__RS_raiseWeapon);
    void RS_lowerWeapon() NAMED(OBJcharacterType2__RS_lowerWeapon);
    int RS_getLegMode() NAMED(OBJcharacterType2__RS_getLegMode); // for LegIK::RS_update
    virtual int RS_getForwardJumpAnimation();
    virtual int RS_getForwardRiseAnimation();
    virtual int RS_getForwardFallAnimation();
    virtual int RS_getForwardLandAnimation();
    virtual int RS_getBackwardJumpAnimation();
    virtual int RS_getCrouchAnimation();
    virtual int RS_getStandUpAnimation();
    virtual int RS_getCrouchedAnimation();
    virtual int RS_getRollLeftAnimation();
    virtual int RS_getRollForwardAnimation();
    virtual int RS_getRollRightAnimation();
    virtual int RS_getGrenadeStartAnimation();
    virtual int RS_getGrenadeHoldAnimation();
    virtual int RS_getGrenadeThrowAnimation();
    virtual int RS_getPlaceBombAnimation();
    virtual int RS_getChargeNode();
    virtual int RS_getStandAnimation();
    virtual int RS_getReadyAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getTurnLeftAnimation();
    virtual int RS_getTurnRightAnimation();
    virtual int RS_getJumpAnimation();
    virtual int RS_getDoubleJumpAnimation();
    virtual int RS_getFallAnimation();
    virtual int RS_getLandAnimation();
    virtual int RS_getHitAnimation(Message *message);
    virtual void RS_relaxAim();
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_free() NAMED(OBJcharacterType2__RS_free); // the same for this class
};

struct AIMOVE;

struct AI {
    R3Object *object; // the object this is part of
    L3Dobject *l3d_obj;
    L3Dspawner *spawner; // what it came from, or 0
    AIfire *weapons; // a list of them; RS_addWeapon adds one
    float ion_time_left; // seconds until it works again after an ion weapon has switched it off (RS_aiUpdate); 0: it is not switched off
    unsigned char second_life; // 1: it gets all of its health back when it has none left, and has 2 then (RS_aiTakeHit)
    unsigned char is_object_destroyed; // 1 once its object has no health left (RS_aiOnDestroyed)
    unsigned char ai_flags; // AI_APPEARS, AI_FIRES_UNSEEN; scripts can set them (RS_aiSetFlags)
    unsigned char spawn_opacity; // while it has AI_APPEARS: goes from 0 to 255 in a second

    AI(R3Object *object) : object(object) {}
    virtual ~AI();
    virtual void RS_aiInit(void *record, int flags, int track_count);
    virtual void RS_addWeapon(AIfire *weapon);
    virtual AIfire *RS_aiGetWeapons(); // its first weapon; the others follow in the list
    virtual void RS_fireLaserOrMissile(int is_laser); // fires its first weapon of this kind; 0: missiles (RS_aiFireLaserOrMissile)
    virtual void RS_aiUpdate(float seconds) NAMED(RS_aiUpdate);
    // Something has hit the object. Returns the health that it has left, 0 if it is destroyed, or -1: it was an ion weapon or somebody of its own
    // side. is_removed: gets whether the object is gone as well; may be 0 (RS_aiTakeHit).
    virtual int RS_takeHit(Message *message, int *is_removed);
    virtual void RS_setTargetObject(int is_added, int target); // sets what it may attack, or adds a target to that; a handle
    virtual void RS_setTargetType(int is_added, int object_type); // the same with all objects of a type
    virtual void RS_setTargetKind(int is_added, int kind); // the same with a kind of targets, see L3D_TARGETS_... (RS_scriptSetTargetKind)
    virtual L3Dspawner *RS_setSpawner(L3Dspawner *new_spawner); // gets the spawner that it came from, and returns it
    virtual void RS_getTransform(Transform *result, int place); // where its object is. place: which place on it (L3Dspawner::carrier_place)
    // For something that carries troops (RS_botStartBoarding). squad_place: which one of its squad the passenger is.
    virtual void RS_getPassengerStart(Vec3 *place, int squad_place); // where the member of a squad with this number starts when it boards
    virtual void RS_getBoardingPlace(Vec3 *place, int squad_place); // gives the place where he gets in
    virtual void RS_startBoarding(); // one more wants to get in
    virtual void RS_endBoarding(); // he has got in, or does not want to any more
    virtual void RS_pickUpObject(int target, int bay); // a script command calls it
    // What RS_hoverFollowGround works with; z: how far the object leans to the side by itself, in radians. Only a speeder bike has it, others return 0.
    virtual Vec3 *RS_getLean();
    virtual int RS_getRoamingFlags(); // the flags that it has at first when it roams, see ROAMING_...
    virtual AIfire *RS_getMainWeapon();
    virtual int RS_destroyObject(Message *message); // its object is destroyed (RS_aiDestroyObject); returns whether the object stays in the level
    virtual WINGbase *RS_getWings(); // the wings of the object, or 0
    virtual AstHandler *RS_aiGetAnimation(); // the animation of its object
    virtual float RS_getHoverHeight(); // how high above the ground its object moves
    // Sets that. Only the probe droid keeps it (AIMOVEprobeDroid::RS_setHoverHeight); it does nothing in most other classes.
    virtual void RS_setHoverHeight(float height);
    virtual AIMOVE *RS_aiGetMove(); // itself if it can move, else 0
    virtual void RS_aiGetMuzzleTransform(Transform *result); // where it shoots from and which way that points
    virtual int RS_canBeIonDisabled(); // whether ion weapons can switch its object off (RS_aiTakeHit)
    virtual void RS_releaseCargo(AIMOVE *cargo); // lets go of an object that it carries (RS_aiMoveLeaveCarrier); AI itself does nothing
};

// Turns a turret towards its target. RS_turretUpdateAim does it for each frame.
struct AIturretBase : protected R3instCallback {
    OBJturret *object;
    unsigned char is_middle_known; // middle is worked out for the model that it has now
    unsigned char has_fixed_place; // it aims at fixed_place, not at a target (RS_turretSetAimPlace)
    int node; // of its model, or -1. Its weapon aims from there (RS_turretSetNodes)
    int second_node; // another one, or -1
    Vec3 middle; // the place that stays where it is when the turret turns to the side and up, from the turret's own position; of both nodes: between them
    float wanted_turn; // these two: where it turns to (OBJturret::RS_turnTowards and OBJturret::RS_pitchTowards)
    float wanted_pitch;
    float wait_time; // until it aims again
    Vec3 fixed_place;

    AIturretBase(OBJturret *object) : object(object), is_middle_known(0)
    {
        node = second_node = -1;
        RS_objectAddCallback(object, this);
    }
    virtual void RS_onModelChanged() NAMED(RS_turretFindMiddle); // works middle out for the new model
    virtual WeaponTarget *RS_getTarget() NAMED(RS_turretBaseGetTarget); // what it aims at, or 0; this class has none
    // Gives the place to aim at so that a shot from start hits; returns 0 if there is none.
    virtual int RS_getLeadPosition(Vec3 *result, const Vec3 *start) NAMED(RS_turretBaseGetLeadPosition);
};

struct AIturret : AI, AIturretBase {
    AIfire weapon;
    int is_destroyed; // it has stopped fighting, because its object was destroyed

    AIturret(OBJturret *object) NAMED(AIturret__ctor);
    virtual void RS_aiInit(void *record, int flags, int track_count);
    virtual void RS_aiUpdate(float seconds);
    virtual int RS_destroyObject(Message *message);
    virtual WeaponTarget *RS_getTarget() NAMED(RS_turretGetTarget);
    virtual int RS_getLeadPosition(Vec3 *result, const Vec3 *start) NAMED(RS_turretGetLeadPosition);
};

struct OBJhothCannonAI : OBJhothCannon, AIturret {
    OBJhothCannonAI(int type) NAMED(OBJhothCannonAI__ctor);
    void RS_initFromLevel(void *record) NAMED(OBJhothCannonAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    static OBJhothCannonAI *RS_create(int type) NAMED(OBJhothCannonAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJhothObservationTowerAI : OBJhothObservationTower, AIturret {
    OBJhothObservationTowerAI(int type) NAMED(OBJhothObservationTowerAI__ctor);
    virtual int RS_handleMessage(Message *message);
    static OBJhothObservationTowerAI *RS_create(int type) NAMED(OBJhothObservationTowerAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    void RS_initFromLevel(void *record) NAMED(OBJhothObservationTowerAI__RS_initFromLevel);
};

struct OBJaPCfrontGunAI : OBJaPCfrontGun, AIturret {
    OBJaPCfrontGunAI(int type) NAMED(OBJaPCfrontGunAI__ctor);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJaPCfrontGunAI__RS_initFromLevel); // sets up a new one
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
};

struct StandOnBase;

// How the object of a path is turned away from the way of the line: PathTurn::easing.
enum {
    PATH_TURN_EVENLY = 0,
    PATH_TURN_EASE_IN = 1, // slowly at the start
    PATH_TURN_EASE_OUT = 2, // slowly at the end
    PATH_TURN_EASE_BOTH = 3
};

// How the object of a path is turned away from the way that the line goes.
struct PathTurn {
    unsigned char is_on; // it has turned to wanted, or is turning there
    unsigned char is_back; // it turns to where the line goes
    unsigned char needs_start; // start is not set yet: it is the rotation that the line gives
    unsigned char is_by_distance;
    int easing; // see PATH_TURN_...
    Quaternion start; // where the turn starts
    Quaternion wanted; // and where it ends
    float place; // these two are like change_place and change_rate of the path
    float rate;
};

struct Path {
    AIMOVE *move; // whose path it is
    LinePlace line;
    L3Dline *l3d_line; // the line that it follows now, in the level data; or 0
    L3Dline *next_l3d_line; // the one after that, if it is known already
    float speed;
    float distance; // from its start
    float old_speed; // while the speed changes: the one that it had before
    float new_speed; // and the one that it gets
    float change_place; // by distance: where new_speed is reached; by time: how much of the change is done, from 0 to 1
    float change_rate; // by distance: how far away that place was at first; by time: 1 divided by the seconds that it takes
    unsigned char is_change_by_distance;
    unsigned char is_speed_changing;
    PathTurn turn;
    float height; // above 0: it stays so high above the ground
    float height_change; // at most so much it goes up and down then
    float sway_rate; // these four are for that: how many times per second it goes up and down
    float sway_place; // 0 to 1
    float old_sway; // how much it goes up and down: from this one
    float new_sway; // to this one, a random part of height_change
    unsigned char wait_flag; // it stands still until this flag of the level is set; 0: it does not wait
    unsigned char moves_on_ground; // from its L3DroamingPart
    int line_count; // how many lines it has come to the end of
    int next_event; // the next one on the line
    float next_event_distance; // where that is; far away if there is none

    Path(AIMOVE *move) NAMED(Path__ctor);
};

struct AIMOVEfreeRoaming;
struct AIbot;
struct AIMOVEcharacter;
struct GroundHit;
struct AnimClip; // in model.h
struct OBJflock;
struct VolumetricFog;

struct Room; // in portals.h

struct AIMOVE : AI {
    Path *path; // the path it follows, or 0
    AIMOVEfreeRoaming *free_roaming; // 0 until RS_aiMoveWake makes it
    AIbot *bot; // 0 until RS_aiMoveCreateBot makes it
    int ground_handle; // the object that carries it, or that it gets in or out of: its floor counts as the ground (RS_groundGetHeight); or -1
    Room *room; // the one that it is in, or 0 (RS_aiMoveFindRoom). In a room RS_groundGetHeight only looks for things to stand on, not at the landscape
    // 0: it follows its path, 1: free_roaming controls it, 2: bot does, 4: another object carries it, 5: that lets it go, 7: at first
    int control;
    unsigned char unk_34[0x38 - 0x34];
    unsigned long long area_triggers; // a bit for each area in the list of its level data: set while it is in that area (RS_areasRunTriggers)
    AIMOVE *next;

    AIMOVE(R3Object *object) NAMED(AIMOVE__ctor);
    virtual ~AIMOVE();
    virtual void RS_aiInit(void *record, int flags, int track_count);
    virtual void RS_aiUpdate(float seconds) NAMED(RS_aiMoveUpdate);
    virtual int RS_updateInTurn(float seconds); // what it does not do in every frame (RS_aiMoveUpdateInTurn)
    virtual void RS_slowToStop(Message *message); // an ion weapon hits it: lets it slow down until it stands (RS_aiMoveSlowToStop)
    virtual void RS_updateIonDisabled(float seconds); // for each frame in which an ion weapon has switched its object off
    virtual void RS_followPath(float seconds) NAMED(RS_aiMoveFollowPath); // moves the object along its path
    // Jumps to a place, only a tauntaun; gravity 0: the usual one (AIMOVEtaunTaunLukeCharacter::RS_jumpToPlace).
    virtual void RS_jumpToPlace(const Vec3 *place, float gravity);
    virtual void RS_putAtWaypoint(int waypoint, int target) NAMED(RS_aiMovePutAtWaypoint); // puts the object at a waypoint, turned towards another one
    virtual void RS_aiMoveDropCargo();
    virtual int RS_getCargo(); // the handle of the object that it carries, or -1
    virtual void RS_onLineEvent(L3DlineEvent *event); // it has come to an event of its path that is an L3D_CLASS_LINE_38
    virtual void RS_setUsualSpeed(float speed);
    virtual OBJcharacter *RS_getCharacter(); // the character that it controls, or 0 if it is something else
    virtual OBJcharacter *RS_getType1Character(); // the same, for a character of type 1
    virtual AIMOVEcharacter *RS_getCharacterMove(); // itself if it moves a character, else 0
    virtual int RS_aiMoveGetCrashDamage(); // how much damage it takes when it flies into something; 0: none
    virtual void RS_reactToHit(Message *message, int health); // something has hit the object; health: see RS_takeHit
    virtual float RS_getHitSpin(); // by how many degrees per frame a hit makes it spin when it roams; 0: not at all
    virtual int RS_getBlokePlane(); // the bloke plane that it is on, or -1
    virtual int RS_isStanding(); // whether it stands still
    virtual void RS_checkCrash(Transform *transform); // looks whether it flies into something (RS_roamCheckCrash), when it roams
    virtual float RS_getObstacleHeight(); // how much higher than its position it looks for obstacles (RS_roamAvoidObstaclesWithBall)
    virtual float RS_getLineLookAhead(); // on a line it heads for the place that it reaches in this many seconds
    virtual float RS_getLeanSpeed(); // how fast it can lean to the side when it roams, in radians per frame
    virtual float RS_getFlockLeaderHeight(); // how high it flies as the leader of a flock, with ROAMING_FLOCK_HEIGHT
    virtual float RS_getFlockMemberHeight(); // the same for the other members; the leader is asked
    virtual int RS_getBotFlags() NAMED(RS_aiMoveGetBotFlags); // the flags that its bot has at first
    virtual int RS_getBotKind(); // the kind of its bot: BOT_TYPE_...
    virtual float RS_getSquadSpacing(); // the spacing of the squad that it leads is a multiple of this
    virtual float RS_getBotHeight(); // how high above the ground its bot floats; 0: it walks
    virtual NearbyEntry *RS_getNearby(); // what a character has for finding others near it; 0 if it is something else
    virtual int RS_getCloseDamage(); // how much damage it does when it hits from close by
};

// In flags of a Waypoint.
enum {
    WAYPOINT_OFFENSE = 0x1, // where objects go to attack (RS_freeRoamPickOffenseWaypoint)
    WAYPOINT_DEFENCE = 0x2, // where they go when they leave the fight
    WAYPOINT_THIRD_KIND = 0x4, // a script command looks for these, and a bot that runs away for one that is also a WAYPOINT_DEFENCE
    WAYPOINT_SIDE_2 = 0x8, // for objects of SIDE_IMPERIAL
    WAYPOINT_SIDE_1 = 0x10, // for those of SIDE_REBEL
    WAYPOINT_UNEVEN = 0x20, // in a room, a bot near a waypoint takes its height for that of the ground; not with this (RS_botUpdate)
    WAYPOINT_FOR_BOTS = 0x40, // for characters on foot
    WAYPOINT_FREE = 0x80 // no object has reserved it
};

// In flags of AIMOVEfreeRoaming.
enum {
    ROAMING_AVOIDS_OBSTACLES = 0x1, // it goes around what is in its way (RS_roamSteerTowards)
    ROAMING_NOTICES_CIRCLES = 0x2, // it turns the other way for a while once it has flown in circles for three seconds; cleared when it looks for a route
    ROAMING_ON_GROUND = 0x4, // it stays on the ground or so high above it, and only turns to the left and right (RS_roamUpdate)
    ROAMING_IGNORES_LANDSCAPE = 0x8, // it does not notice the ground of the landscape, neither when it flies into it nor as an obstacle
    ROAMING_STOP = 0x10, // it slows down until it stands
    ROAMING_KEEPS_AXES = 0x20, // set when it is destroyed (RS_roamOnDestroyed)
    ROAMING_LOSS_IGNORED = 0x40, // the other members of a flock do not evade when their leader is destroyed (RS_flockLoseMember)
    ROAMING_STANDS_IN_FLOCK = 0x80, // it stands still in its flock (RS_roamMoveInFlockOnGround)
    ROAMING_OBJECT_LEANS = 0x100, // a speeder bike: it hovers over the ground (RS_hoverFollowGround) and leans by itself, see RS_getLean of its AI
    ROAMING_CAN_RISE = 0x200, // it waits as in ROAMING_WAIT, until it rises (RS_roamStartRise)
    ROAMING_KEEP_SAVED_STATE = 0x400, // starting another state does not drop saved_state
    ROAMING_NO_DIVE = 0x800, // from never_dives of the level data: it evades in another way (RS_roamEvade)
    ROAMING_IGNORES_PLAYERS = 0x1000, // it does not avoid the players; set when it starts ROAMING_FOLLOW_LINE (RS_roamStartSpeederBikeChase)
    // For one frame its axes are not made right-angled again (RS_roamUpdate); set for a member of a flock that is near its place (OBJflock::RS_update).
    ROAMING_SKIP_AXES = 0x2000,
    ROAMING_STANDS_TO_TURN = 0x4000, // it stands still, and does not only slow down, until its target is in front of it
    ROAMING_LOOKS_FAR = 0x8000, // it looks 150 ahead for obstacles, however fast it is (RS_roamAvoidObstaclesWithBall)
    ROAMING_OFF = 0x10000, // its state is not updated; set while it is launched (RS_roamLaunch)
    ROAMING_FLOCK_HEIGHT = 0x20000, // in a flock its AI says how high it flies (RS_getFlockLeaderHeight)
    ROAMING_PASSES_PLACE = 0x40000, // set by RS_roamStartFollowLine; it flies on straight ahead when its place is behind it, and too near for a turn
    ROAMING_NO_TUMBLE = 0x80000, // when an ion weapon has switched it off it only slows down (RS_roamUpdateIonDisabled)
    ROAMING_TURNS_BY_SPEED = 0x100000, // it turns more slowly when it flies slowly (RS_roamSteerTowards)
    ROAMING_NO_SWAY = 0x200000, // its sway_strength is 0, whatever the level data says
    ROAMING_HAS_CRASHED = 0x400000, // when it last looked something was in its way (RS_roamCheckCrash, RS_roamAvoidObstacles)
    ROAMING_TURNS_FAST = 0x800000 // it has been put behind the first player and is faster for now, and it avoids nothing (RS_roamChaseTarget)
};

enum { MAX_ROUTE_WAYPOINTS = 7 };

// A way along waypoints.
struct WaypointRoute {
    unsigned char place; // the one in waypoints that it goes to now
    u16 waypoints[MAX_ROUTE_WAYPOINTS]; // the next ones; after the last one of them it looks for the rest of the way
};

// What AIMOVEfreeRoaming does.
enum {
    ROAMING_FIRST_SHORT = 1, // from this to ROAMING_LAST_SHORT it goes back to saved_state after a while
    ROAMING_TURN = 2, // turns for a while (RS_roamUpdateTurn), then goes back to saved_state
    ROAMING_ROLL_AND_PITCH = 3, // rolls to one side and then pulls its nose up (RS_roamUpdateRollAndPitch), also for a while
    ROAMING_WEAVE = 4, // turns this way and that at random for a while (RS_roamUpdateWeave), when something has hit it
    ROAMING_LAST_SHORT = 4,
    ROAMING_FOLLOW_LINE = 5, // chases an object along a line (RS_roamUpdateSpeederBikeChase, whose error text calls it "Speederbike chase")
    ROAMING_PASS_OBJECT = 6, // flies past an object again and again (RS_roamUpdatePassObject)
    ROAMING_WINGMAN = 7, // flies next to a player or behind him (RS_roamUpdateWingman)
    ROAMING_FOLLOW_PLAYER = 8, // stays right next to a player (RS_roamUpdateFollowPlayer)
    ROAMING_FIRST_ATTACK = 9, // from this to ROAMING_LAST_ATTACK it attacks
    ROAMING_CHASE = 10, // flies at its target until that is in range (RS_roamUpdateChase)
    ROAMING_FOLLOW_TARGET = 11, // stays behind its target, at the distance that it shoots from (RS_roamUpdateFollowTarget)
    ROAMING_ATTACK_TURNING = 12, // turns to its target from where it stands (RS_roamUpdateAttackTurning)
    ROAMING_WAYPOINT = 13, // goes to a waypoint that it has reserved, and attacks from there (RS_roamUpdateAttackWaypoint)
    ROAMING_ROUTE = 14, // goes to a target by waypoints (RS_freeRoamRouteToTarget)
    ROAMING_HOVER = 15, // hovers to a waypoint and waits there (RS_roamUpdateHover)
    ROAMING_HOVER_NEAR = 16, // hovers near its first place, turned to the player (RS_roamUpdateHoverNear)
    ROAMING_LAST_ATTACK = 17,
    ROAMING_LEAVE = 18, // leaves the fight (RS_roamStartLeaving)
    ROAMING_STAND = 19,
    ROAMING_GO_TO_WAYPOINT = 20, // goes to a waypoint and stands there (RS_roamUpdateGoToWaypoint)
    ROAMING_WAYPOINT_PATH = 21, // goes along a path of waypoints (RS_roamUpdateWaypointPath)
    ROAMING_AREA = 22, // goes to a place in an area
    ROAMING_ESCORT = 23, // stays next to another object (RS_freeRoamEscort)
    ROAMING_LINE_1 = 24, // goes along a line of its own
    ROAMING_LINE_2 = 25, // the same, and stays near a player
    ROAMING_WAIT = 26, // waits until its wave lets it attack (RS_roamUpdateWait); hits do not matter to it then
    ROAMING_RISE = 27, // rises for a while (RS_roamUpdateRise); it is not saved as the state to go back to
    ROAMING_DO_NOTHING = 28, // does nothing in it
    ROAMING_GO_TO_TRAP = 29, // RS_freeRoamGoToTrap
    ROAMING_GO_NEAR_OBJECT = 30, // goes to a place next to an object, then flies on straight ahead (RS_roamUpdateAirDrop)
    ROAMING_SPEED_AWAY = 31, // turns to a waypoint, then flies off that way very fast and is gone (RS_roamUpdateEnterHyperspace)
    ROAMING_MATCH_SPEED = 33, // see RS_roamUpdateMatchSpeed
    ROAMING_UNK_35 = 35, // from this and the next one it does not go to most other states
    ROAMING_DESTROYED = 36 // its health is gone; it does nothing any more (RS_roamOnDestroyed)
};

// The state to go back to after a short interruption.
struct RoamingSavedState {
    unsigned char state;
    union {
        struct {
            float time_left; // seconds that it still goes faster
            float speed;
            float delay; // seconds until it starts
        } rise; // ROAMING_RISE
        struct { // the speeds are in radians per frame
            float time_left; // in seconds
            float turn_speed;
            float pitch_speed; // 0: it gets level
            float roll_speed; // 0: it leans as it always does in a turn
        } turn; // ROAMING_TURN
        struct { // the same
            float time_left;
            float pitch_speed;
            float roll_speed; // while it pitches
            float first_roll_speed; // until it leans as far as roll says
            float roll; // in radians, below 0 to the other side
        } roll_and_pitch; // ROAMING_ROLL_AND_PITCH
        struct { // the same
            float time_left;
            float change_time; // seconds until it turns another way
            float pitch_speed;
            float turn_speed;
            float roll_speed; // 0: it leans as it always does in a turn; it is used as degrees
        } weave; // ROAMING_WEAVE
    } data;
};

// A speed that changes slowly.
struct RoamingSpeedChange {
    float new_speed;
    float time_left; // in seconds
    float old_speed;
    float duration;
};

// In attack_way of AIMOVEfreeRoaming: how it attacks.
enum {
    ATTACK_TURNING = 1, // ROAMING_ATTACK_TURNING
    ATTACK_WAYPOINT = 2, // from a waypoint: RS_freeRoamPickOffenseWaypoint
    ATTACK_ROUTE = 3, // it goes to its target by waypoints: RS_freeRoamRouteToTarget
    ATTACK_FOLLOW = 4 // ROAMING_FOLLOW_TARGET
};

// In step of ROAMING_ROUTE.
enum {
    TARGET_ROUTE_GOES = 0, // goes to the waypoint that is nearest to the target
    TARGET_ROUTE_IN_RANGE = 1, // the target is in range: goes to a waypoint to attack from, which it has reserved
    TARGET_ROUTE_IS_THERE = 2, // stands there and turns to the target
    TARGET_ROUTE_NONE = 3 // there is no route: it stands still
};

// In step of ROAMING_HOVER_NEAR.
enum {
    HOVER_NEAR_MOVES = 0, // goes to another place
    HOVER_NEAR_WAITS = 1, // stays there for a while
    HOVER_NEAR_NO_PLAYER = 2 // no player is near enough
};

// In way of ROAMING_FOLLOW_LINE: where it flies (RS_roamStartSpeederBikeChase sets it).
enum {
    CHASE_BEHIND = 0,
    CHASE_RAM = 1, // from behind, and may ram the object
    CHASE_AHEAD = 2,
    CHASE_AHEAD_2 = 3, // never starts to ram the object
    CHASE_RAM_FROM_START = 4 // like CHASE_RAM
};

// In ram_step of ROAMING_FOLLOW_LINE.
enum {
    RAM_READY = 0, // flies next to the object for 2 to 4 seconds; CHASE_RAM_FROM_START: until it is level with it
    RAM_HIT = 1, // it has just rammed something (RS_roamChaseOnRam)
    RAM_DONE = 2, // for one frame after that
    RAM_SWERVES = 3, // leans and flies to the side, against the object
    RAM_TOUCHES = 4, // has touched it, and goes on like that for 0.15 seconds
    RAM_COMES_CLOSER = 5 // only CHASE_RAM_FROM_START: comes nearer to the object, by 2 per second
};

// In avoid_way of AIMOVEfreeRoaming: how it looks for obstacles (RS_roamAvoidObstacles). All other numbers are like AVOID_WITH_BALL.
enum {
    AVOID_WITH_BALL = 0,
    AVOID_WITH_LINES = 1,
    AVOID_OFF = 2, // not at all, and it does not avoid the players either
    AVOID_ONLY_TURNING = 3, // with a ball; it only turns to the left and right
    AVOID_OR_STOP = 4, // with a ball; if it has found something it stops when a player is very near
    AVOID_NOTHING = 5 // the players only where RS_roamAvoidPlayersOnly is called
};

// In step of ROAMING_PASS_OBJECT.
enum {
    PASS_FLY_THERE = 0,
    PASS_FLY_ON = 1, // it is past the object and flies straight ahead until it is far away
    PASS_FLY_BACK = 2 // in front of the first player's view
};

// In step of ROAMING_GO_NEAR_OBJECT.
enum {
    GO_NEAR_ON_WAY = 0,
    GO_NEAR_LEVELS_OUT = 1, // it was there and turns until it flies level
    GO_NEAR_DONE = 2
};

// In step of ROAMING_SPEED_AWAY.
enum {
    SPEED_AWAY_ON_WAY = 0,
    SPEED_AWAY_FIRST = 1, // it points at the waypoint and gets faster for a second
    SPEED_AWAY_LAST = 2 // now not so quickly any more, until it is removed
};

// What RS_isDoing can ask for.
enum {
    ROAMING_KIND_LEAVES = 0, // it leaves the fight
    ROAMING_KIND_ATTACKS = 1, // one of the states from ROAMING_FIRST_ATTACK to ROAMING_LAST_ATTACK
    ROAMING_KIND_GOES_NEAR = 2 // ROAMING_GO_NEAR_OBJECT, before GO_NEAR_DONE
};

// In mode of ROAMING_WAYPOINT_PATH: what comes after the last waypoint.
enum {
    WAYPOINT_PATH_ONCE = 0, // it stands still there
    WAYPOINT_PATH_BACK = 1, // it goes back, and then again from the start
    WAYPOINT_PATH_ROUND = 2, // it starts again with the first one
    WAYPOINT_PATH_GOES_BACK = 4 // it is on its way back
};

// What a player's wingman needs besides; made by RS_wingmanInit or RS_roamStartFollowPlayer.
struct RoamingWingman {
    Vec3 place; // where it flies, seen from the player
    unsigned char unk_c[0x18 - 0xc];
    // How its place changes while it covers the player (RS_roamUpdateWingman).
    float side_factor; // place.x is multiplied by it; always 0: right behind him
    float height_change; // is added: goes to -20, and back to 0 when ahead_change is there
    float ahead_change; // is added: goes to -130 the first time and stays there
    unsigned char player; // whose wingman it is
};

struct AttackWave;
struct AIshared;

extern "C" AttackWave *first_attack_wave; // the first one of all, or 0

// Enemies that attack in waves: when enough members of a wave are gone, or after some time, the next one comes. They belong together by a number
// in the level data, or by the spawner that they come from.
struct AttackWave {
    int size; // how many attack at most in one wave
    int max_losses; // when so many of them are gone the next wave comes
    float time; // seconds since this one started
    float max_time; // after this the next one comes in any case; 0: it does not
    int losses; // how many of this wave are gone
    int member_count; // how many have started to attack in this wave (RS_attackWaveTryJoin)
    int id; // the number in the level data, or 0
    L3Dspawner *spawner; // makes the members of the next wave, or 0
    unsigned char spawner_entry; // which of its objects that makes (RS_spawnerSpawn)
    unsigned char is_off; // 1 until somebody attacks: there is no next wave then
    AttackWave *next;

    AttackWave(int id, L3Dspawner *spawner)
    {
        size = 5;
        max_losses = 4;
        max_time = 0.0f;
        time = 0.0f;
        losses = 0;
        member_count = 0;
        this->id = id;
        this->spawner = spawner;
        is_off = 1;
        next = first_attack_wave;
        first_attack_wave = this;
    }
    ~AttackWave()
    {
        if (first_attack_wave == this)
            first_attack_wave = next;
        else {
            for (AttackWave *wave = first_attack_wave; wave; wave = wave->next) {
                if (wave->next == this) {
                    wave->next = next;
                    break;
                }
            }
        }
    }
};

// Controls an object that has more to do than to follow its path. It is not an AI itself.
struct AIMOVEfreeRoaming {
    int flags; // see ROAMING_...
    L3DroamingPart *l3d_part; // the level data about it, or 0
    float turn_speed; // the most; in radians per frame
    float lean; // the most that it leans to the side in a turn, in radians
    float speed; // the usual one
    float low_speed;
    float high_speed;
    float acceleration; // per frame
    float attack_turn_speed; // turn_speed of the leader of a flock that attacks (RS_flockAttackObject)
    float follow_turn_speed; // the same in ROAMING_FOLLOW_TARGET, while its target flies about the same way as itself
    float avoid_turn_factor; // how much faster than turn_speed it can turn to avoid something (RS_roamTurnPast)
    RoamingSpeedChange low_speed_change;
    RoamingSpeedChange high_speed_change;
    L3Dobject *area; // for ROAMING_AREA
    float sway_time; // seconds until it sways another way
    float sway_strength; // 0: none, 1: a little, 2: a lot; 100: often and fast, but not far
    float sway_limit; // how far it gets from its real place; -1: as sway_strength says
    Vec3 sway; // how far it is from its real place, because it flies a little unsteadily (RS_roamSway)
    Vec3 sway_target; // where sway goes
    Vec3 sway_velocity; // per frame
    unsigned char evade_chance; // of 256, that a hit makes it weave, turn or roll
    unsigned char unk_81[0x84 - 0x81];
    Vec3 spin_axis; // a hit turns it around this axis
    float spin; // by this many degrees per frame, less and less
    RoamingWingman *wingman; // or 0
    AIMOVE *move; // the AI that it works for
    OBJflock *flock; // that it belongs to, or 0
    unsigned char state; // what it is doing, see ROAMING_...
    union {
        float time; // in several states: seconds since or until something; 0 when it goes back to saved_state
        struct {
            int object_handle; // the object whose speed it takes over
            float speed;
        } match_speed;
        struct {
            float slow_time; // seconds that it still flies a little slower, after it had to avoid something
            float wings_time; // seconds until it opens or closes its wings, because the player did
            unsigned char is_closing; // 0: it opens its wings, 1: it closes them, 2: neither yet
            unsigned char is_covering; // 1: it falls back, to get behind an enemy who follows the player
        } wingman; // ROAMING_WINGMAN
        struct {
            float animation_time; // seconds until a character gets its next animation
            unsigned char unk_4[0xc - 0x4];
            unsigned char unk_c; // 0 when it starts; nothing reads it
        } stand;
        struct {
            float time_left; // in seconds, until it goes to another place
            Vec3 place; // where it goes
        } area;
        struct {
            float unk_0; // 0 when it starts; nothing reads it
            unsigned char unk_4[0x8 - 0x4];
            int object_handle; // the object that it stays next to
            unsigned char unk_c[0x10 - 0xc];
            Vec3 place; // where it stays, seen from that object
            unsigned char is_behind_reached; // it goes to a place behind the object first if this is 0
        } escort;
        struct {
            PathLine *line;
            float distance; // how far ahead of the player it stays; below 0: behind him
            unsigned char player;
        } player_line;
        int trap_handle; // ROAMING_GO_TO_TRAP: the EndorTrap that it goes to
        int ignored_handle; // ROAMING_DO_NOTHING: an object that it does not notice when it looks whether it flies into something (RS_roamCheckCrash)
        struct {
            u16 waypoint; // the one that it has reserved
            WaypointRoute route; // to that one
            unsigned char is_there; // only for ROAMING_WAYPOINT
        } waypoint; // ROAMING_WAYPOINT and ROAMING_GO_TO_WAYPOINT
        struct {
            u16 waypoint; // the one that it goes to
            u16 target_waypoint; // the one that is nearest to the target
            WaypointRoute route; // to waypoint
            float unk_14; // 0 when it has chosen its target; nothing reads it
            unsigned char step; // see TARGET_ROUTE_...
            signed char player; // the target if that is a player, or -1
        } target_route; // ROAMING_ROUTE
        struct {
            float circling_time; // seconds that it has turned as fast as it can, and still does not point at its target (RS_roamSteerTowards)
            float roll; // how it leans then, in radians
            WeaponTarget target; // what it attacks; its handle is -1 until it has chosen one
        } attack; // ROAMING_CHASE and ROAMING_FOLLOW_TARGET, and state 0 of the leader of a flock
        struct {
            float wait_time; // in seconds, until it goes to another waypoint
            u16 waypoint; // the one that it has reserved; NO_WAYPOINT: none, it stays where it is
            WaypointRoute route; // to that one
            int net; // the list of the waypoints that it chooses from (RS_waypointNetGet)
            float player_distance; // how far from the player it stays at least
            unsigned char is_there;
            unsigned char is_using_routes; // it goes there along the links between the waypoints
        } hover; // ROAMING_HOVER
        struct {
            float wait_time; // in seconds, until it goes to another place
            float bob_angle; // it goes up and down like a sine; in radians, one per second
            float bob; // how much higher than its real place that puts it
            Vec3 place; // where it goes
            Vec3 center; // where it was at first; it stays near that
            unsigned char step; // see HOVER_NEAR_...
        } hover_near; // ROAMING_HOVER_NEAR
        struct {
            unsigned char mode; // see WAYPOINT_PATH_...
            signed char place; // the one of the path's waypoints that it goes to
            int path; // in ai_waypoint_paths
            WaypointRoute route; // to that waypoint
        } waypoint_path; // ROAMING_WAYPOINT_PATH
        struct {
            Vec3 place; // where it goes
            u16 waypoint; // or this waypoint; NO_WAYPOINT: none
            WaypointRoute route; // to that one
        } leave; // ROAMING_LEAVE
        struct {
            int object_handle; // the one that it chases, usually a player's speeder bike
            float time_left; // in seconds: CHASE_BEHIND and CHASE_AHEAD: until it may ram the object; RAM_HIT: until that is over, 2 at first
            float speed; // its own
            float object_speed; // that of the object
            float brake_time; // seconds that the object has been slowing down, by more than 15 per second
            float distance; // how far behind the object or ahead of it it flies
            // How far all rams together push it to the side: RS_roamUpdateSpeederBikeChase adds it to where it flies, and lets it go back to 0 by 0.5
            // per second.
            float side_push;
            float last_push; // what the last ram has added to that (RS_roamChaseOnRam); RS_roamUpdateSpeederBikeChase does not read it
            float object_side; // how far the object is to the side of it; 10000 at first. RS_roamUpdateSpeederBikeChase does not read it
            float ram_roll; // how far it leans to the side, in radians: goes to 30 degrees in RAM_SWERVES and back to 0 after it, by 200 degrees per second
            float ram_wait; // in seconds; it only rams something else than that object when this is 0.
            Vec3 ram_direction; // RAM_COMES_CLOSER: from the object to it
            float distance_change; // is added to how far ahead it is, and goes back to 0 by 50 per second; it is 0 from the start
            float sway_angle; // how far ahead it flies changes with the sine of this; in radians, one per second
            union {
                float step_time_left; // in seconds: 2 to 4 at random in RAM_READY, 0.15 in RAM_TOUCHES
                float object_distance; // RAM_COMES_CLOSER: to the object
            };
            float ram_side; // how much further to the side it flies in RAM_SWERVES and RAM_TOUCHES, to reach the object: 1 or -1
            float speedup_time; // seconds that it still flies slower than usual when it is ahead, because the first player did a speed-up: he can catch up
            PathLine *line;
            unsigned char way; // see CHASE_...
            unsigned char ram_step; // see RAM_...
            unsigned char is_player_gone; // the player that it chases was destroyed in the last frame: it starts again near him
            unsigned char side; // which side of it the object is on: 1 or 0; 255: not known yet
            unsigned char ram_count; // how often it has rammed something, up to 3
            unsigned char unk_55[0x58 - 0x55];
        } follow_line; // ROAMING_FOLLOW_LINE
        PathLine *line; // ROAMING_LINE_1 and ROAMING_LINE_2
        struct {
            int object_handle;
            float side; // these three: where it goes, seen from that object
            float up;
            float ahead;
            float distance; // it is there when it is so near
            Vec3 place; // the same place in the level
            Vec3 far_place; // where it goes then: far away straight ahead
            unsigned char step; // see GO_NEAR_...
        } go_near; // ROAMING_GO_NEAR_OBJECT
        struct {
            Vec3 place; // of the waypoint
            unsigned char step; // see SPEED_AWAY_...
            float time; // in seconds, since the step has begun
            float start_speed;
        } speed_away; // ROAMING_SPEED_AWAY
        struct {
            unsigned char step; // see PASS_...
            unsigned char was_behind; // the object has been ahead of it, at any distance; only after that it can fly past
            int object_handle;
            float speed;
        } pass; // ROAMING_PASS_OBJECT
    } state_data;
    RoamingSavedState *saved_state; // or 0
    float turn; // how fast a hovering object turns to the left or right, in radians per frame (RS_roamHoverTurnTo)
    float lean_factor; // it leans this much more in a turn; 1: as far as lean when it turns as fast as it can
    float drift; // 0: it moves exactly where it points; the higher, the slower its velocity follows; more than 1 is the same as 1
    float drift_rate; // with a drift of 1: the share of the difference that is made up in one frame
    u16 waypoint; // the last one that it reached, or the nearest one when it began to look for a route; NO_WAYPOINT: none
    signed char bloke_plane; // the one that it is on, or -1
    unsigned char avoid_way; // how it goes around what is in its way, see AVOID_...
    unsigned char crash_turn; // when it looks whether it flies into something: see AIshared
    unsigned char unk_115[0x118 - 0x115];
    float crash_time; // seconds that it still looks for that in every frame, because it has flown into something
    float axes_time; // seconds until its axes are made right-angled again and it looks for crashes, see RS_roamUpdate
    // What it sees of its target in ROAMING_FOLLOW_TARGET. When that turns, it should take a while until the object reacts. BUG: it reacts at once, because
    // lbl_800A2B14 is always 0 (RS_roamUpdateFollowTarget).
    Transform seen_target; // where it thinks that the target is: it only flew on straight ahead
    float target_heading; // of the last frame, in radians
    float target_pitch;
    float target_pitch_rate; // how fast that changed, in radians per frame
    float target_heading_rate;
    float reaction_time_left; // in seconds; 0: it sees the target where it is
    float reaction_time; // 0: at once
    float move_time_left; // in seconds, see L3DroamingPart::move_time; below 0: it stands for so long
    signed char player_choice; // whether it chooses its target from all players: 0 no, 1 yes, 2 as the level says (RS_choosePlayerToAttack)
    unsigned char target_players; // which players it may attack: 1 and 2 are bits for the two (RS_roamFindTargetPlayers)
    unsigned char attacks_any_craft;
    unsigned char attack_way; // see ATTACK_...
    unsigned char has_left; // the script that runs when it leaves the fight has run, if it has one
    unsigned char unk_185[0x188 - 0x185];
    float nearest_player_distance;
    float start_time_left; // in seconds, see L3DroamingPart::start_range: until it starts or stops; -1: neither
    float near_state; // 0: a player is near, 2: none is; up to 1 more: seconds until near_script or far_script may run
    float courage; // less when something near it is destroyed (RS_aiOnDestroyed)
    float launch_time; // seconds that it still goes straight on after its launch
    AttackWave *wave; // or 0

    // Whether it stays at the first place that it goes to in an area.
    int RS_isStaying()
    {
        if (!l3d_part || !l3d_part->is_staying)
            return 0;
        return 1;
    }

    // The flags that a waypoint needs so that this object may use it: the side that the object is on decides.
    int RS_getWaypointFlags()
    {
        R3Object *object = move->object;
        if (object->affiliation == SIDE_REBEL)
            return WAYPOINT_SIDE_1;
        if (object->affiliation == SIDE_IMPERIAL)
            return WAYPOINT_SIDE_2;
        return 0;
    }

    int RS_isInState(int number) const { return state == number; }

    AIMOVEfreeRoaming(AIMOVE *move) NAMED(AIMOVEfreeRoaming__ctor);
    // Whether the object that it chases is not on side 1 (ROAMING_FOLLOW_LINE).
    int RS_isNotOnSideOne() const { return state_data.follow_line.side != 1; }

    virtual void RS_end(); // ends what it does and deletes it (RS_roamEnd)
    virtual void RS_startGoToWaypoint(int waypoint); // goes to a waypoint: ROAMING_GO_TO_WAYPOINT
    virtual void RS_goToNearestWaypoint(int flags); // the same with the nearest one that has these flags
    virtual void RS_startWaypointPath(int path, int mode); // goes along a path of waypoints: ROAMING_WAYPOINT_PATH
    virtual void RS_startStayInArea(L3Dobject *area); // goes to a place in an area: ROAMING_AREA
    virtual void RS_setArea(L3Dobject *area); // sets the area, for later
    virtual void RS_startRise(float delay); // rises: ROAMING_RISE
    virtual void RS_launch(); // is launched from another object (RS_roamLaunch)
    virtual void RS_onDestroyed(); // its object has no health left: ROAMING_DESTROYED (RS_roamOnDestroyed)
    virtual void RS_startLeaving(); // leaves the fight: ROAMING_LEAVE
    virtual void RS_startWingman(); // takes its place next to the player: ROAMING_WINGMAN (RS_roamStartWingman)
    // Flies near an object, usually a player; way: see CHASE_... (RS_roamStartSpeederBikeChase).
    virtual void RS_startSpeederBikeChase(int object_handle, int way, float distance);
    virtual void RS_startPassObject(); // way 3 of that
    virtual void RS_startAttack(); // attacks, as attack_way says (RS_roamStartAttack)
    virtual void RS_startFollowTarget(); // the ways to attack: ATTACK_FOLLOW
    virtual void RS_startAttackTurning(); // ATTACK_TURNING
    virtual void RS_pickOffenseWaypoint(); // goes to a waypoint to attack (RS_freeRoamPickOffenseWaypoint)
    virtual void RS_routeToTarget(); // ATTACK_ROUTE
    virtual void RS_startHover(); // starts ROAMING_HOVER (RS_roamStartHover)
    virtual void RS_startHoverNear(); // starts ROAMING_HOVER_NEAR (RS_roamStartHoverNear)
    virtual void RS_stopAttack(); // only for a flock: all members stop what they do, because the target is gone or too far away
    // Goes to another object and stays next to it: ROAMING_ESCORT.
    virtual void RS_startEscort(int object_handle, int side, float distance);
    virtual void RS_startFollowLine(L3Dline *l3d_line); // goes along a line of its own (RS_roamStartFollowLine); a flock goes back to its path
    // Goes along a line and stays near a player: ROAMING_LINE_2 (RS_roamStartFollowLineNearPlayer).
    virtual void RS_roamStartFollowLineNearPlayer(L3Dline *l3d_line, float distance, int player);
    // It stays on its path and takes over the speed of another object: RS_roamUpdateMatchSpeed does it, state 33.
    virtual void RS_matchSpeed(int handle, float acceleration);
    virtual void RS_stand(); // stops and stands where it is (RS_roamStartStand)
    // Becomes the companion of the player with this object: ROAMING_FOLLOW_PLAYER (RS_roamStartFollowPlayer).
    virtual void RS_startFollowPlayer(int player_handle, int unused);
    virtual void RS_startDoingNothing(int object_handle); // goes to a landing ship that takes it along (OBJimperialLandingShipAI::RS_pickUpObject)
    virtual void RS_startGoToTrap(int trap_handle); // ROAMING_GO_TO_TRAP
    // Goes to a place that is given as seen from an object, until it is so near: state 30 (RS_roamUpdateAirDrop).
    virtual void RS_startAirDrop(int object_handle, float x, float y, float z, float distance);
    virtual void RS_startEnterHyperspace(int waypoint); // turns to a waypoint and speeds away in that direction: ROAMING_SPEED_AWAY; NO_WAYPOINT: at once
    virtual float RS_waypointDistance(int waypoint); // how far away the waypoint is
    virtual int RS_isDoing(int kind); // whether it is doing something of this kind, see ROAMING_KIND_... (RS_roamIsDoing)
    virtual void RS_setAttackWay(int way); // sets attack_way
    virtual void RS_setPlayerChoice(int choice); // sets player_choice
};

extern "C" int RS_roamChaseIsRamming(const AIMOVEfreeRoaming *roaming); // whether it is in one of the last two steps of ramming what it chases

// A part of what a roaming object does in one of its states.
typedef void (AIMOVEfreeRoaming::*RoamingStateUpdate)();
extern const RoamingStateUpdate roam_state_updates[ROAMING_DESTROYED + 1]; // what it does in each state
extern const RoamingStateUpdate roam_state_turn_updates[ROAMING_DESTROYED + 1]; // what it does in each state when its turn comes; or 0

// What controls a flock as a whole. It passes most orders on to the leader or to all members; flock is the flock itself.
struct AIMOVEfreeRoamingFlock : AIMOVEfreeRoaming {
    AIMOVEfreeRoamingFlock(AIMOVE *move) : AIMOVEfreeRoaming(move) {}
    virtual void RS_end();
    virtual void RS_startRiseSome(int count, float delay); // lets some of the members rise (RS_flockStartRiseSome)
    // The leader goes along a line and stays near the first player (RS_flockStartFollowLineNearPlayer).
    virtual void RS_startFollowLineNearPlayer(L3Dline *l3d_line, float distance);
};

// In flock_flags of AIMOVEflock.
enum {
    FLOCK_FLAG_ATTACKS = 0x1, // it has been told to attack; a flock of troopers, pilots or Ewoks has it from the start
    // From the level data: its members do not evade when their leader is destroyed (RS_flockLoseMember), until the flock goes back to its path.
    FLOCK_FLAG_LOSS_IGNORED = 0x2,
    // Its members go around everything, also when they are near their places. Set if its leader is a walker and the level has a landscape.
    FLOCK_FLAG_AVOIDS_ALL = 0x4,
    FLOCK_FLAG_TURNS_BACK = 0x8, // from the level data: after some time in FLOCK_GOES_AWAY it changes to FLOCK_TURNS_BACK
    FLOCK_FLAG_10 = 0x10, // from the level data; nothing looks at it
    FLOCK_FLAG_ATTACKS_ON_PATH = 0x40 // it attacks from its path
};

// In state of AIMOVEflock.
enum {
    FLOCK_ON_PATH = 0, // it follows its path
    FLOCK_ATTACKS = 1, // its leader and members have a target (RS_flockAttackObject)
    FLOCK_WAYPOINT = 2, // its leader goes to a waypoint
    FLOCK_AREA = 3, // it goes to an area
    FLOCK_LEAVES = 4, // it leaves the fight, as in ROAMING_LEAVE (RS_flockStartLeaving)
    // The rest is after FLOCK_ON_PATH, for a flock that keeps its distance to a player on its path (OBJflock::RS_update).
    FLOCK_COMES_CLOSE = 5,
    FLOCK_OVER_PLAYER = 6, // less than 40 m away from him, and higher than he is
    FLOCK_GOES_AWAY = 7, // far in front of him it flies slower, not faster
    FLOCK_TURNS_BACK = 8, // until it is 100 m behind him
    FLOCK_FLIES_OFF = 9 // the player has no health left: it rises to 500 m and is then removed
};

// In members_state of AIMOVEflock.
enum {
    FLOCK_MEMBERS_OBJECTS = 0,
    FLOCK_MEMBERS_PLACES = 1, // only the leader has an object, the others are far away: just their places are known
    FLOCK_MEMBERS_CHANGE = 2 // nothing may be taken out of the flock now
};

// What a flock knows about one of its members besides.
struct FlockPlace {
    Vec3 position; // seen from the leader
    float wait_time; // until it may fire again; at random at first, as in AIfire
    unsigned char figure_kind; // which figure stands for it far away, see RS_figurePicturesAdd
    unsigned char health; // of the member; 0: that one is gone, nothing is drawn for it. More than 255 does not fit
};

// Several objects that stay together. An object itself, which has no model.
struct AIMOVEflock : AIMOVE {
    unsigned char flock_flags; // see FLOCK_FLAG_...
    unsigned char stays_when_empty; // always 0
    u16 member_count;
    u16 living_count; // how many members are still there
    unsigned char unk_4e[0x50 - 0x4e];
    AIMOVE **members; // the first one is the leader; 0: that one is gone
    unsigned char radar_color; // target_mode of one of its members
    unsigned char unk_55[0x58 - 0x55];
    float player_distance; // how far from the player it tries to stay on its path when it attacks; 0: it leaves the path instead
    int flock_target; // the handle of what it attacks, or -1
    float state_time; // seconds: what for depends on state (OBJflock::RS_update)
    unsigned char unk_64[0x70 - 0x64];
    int wait_flag; // it waits until this flag of the level is set; 0: it does not wait (RS_flockCanGo)
    unsigned char state; // what it is doing, see FLOCK_LEAVES
    unsigned char is_wide; // it reaches farther along x than along z: sorted_members goes by x then (RS_flockSortMembers)
    unsigned char unk_76[0x78 - 0x76];
    unsigned char *sorted_members; // the numbers of the members from the lowest x or z to the highest
    unsigned char *sorted_places; // for each member, where it is in sorted_members
    unsigned char formation; // 0 to 8: how its members are placed, see RS_flockGetMemberPlace
    unsigned char next_formation; // the one that it changes to; 9: none
    unsigned char unk_82[0x84 - 0x82];
    float formation_time; // seconds until the change to next_formation is done, 9 at first
    int row_size; // how many of them fly side by side
    float spacing; // how far its members are apart, to the side and from front to back
    float side_spacing; // half of that; a member ahead counts as in the way unless it is farther to the left than this (RS_flockCheckNeighbours)
    float width; // how much room its leader keeps to obstacles, for the others
    FlockPlace *places; // one for each member; 0: it has none
    Vec3 box_start; // of the box around all members
    Vec3 box_end;
    unsigned char members_state; // which members it has now, see FLOCK_MEMBERS_...
    unsigned char picture; // of its members without an object: 1 more than OBJcharacter::RS_getPicture, or 0
    unsigned char unk_b6[0xb8 - 0xb6];

    AIMOVEflock(R3Object *object) : AIMOVE(object) {}
    virtual void RS_setTargetObject(int is_added, int target);
    virtual void RS_setTargetType(int is_added, int object_type);
    virtual void RS_setTargetKind(int is_added, int kind);
};

struct OBJflock : R3Object, AIMOVEflock {
    OBJflock(int type) : R3Object(type), AIMOVEflock(this) {}
    int RS_initFromLevel(L3Dflock *l3d_flock) NAMED(OBJflock__RS_initFromLevel); // sets it up; returns 0 if that fails
    virtual void RS_update();
    virtual void RS_draw(int mode) NAMED(OBJflock__RS_draw);
    virtual int RS_handleMessage(Message *message);
    static OBJflock *RS_alloc(int type) NAMED(OBJflock__RS_alloc);
    virtual void RS_delete();
};

// Where an object is, or 0 without one.
inline Transform *RS_getTransformOf(R3Object *object)
{
    if (!object)
        return 0;
    return &object->transform;
}

// How many places there are for members in the flock of a roaming object; some can be empty.
inline int RS_flockSize(const AIMOVEfreeRoaming *roaming) { return roaming->flock->member_count; }

// How the members of a squad stand (RS_squadGetStandingPlace).
enum {
    BOT_FORMATION_WEDGE = 0, // two lines from the leader, to each side and back
    BOT_FORMATION_FILE = 1, // one file
    BOT_FORMATION_FILES = 2, // several files, the first row with the leader
    BOT_FORMATION_FILES_BEHIND = 3, // several files behind the leader
    BOT_FORMATION_CROWD = 4, // anywhere around the leader
    BOT_FORMATION_TRIANGLE = 5, // see triangle_rows
    BOT_FORMATION_SLANTED_FILES = 6, // several files; in the first row each one stands a little farther back than the one before
    BOT_FORMATION_ROW_AND_FILE = 7, // a row with the leader, and one file behind him
    BOT_FORMATION_CIRCLE = 8, // around the leader
    BOT_FORMATION_TWO_ROWS = 9, // in the middle of the first one the leader
    BOT_FORMATION_TWO_ROWS_AHEAD = 10, // in front of the leader
    BOT_FORMATION_BLUNT_WEDGE = 11 // a wedge with two at its tip
};

// The part of the level data about how a bot behaves.
struct AIbotInfo {
    int created_script; // runs when the object is made; in bytes from the start of the L3Dobject, 0: none
    int update_script; // runs in every frame; in bytes from the start of the L3Dobject, 0: none
    int skill; // from 0 to 100, how good it is. Its courage comes from it, and whether it runs away from a grenade
    int is_wandering; // what it does when it has no command. 0: it guards the place where it is, 1: it wanders
    int squad_size; // how many members its squad has; 1 or less: it has none
    int formation; // how the members of its squad stand, see BOT_FORMATION_...
    int squad_formation_size; // copied to formation_size of BotSquad; that is half the squad for BOT_FORMATION_WEDGE and BOT_FORMATION_BLUNT_WEDGE
    float spacing; // copied to spacing of BotSquad, times RS_getSquadSpacing of the leader
    int leader_l3d_handle; // the level data of another object that leads its squad, or 0
    int squad_gone_script; // runs when all members of its squad are gone; in bytes from the start of the L3Dobject, 0: none
    int attack_wave; // the number of the wave that it belongs to, or 0 (RS_attackWaveFromNumber)
    float reaction_time; // in seconds, until it attacks something that it has seen (RS_botTargetsChoose)
    float view_distance; // it does not see what is farther away
    int weapon_chance; // of 100: how likely it leaves its weapon behind when it dies (AIMOVEcharacter::RS_takeHit)
    int health_chance; // the same for a health pack
    int has_weapon; // 0: the character does not get its first weapon when it is set up, and its bot never fires
};

enum {
    HIT_HAS_DIRECTION = 1
};

// Something that the bots near it hear: a hit, a shot or a player.
struct HitNews {
    Vec3 position; // of what is hit or heard
    Vec3 direction; // of the shot that hits, only with HIT_HAS_DIRECTION
    unsigned char flags;
};

// The last one that a bot has heard about.
struct BotHitNews {
    HitNews news;
    unsigned char is_new; // until the end of its next update
    float hearing_distance; // it hears about something that is nearer than this

    BotHitNews() NAMED(BotHitNews__ctor);
};

enum {
    MAX_BOT_TARGET_TYPES = 9,
    MAX_BOT_TARGET_OBJECTS = 4
};

// What a bot shoots at. BotTargets__ctor sets it up.
struct BotTargets {
    float view_cosine; // it only fires at what is not farther to the side of where its gun points: the cosine of that angle
    float miss_distance; // how far next to its target it aims; it gets less from second to second
    Vec3 miss_direction; // to which side
    unsigned char unk_14[0x18 - 0x14];
    float fire_delay; // seconds until it may fire again (RS_botFireAtTarget)
    u16 target_waypoint; // the nearest one to its target if that is not in sight, or NO_WAYPOINT
    unsigned char is_off; // 1: it does not look for targets any more (RS_botFireAtTarget)
    unsigned char is_target_in_sight; // 1: nothing stands between them (RS_botCheckTarget); also when it has no target
    // Whether things are as they should be for an attack (RS_botCheckTarget). They are 0 when it does not see its target.
    unsigned char is_way_free; // 1: it could walk straight to it
    unsigned char is_target_ahead; // 1: it is in front of its gun, see view_cosine
    unsigned char is_shot_free; // 1: nothing is in the way of its shots
    unsigned char shot_count; // how many it has fired since it waited last
    unsigned char max_shot_count; // after so many more it waits for longer (RS_botGetFireDelay)
    signed char player_object; // the one in objects that is a player's, or -1
    unsigned char unk_26[0x28 - 0x26];
    int types[MAX_BOT_TARGET_TYPES]; // it attacks all objects of these types; OBJECT_TYPE_COUNT after the last one
    int type_priorities[8];
    int objects[MAX_BOT_TARGET_OBJECTS]; // and these, by their handles
    int object_count;
    int object_priorities[MAX_BOT_TARGET_OBJECTS];
    int next_target; // the handle of an object that it has seen, or -1
    float next_target_time; // seconds until it reacts to that
    float reaction_time; // from AIbotInfo
    union {
        struct {
            int target; // a handle, or -1
            int target_point; // which of its points it aims at: see RS_chooseAimPoint of R3Object
        };
        WeaponTarget weapon_target; // both together
    };
    WPNbasic *weapons; // of its object, or 0

    BotTargets() NAMED(BotTargets__ctor);
    void RS_setMaxShotCount(int count) { max_shot_count = count; }
    bool RS_isWayFree() const { return is_way_free; }
    bool RS_isTargetAhead() const { return is_target_ahead; }
    u16 RS_getTargetWaypoint() const { return target_waypoint; }
    bool RS_isTargetInSight() const { return is_target_in_sight; }
};

// One thing that a bot has to do.
struct BotCommand {
    signed char kind; // see BOT_COMMAND_...
    unsigned char is_once; // 1: it is taken off the list when it is done
    unsigned char is_started;
    unsigned char id; // all commands are numbered, so that they can be found again
    union {
        float time; // in seconds
        u16 waypoint;
        struct {
            int object; // its handle, or -1; it is looked up when the command starts
            u16 id; // for RS_scriptResolveId; 0: none
            float side; // only BOT_COMMAND_FOLLOW_OBJECT: the place next to the object where it goes
            float ahead;
        } object; // BOT_COMMAND_GUARD, BOT_COMMAND_FOLLOW_OBJECT
        struct {
            u16 object_id; // for RS_scriptResolveId; 0: none
            unsigned char unk_2; // the script sets it; RS_botStartFaceObject does not look at it
        } face; // BOT_COMMAND_FACE_OBJECT
        struct {
            unsigned char counter; // of the level: it gets 1 more
            signed char command_id; // of the command that is removed then, or -1
            short distance; // when the first player is nearer than this
        } watch; // BOT_COMMAND_WATCH_PLAYER
        unsigned char message; // BOT_COMMAND_SEND_MESSAGE: which one
        struct {
            unsigned char is_cleared; // 0: the flag is set
            unsigned char flag; // which one: see RS_botSetFlag
        } bot_flag; // BOT_COMMAND_SET_FLAG
        struct {
            int path; // which one in ai_waypoint_paths
            signed char mode; // see WAYPOINT_PATH_...
        } path; // BOT_COMMAND_FOLLOW_PATH
        struct {
            unsigned char has_joined; // 1: it has its place in the attack wave, or it needs none
            // Set when the command is added, and by the leader when it joins the wave of its spawner (RS_botUpdateAttack), who also clears has_joined of
            // its members.
            unsigned char has_no_wave;
        } formation; // BOT_COMMAND_KEEP_FORMATION
        struct {
            u16 waypoint;
            u16 look_at; // another waypoint
        } stand; // BOT_COMMAND_STAND_AT_WAYPOINT
        struct {
            signed char command_id; // of the command that is removed
            unsigned char is_done;
            unsigned char flag; // of the level
            unsigned char is_set; // which value it has to have; 0: it is not set
        } flag; // BOT_COMMAND_REMOVE_BY_FLAG
        struct {
            signed char command_id;
            unsigned char is_done;
            unsigned char counter; // of the level
            unsigned char comparison; // see COMPARE_...
            unsigned char value;
        } counter; // BOT_COMMAND_REMOVE_BY_COUNTER
        struct {
            unsigned char is_subtracted; // 0: amount is added
            int amount;
            int counter; // of the level
        } change; // BOT_COMMAND_CHANGE_COUNTER
        struct {
            unsigned char kind; // see BOT_NUMBER_...
            float value;
        } number; // BOT_COMMAND_SET_NUMBER
        u16 waypoints[10]; // BOT_COMMAND_SET_ATTACK_WAYPOINT: one for each member of the squad
        struct {
            int order; // what it does for him at first: see BOT_ORDER_...
            int player; // which one, or -1
        } companion; // BOT_COMMAND_FOLLOW_PLAYER
        struct {
            int list; // which one in cover_places
            unsigned char flag; // of the level: it takes cover while the flag has the right value
            unsigned char is_set; // which value that is; 0: it is not set
        } cover; // BOT_COMMAND_SET_COVER
        unsigned char crouching; // BOT_COMMAND_SET_CROUCHING: see BOT_CROUCHES_...
        struct {
            unsigned char action; // see BOT_TARGETS_...
            unsigned char group; // which objects, if object is -1: see BOT_TARGET_GROUP_...
            int object; // the handle of a single one, or -1
            int priority;
        } targets; // BOT_COMMAND_SET_TARGETS
        int unk_0[5];
    };
};

enum {
    MAX_BOT_COMMANDS = 64,

    // Where a new command goes on the list.
    BOT_COMMAND_LAST = 0,
    BOT_COMMAND_FIRST = 1,
    BOT_COMMAND_DEFAULT = 10, // it takes the place of the one that is followed when the list is empty

    BOT_COMMAND_WAIT = 0,
    BOT_COMMAND_GUARD = 1,
    BOT_COMMAND_STAND_AT_WAYPOINT = 2,
    BOT_COMMAND_FOLLOW_OBJECT = 3,
    BOT_COMMAND_FACE_OBJECT = 4,
    BOT_COMMAND_WANDER = 5,
    BOT_COMMAND_FOLLOW_PLAYER = 6, // it becomes the companion of a player
    BOT_COMMAND_KEEP_FORMATION = 7,
    BOT_COMMAND_FOLLOW_ROUTE = 8,
    BOT_COMMAND_FOLLOW_PATH = 10,
    BOT_COMMAND_RUN_AWAY = 11,
    BOT_COMMAND_ATTACK = 12,
    BOT_COMMAND_GO_TO_WAYPOINT = 9,
    BOT_COMMAND_SET_TARGETS = 14, // changes what its squad attacks (RS_botDoSetTargets)
    BOT_COMMAND_REMOVE_BY_FLAG = 15, // removes another command when a flag of the level has a value
    BOT_COMMAND_REMOVE_BY_COUNTER = 16, // the same with one of the level's numbers
    BOT_COMMAND_WATCH_PLAYER = 17, // when the player is near enough, it changes one of the level's numbers and may remove another command
    BOT_COMMAND_SEND_MESSAGE = 18, // sends its own object a message
    BOT_COMMAND_SET_FLAG = 19, // sets or clears one of its flags
    BOT_COMMAND_SET_NUMBER = 20, // changes one of the numbers that say how it fights
    BOT_COMMAND_CHANGE_COUNTER = 21, // changes one of the level's numbers
    BOT_COMMAND_SET_CROUCHING = 22, // whether it crouches when it stands
    BOT_COMMAND_SET_ATTACK_WAYPOINT = 23, // gives it a waypoint from which it attacks, and one to each member of its squad
    BOT_COMMAND_THROW_GRENADE = 24, // throws a grenade (RS_botStartThrowGrenade)
    BOT_COMMAND_SET_COVER = 25, // gives it places for taking cover
    BOT_COMMAND_DESTROYED = 13, // it has no health left
    BOT_COMMAND_KIND_COUNT = 26,

    BOT_STATE_NONE = 26, // only until its first command starts
    BOT_WAIT = 0,
    BOT_GUARD = 1, // stays near an object, or where it is, and looks towards its target
    BOT_STAND_AT_WAYPOINT = 2, // goes to a waypoint, and stands there with its face to another one (RS_botUpdateStandAtWaypoint)
    BOT_FOLLOW_OBJECT = 3, // stays at a place next to an object (RS_botUpdateFollowObject)
    BOT_KEEP_FORMATION = 6, // keeps its place in its squad (RS_botUpdateKeepFormation)
    BOT_FACE_OBJECT = 4, // stands and turns to an object; when that starts it plays an animation (RS_botStartFaceObject)
    BOT_WANDER = 5, // looks around, then walks to places near it at random, or to what it has heard
    BOT_FOLLOW_ROUTE = 7, // walks to a waypoint, along others
    BOT_ATTACK_BEHIND_OBJECT = 13, // goes behind an object, as seen from its target, and attacks from there (RS_botUpdateAttackBehindObject)
    BOT_ATTACK_FROM_WAYPOINT = 14, // goes to attack_waypoint and attacks from there (RS_botUpdateAttackFromWaypoint)
    BOT_GO_TO_WAYPOINT = 8, // walks straight to a waypoint
    BOT_FOLLOW_PATH = 9, // walks along a path of waypoints (RS_botUpdateFollowPath)
    BOT_RUN_AWAY = 10, // runs away from its target, until its courage has come back (RS_botUpdateRunAway)
    BOT_GIVE_WAY = 11, // stands between the camera and the player, or close to that line, and gets out of the view (RS_botUpdateGiveWay)
    BOT_ATTACK = 12, // attacks its target in the usual way (RS_botUpdateAttack)
    BOT_ATTACK_CLOSE = 15, // goes to its target and hits it (RS_botUpdateAttackClose)
    BOT_FLEE = 16, // gets away from an object that it is afraid of (RS_botUpdateFlee)
    BOT_DESTROYED = 17, // the character has no health left
    BOT_THROW_GRENADE = 19,
    BOT_TAKE_COVER = 20, // goes to one of its places for that and stays there (RS_botUpdateTakeCover)
    BOT_BOARD = 18, // gets into another object that belongs to its spawner (RS_botUpdateBoarding)
    BOT_FOLLOW_PLAYER = 22, // stays at a place next to its player (RS_botUpdateFollowPlayer)
    BOT_LOOK_AROUND = 23, // turns all the way round once, then stays with its player again (RS_botUpdateCompanionLookAround)
    BOT_STAND = 24, // stands where it is, because the player has told it to (RS_botStartStand)

    // state_flags
    BOT_STATE_IGNORES_TARGETS = 1, // it does not start to attack
    BOT_STATE_CHARGES = 2, // BOT_ATTACK: it has little health left and goes straight to its target (RS_botUpdateAttack)
    BOT_STATE_IGNORES_COMMANDS = 4, // a more important command does not end it
    BOT_STATE_FACES_TARGET = 8, // it turns to its target while it walks another way (RS_botWalkHeading)
    BOT_STATE_PLAYS = 0x10, // BOT_ATTACK: it plays an animation, which moves it, and does nothing else until that is over
    BOT_STATE_IGNORES_AIMING = 0x20, // like BOT_IGNORES_AIMING, while this state lasts
    BOT_STATE_NO_COVER = 0x40, // the flag of the level for its cover does not count (RS_botCheckCover)

    // flags
    BOT_RETREATS = 1, // somebody is so near that it walks backwards (RS_botRetreatFrom); it then fires again more quickly
    BOT_IN_WAVE = 2, // it is counted as a member of its attack wave
    BOT_HAS_WAVE = 4, // it belongs to an attack wave
    BOT_CHARGES = 0x20, // when it has little health left it goes straight to its target (BOT_STATE_CHARGES)
    BOT_PLAYS_IN_ATTACK = 0x400, // it plays an animation now and then instead of going to its next place in an attack
    BOT_HAS_GRENADES = 0x10, // it throws them at a target that is not too near and not too far away
    BOT_NEVER_RUNS_AWAY = 8, // most bots have it from the start
    BOT_HIDES = 0x40, // it attacks from behind another object, if it has no squad
    BOT_NEVER_ATTACKS = 0x80, // its target does not count (RS_botUpdateAttack)
    BOT_CROUCHES = 0x100, // ends when it walks or turns (RS_botWalk)
    BOT_NEVER_CROUCHES = 0x200,
    BOT_HOLDS_FIRE = 0x800, // it does not fire at its target (RS_botFireAtTarget)
    BOT_USES_WEAPON_2 = 0x1000, // it fires the last one of its three weapons, if it has that, and not the first
    BOT_GROUND_LIKE_PLAYER = 0x2000, // the ground below it is looked for as below a player on foot (RS_playerFindGroundHeight)
    BOT_TAKES_NO_DAMAGE = 0x4000, // (RS_aiTakeHit)
    BOT_NEVER_FALLS_BACK = 0x8000, // in an attack it goes to no place that is farther from its target than where it is, if it can (RS_botUpdateAttack)
    BOT_FACES_TARGET = 0x10000, // like BOT_STATE_FACES_TARGET, but in all states
    BOT_ALWAYS_RUNS = 0x20000, // a leader, or a bot without a squad, then runs instead of walking (RS_botWalk)
    BOT_TURNS_WALKING = 0x40000, // it slows down for a sharp turn, but does not stop
    BOT_ALWAYS_CROUCHES = 0x80000,
    BOT_HAS_STOPPED = 0x100000, // it stands, and has decided whether it crouches (RS_botUpdate)
    BOT_ALWAYS_WALKS = 0x200000, // the other way round
    BOT_IS_BLOCKED = 0x400000, // something stands right in front of it; it looks for that not in every frame (RS_botThink)
    BOT_NEVER_HIDES = 0x800000, // it does not attack from behind another object (RS_botStartAttack)
    BOT_NEVER_FLEES = 0x1000000, // it is not afraid of anything (RS_botLookForGrenades)
    BOT_FIGHTS_CLOSE = 0x4000000, // it goes to its target and hits it, instead of shooting
    // The shape "collision_enemy" of a model does not stop it. Set for a bot that is not an enemy, but the script can change it.
    BOT_IGNORES_ENEMY_SHAPES = 0x2000000,
    BOT_NEVER_GIVES_WAY = 0x8000000, // it does not get out of anybody's way
    BOT_TAKES_NO_LASER_DAMAGE = 0x10000000, // from WEAPON_ID_LASER, WEAPON_ID_TURRET and WEAPON_ID_SMALL_LASER (RS_aiTakeHit)
    BOT_SHOWS_NO_HITS = 0x20000000, // it plays no animation when it is hit
    BOT_KEEPS_TURNING = 0x40000000, // it goes on turning at turn_speed (RS_botTurnToHeading)
    BOT_IGNORES_AIMING = 0x80000000, // it does not get out of the way when a player aims at it (RS_botCheckViewBlock)

    // more_flags
    BOT_CANT_RETREAT = 0x1, // there is a wall behind it (RS_botRetreatFrom)
    BOT_CANT_GIVE_WAY = 0x2, // the same in RS_botGiveWayTo
    BOT_JUMPS = 0x4, // it is in the air (RS_botJumpTo)
    BOT_IGNORES_AIMING_TOO = 0x8, // the same as BOT_IGNORES_AIMING; the companion of a player has it
    BOT_BRAKES_AT_END = 0x10, // it brakes early enough to stand at the last waypoint of its route
    BOT_IS_DEADLY = 0x20, // its first weapon does 10000 damage
    BOT_IS_HELD = 0x40, // it does not walk; set while it is out of view if it has BOT_HELD_OUT_OF_VIEW (RS_botMoveNearPlayer)
    BOT_STAYS = 0x80, // it is not moved near the player when it is out of view
    BOT_HELD_OUT_OF_VIEW = 0x100, // it gets BOT_IS_HELD while it is out of view
    BOT_STAYS_CLOSE = 0x200, // as the companion of a player it stays right next to him (RS_botUpdateFollowPlayer)
    BOT_STAYS_UP = 0x400, // it does not walk while the player is more than 5 m below it
    BOT_GROUND_BY_BOXES = 0x800, // when it looks for the ground, the boxes around the buildings count, not their models
    BOT_HUNTS_PLAYER = 0x1000, // it has no other target than the first player (RS_botTargetsChoose)
    BOT_STOPS_WHEN_BLOCKED = 0x2000, // see BOT_IS_BLOCKED
    BOT_NO_COMPANION_TARGETS = 0x4000 // it does not get the usual targets when it becomes the companion of a player
};

// What a bot does in BOT_RUN_AWAY.
enum {
    RUN_AWAY_STRAIGHT = 0, // straight to its waypoint
    RUN_AWAY_ROUTE = 1, // to that, along others
    RUN_AWAY_FROM_TARGET = 2, // just away from its target
    RUN_AWAY_STANDS = 3
};

// Whether a bot stands between the camera and the player (RS_botCheckViewBlock).
enum {
    BOT_VIEW_FREE = 0,
    BOT_VIEW_BLOCKED = 1, // it goes out of the way
    BOT_VIEW_CLOSE = 2 // it is only near that line, and waits
};

// What the companion of a player does for him.
enum {
    BOT_ORDER_NONE = 3, // it goes on with what it does
    BOT_ORDER_STAND = 4,
    BOT_ORDER_LOOK_AROUND = 5 // with any other value it stays with him
};

// The numbers of a bot that BOT_COMMAND_SET_NUMBER can change.
enum {
    BOT_NUMBER_FAR_SPEED = 0,
    BOT_NUMBER_FAR_DISTANCE = 1,
    BOT_NUMBER_VIEW_ANGLE = 2, // in degrees; see BotTargets
    BOT_NUMBER_ATTACK_DISTANCE = 3,
    BOT_NUMBER_RETREAT_DISTANCE = 4,
    BOT_NUMBER_GIVE_WAY_DISTANCE = 5,
    BOT_NUMBER_HEARING_DISTANCE = 6
};

// What BOT_COMMAND_SET_TARGETS does.
enum {
    BOT_TARGETS_REMOVE = 0,
    BOT_TARGETS_ADD = 1,
    BOT_TARGETS_REMOVE_ALL = 2
};

// Whom it is about, seen from the bot: always the other side.
enum {
    BOT_TARGET_GROUP_PLAYERS = 0, // GRP_PLAYER
    BOT_TARGET_GROUP_TROOPERS = 1, // GRP_TARGET_CLASS_..._TROOPER
    BOT_TARGET_GROUP_OFFICERS = 2,
    BOT_TARGET_GROUP_CHARACTERS = 3, // GRP_TARGET_CLASS_..._GROUND_UNIT
    BOT_TARGET_GROUP_CRAFTS = 4
};

// What BOT_COMMAND_SET_CROUCHING can say. With any other value it is left to chance.
enum {
    BOT_CROUCHES_NEVER = 0,
    BOT_CROUCHES_ALWAYS = 1
};

// The rows of a triangle: 1 object in the first one, then 3, 5,... Flocks use it, too.
struct TriangleRow {
    signed char step; // from a place in this row to the one in front of it, in the row before
    signed char first; // the places in it
    signed char last;
};

extern "C" const TriangleRow triangle_rows[6];

// Bots that one spawner has made together. The first one is the leader, the others keep their places next to him.
struct BotSquad {
    BotSquad(L3Dobject *l3d_obj, const AIbotInfo *info, AIbot *leader) NAMED(BotSquad__ctor);
    ~BotSquad(); // frees the list of its members

    L3Dobject *l3d_obj; // the level data that the leader was made from
    AIbot **members; // some may be 0
    int unk_8; // 0; nothing reads it
    float spacing; // how far they are from each other
    unsigned char size; // how many places there are in members
    unsigned char member_count; // how many are left
    unsigned char formation_size; // how many are in one row or line; BOT_FORMATION_CIRCLE: its radius in metres
};

// How far a bot has turned that looks around.
struct BotTurn {
    float start_heading;
    float heading; // of the last frame
    unsigned char is_half; // 1: it has turned by more than half a turn
};

// What makes a character or walker act on its own, instead of a path.
struct AIbot {
    AIbot(AIMOVE *move, int kind) NAMED(AIbot__ctor);
    ~AIbot();

    BotTargets targets;
    BotHitNews hit_news;
    AIMOVE *move; // the AI that it works for
    const AIbotInfo *info;
    BotCommand commands[MAX_BOT_COMMANDS]; // in order of importance; the last one is what it does when it has no other
    signed char command; // the one that it follows now
    signed char command_count; // without the last one
    unsigned char next_command_id;
    unsigned char state; // what it is doing, see BOT_...
    unsigned char state_flags; // see BOT_STATE_...; 0 when a state starts
    int flags;
    int more_flags;
    union {
        float time; // BOT_WAIT: seconds that are left; 0: it waits for ever
        struct {
            Vec3 place; // where it looks
            unsigned char is_looking; // 0: it has not heard anything yet
        } guard; // BOT_GUARD
        struct {
            unsigned char step;
        } grenade; // BOT_THROW_GRENADE
        int object; // BOT_FACE_OBJECT: a handle, or -1
        float delay; // BOT_KEEP_FORMATION: at random, at first
        struct {
            unsigned char has_route; // 1: it walks along waypoints, because something is in its way
            u16 waypoint; // the last one of those
            WaypointRoute route;
            int unk_14; // 0 if there is no object when it starts
        } follow; // BOT_FOLLOW_OBJECT
        struct {
            Vec3 place; // where it goes
            float time; // seconds until it looks for another place
            unsigned char has_route; // 1: it walks along waypoints
            unsigned char has_joined; // 1: it has its place in the attack wave, or it needs none
            unsigned char is_target_far; // far_distance or more away
            unsigned char has_played; // 1: it has just played one of its two animations for that
            u16 waypoint; // the last one of the route
            WaypointRoute route;
        } attack; // BOT_ATTACK
        struct {
            unsigned char has_stopped; // 1: it only stands from now on
        } give_way; // BOT_GIVE_WAY
        struct {
            Vec3 place; // where it gets in
            int object; // a handle, or -1
        } board; // BOT_BOARD
        struct {
            unsigned char has_route; // 1: it walks along waypoints
            unsigned char is_there;
            WaypointRoute route;
        } cover; // BOT_TAKE_COVER
        struct {
            unsigned char unk_0[0xc];
            Vec3 place; // where it goes: its place next to the player
            float unseen_time; // seconds since it has been in view, as long as it is stuck (RS_botThinkFollowPlayer)
            unsigned char has_route; // 1: it walks along waypoints
            unsigned char side; // which of the two places next to the player it has, 0 or 1
            float distances[2]; // how far away it is from each of those
            u16 waypoint; // the last one of the route
            WaypointRoute route;
        } companion; // BOT_FOLLOW_PLAYER
        struct {
            unsigned char unk_0[4];
            u16 waypoint; // where it runs, if step is RUN_AWAY_STRAIGHT or RUN_AWAY_ROUTE
            WaypointRoute route; // to that one
            Vec3 way; // where it runs in RUN_AWAY_FROM_TARGET
            Vec3 last_place; // where it was when time began
            float time; // seconds since it has looked whether it still gets on
            float distance; // from last_place, at that time
            float look_time; // seconds in which it still looks at its target and only walks
            unsigned char step; // see RUN_AWAY_...
        } run_away; // BOT_RUN_AWAY
        struct {
            float time; // seconds until it may hit again
            unsigned char step; // 0: it goes to its target, 1: it hits, 2: it hits a second time (only a sarlacc guard)
        } close_attack; // BOT_ATTACK_CLOSE
        struct {
            signed char place; // the one in the path that it goes to now
            WaypointRoute route; // to that one
        } path; // BOT_FOLLOW_PATH
        struct {
            int object; // a handle
            float distance; // it goes on until it is that far away
        } flee; // BOT_FLEE
        WaypointRoute route; // BOT_FOLLOW_ROUTE
        BotTurn turn; // BOT_LOOK_AROUND
        struct {
            Vec3 place; // where it goes
            int object; // the one that it hides behind: a handle, or -1
        } hide; // BOT_ATTACK_BEHIND_OBJECT
        struct {
            unsigned char is_walking; // 0: it looks around
            union {
                BotTurn turn;
                Vec3 place; // where it walks to
            };
            unsigned char has_route; // 1: it walks along waypoints, because something is in its way
            u16 waypoint; // the last one of those
            WaypointRoute route;
        } wander; // BOT_WANDER
        unsigned char unk_0[0x40];
    } state_data;
    float walk_speed;
    float run_speed;
    float acceleration;
    float sprint_speed;
    float retreat_distance; // it walks backwards when a player who is its target is nearer than this (RS_botRetreatFrom)
    float give_way_distance; // it goes out of the way of a player who is nearer than this and not its target (RS_botGiveWayTo)
    unsigned char view_block; // whether it hides the player from the camera: see BOT_VIEW_...
    unsigned char has_landed; // 0 while it falls or jumps; it does not walk by itself then
    unsigned char stand_frames; // counts up to 15 frames from the start on; until then it does not crouch (RS_botUpdate)
    unsigned char unk_73f;
    float fall_height; // how high it was when it started to fall; a jump does not set it
    float height; // how high above the ground it floats; 0: it walks
    Vec3 last_place; // where it was in the frame before
    Vec3 block_normal; // which way the thing faces that is right in front of it, see BOT_IS_BLOCKED
    float turn_speed; // how fast it has turned last, in radians per second
    u16 waypoint; // where it is on its route, or NO_WAYPOINT
    u16 attack_waypoint; // the one that it attacks from, or NO_WAYPOINT
    u16 reserved_waypoint; // the one that is reserved for it (RS_waypointReserve), or NO_WAYPOINT
    unsigned char unk_76a[2];
    float flee_delay; // seconds until it looks for grenades again
    float grenade_delay; // seconds until it may throw a grenade again
    float far_distance; // when its target is not nearer than this it uses far_speed; below 0: never
    float far_speed;
    float attack_distance; // how near it goes to its target
    BotSquad *squad; // or 0
    unsigned char squad_place; // where it is in members of its squad; 0: the leader
    unsigned char unk_785[0x788 - 0x785];
    float courage; // less after each hit; when there is little left it runs away
    float max_courage; // it comes back to this
    float courage_recovery; // how much comes back in a second
    unsigned char run_away_chance; // of 255: how likely it runs away then
    unsigned char may_run_away; // 1: it has not decided yet whether it runs away this time (RS_botUpdate)
    signed char player; // the player whose companion it is, or -1
    unsigned char player_order; // what he has told it last: see BOT_ORDER_...
    AttackWave *wave; // or 0
    signed char watch_command; // the BOT_COMMAND_WATCH_PLAYER that it has started, or -1
    signed char message_command; // the BOT_COMMAND_SEND_MESSAGE whose message it sends at the end of its update, or -1
    unsigned char kind; // BOT_TYPE_...
    unsigned char unk_79f;
    float wall_time; // seconds until it looks again whether it walks against something; meanwhile that is done in every frame (RS_botCollideWithWalls). Each
                     // new one gets a frame more, see next_bot_wall_time
    unsigned char has_hit_wall; // something that it can't walk through is in its way (RS_botCollideWithWalls)
    unsigned char unk_7a5[0x7a8 - 0x7a5];
    Vec3 wall_normal; // which way that faces
    float ion_turn_time; // seconds until it gets another ion_turn
    float ion_turn; // while an ion weapon has switched it off it turns to the side by this (RS_botTurnToHeading)
    unsigned char cover_flag; // of the level: it takes cover while that has the right value; 0: never
    unsigned char cover_flag_value; // the value; 0: not set
    signed char cover_list; // which one in cover_places, or -1
    unsigned char cover_place; // the one that it has reserved in there, or NO_COVER_PLACE
};

// A waypoint where a bot can take cover.
struct CoverPlace {
    u16 waypoint; // or NO_WAYPOINT
    float losses; // 1 more for each bot that has been destroyed there; they are forgotten again after a while (RS_coverForgetLosses)
};

struct CoverList {
    float recovery; // how many losses are forgotten in a second
    unsigned char max_losses; // no bot goes to a place with that many
    unsigned char count;
};

enum { NO_COVER_PLACE = 255 };

enum { MAX_COVER_LISTS = 10 };

extern "C" CoverPlace *cover_places[MAX_COVER_LISTS]; // the places of each list, the best one first
extern "C" CoverList cover_lists[MAX_COVER_LISTS];

// What the bots of one kind have in common.
struct BotKind {
    float attack_distance;
    float turn_speed; // in radians per second
    float walk_turn_speed; // how fast the way that it walks changes, in radians per second
    float walk_speed;
    float run_speed;
    float sprint_speed;
    unsigned char flags; // see BOT_KIND_...
};

enum {
    BOT_KIND_FACES_TARGET = 1, // it looks at its target from the start when it attacks
    BOT_KIND_WALKS_BACK = 4, // it need not stop first to go another way
    BOT_KIND_KEEPS_MOVING = 2, // when it has reached a place in an attack it looks for the next one at once
    BOT_KIND_FACES_TARGET_LATER = 8 // it looks at its target when it gives way, takes cover, or has changed its place in an attack
};

extern "C" BotKind bot_kinds[BOT_TYPE_COUNT]; // see AIbot::kind

struct AIMOVEcharacter : AIMOVE {
    unsigned char unk_48;
    unsigned char aims_at_target;
    float action_delay; // seconds until its action may change by itself; nothing sets it to anything but 0
    Vec3 object_place; // the object's position
    float wanted_head_yaw;
    float wanted_head_pitch;

    AIMOVEcharacter(R3Object *object) NAMED(AIMOVEcharacter__ctor);
    virtual ~AIMOVEcharacter();
    void RS_setPlace(const Vec3 &place) { object_place = place; }
    virtual void RS_aiInit(void *record, int flags, int track_count) NAMED(AIMOVEcharacter__RS_init); // AIMOVEcharacter::RS_aiInit
    virtual void RS_aiUpdate(float seconds) NAMED(AIMOVEcharacter__RS_update);
    virtual void RS_aiGetMuzzleTransform(Transform *result) NAMED(AIMOVEcharacter__RS_getMuzzleTransform);
    virtual void RS_putAtWaypoint(int waypoint, int target) NAMED(AIMOVEcharacter__RS_putAtWaypoint);
    virtual void RS_checkCrash(Transform *transform) NAMED(AIMOVEcharacter__RS_checkCrash);
    virtual NearbyEntry *RS_getNearby() NAMED(AIMOVEcharacter__RS_getNearby);
    virtual int RS_destroyObject(Message *message);
    virtual int RS_takeHit(Message *message, int *is_removed);
    virtual int RS_getRoamingFlags();
    virtual AIMOVEcharacter *RS_getCharacterMove();
    virtual OBJcharacter *RS_getCharacter();
    virtual void RS_reactToHit(Message *message, int health);
    virtual int RS_aiMoveGetCrashDamage() NAMED(AIMOVEcharacter__RS_getCrashDamage);
    virtual AstHandler *RS_aiGetAnimation() NAMED(AIMOVEcharacter__RS_getAnimation);
};

struct OBJc3POCharacter : OBJcharacter {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJc3POCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_init();
    virtual void RS_update();
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual void RS_initLowAnimation();
    virtual void RS_initHighAnimation();
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_free();
};

struct AIMOVEc3POCharacter : AIMOVEcharacter {
    AIMOVEc3POCharacter(R3Object *object) : AIMOVEcharacter(object) {}
};

struct OBJc3POCharacterAI : OBJc3POCharacter, AIMOVEc3POCharacter {
    OBJc3POCharacterAI(int type) : OBJc3POCharacter(type), AIMOVEc3POCharacter(this) {}
    static OBJc3POCharacterAI *RS_create(int type) NAMED(OBJc3POCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJc3POCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
};

struct OBJrebelPilotCharacter : OBJcharacter {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJrebelPilotCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_init();
    virtual void RS_update();
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual void RS_initLowAnimation();
    virtual void RS_initHighAnimation();
    virtual void RS_initSecondLowAnimation();
    virtual void RS_initSecondHighAnimation();
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_free();
};

struct AIMOVErebelPilotCharacter : AIMOVEcharacter {
    AIMOVErebelPilotCharacter(R3Object *object) : AIMOVEcharacter(object) {}
    virtual OBJcharacter *RS_getCharacter();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJrebelPilotCharacterAI : OBJrebelPilotCharacter, AIMOVErebelPilotCharacter {
    AIfire weapon;

    OBJrebelPilotCharacterAI(int type) : OBJrebelPilotCharacter(type), AIMOVErebelPilotCharacter(this) {}
    static OBJrebelPilotCharacterAI *RS_create(int type) NAMED(OBJrebelPilotCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJrebelPilotCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
};

struct AIimperialLanderBox : AI {
    int lander_handle; // of the ship that brings it, or -1
    const unsigned int *cargo; // four handles: what comes out of it; 0 once it is out
    float door_position; // 0: closed, 1: open
    float fall_time; // how long it has fallen, in seconds
    float door_delay; // seconds until the doors open, once it is on the ground
    int has_landed;
    int has_lost_lander; // the ship was gone before it dropped the box
    Vec3 spin_axis; // what it turns around while it falls: a random direction to the side when it is dropped
    const void *destroyed_script; // these two may be 0
    const void *drop_script;
    const L3DatstLander *lander_l3d; // the level data of that ship

    AIimperialLanderBox(R3Object *object) : AI(object) {}
    virtual void RS_aiUpdate(float seconds) NAMED(AIimperialLanderBox__RS_update);
};

struct OBJimperialLanderBoxAI : OBJimperialLanderBox, AIimperialLanderBox {
    OBJimperialLanderBoxAI(int type) : OBJimperialLanderBox(type), AIimperialLanderBox(this) {}
    // Sets it up as a part of the lander that brings it. cargo: see AIimperialLanderBox. The scripts may be 0.
    virtual void RS_initFromLander(R3Object *lander, const L3DatstLander *lander_l3d, const unsigned int *cargo,
        const void *destroyed_script, const void *drop_script, float door_delay, int health) NAMED(OBJimperialLanderBoxAI__RS_initFromLevel);
    static OBJimperialLanderBoxAI *RS_create(int type) NAMED(OBJimperialLanderBoxAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct OBJacademyRadarAI : OBJacademyRadar, AI {
    int is_alarmed; // a player is near
    float turn; // where its dish is, 0 to 1
    float turn_speed; // for each second

    OBJacademyRadarAI(int type) : OBJacademyRadar(type), AI(this) {}
    virtual void RS_update();
    static OBJacademyRadarAI *RS_create(int type) NAMED(OBJacademyRadarAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
};

struct OBJbespinBalloonEngineAI : OBJbespinBalloonEngine, AI {
    OBJbespinBalloonEngineAI(int type) : OBJbespinBalloonEngine(type), AI(this) {}
    static OBJbespinBalloonEngineAI *RS_create(int type) NAMED(OBJbespinBalloonEngineAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJbespinBalloonEngineAI__RS_load);
};

// A part of the model of the space station of Bakura that turns, in full turns.
struct StationTurningPart {
    float angle; // from 0 to 1
    float speed; // per second
    float target_speed; // speed becomes this
    float time; // in so many seconds; 0: it is that already
    float acceleration;
};

// In state of a StationBay.
enum {
    STATION_BAY_FREE = 0,
    STATION_BAY_DOCKED = 1, // the object stands in it
    STATION_BAY_OPENS = 2 // the object is about to leave
};

// Where a ship is docked at the station: it moves with a node of the station's model.
struct StationBay {
    int object_handle;
    float opening; // seconds since it began to open, for its part of the model; the ship flies away after 4
    unsigned char state; // STATION_BAY_...
};

enum { STATION_TURNING_PART_COUNT = 2, STATION_BAY_COUNT = 14 };

template <class STATION, class STATION_AI>
struct OBJbakaraSpaceStationAI : STATION, STATION_AI, SIMAhandler {
    StationTurningPart turning_parts[STATION_TURNING_PART_COUNT]; // only the first one is used
    StationBay bays[STATION_BAY_COUNT];

    OBJbakaraSpaceStationAI(int type);
    void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_pickUpObject(int target, int bay);
    virtual void RS_releaseCargo(AIMOVE *cargo);
};

typedef OBJbakaraSpaceStationAI<OBJbakaraSpaceStation, AI> BakaraSpaceStationAI;

struct AIMOVEprobeDroid : AIMOVE {
    float hover_height;
    unsigned char unk_4c[0x50 - 0x4c];

    AIMOVEprobeDroid(R3Object *object) : AIMOVE(object) {}
    virtual int RS_getRoamingFlags();
    virtual AIfire *RS_getMainWeapon();
    virtual float RS_getHoverHeight();
    virtual void RS_setHoverHeight(float height);
    virtual int RS_getBotFlags();
    virtual int RS_getBotKind();
    virtual float RS_getBotHeight();
    virtual void RS_aiUpdate(float seconds) NAMED(AIMOVEprobeDroid__RS_update);
    virtual void RS_aiInit(void *record, int flags, int track_count) NAMED(AIMOVEprobeDroid__RS_init);
};

struct OBJprobeDroidAI : OBJprobeDroid, AIMOVEprobeDroid {
    AIfire weapon;

    OBJprobeDroidAI(int type) NAMED(OBJprobeDroidAI__ctor);
    static OBJprobeDroidAI *RS_create(int type) NAMED(OBJprobeDroidAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJprobeDroidAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
};

struct OBJprobeDroidAIBot : OBJprobeDroid, AIMOVEprobeDroid {
    NearbyEntry nearby;

    OBJprobeDroidAIBot(int type) NAMED(OBJprobeDroidAIBot__ctor);
    virtual ~OBJprobeDroidAIBot();
    static OBJprobeDroidAIBot *RS_create(int type) NAMED(OBJprobeDroidAIBot__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJprobeDroidAIBot__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
    virtual NearbyEntry *RS_getNearby();
};

struct OBJdroid : R3Object {
    NearbyEntry nearby;

    OBJdroid(int type) NAMED(OBJdroid__ctor);
    virtual ~OBJdroid();
    virtual void RS_init();
    virtual void RS_free(); // releases what it has
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJdroidRUnit : OBJdroid, SIMAhandler {
    float last_speed; // in the last frame: its sound starts and stops with that
    unsigned char unk_184[0x188 - 0x184];

    OBJdroidRUnit(int type) : OBJdroid(type), SIMAhandler(this) {}
    virtual ~OBJdroidRUnit() {}
    virtual int RS_destroyed(Message *message);
    virtual void RS_setSoundOn(int is_on);
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
};

struct OBJdroidMouseBot : OBJdroid {
    float last_speed; // in the last frame: its sound starts and stops with that

    OBJdroidMouseBot(int type) : OBJdroid(type) {}
    virtual int RS_destroyed(Message *message);
    virtual void RS_setSoundOn(int is_on);
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
};

struct OBJdroidMouseBotAI : OBJdroidMouseBot, AIMOVE {
    OBJdroidMouseBotAI(int type) : OBJdroidMouseBot(type), AIMOVE(this) {}
    static OBJdroidMouseBotAI *RS_create(int type) NAMED(OBJdroidMouseBotAI__RS_create);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJdroidMouseBotAI__RS_initFromLevel);
    virtual void RS_update();
    virtual NearbyEntry *RS_getNearby();
};

struct AIMOVEdroidRUnit : AIMOVE {
    float head_turn; // how far its head is turned, seen from the way that it moves; in radians
    float wanted_head_turn; // it turns there
    float look_time; // until it looks another way, in seconds
    unsigned char unk_54[0x58 - 0x54];

    AIMOVEdroidRUnit(R3Object *object) : AIMOVE(object) {}
    virtual OBJdroidRUnit *RS_getDroid(); // the droid that this is a part of; OBJdroidRUnitAI gives it
    virtual ~AIMOVEdroidRUnit();
    virtual void RS_aiUpdate(float seconds) NAMED(AIMOVEdroidRUnit__RS_update);
    void RS_setUp(L3Dobject *l3d_obj) NAMED(AIMOVEdroidRUnit__RS_setUp); // from the level data; the droid itself as well
};

// AI_CLASS is the droid's own class, which is derived from this.
template <class AI_CLASS>
struct OBJdroidRUnitAI : OBJdroidRUnit, AIMOVEdroidRUnit {
    OBJdroidRUnitAI(int type);
    virtual ~OBJdroidRUnitAI();
};

struct OBJr5CharacterAI : OBJdroidRUnitAI<OBJr5CharacterAI> {
    OBJr5CharacterAI(int type) : OBJdroidRUnitAI<OBJr5CharacterAI>(type) {}
    virtual ~OBJr5CharacterAI() {}
    static OBJr5CharacterAI *RS_create(int type) NAMED(OBJr5CharacterAI__RS_create);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual NearbyEntry *RS_getNearby();
    virtual OBJdroidRUnit *RS_getDroid();
};

struct OBJr2D2CharacterAI : OBJdroidRUnitAI<OBJr2D2CharacterAI> {
    OBJr2D2CharacterAI(int type) : OBJdroidRUnitAI<OBJr2D2CharacterAI>(type) {}
    virtual ~OBJr2D2CharacterAI() {}
    static OBJr2D2CharacterAI *RS_create(int type) NAMED(OBJr2D2CharacterAI__RS_create);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual NearbyEntry *RS_getNearby();
    virtual OBJdroidRUnit *RS_getDroid();
};

struct WPNinterrogatorDroid : WPNbasicSingleWeapon {
    WPNCtrlLaser laser;

    WPNinterrogatorDroid() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
};

struct OBJinterrogatorDroid : OBJdroid, WPNinterrogatorDroid {
    OBJinterrogatorDroid(int type) : OBJdroid(type) {}
    virtual int RS_destroyed(Message *message);
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJinterrogatorDroidAI : OBJinterrogatorDroid, AIMOVE {
    AIfire weapon;

    OBJinterrogatorDroidAI(int type) : OBJinterrogatorDroid(type), AIMOVE(this) {}
    static OBJinterrogatorDroidAI *RS_create(int type) NAMED(OBJinterrogatorDroidAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJinterrogatorDroidAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_getBotFlags();
    virtual int RS_getBotKind();
    virtual float RS_getBotHeight();
};

struct OBJblockadeRunnerAI : OBJblockadeRunner, AIMOVE {
    int gun_handles[2]; // its OBJblockadeRunnerSlaveGuns

    OBJblockadeRunnerAI(int type) : OBJblockadeRunner(type), AIMOVE(this) {}
    void RS_initFromLevel(void *record) NAMED(OBJblockadeRunnerAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
};

struct OBJcrashedStarDestroyerAI : OBJcrashedStarDestroyer, AIMOVE {
    int damages_hit_target; // not 0: a bomb damages the target that it hits; 0: the one with the least damage. Only set to 0
    int damage_wait; // so many frames until the parts that the player destroyed earlier (SavedGame) are destroyed here, too

    OBJcrashedStarDestroyerAI(int type) : OBJcrashedStarDestroyer(type), AIMOVE(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcrashedStarDestroyerAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
};

enum { FONDOR_STATION_OBJECT_COUNT = 19, FONDOR_STATION_DOOR_COUNT = 2 };

// In beam_mode of a shield station.
enum {
    FONDOR_BEAMS_ON = 0,
    FONDOR_BEAMS_FLICKER = 1,
    FONDOR_BEAMS_OFF = 2
};

// What a script can tell a shield station (OBJfondorShieldStation::RS_userEvent), with a value.
enum {
    FONDOR_EVENT_DOOR_0 = 0, // moves one of its doors to the end (value 0) or to the start (1)
    FONDOR_EVENT_DOOR_1 = 1,
    FONDOR_EVENT_BEAMS = 2, // 0: off, 1: on, 2: flickering
    FONDOR_EVENT_PART_25 = 3, // sets part 25 of its model to the end (value 0) or to the start
    FONDOR_EVENT_SPARKS = 0x10000 // whether it has sparks (RS_fondorShieldStationSetSparks)
};

// What a cutscene sends with CUTEVENT_TYPE_fondorStation.
struct FondorStationEvent {
    unsigned int is_start; // where the doors go: 0: to the end, 1: to the start
    float seconds; // how long that takes, or 0
};

// A shield station over Fondor.
struct OBJfondorShieldStation : OBJsimple, SIMAhandler {
    int objects[FONDOR_STATION_OBJECT_COUNT]; // handles of the objects that stand on it
    float door_places[FONDOR_STATION_DOOR_COUNT]; // where each door is: 0 at the start of its way, 1 at the end
    float door_speeds[FONDOR_STATION_DOOR_COUNT]; // per second
    int beam_mode; // FONDOR_BEAMS_...
    int has_beams; // in this frame
    int sparks_handle; // its OBJfxIonSparks, or -1
    int has_sparks;

    OBJfondorShieldStation(int type) : OBJsimple(type), SIMAhandler(this) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual void RS_delete();
    virtual void RS_draw(int mode);
    virtual int RS_handleMessage(Message *message);
    void RS_updateSparks() NAMED(OBJfondorShieldStation__RS_updateSparks);
    virtual int RS_csSendEvent(const CSEventMessage *event, int *result) NAMED(OBJfondorShieldStation__RS_onCutsceneEvent);
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJfondorShieldStation__RS_load);
};

// The fire in the second Death Star.
struct OBJds2Fire : OBJsimple {
    LoadedTexture *texture; // a round mask
    float far_distance; // further away than this it is not to be seen
    float near_distance; // up to this distance the fire has its full strength
    float angle; // in radians; it turns
    int unk_178; // 0; nothing reads it
    unsigned char unk_17c[0x180 - 0x17c];

    OBJds2Fire(int type) : OBJsimple(type) {}
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

struct OBJds2FireAI : OBJds2Fire, AIMOVE {
    OBJds2FireAI(int type) : OBJds2Fire(type), AIMOVE(this) {}
    static OBJds2FireAI *RS_alloc(int priority) NAMED(OBJds2FireAI__RS_alloc);
    static int RS_load() NAMED(OBJds2FireAI__RS_load);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

extern "C" {

extern int ds2_fire_count; // how many of these fires there are
void RS_ds2FireDrawMovie(OBJds2Fire *fire); // draws the movie
}

struct OBJtechUpgradeAI : OBJtechUpgrade, AIMOVE {
    OBJtechUpgradeAI(int type) : OBJtechUpgrade(type), AIMOVE(this) {}
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    static OBJtechUpgradeAI *RS_create(int type) NAMED(OBJtechUpgradeAI__RS_create);
    virtual void RS_delete();
    virtual void RS_init(L3Dobject *l3d_obj);
};

struct AIMOVEcharacterType1 : AIMOVEcharacter {
    AIMOVEcharacterType1(R3Object *object) : AIMOVEcharacter(object) {}
    virtual OBJcharacter *RS_getType1Character();
};

struct WPNgenericTrooperLaser : OBJGndBlokeLaser {
    WPNgenericTrooperLaser(WPNbasic *weapons, int index) : OBJGndBlokeLaser(weapons, index) {}
    virtual int RS_fire();
};

struct WPNgenericTrooper : WPNbasic {
    WPNgenericTrooperLaser laser;
    WPNCtrlGrenade grenade;
    WPNCtrlStunGun stun_gun;
    int muzzle_node; // the node of the model that the laser and the stun gun shoot from

    WPNgenericTrooper() : laser(this, 0), grenade(this, 1), stun_gun(this, 2) { muzzle_node = 0; }
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNgenericTrooper__RS_init);
    // What its weapons are like; WPNgenericTrooper::RS_initWeapon gives them these. Every kind of trooper can have its own.
    virtual const LaserParams *RS_getLaserParams();
    virtual const LaserShotParams *RS_getLaserShotParams();
    virtual const float *RS_getAimLimit();
    virtual const GrenadeShotParams *RS_getGrenadeParams();
    virtual const StunGunShotParams *RS_getStunGunParams();
};

template <class WEAPONS, class CHARACTER>
struct OBJtrooperCharacter : CHARACTER, WEAPONS {
    OBJtrooperCharacter(int type);
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

typedef OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1> TrooperCharacter;

// What the computer-controlled troopers have in common. AI_CLASS is the trooper's own class, which is derived from this. BOT is a kind
// of level data. TYPE is the weapon that it gets at first, probably.
template <class AI_CLASS, class BOT, class CHARACTER, OBJcharacterWeapon::WEAPON_TYPE TYPE, class WEAPONS, class MOVE>
struct OBJtrooperCharacterAI : CHARACTER, MOVE {
    OBJtrooperCharacterAI(int type) : CHARACTER(type), MOVE(this) {}
    virtual int RS_getBotKind();
};

template <class CHARACTER>
struct OBJniktoCharacter : CHARACTER {
    OBJniktoCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
};

template <class BOT, class CHARACTER>
struct OBJniktoCharacterAI
    : OBJtrooperCharacterAI<OBJniktoCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJniktoCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJniktoCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    static OBJniktoCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJstormCommandoCharacter : CHARACTER {
    OBJstormCommandoCharacter(int type) : CHARACTER(type) {}
    virtual int RS_getPicture();
    virtual void RS_init();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
};

template <class BOT, class CHARACTER>
struct OBJstormCommandoCharacterAI
    : OBJtrooperCharacterAI<OBJstormCommandoCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJstormCommandoCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJstormCommandoCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    virtual int RS_getBotFlags();
    static OBJstormCommandoCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJtuskenRaiderCharacter : CHARACTER {
    OBJtuskenRaiderCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
};

template <class BOT, class CHARACTER>
struct OBJtuskenRaiderCharacterAI
    : OBJtrooperCharacterAI<OBJtuskenRaiderCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJtuskenRaiderCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJtuskenRaiderCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    static OBJtuskenRaiderCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
    virtual int RS_getBotKind();
};

template <class CHARACTER>
struct OBJtychoCharacter : CHARACTER {
    OBJtychoCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

template <class BOT, class CHARACTER>
struct OBJtychoCharacterAI
    : OBJtrooperCharacterAI<OBJtychoCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJtychoCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJtychoCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    static OBJtychoCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJdodonnaCharacter : CHARACTER {
    OBJdodonnaCharacter(int type) : CHARACTER(type) {}
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

template <class BOT, class CHARACTER>
struct OBJdodonnaCharacterAI
    : OBJtrooperCharacterAI<OBJdodonnaCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJdodonnaCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJdodonnaCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    static OBJdodonnaCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJbobaFettCharacter : CHARACTER {
    OBJbobaFettCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

template <class BOT, class CHARACTER>
struct OBJbobaFettCharacterAI
    : OBJtrooperCharacterAI<OBJbobaFettCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJbobaFettCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJbobaFettCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    static OBJbobaFettCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJqueequayCharacter : CHARACTER, protected R3instCallback {
    CLOTHmanager *cloth; // or 0

    OBJqueequayCharacter(int type) : CHARACTER(type) {}
    R3instCallback &RS_getCallback() { return *this; }
    virtual void RS_makeCloth(); // makes the cloth
    virtual void RS_resetCloth(); // CLOTHmanager::RS_reset for the cloth
    virtual void RS_freeCloth(); // removes the cloth
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_onModelChanged();
    virtual void RS_update();
    CLOTHmanager *RS_getCloth();
    CLOTHmanager *RS_getClothConst();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
};

template <class BOT, class CHARACTER>
struct OBJqueequayCharacterAI
    : OBJtrooperCharacterAI<OBJqueequayCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJqueequayCharacterAI(int type);
    void RS_initFromLevel(void *record);
    static OBJqueequayCharacterAI *RS_create(int type);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJstormTrooperCharacter : CHARACTER {
    OBJstormTrooperCharacter(int type) : CHARACTER(type) {}
    virtual int RS_getPicture();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
    virtual void RS_init();
};

template <class BOT, class CHARACTER>
struct OBJstormTrooperCharacterAI
    : OBJtrooperCharacterAI<OBJstormTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    AIfire weapon;

    OBJstormTrooperCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJstormTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    virtual AIfire *RS_getMainWeapon();
    static OBJstormTrooperCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

// What an OBJstormTrooperPadCharacterAI fights with.
enum { TROOPER_PAD_ANY = 0, TROOPER_PAD_STUN_GUN = 1, TROOPER_PAD_GRENADES = 2 };

template <class CHARACTER>
struct OBJstormTrooperPadCharacter : CHARACTER {
    OBJstormTrooperPadCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
};

template <class BOT, class CHARACTER>
struct OBJstormTrooperPadCharacterAI
    : OBJtrooperCharacterAI<OBJstormTrooperPadCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_13,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    // TROOPER_PAD_..., from the level data or at random. The stun gun is WEAPON_TYPE_STUN_RIFLE; with grenades his bot starts with other flags
    // (RS_getBotFlags).
    unsigned char armament;
    AIfire weapon;

    OBJstormTrooperPadCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJstormTrooperPadCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_13,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    virtual int RS_getBotFlags();
    virtual AIfire *RS_getMainWeapon();
    virtual int RS_getGrip();
    void RS_initWithArmament(L3Dobject *l3d_obj);
    virtual void RS_init();
    static OBJstormTrooperPadCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJscoutTrooperCharacter : CHARACTER {
    OBJscoutTrooperCharacter(int type) : CHARACTER(type) {}
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
    virtual void RS_init();
};

template <class BOT, class CHARACTER>
struct OBJscoutTrooperCharacterAI
    : OBJtrooperCharacterAI<OBJscoutTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    AIfire weapon;

    OBJscoutTrooperCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJscoutTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    virtual AIfire *RS_getMainWeapon();
    static OBJscoutTrooperCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJrebelAssaultTrooperCharacter : CHARACTER {
    OBJrebelAssaultTrooperCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
};

template <class BOT, class CHARACTER>
struct OBJrebelAssaultTrooperCharacterAI
    : OBJtrooperCharacterAI<OBJrebelAssaultTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    AIfire weapon;

    OBJrebelAssaultTrooperCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJrebelAssaultTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    virtual AIfire *RS_getMainWeapon();
    static OBJrebelAssaultTrooperCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJrebelHothTrooperCharacter : CHARACTER {
    OBJrebelHothTrooperCharacter(int type) : CHARACTER(type) {}
    virtual int RS_getPicture();
};

template <class BOT, class CHARACTER>
struct OBJrebelHothTrooperCharacterAI
    : OBJtrooperCharacterAI<OBJrebelHothTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    AIfire weapon;

    OBJrebelHothTrooperCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJrebelHothTrooperCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    virtual AIfire *RS_getMainWeapon();
    static OBJrebelHothTrooperCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

template <class CHARACTER>
struct OBJimperialScientistCharacter : CHARACTER {
    OBJimperialScientistCharacter(int type) : CHARACTER(type) {}
    virtual void RS_init();
    virtual int RS_getGrip();
};

template <class BOT, class CHARACTER>
struct OBJimperialScientistCharacterAI
    : OBJtrooperCharacterAI<OBJimperialScientistCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                 WPNgenericTrooper, AIMOVEcharacterType1> {
    OBJimperialScientistCharacterAI(int type)
        : OBJtrooperCharacterAI<OBJimperialScientistCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                                     WPNgenericTrooper, AIMOVEcharacterType1>(type)
    {
    }

    static OBJimperialScientistCharacterAI *RS_create(int type);
    void RS_initFromLevel(void *record);
    virtual void RS_delete();
    virtual const char *RS_getModelName();
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual AstHandler *RS_aiGetAnimation();
    virtual AI *RS_getAi();
    virtual const char *RS_getLevelModelName();
};

struct L3D_ai_NiktoBot;
struct L3D_ai_StormCommandoBot;
struct L3D_ai_TuskenRaiderBot;
struct L3D_ai_TychoBot;
struct L3D_ai_DodonnaBot;
struct L3D_ai_BobaFettBot;
struct L3D_ai_QueequayBot;
struct L3D_ai_ImperialStormTrooperBot;
struct L3D_ai_ImperialStormTrooperPadBot;
struct L3D_ai_ImperialScoutTrooperBot;
struct L3D_ai_RebelAssaultTrooperBot;
struct L3D_ai_RebelSnowTrooperBot;
struct L3D_ai_ImpScientistBot;
typedef OBJniktoCharacterAI<L3D_ai_NiktoBot, OBJniktoCharacter<TrooperCharacter> > NiktoCharacterAI;
typedef OBJstormCommandoCharacterAI<L3D_ai_StormCommandoBot, OBJstormCommandoCharacter<TrooperCharacter> > StormCommandoCharacterAI;
typedef OBJstormCommandoCharacter<TrooperCharacter> StormCommandoCharacter;
typedef OBJstormTrooperCharacter<TrooperCharacter> StormTrooperCharacter;
typedef OBJtuskenRaiderCharacterAI<L3D_ai_TuskenRaiderBot, OBJtuskenRaiderCharacter<TrooperCharacter> > TuskenRaiderCharacterAI;
typedef OBJtychoCharacterAI<L3D_ai_TychoBot, OBJtychoCharacter<TrooperCharacter> > TychoCharacterAI;
typedef OBJdodonnaCharacterAI<L3D_ai_DodonnaBot, OBJdodonnaCharacter<TrooperCharacter> > DodonnaCharacterAI;
typedef OBJbobaFettCharacterAI<L3D_ai_BobaFettBot, OBJbobaFettCharacter<TrooperCharacter> > BobaFettCharacterAI;
typedef OBJqueequayCharacterAI<L3D_ai_QueequayBot, OBJqueequayCharacter<TrooperCharacter> > QueequayCharacterAI;
typedef OBJstormTrooperCharacterAI<L3D_ai_ImperialStormTrooperBot, OBJstormTrooperCharacter<TrooperCharacter> > StormTrooperCharacterAI;
typedef OBJstormTrooperPadCharacterAI<L3D_ai_ImperialStormTrooperPadBot, OBJstormTrooperPadCharacter<TrooperCharacter> > StormTrooperPadCharacterAI;
typedef OBJscoutTrooperCharacterAI<L3D_ai_ImperialScoutTrooperBot, OBJscoutTrooperCharacter<TrooperCharacter> > ScoutTrooperCharacterAI;
typedef OBJrebelAssaultTrooperCharacterAI<L3D_ai_RebelAssaultTrooperBot, OBJrebelAssaultTrooperCharacter<TrooperCharacter> > RebelAssaultTrooperCharacterAI;
typedef OBJrebelHothTrooperCharacterAI<L3D_ai_RebelSnowTrooperBot, OBJrebelHothTrooperCharacter<TrooperCharacter> > RebelHothTrooperCharacterAI;
typedef OBJimperialScientistCharacterAI<L3D_ai_ImpScientistBot, OBJimperialScientistCharacter<OBJcharacterType1> > ImperialScientistCharacterAI;

struct OBJimperialOfficerBlackCharacter : OBJcharacterType1, WPNgenericTrooper {
    OBJimperialOfficerBlackCharacter(int type) NAMED(OBJimperialOfficerBlackCharacter__ctor);
    virtual void RS_init();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
};

struct OBJimperialOfficerTanCharacter : OBJcharacterType1, WPNgenericTrooper {
    OBJimperialOfficerTanCharacter(int type) NAMED(OBJimperialOfficerTanCharacter__ctor);
    virtual void RS_init();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
};

struct OBJimperialOfficerSecurityCharacter : OBJcharacterType1, WPNgenericTrooper {
    OBJimperialOfficerSecurityCharacter(int type) NAMED(OBJimperialOfficerSecurityCharacter__ctor);
    virtual void RS_init();
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJrebelSecurityTrooperCharacter : OBJcharacterType1, WPNgenericTrooper {
    OBJrebelSecurityTrooperCharacter(int type) NAMED(OBJrebelSecurityTrooperCharacter__ctor);
    virtual void RS_init();
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJimperialOfficerBlackCharacterAI : OBJimperialOfficerBlackCharacter, AIMOVEcharacterType1 {
    AIfire weapon;

    OBJimperialOfficerBlackCharacterAI(int type) : OBJimperialOfficerBlackCharacter(type), AIMOVEcharacterType1(this) {}
    void RS_initFromLevel(void *record) NAMED(OBJimperialOfficerBlackCharacterAI__RS_initFromLevel);
    static OBJimperialOfficerBlackCharacterAI *RS_create(int type) NAMED(OBJimperialOfficerBlackCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
    virtual AIfire *RS_getMainWeapon();
    virtual int RS_getBotFlags();
};

struct OBJimperialOfficerTanCharacterAI : OBJimperialOfficerTanCharacter, AIMOVEcharacterType1 {
    AIfire weapon;

    OBJimperialOfficerTanCharacterAI(int type) : OBJimperialOfficerTanCharacter(type), AIMOVEcharacterType1(this) {}
    static OBJimperialOfficerTanCharacterAI *RS_create(int type) NAMED(OBJimperialOfficerTanCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
    virtual AIfire *RS_getMainWeapon();
    virtual int RS_getBotFlags();
    void RS_initFromLevel(void *record) NAMED(OBJimperialOfficerTanCharacterAI__RS_initFromLevel);
};

struct OBJimperialOfficerSecurityCharacterAI : OBJimperialOfficerSecurityCharacter, AIMOVEcharacterType1 {
    AIfire weapon;

    OBJimperialOfficerSecurityCharacterAI(int type) : OBJimperialOfficerSecurityCharacter(type), AIMOVEcharacterType1(this) {}
    static OBJimperialOfficerSecurityCharacterAI *RS_create(int type) NAMED(OBJimperialOfficerSecurityCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
    virtual AIfire *RS_getMainWeapon();
    virtual int RS_getBotFlags();
    void RS_initFromLevel(void *record) NAMED(OBJimperialOfficerSecurityCharacterAI__RS_initFromLevel);
};

struct AIMOVErebelSecurityTrooperCharacter : AIMOVEcharacter {
    AIMOVErebelSecurityTrooperCharacter(R3Object *object) : AIMOVEcharacter(object) {}
    virtual OBJcharacter *RS_getCharacter();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJrebelSecurityTrooperCharacterAI : OBJrebelSecurityTrooperCharacter, AIMOVErebelSecurityTrooperCharacter {
    AIfire weapon;

    OBJrebelSecurityTrooperCharacterAI(int type) : OBJrebelSecurityTrooperCharacter(type), AIMOVErebelSecurityTrooperCharacter(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJrebelSecurityTrooperCharacterAI__RS_initFromLevel);
    static OBJrebelSecurityTrooperCharacterAI *RS_create(int type) NAMED(OBJrebelSecurityTrooperCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
};

template <class CHARACTER>
struct OBJcharacterEwokSuperset : CHARACTER {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJcharacterEwokSuperset(int type);
    virtual ~OBJcharacterEwokSuperset();
    virtual const char *RS_getOwnModelName();
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getDeathAnimation(Message *message);
    virtual int RS_getUsualDeathAnimation();
    virtual const char *const *RS_getAnimationNames();
    virtual int RS_getAnimationKind();
    virtual void RS_init();
    virtual void RS_update();
};

struct OBJewokCharacter : OBJcharacterEwokSuperset<OBJcharacter> {
    OBJewokCharacter(int type) : OBJcharacterEwokSuperset<OBJcharacter>(type) {}
    virtual ~OBJewokCharacter() {}
    virtual int RS_getPicture();
};

struct OBJjawaCharacter : OBJcharacterEwokSuperset<OBJcharacter> {
    OBJjawaCharacter(int type) : OBJcharacterEwokSuperset<OBJcharacter>(type) {}
    virtual ~OBJjawaCharacter() {}
};

struct OBJugnaughtCharacter : OBJcharacterEwokSuperset<OBJcharacter> {
    OBJugnaughtCharacter(int type) : OBJcharacterEwokSuperset<OBJcharacter>(type) {}
    virtual ~OBJugnaughtCharacter() {}
};

// AI_CLASS is the character's own class, which is derived from this.
template <class AI_CLASS, class CHARACTER, class MOVE>
struct OBJcharacterEwokSupersetAI : CHARACTER, MOVE {
    OBJcharacterEwokSupersetAI(int type);
    virtual ~OBJcharacterEwokSupersetAI();
};

struct OBJewokCharacterAI : OBJcharacterEwokSupersetAI<OBJewokCharacterAI, OBJewokCharacter, AIMOVEcharacter> {
    OBJewokCharacterAI(int type) : OBJcharacterEwokSupersetAI<OBJewokCharacterAI, OBJewokCharacter, AIMOVEcharacter>(type) {}
    virtual ~OBJewokCharacterAI() {}
    void RS_initFromLevel(void *record) NAMED(OBJewokCharacterAI__RS_initFromLevel);
    static OBJewokCharacterAI *RS_create(int type) NAMED(OBJewokCharacterAI__RS_create);
    virtual void RS_delete();
    virtual const char *RS_getOwnModelName();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual OBJcharacter *RS_getCharacter();
    virtual int RS_getBotKind();
    virtual const char *RS_getModelName();
};

struct OBJjawaCharacterAI : OBJcharacterEwokSupersetAI<OBJjawaCharacterAI, OBJjawaCharacter, AIMOVEcharacter> {
    OBJjawaCharacterAI(int type) : OBJcharacterEwokSupersetAI<OBJjawaCharacterAI, OBJjawaCharacter, AIMOVEcharacter>(type) {}
    virtual ~OBJjawaCharacterAI() {}
    static OBJjawaCharacterAI *RS_create(int type) NAMED(OBJjawaCharacterAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJjawaCharacterAI__RS_initFromLevel);
    virtual void RS_delete();
    virtual const char *RS_getOwnModelName();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual OBJcharacter *RS_getCharacter();
    virtual int RS_getBotKind();
    virtual const char *RS_getModelName();
};

struct OBJugnaughtCharacterAI : OBJcharacterEwokSupersetAI<OBJugnaughtCharacterAI, OBJugnaughtCharacter, AIMOVEcharacter> {
    OBJugnaughtCharacterAI(int type) : OBJcharacterEwokSupersetAI<OBJugnaughtCharacterAI, OBJugnaughtCharacter, AIMOVEcharacter>(type) {}
    virtual ~OBJugnaughtCharacterAI() {}
    static OBJugnaughtCharacterAI *RS_create(int type) NAMED(OBJugnaughtCharacterAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJugnaughtCharacterAI__RS_initFromLevel);
    virtual void RS_delete();
    virtual const char *RS_getOwnModelName();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual OBJcharacter *RS_getCharacter();
    virtual int RS_getBotKind();
    virtual const char *RS_getModelName();
};

struct OBJchewbaccaCharacter : OBJcharacter {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJchewbaccaCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_init();
    virtual void RS_update();
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getDeathAnimation(Message *message);
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_free();
};

struct OBJchewbaccaCuffsCharacter : OBJchewbaccaCharacter {
    OBJchewbaccaCuffsCharacter(int type) : OBJchewbaccaCharacter(type) {}
    virtual const char *const *RS_getAnimationNames();
};

struct OBJchewbaccaC3POCharacter : OBJchewbaccaCharacter {
    OBJchewbaccaC3POCharacter(int type) : OBJchewbaccaCharacter(type) {}
    virtual const char *const *RS_getAnimationNames();
};

// AI_CLASS is the character's own class, which is derived from this.
template <class AI_CLASS, class CHARACTER>
struct OBJchewbaccaCharacterAITemplate : CHARACTER, AIMOVEcharacter {
    OBJchewbaccaCharacterAITemplate(int type);
    virtual ~OBJchewbaccaCharacterAITemplate();
};

struct OBJchewbaccaCharacterAI : OBJchewbaccaCharacterAITemplate<OBJchewbaccaCharacterAI, OBJchewbaccaCharacter> {
    OBJchewbaccaCharacterAI(int type) : OBJchewbaccaCharacterAITemplate<OBJchewbaccaCharacterAI, OBJchewbaccaCharacter>(type) {}
    virtual ~OBJchewbaccaCharacterAI() {}
    static OBJchewbaccaCharacterAI *RS_create(int type) NAMED(OBJchewbaccaCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJchewbaccaCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    AIMOVE *RS_getAi();
};

struct OBJchewbaccaCuffsCharacterAI : OBJchewbaccaCharacterAITemplate<OBJchewbaccaCuffsCharacterAI, OBJchewbaccaCuffsCharacter> {
    OBJchewbaccaCuffsCharacterAI(int type) : OBJchewbaccaCharacterAITemplate<OBJchewbaccaCuffsCharacterAI, OBJchewbaccaCuffsCharacter>(type) {}
    virtual ~OBJchewbaccaCuffsCharacterAI() {}
    static OBJchewbaccaCuffsCharacterAI *RS_create(int type) NAMED(OBJchewbaccaCuffsCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJchewbaccaCuffsCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    AIMOVE *RS_getAi();
};

struct OBJchewbaccaC3POCharacterAI : OBJchewbaccaCharacterAITemplate<OBJchewbaccaC3POCharacterAI, OBJchewbaccaC3POCharacter> {
    OBJchewbaccaC3POCharacterAI(int type) : OBJchewbaccaCharacterAITemplate<OBJchewbaccaC3POCharacterAI, OBJchewbaccaC3POCharacter>(type) {}
    virtual ~OBJchewbaccaC3POCharacterAI() {}
    static OBJchewbaccaC3POCharacterAI *RS_create(int type) NAMED(OBJchewbaccaC3POCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJchewbaccaC3POCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    AIMOVE *RS_getAi();
};

// The numbers of two of a battle droid's animations.
enum { DROID_ANIMATION_DEATH_1 = 7, DROID_ANIMATION_DEATH_2 = 8 };

struct OBJbattleDroidCharacter : OBJcharacter, WPNgenericTrooper {
    short death_animation; // or -1: another effect
    short is_death_chosen; // -1 until then
    float model_distance_factor; // from 0 to 1: gets higher while character_flags has CHARACTER_FLAG_DEATH_OVER, else it falls five times as fast
    unsigned char unk_3ac[0x3b0 - 0x3ac];

    OBJbattleDroidCharacter(int type) NAMED(OBJbattleDroidCharacter__ctor);
    virtual void RS_init();
    virtual int RS_getPicture();
    virtual int RS_getAnimationKind();
    virtual float RS_getModelDistanceFactor();
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_getMuzzleTransform(Transform *result);
    virtual void RS_free();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJbattleDroidCharacterAI : OBJbattleDroidCharacter, AIMOVEcharacter {
    OBJbattleDroidCharacterAI(int type) : OBJbattleDroidCharacter(type), AIMOVEcharacter(this) {}
    virtual void RS_update();
    static OBJbattleDroidCharacterAI *RS_create(int type) NAMED(OBJbattleDroidCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJbattleDroidCharacterAI__RS_initFromLevel);
    virtual int RS_getBotFlags();
    virtual int RS_getStandAnimation();
    virtual int RS_getReadyAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getUsualDeathAnimation();
    virtual int RS_getTurnLeftAnimation();
    virtual int RS_getTurnRightAnimation();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
    AIMOVE *RS_getAi();
    virtual int RS_getDeathAnimation(Message *message);
};

struct OBJdarthVadarCharacter : OBJcharacter {
    CLOTHmanager *cape; // or 0

    OBJdarthVadarCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_setSoundOn(int is_on);
    virtual void RS_initModel(); // gives him his model and animations
    virtual void RS_createCape(); // makes his cape
    virtual void RS_resetCape(); // lets it hang as it does at first
    virtual void RS_freeCape(); // deletes it
    virtual void RS_init();
    virtual void RS_update() NAMED(OBJdarthVadarCharacter__RS_update); // for one frame
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    CLOTHmanager *RS_getCape();
    CLOTHmanager *RS_getCapeConst();
    virtual void RS_free() NAMED(OBJdarthVadarCharacter__RS_free);
};

struct OBJdarthVadarCharacterAI : OBJdarthVadarCharacter, AIMOVEcharacter {
    OBJdarthVadarCharacterAI(int type) : OBJdarthVadarCharacter(type), AIMOVEcharacter(this) {}
    static OBJdarthVadarCharacterAI *RS_create(int type) NAMED(OBJdarthVadarCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJdarthVadarCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_getBotFlags();
    virtual int RS_handleMessage(Message *message);
    virtual const char *const *RS_getAnimationNames();
    AIMOVE *RS_getAi();
};

struct OBJyodaCharacter : OBJcharacter, protected R3instCallback {
    OBJyodaCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_delete();
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getFaceObjectAnimation();
    virtual float RS_getLeastWalkSpeed();
    virtual void RS_onModelChanged();
};

struct OBJyodaCharacterAI : OBJyodaCharacter, AIMOVEcharacter {
    OBJyodaCharacterAI(int type) : OBJyodaCharacter(type), AIMOVEcharacter(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJyodaCharacterAI__RS_initFromLevel);
    static OBJyodaCharacterAI *RS_create(int type) NAMED(OBJyodaCharacterAI__RS_create);
    virtual void RS_update();
    virtual int RS_getBotKind();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_userEvent(unsigned int event, int number, float value);
};

extern "C" const int maw_gun_sphere_muzzles[4]; // the muzzles of the sphere's laser
extern "C" const int maw_gun_tower_muzzles[4]; // and of the tower's

struct WPNmawGunSphere : OBJTurretWeapons {
    WPNmawGunSphere() : OBJTurretWeapons(4, maw_gun_sphere_muzzles, 0, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNmawGunSphere__RS_init);
};

struct OBJmawGunSphere : OBJturret, WPNmawGunSphere {
    OBJmawGunSphere(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJmawGunSphereAI : OBJmawGunSphere, AIturret {
    OBJmawGunSphereAI(int type) NAMED(OBJmawGunSphereAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJmawGunSphereAI__RS_initFromLevel);
    virtual void RS_update();
};

struct WPNmawGunTower : OBJTurretWeapons {
    WPNmawGunTower() : OBJTurretWeapons(4, maw_gun_tower_muzzles, 0, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNmawGunTower__RS_init);
};

struct OBJmawGunTower : OBJturret, WPNmawGunTower {
    OBJmawGunTower(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_setDestroyedModel(const char *model_name);
};

struct OBJmawGunTowerAI : OBJmawGunTower, AIturret {
    OBJmawGunTowerAI(int type) NAMED(OBJmawGunTowerAI__ctor);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJmawGunTowerAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJblockadeRunnerSlaveGun : OBJturret, AIturret, OBJblockadeRunnerSlaveGunWeapons {
    int runner; // the handle of its blockade runner
    int gun; // which of the two

    OBJblockadeRunnerSlaveGun(int type, int gun) : OBJturret(type), AIturret(this), OBJblockadeRunnerSlaveGunWeapons(gun)
    {
        this->gun = gun;
    }

    static OBJblockadeRunnerSlaveGun *RS_create(int type, int gun) NAMED(OBJblockadeRunnerSlaveGun__RS_create);
    virtual void RS_delete();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" void RS_blockadeRunnerGunInit(OBJblockadeRunnerSlaveGun *turret, void *record, OBJblockadeRunner *runner);

// One of the two turrets of an OBJacademyAABuildingAI. It has no model of its own: model_handle is the building's.
struct OBJacademyAABuildingTurrets : OBJturret, AIturret, WPNacademyAABuildingTurrets {
    int building_handle;
    int turret; // which of the two

    OBJacademyAABuildingTurrets(int type, int turret) : OBJturret(type), AIturret(this), WPNacademyAABuildingTurrets(turret)
    {
        this->turret = turret;
    }

    static OBJacademyAABuildingTurrets *RS_create(int type, int gun) NAMED(OBJacademyAABuildingTurrets__RS_create); // makes one of the two turrets of a building
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    void RS_initFromLevel(L3Dobject *l3d_obj, OBJacademyAABuildingAI *building) NAMED(OBJacademyAABuildingTurrets__RS_initFromLevel);
};

struct OBJbanthaCharacter : OBJcharacter {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJbanthaCharacter(int type) : OBJcharacter(type) {}
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getDeathAnimation(Message *message);
};

struct OBJbanthaCharacterAI : OBJbanthaCharacter, AIMOVEcharacter {
    OBJbanthaCharacterAI(int type) : OBJbanthaCharacter(type), AIMOVEcharacter(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJbanthaCharacterAI__RS_initFromLevel);
    static OBJbanthaCharacterAI *RS_create(int type) NAMED(OBJbanthaCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual OBJcharacter *RS_getCharacter();
    virtual int RS_getBotKind();
    virtual int RS_destroyed(Message *message);
    virtual AstHandler *RS_aiGetAnimation() NAMED(OBJbanthaCharacterAI__RS_getAnimation);
    virtual void RS_setSoundOn(int is_on) NAMED(OBJbanthaCharacterAI__RS_setSoundOn);
};

struct OBJgamorreanGuardCharacter : OBJcharacter {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJgamorreanGuardCharacter(int type) : OBJcharacter(type) {}
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getMeleeAnimation();
    virtual int RS_getSecondMeleeAnimation();
    virtual int RS_getDeathAnimation(Message *message);
    virtual int RS_getTurnLeftAnimation();
    virtual int RS_getTurnRightAnimation();
    virtual int RS_destroyed(Message *message);
};

struct OBJgamorreanGuardCharacterAI : OBJgamorreanGuardCharacter, AIMOVEcharacter {
    OBJgamorreanGuardCharacterAI(int type) : OBJgamorreanGuardCharacter(type), AIMOVEcharacter(this) {}
    static OBJgamorreanGuardCharacterAI *RS_create(int type) NAMED(OBJgamorreanGuardCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJgamorreanGuardCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual OBJcharacter *RS_getCharacter();
    virtual int RS_getBotKind();
    virtual int RS_getBotFlags();
    virtual int RS_getCloseDamage();
    virtual AstHandler *RS_aiGetAnimation() NAMED(OBJgamorreanGuardCharacterAI__RS_getAnimation);
};

struct OBJdagobahSpiderCharacter : OBJcharacter {
    unsigned char unk_24c[0x250 - 0x24c];

    OBJdagobahSpiderCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_showHit(Message *message);
};

struct OBJdagobahSpiderCharacterAI : OBJdagobahSpiderCharacter, AIMOVEcharacter {
    float last_speed; // in the last frame: its sound starts and stops with that
    unsigned char unk_2bc[0x2c0 - 0x2bc];

    OBJdagobahSpiderCharacterAI(int type) : OBJdagobahSpiderCharacter(type), AIMOVEcharacter(this) {}
    virtual void RS_setSoundOn(int is_on);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJdagobahSpiderCharacterAI__RS_initFromLevel);
    static OBJdagobahSpiderCharacterAI *RS_create(int type) NAMED(OBJdagobahSpiderCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getMeleeAnimation();
    virtual int RS_getSecondMeleeAnimation();
    virtual int RS_getDeathAnimation(Message *message);
    virtual int RS_handleMessage(Message *message);
    virtual OBJcharacter *RS_getCharacter();
    virtual int RS_getBotKind();
    virtual int RS_getBotFlags();
    virtual int RS_getCloseDamage();
    virtual AstHandler *RS_aiGetAnimation() NAMED(OBJdagobahSpiderCharacterAI__RS_getAnimation);
};

struct AstHandlerBloke : AstHandler {
    AstHandlerBloke(R3Object *object) : AstHandler(object) {}
};

struct WPNblokeLaser : WPNCtrlLaser {
    const Vec3 *muzzle_offset; // if it is not 0, the shot starts at this place, as seen from the bloke; else at its position

    WPNblokeLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) { muzzle_offset = 0; }
    virtual int RS_getMuzzle(MuzzlePlace *place);
};

struct WPNbloke : WPNbasicSingleWeapon {
    WPNblokeLaser laser;

    WPNbloke() : laser(this, 0) {}
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNbloke__RS_init);
    virtual const Vec3 *RS_getMuzzleOffset();
};

// What kind of bloke it is.
enum {
    BLOKE_REBEL_PILOT = 0,
    BLOKE_STORMTROOPER = 1,
    BLOKE_REBEL_ASSAULT_TROOPER = 2,
    BLOKE_IMPERIAL_SNOW_TROOPER = 3,
    BLOKE_REBEL_SNOW_TROOPER = 4,
    BLOKE_TIE_PILOT = 5,
    BLOKE_WOMP_RAT = 7
};

struct OBJbloke : R3Object, AstHandlerBloke, WPNbloke {
    unsigned char kind; // see BLOKE_STORMTROOPER
    unsigned char state; // see BLOKE_MOVES
    unsigned char next_state; // the one that was asked for during state_wait, or BLOKE_NO_STATE; OBJbloke::RS_update tries it once, one frame later
    Vec3 step_place; // where it left its last footprint
    float state_wait; // seconds until its state may change again
    float state_time; // how long it has been in BLOKE_STATE_1
    float frame; // of its animation, or which of the flat pictures

    OBJbloke(int type) : R3Object(type), AstHandlerBloke(this) {}
    virtual void RS_init();
    virtual const char *RS_getModelName();
    virtual void RS_update() NAMED(OBJbloke__RS_update);
    virtual void RS_draw(int mode);
    virtual void RS_delete();
    virtual int RS_destroyed(Message *message);
    virtual int RS_calcSphere(Sphere *result);
    virtual const Sphere *RS_getSphere();
    virtual int RS_calcBox(Transform *result);
};

// OBJbloke::state.
enum {
    BLOKE_MOVES = 0, // it walks, or stands if its speed is 0
    BLOKE_STATE_1 = 1, // its animation stops until the time in bloke_state_times is over, then it moves again; nothing starts it
    BLOKE_NO_STATE = 2 // in next_state: no other state was asked for
};

// The flat pictures of the small figures for one of their animations: they stand far away in place of the models.
struct BlokePicture {
    float width; // of one picture, as a part of the texture
    unsigned char texture; // which of the two of its kind
    unsigned char column; // the first of its pictures: FigurePicture::column
    unsigned char is_animated; // there are 16 pictures
    unsigned char unk_7;
};

struct BlokeStateTime {
    float time; // how long BLOKE_STATE_1 lasts, by kind; nothing starts that state
    float unk_4;
};

extern "C" {

extern const BlokePicture bloke_pictures[3]; // by AstHandler::current_animation
extern BlokeStateTime bloke_state_times[];
void RS_blokeSetState(OBJbloke *bloke, int state); // sets its state; during state_wait only next_state
void RS_blokeStand(AstHandler &animation); // it stands
void RS_blokeWalk(AstHandler &animation, float speed); // it walks

}

struct OBJHanLaser : WPNCtrlLaser {
    int fire_mode;
    int muzzle_handle; // the object whose muzzle it uses, or -1
    int next_muzzle;

    OBJHanLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    void RS_setMuzzleHandle(int handle)
    {
        muzzle_handle = handle;
        next_muzzle = 0;
    }
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJHanWeapons : WPNbasic {
    OBJHanLaser laser;

    OBJHanWeapons() : laser(this, 0) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJHanWeapons__RS_init);
    void RS_setMuzzleObject(int handle) NAMED(OBJHanWeapons__RS_setMuzzleObject); // another object holds his blaster from now on, or -1
};

template <class CHARACTER, class WEAPONS>
struct OBJhanCharacterIK : CHARACTER, WEAPONS {
    OBJhanCharacterIK(int type) : CHARACTER(type) {}
    virtual const char *const *RS_getAiAnimationNames(); // the names of its animations when the computer controls it
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual const FootTimes *RS_getAllFootTimes();
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
    virtual const char *RS_getBlasterModelName();
    virtual void RS_setMuzzleObject(int handle);
    virtual const NodeNames *RS_getParts();
};

typedef OBJhanCharacterIK<OBJcharacterType2, OBJHanWeapons> HanCharacter;

template <class CHARACTER>
struct OBJhanEndorCharacterIK : CHARACTER {
    OBJhanEndorCharacterIK(int type);
};

template <class CHARACTER>
struct OBJhanDS1CharacterIK : CHARACTER {
    OBJhanDS1CharacterIK(int type);
};

template <class CHARACTER>
struct OBJhanStormTrooper2CharacterIK : CHARACTER {
    OBJhanStormTrooper2CharacterIK(int type);
};

template <class CHARACTER>
struct OBJhanStormTrooperNHCharacterIK : CHARACTER {
    OBJhanStormTrooperNHCharacterIK(int type);
};

template <class CHARACTER>
struct OBJhanEmpireCharacterIK : CHARACTER {
    OBJhanEmpireCharacterIK(int type);
};

template <class CHARACTER, class MOVE>
struct OBJhanCharacterIKAI : CHARACTER, MOVE {
    OBJhanCharacterIKAI(int type) : CHARACTER(type), MOVE(this) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual const char *const *RS_getAnimationNames();
    AIMOVE *RS_getAi();
    static OBJhanCharacterIKAI *RS_create(int type);
    void RS_initFromLevel(void *record);
};

template <class CHARACTER, class WEAPONS>
struct OBJlandoCharacterIK : CHARACTER, WEAPONS {
    OBJlandoCharacterIK(int type) : CHARACTER(type) {}
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual const FootTimes *RS_getAllFootTimes();
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
    virtual void RS_setMuzzleObject(int handle);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual const NodeNames *RS_getParts();
};

template <class CHARACTER, class MOVE>
struct OBJlandoCharacterIKAI : CHARACTER, MOVE {
    OBJlandoCharacterIKAI(int type);
    static OBJlandoCharacterIKAI *RS_create(int type);
    virtual void RS_delete();
    void RS_initFromLevel(void *record);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    AIMOVE *RS_getAi();
};

typedef OBJlandoCharacterIK<OBJcharacterType2, OBJHanWeapons> LandoCharacter;
typedef OBJlandoCharacterIKAI<LandoCharacter, AIMOVEcharacter> LandoCharacterAI;
typedef OBJhanCharacterIKAI<HanCharacter, AIMOVEcharacter> HanCharacterAI;
typedef OBJhanCharacterIKAI<OBJhanDS1CharacterIK<HanCharacter>, AIMOVEcharacter> HanDS1CharacterAI;
typedef OBJhanCharacterIKAI<OBJhanStormTrooper2CharacterIK<HanCharacter>, AIMOVEcharacter> HanStormTrooper2CharacterAI;
typedef OBJhanCharacterIKAI<OBJhanStormTrooperNHCharacterIK<HanCharacter>, AIMOVEcharacter> HanStormTrooperNHCharacterAI;

struct AIMOVEbloke : AIMOVE {
    AIMOVEbloke(R3Object *object) : AIMOVE(object) {}
    virtual int RS_getRoamingFlags();
};

struct AIMOVEblokeStormtrooper : AIMOVEbloke {
    AIMOVEblokeStormtrooper(R3Object *object) : AIMOVEbloke(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJblokeRebelPilot : OBJbloke {
    OBJblokeRebelPilot(int type) NAMED(OBJblokeRebelPilot__ctor);
    virtual void RS_init();
};

struct OBJblokeRebelPilotAI : OBJblokeRebelPilot, AIMOVEbloke {
    OBJblokeRebelPilotAI(int type) : OBJblokeRebelPilot(type), AIMOVEbloke(this) {}
    static OBJblokeRebelPilotAI *RS_create(int type) NAMED(OBJblokeRebelPilotAI__RS_create);
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeRebelPilotAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
    virtual int RS_destroyObject(Message *message);
};

struct OBJblokeWomprat : OBJbloke {
    OBJblokeWomprat(int type) NAMED(OBJblokeWomprat__ctor);
    virtual void RS_init();
};

struct OBJblokeWompratAI : OBJblokeWomprat, AIMOVEbloke {
    OBJblokeWompratAI(int type) : OBJblokeWomprat(type), AIMOVEbloke(this) {}
    static OBJblokeWompratAI *RS_create(int type) NAMED(OBJblokeWompratAI__RS_create);
    virtual void RS_delete();
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeWompratAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
};

struct OBJblokeStormtrooper : OBJbloke {
    OBJblokeStormtrooper(int type) NAMED(OBJblokeStormtrooper__ctor);
    virtual void RS_init();
};

struct OBJblokeStormtrooperAI : OBJblokeStormtrooper, AIMOVEblokeStormtrooper {
    AIfire weapon;

    OBJblokeStormtrooperAI(int type) : OBJblokeStormtrooper(type), AIMOVEblokeStormtrooper(this) {}
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeStormtrooperAI__RS_initFromLevel);
    static OBJblokeStormtrooperAI *RS_create(int type) NAMED(OBJblokeStormtrooperAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
};

struct OBJblokeRebelAssaultTrooper : OBJbloke {
    OBJblokeRebelAssaultTrooper(int type) NAMED(OBJblokeRebelAssaultTrooper__ctor);
    virtual void RS_init() NAMED(OBJblokeRebelAssaultTrooper__RS_init);
};

struct AIMOVEblokeRebelAssaultTrooper : AIMOVEbloke {
    AIMOVEblokeRebelAssaultTrooper(R3Object *object) : AIMOVEbloke(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJblokeRebelAssaultTrooperAI : OBJblokeRebelAssaultTrooper, AIMOVEblokeRebelAssaultTrooper {
    AIfire weapon;

    OBJblokeRebelAssaultTrooperAI(int type) : OBJblokeRebelAssaultTrooper(type), AIMOVEblokeRebelAssaultTrooper(this) {}
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeRebelAssaultTrooperAI__RS_initFromLevel);
    static OBJblokeRebelAssaultTrooperAI *RS_create(int type) NAMED(OBJblokeRebelAssaultTrooperAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
};

struct OBJblokeImperialSnowTrooper : OBJbloke {
    OBJblokeImperialSnowTrooper(int type) NAMED(OBJblokeImperialSnowTrooper__ctor);
    virtual void RS_init();
};

struct AIMOVEblokeImperialSnowTrooper : AIMOVEbloke {
    AIMOVEblokeImperialSnowTrooper(R3Object *object) : AIMOVEbloke(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJblokeImperialSnowTrooperAI : OBJblokeImperialSnowTrooper, AIMOVEblokeImperialSnowTrooper {
    AIfire weapon;

    OBJblokeImperialSnowTrooperAI(int type) : OBJblokeImperialSnowTrooper(type), AIMOVEblokeImperialSnowTrooper(this) {}
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeImperialSnowTrooperAI__RS_initFromLevel);
    static OBJblokeImperialSnowTrooperAI *RS_create(int type) NAMED(OBJblokeImperialSnowTrooperAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
};

struct OBJblokeRebelSnowTrooper : OBJbloke {
    OBJblokeRebelSnowTrooper(int type) NAMED(OBJblokeRebelSnowTrooper__ctor);
    virtual void RS_init() NAMED(OBJblokeRebelSnowTrooper__RS_init);
};

struct AIMOVEblokeRebelSnowTrooper : AIMOVEbloke {
    AIMOVEblokeRebelSnowTrooper(R3Object *object) : AIMOVEbloke(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJblokeRebelSnowTrooperAI : OBJblokeRebelSnowTrooper, AIMOVEblokeRebelSnowTrooper {
    AIfire weapon;

    OBJblokeRebelSnowTrooperAI(int type) : OBJblokeRebelSnowTrooper(type), AIMOVEblokeRebelSnowTrooper(this) {}
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeRebelSnowTrooperAI__RS_initFromLevel);
    static OBJblokeRebelSnowTrooperAI *RS_create(int type) NAMED(OBJblokeRebelSnowTrooperAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
};

struct OBJblokeImperialTiePilot : OBJbloke {
    OBJblokeImperialTiePilot(int type) NAMED(OBJblokeImperialTiePilot__ctor);
    virtual void RS_init();
};

struct OBJblokeImperialTiePilotAI : OBJblokeImperialTiePilot, AIMOVEbloke {
    AIfire weapon;

    OBJblokeImperialTiePilotAI(int type) : OBJblokeImperialTiePilot(type), AIMOVEbloke(this) {}
    int RS_initFromLevel(L3Dobject *record) NAMED(OBJblokeImperialTiePilotAI__RS_initFromLevel);
    static OBJblokeImperialTiePilotAI *RS_create(int type) NAMED(OBJblokeImperialTiePilotAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual const char *RS_getModelName();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJdagobahBird : R3Object, AstHandler {
    unsigned char unk_19c[0x1a0 - 0x19c];

    OBJdagobahBird(int type) : R3Object(type), AstHandler(this) {}
    virtual void RS_setSoundOn(int is_on);
    virtual void RS_init();
    virtual void RS_update();
    virtual void RS_free();
};

struct OBJdagobahBirdAI : OBJdagobahBird, AIMOVE {
    OBJdagobahBirdAI(int type) : OBJdagobahBird(type), AIMOVE(this) {}
    static OBJdagobahBirdAI *RS_create(int type) NAMED(OBJdagobahBirdAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJdagobahBirdAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

extern "C" void RS_dagobahBirdOnAnimEvent(AnimEvent *event); // it flaps its wings

struct OBJaPCAI : OBJaPC, AIMOVE {
    AIfire weapon;
    unsigned char ramp_users; // how many want its ramp open (OBJaPCAI::RS_startBoarding); without any it closes
    float ramp; // how far its ramp is open: 0 to 1
    float wanted_ramp; // where it is moving to; 2: down to the ground
    float sway_height; // it floats up and down
    float sway_speed;
    int is_ramp_opening; // these two: the sound of that plays
    int is_ramp_closing;
    int stands_still; // not 0: it neither moves nor sways

    OBJaPCAI(int type) : OBJaPC(type), AIMOVE(this) { stands_still = 0; }
    void RS_initFromLevel(L3DaPC *l3d_obj) NAMED(OBJaPCAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_setHidden(int is_hidden, int is_in_cutscene);
    static OBJaPCAI *RS_create(int type) NAMED(OBJaPCAI__RS_create);
    // Its passengers stand in a row that begins at its ramp and goes on behind it, squad_place meters away. They get in at places ahead of it,
    // 20 - squad_place meters away.
    virtual void RS_getPassengerStart(Vec3 *place, int squad_place) NAMED(OBJaPCAI__RS_getPassengerStart);
    virtual void RS_getBoardingPlace(Vec3 *place, int squad_place) NAMED(OBJaPCAI__RS_getBoardingPlace);
    virtual void RS_startBoarding() NAMED(OBJaPCAI__RS_startBoarding); // one more wants its ramp open
    virtual void RS_endBoarding() NAMED(OBJaPCAI__RS_endBoarding); // one less
    virtual int RS_isDoorOpen();
    virtual AIMOVE *RS_getMove();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual int RS_destroyObject(Message *message);
    virtual void RS_getTransform(Transform *result, int place) NAMED(OBJaPCAI__RS_getTransform); // the end of its ramp
};

struct OBJmawTrainEngineAI : OBJmawTrainEngine, AIMOVE {
    OBJmawTrainEngineAI(int type) : OBJmawTrainEngine(type), AIMOVE(this) {}
    virtual int RS_handleMessage(Message *message);
    static OBJmawTrainEngineAI *RS_create(int type) NAMED(OBJmawTrainEngineAI__RS_create);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJmawTrainEngineAI__RS_initFromLevel);
    virtual void RS_update();
};

struct AIMOVEbWing : AIMOVE {
    AIMOVEbWing(R3Object *object) : AIMOVE(object) {}
    virtual WINGbase *RS_getWings();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJbWingAI : OBJbWing, AIMOVEbWing {
    AIfire weapon;

    OBJbWingAI(int type) NAMED(OBJbWingAI__ctor);
    static OBJbWingAI *RS_create(int type) NAMED(OBJbWingAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJbWingAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct AIMOVEaWing : AIMOVE {
    AIMOVEaWing(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJaWingAI : OBJaWing, AIMOVEaWing {
    AIfire weapon;

    OBJaWingAI(int type) : OBJaWing(type), AIMOVEaWing(this) {}
    static OBJaWingAI *RS_create(int type) NAMED(OBJaWingAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJaWingAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct AIMOVEimperialShuttle : AIMOVE {
    AIMOVEimperialShuttle(R3Object *object) : AIMOVE(object) {}
    virtual WINGbase *RS_getWings();
};

struct OBJimperialShuttleAI : OBJimperialShuttle, AIMOVEimperialShuttle {
    AIfire weapon;

    OBJimperialShuttleAI(int type) : OBJimperialShuttle(type), AIMOVEimperialShuttle(this) {}
    virtual int RS_handleMessage(Message *message);
    static OBJimperialShuttleAI *RS_create(int type) NAMED(OBJimperialShuttleAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJimperialShuttleAI__RS_initFromLevel);
    virtual void RS_update();
};

struct AIMOVEtieBomber : AIMOVE {
    AIMOVEtieBomber(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJtieBomberAI : OBJtieBomber, AIMOVEtieBomber {
    AIfire weapon;
    AIfire second_weapon;

    OBJtieBomberAI(int type) NAMED(OBJtieBomberAI__ctor);
    void RS_initFromLevel(void *record) NAMED(OBJtieBomberAI__RS_initFromLevel);
    virtual int RS_destroyObject(Message *message);
    static OBJtieBomberAI *RS_create(int type) NAMED(OBJtieBomberAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct OBJtieInterceptorAI : OBJtieInterceptor, AIMOVE {
    AIfire weapon;

    OBJtieInterceptorAI(int type) NAMED(OBJtieInterceptorAI__ctor);
    virtual int RS_destroyObject(Message *message);
    static OBJtieInterceptorAI *RS_create(int type) NAMED(OBJtieInterceptorAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJtieInterceptorAI__RS_initFromLevel);
    virtual void RS_delete();
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct AIMOVEtieFighter : AIMOVE {
    AIMOVEtieFighter(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJtieFighterAI : OBJtieFighter, AIMOVEtieFighter {
    AIfire weapon;

    OBJtieFighterAI(int type) : OBJtieFighter(type), AIMOVEtieFighter(this) {}
    virtual int RS_destroyObject(Message *message);
    static OBJtieFighterAI *RS_create(int type) NAMED(OBJtieFighterAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJtieFighterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct AIMOVEsnowSpeeder : AIMOVE {
    AIMOVEsnowSpeeder(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJsnowSpeederAI : OBJsnowSpeeder, AIMOVEsnowSpeeder {
    AIfire weapon;

    OBJsnowSpeederAI(int type) : OBJsnowSpeeder(type), AIMOVEsnowSpeeder(this) {}
    static OBJsnowSpeederAI *RS_create(int type) NAMED(OBJsnowSpeederAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJsnowSpeederAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct OBJrebelCruiserAI : OBJrebelCruiser, AIMOVE {
    OBJrebelCruiserAI(int type) : OBJrebelCruiser(type), AIMOVE(this) {}
    virtual int RS_handleMessage(Message *message);
    static OBJrebelCruiserAI *RS_create(int type) NAMED(OBJrebelCruiserAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJrebelCruiserAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJrebelCruiserIsonAI : OBJrebelCruiserIson, AIMOVE {
    OBJrebelCruiserIsonAI(int type) : OBJrebelCruiserIson(type), AIMOVE(this) {}
    static OBJrebelCruiserIsonAI *RS_create(int type) NAMED(OBJrebelCruiserIsonAI__RS_create);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJrebelCruiserIsonAI__RS_initFromLevel);
    virtual void RS_update();
};

// In landing_state of a rebel transport.
enum {
    TRANSPORT_ON_ITS_WAY = 0,
    TRANSPORT_LANDS = 1,
    TRANSPORT_LANDED = 2,
    TRANSPORT_TAKES_OFF = 3,
    TRANSPORT_RISES = 4,
    TRANSPORT_LEAVES = 5 // it is on its way again, and does not land any more
};

struct OBJrebelTransportAI : OBJrebelTransport, AIMOVE {
    unsigned char landing_state; // TRANSPORT_...
    unsigned char unk_23c[0x240 - 0x23c];
    int leave_flag; // the number of the flag that makes it take off, or 0
    float braking_time; // these two are from its level data
    float acceleration_time;
    float landing_place; // the distance on its line, or -1
    float way_speed; // the speed that it had before it landed; -1: it has that again
    float height;
    float height_speed; // how fast it goes down or up; at most 18
    float landed_time; // the seconds that it still stays there; only without a leave_flag
    int has_left; // it has flown faster than 500 and played the sound of the jump to hyperspace

    // How high it is when it stands on the ground below it. moved is its transform as well.
    float RS_getLandedHeight(const Transform &transform, const Transform &moved);

    OBJrebelTransportAI(int type) : OBJrebelTransport(type), AIMOVE(this) {}
    void RS_initFromLevel(L3DrebelTransport *l3d_obj) NAMED(OBJrebelTransportAI__RS_initFromLevel);
    virtual void RS_update();
    static OBJrebelTransportAI *RS_create(int type) NAMED(OBJrebelTransportAI__RS_create);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
    virtual float RS_getHitSpin();
    virtual int RS_getRoamingFlags();
    virtual float RS_getLeanSpeed();
};

struct OBJimperialTankerAI : OBJimperialTanker, AIMOVE {
    OBJimperialTankerAI(int type) : OBJimperialTanker(type), AIMOVE(this) {}
    virtual void RS_update();
    static OBJimperialTankerAI *RS_create(int type) NAMED(OBJimperialTankerAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJimperialTankerAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
};

struct OBJspaceDebris : R3Object {
    OBJspaceDebris(int type) : R3Object(type) {}
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJspaceDebrisAI : OBJspaceDebris, AIMOVE {
    float angles[2]; // in degrees
    float turn_speeds[2]; // in degrees per second

    OBJspaceDebrisAI(int type) : OBJspaceDebris(type), AIMOVE(this) {}
    static OBJspaceDebrisAI *RS_create(int type) NAMED(OBJspaceDebrisAI__RS_create);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJspaceDebrisAI__RS_initFromLevel);
};

struct OBJasteroidAI : OBJspaceDebrisAI {
    OBJasteroidAI(int type) : OBJspaceDebrisAI(type) {}
    static OBJasteroidAI *RS_create(int type) NAMED(OBJasteroidAI__RS_create);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJasteroidAI__RS_initFromLevel);
};

struct AIMOVExWing : AIMOVE {
    AIMOVExWing(R3Object *object) : AIMOVE(object) {}
    virtual WINGbase *RS_getWings();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJxWingAI : OBJxWing, AIMOVExWing {
    AIfire weapon;

    OBJxWingAI(int type) : OBJxWing(type), AIMOVExWing(this) {}
    static OBJxWingAI *RS_create(int type) NAMED(OBJxWingAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJxWingAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct AIMOVEyWing : AIMOVE {
    AIMOVEyWing(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJyWingAI : OBJyWing, AIMOVEyWing {
    AIfire weapon;
    AIfire second_weapon;

    OBJyWingAI(int type) : OBJyWing(type), AIMOVEyWing(this) {}
    static OBJyWingAI *RS_create(int type) NAMED(OBJyWingAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJyWingAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

struct AIMOVEmilleniumFalcon : AIMOVE {
    AIMOVEmilleniumFalcon(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJmilleniumFalconAI : OBJmilleniumFalcon, AIMOVEmilleniumFalcon {
    AIfire weapon;

    OBJmilleniumFalconAI(int type) : OBJmilleniumFalcon(type), AIMOVEmilleniumFalcon(this) {}
    static OBJmilleniumFalconAI *RS_create(int type) NAMED(OBJmilleniumFalconAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJmilleniumFalconAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct OBJstarDestroyerAI : OBJstarDestroyer, AIMOVE {
    AsteroidTrackers *asteroids; // or 0
    unsigned char unk_29c[0x2a0 - 0x29c];

    OBJstarDestroyerAI(int type) : OBJstarDestroyer(type), AIMOVE(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJstarDestroyerAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    static OBJstarDestroyerAI *RS_create(int type) NAMED(OBJstarDestroyerAI__RS_create);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_answerCondition(int question, int value, float number);
    virtual void RS_getTransform(Transform *result, int place) NAMED(OBJstarDestroyerAI__RS_generatorNode);
};

struct OBJhothTurretAI : OBJhothTurret, AIturret {
    OBJhothTurretAI(int type) NAMED(OBJhothTurretAI__ctor);
    virtual int RS_handleMessage(Message *message);
    static OBJhothTurretAI *RS_create(int type) NAMED(OBJhothTurretAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJhothTurretAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJhothImperialTripodAI : OBJhothImperialTripod, AIturret {
    float destroyed_frame; // of the animation
    float remove_timer;    // seconds until it fades away after that; below 0: never
    float opacity;         // 255: solid

    OBJhothImperialTripodAI(int type) : OBJhothImperialTripod(type), AIturret(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJhothImperialTripodAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    static OBJhothImperialTripodAI *RS_create(int type) NAMED(OBJhothImperialTripodAI__RS_create);
    virtual void RS_delete();
    virtual int RS_destroyObject(Message *message);
};

struct OBJhothRebelTripodAI : OBJhothRebelTripod, AIturret {
    OBJhothRebelTripodAI(int type) : OBJhothRebelTripod(type), AIturret(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJhothRebelTripodAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    static OBJhothRebelTripodAI *RS_create(int type) NAMED(OBJhothRebelTripodAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJimperialTripodAI : OBJimperialTripod, AIturret {
    float destroyed_frame; // these three as in OBJhothImperialTripodAI
    float remove_timer;
    float opacity;

    OBJimperialTripodAI(int type) : OBJimperialTripod(type), AIturret(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJimperialTripodAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual int RS_destroyObject(Message *message);
};

struct OBJskiffRailGunnerAI : OBJskiffRailGunner, AIturret {
    float destroyed_frame; // these three as in OBJhothImperialTripodAI
    float remove_timer;
    float opacity;

    OBJskiffRailGunnerAI(int type) : OBJskiffRailGunner(type), AIturret(this) {}
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJskiffRailGunnerAI__RS_initFromLevel);
    virtual int RS_destroyObject(Message *message);
};

extern "C" const int turbo_laser_muzzles[1]; // the muzzle of the turbo laser

struct WPNturboLaser : OBJTurretWeapons {
    WPNturboLaser() : OBJTurretWeapons(1, turbo_laser_muzzles, 0, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNturboLaser__RS_init);
};

struct OBJturboLaser : OBJturret, WPNturboLaser {
    OBJturboLaser(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
};

struct OBJturboLaserAI : OBJturboLaser, AIturret {
    OBJturboLaserAI(int type) NAMED(OBJturboLaserAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJturboLaserAI__RS_initFromLevel);
    virtual void RS_update();
};

extern "C" const int star_destroyer_small_gun_muzzles[1]; // the muzzle of a small gun of a star destroyer

struct OBJsdSmallGunWeapons : OBJTurretWeapons {
    OBJsdSmallGunWeapons() : OBJTurretWeapons(1, star_destroyer_small_gun_muzzles, 0, 1) {}
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJsdSmallGunWeapons__RS_init);
};

struct OBJsdSmallGun : OBJturret, OBJsdSmallGunWeapons {
    OBJsdSmallGun(int type) : OBJturret(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJsdSmallGunAI : OBJsdSmallGun, AIturret {
    OBJsdSmallGunAI(int type) NAMED(OBJsdSmallGunAI__ctor);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJsdSmallGunAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    static OBJsdSmallGunAI *RS_create(int type) NAMED(OBJsdSmallGunAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJbakuraMissileTowerAI : OBJbakuraMissileTower, AIturret {
    OBJbakuraMissileTowerAI(int type) NAMED(OBJbakuraMissileTowerAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJbakuraMissileTowerAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJimpEscortCarrierFrontGunAI : OBJimpEscortCarrierFrontGun, AIturret {
    OBJimpEscortCarrierFrontGunAI(int type) NAMED(OBJimpEscortCarrierFrontGunAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJimpEscortCarrierFrontGunAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJimpEscortCarrierCenterGunAI : OBJimpEscortCarrierCenterGun, AIturret {
    OBJimpEscortCarrierCenterGunAI(int type) NAMED(OBJimpEscortCarrierCenterGunAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJimpEscortCarrierCenterGunAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJimpEscortCarrierMainGunAI : OBJimpEscortCarrierMainGun, AIturret {
    OBJimpEscortCarrierMainGunAI(int type) NAMED(OBJimpEscortCarrierMainGunAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJimpEscortCarrierMainGunAI__RS_initFromLevel);
    virtual void RS_update();
};

// Base class of many simple objects, most of them buildings.
struct OBJsimpleAI : OBJsimple, AI {
    OBJsimpleAI(int type) : OBJsimple(type), AI(this) { object_flags |= OBJECT_GLANCES_OFF; }
    virtual void RS_init(L3Dobject *l3d_obj) NAMED(OBJsimpleAI__RS_init); // sets up what all simple objects with an AI share
    virtual void RS_update() NAMED(OBJsimpleAI__RS_update); // updates its AI for one frame
    virtual int RS_handleMessage(Message *message) NAMED(OBJsimpleAI__RS_handleMessage); // what a simple object does with a message; returns its health
    virtual int RS_destroyObject(Message *message) NAMED(OBJsimpleAI__RS_destroyObject);
};

struct OBJsimpleDestructibleGeneric : OBJsimpleAI {
    OBJsimpleDestructibleGeneric(int type) : OBJsimpleAI(type) {}
};

struct AIMOVEtieInterceptor : AIMOVE {
    AIMOVEtieInterceptor(R3Object *object) : AIMOVE(object) {}
    virtual AIfire *RS_getMainWeapon();
};

struct OBJdsDeflectorTower : OBJsimpleAI {
    OBJdsDeflectorTower(int type) : OBJsimpleAI(type) {}
    virtual int RS_destroyed(Message *message);
    static OBJdsDeflectorTower *RS_create(int type) NAMED(OBJdsDeflectorTower__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_showHit(Message *message);
};

struct OBJacademyBuilding : OBJsimpleAI {
    OBJacademyBuilding(int type) : OBJsimpleAI(type) {}
    static OBJacademyBuilding *RS_create(int type) NAMED(OBJacademyBuilding__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJacademyRadioTower : OBJsimpleAI {
    OBJacademyRadioTower(int type) : OBJsimpleAI(type) {}
    static OBJacademyRadioTower *RS_create(int type) NAMED(OBJacademyRadioTower__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJacademyPlatform : OBJsimpleAI {
    OBJacademyPlatform(int type) : OBJsimpleAI(type) {}
    static OBJacademyPlatform *RS_create(int type) NAMED(OBJacademyPlatform__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJbespinBridge : OBJsimpleAI {
    OBJbespinBridge(int type) : OBJsimpleAI(type) {}
    static OBJbespinBridge *RS_create(int type) NAMED(OBJbespinBridge__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_destroy(Message *message);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual int RS_handleMessage(Message *message);
};

struct OBJbespinPowerGenerator : OBJsimpleAI {
    OBJbespinPowerGenerator(int type) : OBJsimpleAI(type) {}
    static OBJbespinPowerGenerator *RS_create(int type) NAMED(OBJbespinPowerGenerator__RS_create);
    virtual void RS_delete();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJhothGenerator : OBJsimpleAI {
    OBJhothGenerator(int type) : OBJsimpleAI(type) {}
    static OBJhothGenerator *RS_create(int type) NAMED(OBJhothGenerator__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJhothCratesAI : OBJsimpleAI {
    OBJhothCratesAI(int type) : OBJsimpleAI(type) {}
    static OBJhothCratesAI *RS_create(int type) NAMED(OBJhothCratesAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
};

struct OBJsdComDeck : OBJsimpleAI {
    OBJsdComDeck(int type) : OBJsimpleAI(type) {}
    static OBJsdComDeck *RS_create(int type) NAMED(OBJsdComDeck__RS_create);
    virtual void RS_delete();
};

struct OBJsdShieldGen : OBJsimpleAI {
    int generator_number; // 0 and 1: the ones on top of the star destroyer, 2: the one below it

    OBJsdShieldGen(int type) : OBJsimpleAI(type) {}
    static OBJsdShieldGen *RS_create(int type) NAMED(OBJsdShieldGen__RS_create);
    virtual void RS_update();
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyed(Message *message);
};

struct OBJralltiirShieldDome : OBJsimpleAI {
    SimpleShape *shape; // what is drawn of it

    OBJralltiirShieldDome(int type) : OBJsimpleAI(type) {}
    static OBJralltiirShieldDome *RS_create(int type) NAMED(OBJralltiirShieldDome__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_draw(int mode);
};

struct OBJwaterShieldObjectAI : OBJsimpleAI {
    SimpleShape *shape;

    OBJwaterShieldObjectAI(int type) : OBJsimpleAI(type) {}
    static OBJwaterShieldObjectAI *RS_create(int type) NAMED(OBJwaterShieldObjectAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_draw(int mode);
    virtual void RS_delete();
};

enum {
    SHIELD_GEN_KINDS = 5,
    SHIELD_GEN_BEAMS = 4,
    SHIELD_GEN_FLICKERS = 7
};

// What an OBJShieldGen does.
enum {
    SHIELD_GEN_WORKS = 0,
    SHIELD_GEN_IS_OFF = 1,
    SHIELD_GEN_FLICKERS_NOW = 2 // it still works, but its beams flicker
};

// A generator of a force field, with beams to the generators next to it. They all belong to an OBJShieldCore. See shield_generator.h.
struct OBJShieldGen : OBJsimpleAI {
    L3Dobject *others[SHIELD_GEN_BEAMS]; // the level data of the generators that it has beams to, one for each node of its model with a beam; 0: none
    int is_drawn[SHIELD_GEN_BEAMS]; // not 0: nothing to do for this beam in this frame, the generator at its other end was first
    int kind; // for shield_gen_beam_counts and shield_gen_beam_nodes
    Vec3 beam_place; // where the beams of the core hit it, seen from the generator: the middle of these nodes
    int is_switched; // events of the level (scripts) switch it on and off; else it is off while an ion weapon has disabled it
    int core_kind; // these three are for the shield cores that are made with it (RS_shieldGensCreateCores), see OBJShieldCore
    int core_spare_count;
    float beam_size;
    int state; // SHIELD_GEN_..., at first from its level data
    int is_gone; // it is destroyed, and no model shows that
    float flickers[SHIELD_GEN_FLICKERS]; // random numbers from 0 to 1, new in every frame
    int flicker_index; // the one that is next

    OBJShieldGen(int type) : OBJsimpleAI(type) {}

    int RS_works() const { return state == SHIELD_GEN_WORKS || state == SHIELD_GEN_FLICKERS_NOW; }
    float RS_nextFlicker()
    {
        float flicker = flickers[flicker_index];

        if (++flicker_index == SHIELD_GEN_FLICKERS)
            flicker_index = 0;
        return flicker;
    }

    virtual void RS_init(L3Dobject *l3d_obj);
    static OBJShieldGen *RS_create(int type) NAMED(OBJShieldGen__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual void RS_draw(int mode);
    virtual int RS_destroyObject(Message *message);
};

enum { EXHAUST_TORPEDO_COUNT = 8 };
extern "C" {

// How many beams each kind of OBJShieldGen can have.
extern unsigned char shield_gen_beam_counts[SHIELD_GEN_KINDS];
extern const int shield_gen_beam_nodes[SHIELD_GEN_KINDS][SHIELD_GEN_BEAMS]; // the nodes of its model where they start
extern u16 shield_gen_counts[SHIELD_GEN_KINDS]; // how many there are of each kind
int RS_shieldGenFollowRing(OBJShieldGen *generator, L3Dobject **ring, int count, const Vec3 *up); // follows its beams around a ring
void RS_shieldGenDrawBeams(OBJShieldGen *generator); // draws its beams
int RS_shieldGenFindBeamEnd(OBJShieldGen *generator, const L3Dobject *other, Vec3 *place); // whether other can have a beam to it, and where that ends

}

struct OBJdsExhaustAI : OBJdsExhaust {
    int caught_handles[EXHAUST_TORPEDO_COUNT]; // proton torpedoes that it pulls in, or -1
    int near_handles[EXHAUST_TORPEDO_COUNT]; // all that are near it, or -1
    Vec3 last_places[EXHAUST_TORPEDO_COUNT]; // of near_handles
    float turned[EXHAUST_TORPEDO_COUNT]; // how far those of caught_handles have turned to it, 0 to 1
    float catch_distance; // it pulls in what comes nearer than this
    float unk_22c; // 13, never read
    float near_distance;

    OBJdsExhaustAI(int type) : OBJdsExhaust(type) {}
    virtual void RS_update();
    static OBJdsExhaustAI *RS_create(int type) NAMED(OBJdsExhaustAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_getAimPoint(int point, Vec3 *position);
    void RS_onTorpedoHit() NAMED(OBJdsExhaustAI__RS_onTorpedoHit); // one has hit it; does nothing
    void RS_onTorpedoMissed(Vec3 *) NAMED(OBJdsExhaustAI__RS_onTorpedoMissed); // one has missed it and exploded there; does nothing
    virtual int RS_chooseAimPoint(const Vec3 *start, const Vec3 *line);
};

extern "C" {

// These return whether the torpedo was there already.
int RS_exhaustAddNearTorpedo(OBJdsExhaustAI *exhaust, int handle); // adds one to near_handles
int RS_exhaustRemoveNearTorpedo(OBJdsExhaustAI *exhaust, int handle); // takes it away again
int RS_exhaustAddCaughtTorpedo(OBJdsExhaustAI *exhaust, int handle); // the same for caught_handles
int RS_exhaustRemoveCaughtTorpedo(OBJdsExhaustAI *exhaust, int handle);
}

struct OBJmawBaseAI : OBJmawBase, AI {
    OBJmawBaseAI(int type) : OBJmawBase(type), AI(this) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_destroyObject(Message *message);
    static OBJmawBaseAI *RS_create(int type) NAMED(OBJmawBaseAI__RS_create);
    virtual int RS_handleMessage(Message *message);
};

enum { DS2_SHIELD_LAYERS = 5 };

// The shield of the core of the second Death Star: a ball of lightning around the tower, and a beam that it stands on. When the core is
// destroyed, it grows and fades away.
struct Ds2Shield {
    unsigned char is_on;
    unsigned char is_gone; // it has grown as far as it does: the tower can be removed
    R3Object *object; // the tower
    Vec3 angles[DS2_SHIELD_LAYERS]; // the layers of lightning turn, in degrees
    Vec3 turn_speeds[DS2_SHIELD_LAYERS];
    float shake_x; // of the lightning, other ones in each frame
    float shake_y;
    float ball_alpha; // 0 to 1
    float beam_alpha;
    float size;
    float growth; // these are for the time when the core is destroyed; per second
    float ball_time; // seconds until the ball fades too
    float ball_fade; // per second
    float beam_fade;

    Ds2Shield(R3Object *object)
    {
        this->object = object;
        is_gone = 0;
    }
};

struct OBJds2CoreTowerAI : OBJds2CoreTower, AI {
    Ds2Shield shield; // only used by the tower in the middle

    OBJds2CoreTowerAI(int type) : OBJds2CoreTower(type), AI(this), shield(this) { shield.is_on = 0; }
    static OBJds2CoreTowerAI *RS_create(int type) NAMED(OBJds2CoreTowerAI__RS_create);
    virtual void RS_delete();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_update();
    virtual void RS_draw(int mode);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
};

extern "C" {

extern int is_ds2_core_destroyed; // the core of the second Death Star is destroyed: its shield goes away
// The ball of all shields: a list of commands that draws rings of points, from the bottom to the top.
extern float *ds2_shield_points; // x, y and z of each point
extern Color *ds2_shield_ring_colors; // of each ring
extern void *ds2_shield_draw_commands; // the commands
extern unsigned int ds2_shield_draw_commands_size; // how many bytes they are
void RS_ds2ShieldInit(Ds2Shield *shield);
void RS_ds2ShieldUpdate(Ds2Shield *shield, float seconds);
void RS_ds2ShieldHurtPlayers(Ds2Shield *shield); // hurts the players who are too near
void RS_ds2ShieldDraw(Ds2Shield *shield); // draws it
}

struct OBJyavinLightAI : OBJyavinLight, AI {
    OBJyavinLightAI(int type) : OBJyavinLight(type), AI(this) {}
    virtual int RS_destroyObject(Message *message);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
};

struct OBJyavinDecorationAI : OBJyavinDecoration, AI {
    OBJyavinDecorationAI(int type) : OBJyavinDecoration(type), AI(this) {}
    virtual int RS_destroyObject(Message *message);
    virtual void RS_init(L3Dobject *l3d_obj);
};

struct OBJyavinRadarScreenAI : OBJyavinRadarScreen, AI {
    OBJyavinRadarScreenAI(int type) : OBJyavinRadarScreen(type), AI(this) {}
    virtual int RS_destroyObject(Message *message);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_init(L3Dobject *l3d_obj);
};

struct OBJralltiirBridgeAI : OBJralltiirBridge, AI {
    OBJralltiirBridgeAI(int type) : OBJralltiirBridge(type), AI(this) {}
    static OBJralltiirBridgeAI *RS_create(int type) NAMED(OBJralltiirBridgeAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_bringDown(int owner_handle);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
    virtual void RS_update();
};

// OBJendorSmashingLog::swing_state.
enum {
    SMASHING_LOG_HANGS = 0,
    SMASHING_LOG_SWINGS = 1,
    SMASHING_LOG_FALLS = 3 // it has swung far enough, or hit something a second ago
};

// One of two logs on Endor that hang on ropes and swing together, onto what is between them.
struct OBJendorSmashingLog : OBJsimple, protected AstHandler, EndorTrap {
    float start_distance; // a player who hits it from nearer than this makes it swing
    float angle; // of its ropes, in radians
    float turn_speed; // of the angle
    unsigned char swing_state; // see SMASHING_LOG_...
    unsigned char has_hit;
    unsigned char is_right; // the angle is positive at first, not negative
    unsigned char is_waiting; // it starts by itself when an AT-ST comes near
    float start_delay; // until it swings, in seconds; 0: not yet known
    float fall_delay; // until it falls; 0: it has not hit anything
    float ground_height; // where it is gone when it falls
    int starter_handle; // who made it swing, or -1

    OBJendorSmashingLog(int type) : OBJsimple(type), AstHandler(this), EndorTrap(this) {}
    void RS_setUp(L3Dobject *l3d_obj) NAMED(OBJendorSmashingLog__RS_init);
    void RS_updateFrame() NAMED(OBJendorSmashingLog__RS_update);
    void RS_checkHit() NAMED(OBJendorSmashingLog__RS_checkHit); // looks whether it hits something
    virtual void RS_goWithoutFlock();
    static OBJendorSmashingLog *RS_create(int type) NAMED(OBJendorSmashingLog__RS_create);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_go();
    virtual void RS_stop();
    virtual int RS_canGoAgain();
    virtual void RS_getPlace(Vec3 *result);
};

// A catapult of the Ewoks, which throws stones.
struct OBJendorCatapult : OBJsimple, protected AstHandler, protected AItargeting, EndorTrap {
    float unk_234; // from its level data; nothing reads it
    float reload_time; // between two throws, in seconds; 0: it throws only once
    float time_left; // until the next one
    float spread; // how far from the target the other stones go, along each axis
    unsigned char throws; // it throws whenever it can
    unsigned char throws_once; // the same, but only once
    unsigned char stone_count; // for each throw
    unsigned char has_thrown;
    unsigned char is_off;

    OBJendorCatapult(int type) : OBJsimple(type), AstHandler(this), EndorTrap(this) {}
    void RS_setUp(L3DendorCatapult *l3d_obj) NAMED(OBJendorCatapult__RS_init);
    void RS_updateFrame() NAMED(OBJendorCatapult__RS_update);
    void RS_throwStones(AnimEvent *event) NAMED(OBJendorCatapult__RS_throwStones); // at its target, the first one straight and the others around it; event is not used
    static void RS_throwStep(AnimEvent *event) NAMED(OBJendorCatapult__RS_throwStep); // its animation has come to where it throws
    virtual int RS_handleMessage(Message *message);
    static OBJendorCatapult *RS_create(int type) NAMED(OBJendorCatapult__RS_create);
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_go();
    virtual void RS_stop();
    virtual int RS_canGoAgain();
};

struct OBJhothIonCannon : OBJsimpleAI, OBJhothIonCannonWeapons, SIMAhandler {
    float fire_time; // until its next shot, in seconds

    OBJhothIonCannon(int type) NAMED(OBJhothIonCannon__ctor);
    static OBJhothIonCannon *RS_create(int type) NAMED(OBJhothIonCannon__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

struct OBJsarlaccPitMonster : R3Object, AstHandler {
    OBJsarlaccPitMonster(int type) : R3Object(type), AstHandler(this) {}
    virtual void RS_setSoundOn(int is_on);
    virtual void RS_init();
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_free();
};

struct OBJsarlaccPitMonsterAI : OBJsarlaccPitMonster, AI {
    float bite_position; // these two are given to its animation in each frame
    float turn_position;

    OBJsarlaccPitMonsterAI(int type) : OBJsarlaccPitMonster(type), AI(this) {}
    static OBJsarlaccPitMonsterAI *RS_create(int type) NAMED(OBJsarlaccPitMonsterAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJsarlaccPitMonsterAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJbespinGasContainerAI : OBJbespinGasContainer, AI {
    OBJbespinGasContainerAI(int type) : OBJbespinGasContainer(type), AI(this) {}
    static OBJbespinGasContainerAI *RS_create(int type) NAMED(OBJbespinGasContainerAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_getCrashDamage();
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJbespinGasContainerAI__RS_load);
};

struct OBJds2CoreAI : OBJds2Core, AI {
    OBJds2CoreAI(int type) : OBJds2Core(type), AI(this) {}
    static OBJds2CoreAI *RS_create(int type) NAMED(OBJds2CoreAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
};

enum { BALLOON_FAR_TURRET_COUNT = 3, BALLOON_TURRET_COUNT = 6 };
extern "C" const int balloon_turret_nodes[BALLOON_TURRET_COUNT]; // the nodes of a balloon's model where its turrets are

struct OBJbespinBalloonAI : OBJbespinBalloon, AI {
    int engine_handle; // -1: it is destroyed; that destroys the balloon
    int turret_handles[BALLOON_TURRET_COUNT];
    int is_turret_destroyed[BALLOON_TURRET_COUNT]; // only for those that come and go
    int turret_count; // how many it has now; those after BALLOON_FAR_TURRET_COUNT are only there while a camera is near

    OBJbespinBalloonAI(int type) : OBJbespinBalloon(type), AI(this) {}
    virtual void RS_init(L3Dobject *l3d_obj) NAMED(OBJbespinBalloonAI__RS_init);
    virtual void RS_update();
    static OBJbespinBalloonAI *RS_create(int type) NAMED(OBJbespinBalloonAI__RS_create);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyObject(Message *message);
    virtual int RS_destroy(Message *message);
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJbespinBalloonAI__RS_load);
};

struct OBJacademySearchLightAI : OBJacademySearchLight, AI {
    int unk_1a0;
    float turn; // to the side, in radians
    float nod; // up and down: its angle goes with the sine of this one, in radians
    float power; // 0 to 1: how fast it moves and how long its beam is
    int is_on;

    OBJacademySearchLightAI(int type) : OBJacademySearchLight(type), AI(this) {}
    virtual void RS_update();
    static OBJacademySearchLightAI *RS_create(int type) NAMED(OBJacademySearchLightAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
};

struct OBJacademyShuttlePlatformAI : OBJacademyShuttlePlatform, AI {
    int is_raised;

    OBJacademyShuttlePlatformAI(int type) : OBJacademyShuttlePlatform(type), AI(this) {}
    virtual void RS_update();
    static OBJacademyShuttlePlatformAI *RS_create(int type) NAMED(OBJacademyShuttlePlatformAI__RS_create);
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_handleMessage(Message *message);
};

struct OBJacademyAABuildingAI : OBJacademyAABuilding, AI {
    int turret_handles[2]; // OBJacademyAABuildingTurrets, or -1

    OBJacademyAABuildingAI(int type) : OBJacademyAABuilding(type), AI(this) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    static OBJacademyAABuildingAI *RS_create(int type) NAMED(OBJacademyAABuildingAI__RS_create);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_setTargetObject(int is_added, int target);
    virtual void RS_setTargetType(int is_added, int object_type);
    virtual void RS_setTargetKind(int is_added, int kind);
};

// Something without a model that can follow a path.
struct OBJdummy : R3Object, AIMOVE {
    OBJdummy(int type) : R3Object(type), AIMOVE(this) {}
    static OBJdummy *RS_create(int type) NAMED(OBJdummy__RS_create);
    virtual void RS_delete();
    int RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJdummy__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

// Two soldiers who carry a tripod gun along a path and put it down at its end.
struct AIMOVEtripodCarry : AIMOVE {
    int is_slowing; // it is near the end of its path
    int has_stopped; // it is at the end, and goes away as soon as nobody sees it
    AnimRange walk; // its animation
    float frames_per_unit; // how many frames of that go with one unit of the way
    float frame;
    int tripod; // the handle of the level data of the gun; 0 at first
    signed char bloke_plane; // -1 at first

    AIMOVEtripodCarry(R3Object *object) : AIMOVE(object) {}
    virtual void RS_aiInit(void *record, int flags, int track_count) NAMED(AIMOVEtripodCarry__RS_init);
    virtual void RS_aiUpdate(float seconds) NAMED(AIMOVEtripodCarry__RS_update);
    virtual int RS_getBlokePlane();
};

struct OBJtripodImperialCarryAI : OBJtripodCarry, AIMOVEtripodCarry {
    OBJtripodImperialCarryAI(int type) : OBJtripodCarry(type), AIMOVEtripodCarry(this) {}
    static OBJtripodImperialCarryAI *RS_create(int type) NAMED(OBJtripodImperialCarryAI__RS_create);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJtripodImperialCarryAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    static int RS_load(L3DtripodCarry *record) NAMED(OBJtripodImperialCarryAI__RS_load);
};

struct OBJhothTripodImperialCarryAI : OBJhothTripodImperialCarry, AIMOVEtripodCarry {
    OBJhothTripodImperialCarryAI(int type) : OBJhothTripodImperialCarry(type), AIMOVEtripodCarry(this) {}
    static OBJhothTripodImperialCarryAI *RS_create(int type) NAMED(OBJhothTripodImperialCarryAI__RS_create);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJhothTripodImperialCarryAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    static int RS_load(L3DhothTripodCarry *record) NAMED(OBJhothTripodImperialCarryAI__RS_load);
};

// It is always where the camera is (RS_collisionBlockerUpdate), so that nobody whom the computer controls walks through that.
struct OBJaiCollisionBlocker : R3Object {
    NearbyEntry nearby;

    OBJaiCollisionBlocker(int type) : R3Object(type) {}
    static OBJaiCollisionBlocker *RS_create(int type) NAMED(OBJaiCollisionBlocker__RS_create);
};

// Any object of a level that only needs a model: houses, rocks, machines. What the level data says about it is in generic_object.h.
template <class BASE>
struct OBJgeneric : BASE {
    unsigned char is_always_destructible; // hits always count; else only the messages with a type above 6 (OBJgeneric::RS_handleMessage)
    unsigned char damage_stage; // which model of the damaged ones it has; 0: the usual one
    unsigned char unk_15a[0x15c - 0x15a];

    OBJgeneric(int type) : BASE(type) {}
    virtual void RS_resetDamage();
    virtual AI *RS_getAi(); // the part that is its AI, or 0
    virtual L3Dobject *RS_getLevelData(); // its level data, or 0
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_showHit(Message *message);
    virtual int RS_handleMessage(Message *message);
    virtual int RS_destroyed(Message *message);
    virtual void RS_delete();
};

template <class BASE, class AI_PART>
struct OBJgenericStaticAnimated : BASE, AI_PART {
    AnimClip *animation;
    float last_frame;
    float frame;
    unsigned char play_state; // see GENERIC_ANIMATION_...

    OBJgenericStaticAnimated(int type);
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    static OBJgenericStaticAnimated *RS_create(int type);
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual AI *RS_getAi();
    virtual void RS_draw(int mode);
};

template <class BASE, class AI_PART>
struct OBJgenericStaticMovie : BASE, AI_PART {
    int has_movie; // 1 while its movie is open

    OBJgenericStaticMovie(int type);
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    static OBJgenericStaticMovie *RS_create(int type);
    virtual void RS_update();
    virtual AI *RS_getAi();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual void RS_delete();
};

template <class BASE, class AI_PART>
struct OBJgenericStaticInvisible : BASE, AI_PART {
    OBJgenericStaticInvisible(int type);
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    static OBJgenericStaticInvisible *RS_create(int type);
    virtual void RS_update();
    virtual AI *RS_getAi();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyed(Message *message);
};

// Fog in the shape of a model that moves along a path or with the wind (volumetric_fog.h). Its functions are in fog_object.h.
struct OBJvolFog : R3Object, AIMOVE {
    float scale;
    float radius; // of the sphere around its model
    Matrix34 fog_matrix;
    VolumetricFog *fog;
    unsigned char kind; // see fog_kind_inits
    unsigned char is_blown; // 1: the wind moves it over the ground, instead of its path; nothing sets it to 1
    Color color; // from the level data
    unsigned char inside_strength; // becomes VolumetricFogSettings::inside_strength
    float wisp_wait; // seconds until the next wisp of it flies towards the camera
    float wisp_densities[2]; // for each view: how dense they are

    OBJvolFog(int type) : R3Object(type), AIMOVE(this) {}
    virtual void RS_draw(int mode) NAMED(OBJvolFog__RS_draw);
    virtual void RS_update() NAMED(OBJvolFog__RS_update);
    static OBJvolFog *RS_create(int type) NAMED(OBJvolFog__RS_create);
    virtual void RS_delete() NAMED(OBJvolFog__RS_delete);
};

template <class BASE, class AI_PART>
struct OBJgenericStatic : BASE, AI_PART, SIMAhandler {
    float heading; // of the object that it turns to, seen from itself; in radians, 0 or more
    float pitch;

    OBJgenericStatic(int type);
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
    static OBJgenericStatic *RS_create(int type);
    virtual AI *RS_getAi();
    virtual int RS_destroyObject(Message *message);
    virtual L3Dobject *RS_getLevelData();
};

typedef OBJgenericStatic<OBJgeneric<R3Object>, AI> GenericStaticAI;
typedef OBJgenericStaticAnimated<OBJgeneric<R3Object>, AI> GenericStaticAnimatedAI;
typedef OBJgenericStaticMovie<OBJgeneric<R3Object>, AI> GenericStaticMovieAI;
typedef OBJgenericStaticInvisible<OBJgeneric<R3Object>, AI> GenericStaticInvisibleAI;

template <class BASE, class AI_PART>
struct OBJgasCollectorAI : BASE, AI_PART {
    OBJgasCollectorAI(int type) : BASE(type), AI_PART(this) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    static OBJgasCollectorAI *RS_create(int type);
    virtual AI *RS_getAi();
};

typedef OBJgasCollectorAI<OBJgeneric<R3Object>, AI> GasCollectorAI;

struct OBJcalamariCruiserAI : OBJcalamariCruiser, AIMOVE {
    AIfire weapon;

    OBJcalamariCruiserAI(int type) NAMED(OBJcalamariCruiserAI__ctor);
    static OBJcalamariCruiserAI *RS_create(int type) NAMED(OBJcalamariCruiserAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJcalamariCruiserAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct OBJcalamariCruiserHQAI : OBJcalamariCruiserHQ, AIMOVE {
    AIfire weapon;

    OBJcalamariCruiserHQAI(int type) NAMED(OBJcalamariCruiserHQAI__ctor);
    static OBJcalamariCruiserHQAI *RS_create(int type) NAMED(OBJcalamariCruiserHQAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJcalamariCruiserHQAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct OBJimperialEscortCarrierAI : OBJimperialEscortCarrier, AIMOVE {
    AIfire weapon;
    TrackedAsteroid tracked_asteroids[2]; // the ones that its main guns shoot at
    float asteroid_time; // in seconds, until it looks for asteroids again

    OBJimperialEscortCarrierAI(int type) : OBJimperialEscortCarrier(type), AIMOVE(this) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_update();
    static OBJimperialEscortCarrierAI *RS_create(int type) NAMED(OBJimperialEscortCarrierAI__RS_create);
    virtual void RS_getTransform(Transform *result, int place);
    virtual AIMOVE *RS_getMove();
    virtual AIfire *RS_getMainWeapon();
    virtual float RS_getHitSpin();
};

// What the landing ship is doing.
enum {
    LANDING_SHIP_ON_ITS_WAY = 0,
    LANDING_SHIP_LANDS = 1,
    LANDING_SHIP_LANDED = 2,
    LANDING_SHIP_CLOSES = 3, // its doors
    LANDING_SHIP_RISES = 4,
    LANDING_SHIP_LEAVES = 5
};

// How far it is with an object that a script lets it take along.
enum {
    PICKUP_NONE = 0,
    PICKUP_COMES_BEHIND = 1, // the object flies to a place behind the ship
    PICKUP_COMES_ABOVE = 2, // then to one above it
    PICKUP_DOCKS = 3, // and gets nearer to that, turned like the ship
    PICKUP_CARRIED = 4,
    PICKUP_RELEASED = 5 // it rises for five seconds, and then flies on its own again
};

struct OBJimperialLandingShipAI : OBJimperialLandingShip, AIMOVE {
    unsigned char landing_state; // LANDING_SHIP_...
    float cargo_time; // seconds until it opens its doors while it lands; -1: that is now, -2: it has done so
    int leave_flag; // the number of the flag that makes it take off, or 0
    float braking_time; // these two are from its level data; below 0: it was on the ground at first
    float acceleration_time;
    float landing_place; // the distance on its line, or -1
    float way_speed; // the speed that it had before it landed; -1: it has that again
    float height;
    float height_speed; // how fast it goes down or up; at most 18
    float landed_time; // the seconds that it still stays there
    float flight_part; // 0 to 1: the position of part 0 of its model, which it has at 1 when it flies
    float doors[2]; // 0 to 1: how far each one is open; above 10: it waits until the time above 10 is over
    AIfire weapon;
    int pickup_handle; // the object that it takes along, or -1
    float pickup_time; // seconds since that was released
    unsigned char pickup_state; // PICKUP_...
    int sparks_handle; // the sparks that it has while an ion weapon has switched it off, or -1

    OBJimperialLandingShipAI(int type) : OBJimperialLandingShip(type), AIMOVE(this) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_update();
    static OBJimperialLandingShipAI *RS_create(int type) NAMED(OBJimperialLandingShipAI__RS_create);
    virtual int RS_isDoorOpen();
    virtual void RS_pickUpObject(int target, int bay);
    virtual void RS_releaseCargo(AIMOVE *cargo);
    virtual int RS_canBeIonDisabled();
    virtual AIMOVE *RS_getMove();
    virtual AIfire *RS_getMainWeapon();
    virtual float RS_getHitSpin();
    virtual int RS_getRoamingFlags();
    virtual float RS_getLineLookAhead();
    virtual float RS_getLeanSpeed();
    virtual int RS_ionDisabled(Message *message);
    virtual void RS_userEvent(unsigned int event, int number, float value);
};

// In state of AIMOVElander.
enum { LANDER_COMES = 0, LANDER_BRAKES = 1, LANDER_WAITS = 2, LANDER_LEAVES = 3 };

struct AIMOVElander : AIMOVE {
    int state; // see LANDER_...
    int leave_flag; // the number of the level's flag that lets it leave, or 0
    float braking_time; // in seconds; below 0: it stands at its place at first
    float drop_place; // where on its line it drops what it carries, or -1
    float way_speed; // of its path before it got slower
    float ramp_position; // 1 while it flies, 0 once it has got slower
    float drop_pitch; // these five as in L3DlanderBase
    float leave_pitch;
    float drop_pitch_time;
    float leave_pitch_time;
    float level_time;
    float turn_time_left; // until its nose has got where it goes to, in seconds; 0: it does not turn
    unsigned int drop_event;
    int ramp_part; // of its model
    int keeps_moving; // it only gets slower, and does not stop, if it may leave at once

    AIMOVElander(R3Object *object) : AIMOVE(object) {}
    // These are in imperial_lander.h.
    void RS_setUp(int braking_seconds, unsigned int new_drop_event, float new_drop_pitch, float new_leave_pitch, float new_drop_pitch_time,
        float new_leave_pitch_time, float new_level_time, unsigned int new_leave_flag, int has_box);
    void RS_openRamp(float seconds);
    virtual void RS_setRamp(int part, float position); // moves its ramp
    virtual void RS_dropCargo();
    virtual float RS_getHitSpin();
    void RS_setup(L3Dobject *l3d_lander, int braking_seconds, unsigned int drop_event, int unused, float drop_pitch, float leave_pitch, float drop_pitch_time, float leave_pitch_time, float level_time, unsigned int leave_flag, int has_box) NAMED(AIMOVElander__RS_setup);
    virtual void RS_aiUpdate(float seconds) NAMED(AIMOVElander__RS_update);
    virtual void RS_aiInit(void *record, int flags, int track_count) NAMED(AIMOVElander__RS_init);
};

struct OBJimperialLanderAI : OBJimperialLander, AIMOVElander {
    OBJimperialLanderAI(int type) : OBJimperialLander(type), AIMOVElander(this) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    static OBJimperialLanderAI *RS_create(int type) NAMED(OBJimperialLanderAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

struct AIMOVEaTSTLander : AIMOVElander {
    int box_handle; // the box with the AT-ST, or -1
    int cargo_handle; // the same at first
    float ramp_position; // these two from 0 to 1
    float ramp_target;
    AIfire gun;
    AIfire missiles;

    AIMOVEaTSTLander(R3Object *object) : AIMOVElander(object) {}
    virtual int RS_getCargo();
    virtual void RS_setRamp(int part, float position);
    virtual void RS_dropCargo();
    virtual void RS_aiInit(void *record, int flags, int track_count) NAMED(AIMOVEaTSTLander__RS_init);
    virtual void RS_aiUpdate(float seconds) NAMED(AIMOVEaTSTLander__RS_update);
};

struct OBJimperialATSTLanderAI : OBJimperialATSTLander, AIMOVEaTSTLander {
    OBJimperialATSTLanderAI(int type) : OBJimperialATSTLander(type), AIMOVEaTSTLander(this) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_update();
    static OBJimperialATSTLanderAI *RS_create(int type) NAMED(OBJimperialATSTLanderAI__RS_create);
    virtual int RS_handleMessage(Message *message);
};

// OBJimperialSubmarineAI::launcher_state.
enum { LAUNCHER_CLOSED = 0, LAUNCHER_OPENING = 1, LAUNCHER_OPEN = 2, LAUNCHER_CLOSING = 3 };

// OBJimperialSubmarineAI::dive_state.
enum { SUBMARINE_DIVING = 0, SUBMARINE_SUBMERGED = 1, SUBMARINE_RISING = 2, SUBMARINE_SURFACED = 3 };

struct OBJimperialSubmarineAI : OBJimperialSubmarine, AIMOVE {
    unsigned char dive_state; // see SUBMARINE_...
    unsigned char unk_241[0x244 - 0x241];
    float dive_time; // how long it still stays under water or up
    float height; // where it is
    int launcher_state; // see LAUNCHER_...
    float launcher_position; // how far its missile launcher has come out, 0 to 1
    float unk_254; // 0 again whenever launcher_state changes; nothing reads it
    AIfire weapon;

    OBJimperialSubmarineAI(int type) NAMED(OBJimperialSubmarineAI__ctor);
    virtual void RS_update();
    virtual float RS_getFlockLeaderHeight();
    static OBJimperialSubmarineAI *RS_create(int type) NAMED(OBJimperialSubmarineAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJimperialSubmarineAI__RS_initFromLevel);
    virtual int RS_getRoamingFlags();
    virtual float RS_getFlockMemberHeight();
    virtual AIMOVE *RS_getMove();
};

struct OBJcloudCarAI : OBJcloudCar, AIMOVE {
    AIfire weapon;

    OBJcloudCarAI(int type) : OBJcloudCar(type), AIMOVE(this) {}
    static OBJcloudCarAI *RS_create(int type) NAMED(OBJcloudCarAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJcloudCarAI__RS_initFromLevel);
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
    virtual AIfire *RS_getMainWeapon();
};

// A Falcon that stands and that a player can get into.
struct OBJstaticMilleniumFalconAI : OBJmilleniumFalcon, AI {
    int is_entered; // a player has got in: he gets it as his craft in the next update, and this object is removed

    OBJstaticMilleniumFalconAI(int type) : OBJmilleniumFalcon(type), AI(this) {}
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJstaticMilleniumFalconAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int number, float value);
};

// A tripod gun that stands in the level. A player who comes near can take it over.
struct OBJimperialTripodGunAI : OBJimperialTripodGun {
    int is_taken; // a player sits at it
    int player; // who can take it over now, or has done so; -1: nobody
    unsigned char near_players; // one bit for each player who is near
    int old_player_type; // what the player was before
    Transform old_transform; // and where
    L3DtripodGun *l3d_obj;

    OBJimperialTripodGunAI(int type) : OBJimperialTripodGun(type) {}
    void RS_initFromLevel(L3DtripodGun *l3d_obj) NAMED(OBJimperialTripodGunAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_delete();
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJimperialTripodGunAI__RS_load);
};
extern "C" void RS_tripodGunMount(OBJimperialTripodGunAI *gun); // the player who is near climbs on it
extern "C" void RS_tripodGunDismount(OBJimperialTripodGunAI *gun); // the player leaves it

struct OBJdeathStarGunAI : OBJdeathStarGun, AIturret {
    OBJdeathStarGunAI(int type) NAMED(OBJdeathStarGunAI__ctor);
    void RS_initFromLevel(L3DdeathStarGun *record) NAMED(OBJdeathStarGunAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
    static int RS_getSize(L3Dobject *l3d_obj, float *size) NAMED(OBJdeathStarGunAI__RS_getSize);
};

struct OBJdeathStar2TurretAI : OBJdeathStar2Turret, AIturret {
    OBJdeathStar2TurretAI(int type) NAMED(OBJdeathStar2TurretAI__ctor);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJdeathStar2TurretAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
    static int RS_getSize(L3Dobject *l3d_obj, float *size) NAMED(OBJdeathStar2TurretAI__RS_getSize);
};

struct OBJwaterPlanetTurretAI : OBJwaterPlanetTurret, AIturret {
    OBJwaterPlanetTurretAI(int type) NAMED(OBJwaterPlanetTurretAI__ctor);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJwaterPlanetTurretAI__RS_initFromLevel);
    virtual void RS_update();
    static int RS_getSize(L3Dobject *l3d_obj, float *size) NAMED(OBJwaterPlanetTurretAI__RS_getSize);
};

struct OBJsdIonCannonAI : OBJsdIonCannon, AIturret {
    OBJsdIonCannonAI(int type) NAMED(OBJsdIonCannonAI__ctor);
    virtual int RS_handleMessage(Message *message);
    static OBJsdIonCannonAI *RS_create(int type) NAMED(OBJsdIonCannonAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(void *record) NAMED(OBJsdIonCannonAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJrepublicGunshipWingGunAI : OBJrepublicGunshipWingGun, AIturret {
    OBJrepublicGunshipWingGunAI(int type) NAMED(OBJrepublicGunshipWingGunAI__ctor);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJrepublicGunshipWingGunAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJrepublicGunshipDoorGunAI : OBJrepublicGunshipDoorGun, AIturret {
    OBJrepublicGunshipDoorGunAI(int type) NAMED(OBJrepublicGunshipDoorGunAI__ctor);
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJrepublicGunshipDoorGunAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJbakuraStationGunAI : OBJbakuraStationGun, AIturret {
    OBJbakuraStationGunAI(int type) NAMED(OBJbakuraStationGunAI__ctor);
    virtual int RS_handleMessage(Message *message);
    static OBJbakuraStationGunAI *RS_create(int type) NAMED(OBJbakuraStationGunAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJbakuraStationGunAI__RS_initFromLevel);
    virtual void RS_update();
};

struct OBJsnowTrooperCharacter : OBJcharacter, WPNgenericTrooper {
    float upright_turn; // in radians: how far part 6 of his model turns against the roll of his body
    float distance_factor; // 1 at first; 0 while he falls down dead
    unsigned char unk_3ac[0x3b0 - 0x3ac];

    OBJsnowTrooperCharacter(int type) NAMED(OBJsnowTrooperCharacter__ctor);
    virtual void RS_update() NAMED(OBJsnowTrooperCharacter__RS_update);
    virtual void RS_init();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual int RS_destroyed(Message *message);
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual int RS_getDeathAnimation(Message *message);
    virtual int RS_getUsualDeathAnimation();
    virtual int RS_getHitAnimation(Message *message);
    virtual void RS_initLowAnimation();
    virtual void RS_initHighAnimation();
    virtual void RS_initSecondLowAnimation();
    virtual void RS_initSecondHighAnimation();
    virtual int RS_getAnimationKind();
    virtual int RS_getPicture();
    virtual float RS_getModelDistanceFactor();
    virtual void RS_makeWeapon();
    virtual void RS_aimAt(const Vec3 &point);
    virtual void RS_lookAngles(float yaw, float pitch);
    virtual void RS_getRootTransform(Transform *result);
    virtual void RS_free();
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_aimAngles(float yaw, float pitch);
};

extern "C" const char *const snowtrooper_high_animation_names[]; // the names of its animations, for the model with much detail

struct AIMOVEsnowTrooperCharacter : AIMOVEcharacter {
    AIMOVEsnowTrooperCharacter(R3Object *object) : AIMOVEcharacter(object) {}
    virtual OBJcharacter *RS_getCharacter();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJsnowTrooperCharacterAI : OBJsnowTrooperCharacter, AIMOVEsnowTrooperCharacter {
    AIfire weapon;

    OBJsnowTrooperCharacterAI(int type) : OBJsnowTrooperCharacter(type), AIMOVEsnowTrooperCharacter(this) {}
    void RS_initFromLevel(void *record) NAMED(OBJsnowTrooperCharacterAI__RS_initFromLevel);
    static OBJsnowTrooperCharacterAI *RS_create(int type) NAMED(OBJsnowTrooperCharacterAI__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual const char *RS_getLevelModelName();
    virtual const char *RS_getModelName();
    virtual int RS_handleMessage(Message *message);
};

struct OBJtaunTaunCharacter : OBJcharacter {
    OBJtaunTaunCharacter(int type) : OBJcharacter(type) {}
    virtual void RS_delete();
    virtual void RS_init();
    virtual void RS_showHit(Message *message);
    virtual void RS_update() NAMED(OBJtaunTaunCharacter__RS_update); // updates a tauntaun for one frame
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_free();
};

struct AIMOVEtaunTaunCharacter : AIMOVEcharacter {
    AIMOVEtaunTaunCharacter(R3Object *object) : AIMOVEcharacter(object) {}
    virtual OBJcharacter *RS_getCharacter();
};

struct OBJtaunTaunCharacterAI : OBJtaunTaunCharacter, AIMOVEtaunTaunCharacter {
    OBJtaunTaunCharacterAI(int type) : OBJtaunTaunCharacter(type), AIMOVEtaunTaunCharacter(this) {}
    static OBJtaunTaunCharacterAI *RS_create(int type) NAMED(OBJtaunTaunCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *record) NAMED(OBJtaunTaunCharacterAI__RS_initFromLevel);
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

extern "C" const int apc_gun_muzzles[1]; // the muzzle of its laser

struct WPNaPCslaveGun : OBJTurretWeapons {
    WPNaPCslaveGun() : OBJTurretWeapons(1, apc_gun_muzzles, 0, 1) {}
    virtual void RS_initWeapon(R3Object *owner) NAMED(WPNaPCslaveGun__RS_init);
};

// The trooper who sits at the gun on top of the APC.
struct OBJaPCturretTrooper : OBJsimpleAI, SIMAhandler {
    float part_values[4]; // for the first parts of his model, see TROOPER_AIM_SIDE
    float dead_time; // seconds since he has died, or below 0
    int gun_handle; // the OBJaPCslaveGun

    OBJaPCturretTrooper(int type) : OBJsimpleAI(type), SIMAhandler(this) {}
    virtual void RS_update();
    void RS_initFromLevel(L3Dobject *l3d_obj, R3Object *gun) NAMED(OBJaPCturretTrooper__RS_initFromLevel);
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual int RS_destroyObject(Message *message);
};

// The events of the trooper (RS_userEvent).
enum {
    TROOPER_AIM_SIDE = 0, // these three: value is the new one for this part
    TROOPER_AIM_UP = 1,
    TROOPER_STAND_UP = 2, // from 0 to 1 while he comes out
    TROOPER_POSE = 3 // passes all of them on to the model
};

// And of the gun and the APC.
enum {
    APC_GUN_START = 0, // the trooper comes out
    APC_GUN_STOP = 1 // he is dead
};

// What the gun does with its trooper.
enum {
    APC_GUN_CLOSED = 0,
    APC_GUN_OPENING = 1,
    APC_GUN_TROOPER_RISES = 2,
    APC_GUN_ACTIVE = 3,
    APC_GUN_TROOPER_DEAD = 4
};

// The gun on top of the APC.
struct OBJaPCslaveGun : OBJturret, AIturret, WPNaPCslaveGun {
    int apc_handle;
    int trooper_handle; // or -1
    unsigned char unk_364[0x368 - 0x364];
    unsigned char burst_size; // of its weapon, once the trooper is there
    int trooper_state; // see APC_GUN_CLOSED
    float state_time; // in seconds

    OBJaPCslaveGun(int type) : OBJturret(type), AIturret(this) {}
    void RS_initFromLevel(L3Dobject *l3d_obj, OBJaPCAI *apc) NAMED(OBJaPCslaveGun__RS_initFromLevel);
    int RS_updateOnApc() NAMED(OBJaPCslaveGun__RS_updateOnApc);
    static OBJaPCslaveGun *RS_create(int type) NAMED(OBJaPCslaveGun__RS_create);
    virtual void RS_delete();
    virtual void RS_setTurn(float angle);
    virtual void RS_setPitch(float angle);
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

// What the computer-controlled ships of many kinds have in common. AI_CLASS is the ship's own class, which is derived from this.
template <class AI_CLASS, class CRAFT, class MOVE>
struct OBJcraftAI : CRAFT, MOVE {
    AIfire weapon;

    OBJcraftAI(int type);
    virtual void RS_delete();
    virtual int RS_getWeaponKind(void *record); // the last parameter for AIfire::RS_set
    virtual void RS_update();
    virtual AIMOVE *RS_getMove();
};

typedef OBJimperialDrone<OBJcraft, WPNimperialDrone> ImperialDrone;
typedef OBJrepublicGunship<OBJcraft> RepublicGunship;
typedef OBJskiff<OBJcraft> Skiff;
typedef OBJsailBarge<OBJcraft> SailBarge;

struct OBJimperialDroneAI : OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE> {
    AIfire weapon;
    unsigned char unk_40c[0x410 - 0x40c];

    OBJimperialDroneAI(int type) : OBJcraftAI<OBJimperialDroneAI, ImperialDrone, AIMOVE>(type) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    void RS_initCraftAI(void *record) NAMED(OBJimperialDroneAI__RS_initCraftAI);
    static OBJimperialDroneAI *RS_create(int type) NAMED(OBJimperialDroneAI__RS_create);
};

struct WPNgunShipCtrlRocket : WPNCtrlRocket {
    int gunship_handle; // the gunship that it belongs to
    int side; // 1: it hangs under the left wing, 0: under the right one
    int skips_shot; // it leaves out the next shot

    // BUG (probably): index is the rocket's own, which nothing has set yet, not a parameter. So it keeps what was in the memory. Probably the number
    // of the weapon was meant, 0.
    WPNgunShipCtrlRocket(WPNbasic *weapons) : WPNCtrlRocket(weapons, index) {}
    void RS_setGunship(int gunship_handle, int side)
    {
        this->gunship_handle = gunship_handle;
        this->side = side;
        skips_shot = 1;
    }
    virtual int RS_fire();
};

// The missiles under a wing of the gunship.
struct OBJrepublicGunshipWingMissile : OBJsimpleAI, WPNbasic {
    int side; // 1: left, 0: right
    WPNgunShipCtrlRocket rocket;
    AIfire weapon;

    OBJrepublicGunshipWingMissile(int type) : OBJsimpleAI(type), rocket(this) {}
    void RS_setUpWeapons(int gunship_handle); // for RS_republicGunshipMissilesInit
    virtual WPNCtrlBase *RS_getWeapon(int index);
    virtual unsigned int RS_getWeaponCount();
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
};

extern "C" const int gunship_part_nodes[8]; // the nodes of the gunship where its parts are (OBJrepublicGunship::part_handles)

struct OBJrepublicGunshipAI : OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE> {
    float last_speed; // in the last frame
    float tilt; // in degrees: how far its nose is up or down, because it gets faster or slower
    int gun_count; // how many of its first six parts are left
    float missile_wait; // in seconds, until the missiles of one side can be fired again
    int missile_side; // the side that fires next, see WPNgunShipCtrlRocket::side
    unsigned char unk_28c[0x290 - 0x28c];

    OBJrepublicGunshipAI(int type) : OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE>(type) {}
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    int RS_takeTurn(int side); // for WPNgunShipCtrlRocket::RS_fire
    void RS_initCraftAI(void *record) NAMED(OBJrepublicGunshipAI__RS_initCraftAI); // sets up the ship, its AI and its weapon
    static OBJrepublicGunshipAI *RS_create(int type) NAMED(OBJrepublicGunshipAI__RS_create);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_update();
};

// What stands on an object that others can stand on, so that it can take them along.
struct StandOnBase {
    struct Slot {
        int object_handle; // or -1
        Vec3 place; // where that object stands
    };

    unsigned char unk_0; // 0; nothing reads it
    Slot slots[10];
    int unk_a4; // 0; nothing reads it

    StandOnBase() NAMED(StandOnBase__ctor);
    // takes everything on it along
    void RS_carryObjects(const Vec3 *old_place, float old_heading, const Transform *transform) NAMED(StandOnBase__RS_carryObjects);
    void RS_addObject(int object, const Vec3 *place) NAMED(StandOnBase__RS_addObject); // notes that an object stands on it; object: a handle
};

struct OBJelevatorPlatform : R3Object, SIMAhandler {
    OBJelevatorPlatform(int type) : R3Object(type), SIMAhandler(this) { object_flags |= OBJECT_IS_SIMPLE; }
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_showHit(Message *message);
};

// The platform of an elevator. A script of the level makes it go (RS_userEvent).
struct OBJelevatorPlatformAI : OBJelevatorPlatform, StandOnBase {
    L3DelevatorPlatform *l3d_platform; // its level data
    Vec3 start;
    Vec3 end;
    unsigned char is_moving;
    unsigned char has_stopped; // set when it stops, never read
    unsigned char has_end; // the level data has a place where it goes to
    float travel_time; // how many seconds it takes from start to end
    float time; // where it is on that way
    float direction; // 1: to the end, -1: back
    char other_model_name[128]; // the model that it gets when it starts to move, or an empty text

    OBJelevatorPlatformAI(int type) : OBJelevatorPlatform(type)
    {
        l3d_platform = 0;
        flags |= OBJECT_LOCKED;
    }

    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJelevatorPlatformAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_userEvent(unsigned int event, int number, float value);
    virtual void RS_delete();
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJelevatorPlatformAI__RS_load);
};

struct OBJskiffAI : OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>, StandOnBase {
    OBJskiffAI(int type) : OBJcraftAI<OBJskiffAI, Skiff, AIMOVE>(type) {}
    void RS_initCraftAI(void *record) NAMED(OBJskiffAI__RS_initCraftAI);
    static OBJskiffAI *RS_create(int type) NAMED(OBJskiffAI__RS_create);
    virtual void RS_update();
};

template <class BASE, class AI_PART>
struct OBJgenericMoving : BASE, AI_PART, StandOnBase {
    int wake_effect; // the handle of the wake that it leaves on the water, or -1

    OBJgenericMoving(int type);
    virtual void RS_initFromLevel(L3Dobject *l3d_obj);
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
    static OBJgenericMoving *RS_create(int type);
    virtual AI *RS_getAi();
    virtual void RS_delete();
    virtual void RS_showHit(Message *message);
    virtual int RS_destroyObject(Message *message);
    virtual L3Dobject *RS_getLevelData();
};

typedef OBJgenericMoving<OBJgeneric<R3Object>, AIMOVE> GenericMovingAI;

struct OBJskyHopperAI : OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE> {
    OBJskyHopperAI(int type) : OBJcraftAI<OBJskyHopperAI, OBJskyHopper, AIMOVE>(type) {}
    void RS_initCraftAI(void *record) NAMED(OBJskyHopperAI__RS_initCraftAI);
    static OBJskyHopperAI *RS_create(int type) NAMED(OBJskyHopperAI__RS_create);
};

struct OBJtieVaderAI : OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE> {
    OBJtieVaderAI(int type) : OBJcraftAI<OBJtieVaderAI, OBJtieVader, AIMOVE>(type) {}
    static OBJtieVaderAI *RS_create(int type) NAMED(OBJtieVaderAI__RS_create);
    void RS_initCraftAI(void *record) NAMED(OBJtieVaderAI__RS_initCraftAI);
    void RS_initFromLevel(void *record) NAMED(OBJtieVaderAI__RS_initFromLevel);
    virtual int RS_destroyObject(Message *message);
};

struct OBJtieHunterAI : OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE> {
    OBJtieHunterAI(int type) : OBJcraftAI<OBJtieHunterAI, OBJtieHunter, AIMOVE>(type) {}
    static OBJtieHunterAI *RS_create(int type) NAMED(OBJtieHunterAI__RS_create);
    void RS_initCraftAI(void *record) NAMED(OBJtieHunterAI__RS_initCraftAI);
    void RS_initFromLevel(void *record) NAMED(OBJtieHunterAI__RS_initFromLevel);
    virtual int RS_destroyObject(Message *message);
    virtual WINGbase *RS_getWings();
    virtual int RS_getWeaponKind(void *record);
};

struct OBJnSFAI : OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE> {
    OBJnSFAI(int type) : OBJcraftAI<OBJnSFAI, OBJnSF, AIMOVE>(type) {}
    void RS_initCraftAI(void *record) NAMED(OBJnSFAI__RS_initCraftAI);
    static OBJnSFAI *RS_create(int type) NAMED(OBJnSFAI__RS_create);
};

struct OBJjSFAI : OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE> {
    OBJjSFAI(int type) : OBJcraftAI<OBJjSFAI, OBJjSF, AIMOVE>(type) {}
    void RS_initCraftAI(void *record) NAMED(OBJjSFAI__RS_initCraftAI);
    static OBJjSFAI *RS_create(int type) NAMED(OBJjSFAI__RS_create);
};

struct OBJseekerBallAI : OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE> {
    OBJseekerBallAI(int type) : OBJcraftAI<OBJseekerBallAI, OBJseekerBall, AIMOVE>(type) {}
    void RS_initCraftAI(void *record) NAMED(OBJseekerBallAI__RS_initCraftAI); // the version that all ships share
    static OBJseekerBallAI *RS_create(int type) NAMED(OBJseekerBallAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJseekerBallAI__RS_initFromLevel);
};

struct OBJsailBargeAI : OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE> {
    int passenger_count; // how many want to get in now
    float door_position; // 0: closed, 1: open
    float door_target;
    unsigned char unk_284[0x288 - 0x284];

    OBJsailBargeAI(int type) : OBJcraftAI<OBJsailBargeAI, SailBarge, AIMOVE>(type) {}
    void RS_initCraftAI(void *record) NAMED(OBJsailBargeAI__RS_initCraftAI);
    static OBJsailBargeAI *RS_create(int type) NAMED(OBJsailBargeAI__RS_create);
    virtual void RS_init();
    virtual void RS_getTransform(Transform *result, int place);
    virtual void RS_getPassengerStart(Vec3 *place, int squad_place);
    virtual void RS_getBoardingPlace(Vec3 *place, int squad_place);
    virtual void RS_startBoarding();
    virtual void RS_endBoarding();
    virtual int RS_handleMessage(Message *message);
    virtual int RS_isDoorOpen();
    virtual void RS_update();
};

struct OBJLukeLaser : WPNCtrlLaser {
    int fire_mode;
    int muzzle_handle; // the object whose muzzle it uses, or -1
    int next_muzzle;

    OBJLukeLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    void RS_setMuzzleHandle(int handle)
    {
        muzzle_handle = handle;
        next_muzzle = 0;
    }
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJLukeWeapons : WPNbasic {
    OBJLukeLaser laser;
    WPNCtrlGrenade grenade;

    OBJLukeWeapons() : laser(this, 0), grenade(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJLukeWeapons__RS_init);
};

struct OBJtaunTaunLukeCharacter : OBJcharacter, OBJLukeWeapons {
    int is_inside_view; // only for a player: he looks out of the eyes of Luke
    unsigned char has_no_aim; // 1 for one that the computer controls: his model does not show where he aims

    OBJtaunTaunLukeCharacter(int type) : OBJcharacter(type) {}
    static OBJtaunTaunLukeCharacter *RS_create(int type) NAMED(OBJtaunTaunLukeCharacter__RS_create);
    virtual void RS_delete();
    // gives him the model, the animations and the weapon that he has as a player
    void RS_initForPlayer() NAMED(OBJtaunTaunLukeCharacter__RS_initForPlayer);
    void RS_initWithAnimations(const char *const *names, int clips, const char *class_name) NAMED(OBJtaunTaunLukeCharacter__RS_initWithAnimations);
    virtual void RS_showHit(Message *message);
    virtual void RS_update() NAMED(OBJtaunTaunLukeCharacter__RS_update); // for one frame
    virtual int RS_getFootNode(int foot);
    virtual void RS_leaveFootprint(int foot, int is_down);
    virtual int RS_getStandAnimation();
    virtual int RS_getWalkAnimation();
    virtual int RS_getRunAnimation();
    virtual int RS_getMoveAnimation(int *flags);
    virtual void RS_startAiming();
    virtual void RS_aimAt(const Vec3 &point);
    virtual void RS_lookAngles(float yaw, float pitch);
    virtual void RS_setMuzzleObject(int handle);
    void RS_free() NAMED(OBJtaunTaunLukeCharacter__RS_free); // takes the model and the weapons away again
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual int RS_getDeathAnimation(Message *message);
    virtual const char *const *RS_getAnimationNames();
    virtual void RS_aimAngles(float yaw, float pitch);
};

struct AIMOVEtaunTaunLukeCharacter : AIMOVEcharacter {
    unsigned char is_jumping; // the next three only matter then
    float jump_height; // how high he is now
    float jump_speed; // upwards
    float jump_acceleration;

    AIMOVEtaunTaunLukeCharacter(R3Object *object) : AIMOVEcharacter(object) {}
    virtual void RS_jumpToPlace(const Vec3 *place, float gravity);
    virtual OBJcharacter *RS_getCharacter();
    virtual AIfire *RS_getMainWeapon();
};

struct OBJtaunTaunLukeCharacterAI : OBJtaunTaunLukeCharacter, AIMOVEtaunTaunLukeCharacter {
    AIfire weapon;

    OBJtaunTaunLukeCharacterAI(int type) NAMED(OBJtaunTaunLukeCharacterAI__ctor);
    virtual void RS_update();
    static OBJtaunTaunLukeCharacterAI *RS_create(int type) NAMED(OBJtaunTaunLukeCharacterAI__RS_create);
    virtual void RS_delete();
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJtaunTaunLukeCharacterAI__RS_initFromLevel);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_startAiming();
    virtual void RS_aimAt(const Vec3 &point);
};

template <class CHARACTER, class WEAPONS>
struct OBJlukeCharacterIK : CHARACTER, WEAPONS {
    OBJlukeCharacterIK(int type);
    virtual void RS_init();
    virtual void RS_free();
    virtual int RS_isMovedByAnimation(unsigned char animation);
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int kind);
    virtual void RS_leaveFootprint(int foot, int is_down);
    virtual void RS_setMuzzleObject(int handle);
};

typedef OBJlukeCharacterIK<OBJcharacterType2, OBJLukeWeapons> LukeCharacter;

struct OBJLeiaLaser : WPNCtrlLaser {
    int fire_mode;
    int muzzle_handle; // the object whose muzzle it uses, or -1
    int next_muzzle;

    OBJLeiaLaser(WPNbasic *weapons, int index) : WPNCtrlLaser(weapons, index) {}
    virtual void RS_setOwner(R3Object *owner); virtual void RS_resetSettings(int unused); virtual int RS_fire();
    virtual void RS_setFireMode(int fire_mode);
};

struct OBJLeiaWeapons : WPNbasic {
    OBJLeiaLaser laser;
    WPNCtrlGrenade grenade;

    OBJLeiaWeapons() : laser(this, 0), grenade(this, 1) {}
    virtual int RS_fireWeapon(int index); virtual WPNCtrlBase *RS_getWeapon(int index); virtual unsigned int RS_getWeaponCount();
    virtual void RS_initWeapons(R3Object *owner) NAMED(OBJLeiaWeapons__RS_init);
};

template <class CHARACTER, class WEAPONS>
struct OBJleiaCharacterIK : CHARACTER, WEAPONS {
    OBJleiaCharacterIK(int type);
    virtual const char *const *RS_getAnimationNames();
    virtual const char *const *RS_getAiAnimationNames();
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual void RS_init();
    virtual void RS_free();
    virtual void RS_update();
    virtual void RS_playFootstep(int foot, int unused, int is_down);
    virtual void RS_setMuzzleObject(int handle);
    virtual const NodeNames *RS_getParts();
};

typedef OBJleiaCharacterIK<OBJcharacterType2, OBJLeiaWeapons> LeiaCharacter;

// Told when a laser comes near.
struct WPNLaserProximityNotify {
    WPNLaserProximityNotify *next; // all of them are in a list (first_laser_proximity_notify)
    WPNLaserProximityNotify *previous;
    Vec3 center; // a point near the object, set by LightSaber::RS_setPlace
    float radius; // around that point

    WPNLaserProximityNotify() : next(0), previous(0) {}
    // position and direction of the laser, how long it is, its speed and who fired it. Returns where it stops the laser, or 0.
    virtual const GroundHit *RS_onLaserNear(const Vec3 &position, const Vec3 &direction, float length, float speed, int owner_handle);
};

struct LightSaber : protected WPNLaserProximityNotify {
    // What RS_onLaserNear was told.
    struct Notice {
        Vec3 position; // where the laser is
        Vec3 direction; // which way it flies
        float length; // its length
    };

    unsigned char is_blocking; // 1: it stops lasers
    unsigned char next_is_blocking; // what is_blocking is to become in the next frame; 3: it stays as it is
    unsigned char is_in_pose; // 1: it is moved to where a laser will come (RS_saberBlockChoosePose)
    unsigned char notice_count; // since the last frame
    unsigned char stop_count; // how many times in a row RS_saberBlockStop was called; the second time ends it
    OBJcharacter *owner;
    Notice notices[10];

    LightSaber(OBJcharacter *character) NAMED(LightSaber__ctor);
    void RS_updateInHand(OBJcharacter *character) NAMED(LightSaber__RS_update); // for one frame, for the character that holds it
    void RS_setPlace(const Transform *transform) NAMED(LightSaber__RS_setPlace); // sets center: a little ahead of the character and above it
    virtual const GroundHit *RS_onLaserNear(const Vec3 &position, const Vec3 &direction, float length, float speed, int owner_handle) NAMED(LightSaber__RS_onLaserNear);
};

// How Luke holds the light saber in one of the animations with which he stops a laser: two places on the blade, from his own position.
struct SaberPose {
    Vec3 start;
    Vec3 end;
};

enum { SABER_POSES = 11, SABER_FIRST_BLOCK = 7 }; // the first of the strikes that belong to them

extern "C" {
extern const SaberPose saber_block_poses[SABER_POSES];
void RS_laserProximityAdd(WPNLaserProximityNotify *notify); // puts it into the list of those that are told of lasers
void RS_laserProximityRemove(WPNLaserProximityNotify *notify); // takes it out again
void RS_saberBlockChoosePose(LightSaber *saber, OBJcharacter *character); // moves it to where a laser will come
// How near two lines come to each other. a_time and b_time get where that is: how many times the way from the start.
float RS_linesFindNearest(const Vec3 &a_start, const Vec3 &a_way, const Vec3 &b_start, Vec3 b_way, float &a_time, float &b_time);
// The same for two parts of lines: from the start up to a_end and b_end times the way.
float RS_lineSegmentsFindNearest(const Vec3 &a_start, const Vec3 &a_way, const Vec3 &b_start, Vec3 b_way, float &a_time, float &b_time, float a_end, float b_end);
}

template <class CHARACTER>
struct OBJlukeSnowSpeederCharacterIK : CHARACTER {
    OBJlukeSnowSpeederCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeEndorCharacterIK : CHARACTER {
    OBJlukeEndorCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeStormTrooperCharacterIK : CHARACTER {
    OBJlukeStormTrooperCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeStormTrooperNHCharacterIK : CHARACTER {
    OBJlukeStormTrooperNHCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeFarmboyCharacterIK : CHARACTER {
    OBJlukeFarmboyCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeFarmboyRegBeltCharacterIK : CHARACTER {
    OBJlukeFarmboyRegBeltCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeYavinCharacterIK : CHARACTER {
    OBJlukeYavinCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeDantooineCharacterIK : CHARACTER {
    OBJlukeDantooineCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeRalltiirCharacterIK : CHARACTER {
    OBJlukeRalltiirCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukePilotCharacterIK : CHARACTER {
    OBJlukePilotCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJwedgeCharacterIK : CHARACTER {
    OBJwedgeCharacterIK(int type);
    virtual ~OBJwedgeCharacterIK();
};

template <class CHARACTER>
struct OBJsarkliCharacterIK : CHARACTER {
    OBJsarkliCharacterIK(int type);
    virtual ~OBJsarkliCharacterIK();
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual const char *const *RS_getAnimationNames();
};

template <class CHARACTER>
struct OBJlukeDagobahCharacterIK : CHARACTER, LightSaber {
    OBJlukeDagobahCharacterIK(int type) : CHARACTER(type), LightSaber(this) {}
    virtual LightSaber *RS_getSaberBlock();
};

template <class CHARACTER>
struct OBJlukeEndorJediCharacterIK : CHARACTER, LightSaber {
    OBJlukeEndorJediCharacterIK(int type) : CHARACTER(type), LightSaber(this) {}
    virtual LightSaber *RS_getSaberBlock();
};

template <class CHARACTER>
struct OBJlukeJediCharacterIK : CHARACTER, LightSaber {
    OBJlukeJediCharacterIK(int type) : CHARACTER(type), LightSaber(this) {}
    virtual LightSaber *RS_getSaberBlock();
};

template <class CHARACTER>
struct OBJleiaBespinCharacterIK : CHARACTER {
    OBJleiaBespinCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJleiaDS1CharacterIK : CHARACTER {
    OBJleiaDS1CharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJleiaSlaveCharacterIK : CHARACTER {
    OBJleiaSlaveCharacterIK(int type) : CHARACTER(type) {}
    virtual ~OBJleiaSlaveCharacterIK();
};

template <class CHARACTER, class MOVE>
struct OBJleiaCharacterIKAI : CHARACTER, MOVE {
    OBJleiaCharacterIKAI(int type) : CHARACTER(type), MOVE(this) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual const char *const *RS_getAnimationNames();
    AIMOVE *RS_getAi();
    static OBJleiaCharacterIKAI *RS_create(int type);
    void RS_initFromLevel(void *record);
};

typedef OBJleiaCharacterIKAI<LeiaCharacter, AIMOVEcharacter> LeiaCharacterAI;
typedef OBJleiaCharacterIKAI<OBJleiaDS1CharacterIK<LeiaCharacter>, AIMOVEcharacter> LeiaDS1CharacterAI;
typedef OBJleiaCharacterIKAI<OBJleiaSlaveCharacterIK<LeiaCharacter>, AIMOVEcharacter> LeiaSlaveCharacterAI;
typedef OBJleiaCharacterIKAI<OBJleiaBespinCharacterIK<LeiaCharacter>, AIMOVEcharacter> LeiaBespinCharacterAI;

extern "C" {

// Gives an object that moves by itself the AI for roaming. is_roaming: that one moves it from now on.
inline void RS_wake(AIMOVE *move, int is_roaming)
{
    move->free_roaming = new AIMOVEfreeRoaming(move);
    if (is_roaming)
        move->control = 1;
}

// Lets something follow a line from now on. start: where it begins, 0 to 1 as a part of the length; max_lean: in degrees.
int RS_pathSetLine(Path *path, L3Dline *l3d_line, float speed, float start, float unused_1, float unused_2, float max_lean, float lean_factor);
int RS_doorSetLocked(OBJdoor *door, int is_locked); // locks or unlocks a door; always returns 1
void RS_pathWaitForFlag(Path *path, int flag, float unused); // stops on it until this flag of the level is set; nothing if it is set already
void RS_aiMoveWake(AIMOVE *move, int is_roaming); // makes free_roaming; is_roaming: starts it too
// mode 0: time is in seconds; mode 1: it is a distance along the path instead.
void RS_pathSetSpeedTarget(Path *path, float speed, float time, int mode);
void RS_characterLoadModel(OBJcharacter *character); // gives it its model, unless it has it already, and the weapon in its hand
extern const NodeNames blockade_runner_node_names; // for a blockade runner
extern const NodeNames bakura_missile_tower_node_names; // for a missile tower on Bakura
extern const NodeNames calamari_cruiser_node_names; // for a Mon Calamari cruiser
extern const NodeNames calamari_headquarters_node_names; // for the one that is the rebels' headquarters
extern const char *const type1_animation_names[TYPE1_COUNT][30]; // the names of the animations of an OBJcharacterType1, by its weapon_grip

extern float medium_jump_button; // a character jumps higher from this strength on,
extern float high_jump_button; // and as high as it can from this one on
extern float low_jump_speed; // the speeds for these three heights
extern float medium_jump_speed;
extern float high_jump_speed;
extern float jump_acceleration_start; // rise_acceleration of a character when it jumps
void RS_characterLoadPictures(OBJcharacter *character); // reads the pictures that stand for its model from far away, unless they are there already
void RS_characterPlayLandingSound(OBJcharacter *character); // the sound when it comes down after a jump
void OBJtrooperCharacter__RS_free(TrooperCharacter *character); // releases a trooper's weapons and what all characters have
void OBJtrooperCharacter__RS_update(TrooperCharacter *character); // updates a trooper for one frame
void OBJtrooperCharacter__RS_init(TrooperCharacter *character); // sets up what all troopers share, with their weapons
void RS_characterRemoveModel(OBJcharacter *character); // takes its model away until it is needed again
void RS_characterShowPicture(OBJcharacter *character); // from now on a picture stands for its model, in place of what stood for it before
void RS_characterHidePicture(OBJcharacter *character); // nothing stands for its model any more
void RS_characterUpdateAnimationVelocity(OBJcharacter *character); // works out animation_velocity: how its animation moves it in this frame
extern unsigned char is_yoda_updating; // set while the Yoda of the computer is updated; nothing reads it
void RS_characterStepCallback(AnimEvent *event); // a step of a character: its sound, and its footprint when the foot comes down
void RS_landingShipOpenDoors(OBJimperialLandingShipAI *ship); // moves the doors of the landing ship on while they open
void RS_landingShipSetFlightPart(OBJimperialLandingShipAI *ship, float value); // moves part 0 of its model: value goes from 0 up to way_speed
extern const int escort_carrier_gun_nodes[6]; // the nodes of the model of the escort carrier where its guns are
ObjectTreeItem *RS_collideAddObject(R3Object *object); // puts an object into the search for hits; gives what its tree_item is to be
enum { NO_WAYPOINT = 0xffff }; // in place of the number of a waypoint

// flags of a WaypointLink.
enum { WAYPOINT_LINK_JUMP = 1 }; // a bot jumps from the one waypoint to the other

// A way from a waypoint to another one.
struct WaypointLink {
    short waypoint; // where it leads to
    short flags; // see WAYPOINT_LINK_JUMP
    float distance;
};

// A point that objects go by when they roam.
struct Waypoint {
    Vec3 position;
    unsigned char flags; // see WAYPOINT_FREE
    unsigned char search_state; // of the last search that has seen it: see waypoint_search_mark
    u16 link_count;
    WaypointLink *links;
};

// A list of waypoints in the level data, to go along.
struct WaypointPath {
    short count;
    short *waypoints;
};

// A place that the search for a route still has to look at. It keeps them in a heap: the one with the lowest sum of the two costs is
// the first, place / 2 is above place; place 0 stays below all others.
struct RouteEntry {
    u16 waypoint;
    u16 previous; // the waypoint before it on the way
    short cost; // the length of the way so far
    short estimate; // how far it still is, at least
};

extern Waypoint *ai_waypoints; // all waypoints of the level
extern u16 ai_waypoint_count; // how many there are
extern WaypointPath *ai_waypoint_paths; // all waypoint paths of the level, or 0
extern u16 ai_waypoint_path_count; // how many there are
extern unsigned char *waypoint_nets; // for each waypoint: which net it belongs to; no link leads from one net to another
extern unsigned char waypoint_search_mark; // goes up for each search. In search_state stands this plus SEARCH_WAITING or SEARCH_DONE (aiWayPoint.cpp)
extern u16 *jump_waypoints; // the waypoints that bots jump from: those with a link that is a WAYPOINT_LINK_JUMP
extern unsigned char jump_waypoint_count; // how many of those there are

// Lists of the waypoints in one net, made when they are needed (RS_waypointNetGet).
enum {
    MAX_WAYPOINT_LISTS = 25
};

void RS_waypointsInit(); // sets up the waypoints when a level starts
void RS_waypointsFree(); // frees what was worked out about them

extern u16 *net_waypoints[MAX_WAYPOINT_LISTS]; // the waypoints of each list, or 0
extern u16 net_waypoint_counts[MAX_WAYPOINT_LISTS]; // how many there are
extern unsigned char net_waypoint_nets[MAX_WAYPOINT_LISTS]; // which net it is

// The place of a waypoint, by its number in ai_waypoints.
inline Vec3 RS_waypointPosition(int waypoint)
{
    const Waypoint *point = &ai_waypoints[waypoint];
    Vec3 position;
    position.u.values[0] = point->position.u.values[0];
    position.u.values[1] = point->position.u.values[1];
    position.u.values[2] = point->position.u.values[2];
    return position;
}

void RS_waypointHeapAdd(RouteEntry *heap, int *count, int waypoint, int previous, int cost, int estimate); // adds an entry
void RS_waypointHeapTake(RouteEntry *heap, int *count, RouteEntry *result); // takes the first one out
void RS_waypointHeapMoveUp(RouteEntry *heap, int count, u16 waypoint, int previous, int cost); // a shorter way to this waypoint has been found
// Finds the shortest route between two waypoints and returns whether there is one. route: gets its first waypoints, at most max_count,
// without the one that it starts from. flags: the ones that every waypoint on it needs. place: if it is not 0, it gets the waypoint
// on the route that is this distance away from the target, and rest how much farther than that it is.
int RS_waypointFindRoute(int from, int to, u16 *route, int max_count, int flags, float distance, u16 *place, float *rest);
float RS_vec3LargestDifference(const Vec3 *a, const Vec3 *b); // how far apart they are at least: the biggest of the three differences
float RS_waypointDistance(const Vec3 *position, int waypoint); // how far away the waypoint is
int RS_waypointHasLink(int from, int to, int flags); // whether a link with these flags leads from one waypoint to the other
void RS_pathLineGetPosition(PathLine *line, Vec3 *result); // where the line is now, in the level
void RS_areaRandomPlace(AIMOVEfreeRoaming *roaming, L3Dobject *area, Vec3 *result); // a random place in an area
void RS_flockMergeInto(OBJflock *flock, OBJflock *other); // moves its members to another flock and removes it
Vec3 RS_waypointGetPosition(int waypoint); // where the waypoint is
u16 RS_waypointFindNearest(const Vec3 *position, int flags, float max_distance); // the nearest waypoint with these flags; NO_WAYPOINT: none
// Finds a route from where the object is to a waypoint. distance, place, rest: as for RS_waypointFindRoute. Returns 0 if there is none.
int RS_roamFindRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route, float distance, u16 *place, float *rest);
// Goes on along a route: result gets the place to go to now. Returns 1 when it has reached the last waypoint.
int RS_roamAdvanceRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route, Vec3 *result);
void RS_botsHearHit(const HitNews *news); // tells the bots with GRP_BOT_HEARING that are near enough, at most 20
void RS_botHearHit(BotHitNews *hit_news, const HitNews *news); // tells one
void RS_botForgetHit(BotHitNews *hit_news); // it is not new any more
int RS_botGetHeardHit(const BotHitNews *hit_news, HitNews *result); // gets it if it is new; returns whether it is
void RS_botChangeState(AIbot *bot, int state); // ends the state that it is in and starts another one
int RS_flocksTakeLandscapeHit(const Message *message); // a hit on the landscape: damages the flocks near it
int RS_flockCanGo(OBJflock *flock); // whether it still waits or may go on
void RS_flockSortMembers(OBJflock *flock); // sorts the members
void RS_flockUpdateBox(OBJflock *flock); // finds the box around all members
void RS_flockRemoveMemberObjects(OBJflock *flock); // takes the objects of all members but the leader away
void RS_flockHideMembers(OBJflock *flock); // hides the objects of all members
void RS_flockShowMembers(OBJflock *flock); // shows them again
void RS_roamLeadFlockAttack(AIMOVEfreeRoaming *roaming, float width); // the leader of a flock attacks, for one frame; width: of the flock
// Moves an object towards a place: through the air, and on the ground. flags: see FLOCK_MOVE_...; member: 0 for the leader.
void RS_roamMoveInFlockFlying(AIMOVEfreeRoaming *roaming, int flags, int member, float x, float y, float z, float seconds, float high_speed, float low_speed,
    float turn_speed, float acceleration, float heading);
void RS_roamMoveInFlockOnGround(AIMOVEfreeRoaming *roaming, int flags, int member, int *is_leader_blocked, float x, float z, float seconds, float high_speed, float low_speed,
    float turn_speed, float acceleration, float heading);
// Gives the place where a member of a flock should be. result_matrix and front_transform get where the member in front of it is; both may be 0.
void RS_flockGetMemberPlace(OBJflock *flock, float *x, float *y, float *z, int member, AIMOVE *move, int formation, MatrixValue *result_matrix,
    Transform *front_transform);
int RS_flockCreateMembers(OBJflock *flock, int is_leader); // makes the object of the leader, or those of all others
void RS_flockPlaceMember(OBJflock *flock, int member, R3Object *object); // puts one at its place in the formation
void RS_flockSetLeaderSpeeds(OBJflock *flock); // gives the leader the turn speed, the highest speed and the acceleration of the flock
int RS_flockGetFrontMember(const OBJflock *flock, int member, int formation); // which other member flies in front of this one; 0: the leader
void RS_roamChangeAreaPlace(AIMOVEfreeRoaming *roaming, L3Dobject *area); // counts down until it goes to another place in an area; 0: its own one
Transform *RS_flockGetFrontTransform(const OBJflock *flock, int member, int formation, int *result); // where the member is that this one follows, or 0; result: its number, may be 0
int RS_botAddCommand(AIbot *bot, int place, int is_once, int kind); // adds a command and returns where it is in the list
void RS_botAddWanderCommand(AIbot *bot, int place, int is_once); // adds BOT_COMMAND_WANDER
void RS_botAddRunAwayCommand(AIbot *bot, int place, int is_once); // adds BOT_COMMAND_RUN_AWAY
void RS_botAddFollowRouteCommand(AIbot *bot, int place, int is_once, int waypoint); // adds BOT_COMMAND_FOLLOW_ROUTE
void RS_botAddGoToWaypointCommand(AIbot *bot, int place, int is_once, int waypoint); // adds BOT_COMMAND_GO_TO_WAYPOINT
void RS_botAddGuardCommand(AIbot *bot, int place, int is_once, int object_id); // adds BOT_COMMAND_GUARD
void RS_botAddStandAtWaypointCommand(AIbot *bot, int place, int is_once, int waypoint, int look_at); // adds BOT_COMMAND_STAND_AT_WAYPOINT
void RS_botAddFaceObjectCommand(AIbot *bot, int place, int is_once, int object_id, int unk_2); // adds BOT_COMMAND_FACE_OBJECT; nothing looks at unk_2
void RS_botAddFollowPathCommand(AIbot *bot, int place, int is_once, int path, int mode); // adds BOT_COMMAND_FOLLOW_PATH
void RS_botAddFollowObjectCommand(AIbot *bot, int place, int is_once, int object_id, float side, float ahead); // adds BOT_COMMAND_FOLLOW_OBJECT
void RS_botAddSetCoverCommand(AIbot *bot, int place, int is_once, int list, int flag, int is_set); // adds BOT_COMMAND_SET_COVER
void RS_botAddKeepFormationCommand(AIbot *bot, int place, int is_once); // adds BOT_COMMAND_KEEP_FORMATION
void RS_botRemoveCommandByNumber(AIbot *bot, int number); // removes a command by its place on the list; the first one is 1
void RS_botClearCommands(AIbot *bot); // removes all commands but the last one
void RS_botReplaceFollowedObject(AIbot *bot, int old_object, int new_object); // follows another object instead of this one, whenever it would follow that
AIbot *RS_botGetSquadLeader(AIbot *bot); // the leader of its squad, or itself if it has none
void RS_botTakeOver(AIbot *bot, AIbot *other); // takes the place of another one: goes on with what that one does, and gets its commands
float RS_botGetFireDelay(AIbot *bot); // seconds that it waits after a few shots until it fires again
void RS_botLoseCourage(AIbot *bot, float amount); // takes this much off its courage; below 0: gives it back
void RS_coverSetLimits(int list, int max_losses, float recovery); // changes a CoverList
void RS_coverFreeLists(); // removes the places of all cover lists
void RS_botTargetsClear(BotTargets *targets); // removes all targets
void RS_botTargetsSetDefault(BotTargets *targets, AIbot *bot); // sets the usual targets for the side that it is on
void RS_botTargetsAddType(BotTargets *targets, int object_type, int priority); // lets it attack all objects of a type
int RS_botTargetsGetTypeRank(BotTargets *targets, int object_type); // where a type stands among those that it attacks: the smaller, the earlier
void RS_botTargetsRemoveType(BotTargets *targets, int object_type); // does not attack objects of this type any more
void RS_botTargetsAddObject(BotTargets *targets, int object, int priority); // lets it attack one object
void RS_botTargetsRemoveObject(BotTargets *targets, int object); // does not attack this one any more
void RS_botTargetsInit(BotTargets *targets, AIbot *bot); // sets them up for a new bot
void fn_7F4CAFD4(); // does nothing
void RS_botsInit(); // sets up what all bots share when a level starts
void RS_coverForgetLosses(float seconds); // lets the losses at places for taking cover be forgotten
void RS_botCheckViewBlock(AIbot *bot, const Transform *transform); // lets it get out of the view if it hides the player from the camera
void RS_botJumpTo(AIbot *bot, Transform *transform, const Vec3 *place); // jumps to a place
void RS_coverSetWaypoint(int waypoint, int list, int number); // puts a waypoint into a cover list; number: its place there, the first one is 1
void RS_botAddTargetObjectCommand(AIbot *bot, int place, int is_once, int action, int object, int priority); // adds BOT_COMMAND_SET_TARGETS for one object,
void RS_botAddTargetGroupCommand(AIbot *bot, int place, int is_once, int action, int group, int priority); // for a group of them
void RS_botAddRemoveTargetsCommand(AIbot *bot, int place, int is_once); // and to remove all
// The others that only scripts use: BOT_COMMAND_WAIT, _REMOVE_BY_FLAG, _REMOVE_BY_COUNTER, _WATCH_PLAYER, _SEND_MESSAGE, _SET_CROUCHING, _SET_FLAG,
// _SET_NUMBER and _CHANGE_COUNTER. The message of _SEND_MESSAGE is always MESSAGE_FROM_SCRIPT, whatever the parameter is.
void RS_botAddWaitCommand(AIbot *bot, int place, int is_once, float time);
void RS_botAddRemoveByFlagCommand(AIbot *bot, int place, int is_once, int command_id, int flag, int is_set);
void RS_botAddRemoveByCounterCommand(AIbot *bot, int place, int is_once, int command_id, int counter, int comparison, int value);
void RS_botAddWatchPlayerCommand(AIbot *bot, int place, int is_once, int command_id, int counter, int distance);
void RS_botAddSendMessageCommand(AIbot *bot, int place, int is_once, int message);
void RS_botAddSetCrouchingCommand(AIbot *bot, int place, int is_once, int crouching);
void RS_botAddSetFlagCommand(AIbot *bot, int place, int is_once, int is_cleared, int flag);
void RS_botAddSetNumberCommand(AIbot *bot, int place, int is_once, int kind, float value);
void RS_botAddChangeCounterCommand(AIbot *bot, int place, int is_once, int is_subtracted, int amount, int counter);
int RS_botStartGiveWay(AIbot *bot); // starts BOT_GIVE_WAY
int RS_triangleGetRow(int place); // the row in a triangle that this place is in: see triangle_rows
int RS_squadGetPlaceAhead(BotSquad *squad, int place, int formation); // the one that a member of the squad goes after, by its place in members
float RS_objectGetCourageLoss(const L3Dobject *l3d_obj); // how much courage the bots near an object lose when it is destroyed
void RS_botSetCompanionSide(AIbot *bot, int side); // which of the two places next to its player it takes, 0 or 1
void RS_botGetCompanionDistances(AIbot *bot, float *distances); // how far away it is from the two places next to its player
int RS_sphereInAnyView(const Vec3 *center, float radius); // whether a sphere is in any view
// Turns towards a heading for one frame, without walking; as RS_botTurnTo.
float RS_botTurnToHeading(AIbot *bot, Transform *transform, float heading, float *last_heading);
void RS_botRemoveCommandById(AIbot *bot, int id); // removes the command with this id
void RS_botRemoveCommand(AIbot *bot, int index); // removes a command; if it was the one that it follows, it starts the next one
void RS_botStartCommand(AIbot *bot, int index); // starts a command, or the first one after it that can be started
void RS_botForgetObject(AIbot *bot, int handle); // forgets an object
void RS_botTargetsForgetObject(BotTargets *targets, int handle); // the same for what it shoots at
void RS_botJoinAttackWave(AIbot *bot, const L3Dspawner *spawner); // joins the attack wave of the spawner, if that has one
void RS_aiAddWeapon(AI *ai, AIfire *weapon); // adds a weapon: what AI's RS_addWeapon does
void RS_objectSetRadarColor(int handle, int group); // puts an object into group 0 to 3 of the level data, or into none; the script command RS_scriptSetRadarColor uses it
void RS_aiSetTargetKind(AI *ai, int is_added, int kind); // what AI's RS_setTargetKind does
void RS_aiSetRadarColor(AI *ai, int group); // RS_objectSetRadarColor for the object of an AI
void RS_objectChangeSide(int handle, int side); // an object changes to another side
extern unsigned char ai_modes_by_l3d_mode[9]; // the number for RS_objectSetAiMode, by the mode in the level data, from 1 on
// Gives the object its model from the level data. track_count is for RS_objectSetModelByName, the others are its flags AI_MODEL_NO_EXTRA and AI_MODEL_MINI. Returns what that does.
int RS_aiSetModel(AI *ai, int track_count, int no_extra, int is_mini);
void RS_objectInitHealth(AI *ai, L3Dobject *l3d_obj, int flags, int track_count); // sets up an object from its level data: AI::RS_aiInit
void RS_aiSetFlags(AI *ai, int flags); // AI_APPEARS, AI_FIRES_UNSEEN
float RS_aiMoveGetPathLean(AIMOVE *move); // how far it leans to the side on its path, 1: as far as it can
int RS_aiFireUpdate(AIfire *weapon, float seconds); // looks for a target and fires when it may; returns whether it fired
void RS_aiFireStop(AIfire *weapon); // stops firing until somebody sets burst_size again; ends the salvo
int RS_l3dObjectHasLine(L3Dobject *l3d_obj); // whether the object has a line to follow
int RS_pathChooseNextLine(Path *path); // finds next_l3d_line; returns 0 if no line follows
int RS_pathLineChooseNextLine(PathLine *line); // the same for a line without a path
void RS_pathLineInitFromPart(PathLine *line, const L3DlinePart *part); // sets the line up as the part says
void RS_pathLineInitFromObject(PathLine *line, L3Dobject *l3d_obj); // the same with the part of this object, if it has one
void RS_pathRunEvent(Path *path, unsigned int event); // does what an event of the line says; a handle
float RS_pathDistanceOfLink(const Path *path, unsigned int event); // where on its line an event is, or -1; a handle
// Turns the object of a path away from the way of the line, over a time in seconds. angles: in degrees, 0: it turns back. is_relative: from the way that
// the object has now.
void RS_pathSetAttitudeBlend(Path *path, const Vec3 *angles, int is_relative, float time);
void RS_pathFollowerUpdate(Path *path, float seconds); // moves the object of a path for one frame
int RS_pathInit(Path *path); // puts the object onto its line, where the level data says; returns 0 if it has none
void RS_aiMoveInit(AIMOVE *move, L3Dobject *l3d_obj, int flags, int track_count); // the same as RS_objectInitHealth, for an object that moves
void RS_botsForgetObject(int handle); // all bots forget an object, because it is gone
void RS_roamLoseCourage(AIMOVEfreeRoaming *roaming, float amount); // takes this much off its courage
// Something has hit a place near flocks: damages the members in range. is_less_far_away: the damage falls with the distance. Always returns 0.
int RS_flocksTakeAreaDamage(const Message *message, float range, float height, signed char is_less_far_away, int is_deadly);
void RS_aiOnDestroyed(AI *ai); // what happens to all objects when they are destroyed
void RS_aiRemoveFromSides(AI *ai); // takes its object out of all lists of the sides, so that it is no target any more
void RS_aiGetTransform(AI *ai, Transform *result); // where its object is
void RS_aiGetPassengerStart(AI *ai, Vec3 *place); // 0, 0, 0
void RS_aiHide(AI *ai); // hides its object
int RS_academyTurretUpdate(OBJacademyAABuildingTurrets *turret); // updates its weapons and its AI for one frame; always returns 1
int RS_aiDestroyObject(AI *ai, Message *message); // tells its object that it is destroyed
void RS_aiMoveSlowToStop(AIMOVE *move); // lets it slow down until it stands
void RS_aiMoveCreateBot(AIMOVE *move); // makes its bot
void RS_aiMoveRunAreaTriggers(AIMOVE *move, L3Dobject *l3d_obj, const Vec3 *place); // runs the triggers of an area that it comes into or leaves
void RS_aiMoveFindRoom(AIMOVE *move); // looks which room it is in
int RS_aiMoveGetCrashDamage(AIMOVE *move); // how much damage it takes when it flies into something: what AIMOVE's RS_getCrashDamage gives
void RS_aiMoveReactToHit(AIMOVE *move, Message *message, int health); // what AIMOVE's RS_reactToHit does
void RS_roamReactToHit(AIMOVEfreeRoaming *roaming, Message *message, int health); // something has hit it while it roams
int RS_aiMoveIsStanding(AIMOVE *move); // what AIMOVE's RS_isStanding gives
void RS_roamLeanIntoTurnFromTransform(AIMOVEfreeRoaming *roaming, Transform *transform, float turn); // lets it lean into a turn, from the way that it leans now
void RS_targetFinderDropLostTarget(TargetFinder *finder); // lets it forget a target that is gone
// Runs what the triggers of a piece of level data say when a place comes into them or leaves them. inside: count bit masks, in which of them the place
// was; may be 0.
void RS_areasRunTriggers(L3Dobject *l3d_obj, const Vec3 *place, unsigned long long *inside, unsigned int count);
extern const int line_blocker_types[1]; // the types of objects that stand in the way when RS_lineIsFree gets no others
L3Dspawner *RS_aiSetSpawner(AI *ai, L3Dspawner *spawner); // what AI's RS_setSpawner does
void RS_botsSetGrenadeGap(const PLAYER *player); // see RS_aiSetPlayerGrenadeGap
// Walks for one frame: changes its speed and turns to a direction; 0: straight on.
void RS_botWalk(AIbot *bot, Transform *transform, float speed, const Vec3 *direction);
// Walks to a place. end_speed: how fast it still is when it gets there; -1: it does not slow down. heading: gets the way that it pointed before; may be 0.
void RS_botWalkTo(AIbot *bot, Transform *transform, const Vec3 *place, float speed, float end_speed, float *heading);
// Walks along a route to a waypoint and returns 1 when it is there. next_place: gets the place that it goes to now; may be 0. is_standing: it does
// not walk itself, only next_place matters. is_link: may be 0, gets whether a WAYPOINT_LINK_JUMP leads to the next waypoint, and link_place its place.
int RS_botWalkRoute(AIbot *bot, Transform *transform, int to, WaypointRoute *route, float speed, Vec3 *next_place, int is_standing, int *is_link, Vec3 *link_place);
// Turns towards a heading for one frame and walks. last_heading: gets the way that it pointed before; may be 0. distance: how far away the place is that
// it walks to, or -1; it does not walk while it would miss that.
void RS_botWalkHeading(AIbot *bot, Transform *transform, float heading, float speed, float *last_heading, float distance);
// Walks backwards or stands when target is nearer than distance (0: it does neither) and returns whether it does. result: gets how far away target is.
int RS_botRetreatFrom(AIbot *bot, Transform *transform, Transform *target, float *result, float distance);
// The one in front of a member of the squad, which that one goes after, or 0. result_place: may be 0, gets where that one is in members.
Transform *RS_squadGetAhead(BotSquad *squad, int place, int formation, int *result_place);
// Where a member of the squad has its place while the others walk (RS_squadGetWalkingPlace) or stand (RS_squadGetStandingPlace).
// matrix and result_transform: may be 0, get where the one is that it goes after.
void RS_squadGetWalkingPlace(BotSquad *squad, Vec3 *result, int place, int formation, Matrix34 matrix, Transform *result_transform);
void RS_botCreateSquad(AIbot *bot); // makes the members of its squad
void RS_botFireAtTarget(BotTargets *targets, AIbot *bot, const Transform *transform, int is_quick); // fires at its target when it is time for that
void RS_squadGetStandingPlace(BotSquad *squad, Vec3 *result, int place, int formation, Matrix34 matrix, Transform *result_transform);
void RS_botUpdate(AIbot *bot, float seconds); // updates a bot for one frame
int RS_aiMoveTakeHit(AIMOVE *move, Message *message, int *is_removed); // what AIMOVE's RS_takeHit does
void RS_characterEndHitPush(OBJcharacter *character); // it is no longer pushed away by a hit
void RS_characterBlendInAiming(OBJcharacter *character, int first, int second); // it begins to aim, if it has a weapon: two more animations are blended in
void RS_astStartBlend(AstHandler &handler, int first, int second); // blends two more animations into the one that plays
void RS_astStopBlend(AstHandler &handler); // ends that
void RS_roamCharacterCheckCrash(AIMOVEfreeRoaming *move, Transform *transform); // pushes a character back from what stands in its way; that does no damage
void RS_characterLoadDeadPictures(OBJcharacter *character); // reads the pictures of a dead one that stand for its model from far away, unless they are there already
void RS_characterDraw(OBJcharacter *character, int mode, int model, int shown, unsigned char opacity); // draws its model, or a picture of it. mode: see RS_draw; shown: see model_state
int RS_figurePicturesGetFrameCount(int shown_animation); // how many pictures there are of what RS_getAnimationKind gives
void RS_saberBlockStart(struct LightSaber *saber); // it stops lasers from the next frame on
void RS_saberBlockStop(struct LightSaber *saber); // the second call in a row ends that
// Adds the flat picture of a figure that is far away. texture: two for each kind, see figure_pictures.h; column, width and frame: FigurePicture; for a character
// column is the animation from its RS_getAnimationKind, and frame which picture of that. character: 0 for a small figure, else which character it is, see character_picture_lists,
// 1 for the first; a flock that is far away gives its picture. target_kind: for the target computer; a flock gives its radar_color.
void RS_figurePicturesAdd(const Vec3 &position, const Vec3 &direction, int texture, int column, float width, float frame, int alpha, int has_shadow, int kind, int room,
    unsigned char character, unsigned char target_kind);
void RS_characterSetAction(OBJcharacter *character, int action); // sets what the character does (action) and starts the animation for that; 0: it stands, 6: it plays one for its AI
int RS_aiMoveUpdateInTurn(AIMOVE *move, float seconds); // what it does not do in every frame
// Plays a random animation out of a group (AnimationSet::groups), unless the last one was from the same group.
void RS_astPlayFromGroup(AstHandler &animation, int number, float speed, int flags);
// Turns towards a place for one frame, without walking, and returns how far it still had to turn before that. heading: as for RS_botWalkTo.
float RS_botTurnTo(AIbot *bot, Transform *transform, const Vec3 *place, float *heading);
void RS_botSetDamage(AIbot *bot, int damage); // how much damage the shots of its first weapon do
void RS_botSetFlag(AIbot *bot, int flag, int is_cleared); // sets or clears one of its flags
int RS_botStartFlee(AIbot *bot, int object, float distance); // starts BOT_FLEE
int RS_botStartAttackClose(AIbot *bot); // starts BOT_ATTACK_CLOSE
int RS_botStartAttack(AIbot *bot); // starts BOT_COMMAND_ATTACK
void RS_botStartTakeCover(AIbot *bot); // starts BOT_TAKE_COVER
void RS_botPickWanderPlace(AIbot *bot, Transform *transform); // finds a place near it where it walks to in BOT_WANDER
void RS_squadRemoveMember(BotSquad *squad, int place); // the member at this place is gone; if it was the leader, another one takes over
void RS_botLeavePlayer(AIbot *bot); // it is not the companion of its player any longer
int RS_waypointGetFlags(int waypoint); // the flags of the waypoint
void RS_waypointReserve(int waypoint, int is_free); // reserves a waypoint, or frees it again
int RS_botIsCharging(AIbot *bot); // whether it has little health left and goes straight to its target
void RS_botStartBoarding(AIbot *bot); // starts BOT_BOARD
int RS_botStartAttackBehindObject(AIbot *bot); // starts BOT_ATTACK_BEHIND_OBJECT
int RS_botStartAttackFromWaypoint(AIbot *bot); // starts BOT_ATTACK_FROM_WAYPOINT
int RS_botFindRoute(AIbot *bot, int to, WaypointRoute *route, int *is_link, Vec3 *link_place); // see RS_findBotRoute
int RS_botGetWaypointFlags(AIbot *bot); // the flags that a waypoint needs so that the bot may use it: always WAYPOINT_FOR_BOTS
// Whether nothing stands between two places. height: how high above both of them it looks. target: an object that does not count, or -1. types: only
// these objects count, 0: those of line_blocker_types. is_whole: 0: radius is taken off the length of the line. The rest is as for RS_collideSweep.
int RS_lineIsFree(const Vec3 *from, const Vec3 *to, float height, float radius, GroundHit *hit, int target, const int *types, int type_count,
    const int *hidden_handles, int hidden_count, int flags, int is_whole);
R3Object *RS_aiCollisionFindNearest(NearbyEntry *nearby, int flags); // the nearest other object with all of these flags (see NEARBY_...), or 0
void RS_botStartLookingAround(AIbot *bot, const Transform *transform); // starts to look around in BOT_WANDER
int RS_botCanRemoveByCounter(AIbot *bot, int index); // whether the condition of a BOT_COMMAND_REMOVE_BY_COUNTER is true for the first time
int RS_botCanRemoveByFlag(AIbot *bot, int index); // the same for BOT_COMMAND_REMOVE_BY_FLAG
void RS_botSetCrouching(AIbot *bot, int crouching); // whether it crouches when it stands: see BOT_CROUCHES_...
void RS_botSetNumber(AIbot *bot, int number, float value); // changes one of its numbers: see BOT_NUMBER_...
float RS_waypointDistanceToJump(const Vec3 *position); // how far away the nearest waypoint is that a bot can jump from; 100000 without any
int RS_botGiveWayTo(AIbot *bot, Transform *transform, Transform *other, float *result, float distance); // keeps it away from another object; returns whether that is near
void RS_botLookForGrenades(AIbot *bot, float seconds); // looks for grenades and other things that it runs away from
void RS_botMarkLeaderRecord(const AIbotInfo *info); // marks the level data of the object that leads the squad: L3D_COMMON_NOT_MARKED, L3D_COMMON_NEVER_FAR
int RS_botStartThrowGrenade(AIbot *bot); // starts BOT_THROW_GRENADE
void RS_botCheckCover(AIbot *bot); // starts to take cover if it has to
// Chooses one of its targets that it can see, by their priorities; it does not react to that at once. Returns its target, or the one that it has seen but
// does not react to yet, or -1. own_handle: the handle of its object.
int RS_botTargetsChoose(BotTargets *targets, AIbot *bot, const Transform *transform, int own_handle);
extern const int imperial_shot_blocker_types[2]; // the types of objects that stop the shots of a bot: for side 2,
extern const int rebel_shot_blocker_types[2]; // side 1,
extern const int team_shot_blocker_types[2]; // and for the others
void RS_botCheckTarget(BotTargets *targets, AIbot *bot, const Transform *transform); // looks for a target and whether it can see that
void RS_botMoveNearPlayer(AIbot *bot, const Transform *transform); // may put a bot that is out of view near the player
extern float bot_charge_health; // a bot with BOT_CHARGES that has less than this part of its health left goes straight to its target,
extern float bot_charge_speed; // at this speed
extern float bot_guard_distance; // how far a bot with BOT_COMMAND_GUARD goes away from the object when it attacks,
extern float bot_waypoint_guard_distance; // and one with BOT_COMMAND_STAND_AT_WAYPOINT from the waypoint
extern float bot_run_away_courage; // a bot with less courage than this may run away
void RS_botThinkAttackBehindObject(AIbot *bot); // chooses the place for BOT_ATTACK_BEHIND_OBJECT
void RS_botCollideWithWalls(AIbot *bot, Transform *transform); // looks whether it walks against something, and keeps it out of that
void RS_botsUpdateWarnedTime(float seconds); // see bots_warned_time
void RS_attackWaveUpdateAll(float seconds); // updates all attack waves
void RS_characterMovePlayAnimation(AIMOVEcharacter *move, int animation, float speed); // plays an animation, during which the character does nothing else

struct LEVELversus;
extern LEVELversus *versus_level; // the level, if it is one where the players fight each other, or 0
extern AIMOVE *first_ai_move; // the first one of all
extern short ai_move_count; // how many there are
extern float max_hearing_distance; // no bot can hear farther than this
extern float bot_eye_height; // how high above its place a bot has its eyes
extern float bot_sight_radius; // radius for RS_lineIsFree when it looks whether it sees something
extern const float bot_way_height; // height and
extern const float bot_way_radius; // radius for RS_lineIsFree when a bot looks whether a way is free
extern const int bot_wall_types[1]; // the types of objects that a bot does not walk through (RS_botCollideWithWalls)
extern float bot_grenade_life_time; // seconds until a grenade explodes that a bot has thrown
extern float bot_grenade_flight_time; // see RS_grenadeCalcThrow, its time for a bot
extern float bot_grenade_aim_offset; // how much farther than its target a bot aims with a grenade: this part of the distance; below 0: less far
extern short bot_flee_skill_range; // a bot runs away from a grenade if its skill is not less than a random number up to this
extern float bot_grenade_gap; // seconds between two grenades
extern float bots_warned_time; // how long the bots still count as warned, in seconds: until then no new sound is played when one sees the player
extern int new_bot_more_flags; // more_flags of new bots
extern float bot_first_miss_distance; // how far off a bot shoots at first when it has a new target; that gets less from then on
extern float bot_gun_height; // how high a bot has its gun above its feet; at one that jumps it aims straight ahead from there
extern float bot_crouching_gun_height; // the same if it crouches itself
extern const int companion_door_types[1]; // the types of objects that the companion of a player goes through: doors (RS_botThinkFollowPlayer)
extern const int move_near_player_blocker_types[1]; // the types of objects that must not be between a player and the place that an object is moved to (RS_roamChaseTarget)
extern float bot_miss_decrease; // by how much miss_distance of a bot gets less in a second
extern float bot_exact_distance; // when its target is nearer than this a bot shoots exactly, apart from miss_distance
extern float bot_quick_fire_factor; // see RS_botFireAtTarget: then it waits only for this part of the usual time
extern float near_shot_speed; // trooper_shot_speed for targets that are not farther away than near_shot_distance
extern float far_shot_speed; // and for those that are not nearer than far_shot_distance
extern float near_shot_distance;
extern float far_shot_distance;
extern unsigned char bots_ignore_miss_distance; // 1: miss_distance does not count
extern float bot_spread_per_meter; // and how much farther off for each metre that the target is farther away than bot_exact_distance
// Not 0 while the members of a squad are made: 2: the leader, 1: another member, which only gets BOT_COMMAND_KEEP_FORMATION. They get no squads of their own
// (RS_botCreateSquad).
extern unsigned char squad_making_step;
inline int RS_isMakingSquad() { return squad_making_step ? 1 : 0; }
extern float next_bot_wall_time; // wall_time of the next new bot; each one gets a frame more, so that they don't all look around at once
extern float trooper_shot_speed; // how fast the shots of troopers are; it goes by how far away the target is (RS_botFireAtTarget)
int RS_botThink(AIbot *bot, float seconds); // what a bot does not do in every frame
int RS_roamUpdateInTurn(AIMOVEfreeRoaming *roaming); // the same for a roaming object; returns whether there is something for its state
// Whether it flies into something: see RS_checkCrash. direction: 0, or the one that it flies in if that is not where it points; normal: gets the
// direction that the thing faces, or 0. Returns 2 if the object is gone.
int RS_roamCheckCrash(AIMOVEfreeRoaming *roaming, Transform *transform, Vec3 *direction, Vec3 *normal);
// Which way something goes on that has flown into something.
void RS_getGlanceDirection(const Vec3 *position, const Vec3 *direction, const GroundHit *hit, Vec3 *result);
void RS_roamUpdate(AIMOVEfreeRoaming *roaming, float seconds); // updates a roaming object for one frame
// Parts of that.
void RS_roamUpdateWait(AIMOVEfreeRoaming *roaming); // while it has ROAMING_CAN_RISE
void RS_roamUpdateRise(AIMOVEfreeRoaming *roaming); // while it rises: with ROAMING_KEEP_SAVED_STATE, but without ROAMING_OFF
void RS_roamUpdateIonDisabled(AIMOVEfreeRoaming *roaming); // while an ion weapon has switched it off
void RS_roamUpdateLaunch(AIMOVEfreeRoaming *roaming); // while it is ROAMING_OFF
void RS_roamUpdateSpin(AIMOVEfreeRoaming *roaming, Transform *transform); // spins it after a hit
void RS_objUpdateNearestPlayerDist(AIMOVEfreeRoaming *roaming, Transform *transform); // works out nearest_player_distance
void RS_roamStart(AIMOVE *move); // lets it roam, or follow a line of its own if its path has one
int RS_aiTakeHit(AI *ai, Message *message, int *is_removed); // the object is hit: see AI::RS_takeHit
int RS_botStartDestroyed(AIbot *bot); // the character that it controls has no health left; always returns 1
void RS_roamTellFlockHealth(AIMOVEfreeRoaming *roaming, int health); // tells its flock how much health it has
void RS_flockSetMemberHealth(OBJflock *flock, const AIMOVE *member, int health); // the same for the flock
void RS_aiSetTargetType(AI *ai, int is_added, int object_type); // what AI's RS_setTargetType and
void RS_aiSetTargetObject(AI *ai, int is_added, int target); // RS_setTargetObject do
void RS_roamFindTargetPlayers(AIMOVEfreeRoaming *roaming); // looks which players it may attack
void RS_targetFinderClear(TargetFinder *weapon); // removes all targets of a weapon
int RS_targetFinderAddType(TargetFinder *weapon, int object_type); // lets it attack all objects of a type too; 0: there is no room
int RS_targetFinderAddObject(TargetFinder *weapon, int target); // the same with a handle
void RS_wingmanSetWings(AIMOVEfreeRoaming *roaming, int is_closing); // a wingman opens or closes its wings soon
int RS_roamGetWaypointFlags(AIMOVEfreeRoaming *roaming); // the flags that a waypoint needs so that the object may use it
// The waypoint that is the shortest way from another one, of those with all of target_flags; NO_WAYPOINT: none. flags: the ones that every
// waypoint on the way needs.
int RS_waypointFindNearestByRoute(int from, int target_flags, int flags);
// The free waypoint in a list (RS_waypointNetGet) that is nearest to the first player, but not nearer than player_distance, nor behind him; NO_WAYPOINT:
// none, or waypoint is still the best one. waypoint: the one that the object has now, or NO_WAYPOINT.
int RS_waypointChooseNearPlayer(int list, int waypoint, float player_distance);
int RS_waypointNetGet(int waypoint); // makes the list of all waypoints in the same net, if there is none yet, and returns its number
void RS_roamHoverTo(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *place, float speed, int is_leaning); // hovers to a place
void RS_roamHoverSetSpeed(AIMOVEfreeRoaming *roaming, Transform *transform, float speed); // changes the speed, not the way that it moves
void RS_roamHoverTurnTo(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *place); // turns to a place while it hovers
void RS_roamStartSpin(AIMOVEfreeRoaming *roaming, const Vec3 *axis, float spin); // makes it spin
void RS_roamRemoveSway(AIMOVEfreeRoaming *roaming, Transform *transform); // takes the sway off its position
void RS_roamCreateSavedState(AIMOVEfreeRoaming *roaming); // makes saved_state
void RS_roamSetSavedState(AIMOVEfreeRoaming *roaming, int state); // changes the state to go back to
void RS_roamEvade(AIMOVEfreeRoaming *roaming); // evades: turns or rolls at random for a while
void RS_roamLeaveFight(AIMOVEfreeRoaming *roaming); // lets it leave the fight if its health is low
void RS_roamRunLeaveScript(AIMOVEfreeRoaming *roaming); // runs the script for that, once
void RS_aiFire(AIfire *weapon); // fires a weapon of any kind
int RS_aiFireFindNearestTarget(AIfire *weapon, WeaponTarget *result); // finds the nearest one of its targets; returns 0 if there is none
int RS_targetFinderGetPlayers(AIfire *weapon); // which players are among its targets: 1 the first, 2 the second, 3 both
void RS_roamEnd(AIMOVEfreeRoaming *roaming); // ends what it does and deletes it
AttackWave *RS_attackWaveFromNumber(int id); // the wave with this number; makes it if there is none
AttackWave *RS_attackWaveFind(const L3Dspawner *spawner); // the one of a spawner, or 0
AttackWave *RS_attackWaveCreate(L3Dspawner *spawner); // makes that
void RS_attackWaveChange(AttackWave *wave, int size, int max_losses, int max_time); // changes it; -1: not this one
void RS_attackWaveMemberGone(AttackWave *wave); // a member is gone
int RS_attackWaveTryJoin(AttackWave *wave); // whether one more member may attack now; if so it is counted
void RS_attackWaveUpdate(AttackWave *wave, float seconds); // updates it
void RS_attackWaveStartNext(AttackWave *wave); // starts the next wave
void RS_playerAddWingman(AIshared *shared, AIMOVE *wingman, int player); // the player has another wingman
int RS_playerGetWingmanIndex(const AIshared *shared, const AIMOVE *wingman, int player); // which of his two wingmen this is, 0 or 1; -1: neither
void RS_playerLoseWingman(AIshared *shared, AIMOVE *wingman, int player); // the player has this wingman no longer
void RS_aiForgetHandle(AIshared *shared, AIMOVEfreeRoaming *roaming); // forgets the handle of its object wherever that is remembered
void RS_flockGoToArea(OBJflock *flock, L3Dobject *area); // lets it go to a place in an area
void RS_flockReturnToPath(OBJflock *flock); // lets it go back to its path
int fn_7F288DC8(OBJflock *flock); // always 0; a condition of the scripts asks for it
void RS_flockSetFormation(OBJflock *flock, unsigned char formation); // lets it change to another formation
void RS_flockOpenOrCloseWings(OBJflock *flock, int is_closing); // all members that have wings open or close them
void RS_flockSetPathSpeed(OBJflock *flock, float speed, float seconds); // its speed on its path from now on, and how long it takes to get there
void RS_flockSetSpeed(OBJflock *flock, float speed); // these three set the usual speed of all its members, the lowest and the highest one
void RS_flockSetLowSpeed(OBJflock *flock, float speed);
void RS_flockSetHighSpeed(OBJflock *flock, float speed);
void RS_flockSetWaitFlag(OBJflock *flock, int flag); // it waits until this flag of the level is set; 0: it does not wait
// These two change its highest and its lowest speed: at once, or bit by bit in this time.
void RS_roamSetHighSpeed(AIMOVEfreeRoaming *roaming, float speed, float seconds);
void RS_roamSetLowSpeed(AIMOVEfreeRoaming *roaming, float speed, float seconds);
void RS_aiMoveLeaveCarrier(AIMOVE *move); // what carries it lets go of it
void RS_aiAssignToTrap(EndorTrap *trap, R3Object *object); // a flock goes to a trap to set it off
void RS_trapSwitchOn(EndorTrap *trap); // a member of its flock comes to set it off; without a flock it goes at once
void RS_spaceStationTurnPart(BakaraSpaceStationAI *station, int part, float speed, float seconds); // how fast a part of it turns from now on, in degrees per second; it takes some seconds until then
// Turns it to its target and flies there, around obstacles. width: 0, or the width of its flock. distance: gets how far away the target is; may be
// 0. Returns 0 if there is no target.
int RS_roamChaseTarget(AIMOVEfreeRoaming *roaming, Transform *transform, float width, float *distance);
void RS_roamTakeOverFrom(AIMOVEfreeRoaming *roaming, const AIMOVEfreeRoaming *other); // goes on with what the other one is doing
void RS_flockLoseMember(OBJflock *flock, int member); // takes out the one at this place in members; if it is the leader (0), another one takes over
void RS_flockRemoveMember(OBJflock *flock, AIMOVE *member); // the same with the member itself
void RS_roamLeanIntoTurn(AIMOVEfreeRoaming *roaming, Transform *transform, float turn, float roll); // lets it lean into a turn
void RS_roamUpdateVelocity(AIMOVEfreeRoaming *roaming, Transform *transform); // sets the velocity from the direction and the speed
void RS_roamApproachSpeedDefault(AIMOVEfreeRoaming *roaming, Transform *transform, float speed); // as RS_roamApproachSpeed, with its usual acceleration
void RS_roamFollowGround(AIMOVEfreeRoaming *, Transform *transform, const Vec3 *normal); // turns its velocity so that it goes along the ground
void RS_roamMove(AIMOVEfreeRoaming *, Transform *transform); // moves it by its velocity
void RS_roamUpdateTurn(AIMOVEfreeRoaming *roaming, float width); // ROAMING_TURN for one frame
AIMOVE *RS_flockTakeLast(OBJflock *flock); // takes the last member out of the flock and returns it, or 0
// How high the ground is at a place. normal: gets the direction that it faces, or 0. bloke_plane: -1 or one of AIshared's, which counts as ground too.
// object_handle: -1 or an object that knows the height itself. stand_on: gets the object that is the ground there if it takes others along, or 0; may be
// 0. room: the one that the place is in, or 0. ignores_water: else the water counts as ground, too.
float RS_groundGetHeight(float x, float y, float z, Vec3 *normal, int bloke_plane, Room *room, int object_handle, StandOnBase **stand_on, int ignores_water, int uses_boxes);
// The same for the ground under an object that moves: it knows the plane and the object. The last three are those of RS_groundGetHeight.
float RS_aiMoveGetGroundHeight(AIMOVE *move, float x, float y, float z, Vec3 *normal, StandOnBase **stand_on, int ignores_water, int uses_boxes);
// A kind of command for a bot.
struct BotCommandKind {
    int (AIbot::*start)(); // returns 0 if it is done at once, or can't be started
    int (AIbot::*can_start)(int index); // whether it may take over from a less important one now; index: where it is in the list
};

extern const BotCommandKind bot_command_kinds[BOT_COMMAND_KIND_COUNT];

// What a bot does in one of its states.
struct BotStateKind {
    int (AIbot::*update)(Transform *transform); // every frame; returns 0 when it is done
    void (AIbot::*look)(float seconds); // not in every frame; may be 0
    void (AIbot::*unk_10)(); // always 0
    void (AIbot::*take_over)(AIbot *other); // for a bot that takes the place of another one, instead of copying state_data; may be 0
};

extern BotStateKind bot_state_kinds[]; // by AIbot::state

// Gives a bot a command. place: BOT_COMMAND_LAST, BOT_COMMAND_FIRST or BOT_COMMAND_DEFAULT; a destroyed one always gets it as the last. is_once: it is
// taken off the list when it is done. Returns where it is in the list; the caller then sets its data. RS_botAddCommand does the same.
inline int RS_addBotCommand(AIbot *bot, int place, int is_once, int kind)
{
    int index;
    if (bot->state == BOT_DESTROYED)
        place = BOT_COMMAND_LAST;
    if (place == BOT_COMMAND_LAST)
        index = bot->command_count;
    else if (place == BOT_COMMAND_FIRST) {
        for (int i = bot->command_count; i >= 0; i--)
            bot->commands[i + 1] = bot->commands[i];
        index = 0;
        if (bot->command != MAX_BOT_COMMANDS - 1)
            bot->command++;
    } else
        index = MAX_BOT_COMMANDS - 1;
    bot->commands[index].kind = kind;
    bot->commands[index].is_once = is_once;
    bot->commands[index].is_started = 0;
    bot->commands[index].id = bot->next_command_id++;
    if (place != BOT_COMMAND_DEFAULT)
        bot->command_count++;
    return index;
}

// Takes a command off the list of a bot; if it was the one that it follows, it starts the next one. RS_botRemoveCommand does the same.
inline void RS_takeBotCommand(AIbot *bot, int index)
{
    if (index < bot->command_count) {
        bot->command_count--;
        for (int i = index; i < bot->command_count; i++)
            bot->commands[i] = bot->commands[i + 1];
        if (index == bot->command)
            RS_botStartCommand(bot, index);
    }
}

// Starts a command, or the first one after it that can be started. RS_botStartCommand does the same.
inline void RS_startBotCommand(AIbot *bot, int index)
{
    bot->command = index;
    for (;;) {
        if (bot->command >= bot->command_count)
            bot->command = MAX_BOT_COMMANDS - 1;
        bot->commands[bot->command].is_started = 1;
        if ((bot->*bot_command_kinds[bot->commands[bot->command].kind].start)())
            return;
        bot->command++;
    }
}

// Only RS_vec3Length: how far it is to a place.
inline float RS_wayLength(const Vec3 &way) { return RS_vec3Length(&way); }

// The place of its BOT_COMMAND_FOLLOW_PLAYER on the list, or command_count if it has none.
inline int RS_findFollowCommand(const AIbot *bot)
{
    int i;
    for (i = 0; i < bot->command_count; i++) {
        if (bot->commands[i].kind == BOT_COMMAND_FOLLOW_PLAYER)
            break;
    }
    return i;
}

// Takes the command with this id off the list of a bot.
inline void RS_removeBotCommand(AIbot *bot, int id)
{
    int i;
    for (i = 0; i < bot->command_count; i++) {
        if (bot->commands[i].id == id)
            break;
    }
    RS_botRemoveCommand(bot, i);
}

// Frees the place that a bot has reserved for taking cover.
inline void RS_botFreeCover(AIbot *bot)
{
    if (bot->cover_list != -1 && bot->cover_place != NO_COVER_PLACE) {
        RS_waypointReserve(cover_places[bot->cover_list][bot->cover_place].waypoint, 1);
        bot->cover_place = NO_COVER_PLACE;
    }
}

// How far it still goes until it stands, when it slows down as fast as it can.
inline float RS_brakingDistance(float speed, float acceleration)
{
    float time = speed / acceleration;
    return speed * time + 0.5 * -acceleration * time * time;
}

// Finds a route from where the bot is to another waypoint; if there is none, it goes straight to that one. Returns whether there is one. is_link: may be
// 0, gets whether a WAYPOINT_LINK_JUMP leads to the first waypoint; link_place: may be 0, gets where that is then. RS_botFindRoute does the same.
inline int RS_findBotRoute(AIbot *bot, int to, WaypointRoute *route, int *is_link, Vec3 *link_place)
{
    int is_found;
    if (is_link)
        *is_link = 0;
    if (bot->waypoint == NO_WAYPOINT)
        bot->waypoint = RS_waypointFindNearest(&bot->move->object->transform.position, WAYPOINT_FOR_BOTS, 10000000.0f);
    if (bot->waypoint != NO_WAYPOINT)
        is_found = RS_waypointFindRoute(bot->waypoint, to, route->waypoints, MAX_ROUTE_WAYPOINTS, WAYPOINT_FOR_BOTS, 0.0f, 0, 0);
    else
        is_found = 0;
    route->place = 0;
    if (!is_found) {
        route->waypoints[0] = to;
        return 0;
    }
    if (is_link) {
        if (RS_waypointHasLink(bot->waypoint, route->waypoints[route->place], WAYPOINT_LINK_JUMP)) {
            *is_link = 1;
            if (link_place)
                *link_place = RS_waypointGetPosition(route->waypoints[route->place]);
        }
    }
    return 1;
}

// What a bot that is the companion of a player does next.
void RS_botStartStand(AIbot *bot); // stands where it is
void RS_botStartCompanionLookAround(AIbot *bot); // looks around
int RS_botSetPlayerOrder(AIbot *bot, int player, int order); // makes it the companion of a player. order: see BOT_ORDER_...; returns 0 with BOT_ORDER_NONE
// Adds BOT_COMMAND_FOLLOW_PLAYER in place of the one that it has, and of all that come before that.
void RS_botAddFollowPlayerCommand(AIbot *bot, int place, int is_once, signed char player, int order);
// Adds BOT_COMMAND_SET_ATTACK_WAYPOINT: one waypoint for each member of its squad.
void RS_botAddSetAttackWaypointCommand(AIbot *bot, int place, int is_once, u16 waypoint_0, u16 waypoint_1, u16 waypoint_2, u16 waypoint_3, u16 waypoint_4,
    u16 waypoint_5, u16 waypoint_6, u16 waypoint_7, u16 waypoint_8, u16 waypoint_9);
void RS_botAttackForPlayer(AIbot *bot, int player, int object_type); // attacks objects of a type, for the player
void RS_roamApproachSpeed(AIMOVEfreeRoaming *roaming, Transform *transform, float speed, float acceleration); // changes the speed
void RS_roamChaseStartRam(AIMOVEfreeRoaming *roaming); // from now on it may ram the object that it chases: CHASE_RAM
void RS_roamChaseOnRam(AIMOVEfreeRoaming *roaming, Transform *transform, int object_handle); // it has flown into an object, and may ram it
#define ROAMING_OWN_TURN_SPEED (-123.0f) // for turn_speed of RS_roamSteerTowards: the one of the object itself

// Turns a roaming object towards a place, around obstacles too, and returns how far ahead of it the place is. turn_speed: the
// most, or ROAMING_OWN_TURN_SPEED. The pointers may be 0; distance_aside: how far to the side or up or down the place is, as a part of how far
// ahead it is, or 100000 if it is behind; is_avoiding: whether it goes around something; obstacle: what that is (GroundHit::kind), not set if there is
// nothing; roll: how far it leaned to the side before that, in radians; roll_change: is added to that lean when it leans into the turn.
float RS_roamSteerTowards(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *place, float *distance_aside, int *is_avoiding,
    float width, float turn_speed, int has_no_sway, unsigned char *obstacle, int is_attacking, float roll_change, float *roll);
// Makes it go around what is in its way, if there is something: changes the two turn speeds. Returns whether it does.
int RS_roamAvoidObstacles(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle);
float RS_directionGetPitch(float x, float y, float z); // how far a direction points up, in radians; below 0: down
float RS_transformGetPitch(const Transform *transform); // the same for where a transform points
// Makes an object that hovers follow the ground. lean: what its RS_getLean returns.
void RS_hoverFollowGround(Vec3 *lean, Transform *transform);
// Turns it past what it is about to hit. way: where it should go, as it sees it; axis: what it turns around to go up or down.
void RS_roamTurnPast(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *way, const Vec3 *axis, float *turn, const float *climb,
    const GroundHit *hit, int only_turns, float width);
// The same for a box and for a sphere, which the search has left in last_hit_shape. width: how much room it needs.
void RS_roamAvoidBox(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, int only_turns, float width);
void RS_roamAvoidSphere(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, int only_turns, float width);
// Turns it so that it flies along the surface that it is about to hit.
void RS_roamAvoidSurface(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, int only_turns, float width);
// These two turn it away from the players that it is about to fly into. upright: the same transform without its lean.
void RS_roamAvoidPlayers(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb, int only_turns);
void RS_roamAvoidPlayersOnly(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, int only_turns);
extern int first_avoid_way; // which way the first obstacle of a frame has made an object turn (RS_roamAvoidSurfaceByWidth); RS_roamAvoidObstaclesWithLines clears it
// The same as RS_roamAvoidSurface for RS_roamAvoidObstaclesWithLines.
void RS_roamAvoidSurfaceByWidth(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, float width);
// The ways to look whether it is about to fly into something and to turn it so that it goes past that (or away from the players). They return whether
// it is. obstacle: gets the kind of the thing (GroundHit::kind); may be 0. width: how much room it keeps besides the size of its model.
int RS_roamAvoidObstaclesWithBall(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle, int only_turns,
    int stops_near_players);
int RS_roamAvoidObstaclesWithLines(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle);
int RS_roamAvoidNothing(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle); // does nothing
// Makes it stop if a player is very near.
void RS_roamStopNearPlayers(AIMOVEfreeRoaming *roaming, const Transform *transform);
// The same as RS_roamAvoidPlayers for the objects of the type GRP_AI_AVOID.
void RS_roamAvoidObjects(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb);
void RS_roamAvoidAsteroids(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb); // and for all large asteroids
// Makes it fly a little unsteadily: changes its position and the two turn speeds.
void RS_roamSway(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float heading, float pitch);

void RS_pathLineInit(PathLine *line, L3Dline *l3d_line); // sets the line up
float RS_pathLineFindDistance(PathLine *line, const Vec3 *position); // how far along the line the place next to position is
void RS_pathLineAdvance(PathLine *line, float distance, float speed); // moves on along the line
WeaponTarget *RS_aiGetWeaponTarget(AI *ai); // what its first weapon that is not for missiles aims at, or 0 if it has none
int RS_aiFindWeaponTarget(AI *ai, WeaponTarget *result); // looks for the nearest target for that weapon; returns 0 if there is none
float RS_roamGetAttackDistance(AIMOVE *move); // how near its target has to be
R3Object *RS_roamGetTarget(AIMOVEfreeRoaming *roaming, WeaponTarget **result); // what it attacks, or 0; result: may be 0
void RS_roamAttackNearTarget(const AIMOVEfreeRoaming *leader, AIMOVEfreeRoaming *roaming, float distance, float range); // near its target: attacks as attack_way of leader says
// Turns it to the left or right, towards an angle, and returns how fast it turns, in radians per frame.
float RS_roamTurnToHeading(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float wanted, float heading, float seconds, float most);
void RS_roamDropSavedState(AIMOVEfreeRoaming *roaming); // drops saved_state
void RS_roamChangeState(AIMOVEfreeRoaming *roaming, int state); // ends the state that it is in and starts another one
int RS_roamFollowRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route); // turns it along a route; returns 1 when it is there
float RS_roamWaypointDistance(AIMOVEfreeRoaming *roaming, int waypoint); // how far away the waypoint is
void RS_objectFindRooms(R3Object *object); // finds the rooms that the object is in
// Gets a node of an object's model in the world.
void RS_modelGetNodeTransform(Transform *result, int model_handle, const Transform *transform, int node);
int RS_footstepIsOnStairs(const Transform *place); // RS_isOnStairs; only asked for Han on Endor
Sphere *RS_modelInstanceGetWorldSphere(const Transform *transform, int model_handle, Sphere *result); // the sphere around a model in the world
float RS_astGetFrame(AstHandler *handler); // the frame that the animation has got to
float RS_astGetLastFrame(AstHandler *handler); // its last frame
float RS_astGetSpeed(const AstHandler &handler); // its speed; 1: 24 frames per second
void RS_astSetPartValue(AstHandler &animation, int part, float value); // sets the value of one part of the model, for example an angle, on all tracks that play
// Turns a part of an object, for example a gun, towards a place; angles in radians. Returns whether the place is between the limits.
// flags: 1: it does not turn if it is not. speed: in radians per second.
int RS_aimNodeAtPlace(int node, int model_handle, const Transform *transform, const Vec3 *place, float *yaw, float *pitch, float max_yaw, float min_yaw,
    float max_pitch, float min_pitch, float speed, float seconds, int flags);
// Plays the sound of a footstep for the kind of ground at this place. The parameters choose between the game's sounds, such as
// "footstep_player_trooper_walk_grass" and "footstep_nonplayer_run_grass".
int RS_footstepPlay(const Transform *place, int is_player, int is_trooper, int is_walking); // returns 1, or 0 if this level has none
void RS_characterGetMuzzle(OBJcharacter *character, MuzzlePlace *place); // where a character shoots from: from its middle, about towards what its AI aims at
void RS_characterUpdateThrow(OBJcharacter &character, float unused); // moves its throw of a grenade on
void RS_characterThrowGrenade(OBJcharacter &character); // throws a grenade
void RS_characterJumpWithSpeed(OBJcharacter &character, unsigned int kind, float speed); // jumps with this speed, or falls if it is below 0; kind: jump_kind
void RS_characterCrouch(OBJcharacter &character, float button); // crouches; button is not used
void RS_characterStopCrouch(OBJcharacter &character); // stands up again
// Starts a jump. button: how far it is pressed; kind: 0: on the spot, 1: ahead, 2: back, see jump_kind; is_in_air: also without the ground.
void RS_characterJump(OBJcharacter &character, float button, unsigned int kind, int is_in_air);
// What it does in the air, for one frame: moves transform along with the jump. way: where the stick points, or 0; can_jump_twice: the button starts
// another one in the air.
void RS_characterUpdateJump(OBJcharacter &character, float button, Transform *transform, const Vec3 *way, int can_jump_twice);
void RS_characterResetActions(OBJcharacter &character); // it neither jumps, crouches, strikes nor throws any more
void RS_characterUpdateCrouch(OBJcharacter &character, float button); // while it crouches; 0: stands up
void RS_characterRoll(OBJcharacter &character, int side, float button); // begins to roll; side: ROLL_...
void RS_characterUpdateRoll(OBJcharacter &character, float button); // while it rolls
void RS_lukeUpdate(OBJcharacter &character); // updates Luke for one frame
extern const int apc_front_gun_nodes[2]; // the nodes of an APC's model where the front guns are
// Makes objects for nodes of a model that stands at transform, from their level data, a handle: all from the same record. Returns whether
// there is one; if not, the handles become -1.
int RS_objectsCreateAtNodes(int *handles, unsigned int l3d_handle, int model, const Transform *transform, const int *nodes, int count);
int RS_objectCreateAtNode(unsigned int l3d_handle, int model, const Transform *transform, int node); // the same for one object. Returns its handle, or -1
// Moves objects to nodes of a model that stands at transform; without a model all of them get transform itself.
void RS_objectsMoveToNodes(const int *handles, int model, const Transform *transform, const int *nodes, int count);
void RS_turretSetNodes(AIturret &turret, int node, int second_node); // sets the nodes that it aims from, or -1
int RS_turretRestoreDestroyed(AIturret &turret); // makes a new turret destroyed at once if it was destroyed before; returns whether it is destroyed
void RS_turretUpdateAim(AIturretBase *turret, float seconds); // turns it towards its target
void RS_turretSetAimPlace(AIturretBase *turret, const Vec3 *place); // lets it aim at this place from now on, or at its target again (place: 0)
// Works out the place that a node turns around when the turret turns and moves up and down.
void RS_turretMeasureMiddle(AIturretBase *turret, Vec3 *result, int node);
// Gives the place that three planes have in common; each plane is given by one of its places and its direction.
void RS_planesIntersect(Vec3 *result, const Vec3 *place_1, const Vec3 *place_2, const Vec3 *place_3, const Vec3 *normal_1, const Vec3 *normal_2,
    const Vec3 *normal_3);
void RS_aiRemoveFromGroups(AI *ai); // takes its object out of all groups that others look for, and off the radar
OBJrepublicGunshipWingMissile *RS_republicGunshipMissilesCreate(int priority); // creates the missiles under one wing
// Sets them up. gunship_handle: of the gunship that they belong to.
void RS_republicGunshipMissilesInit(OBJrepublicGunshipWingMissile *missiles, void *record, int side, int gunship_handle);
void RS_lukeGetAiAnimationClass(OBJcharacterType2 *character, const char **class_name, int *clips); // whose animations Luke has when the computer controls him
// From now on Luke fires from this object, the weapon in his hand, beginning with its first muzzle; -1: from none, then he can't shoot.
void RS_lukeWeaponsSetMuzzleObject(OBJLukeWeapons *weapons, int handle);
void RS_roamStartDrift(AIMOVEfreeRoaming *roaming); // for a while it hardly flies where it points
// Chooses another weapon for a character; RS_characterMakeWeapon makes it later. weapon_vector: for the character's own weapon_vector; may be 0.
void RS_characterSetWeaponType(OBJcharacter *character, int type, const Vec3 *weapon_vector);
void RS_characterMakeWeapon(OBJcharacter *character, int node); // makes the weapon that it is to get, and lets it hold that at a node of its model
void RS_attackWaveRemoveAll(); // removes all attack waves when a level ends
void RS_characterCollisionStart(); // when a level starts; empty
void RS_characterCollisionEnd(); // when it ends: frees lbl_800A2F0C
void RS_characterCollisionUpdate(); // in each frame
extern unsigned char *lbl_800A2F0C; // some memory of the collisions of characters; only compared and freed, nothing sets it
void RS_collisionBlockerInit(OBJaiCollisionBlocker *blocker); // gives it its place in the lists
void RS_characterPutWeaponAway(OBJcharacter *character); // its weapon becomes its second one: it has no weapon in its hand
void RS_characterRemoveSecondWeapon(OBJcharacter *character); // removes its second weapon
void RS_aiCollisionInit(NearbyEntry &nearby); // gives it its first values: it is not in the lists yet
void RS_aiCollisionAddFlags(NearbyEntry &nearby, unsigned char flags); // sets more of its flags, see NEARBY_...
void RS_aiCollisionAdd(NearbyEntry *nearby, const Vec3 *position, float radius, R3Object *object, int flags); // puts an object into the lists; flags: see NEARBY_...
void RS_astRemoveSecondModel(AstHandler &animation); // no second model moves with the first one any more
void RS_astUpdate(AstHandler &animation); // moves the animations on for one frame
void RS_astStopPlaying(AstHandler &animation); // stops playing
void RS_astSetProgress(AstHandler &animation, float progress); // lets the animation go on from another place, from 0 to 1
void RS_astStartPlaying(AstHandler &animation); // starts to play
void RS_astStartOverlay(AstHandler &animation, unsigned char number, float speed, int weights, float time); // starts a second one on top; weights: which of part_weights
int RS_astHasOverlay(const AstHandler &animation); // whether there is such a second one
void RS_astFadeOutOverlay(AstHandler &animation, float time); // fades that out
float RS_astGetOverlayProgress(AstHandler *animation); // how much of that is over, from 0 to 1
float RS_astGetBlend(const AstHandler &animation); // how far the two animations that blend over the first one are blended in, 0 to 1: for a character those for aiming
Vec3 RS_astGetAnimationVelocity(const AstHandler &animation); // how the clips that play move the model, in units per second
void RS_astStopAll(AstHandler &animation); // stops all animations at once, before its object loses its model
// Gives an object its set of animations. clips: which AstClips; flags: AstHandler::player_kind.
void RS_astLoadAnimations(AstHandler &animation, int clips, const AnimationSet *set, const char *class_name, const char *const *names, int count, int flags);
void RS_astLoadPartWeights(AstHandler &animation, int model_handle); // loads which parts of the model the animations on top move, from the file "<model>_aw"
Vec3 RS_astGetFirstAnimationVelocity(const AstHandler &animation); // how the first clip that plays moves the model, in units per second
int RS_astIsPlaying(const AstHandler &animation); // whether it has an animation that has not ended yet
void RS_astSetVelocityParts(AstHandler &animation, int x_part, int y_part, int z_part); // the parts that say how the animations move the object
float RS_astGetPartValue(const AstHandler &animation, int part); // the value that a part of the model has
void RS_astSetPartVector(AstHandler &animation, int part, const Vec3 *value); // as RS_astSetPartValue, for a part with three numbers
void RS_characterGetUprightAxes(const R3Object *object, Vec3 *axes); // its axes as if it stood upright and pointed the same way
// Gives an object a second model with animations of its own (as RS_astLoadAnimations), which moves with the first one. model_instance: where its handle is.
void RS_astAddSecondModel(AstHandler &animation, int clips, const char *class_name, const char *const *names, int count, const int *model_instance);
void RS_astSetEventCallback(AstHandler &animation, void (*callback)(AnimEvent *event)); // called for the events of its animations
void RS_astPlay(AstHandler &animation, unsigned char number, float speed, int flags); // starts an animation; flags: see ANIMATION_SPEED_AHEAD
void RS_astSetSpeed(AstHandler &animation, float speed, int flags); // changes the speed of what plays; flags: the same
void RS_astRestart(AstHandler &animation); // starts the animation from the beginning again

// The traps on Endor.
void RS_trapUpdate(EndorTrap *trap); // updates what they share
void RS_logStackInitLog(OBJendorRollingLog *log, L3DendorRollingLog *l3d_obj); // sets up one log of a stack
void RS_logStackRoll(OBJendorRollingLog *log, int starter_handle); // makes the whole stack roll
void RS_logHitObjects(OBJendorRollingLog *log, const Transform *transform, const BoundingBox *box); // crushes what the log rolls over
void RS_catapultThrowStone(OBJendorCatapult *catapult, const Vec3 *target); // throws one stone
void RS_catapultStoneCheckHit(OBJendorCatapultAmmo *stone, Transform *transform); // looks whether the stone hits something
void RS_catapultStoneInit(OBJendorCatapultAmmo *stone, const char *model_name); // and gives it its model
void RS_smashingLogsStart(OBJendorSmashingLog *log, int starter_handle); // makes a log and its partner swing; starter_handle: who made it, or -1
void RS_smashingLogStartAfter(OBJendorSmashingLog *log, float delay, int starter_handle); // makes a single one swing after so many seconds

}

// Finds a route from where the object is to a waypoint and returns whether there is one. RS_roamFindRoute does the same.
inline int RS_findRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route, float distance, u16 *place, float *rest)
{
    roaming->flags &= ~ROAMING_NOTICES_CIRCLES;
    int flags = roaming->RS_getWaypointFlags();
    if ((u16)roaming->waypoint == NO_WAYPOINT)
        roaming->waypoint = RS_waypointFindNearest(&roaming->move->object->transform.position, flags, 10000000.0f);
    if (!RS_waypointFindRoute((u16)roaming->waypoint, to, route->waypoints, MAX_ROUTE_WAYPOINTS, flags, distance, place, rest))
        return 0;
    route->place = 0;
    return 1;
}

// Turns it along a route; returns 1 when it is there. RS_roamFollowRoute does the same.
inline int RS_followRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route)
{
    Vec3 place;
    if (RS_roamAdvanceRoute(roaming, to, route, &place))
        return 1;
    float ahead;
    int is_avoiding;
    RS_roamSteerTowards(roaming, &roaming->move->object->RS_changeTransform(), &place, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
    return 0;
}

// Whether a place is on stairs: in one of the objects with the name "audio_Stairs" (GRP_CHARACTERS, given by OBJaudioObject::RS_initFromLevel).
inline int RS_isOnStairs(const Transform *place)
{
    ObjectIterator iterator;

    for (int handle = RS_objectIterFirst(GRP_CHARACTERS, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        if (static_cast<OBJaudioObject *>(RS_handleToObject(handle))->RS_isOnStairs(place))
            return 1;
    }
    return 0;
}

inline float OBJrebelTransportAI::RS_getLandedHeight(const Transform &transform, const Transform &moved)
{
    float ground = RS_aiMoveGetGroundHeight(this, moved.position.u.values[0], moved.position.u.values[1], moved.position.u.values[2], 0, 0, 0, 0);
    Vec3 lowest;
    lowest.u.values[1] = transform.position.u.values[1] - 20.0f;
    return ground - (lowest.u.values[1] - transform.position.u.values[1]);
}

// The values that all blokes start with.
inline void RS_resetBloke(OBJbloke *bloke)
{
    bloke->frame = 0.0f;
    bloke->state = BLOKE_MOVES;
    bloke->next_state = BLOKE_NO_STATE;
    bloke->state_wait = 0.0f;
}

// OBJcalamariCruiser::RS_init
inline void RS_setUpCalamariCruiser(OBJcalamariCruiser *cruiser)
{
    cruiser->RS_setSoundOn(1);
    cruiser->node_names = &calamari_cruiser_node_names;
    RS_objectAddDrawFlags(cruiser, 0, DRAW_ENGINES);
    cruiser->RS_initWeapon(cruiser);
}

// OBJblockadeRunner::RS_init
inline void RS_setUpBlockadeRunner(OBJblockadeRunner *ship)
{
    ship->RS_setSoundOn(1);
    ship->node_names = &blockade_runner_node_names;
    RS_objectAddDrawFlags(ship, SHADOW_FAR_DETAIL, DRAW_ENGINES);
}

// OBJcalamariCruiser::RS_free
inline void RS_releaseCalamariCruiser(OBJcalamariCruiser *cruiser)
{
    cruiser->RS_setSoundOn(0);
    RS_weaponsRelease(*cruiser);
    if (cruiser->model_handle) {
        RS_modelInstanceRemove(cruiser->model_handle);
        cruiser->model_handle = 0;
    }
}

// RS_init, RS_update, RS_free and RS_create of classes that are made from templates: each of them once, for all who call it.
extern "C" void OBJhanCharacterIK__RS_init(HanCharacter *character);

extern "C" void OBJhanCharacterIK__RS_update(HanCharacter &character);

extern "C" void OBJimperialDrone__RS_update(ImperialDrone &craft);

extern "C" void OBJleiaCharacterIK__RS_update(LeiaCharacter &character);

extern "C" void OBJlukeCharacterIK__RS_init(LukeCharacter *character);

extern "C" void OBJqueequayCharacter__RS_update(OBJqueequayCharacter<TrooperCharacter> *character);

extern "C" void OBJrepublicGunshipAI__RS_updateCraftAI(OBJcraftAI<OBJrepublicGunshipAI, RepublicGunship, AIMOVE> *ship); // updates the ship itself and its AI

extern "C" void OBJrepublicGunship__RS_update(RepublicGunship &craft);
extern "C" void OBJleiaCharacterIK__RS_free(R3Object *object);
extern "C" RepublicGunship *OBJrepublicGunship__RS_create(int type);

extern "C" void OBJsailBarge__RS_update(SailBarge &craft);

extern "C" void OBJskiffAI__RS_updateCraftAI(OBJcraftAI<OBJskiffAI, Skiff, AIMOVE> *skiff);

extern "C" void OBJskiff__RS_update(Skiff &craft);

extern "C" void OBJstormTrooperPadCharacterAI__RS_initFromLevel(StormTrooperPadCharacterAI *character, void *record);

extern "C" void RS_blokeLoadModel(OBJbloke *bloke); // gives him the model that RS_getModelName says

extern "C" void RS_roamChaseCheckCrash(AIMOVEfreeRoaming *roaming, Transform *transform); // looks whether it flies into something while it may ram

// Lets a character of type 1 that stands still play its second animation for standing, once a second. character is not used.
extern "C" void RS_roamUpdateIdleAnimation(AIMOVEfreeRoaming *roaming, OBJcharacter *character);

#endif

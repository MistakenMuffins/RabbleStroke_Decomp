// The classes OBJcharacter and AIMOVEcharacter.

class type_info;
#pragma implementation "OBJcharacter"
#pragma implementation "AIMOVEcharacter"

#include "ai/ai_collision.h"
#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "characters/pickup.h"
#include "characters/figure_pictures.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/object_create.h"
#include "math/velocity.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "portals/portals.h"
#include "tiles/tile_map.h"
#include "weapons/weapon.h"

extern float second_jump_speed; // the speed of a second jump
extern float second_jump_least_speed; // it can only jump a second time while it is faster than this
extern float jump_acceleration_change; // how much rise_acceleration changes in a second on the way up
extern float landing_seconds; // what jump_seconds starts with when a character lands
extern L3DcommonObject dropped_health_pack; // for the health pack that he leaves
extern Sphere hidden_character_sphere; // what OBJcharacter::RS_getSphere returns while the character has no model

// Decides by its distance how a character is drawn: near ones as a model, those far away as a picture, and between them both, one fading into the other.
void OBJcharacter::RS_updateDetail()
{
    Transform &transform = this->transform;
    float distance = RS_camerasGetNearestZoomedDistance(&this->transform.position);
    float unchanged_distance = 20.0f;
    float picture_distance = 26.0f; // from here on there is a picture
    float middle_distance = 29.0f; // here both are fully there
    float model_distance = 32.0f; // from here on there is no model
    float factor = RS_getModelDistanceFactor();
    if (factor != 1.0f)
        distance = (distance - unchanged_distance) * factor + unchanged_distance;
    if (distance > picture_distance) {
        float step = transform.speed * 8.0f;
        far_step += frame_seconds * step;
        if (far_step >= 16.0f)
            far_step -= 16.0f;
    }
    int picture = RS_getPicture();
    if (distance > model_distance && picture != CHARACTER_PICTURE_NONE) {
        RS_characterHidePicture(this);
        RS_characterRemoveModel(this);
        model_opacity = 255;
    } else {
        if (distance > picture_distance && picture != CHARACTER_PICTURE_NONE) {
            RS_characterShowPicture(this);
            if (distance > middle_distance) {
                far_model_opacity = 255;
                model_opacity = 255 - (unsigned char)((distance - middle_distance) * 255.0f / (model_distance - middle_distance));
            } else {
                model_opacity = 255;
                far_model_opacity = (unsigned char)((distance - picture_distance) * 255.0f / (middle_distance - picture_distance));
            }
        } else {
            RS_characterHidePicture(this);
            model_opacity = 255;
        }
        RS_characterLoadModel(this);
    }
}

// Works out how the animation of a character moves it in this frame (animation_velocity), from the place that it has reached since the last frame.
void RS_characterUpdateAnimationVelocity(OBJcharacter *character)
{
    character->animation_velocity.RS_clear();
    if (fn_8003E6EC(frame_seconds, 0.0f, 0.000001f))
        return;
    AstHandler &animation = *character;
    if (RS_astGetProgress(&animation) - character->last_animation_place < 0.0f) {
        character->last_animation_place = 0.0f;
        character->last_animation_move.RS_clear();
    }
    Vec3 way = character->RS_getAnimationStep();
    character->animation_velocity.RS_setScaled(way, 1.0f / frame_seconds);
    character->last_animation_place = RS_astGetProgress(&animation);
    Vec3 place = character->RS_getAnimationPlace();
    character->last_animation_move = place;
}

// How long it may take until the animation moves on: longer if the character is far away.
inline float RS_getStepTime(float distance, float near, float far, float shortest, float longest)
{
    float time = (distance - near) * (longest / (far - near)) + shortest;
    if (time <= shortest)
        time = shortest;
    else if (time >= longest)
        time = longest;
    return time;
}

// Updates a character for one frame: what follows after a hit or its death, its weapons, and its animation.
void OBJcharacter::RS_update()
{
    Transform &transform = this->transform;
    float distance = RS_camerasGetNearestZoomedDistance(&this->transform.position);
    if (action == CHARACTER_IS_DEAD) {
        if (hit_time == 0.0f) {
            time_until_gone -= frame_seconds;
            if (time_until_gone <= 0.0f) {
                RS_objectRemove(this);
                return;
            }
        }
        if (!(character_flags & CHARACTER_FLAG_DEATH_OVER)) {
            AstHandler &animation = *this;
            if (RS_astGetProgress(&animation) >= 1.0f) {
                character_flags |= CHARACTER_FLAG_DEATH_OVER;
                // From now on it counts as ground that others stand on (RS_groundFindHeight has this type), unless the first player has an AT-ST or an AT-PT.
                if (!RS_objectHasType(this, GRP_DEAD_CHARACTERS)) {
                    PLAYER *player = player_manager->RS_getPlayer(0);
                    if (!player || !(RS_isType(player, PLAYER::PLAYER_TYPE_ATST) || RS_isType(player, PLAYER::PLAYER_TYPE_ATPT)))
                        RS_objectAddType(this, GRP_DEAD_CHARACTERS);
                }
            }
        }
    } else if (action == CHARACTER_IS_HIT) {
        RS_changeTransform();
        if (hit_time > 0.0f)
            hit_time -= frame_seconds;
        else
            RS_characterSetAction(this, CHARACTER_STANDS);
    }
    if (next_weapon_type != NO_WEAPON_YET) {
        OBJcharacterWeapon *weapon = RS_characterGetWeapon(this);
        if (weapon) {
            if (weapon->weapon_state == 2)
                RS_makeWeapon();
        } else {
            RS_makeWeapon();
        }
    }
    if (RS_weaponTypeIsLightSaber(weapon_type)) {
        R3Object *saber = RS_handleToObject(weapon_handle);
        RS_updateSaberArm(saber);
    } else if (weapon_type == OBJcharacterWeapon::WEAPON_TYPE_HARPOON) {
        RS_harpoonUpdateAim((OBJcharacterWeaponHarpoon *)RS_handleToObject(weapon_handle), &gun_yaw, &gun_pitch);
    }
    if (!aims_weapon)
        RS_relaxAim();
    if (unk_213 != 127) {
        if (unk_213 == 0) {
            // works out how long this animation step has to be at this distance, but nothing takes the result.
            RS_getStepTime(distance, 6.0f, 50.0f, 1.0f / game_frame_rate, 3.0f / game_frame_rate);
        } else {
            unk_213 = 0;
        }
    }
    if (!(character_flags & CHARACTER_FLAG_DEATH_OVER)) {
        AstHandler &animation = *this;
        RS_astUpdate(animation);
        if (animation.RS_hasPlayer()) {
            animation_place = RS_astGetProgress(&animation);
            if (animation_place > 1.0f)
                animation_place = 1.0f;
        } else { // without a model: the place in the animation for its picture, and the sounds of its two steps
            int kind = RS_getAnimationKind();
            if (kind == FIGURE_WALKS || kind == FIGURE_RUNS) {
                float steps = kind == FIGURE_RUNS ? 0.375f : 0.32258064f; // the part of the animation that belongs to one meter
                steps *= transform.speed;
                animation_place += frame_seconds * steps;
                if (animation_place >= 1.0f)
                    last_step_place = animation_place = animation_place - 1.0f;
                if (model_state == CHARACTER_HIDDEN) {
                    if (kind == FIGURE_WALKS && ((animation_place > 0.324f && last_step_place < 0.324f)
                                      || (animation_place > 0.784f && last_step_place < 0.784f))) {
                        last_step_place = animation_place;
                        RS_playFootstep(0, 0, 1);
                    }
                    if (kind == FIGURE_RUNS && ((animation_place > 0.375f && last_step_place < 0.375f)
                                      || (animation_place > 0.875f && last_step_place < 0.875f))) {
                        last_step_place = animation_place;
                        RS_playFootstep(0, 0, 1);
                    }
                }
            } else if (kind == FIGURE_DIES) {
                if (animation_place < 1.0f) {
                    animation_place += frame_seconds * 0.8;
                    if (animation_place > 1.0f)
                        animation_place = 1.0f;
                }
            } else {
                last_step_place = animation_place = 0.0f;
            }
        }
        RS_characterUpdateAnimationVelocity(this);
    }
    if (far_model_instance)
        RS_modelInstanceForgetSphere(far_model_instance);
    RS_aiCollisionMove(&nearby, &transform);
    OBJcharacterWeapon *weapon = (OBJcharacterWeapon *)RS_handleToObject(weapon_handle);
    if (weapon)
        weapon->RS_moveToHand();
    weapon = (OBJcharacterWeapon *)RS_handleToObject(second_weapon_handle);
    if (weapon)
        weapon->RS_moveToHand();
    weapon = (OBJcharacterWeapon *)RS_handleToObject(grenade_handle);
    if (weapon)
        weapon->RS_moveToHand();
}

// Draws a character: its model, or from far away a picture of it. shown: its model_state, or its far_model_state, where 1 (as CHARACTER_HIDDEN) is a picture,
// too. A dead one fades out while time_until_gone goes to 0.
void RS_characterDraw(OBJcharacter *character, int mode, int model, int shown, unsigned char opacity)
{
    switch (mode) {
    case DRAW_PREPARE:
        if (shown != CHARACTER_HIDDEN)
            RS_objectDrawModel(*character, DRAW_PREPARE, model);
        break;
    case DRAW_NORMAL:
        if (character->action == CHARACTER_IS_DEAD)
            opacity = (unsigned char)(opacity * character->time_until_gone);
        if (shown != CHARACTER_HIDDEN) {
            RS_modelInstanceSetOpacity(model, opacity);
            RS_objectDrawModel(*character, DRAW_NORMAL, model);
        } else if (RS_objectIsInHiddenRooms(character) != 1) {
            int animation = character->RS_getAnimationKind();
            float column = RS_figurePicturesGetFrameCount(animation);
            float part = character->animation_place;
            if (part >= 1.0f && animation != FIGURE_DIES)
                part = 0.0f;
            column *= part;
            if ((animation == FIGURE_DIES || animation == FIGURE_STANDS) && column >= RS_figurePicturesGetFrameCount(animation) - 1)
                column = RS_figurePicturesGetFrameCount(animation) - 1;
            int picture = character->RS_getPicture() + 1;
            if (animation == FIGURE_DIES) { // no pictures show how it falls: it stands for the first half, and lies dead for the second one
                if (part > 0.5f) {
                    picture += CHARACTER_PICTURE_COUNT; // those of a dead one
                    column = 0.0f;
                    animation = FIGURE_STANDS;
                } else {
                    animation = FIGURE_STANDS;
                    column = 0.0f;
                }
            }
            int target_kind = character->draw_flags & DRAW_IN_TARGET_COMPUTER ? character->target_mode : 0;
            const Vec3 &position = character->transform.position;
            const Vec3 &forward = character->transform.rotation[2];
            int room = character->rooms.count ? character->rooms.rooms[0] : 0xffff;
            RS_figurePicturesAdd(position, forward, FIGURE_TEXTURE_CHARACTERS, animation, 1.0f, column, opacity, 1, character->picture_kind,
                room, picture, target_kind);
        }
        break;
    case 8: // its image in the ground, only while model_state still says nothing
        if (shown == CHARACTER_LOADING || shown == 0)
            RS_objectDrawModel(*character, 8, character->model_handle);
        break;
    }
}

// Gives a character its model, unless it has it already, and the weapon in its hand.
void RS_characterLoadModel(OBJcharacter *character)
{
    if (character->model_state != CHARACTER_SHOWN) {
        AstHandler &animation = *character;

        if (character->model_state == CHARACTER_LOADING)
            RS_astGetProgress(&animation);
        RS_objectSetModelByName(character, character->RS_getModelName(), 4, 0);
        RS_astStartPlaying(animation);
        if (character->action == CHARACTER_IS_DEAD) {
            RS_astSetProgress(animation, character->animation_place);
            if (character->character_flags & CHARACTER_FLAG_DEATH_OVER)
                RS_astUpdate(animation);
        }
        if (character->unk_213 != 127)
            character->unk_213 = 1;
        character->last_step_place = character->animation_place = RS_astGetProgress(&animation);
        character->model_state = CHARACTER_SHOWN;
        if (character->next_weapon_type == NO_WEAPON_YET && character->weapon_type != NO_WEAPON && character->weapon_handle == NO_HANDLE) {
            character->next_weapon_type = character->weapon_type;
            character->RS_makeWeapon();
        }
        RS_objectFindAimNodes(character, 0);
    }
}

// Reads the pictures that stand for a character's model from far away, unless they are there already.
void RS_characterLoadPictures(OBJcharacter *character)
{
    int kind = character->RS_getPicture();
    if (kind != CHARACTER_PICTURE_NONE && !character_picture_lists[0][kind]) {
        const char *const file_names[CHARACTER_PICTURE_COUNT] = {"snowTrooperSpriteBundle", "stormTrooperBotSpriteBundle", "stormCommandoSpriteBundle",
            "rebelSnowTrooperSpriteBundle", "ewokSpriteBundle", "battleDroidSpriteBundle"};
        const char *file_name = file_names[kind];
        if (!RS_textureFind(file_name, 0)) {
            RS_debugPrint("Tell Tony to add %s!!\n", file_name);
            return;
        }
        character_picture_lists[0][kind] = new SidePictureList(file_name, 3, 8);
        RS_sidePictureListLoad(character_picture_lists[0][kind]);
    }
    RS_characterLoadDeadPictures(character);
}

// Reads the pictures that stand for the model of a dead character from far away, unless they are there already.
void RS_characterLoadDeadPictures(OBJcharacter *character)
{
    int kind = character->RS_getPicture();
    SidePictureList **lists = character_picture_lists[1];
    if (kind != CHARACTER_PICTURE_NONE && !lists[kind]) {
        const char *const file_names[CHARACTER_PICTURE_COUNT] = {"snowTrooperDeadSpriteBundle", "stormTrooperBotDeadSpriteBundle",
            "stormCommandoDeadSpriteBundle", "rebelSnowTrooperDeadSpriteBundle", "ewokDeadSpriteBundle", "battleDroidDeadSpriteBundle"};
        const char *file_name = file_names[kind];
        if (!RS_textureFind(file_name, 0)) {
            RS_debugPrint("Tell Tony to add %s!!\n", file_name);
            return;
        }
        lists[kind] = new SidePictureList(file_name, 1, 8);
        RS_sidePictureListLoad(lists[kind]);
    }
}

// A character jumps, higher the further the button is pressed. Without is_in_air only if it is allowed to and is not in the air yet.
void RS_characterJump(OBJcharacter &character, float button, unsigned int kind, int is_in_air)
{
    if (!is_in_air && (character.jump_state || !character.can_jump))
        return;
    character.jump_state = JUMP_IN_AIR;
    if (button >= high_jump_button) {
        character.rise_speed = high_jump_speed;
        character.jump_height = 3;
    } else if (button >= medium_jump_button) {
        character.rise_speed = medium_jump_speed;
        character.jump_height = 2;
    } else {
        character.rise_speed = low_jump_speed;
        character.jump_height = 1;
    }
    character.rise_acceleration = jump_acceleration_start;
    character.jump_seconds = 0.0f;
    character.second_jump_state = 0;
    character.can_jump = 0;
    character.fall_height = -100.0f;
    character.jump_kind = kind;
    character.has_struck = character.RS_isStriking();
    int animation;
    switch (kind) {
    case 1: animation = character.RS_getForwardJumpAnimation(); break; // ahead
    case 2: animation = character.RS_getBackwardJumpAnimation(); break; // back
    case 0: // on the spot
    default: animation = character.RS_getJumpAnimation(); break;
    }
    RS_astPlay(character, animation, 1.0f, 0);
    RS_eventPlayAtObject(character, "player_character_jump");
}

// What a character does while it is in the air, for one frame: it moves up and down, jumps higher while the button is held, jumps a second time, and
// lands. On the ground it may jump again as soon as the button is let go. way: which way the player moves it, or 0;
// moving ends the animation for landing.
void RS_characterUpdateJump(OBJcharacter &character, float button, Transform *transform, const Vec3 *way, int can_jump_twice)
{
    if (character.jump_state == JUMP_LANDS) {
        if (!character.RS_isStriking()) {
            float speed = 0.0f;
            if (way) {
                Vec3 flat_way = *way;
                flat_way.u.values[1] = 0.0f;
                if (!RS_isNear(flat_way, zero_vector))
                    speed = RS_vec3Length(&flat_way);
            }
            character.jump_seconds -= frame_seconds;
            if (character.jump_seconds > 0.0f && speed <= 0.1f)
                return;
        }
        character.jump_state = JUMP_NONE;
    } else if (character.jump_state) {
        float height = transform->position.u.values[1];
        float ground = RS_groundFindHeightNear(&transform->position, 0, 1);
        if (character.rise_speed > 0.0f)
            character.rise_acceleration += jump_acceleration_change * frame_seconds;
        character.rise_speed += character.rise_acceleration * frame_seconds;
        height += character.rise_speed * frame_seconds;
        if (height < ground) {
            RS_characterPlayLandingSound(&character);
            character.second_jump_state = 0;
            transform->velocity.u.values[1] = character.rise_speed;
            transform->position.u.values[1] = ground;
            transform->speed = RS_vec3Length(&transform->velocity);
            Vec3 flat_way = transform->velocity;
            flat_way.u.values[1] = 0.0f;
            float speed = 0.0f;
            if (!RS_isNear(flat_way, zero_vector))
                speed = RS_vec3Normalize(&flat_way);
            // No animation for landing after a short jump, or when it moves on or strikes.
            if (character.jump_seconds < 0.5f || speed > 1.0f || character.RS_isStriking() || character.has_struck) {
                character.jump_state = JUMP_NONE;
            } else {
                RS_astPlay(character, character.RS_getLandAnimation(), 1.0f, 0);
                character.jump_state = JUMP_LANDS;
                character.jump_seconds = landing_seconds;
            }
        } else {
            transform->position.u.values[1] = height;
            character.jump_seconds += frame_seconds;
            if (character.jump_height == 3 && button < 0.8f && !character.second_jump_state)
                character.second_jump_state = 1;
            // In the first 10 frames it can still become a higher jump, as if it had been that from the start.
            if (character.jump_seconds < 10.0f / game_frame_rate) {
                int new_height = 0;
                if (character.jump_height == 1) {
                    if (button >= high_jump_button)
                        new_height = 3;
                    else if (button >= medium_jump_button)
                        new_height = 2;
                } else if (character.jump_height == 2) {
                    if (button >= high_jump_button)
                        new_height = 3;
                }
                if (new_height) {
                    character.jump_height = new_height;
                    float speed = new_height == 2 ? medium_jump_speed : high_jump_speed;
                    speed = character.rise_acceleration * character.jump_seconds + speed;
                    if (character.rise_speed < speed)
                        character.rise_speed = speed;
                }
            } else if (can_jump_twice && character.second_jump_state == 1 && character.rise_speed > second_jump_least_speed && button == 1.0f) {
                character.second_jump_state = 2;
                character.can_jump = 0;
                character.rise_speed = second_jump_speed;
                RS_astPlay(character, character.RS_getDoubleJumpAnimation(), 1.4f, 0);
                character.fall_height = -100.0f;
                RS_eventPlayAtObject(character, "player_character_doublejump");
            } else if (character.jump_seconds < 0.2f && character.second_jump_state == 1 && character.jump_kind == 1) {
                // The button was let go at once: a jump ahead becomes one on the spot.
                RS_astPlay(character, character.RS_getJumpAnimation(), 1.0f, 0);
                character.jump_kind = 0;
            }
            // On the way down, from 5 meters above the ground on, the animation for falling shows how near the ground is.
            if (character.fall_height == -100.0f) {
                float highest = 5.0f;
                if (character.rise_speed < 0.0f) {
                    if (character.second_jump_state == 2 && RS_astIsPlaying(character))
                        return;
                    float above_ground = transform->position.u.values[1] - ground;
                    if (above_ground >= 0.5f) {
                        if (above_ground < highest) {
                            RS_astPlay(character, character.RS_getFallAnimation(), 0.0f, 0);
                            character.fall_height = above_ground;
                            if (above_ground < 0.0001f)
                                character.fall_height = 1.0f;
                        }
                    } else {
                        character.fall_height = 1.0f;
                    }
                }
            } else {
                float part = (transform->position.u.values[1] - ground) / character.fall_height;
                if (part > 1.0f)
                    part = 1.0f;
                else if (part < 0.0f)
                    part = 0.0f;
                RS_astSetProgress(character, 1.0f - part);
            }
        }
    } else {
        if (RS_isNearZero(button))
            character.can_jump = 1;
    }
}

// The sound when a character comes down after a jump, by what the ground is made of there.
void RS_characterPlayLandingSound(OBJcharacter *character)
{
    int node = character->RS_getFootNode(0);
    Transform foot;
    const Transform *place;
    if (node == -1) {
        place = &character->transform;
    } else {
        RS_modelGetNodeTransform(&foot, character->model_handle, &character->transform, node);
        place = &foot;
    }
    switch (RS_footstepGetSurface(place->position, 1)) {
    case SURFACE_GRASS: RS_eventPlayAtObject(*character, "player_character_landon_grass"); break;
    case SURFACE_WATER: RS_eventPlayAtObject(*character, "player_charatcer_landon_water"); break; // spelled like this in the sound data
    case SURFACE_GROUND: RS_eventPlayAtObject(*character, "player_character_landon_ground"); break;
    case SURFACE_GRITTY: RS_eventPlayAtObject(*character, "player_character_landon_gritty"); break;
    case SURFACE_SNOW: RS_eventPlayAtObject(*character, "player_character_landon_snow"); break;
    case SURFACE_METAL: RS_eventPlayAtObject(*character, "player_character_landon_metal"); break;
    case SURFACE_MUD: RS_eventPlayAtObject(*character, "player_character_landon_mud"); break;
    case SURFACE_GRAVEL: RS_eventPlayAtObject(*character, "player_character_landon_gravel"); break;
    case SURFACE_DIRT: RS_eventPlayAtObject(*character, "player_character_landon_dirt"); break;
    default: RS_eventPlayAtObject(*character, "player_character_landon_ground"); break;
    }
}

// Goes on with the crouching of a character: it goes down, stays there, and gets up again when the player lets go of the
// button.
void RS_characterUpdateCrouch(OBJcharacter &character, float button)
{
    if (character.crouch_state == CROUCH_NONE)
        return;
    if (character.crouch_state == CROUCH_ENDS) {
        if (RS_astGetProgress(&character) >= 0.5f)
            character.crouch_state = CROUCH_NONE;
    } else if (button == 0.0f) {
        if (character.crouch_state == CROUCH_STARTS) {
            character.crouch_state = CROUCH_NONE;
        } else {
            character.crouch_state = CROUCH_ENDS;
            int animation = character.RS_getStandUpAnimation();
            RS_astPlay(character, animation, 3.0f, 0);
        }
    } else if (character.crouch_state == CROUCH_STARTS) {
        if (RS_astGetProgress(&character) >= 1.0f) {
            character.crouch_state = CROUCH_STAYS;
            RS_astPlay(character, character.RS_getCrouchedAnimation(), 1.0f, 0);
        }
    }
}

// Something has hit a character: starts the effect for that. It goes on the ground hit of the message, or without one at the character's middle.
void OBJcharacter::RS_showHit(Message *message)
{
    if (message->type == MESSAGE_FROM_SCRIPT)
        return;
    RS_hitPlaySound(message);
    if (!message->hit) {
        Vec3 place = transform.position;
        GroundHit hit;
        Message new_message;
        place.u.values[1] += 0.6f;
        hit.RS_setNoObject(place);
        hit.RS_setNormal(transform.rotation[2]);
        RS_initMessage(new_message);
        new_message.hit = &hit;
        RS_eventPlayFromHitAtObject(this, &new_message, "VFX_characterHit");
    } else {
        RS_eventPlayFromHitAtObject(this, message, "VFX_characterHit");
    }
}

// Puts a weapon that shoots into its hand.
inline void RS_holdGun(OBJcharacter *character, OBJcharacterWeapon *weapon, int node)
{
    RS_characterWeaponSetOwner(weapon, character->handle, node);
    character->weapon_handle = weapon->WObject::handle;
    character->RS_setMuzzleObject(character->weapon_handle);
}

// A character gets the weapon that RS_characterSetWeaponType has chosen: takes away the one that it holds, makes the new one and puts it into its hand.
void RS_characterMakeWeapon(OBJcharacter *character, int node)
{
    character->weapon_type = character->next_weapon_type;
    if (character->weapon_handle != NO_HANDLE) {
        RS_objectRemoveByHandle(character->weapon_handle);
        character->weapon_handle = NO_HANDLE;
    }
    if (character->model_state != CHARACTER_HIDDEN) {
        switch (character->weapon_type) {
        case NO_WEAPON:
            character->RS_stopAiming();
            break;
        case OBJcharacterWeapon::WEAPON_TYPE_BLASTER: {
            OBJcharacterWeaponBlaster *weapon = OBJcharacterWeaponBlaster::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0, character->RS_getBlasterModelName());
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_HAN: {
            OBJcharacterWeaponHansBlaster *weapon = OBJcharacterWeaponHansBlaster::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0, 0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_TROOPER_BLASTER: {
            OBJcharacterWeaponRebelTrooperBlaster *weapon = OBJcharacterWeaponRebelTrooperBlaster::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_RIFLE: {
            OBJcharacterWeaponRifle *weapon = OBJcharacterWeaponRifle::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_SNOW_TROOPER: {
            OBJcharacterWeaponSnowTrooperRifle *weapon = OBJcharacterWeaponSnowTrooperRifle::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_REBEL_TROOPER: {
            OBJcharacterWeaponRebelTrooperRifle *weapon = OBJcharacterWeaponRebelTrooperRifle::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_STORM_TROOPER: {
            OBJcharacterWeaponStormTrooperLongRifle *weapon = OBJcharacterWeaponStormTrooperLongRifle::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_STUN_RIFLE: {
            OBJcharacterWeaponStunRifle *weapon = OBJcharacterWeaponStunRifle::RS_create(GRP_LASER_OBJECTS);
            weapon->RS_initOwnType(0);
            RS_holdGun(character, weapon, node);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_SABER_1:
        case OBJcharacterWeapon::WEAPON_TYPE_SABER_2: {
            const Vec3 *weapon_vector = 0; // with one he takes the saber out at once, else it rests
            if (character->has_weapon_vector)
                weapon_vector = &character->weapon_vector;
            OBJcharacterWeaponLightSaber *saber = OBJcharacterWeaponLightSaber::RS_create(GRP_LASER_OBJECTS);
            saber->RS_init(character->weapon_type, weapon_vector, 0);
            RS_characterWeaponSetOwner(saber, character->handle, node);
            character->weapon_handle = saber->WObject::handle;
            character->RS_setMuzzleObject(NO_HANDLE);
            character->RS_onGotSaber(saber);
            break;
        }
        case OBJcharacterWeapon::WEAPON_TYPE_HARPOON: {
            OBJcharacterWeaponHarpoon *harpoon = OBJcharacterWeaponHarpoon::RS_create(GRP_LASER_OBJECTS);
            RS_harpoonInit(harpoon, character->weapon_type);
            RS_characterWeaponSetOwner(harpoon, character->handle, node);
            character->weapon_handle = harpoon->WObject::handle;
            RS_harpoonInitAim(harpoon, &character->gun_yaw, &character->gun_pitch);
            character->RS_setMuzzleObject(NO_HANDLE);
            break;
        }
        }
    }
    character->next_weapon_type = NO_WEAPON_YET;
    character->RS_onWeaponChanged();
    if (character->character_flags & CHARACTER_FLAG_HIDDEN) {
        OBJcharacterWeapon *weapon = RS_characterGetWeapon(character);
        if (weapon) {
            weapon->RS_setHidden(1, 0);
            weapon->RS_hide(1);
        }
    }
}

// Moves a number towards another one, at most by step.
inline void RS_moveTowards(float &value, const float &wanted, float step)
{
    if (value > wanted) {
        value -= step;
        if (value < wanted)
            value = wanted;
    } else if (value < wanted) {
        value += step;
        if (value > wanted)
            value = wanted;
    }
}

// Lets two of the angles of a character go back to 0, by 100 degrees in a second: those for the way that it shoots or looks.
void OBJcharacter::RS_relaxAim()
{
    float step = frame_seconds * 1.7453293f;

    RS_moveTowards(gun_yaw, 0.0f, step);
    RS_moveTowards(gun_pitch, 0.0f, step);
}

// How far a shot misses along one axis.
inline float RS_getShotError(float least, float most)
{
    float error = RS_randRange(least, most);
    if ((RS_randInt() & 0xff00) > 0x8000)
        error = -error;
    return error;
}

// Where a shot of a character starts, and where it flies: from its middle towards what it aims at, but not exactly. A laser
// of a figure on foot asks for this while the character has no model (OBJGndBlokeLaser::RS_getMuzzle).
void RS_characterGetMuzzle(OBJcharacter *character, MuzzlePlace *result)
{
    result->transform = character->transform;
    result->transform.position.u.values[1] += 1.0f;
    result->owner_handle = character->handle;
    result->object_handle = NO_HANDLE;
    AI *ai = dynamic_cast<AI *>(character);
    if (ai) {
        WeaponTarget *weapon_target = RS_aiGetWeaponTarget(ai);
        if (weapon_target) {
            R3Object *target = RS_handleToObject(weapon_target->object_handle);
            if (target) {
                Vec3 place;
                if (!target->RS_getAimPoint(weapon_target->point, &place))
                    place = target->RS_seeTransform().position;
                place.u.values[0] += RS_getShotError(0.5f, 3.0f);
                place.u.values[1] += RS_getShotError(0.5f, 3.0f);
                place.u.values[2] += RS_getShotError(0.5f, 3.0f);
                RS_transformTurnTowards(&result->transform, &place, 0.7853982f);
                RS_transformRotateAxisDeg(&result->transform, &y_vector, character->gun_yaw * 57.29578f);
                RS_mtxRotateLocalAxisDeg(&result->transform, 0, character->gun_pitch * 57.29578f);
            }
        }
    }
}

// Changes what a character does and starts the animation for that. One that is dead is no target any more and does not push others away.
void RS_characterSetAction(OBJcharacter *character, int action)
{
    int animation;

    character->action = action;
    switch (character->action) {
    case CHARACTER_STANDS:
        animation = character->RS_getStandAnimation();
        RS_astPlay(*character, animation, 1.0f, 0);
        break;
    case CHARACTER_TURNS_LEFT:
        animation = character->RS_getTurnLeftAnimation();
        RS_astPlay(*character, animation, 1.0f, 0);
        break;
    case CHARACTER_TURNS_RIGHT:
        animation = character->RS_getTurnRightAnimation();
        RS_astPlay(*character, animation, 1.0f, 0);
        break;
    case CHARACTER_STANDS_READY:
        animation = character->RS_getReadyAnimation();
        RS_astPlay(*character, animation, 1.0f, 0);
        break;
    case CHARACTER_WALKS: {
        int flags;
        animation = character->RS_getMoveAnimation(&flags);
        RS_astPlay(*character, animation, character->transform.speed, flags);
        break;
    }
    case CHARACTER_CROUCHES:
        animation = character->RS_getCrouchedAnimation();
        RS_astPlay(*character, animation, 1.0f, 0);
        break;
    case CHARACTER_IS_HIT:
        character->hit_time = RS_randRange(0.15f, 0.2f);
        break;
    case CHARACTER_IS_DEAD:
        character->hit_time = -1.0f;
        character->time_until_gone = 1.0f;
        RS_aiCollisionRemove(&character->nearby);
        if (RS_objectHasType(character, GRP_TARGET_CLASS_REBEL_GROUND_UNIT))
            RS_objectRemoveType(character, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
        if (RS_objectHasType(character, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT))
            RS_objectRemoveType(character, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
        RS_deadCharacterAdd(&ai_shared, character);
        character->animation_place = 0.0f;
        break;
    }
}

// Sets up the AI of a character from the level data: it stands, and where it is becomes its place.
void AIMOVEcharacter::RS_aiInit(void *record, int flags, int track_count)
{
    L3Dobject *l3d_obj = static_cast<L3Dobject *>(record);

    RS_aiMoveInit(this, l3d_obj, flags, track_count);
    OBJcharacter *character = RS_getCharacter();
    RS_characterSetAction(character, CHARACTER_STANDS);
    const Transform &transform = object->transform;
    object_place = transform.position;
    character->RS_setGroundHeight(transform.position.u.values[1]);
    wanted_head_yaw = 0.0f;
    wanted_head_pitch = 0.0f;
    unk_48 = 0;
    aims_at_target = 0;
    character->ground_height = transform.position.u.values[1];
    character->character_flags |= CHARACTER_FLAG_HAS_AI;
    character->RS_startLooking();
    if (!l3d_obj->RS_getBotInfo()) {
        L3DroamingPart *roaming = l3d_obj->RS_getRoamingPart();
        if (roaming) {
            if (roaming->nearby_radius != -1.0f)
                RS_aiCollisionSetRadius(RS_getNearby(), roaming->nearby_radius);
            if (!free_roaming && l3d_obj->object_class != L3D_CLASS_TAUN_TAUN_LUKE)
                RS_aiMoveWake(this, 1);
            if (free_roaming)
                free_roaming->RS_stand();
        }
    }
}

// Turns one of the angles that the character aims at towards the wanted one, by 45 degrees in a second.
inline void RS_turnAim(float &angle, const float &wanted, float seconds)
{
    if (angle > wanted) {
        angle -= seconds * 0.7853982f;
        if (angle < wanted)
            angle = wanted;
    } else if (angle < wanted) {
        angle += seconds * 0.7853982f;
        if (angle > wanted)
            angle = wanted;
    }
}

// Moves a character that the computer controls for one frame (AIMOVE::RS_aiUpdate). Its bot moves it, or its path or its free roaming, or a hit pushes it
// away. Then it gets the animation for what it does now: it stands, turns, crouches or walks. When its model is updated it turns its weapon and its head:
// to its target, or its head to the first player.
void AIMOVEcharacter::RS_aiUpdate(float seconds)
{
    OBJcharacter *character = RS_getCharacter();
    character->RS_undoLegOffset();
    if (action_delay != 0.0f) {
        action_delay -= seconds;
        if (action_delay < 0.0f)
            action_delay = 0.0f;
    }
    R3Object *object = this->object;
    Transform *transform = &object->RS_changeTransform();
    if (control == 2) {
        if (is_object_destroyed)
            RS_botUpdate(bot, seconds);
        AIMOVE::RS_aiUpdate(seconds);
    } else {
        RS_aiCollisionPushOut(RS_getNearby(), transform);
        if (character->action != CHARACTER_IS_HIT)
            AIMOVE::RS_aiUpdate(seconds);
        else {
            float push = character->hit_time * 8.0f;
            if (push > 0.7f)
                push = 0.7f;
            float distance = seconds * 7.0f;
            object->transform.position.RS_setAlong(object->transform.position, character->push_direction, push * distance);
            RS_setVelocity(transform, 0.0f, 0.0f, 0.0f);
            RS_checkCrash(transform);
        }
    }
    RS_setPlace(transform->position);

    int is_crouching = 0;
    if (character->model_state != CHARACTER_HIDDEN && character->far_model_state != 1 && control == 2 && bot->flags & BOT_CROUCHES)
        is_crouching = 1;
    switch (character->action) {
    case CHARACTER_STANDS:
    case CHARACTER_STANDS_READY:
        if (action_delay == 0.0f && transform->speed >= character->RS_getLeastWalkSpeed()) {
            RS_characterSetAction(character, CHARACTER_WALKS);
            action_delay = 0.0f;
        } else if (is_crouching)
            RS_characterSetAction(character, CHARACTER_CROUCHES);
        else if (bot) {
            if (bot->turn_speed > 0.0f) {
                RS_characterSetAction(character, CHARACTER_TURNS_LEFT);
                action_delay = 0.0f;
            } else if (bot->turn_speed < 0.0f) {
                RS_characterSetAction(character, CHARACTER_TURNS_RIGHT);
                action_delay = 0.0f;
            } else if (bot->targets.target != NO_HANDLE) {
                if (character->action == CHARACTER_STANDS)
                    RS_characterSetAction(character, CHARACTER_STANDS_READY);
            } else if (character->action == CHARACTER_STANDS_READY)
                RS_characterSetAction(character, CHARACTER_STANDS);
        }
        break;
    case CHARACTER_CROUCHES:
        if (action_delay == 0.0f && transform->speed >= character->RS_getLeastWalkSpeed()) {
            RS_characterSetAction(character, CHARACTER_WALKS);
            action_delay = 0.0f;
        } else if (!is_crouching) {
            RS_characterSetAction(character, CHARACTER_STANDS);
            action_delay = 0.0f;
        }
        break;
    case CHARACTER_TURNS_LEFT:
        if (action_delay == 0.0f) {
            if (transform->speed >= character->RS_getLeastWalkSpeed()) {
                RS_characterSetAction(character, CHARACTER_WALKS);
                action_delay = 0.0f;
            } else if (bot->turn_speed > 0.0f) {
                float speed = bot->turn_speed / (3.1415927f / 2.0);
                if (speed > 2.0f)
                    speed = 2.0f;
                RS_astSetSpeed(*character, speed, 0);
            } else if (bot->turn_speed == 0.0f) {
                RS_characterSetAction(character, CHARACTER_STANDS);
                action_delay = 0.0f;
            } else {
                RS_characterSetAction(character, CHARACTER_TURNS_RIGHT);
                action_delay = 0.0f;
            }
        }
        break;
    case CHARACTER_TURNS_RIGHT:
        if (action_delay == 0.0f) {
            if (transform->speed >= character->RS_getLeastWalkSpeed()) {
                RS_characterSetAction(character, CHARACTER_WALKS);
                action_delay = 0.0f;
            } else if (bot->turn_speed < 0.0f)
                RS_astSetSpeed(*character, bot->turn_speed / -(3.1415927f / 2.0), 0);
            else if (bot->turn_speed == 0.0f) {
                RS_characterSetAction(character, CHARACTER_STANDS);
                action_delay = 0.0f;
            } else {
                RS_characterSetAction(character, CHARACTER_TURNS_LEFT);
                action_delay = 0.0f;
            }
        }
        break;
    case CHARACTER_WALKS: {
        int flags;
        if (transform->speed < character->RS_getLeastWalkSpeed()) {
            if (is_crouching)
                RS_characterSetAction(character, CHARACTER_CROUCHES);
            else
                RS_characterSetAction(character, CHARACTER_STANDS);
            action_delay = 0.0f;
        } else {
            int animation = character->RS_getMoveAnimation(&flags);
            RS_astPlay(*character, animation, transform->speed, flags | ANIMATION_KEEPS_PROGRESS);
        }
        // BUG: flags has no value if it has just stopped.
        RS_astSetSpeed(*character, transform->speed, flags | ANIMATION_KEEPS_PROGRESS);
        break;
    }
    case CHARACTER_PLAYS:
    case CHARACTER_IS_HIT:
    case CHARACTER_IS_DEAD:
        break;
    }

    if (character->action != CHARACTER_IS_DEAD && RS_isUpdateDue(*character)) {
        aims_at_target = 0;
        if (bot) {
            R3Object *target = static_cast<R3Object *>(RS_handleToObject(bot->targets.target));
            if (target && bot->targets.RS_isTargetInSight()) {
                Vec3 place;
                if (!target->RS_getAimPoint(bot->targets.target_point, &place))
                    place = target->RS_seeTransform().position;
                aims_at_target = 1;
                character->RS_aimAt(place);
            }
        } else {
            WeaponTarget *weapon_target = RS_aiGetWeaponTarget(this);
            if (weapon_target) {
                R3Object *target = static_cast<R3Object *>(RS_handleToObject(weapon_target->object_handle));
                if (target) {
                    Vec3 place;
                    if (!target->RS_getAimPoint(weapon_target->point, &place))
                        place = target->RS_seeTransform().position;
                    aims_at_target = 1;
                    character->RS_aimAt(place);
                }
            }
        }
        if (aims_at_target)
            character->RS_startAiming();
        else {
            character->RS_relaxAim();
            character->RS_stopAiming();
            R3Object *player = player_manager->RS_getObject(0);
            if (player) {
                Vec3 place;
                const Transform *player_transform = &player->transform;
                place.u.values[0] = player_transform->position.u.values[0];
                place.u.values[1] = player_transform->position.u.values[1] + 1.0f;
                place.u.values[2] = player_transform->position.u.values[2];
                character->RS_lookAt(place);
            }
        }
    }
    RS_turnAim(character->head_yaw, wanted_head_yaw, seconds);
    RS_turnAim(character->head_pitch, wanted_head_pitch, seconds);
    if (bot && character->action == CHARACTER_IS_DEAD && !(character->character_flags & CHARACTER_FLAG_DEATH_OVER))
        RS_botCollideWithWalls(bot, transform);
}

// A character dies: it plays its animation for that, twice as fast if a player on a tauntaun has hit it, and stands still. Returns 0 if it has no such
// animation.
int AIMOVEcharacter::RS_destroyObject(Message *message)
{
    OBJcharacter *character = RS_getCharacter();
    object->RS_destroyed(message);
    int animation = character->RS_getDeathAnimation(message);
    if (animation == -1)
        return 0;
    RS_characterSetAction(character, CHARACTER_IS_DEAD);
    float speed = 1.0f;
    if (message->type == MESSAGE_CLOSE_HIT) {
        int index = RS_playerIndexFromHandle(&ai_shared, message->sender_handle);
        if (index != -1) {
            PLAYER *player = player_manager->RS_getPlayer(index);
            if (player && player->type == PLAYER::PLAYER_TYPE_TAUNTAUN)
                speed = 2.0f;
        }
    }
    RS_astPlay(*character, animation, speed, 0);
    RS_setVelocity(&character->RS_changeTransform(), 0.0f, 0.0f, 0.0f);
    character->RS_applyTransform();
    return 1;
}

// He has no weapon any more. RS_characterRemoveSecondWeapon does the same for his second one.
inline void RS_removeWeapon(OBJcharacter *character)
{
    if (character->weapon_handle != NO_HANDLE) {
        RS_objectRemoveByHandle(character->weapon_handle);
        character->weapon_handle = NO_HANDLE;
        character->weapon_type = NO_WEAPON;
    }
}

// A character is hit. If he dies from it, he may leave his weapon and a health pack behind; the level data says how likely that is.
int AIMOVEcharacter::RS_takeHit(Message *message, int *is_removed)
{
    R3Object *object = this->object;
    int was_dead = 0;
    if (object->health <= 0)
        was_dead = 1;
    int removed;
    if (!is_removed)
        is_removed = &removed;
    int health = RS_aiMoveTakeHit(this, message, is_removed);
    // BUG: this has to be *is_removed. If the caller passes a pointer, nothing has written to removed.
    if (!removed && !health && !was_dead) {
        L3Dobject *l3d_obj = this->l3d_obj;
        if (l3d_obj) {
            L3DroamingPart *roaming = l3d_obj->RS_getRoamingPart();
            int drops_weapon = 0;
            int drops_health = 0;
            if (roaming) {
                drops_weapon = RS_randIntMax(99) < roaming->weapon_chance;
                AIbotInfo *bot = l3d_obj->RS_getBotInfo();
                if (bot) {
                    if (RS_randIntMax(99) < bot->health_chance)
                        drops_health = 1;
                }
            } else {
                AIbotInfo *bot = l3d_obj->RS_getBotInfo();
                if (bot) {
                    if (RS_randIntMax(99) < bot->weapon_chance)
                        drops_weapon = 1;
                    if (RS_randIntMax(99) < bot->health_chance)
                        drops_health = 1;
                }
            }
            if (drops_weapon) {
                OBJcharacter *character = RS_getCharacter();
                R3Object *weapon = RS_handleToObject(character->weapon_handle);
                Transform place;
                if (weapon)
                    place = weapon->transform;
                else
                    place = object->transform;
                RS_removeWeapon(character);
                RS_pickupCreate(PICKUP_RIFLE, &place, 1);
            }
            if (drops_health) {
                dropped_health_pack.object_class = L3D_CLASS_HEALTH_PACK;
                dropped_health_pack.position = object->transform.position;
                dropped_health_pack.common.vrml = "grndHealth_Bacta";
                OBJhealthPackAI *pack = new OBJhealthPackAI(GRP_DESTRUCTIBLE);
                pack->RS_init(&dropped_health_pack);
            }
        }
    }
    return health;
}

// Something has hit a character that is still alive: it plays its animation for that and is pushed away, along the shot if that has a direction, else
// backwards. What a player on a tauntaun or in a walker runs over with some speed is dead at once.
void AIMOVEcharacter::RS_reactToHit(Message *message, int)
{
    OBJcharacter *character = RS_getCharacter();
    if (character->affiliation == message->side)
        return;
    if (message->type == MESSAGE_CLOSE_HIT) {
        int index = RS_playerIndexFromHandle(&ai_shared, message->sender_handle);
        if (index != -1) {
            PLAYER *player = player_manager->RS_getPlayer(index);
            if (player && (player->type == PLAYER::PLAYER_TYPE_TAUNTAUN || player->type == PLAYER::PLAYER_TYPE_ATPT
                           || player->type == PLAYER::PLAYER_TYPE_ATST)) {
                R3Object *object = player_manager->RS_getObject(index);
                if (object) {
                    float speed = object->transform.speed;
                    if (speed > 15.0f || ((RS_isType(player, PLAYER::PLAYER_TYPE_ATPT) || RS_isType(player, PLAYER::PLAYER_TYPE_ATST)) && speed > 2.0f)) {
                        Message deadly = *message;
                        deadly.damage = this->object->health;
                        RS_objectSendMessage(&deadly, this->object);
                        return;
                    }
                }
            }
        }
    }
    int animation = character->RS_getHitAnimation(message);
    if (animation != -1 && character->model_state != CHARACTER_HIDDEN && character->far_model_state != 1 && !(bot && bot->flags & BOT_SHOWS_NO_HITS)) {
        RS_characterSetAction(character, CHARACTER_IS_HIT);
        RS_astPlay(*character, animation, 1.0f, 0);
        if (message->type == MESSAGE_CLOSE_HIT && free_roaming && free_roaming->l3d_part->unk_20) {
            character->push_direction.RS_clear();
        } else if (message->direction) {
            character->push_direction = *message->direction;
        } else {
            Transform *transform = &character->RS_changeTransform();
            character->push_direction.u.values[0] = -transform->rotation[2].u.values[0];
            character->push_direction.u.values[1] = -transform->rotation[2].u.values[1];
            character->push_direction.u.values[2] = -transform->rotation[2].u.values[2];
            RS_setVelocity(transform, 0.0f, 0.0f, 0.0f);
            character->RS_applyTransform();
        }
    }
    if (free_roaming)
        RS_roamLeaveFight(free_roaming);
}

// A node of its model, or -1.
int OBJcharacter::RS_getFootNode(int)
{
    return -1;
}

// The four animations for a jump forwards: it jumps off, rises, falls and lands. 0: it has none.
int OBJcharacter::RS_getForwardJumpAnimation()
{
    return 0;
}

int OBJcharacter::RS_getForwardRiseAnimation()
{
    return 0;
}

int OBJcharacter::RS_getForwardFallAnimation()
{
    return 0;
}

int OBJcharacter::RS_getForwardLandAnimation()
{
    return 0;
}

// The animation for a jump backwards; 0: none.
int OBJcharacter::RS_getBackwardJumpAnimation()
{
    return 0;
}

// The number of its animation for crouching; 0: it cannot.
int OBJcharacter::RS_getCrouchAnimation()
{
    return 0;
}

// The animation for getting up again.
int OBJcharacter::RS_getStandUpAnimation()
{
    return 0;
}

int OBJcharacter::RS_getCrouchedAnimation()
{
    return 0;
}

// The number of its animation for rolling to the left; 0: it cannot.
int OBJcharacter::RS_getRollLeftAnimation()
{
    return 0;
}

int OBJcharacter::RS_getRollForwardAnimation()
{
    return 0;
}

int OBJcharacter::RS_getRollRightAnimation()
{
    return 0;
}

// The three animations for getting out of the way of a shot; it plays one now and then when it attacks (RS_botUpdateAttack). 0: none.
int OBJcharacter::RS_getDodgeLeftAnimation()
{
    return 0;
}

int OBJcharacter::RS_getDodgeForwardAnimation()
{
    return 0;
}

int OBJcharacter::RS_getDodgeRightAnimation()
{
    return 0;
}

int OBJcharacter::RS_getGrenadeStartAnimation()
{
    return 0;
}

int OBJcharacter::RS_getGrenadeHoldAnimation()
{
    return 0;
}

int OBJcharacter::RS_getGrenadeThrowAnimation()
{
    return 0;
}

// The animation for putting down a bomb, which PLAYER::RS_startCameraShot plays for its kind 2.
int OBJcharacter::RS_getPlaceBombAnimation()
{
    return 0;
}

// The node of its model that holds a detonator charge (OBJdetonatorChargeAI::RS_place).
int OBJcharacter::RS_getChargeNode()
{
    return 0;
}

// The model of a character's blaster: the usual one.
const char *OBJcharacter::RS_getBlasterModelName()
{
    return RS_weaponTypeGetModelName(OBJcharacterWeapon::WEAPON_TYPE_BLASTER);
}

void OBJcharacter::RS_startStrike(int, int)
{
}

void OBJcharacter::RS_updateStrike()
{
}

int OBJcharacter::RS_isActive()
{
    return 0;
}

void OBJcharacter::RS_onWeaponChanged()
{
}

void OBJcharacter::RS_playWeaponSound(int, void *, int)
{
}

// Constructor of the characters.
OBJcharacter::OBJcharacter(int type) : R3Object(type), AstHandler(this)
{
    object_flags |= OBJECT_ON_GROUND;
    action = CHARACTER_STANDS;
    jump_state = JUMP_NONE;
    crouch_state = CROUCH_NONE;
    roll_side = 0;
    throw_state = THROW_NONE;
    jump_kind = 0;
    weapon_type = NO_WEAPON;
    aims_weapon = 0;
    model_state = 0;
    weapon_handle = NO_HANDLE;
    far_step = 0.0f;
    picture_kind = BLOKE_STORMTROOPER;
    RS_aiCollisionInit(nearby);
    unk_213 = 0;
    character_flags = 0;
    animation_place = 0.0f;
    last_step_place = 0.0f;
    last_animation_move.RS_clear();
    object_flags |= OBJECT_FLAT_ON_RADAR;
}

// Destructor of all characters: it is no longer among the dead ones, nor in the lists of what is near each other.
OBJcharacter::~OBJcharacter()
{
    RS_deadCharacterRemove(&ai_shared, this);
    RS_aiCollisionRemove(&nearby);
}

// Prepares the level data of a character: marks the one who leads the squad of its bot, if it has one (RS_botMarkLeaderRecord), and does what all people need.
int RS_characterPrepare(L3Dobject *l3d_obj)
{
    AIbotInfo *bot = l3d_obj->RS_getBotInfo();
    if (bot)
        RS_botMarkLeaderRecord(bot);
    return RS_figurePicturesLoad(l3d_obj);
}

// Deletes the pictures that stand for the models of characters.
int RS_characterFreePictures(L3Dobject *l3d_obj)
{
    // All of both kinds: it goes on past the end of the first row.
    for (int i = 0; i < 2 * CHARACTER_PICTURE_COUNT; i++) {
        if (character_picture_lists[0][i]) {
            delete character_picture_lists[0][i];
            character_picture_lists[0][i] = 0;
        }
    }
    return RS_figurePicturesFree(l3d_obj);
}

// Gives a character the values it starts with: no weapons, no target, and it aims straight ahead.
void OBJcharacter::RS_init()
{
    gun_yaw = 0.0f;
    gun_pitch = 0.0f;
    head_yaw = 0.0f;
    head_pitch = 0.0f;
    weapon_handle = NO_HANDLE;
    second_weapon_handle = NO_HANDLE;
    next_weapon_type = NO_WEAPON_YET;
    second_weapon_type = NO_WEAPON;
    model_opacity = 255;
    far_model_instance = 0;
    far_model_opacity = 0;
    far_model_state = 0;
    hidden_animation = 0;
    RS_transformReset(&RS_changeTransform());
    RS_aiCollisionAdd(&nearby, &transform.position, 0.5f, this, 0);
    RS_applyTransform();
    last_animation_place = 0.0f;
    ground_height = 0.0f;
    grenade_handle = NO_HANDLE;
}

// Removes what belongs to a character: its weapon, its grenade and its models. Characters with weapons call it at
// the end of their own version.
void OBJcharacter::RS_free()
{
    if (weapon_handle != NO_HANDLE) {
        RS_objectRemoveByHandle(weapon_handle);
        weapon_handle = NO_HANDLE;
        weapon_type = NO_WEAPON;
    }
    RS_removeGrenade();
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (far_model_instance != 0) {
        RS_modelInstanceRemove(far_model_instance);
        far_model_instance = 0;
    }
}

// A character begins with no strike, no throw, no jump, and stands.
void RS_characterResetActions(OBJcharacter &character)
{
    character.strike = NO_STRIKE;
    character.jump_state = JUMP_NONE;
    character.crouch_state = CROUCH_NONE;
    character.roll_side = 0;
    character.throw_state = THROW_NONE;
    character.jump_kind = 0;
    character.strike_state = STRIKE_NONE;
    character.strike_outlasts_animation = 0;
    character.strike_is_on_top = 1;
    character.has_struck = 0;
}

// A character's animation has come to a step: its sound, and its footprint when the foot comes down.
void RS_characterStepCallback(AnimEvent *event)
{
    OBJcharacter *character = static_cast<OBJcharacter *>(event->player->handler);
    unsigned char foot = (unsigned char)*(const float *)event->values;

    switch (event->number) {
    case ANIMATION_EVENT_FOOT_DOWN:
        character->RS_playFootstep(foot, 0, 1);
        character->RS_leaveFootprint(foot, 1);
        break;
    case ANIMATION_EVENT_FOOT_UP:
        character->RS_playFootstep(foot, 0, 0);
        break;
    }
}

// Gives the axes of a character when it stands upright and still points the same way.
void RS_characterGetUprightAxes(const R3Object *object, Vec3 *axes)
{
    axes[1] = y_vector;
    RS_vec3RemoveAxis(&axes[2], &object->transform.rotation[2], &axes[1]);
    RS_vec3Normalize(&axes[2]);
    RS_vec3Cross(&axes[0], &axes[1], &axes[2]);
}

void OBJcharacter::RS_leaveFootprint(int, int)
{
}

// OBJcharacter: plays a walking footstep at the character, or at the node of its model that RS_getFootNode gives.
void OBJcharacter::RS_playFootstep(int foot, int, int is_down)
{
    if (!is_down)
        return;

    Transform node_transform;
    const Transform *place;
    int node = RS_getFootNode(foot);
    if (node == -1) {
        place = &transform;
    } else {
        RS_modelGetNodeTransform(&node_transform, model_handle, &transform, node);
        place = &node_transform;
    }

    RS_footstepPlay(place, 0, 0, 1);
}

// Whether animation_velocity is how this animation moves it.
int OBJcharacter::RS_isMovedByAnimation(unsigned char)
{
    return 0;
}

// How a character's animation moves it, for those animations that do that in their own way: animation_velocity.
Vec3 OBJcharacter::RS_getAnimationVelocity()
{
    AstHandler &animation = *this;

    if (RS_isMovedByAnimation(animation.current_animation))
        return animation_velocity;
    return RS_astGetAnimationVelocity(animation);
}

// How the first of a character's animations moves it.
Vec3 OBJcharacter::RS_getFirstAnimationVelocity()
{
    return RS_astGetFirstAnimationVelocity(*this);
}

// The place that the animation has moved the model to: most characters stay where they are.
Vec3 OBJcharacter::RS_getAnimationPlace()
{
    return zero_vector;
}

// How far the animation has moved the model since last_animation_move.
Vec3 OBJcharacter::RS_getAnimationStep()
{
    Vec3 way;

    return way.RS_setDifference(RS_getAnimationPlace(), last_animation_move);
}

void OBJcharacter::RS_resetLegs()
{
}

// How much faster a character moves than its animations do: not at all.
float OBJcharacter::RS_getSpeedFactor()
{
    return 1.0f;
}

// A character is no longer pushed away by a hit.
void RS_characterEndHitPush(OBJcharacter *character)
{
    character->hit_time = 0.0f;
}

void OBJcharacter::RS_onGotSaber(OBJcharacterWeapon *)
{
}

void OBJcharacter::RS_updateSaberArm(R3Object *)
{
}

// A character ends its strike with the light saber.
void OBJcharacter::RS_endStrike()
{
    strike_state = STRIKE_NONE;
    strike = NO_STRIKE;
    strike_is_on_top = 1;
}

// What a character answers to a question of the sounds, see R3Object::RS_answerSoundQuestion. It is made of flesh.
int OBJcharacter::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    void *result = static_cast<void *>(answer);

    switch (query) {
    case AUD::SOUND_QUESTION_MATERIAL:
        *(int *)result = SOUND_MATERIAL_FLESH;
        return 1;
    default:
        return R3Object::RS_answerSoundQuestion(query, answer);
    }
}

// Draws a character: its model or a picture, and while one changes into the other, both. It also keeps in mind whether any view has seen a dead one's model
// in this frame (CHARACTER_FLAG_DEAD_IN_VIEW).
void OBJcharacter::RS_draw(int mode)
{
    if (!current_view_number && mode == DRAW_NORMAL)
        character_flags = (u16)character_flags & (u16)~CHARACTER_FLAG_DEAD_IN_VIEW;
    if (action == CHARACTER_IS_DEAD && mode == DRAW_NORMAL && model_handle && RS_modelInstanceIsInView(model_handle, matrix))
        character_flags |= CHARACTER_FLAG_DEAD_IN_VIEW;
    RS_characterDraw(this, mode, model_handle, model_state, model_opacity);
    if (far_model_state && mode == DRAW_NORMAL)
        RS_characterDraw(this, DRAW_NORMAL, far_model_instance, far_model_state, far_model_opacity);
}

const char *OBJcharacter::RS_getLevelModelName()
{
    return 0;
}

// The name of a character's model: none, the characters that have one say so themselves.
const char *OBJcharacter::RS_getModelName()
{
    return 0;
}

int OBJcharacter::RS_canBeHeard()
{
    return 0;
}

// Takes a character's model away until it is needed again (RS_characterLoadModel), and its weapon with it.
void RS_characterRemoveModel(OBJcharacter *character)
{
    if (character->model_state != CHARACTER_HIDDEN) {
        if (character->weapon_handle != NO_HANDLE) {
            RS_objectRemoveByHandle(character->weapon_handle);
            character->weapon_handle = NO_HANDLE;
        }
        if (character->model_state == CHARACTER_SHOWN || character->model_state == CHARACTER_LOADING) {
            AstHandler &animation = *character;

            character->hidden_animation = animation.current_animation;
            RS_astStopAll(animation);
            RS_astStopPlaying(animation);
        }
        RS_objectSetModelByName(character, 0, 0, 0);
        RS_objectClearDrawFlags(character, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
        character->model_state = CHARACTER_HIDDEN;
        character->RS_setAimNodes(0, 0);
    }
}

// Sets far_model_state to 1, for a picture in place of the model, and takes away what stood for it before.
void RS_characterShowPicture(OBJcharacter *character)
{
    if (character->far_model_state == 1)
        return;
    if (character->far_model_state == 2)
        RS_characterHidePicture(character);
    character->far_model_state = 1;
}

// Nothing stands for the model of a character any more (far_model_state); removes its second model, if it is that. Nothing sets far_model_state to 2,
// though.
void RS_characterHidePicture(OBJcharacter *character)
{
    if (character->far_model_state == 0)
        return;
    if (character->far_model_state == 2) {
        RS_astRemoveSecondModel(*character);
        RS_modelInstanceRemove(character->far_model_instance);
        character->far_model_instance = 0;
    }
    character->far_model_state = 0;
}

void OBJcharacter::RS_initLowAnimation()
{
}

void OBJcharacter::RS_initHighAnimation()
{
}

void OBJcharacter::RS_initSecondLowAnimation()
{
}

void OBJcharacter::RS_initSecondHighAnimation()
{
}

// How much the distance beyond 20 meters counts in RS_updateDetail: fully.
float OBJcharacter::RS_getModelDistanceFactor()
{
    return 1.0f;
}

int OBJcharacter::RS_getPicture()
{
    return CHARACTER_PICTURE_NONE;
}

// What a character's animation shows, for its pictures: FIGURE_...
int OBJcharacter::RS_getAnimationKind()
{
    int animation = current_animation;

    if (animation == RS_getStandAnimation())
        return FIGURE_STANDS;
    if (animation == RS_getWalkAnimation())
        return FIGURE_WALKS;
    if (animation == RS_getRunAnimation())
        return FIGURE_RUNS;
    if (animation == RS_getUsualDeathAnimation())
        return FIGURE_DIES;
    return FIGURE_STANDS;
}

// How many pictures there are of what a character's animation shows.
int RS_figurePicturesGetFrameCount(int shown_animation)
{
    if (shown_animation >= FIGURE_WALKS && shown_animation <= FIGURE_DIES)
        return 16;
    return 1;
}

// The animation for a jump.
int OBJcharacter::RS_getJumpAnimation()
{
    return 0;
}

// The animation for jumping again in the air.
int OBJcharacter::RS_getDoubleJumpAnimation()
{
    return 0;
}

int OBJcharacter::RS_getFallAnimation()
{
    return 0;
}

int OBJcharacter::RS_getLandAnimation()
{
    return 0;
}

// A character without an animation for falling down dead.
int OBJcharacter::RS_getDeathAnimation(Message *message)
{
    return -1;
}

int OBJcharacter::RS_getUsualDeathAnimation()
{
    return 0;
}

// A character without an animation for a hit.
int OBJcharacter::RS_getHitAnimation(Message *message)
{
    return -1;
}

// Shows or hides a character for a cutscene. If he is shown again, the weapon that he holds is, too.
void OBJcharacter::RS_setHidden(int is_hidden, int is_in_cutscene)
{
    CSObjServices::RS_setHidden(is_hidden, is_in_cutscene);
    if (is_hidden)
        character_flags |= CHARACTER_FLAG_HIDDEN;
    else
        character_flags &= ~CHARACTER_FLAG_HIDDEN;
    if (!is_hidden) {
        OBJcharacterWeapon *weapon = RS_characterGetWeapon(this);
        if (weapon && weapon->RS_isHidden()) {
            weapon->RS_setHidden(0, 0);
            weapon->RS_hide(0);
        }
    }
}

// A character that is not in the air yet jumps with a given speed.
void RS_characterJumpWithSpeed(OBJcharacter &character, unsigned int kind, float speed)
{
    if (character.jump_state)
        return;
    character.jump_state = JUMP_IN_AIR;
    character.rise_acceleration = jump_acceleration_start;
    character.jump_seconds = 0.0f;
    character.second_jump_state = 0;
    character.can_jump = 0;
    character.rise_speed = speed;
    character.jump_height = 4;
    character.fall_height = -100.0f;
    character.jump_kind = kind;
    character.has_struck = character.RS_isStriking();
    int flags = 0;
    int animation;
    switch (kind) {
    case 1: // ahead
        flags = ANIMATION_KEEPS_PROGRESS;
        animation = character.RS_getForwardJumpAnimation();
        break;
    case 2: animation = character.RS_getBackwardJumpAnimation(); break;
    case 0:
    default: animation = character.RS_getJumpAnimation(); break;
    }
    RS_astPlay(character, animation, 1.0f, flags);
    RS_eventPlayAtObject(character, "player_character_jump");
}

// A character crouches down, if it does not already.
void RS_characterCrouch(OBJcharacter &character, float)
{
    if (!character.crouch_state) {
        character.crouch_state = CROUCH_STARTS;

        int animation = character.RS_getCrouchAnimation();
        RS_astPlay(character, animation, 3.0f, 0);
        RS_eventPlayAtObject(character, "player_character_crouching");
    }
}

// A character does not crouch any more, at once and without the animation for getting up.
void RS_characterStopCrouch(OBJcharacter &character)
{
    character.crouch_state = CROUCH_NONE;
}

// A character rolls over the ground, if it does not already. side: ROLL_...
void RS_characterRoll(OBJcharacter &character, int side, float button)
{
    if (!character.roll_side) {
        character.crouch_state = CROUCH_NONE;
        character.roll_side = side;

        int animation;
        switch (side) {
        case ROLL_LEFT:
            animation = character.RS_getRollLeftAnimation();
            RS_astPlay(character, animation, 4.0f, ANIMATION_SPEED_SIDEWAYS);
            break;
        case ROLL_FORWARD:
            animation = character.RS_getRollForwardAnimation();
            RS_astPlay(character, animation, 6.0f, ANIMATION_SPEED_AHEAD);
            break;
        case ROLL_RIGHT:
            animation = character.RS_getRollRightAnimation();
            RS_astPlay(character, animation, 4.0f, ANIMATION_SPEED_SIDEWAYS);
            break;
        }
        RS_eventPlayAtObject(character, "player_character_roll");
    }
}

// A character rolls over the ground, for one frame: that ends when most of its animation has been played.
void RS_characterUpdateRoll(OBJcharacter &character, float button)
{
    if (character.roll_side) {
        if (RS_astGetProgress(&character) >= 0.7f)
            character.roll_side = 0;
    }
}

void OBJcharacter::RS_takeGrenade()
{
}

// Removes the object of a character's grenade_handle.
void OBJcharacter::RS_removeGrenade()
{
    if (grenade_handle != NO_HANDLE) {
        RS_objectRemoveByHandle(grenade_handle);
        grenade_handle = NO_HANDLE;
    }
}

// A character throws a grenade: starts the animation, unless another one is already on top of the usual one.
void RS_characterThrowGrenade(OBJcharacter &character)
{
    if (character.throw_state == THROW_NONE) {
        AstHandler &animation = character;

        if (RS_astHasOverlay(animation)) {
            character.throw_state = THROW_WAITING;
        } else {
            character.throw_state = THROW_STARTED;
            RS_astStartOverlay(animation, character.RS_getGrenadeThrowAnimation(), 2.0f, 0, 0.1f);
            character.RS_takeGrenade();
        }
    }
}

// Moves a character's throw of a grenade on: it starts when no other animation is on top any more, and the grenade leaves the hand
// when half of the animation is over. After waiting, the animation plays only half as fast as one that starts at once.
void RS_characterUpdateThrow(OBJcharacter &character, float)
{
    if (character.throw_state == THROW_WAITING) {
        AstHandler &animation = character;

        if (!RS_astHasOverlay(animation)) {
            character.throw_state = THROW_STARTED;
            RS_astStartOverlay(animation, character.RS_getGrenadeThrowAnimation(), 1.0f, 0, 0.1f);
            character.RS_takeGrenade();
        }
    } else if (character.throw_state == THROW_STARTED && RS_astGetOverlayProgress(&character) >= 0.51f) {
        character.throw_state = THROW_RELEASED;
    } else if (character.throw_state == THROW_ENDING && RS_astGetOverlayProgress(&character) >= 1.0f) {
        character.throw_state = THROW_NONE;
    }
}

// A character falls down dead: the sound of that and the animation. number: -1: RS_getDeathAnimation chooses.
void OBJcharacter::RS_fallDead(Message *message, int number)
{
    RS_eventPlayAtObject(*this, "character_bodyfall_medium");

    AstHandler &animation = *this;
    if (RS_astHasOverlay(animation))
        RS_astFadeOutOverlay(animation, 0.0f);
    if (number != -1) {
        RS_astPlay(animation, number, 1.0f, 0);
    } else {
        number = RS_getDeathAnimation(message);
        if (number != -1)
            RS_astPlay(animation, number, 1.0f, 0);
    }
}

void OBJcharacter::RS_setSoundOn(int)
{
}

// Chooses another weapon for a character: he lets go of the one that he has, and RS_characterMakeWeapon gives him the new one later.
void RS_characterSetWeaponType(OBJcharacter *character, int type, const Vec3 *weapon_vector)
{
    if (character->character_flags & CHARACTER_FLAG_UNARMED)
        return;
    if (type == character->weapon_type)
        return;
    character->next_weapon_type = type;
    OBJcharacterWeapon *weapon = RS_characterGetWeapon(character);
    if (weapon)
        weapon->RS_putAway();
    if (weapon_vector) {
        character->has_weapon_vector = 1;
        character->weapon_vector = *weapon_vector;
    } else {
        character->has_weapon_vector = 0;
    }
}

const char *const *OBJcharacter::RS_getAnimationNames()
{
    return 0;
}

void OBJcharacter::RS_makeWeapon()
{
}

// The weapon of a character becomes its second one: it has no weapon in its hand.
void RS_characterPutWeaponAway(OBJcharacter *character)
{
    character->second_weapon_type = character->weapon_type;
    character->second_weapon_handle = character->weapon_handle;
    character->weapon_type = NO_WEAPON;
    character->weapon_handle = NO_HANDLE;
}

// Removes a character's second weapon.
void RS_characterRemoveSecondWeapon(OBJcharacter *character)
{
    if (character->second_weapon_handle != NO_HANDLE) {
        RS_objectRemoveByHandle(character->second_weapon_handle);
        character->second_weapon_handle = NO_HANDLE;
        character->second_weapon_type = NO_WEAPON;
    }
}

void OBJcharacter::RS_startAiming()
{
}

// A character begins to aim, if it has a weapon and does not do so already: two more animations are blended in for that.
void RS_characterBlendInAiming(OBJcharacter *character, int first, int second)
{
    if (!character->aims_weapon && character->weapon_type != NO_WEAPON) {
        character->aims_weapon = 1;
        RS_astStartBlend(*character, first, second);
    }
}

// A character no longer aims.
void OBJcharacter::RS_stopAiming()
{
    if (aims_weapon) {
        aims_weapon = 0;
        RS_astStopBlend(*this);
    }
}

void OBJcharacter::RS_aimAngles(float, float)
{
}

// Makes a character aim in a direction, given as two angles in radians: at a place far away in that direction.
void OBJcharacter::RS_aimInDirection(float yaw, float pitch)
{
    Vec3 point;

    RS_rotateAroundAxisDeg(point, transform.rotation[2], transform.rotation[0], pitch * 57.29578f);
    RS_rotateAroundAxisDeg(point, point, y_vector, yaw * 57.29578f);
    point.RS_scale(1000.0f);
    point.RS_add(transform.position);
    RS_aimAt(point);
}

void OBJcharacter::RS_aimAt(const Vec3 &)
{
}

// Makes a character look in a direction, given as two angles in radians: at a place far away in that direction.
void OBJcharacter::RS_lookAngles(float yaw, float pitch)
{
    Vec3 point;

    RS_rotateAroundAxisDeg(point, transform.rotation[2], transform.rotation[0], pitch * 57.29578f);
    RS_rotateAroundAxisDeg(point, point, y_vector, yaw * 57.29578f);
    point.RS_scale(1000.0f);
    point.RS_add(transform.position);
    RS_lookAt(point);
}

void OBJcharacter::RS_lookAt(const Vec3 &)
{
}

void OBJcharacter::RS_startLooking()
{
    character_flags |= CHARACTER_FLAG_LOOKS;
}

void OBJcharacter::RS_stopLooking()
{
    character_flags &= ~(unsigned int)CHARACTER_FLAG_LOOKS;
}

// Whether a character's weapon can fire: only when its animation has blended in completely.
int OBJcharacter::RS_canFire()
{
    return RS_astGetBlend(*this) == 1.0f;
}

void OBJcharacter::RS_setMuzzleObject(int)
{
}

// Which point of a character to aim at. While only a picture stands for its model there is just one.
int OBJcharacter::RS_chooseAimPoint(const Vec3 *start, const Vec3 *line)
{
    if (model_state == CHARACTER_HIDDEN)
        return 1;
    return R3Object::RS_chooseAimPoint(start, line);
}

// Where a character's point to aim at is. While it has no model: its place, or 1 above that for the other points.
int OBJcharacter::RS_getAimPoint(int point, Vec3 *position)
{
    if (model_state == CHARACTER_HIDDEN) {
        const Transform &transform = this->transform;

        if (point == 0) {
            *position = transform.position;
        } else {
            position->u.values[0] = transform.position.u.values[0];
            position->u.values[1] = transform.position.u.values[1] + 1.0f;
            position->u.values[2] = transform.position.u.values[2];
        }
        return (unsigned int)point <= 1;
    }
    return R3Object::RS_getAimPoint(point, position);
}

int OBJcharacter::RS_keepsWeaponDirection()
{
    return 0;
}

// Where the first node of a character's weapon is; without a weapon: a little above its own place.
void OBJcharacter::RS_getMuzzleTransform(Transform *result)
{
    OBJcharacterWeapon *weapon = RS_characterGetWeapon(this);

    if (weapon)
        RS_modelGetNodeTransform(result, weapon->model_handle, &weapon->transform, 0);
    else
        RS_getRootTransform(result);
}

// A character's transform, a little higher than its feet.
void OBJcharacter::RS_getRootTransform(Transform *result)
{
    *result = transform;
    result->position.u.values[1] += 0.7f;
}

void OBJcharacter::RS_undoLegOffset()
{
}

void OBJcharacter::RS_setGroundHeight(float)
{
}

// The sphere around a character. While only a picture stands for its model, it is a small one around its position.
int OBJcharacter::RS_calcSphere(Sphere *result)
{
    if (model_state != CHARACTER_HIDDEN)
        return R3Object::RS_calcSphere(result);
    result->center = transform.position;
    result->radius = 1.0f;
    return 1;
}

// The sphere around a character. While it has no model: one with radius 1 around its place.
const Sphere *OBJcharacter::RS_getSphere()
{
    const Sphere *sphere;

    if (model_state == CHARACTER_HIDDEN) {
        hidden_character_sphere.center = transform.position;
        hidden_character_sphere.radius = 1.0f;
        sphere = &hidden_character_sphere;
    } else {
        sphere = WObject::RS_getSphere();
    }
    return sphere;
}

// The box around the model of a character. There is none while only a picture stands for its model.
int OBJcharacter::RS_calcBox(Transform *result)
{
    if (model_state == CHARACTER_HIDDEN)
        return 0;
    return R3Object::RS_calcBox(result);
}

// The weapon that a character holds, or 0.
OBJcharacterWeapon *RS_characterGetWeapon(R3Object *character)
{
    R3Object *weapon = RS_handleToObject(static_cast<OBJcharacter *>(character)->weapon_handle);
    if (weapon)
        return (OBJcharacterWeapon *)weapon;
    return 0;
}

// The second weapon that a character holds, or 0.
OBJcharacterWeapon *RS_characterGetSecondWeapon(R3Object *character)
{
    R3Object *weapon = RS_handleToObject(static_cast<OBJcharacter *>(character)->second_weapon_handle);
    if (weapon)
        return (OBJcharacterWeapon *)weapon;
    return 0;
}

// The light saber that a character holds, or 0.
OBJcharacterWeaponLightSaber *RS_characterGetLightSaber(OBJcharacter *character)
{
    if (RS_weaponTypeIsLightSaber(character->weapon_type)) {
        R3Object *weapon = RS_handleToObject(character->weapon_handle);
        if (weapon)
            return (OBJcharacterWeaponLightSaber *)weapon;
    }
    return 0;
}

int OBJcharacter::RS_getReadyAnimation()
{
    return RS_getStandAnimation();
}

int OBJcharacter::RS_getTurnLeftAnimation()
{
    return RS_getStandAnimation();
}

int OBJcharacter::RS_getTurnRightAnimation()
{
    return RS_getStandAnimation();
}

// The number of its animation for hitting from close by.
int OBJcharacter::RS_getMeleeAnimation()
{
    return RS_getStandAnimation();
}

int OBJcharacter::RS_getSecondMeleeAnimation()
{
    return RS_getStandAnimation();
}

// The animation while it turns its face to an object, see BOT_FACE_OBJECT.
int OBJcharacter::RS_getFaceObjectAnimation()
{
    return RS_getStandAnimation();
}

// From which speed on a character walks.
float OBJcharacter::RS_getLeastWalkSpeed()
{
    return 0.2f;
}

// Constructor of the AI that moves a character. Nearly every computer-controlled character calls it from its own constructor.
AIMOVEcharacter::AIMOVEcharacter(R3Object *object) : AIMOVE(object)
{
    action_delay = 0.0f;
}

AIMOVEcharacter::~AIMOVEcharacter()
{
}

// The AI of a character lets it play an animation.
void RS_characterMovePlayAnimation(AIMOVEcharacter *move, int animation, float speed)
{
    OBJcharacter *character = move->RS_getCharacter();
    RS_characterSetAction(character, CHARACTER_PLAYS);
    RS_astPlay(*character, animation, speed, 0);
}

// The flags that it has at first when it roams, see ROAMING_...
int AIMOVEcharacter::RS_getRoamingFlags()
{
    return ROAMING_IGNORES_LANDSCAPE;
}

// How much damage a character takes when it runs into something: none.
int AIMOVEcharacter::RS_aiMoveGetCrashDamage()
{
    return 0;
}

// The AI of a character puts it at a waypoint, and that becomes its place.
void AIMOVEcharacter::RS_putAtWaypoint(int waypoint, int target)
{
    AIMOVE::RS_putAtWaypoint(waypoint, target);
    object_place = object->transform.position;
}

// A character looks for what is in its way when it roams.
void AIMOVEcharacter::RS_checkCrash(Transform *transform)
{
    if (free_roaming)
        RS_roamCharacterCheckCrash(free_roaming, transform);
}

AIMOVEcharacter *AIMOVEcharacter::RS_getCharacterMove()
{
    return this;
}

OBJcharacter *AIMOVEcharacter::RS_getCharacter()
{
    return static_cast<OBJcharacter *>(object);
}

// The animation of a character, or 0 without an object.
AstHandler *AIMOVEcharacter::RS_aiGetAnimation()
{
    return static_cast<OBJcharacter *>(object);
}

// What a character has for finding others near it.
NearbyEntry *AIMOVEcharacter::RS_getNearby()
{
    return &RS_getCharacter()->nearby;
}

// Where a character shoots from: its first node, or what else the character says.
void AIMOVEcharacter::RS_aiGetMuzzleTransform(Transform *result)
{
    RS_getCharacter()->RS_getMuzzleTransform(result);
}

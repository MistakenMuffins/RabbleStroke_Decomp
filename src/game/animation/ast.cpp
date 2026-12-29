// The class AstHandler.

class type_info;
#pragma implementation "AstHandler"

#include "animation/animation.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/image.h"
#include "movie/video.h"

// Frees what an object has for its animations.
void RS_astFree(AstHandler &handler)
{
    if (handler.ast_player) {
        handler.RS_deletePlayer();
        handler.ast_player = 0;
    }
    if (handler.second_player) {
        handler.RS_deleteSecondPlayer();
        handler.second_player = 0;
    }
    if (handler.clips != NO_AST_CLIPS) {
        RS_astClipsRelease(&loaded_ast_clips, handler.clips);
        handler.clips = NO_AST_CLIPS;
    }
    if (handler.second_clips != NO_AST_CLIPS) {
        RS_astClipsRelease(&loaded_ast_clips, handler.second_clips);
        handler.second_clips = NO_AST_CLIPS;
    }
    for (int i = 0; i < PART_WEIGHT_LISTS; i++) {
        if (handler.part_weights[i]) {
            RS_memFree(handler.part_weights[i]);
            handler.part_weights[i] = 0;
        }
    }
}

// Starts to play the animations of an object: makes its player, which begins with the animation current_animation.
void RS_astStartPlaying(AstHandler &handler)
{
    if (handler.player_kind & AST_BLENDS) {
        handler.ast_player = new AstBlendPlayer(&handler, handler.clips, handler.model_instance, handler.current_animation, 3, 4);
    } else {
        int max_tracks;
        int groups;

        if (handler.player_kind & AST_FADES_OVERLAY) {
            max_tracks = 4;
            groups = 2;
        } else if (handler.player_kind & AST_HAS_OVERLAY) {
            max_tracks = 3;
            groups = 2;
        } else {
            max_tracks = 2;
            groups = 1;
        }
        handler.ast_player = new AstPlayer(&handler, handler.clips, handler.model_instance, handler.current_animation, groups, max_tracks);
        if (handler.player_kind & AST_FADES_OVERLAY)
            RS_astPlayerAllowOverlayFades(handler.ast_player);
    }
    if (handler.event_callback)
        handler.ast_player->mixer->event_callback = handler.event_callback;
}

// Moves the animations of an object on for one frame, or, if update_interval is longer than a frame, only once in that time. First starts the one that comes
// after another, if that has ended.
void RS_astUpdate(AstHandler &handler)
{
    if (!handler.ast_player)
        return;
    if (handler.ast_player->has_ended && handler.next_animation != NO_ANIMATION) {
        int animation = handler.next_animation;

        handler.next_animation = NO_ANIMATION;
        RS_astChangeAnimation(handler, animation, handler.next_speed, handler.next_flags, 0);
    }

    float seconds = frame_seconds;

    if (seconds < handler.update_interval) {
        handler.update_time -= seconds;
        if (handler.update_time <= 0.0f) {
            handler.update_time += handler.update_interval;
            RS_astPlayerUpdate(handler.ast_player, handler.model_instance, handler.update_interval);
            if (handler.second_player)
                RS_astPlayerUpdate(handler.second_player, handler.second_model_instance, handler.update_interval);
        }
    } else {
        RS_astPlayerUpdate(handler.ast_player, handler.model_instance, seconds);
        if (handler.second_player)
            RS_astPlayerUpdate(handler.second_player, handler.second_model_instance, seconds);
    }
}

// Starts another animation: fades to it, or plays the one that belongs in between first, as the transition from the last one says.
// If it plays already, or is the one that comes next, only its speed changes, unless flags has ANIMATION_RESTARTS. is_between: it is one of those in between.
void RS_astChangeAnimation(AstHandler &handler, unsigned char animation, float speed, int flags, int is_between)
{
    if (handler.ast_player) {
        if (animation == handler.current_animation && !(flags & ANIMATION_RESTARTS)) {
            RS_astPlayerSetSpeed(handler.ast_player, speed, flags);
            if (handler.second_player)
                RS_astPlayerSetSpeed(handler.second_player, speed, flags);
            return;
        }
        if (animation == handler.next_animation && !(flags & ANIMATION_RESTARTS)) {
            handler.next_speed = speed;
            handler.next_flags = flags;
            return;
        }
        if (!is_between)
            handler.next_animation = NO_ANIMATION;

        const AstTransition *transition;
        int index = handler.RS_findTransition(animation);

        if (index == handler.animations->transition_count) {
            transition = handler.default_transition;
            if (!transition)
                transition = &usual_ast_transition;
        } else {
            transition = &handler.animations->transitions[index];
        }
        switch (transition->kind) {
        case AST_FADE: {
            float time;

            if (flags & ANIMATION_AT_ONCE)
                time = 0.0f;
            else
                time = transition->value;
            do {
                RS_astPlayerPlay(handler.ast_player, animation, speed, flags, time);
            } while (0);
            if (handler.second_player)
                RS_astPlayerPlay(handler.second_player, animation, speed, flags, time);
            handler.current_animation = animation;
            return;
        }
        case AST_THROUGH: {
            float through_speed;

            handler.next_animation = animation;
            handler.next_flags = flags;
            handler.next_speed = speed;
            float value = transition->value;

            if (value == AST_SAME_SPEED) {
                through_speed = RS_astPlayerGetSpeed(handler.ast_player);
            } else {
                if (value == AST_NEW_SPEED)
                    through_speed = speed;
                else
                    through_speed = value;
            }
            if (through_speed == 0.0f)
                through_speed = 1.0f;
            RS_astChangeAnimation(handler, transition->through, through_speed, 0, 1);
            return;
        }
        default:
            return;
        }
    }
    handler.current_animation = animation;
}

// Loads which parts of a character its three kinds of animations on top of others move, from the file "<model>_aw". Without
// that file it has no such lists.
void RS_astLoadPartWeights(AstHandler &handler, int model_handle)
{
    char name[256];
    int i;

    RS_gsysStrcpy(name, RS_modelInstanceGetName(model_handle));
    RS_gsysStrcat(name, "_aw");

    const PartsFileElement *file = (const PartsFileElement *)RS_textureFind(name, 0);

    for (i = 0; i < PART_WEIGHT_LISTS; i++) {
        if (handler.part_weights[i]) {
            RS_memFree(handler.part_weights[i]);
            handler.part_weights[i] = 0;
        }
    }
    if (!file)
        return;

    int count = file[1].count + file[0].count;

    file += 2; // behind both counts

    for (i = 0; i < PART_WEIGHT_LISTS; i++) {
        handler.part_weights[i] = (float *)RS_memAlloc(count * sizeof(float), 0);
        for (int j = 0; j < count; j++) {
            switch (i) {
            case 0:
                if (file[j].part == PART_OF_NONE)
                    handler.part_weights[i][j] = 0.0f;
                else
                    handler.part_weights[i][j] = 1.0f;
                break;
            case 1:
                if (file[j].part == PART_OF_BODY)
                    handler.part_weights[i][j] = 1.0f;
                else
                    handler.part_weights[i][j] = 0.0f;
                break;
            case 2:
                if (file[j].part == PART_OF_BODY || file[j].part == PART_OF_ARM)
                    handler.part_weights[i][j] = 1.0f;
                else
                    handler.part_weights[i][j] = 0.0f;
                break;
            }
        }
    }
}

// Constructor of what plays an object's animations.
AstHandler::AstHandler(R3Object *object)
{
    RS_astInit(this, &object->model_handle);
}

// Gives what plays an object's animations its first values: it has none yet. The first update_time gets longer by a frame from one
// object to the next, and after ten of them it starts again at 0.
void RS_astInit(AstHandler *handler, const int *model_instance)
{
    handler->current_animation = 0;
    handler->next_animation = NO_ANIMATION;
    handler->animation_group = NO_ANIMATION_GROUP;
    handler->overlay = NO_ANIMATION;
    handler->second_clips = NO_AST_CLIPS;
    handler->clips = NO_AST_CLIPS;
    handler->model_instance = model_instance;
    handler->update_interval = 0.0f;
    handler->update_time = next_ast_update_time;
    next_ast_update_time += 1.0f / game_frame_rate;
    if (next_ast_update_time >= 10.0f / game_frame_rate)
        next_ast_update_time = 0.0f;
    handler->ast_player = 0;
    handler->second_player = 0;
    handler->second_model_instance = 0;
    handler->event_callback = 0;
    handler->default_transition = 0;
    for (int i = 0; i < PART_WEIGHT_LISTS; i++)
        handler->part_weights[i] = 0;
}

// Destructor of an object's animations: frees everything that they have.
AstHandler::~AstHandler()
{
    RS_astFree(*this);
}

// Sets the animations of an object and loads them. They are only played once RS_astStartPlaying is called.
void RS_astLoadAnimations(AstHandler &handler, int clips, const AnimationSet *set, const char *class_name, const char *const *names, int count,
    int player_kind)
{
    handler.clips = clips;
    handler.animations = set;
    handler.ast_player = 0;
    handler.player_kind = player_kind;
    RS_astClipsLoad(&loaded_ast_clips, handler.clips, class_name, names, count);
    handler.velocity_parts[0] = handler.velocity_parts[1] = handler.velocity_parts[2] = NO_VELOCITY_PARTS;
}

// Sets the three parts of the model whose movement says how the animations move the object.
void RS_astSetVelocityParts(AstHandler &handler, int x_part, int y_part, int z_part)
{
    handler.velocity_parts[0] = x_part;
    handler.velocity_parts[1] = y_part;
    handler.velocity_parts[2] = z_part;
}

// Stops playing. If there was an animation to come after the last one, RS_astStartPlaying will start with that.
void RS_astStopPlaying(AstHandler &handler)
{
    handler.RS_deletePlayer();
    handler.ast_player = 0;
    if (handler.next_animation != NO_ANIMATION) {
        handler.current_animation = handler.next_animation;
        handler.next_animation = NO_ANIMATION;
    }
    if (handler.second_player) {
        handler.RS_deleteSecondPlayer();
        handler.second_player = 0;
    }
}

// Gives an object a second model that moves with the first one, with animations of its own that have the same numbers.
void RS_astAddSecondModel(AstHandler &handler, int clips, const char *class_name, const char *const *names, int count, const int *model_instance)
{
    handler.second_clips = clips;
    handler.second_model_instance = model_instance;
    RS_astClipsLoad(&loaded_ast_clips, handler.second_clips, class_name, names, count);
    if (handler.player_kind & AST_BLENDS)
        handler.second_player = new AstBlendPlayer(&handler, clips, model_instance, handler.current_animation, 3, 4);
    else
        handler.second_player = new AstPlayer(&handler, clips, model_instance, handler.current_animation, 1, 2);
    if (handler.ast_player)
        RS_astPlayerSetProgress(handler.second_player, RS_astPlayerGetProgress(handler.ast_player));
}

// Stops the animations of the second model. The lists that an AstBlendPlayer has are not freed: this only calls the destructor of AstPlayer.
void RS_astRemoveSecondModel(AstHandler &handler)
{
    delete handler.second_player;
    handler.second_player = 0;
}

// Does nothing. Every event of a track gets here with the number of the animation and what happened.
void RS_astOnTrackEvent(AstHandler *, unsigned char, unsigned char)
{
}

// How the clips that play move the model, in units per second.
Vec3 RS_astGetAnimationVelocity(const AstHandler &handler)
{
    if (handler.ast_player)
        return RS_astPlayerGetAnimationVelocity(handler.ast_player);

    Vec3 none;
    none.u.values[0] = none.u.values[1] = none.u.values[2] = 0.0f;
    return none;
}

extern "C" {

// How the animations move the model, in units per second: worked out from the parts of the model that move, or else from the clips.
Vec3 RS_astGetPartsVelocity(const AstHandler &handler)
{
    if (handler.ast_player)
        return RS_astPlayerGetPartsVelocity(handler.ast_player);

    Vec3 none;
    none.u.values[0] = none.u.values[1] = none.u.values[2] = 0.0f;
    return none;
}

// How the clip of the first animation moves the model, in units per second.
Vec3 RS_astGetFirstAnimationVelocity(const AstHandler &handler)
{
    if (handler.ast_player)
        return RS_astPlayerGetFirstAnimationVelocity(handler.ast_player);

    Vec3 none;
    none.u.values[0] = none.u.values[1] = none.u.values[2] = 0.0f;
    return none;
}

// Returns the frame that the animation has got to.
float RS_astGetFrame(AstHandler *handler)
{
    if (handler->ast_player)
        return RS_astPlayerGetFrame(handler->ast_player);
    return 0.0f;
}

// Returns how much of the animation is over, from 0 to 1.
float RS_astGetProgress(AstHandler *handler)
{
    if (handler->ast_player)
        return RS_astPlayerGetProgress(handler->ast_player);
    return 0.0f;
}

// Lets the animation go on from another place, from 0 to 1.
void RS_astSetProgress(AstHandler &handler, float progress)
{
    if (handler.ast_player) {
        RS_astPlayerSetProgress(handler.ast_player, progress);
        if (handler.second_player)
            RS_astPlayerSetProgress(handler.second_player, progress);
    }
}

// Returns how much of the second animation is over, from 0 to 1.
float RS_astGetOverlayProgress(AstHandler *handler)
{
    if (handler->ast_player)
        return RS_astPlayerGetOverlayProgress(handler->ast_player);
    return 0.0f;
}

// Returns the last frame of the animation, or of the part of it that is repeated.
float RS_astGetLastFrame(AstHandler *handler)
{
    if (handler->ast_player)
        return RS_astPlayerGetLastFrame(handler->ast_player);
    return 0.0f;
}

// Starts the animation from the beginning again.
void RS_astRestart(AstHandler &handler)
{
    if (handler.ast_player)
        RS_astPlayerRestart(handler.ast_player);
}

// Whether an animation plays that has not come to its end.
int RS_astIsPlaying(const AstHandler &animation)
{
    if (animation.ast_player)
        return !animation.ast_player->has_ended;
    return 0;
}

// Changes the speed of what plays. flags: see ANIMATION_SPEED_AHEAD.
void RS_astSetSpeed(AstHandler &handler, float speed, int flags)
{
    if (handler.ast_player) {
        RS_astPlayerSetSpeed(handler.ast_player, speed, flags);
        if (handler.second_player)
            RS_astPlayerSetSpeed(handler.second_player, speed, flags);
    }
}

// Returns the speed of what plays; 1 is the normal one.
float RS_astGetSpeed(const AstHandler &handler)
{
    if (handler.ast_player)
        return RS_astPlayerGetSpeed(handler.ast_player);
    return 1.0f;
}

// Starts an animation. flags: see ANIMATION_SPEED_AHEAD.
void RS_astPlay(AstHandler &handler, unsigned char animation, float speed, int flags)
{
    handler.animation_group = NO_ANIMATION_GROUP;
    RS_astChangeAnimation(handler, animation, speed, flags, 0);
}

// Plays an animation out of a group of those that do the same, picked at random. If the group is the same as before, it stays with the animation that
// comes next, or else with the one that plays. number: which group.
void RS_astPlayFromGroup(AstHandler &animation, int number, float speed, int flags)
{
    int next;

    if (animation.animation_group != number) {
        animation.animation_group = number;

        const unsigned char *group = animation.animations->groups[number];

        next = RS_randIntMax(group[0] - 1) + 1; // the first number says how many there are
        next = group[next];
    } else {
        next = animation.next_animation != NO_ANIMATION ? animation.next_animation : animation.current_animation;
    }
    RS_astChangeAnimation(animation, next, speed, flags, 0);
}

// Starts a second animation on top of the first one, for some of the parts. weights: which of the lists in part_weights.
void RS_astStartOverlay(AstHandler &handler, unsigned char animation, float speed, int weights, float time)
{
    if (handler.ast_player) {
        handler.overlay = animation;
        RS_astPlayerStartOverlay(handler.ast_player, animation, speed, weights, time);
    }
}

// Fades the second animation out.
void RS_astFadeOutOverlay(AstHandler &handler, float time)
{
    if (handler.ast_player)
        RS_astPlayerFadeOutOverlay(handler.ast_player, time);
    handler.overlay = NO_ANIMATION;
}

// Whether a second animation plays.
int RS_astHasOverlay(const AstHandler &handler)
{
    if (handler.ast_player && handler.ast_player->overlay)
        return 1;
    return 0;
}

// Blends two more animations into the one that plays. Only if player_kind has AST_BLENDS.
void RS_astStartBlend(AstHandler &handler, int first, int second)
{
    if (handler.ast_player && (handler.player_kind & AST_BLENDS)) {
        RS_astPlayerStartBlend((AstBlendPlayer *)handler.ast_player, first, second);
        if (handler.second_player)
            RS_astPlayerStartBlend((AstBlendPlayer *)handler.second_player, first, second);
    }
}

// Lets the two animations of RS_astStartBlend fade out again.
void RS_astStopBlend(AstHandler &handler)
{
    if (handler.ast_player && (handler.player_kind & AST_BLENDS)) {
        RS_astPlayerStopBlend((AstBlendPlayer *)handler.ast_player);
        if (handler.second_player)
            RS_astPlayerStopBlend((AstBlendPlayer *)handler.second_player);
    }
}

// Sets the value of a part of the model, for example an angle, on all tracks that play.
void RS_astSetPartValue(AstHandler &handler, int part, float value)
{
    if (handler.ast_player) {
        RS_animHandlerSetPartValue(handler.ast_player->mixer, part, value);
        if (handler.second_player)
            RS_animHandlerSetPartValue(handler.second_player->mixer, part, value);
    }
}

// The same as RS_astSetPartValue for a part with three numbers.
void RS_astSetPartVector(AstHandler &handler, int part, const Vec3 *value)
{
    if (handler.ast_player) {
        RS_animHandlerSetPartVector(handler.ast_player->mixer, part, value);
        if (handler.second_player)
            RS_animHandlerSetPartVector(handler.second_player->mixer, part, value);
    }
}

// Returns the value that a part of the model has on the first track that plays.
float RS_astGetPartValue(const AstHandler &handler, int part)
{
    if (handler.ast_player)
        return RS_animHandlerGetPartValue(handler.ast_player->mixer, part);
    return 0.0f;
}

// Returns how far the animations of RS_astStartBlend are blended in, from 0 to 1.
float RS_astGetBlend(const AstHandler &handler)
{
    if (handler.ast_player)
        return RS_astPlayerGetBlend(handler.ast_player);
    return 1.0f;
}

// Sets the function that gets the events of the animations.
void RS_astSetEventCallback(AstHandler &handler, AnimEventCallback callback)
{
    handler.event_callback = callback;
    if (handler.ast_player)
        handler.ast_player->mixer->event_callback = callback;
}

}

// Stops all animations at once.
void RS_astStopAll(AstHandler &handler)
{
    if (handler.ast_player)
        RS_animHandlerStopAll(handler.ast_player->mixer);
}

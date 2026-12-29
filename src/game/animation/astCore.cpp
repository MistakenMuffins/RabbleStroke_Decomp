#include "animation/animation.h"

// Plays another animation. flags: see ANIMATION_SPEED_AHEAD; time: how long the fade takes, in seconds.
void RS_astPlayerPlay(AstPlayer *player, int animation, float speed, int flags, float time)
{
    int clip = loaded_ast_clips.RS_getClipId(player->clips, animation);
    float progress = 0.0f;

    if ((flags & ANIMATION_KEEPS_PROGRESS) && player->track)
        progress = player->track->progress;
    if (time != 0.0f)
        player->track = RS_animHandlerFadeTo(player->mixer, 0, player->clip_id, clip, animation, 0.0f, 1.0f, time, time, 1, progress,
                                             RS_astPlayerTrackCallback);
    else
        player->track = RS_animHandlerPlay(player->mixer, 0, clip, animation, progress, RS_astPlayerTrackCallback);
    player->has_ended = 0;
    RS_animTrackSetStopsAtEnd(player->track, true);
    RS_astPlayerSetSpeed(player, speed, flags);
    player->clip_id = clip;
    if (player->flags & PLAYER_BLENDS) {
        AstBlendPlayer *blend_player = (AstBlendPlayer *)player;
        AnimState *state = player->RS_getAnimState();

        if (blend_player->blend_tracks[0] || blend_player->blend_tracks[1])
            RS_animSetTrackPartWeights(state, player->track->index, blend_player->other_weights, 0);
        else
            RS_animSetTrackPartWeights(state, player->track->index, 0, 0);
    }
}

// Sets the speed of the animation. flags: ANIMATION_SPEED_AHEAD and ANIMATION_SPEED_SIDEWAYS mean that speed is how fast the object
// moves, and the animation has to fit that; otherwise 1 is the normal speed.
void RS_astPlayerSetSpeed(AstPlayer *player, float speed, int flags)
{
    if (flags & ANIMATION_SPEED_AHEAD) {
        Vec3 velocity;

        velocity = player->RS_getClipVelocity();
        if (velocity.u.values[2] != 0.0f)
            speed /= RS_abs(velocity.u.values[2]);
        else
            speed = 1.0f;
    } else if (flags & ANIMATION_SPEED_SIDEWAYS) {
        Vec3 velocity;

        velocity = player->RS_getClipVelocity();
        if (velocity.u.values[0] != 0.0f)
            speed /= RS_abs(velocity.u.values[0]);
        else
            speed = 1.0f;
    }
    if (player->track)
        player->track->speed = speed;
}

// Constructor. The animation starts at a random place.
AstPlayer::AstPlayer(AstHandler *handler, int clips, const int *model_instance, int animation, int groups, int max_tracks)
{
    this->handler = handler;
    this->clips = clips;

    AstClips *loaded = loaded_ast_clips.clips[this->clips];

    mixer = new ANIMhandler(this, max_tracks, groups, *model_instance);
    mixer->detail = 1.0f;
    mixer->RS_setMaxPlaying(max_tracks);
    clip_id = loaded->clip_ids[animation];
    track = RS_animHandlerPlay(mixer, 0, clip_id, animation, RS_randFloatMax(1.0f), RS_astPlayerTrackCallback);
    RS_animTrackSetStopsAtEnd(track, true);
    has_ended = 0;
    flags = 0;
    overlay = 0;
}

// Constructor. It needs three groups: one for the first animation, and one for each of the two others.
AstBlendPlayer::AstBlendPlayer(AstHandler *handler, int clips, const int *model_instance, int animation, int groups, int max_tracks)
    : AstPlayer(handler, clips, model_instance, animation, groups, max_tracks)
{
    blend_tracks[0] = 0;
    blend_tracks[1] = 0;

    int size = RS_animGetPartWeightsSize(RS_getAnimState());

    blend_weights[0] = (float *)RS_memAlloc(size, 0);
    blend_weights[1] = (float *)RS_memAlloc(size, 0);
    other_weights = (float *)RS_memAlloc(size, 0);
    flags |= PLAYER_BLENDS;
    blend_target = blend = 0.0f;
}

// Moves the blend towards its target. At 0 the two other animations stop, and the first one gets all the parts back.
void RS_astPlayerUpdateBlend(AstBlendPlayer *player, float seconds)
{
    if (player->blend == player->blend_target)
        return;

    float step = seconds * BLEND_SPEED;

    if (player->blend < player->blend_target) {
        player->blend += step;
        if (player->blend > player->blend_target)
            player->blend = player->blend_target;
    } else {
        player->blend -= step;
        if (player->blend < player->blend_target)
            player->blend = player->blend_target;
        if (player->blend == 0.0f) {
            if (player->blend_tracks[0]) {
                RS_animHandlerStopClip(player->mixer, 1, player->blend_clip_ids[0], 0.0f);
                player->blend_tracks[0] = 0;
            }
            if (player->blend_tracks[1]) {
                RS_animHandlerStopClip(player->mixer, 2, player->blend_clip_ids[1], 0.0f);
                player->blend_tracks[1] = 0;
            }
            if (player->track)
                RS_animSetTrackPartWeights(player->RS_getAnimState(), player->track->index, 0, 0);
        }
    }
    RS_animHandlerFadeGroup(player->mixer, 1, player->blend, 0.0f);
    RS_animHandlerFadeGroup(player->mixer, 2, player->blend * 0.5f, 0.0f);
}

// Blends two more animations into the one that plays: the second one gets half of the blend. Both stand still: they are poses. The
// animation that plays does not move the joints and nodes any more that the first one of them moves.
void RS_astPlayerStartBlend(AstBlendPlayer *player, int first, int second)
{
    player->blend_clip_ids[0] = player->RS_start(1, (unsigned char)first, 0.0f, 0.0f, &player->blend_tracks[0]);
    RS_astPlayerFindMovedParts(player, player->blend_tracks[0], player->blend_weights[0]);
    player->blend_clip_ids[1] = player->RS_start(2, (unsigned char)second, 0.0f, 0.0f, &player->blend_tracks[1]);
    RS_astPlayerFindMovedParts(player, player->blend_tracks[1], player->blend_weights[1]);

    AnimState *state = player->RS_getAnimState();
    unsigned int count = RS_animGetPartWeightsSize(state) / sizeof(float);

    for (unsigned int i = 0; count > 0; count--, i++) {
        float weight = 1.0f;

        if (player->blend_weights[0])
            weight -= player->blend_weights[0][i];
        if (weight < 0.0f)
            weight = 0.0f;
        player->other_weights[i] = weight;
    }
    if (player->track)
        RS_animSetTrackPartWeights(state, player->track->index, player->other_weights, 0);
    player->blend_target = 1.0f;
}

// Finds out which joints and nodes of the model a track's animation moves: those get the weight 1, all others 0. The track gets these weights.
void RS_astPlayerFindMovedParts(AstBlendPlayer *player, ANIMtrack *track, float *weights)
{
    if (!weights)
        return;

    AnimState *state = player->RS_getAnimState();
    AnimClip *clip = track->clip;
    unsigned int count = RS_animGetPartWeightsSize(state) / sizeof(float);

    if (!clip->unk_8)
        return;
    for (unsigned int i = 0; i < count; i++) {
        int bit = 1 << i % 32;

        if (clip->unk_4[i / 32] & bit || clip->unk_8[i / 32] & bit)
            weights[i] = 1.0f;
        else
            weights[i] = 0.0f;
    }
    RS_animSetTrackPartWeights(state, track->index, weights, 0);
}

// Clears the table of loaded animations.
void RS_astClipsInit(AstClipsTable *table)
{
    for (int i = 0; i < MAX_AST_CLIPS; i++)
        table->clips[i] = 0;
}

// Frees all loaded animations.
void RS_astClipsFreeAll(AstClipsTable *table)
{
    for (int i = 0; i < MAX_AST_CLIPS; i++)
        delete table->clips[i];
}

// Loads the animations of a kind of character, unless they are loaded already, and counts one user more. A name without a file gets
// the id -1.
AstClips *RS_astClipsLoad(AstClipsTable *table, int number, const char *class_name, const char *const *names, int count)
{
    if (!table->clips[number])
        table->clips[number] = new AstClips(number, class_name, names, count);
    table->clips[number]->users++;
    return table->clips[number];
}

// Counts one user less of a kind of character's animations, and frees them after the last one.
void RS_astClipsRelease(AstClipsTable *table, int number)
{
    table->clips[number]->users--;
    if (table->clips[number]->users == 0) {
        delete table->clips[number];
        table->clips[number] = 0;
    }
}

// Destructor: also frees the ANIMhandler.
AstPlayer::~AstPlayer()
{
    delete mixer;
}

// Moves the animations of a player on and works out the model's new pose.
void RS_astPlayerUpdate(AstPlayer *player, const int *model_instance, float seconds)
{
    if (player->flags & PLAYER_BLENDS)
        RS_astPlayerUpdateBlend((AstBlendPlayer *)player, seconds);
    RS_animHandlerUpdate(player->mixer, seconds);
    RS_modelInstanceUpdatePose(*model_instance);
}

// How the clips that play move the model, in units per second.
Vec3 RS_astPlayerGetAnimationVelocity(AstPlayer *player)
{
    if (player->mixer && RS_astPlayerGetProgress(player) <= 1.0f)
        return player->mixer->clip_velocity;

    Vec3 none;
    none.u.values[0] = none.u.values[1] = none.u.values[2] = 0.0f;
    return none;
}

// How the animations move the model, in units per second: worked out from the parts of the model that move, or else from the clips.
Vec3 RS_astPlayerGetPartsVelocity(AstPlayer *player)
{
    if (player->mixer && RS_astPlayerGetProgress(player) <= 1.0f)
        return player->mixer->velocity;

    Vec3 none;
    none.u.values[0] = none.u.values[1] = none.u.values[2] = 0.0f;
    return none;
}

// How the clip of the first animation moves the model, in units per second.
Vec3 RS_astPlayerGetFirstAnimationVelocity(AstPlayer *player)
{
    if (player->track && RS_astPlayerGetProgress(player) <= 1.0f)
        return player->track->clip_velocity;

    Vec3 none;
    none.u.values[0] = none.u.values[1] = none.u.values[2] = 0.0f;
    return none;
}

// Returns the frame that the animation has got to.
float RS_astPlayerGetFrame(AstPlayer *player)
{
    if (player->track)
        return player->track->frame;
    return 0.0f;
}

// Returns the last frame of the animation, or of the part of it that is repeated.
float RS_astPlayerGetLastFrame(AstPlayer *player)
{
    if (player->track)
        return player->track->loop_last_frame;
    return 0.0f;
}

// Returns how much of the animation is over, from 0 to 1.
float RS_astPlayerGetProgress(AstPlayer *player)
{
    if (player->track)
        return player->track->progress;
    return 0.0f;
}

// Lets the animation go on from another place, from 0 to 1.
void RS_astPlayerSetProgress(AstPlayer *player, float progress)
{
    if (player->track)
        RS_animTrackSetProgress(player->track, progress);
}

// Starts the animation from the beginning again.
void RS_astPlayerRestart(AstPlayer *player)
{
    if (player->track) {
        RS_animTrackSetProgress(player->track, 0.0f);
        RS_animMacroReset(player->track);
        player->has_ended = 0;
    }
}

// Returns how much of the second animation is over, from 0 to 1.
float RS_astPlayerGetOverlayProgress(AstPlayer *player)
{
    if (player->overlay)
        return player->overlay->progress;
    return 0.0f;
}

// Returns the speed of the animation; 1 is the normal one.
float RS_astPlayerGetSpeed(AstPlayer *player)
{
    if (player->track)
        return player->track->speed;
    return 1.0f;
}

// The callback of all tracks that a player starts.
int RS_astPlayerTrackCallback(ANIMtrack *track, TrackEvent *event)
{
    RS_astPlayerOnTrackEvent(event->player, track, event);
    return 1;
}

// What a player does when one of its tracks has ended or begins again: it remembers that the first animation is over, also if it
// goes on from its start. The second animation fades out when it would begin again; once it has ended, it is gone.
int RS_astPlayerOnTrackEvent(AstPlayer *player, ANIMtrack *track, TrackEvent *event)
{
    RS_astOnTrackEvent(player->handler, track->number, event->kind);
    if (player->track == track) {
        player->has_ended = 1;
    } else if (track == player->overlay) {
        if (event->kind)
            RS_animTrackFadeTo(track, 0.0f, 0.3f, CURVE_LINEAR);
        else
            player->overlay = 0;
    }
    return 1;
}

// Returns how far the two other animations are blended in, from 0 to 1.
float RS_astPlayerGetBlend(AstPlayer *player)
{
    if (player->flags & PLAYER_BLENDS)
        return ((AstBlendPlayer *)player)->blend;
    return 1.0f;
}

// Starts a second animation on top of the first one, for some of the parts of the model. The one before it fades out.
// weights: which of AstHandler::part_weights, from 0 to 2; time: how long it takes to fade in, in seconds.
void RS_astPlayerStartOverlay(AstPlayer *player, int animation, float speed, int weights, float time)
{
    if (player->overlay)
        RS_animTrackFadeTo(player->overlay, 0.0f, 0.3f, CURVE_LINEAR);
    player->RS_start(1, animation, speed, time, &player->overlay);

    int flag;
    if (weights == 0)
        flag = TRACK_USES_WEIGHTS_0;
    else if (weights == 1)
        flag = TRACK_USES_WEIGHTS_1;
    else
        flag = TRACK_USES_WEIGHTS_2;
    player->overlay->flags |= flag;
}

// Fades the second animation out.
void RS_astPlayerFadeOutOverlay(AstPlayer *player, float time)
{
    if (player->overlay)
        RS_animTrackFadeTo(player->overlay, 0.0f, time, CURVE_LINEAR);
}

// Lets one second animation fade into another: their group can then have two at the same time.
void RS_astPlayerAllowOverlayFades(AstPlayer *player)
{
    player->mixer->groups[1].max_count = 2;
}

// Destructor: frees the lists of what its animations move.
AstBlendPlayer::~AstBlendPlayer()
{
    if (blend_weights[0])
        RS_memFree(blend_weights[0]);
    if (blend_weights[1])
        RS_memFree(blend_weights[1]);
    if (other_weights)
        RS_memFree(other_weights);
}

// Lets the two other animations fade out.
void RS_astPlayerStopBlend(AstBlendPlayer *player)
{
    player->blend_target = 0.0f;
}

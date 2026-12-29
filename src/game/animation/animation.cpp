#include "animation/animation.h"
#include "animation/animation_tracks.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "system/memory_heap.h"

// Moves the tracks of a group on. If the group has no weight and gets none, its tracks stop.
void RS_animGroupUpdate(ANIMgroup *group, float seconds)
{
    Curve *curve = &group->weight;
    float weight = RS_curveStep(curve, seconds);
    float target = curve->to;

    if (weight > 0.0f || (weight == 0.0f && target != 0.0f)) {
        group->weight_sum = 0.0f;
        for (int i = 0; i < group->max_count; i++) {
            ANIMtrack *track = group->tracks[i];

            if (track) {
                if (RS_animTrackUpdate(track, seconds)) {
                    track->handler->order[track->handler->order_count++] = track->index;
                    group->weight_sum += track->weight.value;
                } else if (!track->stays) {
                    group->RS_stopTrack(i, 1);
                }
            }
        }
    } else {
        group->RS_stopAll(1);
    }
}

// Adds up the velocities of a group's tracks. Each one counts as much as it has a share in the group.
void RS_animGroupUpdateVelocity(ANIMgroup *group)
{
    group->clip_velocity.RS_clear();
    group->velocity.RS_clear();
    for (int i = 0; i < group->max_count; i++) {
        ANIMtrack *track = group->tracks[i];

        if (track) {
            Vec3 velocity;

            velocity = track->RS_getClipVelocity();
            group->clip_velocity.RS_addScaled(velocity, track->share);
            velocity = track->RS_getVelocity();
            group->velocity.RS_addScaled(velocity, track->share);
        }
    }
}

// Fades from one of a group's clips to a track. slot: -1 for a new track; else the track is in that slot already and begins again.
// Returns 0 if a new track has no room.
ANIMtrack *RS_animGroupFadeToTrack(ANIMgroup *group, ANIMtrack *track, int old_clip_id, int clip_id, int number, float from, float to, float time,
    float old_time, int slot, TrackCallback callback, float progress)
{
    int old_slot;
    ANIMtrack *old_track = group->RS_findTrack(old_clip_id, &old_slot);

    if (old_track) {
        if (old_time > 0.0f)
            RS_animTrackFadeTo(old_track, 0.0f, old_time, CURVE_LINEAR);
        else
            group->RS_stopTrack(old_slot, 1);
    }
    if (slot == -1) {
        if (group->count >= group->max_count)
            return 0;

        for (slot = 0; slot < group->max_count; slot++)
            if (!group->tracks[slot])
                break;
        group->count++;
        group->tracks[slot] = RS_animTrackStart(track, group->index, slot, clip_id, number, progress, callback);
        RS_animTrackFade(track, from, to, time, CURVE_LINEAR);
    } else {
        RS_animTrackTellEnded(track);
        group->tracks[slot] = RS_animTrackRestart(track, number, callback, progress);
        RS_animTrackFadeTo(track, to, time, CURVE_LINEAR);
    }
    return track;
}

// Constructor. The first group can fade from one animation to another, the others have only one at a time. The pointers to their tracks are right behind the
// groups. How many tracks may play, and the detail, are set anew by the constructor of AstPlayer.
ANIMhandler::ANIMhandler(AstPlayer *player, int max_tracks, int groups, int model_instance)
{
    event_callback = 0;
    track_count = max_tracks;
    this->model_instance = model_instance;
    this->player = player;
    used_count = 0;
    used_tracks = 0;
    clip_velocity.RS_clear();
    velocity.RS_clear();
    max_playing = --max_tracks;
    if (max_tracks == 0)
        max_playing = 1;
    detail = 0.5f;
    is_new = 1;

    int groups_size = groups * sizeof(ANIMgroup);
    int pointers_size = groups * sizeof(ANIMtrack *); // for one track in each group

    int i;
    for (i = 0; i < MAX_ANIM_TRACKS; i++)
        order[i] = i;
    order_count = 0;

    tracks = (ANIMtrack *)RS_memAlloc(track_count * sizeof(ANIMtrack), 0);
    for (i = 0; i < track_count; i++) {
        tracks[i].handler = this;
        tracks[i].index = i;
    }

    int count = groups;
    group_count = groups;
    ANIMgroup *memory = (ANIMgroup *)RS_memAlloc(groups_size + track_count * pointers_size, MEMORY_FLAG_CLEAR);
    this->groups = memory;
    memory += count;
    ANIMtrack **group_tracks = (ANIMtrack **)memory;
    for (i = 0; i < group_count; i++) {
        this->groups[i].tracks = group_tracks;
        group_tracks += track_count;
    }
    for (int i = 0; i < group_count; i++) {
        this->groups[i].index = i;
        if (i == 0)
            this->groups[0].max_count = 2;
        else
            this->groups[i].max_count = 1;

        // Each group starts with its full weight.
        float weight;
        if (i == 0)
            weight = 1.0f;
        else
            weight = 1.0f;
        RS_curveStart(&this->groups[i].weight, weight, weight, 0.0f, CURVE_LINEAR, 0);
    }

    ANIMgroup *end = this->groups + count; // never used
}

// Starts an animation on a track. progress: where in it, from 0 to 1.
ANIMtrack *RS_animTrackStart(ANIMtrack *track, int group, int slot, int clip_id, int number, float progress, TrackCallback callback)
{
    AnimRange range;

    track->group = group;
    track->slot = slot;
    track->clip_id = clip_id;
    track->speed = 1.0f;
    track->callback = callback;
    track->number = number;
    track->flags = 0;
    track->stays = 0;
    RS_curveStart(&track->weight, 1.0f, 1.0f, 0.0f, CURVE_LINEAR, 0);
    track->share = 1.0f;
    track->age = 0.0f;
    if (RS_animTrackFindClip(track->handler, track, clip_id))
        RS_modelInstancePrepareClip(track->handler->model_instance, track->clip, &range);
    else
        RS_modelInstanceGetClipRange(track->handler->model_instance, track->clip, &range);
    track->first_frame = range.first_frame;
    track->last_frame = range.last_frame;
    track->frame = track->first_frame;
    track->loop_first_frame = track->first_frame;
    track->loop_last_frame = track->last_frame;
    track->RS_updateProgress();
    RS_animMacroReset(track);
    RS_animMacroRun(track, track->handler, track, 0.0f);
    range.clip = track->clip;
    RS_modelInstanceStartClip(track->handler->model_instance, &range, track->index);

    float scale = track->RS_getFrameScale();

    RS_modelInstanceGetClipVelocity(track->handler->model_instance, track->clip, &track->clip_velocity, scale);
    track->RS_setProgress(progress);

    const unsigned char *parts = track->handler->player->handler->velocity_parts;

    if (parts[0] != NO_VELOCITY_PARTS) {
        for (int i = 0; i < 3; i++)
            track->last_place.u.values[i] = RS_animHandlerGetTrackPartValue(track->handler, parts[i], track->index);
    } else {
        for (int i = 0; i < 3; i++)
            track->last_place.u.values[i] = 0.0f;
    }
    return track;
}

// Moves a track on. Returns 0 when it is over: the animation has ended, or it has faded out.
int RS_animTrackUpdate(ANIMtrack *track, float seconds)
{
    int plays = 1;

    float normal_frames = seconds * FRAMES_PER_SECOND;
    float frames = track->speed * normal_frames;

    track->age += seconds;
    track->frame += frames;
    if (track->frame < track->first_frame) // it plays backwards: goes on from the end
        track->frame += track->last_frame;
    if (!RS_animMacroRun(track, track->handler, track, frames)) {
        if (track->frame >= track->loop_last_frame)
            track->frame = track->loop_last_frame;
        plays = 0;
    }
    track->RS_updateProgress();

    float weight = RS_curveStep(&track->weight, seconds);

    if (!track->stays && fn_8003E6EC(weight, 0.0f, 0.000001f))
        plays = 0;
    return plays;
}

// Works out how fast a track moves the model. If the object has parts for that, by how much they have changed; else by the clip.
void RS_animTrackUpdateVelocity(ANIMtrack *track, float seconds)
{
    const unsigned char *parts = track->handler->player->handler->velocity_parts;

    if (parts[0] != NO_VELOCITY_PARTS) {
        for (int i = 0; i < 3; i++) {
            float value = RS_animHandlerGetTrackPartValue(track->handler, parts[i], track->index);
            float speed;

            if (seconds != 0.0f && (track->flags & TRACK_JUMPED) == 0)
                speed = (value - track->last_place.u.values[i]) / seconds;
            else
                speed = 0.0f;
            track->last_place.u.values[i] = value;
            switch (i) {
            case 0:
                track->velocity.u.values[0] = speed;
                break;
            case 1:
                track->velocity.u.values[1] = speed;
                break;
            case 2:
                track->velocity.u.values[2] = speed;
                break;
            }
        }
    } else {
        track->velocity.RS_setScaled(track->clip_velocity, track->speed);
    }
    if (track->flags & TRACK_JUMPED)
        track->flags ^= TRACK_JUMPED;
}

// Stops tracks if too many play. If more than detail allows are used, as many of those that fade out already do that faster now, within 0.1 seconds. If
// more than max_playing are used, the rest of them stop at once: first those that fade out, then others. Those with the smallest share always go first.
void RS_animHandlerLimitTracks(ANIMhandler *handler)
{
    if (!handler->used_count)
        return;

    TrackRanking ranking;
    int i;
    int count;

    for (i = 0; i < handler->track_count; i++) {
        if (handler->RS_isUsed(i)) {
            ANIMtrack *track = &handler->tracks[i];

            if (!track->stays)
                ranking.RS_add(track);
        }
    }
    RS_trackRankingSort(&ranking);

    int too_many = handler->used_count - fn_8003E6C4(handler->track_count * handler->detail);

    if (too_many > 0) {
        count = ranking.RS_getFadingCount();
        for (i = 0; i < count && i < too_many; i++) {
            Curve *weight = &handler->tracks[ranking.RS_getFading(i)].weight;
            float time_left = RS_curveGetTimeLeft(weight);
            float left = 1.0f - RS_curveGetValueProgress(weight);

            if (time_left > 0.1f)
                RS_curveStart(weight, weight->value, 0.0f, left * 0.1f, CURVE_LINEAR, 0);
        }
    }
    too_many = handler->used_count - handler->max_playing;
    if (too_many > 0) {
        count = ranking.RS_getFadingCount();
        for (i = 0; i < count && i < too_many; i++) {
            ANIMtrack *track = &handler->tracks[ranking.RS_getFading(i)];

            handler->groups[track->group].RS_stopTrack(track->slot, 1);
        }
    }
    too_many = handler->used_count - handler->max_playing;
    if (too_many > 0) {
        count = ranking.RS_getPlayingCount();
        for (i = 0; i < count && i < too_many; i++) {
            ANIMtrack *track = &handler->tracks[ranking.RS_getPlaying(i)];

            handler->groups[track->group].RS_stopTrack(track->slot, 1);
        }
    }
}

// Sets the velocity of everything that an ANIMhandler plays: that of its first group. seconds is never read.
void RS_animHandlerUpdateVelocity(ANIMhandler *handler, float seconds)
{
    handler->clip_velocity.RS_clear();
    handler->velocity.RS_clear();
    for (unsigned int i = 0; i < MOVING_GROUPS; i++) {
        if (handler->RS_getGroupCount(i) > 0) {
            Vec3 velocity;

            RS_animGroupUpdateVelocity(&handler->groups[i]);
            velocity = handler->RS_getGroupClipVelocity(i);
            handler->RS_addClipVelocity(velocity);
            velocity = handler->RS_getGroupVelocity(i);
            handler->RS_addVelocity(velocity);
        }
    }
}

// Moves everything on that an ANIMhandler plays: the order of its tracks, how much each one counts, its frame and its parts.
void RS_animHandlerUpdate(ANIMhandler *handler, float seconds)
{
    int i;

    handler->is_new = 0;
    handler->order_count = 0;
    RS_animHandlerLimitTracks(handler);
    for (i = 0; i < handler->group_count; i++)
        RS_animGroupUpdate(&handler->groups[i], seconds);

    int playing = handler->order_count;

    for (i = 0; handler->order_count < MAX_ANIM_TRACKS; i++)
        if (!handler->RS_isUsed(i))
            handler->order[handler->order_count++] = i;
    RS_modelInstanceSetTrackOrder(handler->model_instance, handler->order);
    if (!playing)
        return;

    for (i = 0; i < playing; i++) {
        ANIMtrack *track = &handler->tracks[handler->order[i]];
        float scale = handler->groups[track->group].RS_getWeightSum();
        float share;

        // The share: the weights of a group's tracks count together as much as the group. Those of tracks that only move some parts are taken as they are.
        if (scale > 0.0f) {
            scale = 1.0f / scale;
            if (track->flags & TRACK_USES_WEIGHTS)
                share = track->weight.value * handler->groups[track->group].RS_getWeight();
            else
                share = track->weight.value * scale * handler->groups[track->group].RS_getWeight();
        } else {
            RS_debugPrint("Animation update for instance 0x%08x has zero track weight sum in group %d!\n", handler->model_instance, track->group);
            share = 0.0f;
        }
        track->share = share;
        RS_modelInstanceSetTrackWeight(handler->model_instance, handler->order[i], share);
        if (track->flags & TRACK_USES_WEIGHTS) {
            int list;

            if (track->flags & TRACK_USES_WEIGHTS_0)
                list = 0;
            else if (track->flags & TRACK_USES_WEIGHTS_1)
                list = 1;
            else
                list = 2;

            float *weights = handler->player->handler->RS_getPartWeights(list);

            if (weights)
                RS_modelInstanceSetTrackNodeWeights(handler->model_instance, weights, 0, handler->order[i]);
        }
        RS_modelInstanceSetTrackFrame(handler->model_instance, handler->order[i], track->frame);
        RS_animTrackUpdateVelocity(track, seconds);
    }
    RS_animHandlerUpdateVelocity(handler, seconds);
}

// Fades from a clip that a group plays to another animation. reuse: if the group has that one already, its track begins again.
// Otherwise it gets a new track; if the group is full, the one with the smallest weight has to stop first. Returns the track, or 0.
ANIMtrack *RS_animHandlerFadeTo(ANIMhandler *handler, int group_number, int old_clip_id, int clip_id, int number, float from, float to, float time,
    float old_time, int reuse, float progress, TrackCallback callback)
{
    ANIMgroup *group = &handler->groups[group_number];
    int slot = -1;
    ANIMtrack *track = 0;
    int has_room = group->count < group->max_count;

    if (reuse) {
        track = group->RS_findTrack(clip_id, &slot);
        if (track)
            has_room = 1;
    }
    if (!has_room) {
        group->RS_stopWeakest();
        has_room = 1;
    }
    // has_room is always 1 by now.
    if (has_room && !track) {
        int index = handler->RS_allocateTrack();

        if (index >= 0)
            track = &handler->tracks[index];
    }
    if (track)
        track = RS_animGroupFadeToTrack(group, track, old_clip_id, clip_id, number, from, to, time, old_time, slot, callback, progress);
    return track;
}

// Fades a group of animations in or out.
void RS_animHandlerFadeGroup(ANIMhandler *handler, int group, float weight, float time)
{
    handler->groups[group].RS_fadeTo(weight, time);
}

// Stops everything that a group plays and starts another animation in it. Returns its track, or 0 if there is no room.
ANIMtrack *RS_animHandlerPlay(ANIMhandler *handler, int group, int clip_id, int number, float progress, TrackCallback callback)
{
    handler->groups[group].RS_stopAll(1);

    int index = RS_animHandlerAllocateTrack(handler, handler->groups[group].unk_40);
    if (index < 0)
        return 0;

    ANIMtrack *track = handler->tracks + index;
    return handler->groups[group].RS_start(track, clip_id, number, callback, progress);
}

// Destructor: frees the groups and the tracks. The memory of the groups has their lists of tracks as well.
ANIMhandler::~ANIMhandler()
{
    RS_memFree(groups);
    RS_memFree(tracks);
}

// Makes a block for the animations of one class. Returns its number.
int RS_animDataCreateGroup(const char *class_name, int count)
{
    return RS_animDataMgrCreateGroup(anim_data_manager, class_name, count);
}

// Frees a block of animations. Returns whether it was empty; if not, it stays.
int RS_animDataFreeGroup(int block)
{
    return RS_animDataMgrFreeGroup(anim_data_manager, block);
}

// Empties a block of animations. Returns how many it had.
int RS_animDataEmptyGroup(int block)
{
    return RS_animDataMgrEmptyGroup(anim_data_manager, block);
}

// Adds an animation to a block. Returns its id.
int RS_animDataAddClip(int block, const void *file, int size)
{
    return RS_animDataMgrAddClip(anim_data_manager, block, file, size);
}

// Lets an animation go on from another place, from 0 to 1.
void RS_animTrackSetProgress(ANIMtrack *track, float progress)
{
    track->progress = progress;
    if (progress < 0.0f)
        track->progress = 0.0f;
    if (track->progress >= 1.0f)
        track->progress = 0.999999f;
    track->frame = (track->last_frame - track->first_frame) * track->progress;
    track->flags |= TRACK_JUMPED;
}

// Tells the owner of an animation that it has ended. Returns what the callback does, 1 without one.
int RS_animTrackTellEnded(ANIMtrack *track)
{
    int result;

    if (!track->callback)
        result = 1;
    else
        result = track->RS_notify(TRACK_ENDED);
    return result;
}

// Tells the owner of an animation that it begins again.
void RS_animTrackTellLooped(ANIMtrack *track)
{
    if (track->callback)
        track->RS_notify(TRACK_LOOPED);
}

// Moves the weight of a playing animation from what it is now to another one in the given time (seconds).
void RS_animTrackFadeTo(ANIMtrack *track, float weight, float time, int type)
{
    RS_curveMoveTo(&track->weight, weight, time, type);
}

// Moves the weight of a playing animation from one number to another in the given time (seconds).
void RS_animTrackFade(ANIMtrack *track, float from, float to, float time, int type)
{
    RS_curveStart(&track->weight, from, to, time, type, 0);
}

// Sets whether an animation stops when it has ended.
void RS_animTrackSetStopsAtEnd(ANIMtrack *track, bool stops)
{
    track->stays = !stops;
}

// Starts an animation again, for another number and another callback. If progress is not below 0 it does not begin at its start,
// but there (0 to 1).
ANIMtrack *RS_animTrackRestart(ANIMtrack *track, int number, TrackCallback callback, float progress)
{
    track->callback = callback;
    track->number = number;
    RS_animMacroReset(track);
    RS_animMacroRun(track, track->handler, track, 0.0f);
    if (progress >= 0.0f)
        track->RS_setProgress(progress);
    return track;
}

// Stops an animation: its track no longer moves the model. release: also gives the track back; notify: also tells its owner.
void RS_animTrackStop(ANIMtrack *track, int release, int notify)
{
    RS_modelInstanceStopTrack(track->handler->model_instance, track->index);
    if (release)
        RS_animHandlerFreeTrack(track->handler, track);
    if (notify && track->callback)
        track->RS_notify(TRACK_ENDED);
}

// Finds the two parts of the file of a track's animation, the script with the events and the clip: see AnimFile. Always returns 1. handler is never read.
int RS_animTrackFindClip(ANIMhandler *handler, ANIMtrack *track, int clip_id)
{
    const AnimFile *file = (const AnimFile *)RS_animDataMgrGetFile(anim_data_manager, clip_id);

    track->events = file->events;
    track->clip = (AnimClip *)&file->bytes[file->clip_offset];
    return 1;
}

// Sorts both lists of a TrackRanking, those tracks with the smallest share first.
void RS_trackRankingSort(TrackRanking *ranking)
{
    if (ranking->fading_count > 2) {
        ranking->RS_quickSort(ranking->fading, ranking->fading_order, 0, ranking->fading_count - 1);
    } else if (ranking->fading_count == 2) {
        if (ranking->fading[0].share > ranking->fading[1].share)
            RS_swap(ranking->fading_order, 0, 1);
    }
    if (ranking->playing_count > 2) {
        ranking->RS_quickSort(ranking->playing, ranking->playing_order, 0, ranking->playing_count - 1);
    } else if (ranking->playing_count == 2) {
        if (ranking->playing[0].share > ranking->playing[1].share)
            RS_swap(ranking->playing_order, 0, 1);
    }
}

// Gives a free track, or -1. unused is never read.
int RS_animHandlerAllocateTrack(ANIMhandler *handler, int unused)
{
    return handler->RS_allocateTrack();
}

// Makes a track free again.
void RS_animHandlerFreeTrack(ANIMhandler *handler, ANIMtrack *track)
{
    handler->used_tracks &= ~(1 << track->index);
    handler->used_count--;
}

// Takes an animation out of a group: fades it out in the given time (seconds), or stops it at once if that is 0.
void RS_animHandlerStopClip(ANIMhandler *handler, int group, int clip_id, float time)
{
    handler->groups[group].RS_stopClip(clip_id, time);
}

// Returns the value that one of the handler's tracks has for a part of the model.
float RS_animHandlerGetTrackPartValue(ANIMhandler *handler, int part, int track)
{
    return RS_modelInstanceGetPartValue(handler->model_instance, part, track);
}

// Returns the value that a part of the model has on the first track that is used, or on track 0 if none is.
float RS_animHandlerGetPartValue(ANIMhandler *handler, int part)
{
    for (int i = 0; i < MAX_ANIM_TRACKS; i++)
        if (handler->used_tracks >> i & 1)
            return RS_modelInstanceGetPartValue(handler->model_instance, part, i);
    return RS_modelInstanceGetPartValue(handler->model_instance, part, 0);
}

// Sets the value of a part of the model on all tracks that are used.
void RS_animHandlerSetPartValue(ANIMhandler *handler, int part, float value)
{
    for (int i = 0; i < MAX_ANIM_TRACKS; i++)
        if (handler->used_tracks >> i & 1)
            RS_modelInstanceSetPartValue(handler->model_instance, part, value, i);
}

// Sets the value of a part of the model that has three numbers on all tracks that are used.
void RS_animHandlerSetPartVector(ANIMhandler *handler, int part, const Vec3 *value)
{
    for (int i = 0; i < MAX_ANIM_TRACKS; i++)
        if (handler->used_tracks >> i & 1)
            RS_modelInstanceSetPartVector(handler->model_instance, part, value, i);
}

// Stops all animations of a handler, without telling anybody.
void RS_animHandlerStopAll(ANIMhandler *handler)
{
    for (int i = 0; i < handler->group_count; i++)
        handler->groups[i].RS_stopAll(0);
}

// Gets everything ready for loading animations.
int RS_animDataInit()
{
    anim_data_manager = RS_animDataMgrCreate();
    RS_astClipsInit(&loaded_ast_clips);
    return 1;
}

// Frees all loaded animations.
void RS_animDataFree()
{
    RS_astClipsFreeAll(&loaded_ast_clips);
    RS_animDataMgrDelete(anim_data_manager);
    anim_data_manager = 0;
}

// Sorts tracks by their share, the smallest first: a quicksort of their places in ranks.
void RS_trackRankingQuickSort(TrackRanking *ranking, TrackRank *ranks, signed char *order, int first, int last)
{
    ranking->RS_quickSort(ranks, order, first, last);
}

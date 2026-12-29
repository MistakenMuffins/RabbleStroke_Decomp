#ifndef ANIMATION_H
#define ANIMATION_H

// The animations of characters, from three layers:
//   AstHandler (character.h)   knows which animation of its set an object plays and what follows it.
//   AstPlayer                  starts that animation, and another one on top of it if there is one.
//   ANIMhandler                plays up to eight animations of one model instance at the same time and mixes them.

#include "characters/character.h"
#include "animation/curve.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object_table.h"

struct AstPlayer;
struct ANIMhandler;
struct ANIMtrack;

#define FRAMES_PER_SECOND 24.0f // of all animations

// The file of an animation has a small script that ANIMtrack::events points to: a row of events. Each one begins with its AnimEventCode.

// When ANIM_JUMP_IF jumps: how the frame of the animation compares to that of the event.
enum AnimEventCondition {
    ANIM_IF_EQUAL = 0, // also all other numbers
    ANIM_IF_NOT_EQUAL = 1,
    ANIM_IF_AT_LEAST = 2,
    ANIM_IF_AT_MOST = 3,
    ANIM_IF_ABOVE = 4,
    ANIM_IF_BELOW = 5
};

struct AnimEventJump { // ANIM_JUMP_IF
    unsigned char code;
    unsigned char condition; // AnimEventCondition
    u16 target; // where it goes on if the condition is true
    float frame;
};

// What an event does, its first byte. RS_animMacroRun does one after the other until one has to wait. All places to jump to are in bytes from the first event.
enum AnimEventCode {
    ANIM_END = 0,
    ANIM_SET_LOOP = 1,
    ANIM_LOOP = 2, // back to the first frame of the loop
    ANIM_SET_COUNTER = 3,
    ANIM_JUMP = 4,
    ANIM_NOTHING_1 = 5, // these two would repeat forever: they do not go on to the next event
    ANIM_NOTHING_2 = 6,
    ANIM_PAUSE = 7, // until the next update
    ANIM_HOLD = 8, // for good
    ANIM_WAIT = 9, // until the animation gets to a frame
    ANIM_TELL = 10, // if its number is 0: that the animation begins again. Other numbers do nothing
    ANIM_COUNT_UP = 11, // and jump when it is enough
    ANIM_COUNT_DOWN = 12, // and jump at 0
    ANIM_JUMP_IF = 13,
    ANIM_SET_PLACE = 14,
    ANIM_PASS_ON = 15 // to the callback of the ANIMhandler
};

// Negative numbers mean the first and the last frame of the animation.
struct AnimEventSetLoop { // ANIM_SET_LOOP
    unsigned char code;
    float first_frame;
    float last_frame;
};

struct AnimEventNumber { // ANIM_SET_COUNTER and ANIM_TELL. ANIM_LOOP and ANIM_PAUSE are as long, but only use code
    unsigned char code;
    unsigned char index; // ANIM_SET_COUNTER: which counter; ANIM_TELL: its number
    short value;
};

struct AnimEventTarget { // ANIM_JUMP, ANIM_COUNT_DOWN
    unsigned char code;
    unsigned char counter; // which one of ANIMtrack::event_counters
    u16 target;
};

struct AnimEventWait { // ANIM_WAIT
    unsigned char code;
    float frame; // negative: the last one of the loop
};

struct AnimEventCountUp { // ANIM_COUNT_UP
    unsigned char code;
    unsigned char counter;
    short count; // jumps when the counter has got to this
    u16 target;
};

struct AnimEventPlace { // ANIM_SET_PLACE
    unsigned char code;
    float place[3];
};

struct AnimEventPassOn { // ANIM_PASS_ON
    unsigned char code;
    unsigned char value_count;
    short number; // becomes AnimEvent::number
    float frame; // see ANIM_NO_FRAME
    int values[1]; // value_count of them
};

// In AnimEventPassOn::frame, besides the frame that the event belongs to.
#define ANIM_NO_FRAME -2.0f
#define ANIM_LAST_FRAME -1.0f // the last one of the loop

// What RS_animMacroRun gives to its events.
struct AnimEventState {
    ANIMhandler *handler;
    ANIMtrack *track;
    float frames; // how far the animation went on
    int unk_c; // never set
    Vec3 place; // of ANIM_SET_PLACE; never read
};

// What is passed on when an animation comes to its end or begins again.
enum TrackEventKind { TRACK_ENDED = 0, TRACK_LOOPED = 1 };

struct TrackEvent {
    int kind;
    AstPlayer *player;
    float frame; // where the animation is
    float frames_over; // how far that is behind the last frame of the loop
};

typedef int (*TrackCallback)(ANIMtrack *track, TrackEvent *event);

// An event that the script of an animation passes on.
struct AnimEvent {
    int number;
    float frame; // where the animation is
    float frames_over; // how far that is behind the frame of the event
    ANIMtrack *track;
    AstPlayer *player;
    const void *values;
};

typedef void (*AnimEventCallback)(AnimEvent *event);

// Is only set to 0.
struct AnimEventLoop {
    unsigned char count;
    unsigned char unk_1[3];
};

// One animation that plays.
struct ANIMtrack {
    AnimClip *clip;
    const unsigned char *events; // the clip's script
    float first_frame;
    float last_frame;
    Vec3 clip_velocity; // how fast the clip moves the model
    Vec3 velocity; // worked out from the parts of the model that move, or else clip_velocity with the speed
    float loop_first_frame;
    float loop_last_frame;
    float frame;
    float progress; // 0 to 1
    short event_counters[2]; // for ANIM_COUNT_UP and ANIM_COUNT_DOWN
    AnimEventLoop event_loops[4];
    u16 event_offset; // the next of its events, in bytes from the first one
    unsigned char has_ended; // its events
    signed char passed_count;
    unsigned char passed[4]; // the numbers of the ANIM_TELL events that this update has come to
    Vec3 last_place; // the values that the AstHandler's velocity_parts had in the last update
    unsigned char flags; // see TRACK_...
    ANIMhandler *handler;
    int number; // which animation of the player's set it is
    TrackCallback callback; // or 0
    int clip_id;
    signed char index; // in the handler
    signed char group;
    signed char slot; // in the group
    unsigned char stays; // 1: also when it has ended
    float age; // in seconds
    Curve weight;
    float speed; // 1: 24 frames per second
    float share; // how much it counts for the model: its part of all weights in its group, times the weight of the group

    void RS_setProgress(float new_progress);
    void RS_updateProgress() // from the frame
    {
        if (last_frame != first_frame)
            progress = frame / (last_frame - first_frame);
        else
            progress = 0.0f;
    }
    // Turns a way that the whole clip goes into a speed per second.
    float RS_getFrameScale() const { return last_frame != first_frame ? FRAMES_PER_SECOND / (last_frame - first_frame) : 0.0f; }
    Vec3 RS_getClipVelocity() const // with the speed
    {
        Vec3 result;
        result.u.values[0] = clip_velocity.u.values[0] * speed;
        result.u.values[1] = clip_velocity.u.values[1] * speed;
        result.u.values[2] = clip_velocity.u.values[2] * speed;
        return result;
    }
    Vec3 RS_getVelocity() const
    {
        Vec3 result;
        result.u.values[0] = velocity.u.values[0];
        result.u.values[1] = velocity.u.values[1];
        result.u.values[2] = velocity.u.values[2];
        return result;
    }
    int RS_notify(int kind); // calls the callback, which must be there; kind: a TrackEventKind
};

enum {
    TRACK_JUMPED = 0x1, // its frame was set, so its movement since the last one says nothing
    TRACK_USES_WEIGHTS_0 = 0x2, // this and the next two: it only moves some parts, those in one of AstHandler::part_weights
    TRACK_USES_WEIGHTS_1 = 0x4,
    TRACK_USES_WEIGHTS_2 = 0x8,
    TRACK_USES_WEIGHTS = TRACK_USES_WEIGHTS_0 | TRACK_USES_WEIGHTS_1 | TRACK_USES_WEIGHTS_2
};

inline void ANIMtrack::RS_setProgress(float new_progress)
{
    progress = new_progress;
    if (new_progress < 0.0f)
        progress = 0.0f;
    if (progress >= 1.0f)
        progress = 0.999999f;
    frame = (last_frame - first_frame) * progress;
    flags |= TRACK_JUMPED;
}

// Tracks of which one fades into another.
struct ANIMgroup {
    ANIMtrack **tracks; // max_count places, 0 where there is none
    Curve weight;
    Vec3 clip_velocity; // these two: of all its tracks together
    Vec3 velocity;
    float weight_sum; // of its tracks that play
    unsigned char unk_40; // never set
    signed char index;
    signed char max_count;
    signed char count;

    int RS_getCount() const { return count; }
    float RS_getWeight() const { return weight.value; }
    float RS_getWeightSum() const { return weight_sum; }
    Vec3 RS_getClipVelocity() const { return clip_velocity; }
    Vec3 RS_getVelocity() const { return velocity; }

    inline void RS_stopTrack(int slot, int notify);
    inline void RS_stopAll(int notify);
    inline ANIMtrack *RS_findTrack(int clip_id, int *slot);
    inline void RS_stopClip(int clip_id, float time);
    inline void RS_stopWeakest(); // the track with the smallest weight
    inline ANIMtrack *RS_start(ANIMtrack *track, int clip_id, int number, TrackCallback callback, float progress);
    void RS_fadeTo(float new_weight, float time)
    {
        if (new_weight < 0.0f)
            new_weight = 0.0f;
        else if (new_weight > 1.0f)
            new_weight = 1.0f;
        RS_curveMoveTo(&weight, new_weight, time, CURVE_COSINE_IN);
    }
};

enum { MAX_ANIM_TRACKS = 8 };
enum { MOVING_GROUPS = 1 }; // only this many groups count for the velocity

struct ANIMhandler {
    ANIMtrack *tracks;
    int max_playing; // if more play, those that fade out have to stop, then those with the smallest share
    float detail; // 0 to 1: if more than this part of the tracks is used, some of those that fade out do it faster
    signed char track_count;
    unsigned char used_tracks; // a bit for each
    signed char used_count;
    unsigned char is_new; // 1 until its first update; never read
    signed char order_count; // how many are in order so far
    unsigned char order[MAX_ANIM_TRACKS]; // the tracks that play come first
    Vec3 clip_velocity;
    Vec3 velocity;
    ANIMgroup *groups;
    unsigned char group_count;
    int model_instance; // the model that it moves
    AstPlayer *player; // whose it is
    AnimEventCallback event_callback; // gets the ANIM_PASS_ON events; or 0

    int RS_isUsed(int track) const { return used_tracks >> track & 1; }

    ANIMgroup *RS_getGroup(int index) { return &groups[index]; }
    int RS_getGroupCount(unsigned int index) const { return groups[index].RS_getCount(); }
    Vec3 RS_getGroupClipVelocity(unsigned int index) const { return groups[index].RS_getClipVelocity(); }
    Vec3 RS_getGroupVelocity(unsigned int index) const { return groups[index].RS_getVelocity(); }
    void RS_addClipVelocity(const Vec3 &other) { clip_velocity.RS_add(other); }
    void RS_addVelocity(const Vec3 &other) { velocity.RS_add(other); }

    void RS_setMaxPlaying(short count) { max_playing = count; }

    // Gives a free track, or -1. The body is in animation_tracks.h.
    inline int RS_allocateTrack();

    ANIMhandler(AstPlayer *player, int max_tracks, int groups, int model_instance) NAMED(ANIMhandler__ctor);
    ~ANIMhandler();
};

// What RS_animHandlerLimitTracks knows about a track.
struct TrackRank {
    signed char index;
    float share;
    float progress; // of its fade. This and age are never read
    float age;
};

// The tracks that could stop, for RS_animHandlerLimitTracks: those with a small share go first.
struct TrackRanking {
    TrackRank fading[MAX_ANIM_TRACKS]; // out
    TrackRank playing[MAX_ANIM_TRACKS];
    signed char playing_order[MAX_ANIM_TRACKS]; // places in playing
    signed char fading_order[MAX_ANIM_TRACKS];
    signed char playing_count;
    signed char fading_count;

    TrackRanking()
    {
        fading_count = 0;
        playing_count = 0;
    }

    int RS_getFadingCount() const { return fading_count; }
    int RS_getPlayingCount() const { return playing_count; }
    int RS_getFading(int i) const { return fading[fading_order[i]].index; } // the track's index, when they are sorted
    int RS_getPlaying(int i) const { return playing[playing_order[i]].index; }
    inline void RS_add(ANIMtrack *track);
    inline void RS_quickSort(TrackRank *ranks, signed char *order, int first, int last);
};

inline void RS_swap(signed char *numbers, int a, int b)
{
    signed char number = numbers[a];

    numbers[a] = numbers[b];
    numbers[b] = number;
}

// An element of a file that says which parts of a character the animations on top of others move. It begins with two counts, probably those of the model's
// joints and of its nodes. A number for each of these follows: PART_OF_..., or another one for the parts that only the first list has.
union PartsFileElement {
    int count;
    float part;
};

// The three lists of AstHandler::part_weights: the first one has all parts but PART_OF_NONE, the second one PART_OF_BODY, the third one that and PART_OF_ARM.
#define PART_OF_NONE 0.0f
#define PART_OF_BODY 0.2f
#define PART_OF_ARM 0.4f

// The file of an animation.
struct AnimFile {
    union {
        int clip_offset; // where in bytes the clip begins
        unsigned char bytes[1]; // all of the file
    };
    unsigned char events[1]; // the script goes on until the clip
};

// An entry of a set: one animation from a file.
struct AnimClipEntry {
    const void *file;
    int size; // 0: the entry is free
};

// A set of loaded animations.
struct AnimClipBlock {
    AnimClipEntry *entries; // right behind this
    u32 name_hash; // the RS_textChecksum of its name
    short used_count;
    short max_count;
    short next; // where the search for a free entry begins

    AnimClipEntry *RS_getEntry(int index) { return &entries[index]; }
};

// How a block lies in its memory.
struct AnimClipBlockMemory {
    AnimClipBlock block;
    AnimClipEntry entries[1]; // as many as max_count says
};

enum { MAX_CLIP_BLOCKS = 256 };

extern "C" {

extern u32 checksum_table[256]; // the table of the checksum below
extern unsigned char is_checksum_table_ready; // whether it is filled

}

// The CRC-32 of a text (0xedb88320).
inline u32 RS_textChecksum(const char *text)
{
    unsigned int length = RS_gsysStrlen(text);
    u32 sum = 0xffffffff;

    if (!is_checksum_table_ready) {
        for (int i = 0; i < 256; i++) {
            u32 value = i;

            for (int bit = 0; bit < 8; bit++) {
                if (value & 1)
                    value = value >> 1 ^ 0xedb88320;
                else
                    value >>= 1;
            }
            checksum_table[i] = value;
        }
        is_checksum_table_ready = 1;
    }
    for (unsigned int i = 0; i < length; i++) {
        unsigned char letter = text[i];

        sum = checksum_table[(sum ^ letter) & 0xff] ^ sum >> 8;
    }
    return ~sum;
}

// All animations that are loaded. An animation's id has the number of its block in the high half, and its entry in the low one.
struct AnimClipBlocks {
    AnimClipBlock *blocks[MAX_CLIP_BLOCKS];

    inline AnimClipBlocks();

    // Finds a free entry in a block, or returns -1.
    int RS_takeEntry(int block)
    {
        AnimClipBlock *clips = blocks[block];

        if (clips->used_count < clips->max_count) {
            int entry = clips->next;

            while (clips->entries[entry].size)
                entry = (entry + 1) % clips->max_count;
            blocks[block]->next = (entry + 1) % clips->max_count;
            clips->used_count++;
            return entry;
        }
        return -1;
    }

    int RS_isEmpty() const
    {
        for (int i = 0; i < MAX_CLIP_BLOCKS; i++)
            if (blocks[i])
                return 0;
        return 1;
    }
};

// The loaded animations of one kind of character.
struct AstClips {
    int block; // in the AnimClipBlocks
    int *clip_ids; // -1 for those that are missing
    const char *class_name;
    const char *const *names; // of the animations
    int count;
    u16 users; // how many use them; the last one frees them
    unsigned char number; // in the AstClipsTable

    inline AstClips(int number, const char *class_name, const char *const *names, int count);
    inline ~AstClips();
};

enum { MAX_AST_CLIPS = 55, NO_AST_CLIPS = 55 };

struct AstClipsTable {
    AstClips *clips[MAX_AST_CLIPS];

    int RS_getClipId(int number, int animation) const { return clips[number]->clip_ids[animation]; }
};

enum { NO_ANIMATION = 255 };
enum { NO_ANIMATION_GROUP = 255 }; // AstHandler::animation_group
enum { NO_VELOCITY_PARTS = 255 }; // in the first one of AstHandler::velocity_parts: the clips say how the animations move the object
enum { PART_WEIGHT_LISTS = 3 }; // AstHandler::part_weights

// AstHandler::player_kind.
enum {
    AST_BLENDS = 0x1, // its players are of the class AstBlendPlayer
    AST_HAS_OVERLAY = 0x2, // there can be a second animation for some of the parts
    AST_FADES_OVERLAY = 0x4 // the same, and one of those can fade into another
};

// How to start an animation, or to change its speed.
enum {
    ANIMATION_SPEED_AHEAD = 0x1, // the speed is that of the object: the animation has to move it that fast
    ANIMATION_KEEPS_PROGRESS = 0x2, // it does not begin at its start, but as far on as the last one is
    ANIMATION_SPEED_SIDEWAYS = 0x4, // the same as ANIMATION_SPEED_AHEAD, but to the side
    ANIMATION_RESTARTS = 0x8, // also if it plays already
    ANIMATION_AT_ONCE = 0x10 // without a fade
};

// Plays the animations of an AstHandler.
struct AstPlayer {
    AstHandler *handler;
    ANIMhandler *mixer;
    ANIMtrack *track;
    ANIMtrack *overlay; // a second animation for some of the parts, or 0
    int clip_id;
    unsigned char clips; // which AstClips
    unsigned char flags; // PLAYER_BLENDS
    unsigned char has_ended; // the animation has come to its end, also if it has begun again there

    AstPlayer(AstHandler *handler, int clips, const int *model_instance, int animation, int groups, int max_tracks) NAMED(AstPlayer__ctor);
    ~AstPlayer();

    // The model instance that it moves.
    inline AnimState *RS_getAnimState() const;
    inline Vec3 RS_getClipVelocity(); // what RS_astPlayerGetFirstAnimationVelocity returns

    // Starts an animation in a group, and returns its clip's id. result: where its track goes, or 0.
    inline int RS_start(int group, int animation, float speed, float time, ANIMtrack **result);
};

#define BLEND_SPEED 6.0f // AstBlendPlayer::blend, per second

enum { PLAYER_BLENDS = 0x1 }; // it is an AstBlendPlayer

// The same with two more animations that can be blended over the first one, each for its own parts.
struct AstBlendPlayer : AstPlayer {
    ANIMtrack *blend_tracks[2];
    int blend_clip_ids[2];
    float *blend_weights[2]; // for each joint and then each node of the model: 1 if the animation moves it, else 0
    float *other_weights; // what is left for the first animation
    float blend; // 0 to 1
    float blend_target;

    AstBlendPlayer(AstHandler *handler, int clips, const int *model_instance, int animation, int groups, int max_tracks) NAMED(AstBlendPlayer__ctor);
    ~AstBlendPlayer();
};

extern "C" {

extern AstClipsTable loaded_ast_clips;
extern AnimClipBlocks *anim_data_manager;
extern AnimClipBlocks *clip_blocks_for_debugger; // the same one
extern const AstTransition usual_ast_transition; // for animations without one: fades in 0.3 seconds
extern float next_ast_update_time; // update_time of the next new AstHandler: they don't all move on in the same frame

// ANIMtrack
void RS_animTrackSetProgress(ANIMtrack *track, float progress); // goes to another place of the animation
int RS_animTrackTellEnded(ANIMtrack *track); // tells that it has ended
void RS_animTrackTellLooped(ANIMtrack *track); // tells that it begins again
void RS_animTrackFadeTo(ANIMtrack *track, float weight, float time, int type);
void RS_animTrackFade(ANIMtrack *track, float from, float to, float time, int type); // fades its weight
void RS_animTrackSetStopsAtEnd(ANIMtrack *track, bool stops); // whether it stops when it has ended
ANIMtrack *RS_animTrackRestart(ANIMtrack *track, int number, TrackCallback callback, float progress); // starts it again
void RS_animTrackStop(ANIMtrack *track, int release, int notify); // stops it
int RS_animTrackFindClip(ANIMhandler *handler, ANIMtrack *track, int clip_id); // finds its clip and its events; always returns 1
ANIMtrack *RS_animTrackStart(ANIMtrack *track, int group, int slot, int clip_id, int number, float progress, TrackCallback callback); // starts it
int RS_animTrackUpdate(ANIMtrack *track, float seconds); // moves it on; returns 0 if it has ended
void RS_animTrackUpdateVelocity(ANIMtrack *track, float seconds); // works out its velocity
int RS_animMacroReset(ANIMtrack *track); // sets its events back to the first one
int RS_animMacroRun(ANIMtrack *track, ANIMhandler *handler, ANIMtrack *same_track, float frames); // works on its events; returns 0 after the last one
int RS_animMacroJumpIf(ANIMtrack *track, AnimEventState *state); // an event that jumps to another one if the frame is right

// ANIMgroup
void RS_animGroupUpdate(ANIMgroup *group, float seconds); // moves its tracks on
void RS_animGroupUpdateVelocity(ANIMgroup *group); // adds up the velocities of its tracks
// Fades from one of its clips to a track: a new one if slot is -1, else the one in that slot, which begins again. Returns 0 if there is
// no room.
ANIMtrack *RS_animGroupFadeToTrack(ANIMgroup *group, ANIMtrack *track, int old_clip_id, int clip_id, int number, float from, float to, float time,
    float old_time, int slot, TrackCallback callback, float progress);

// ANIMhandler
void RS_animHandlerLimitTracks(ANIMhandler *handler); // stops tracks if too many play
void RS_animHandlerUpdateVelocity(ANIMhandler *handler, float seconds); // adds up the velocities of its groups
void RS_animHandlerUpdate(ANIMhandler *handler, float seconds); // moves everything on
// Fades from what its group plays to another animation.
ANIMtrack *RS_animHandlerFadeTo(ANIMhandler *handler, int group, int old_clip_id, int clip_id, int number, float from, float to, float time, float old_time,
    int reuse, float progress, TrackCallback callback);
void RS_animHandlerFadeGroup(ANIMhandler *handler, int group, float weight, float time); // fades a group
// Stops everything in a group and starts another animation there. Returns its track, or 0 if there is no room.
ANIMtrack *RS_animHandlerPlay(ANIMhandler *handler, int group, int clip_id, int number, float progress, TrackCallback callback);
int RS_animHandlerAllocateTrack(ANIMhandler *handler, int unused); // gives a free track, or -1
void RS_animHandlerFreeTrack(ANIMhandler *handler, ANIMtrack *track); // makes it free again
void RS_animHandlerStopClip(ANIMhandler *handler, int group, int clip_id, float time); // fades an animation out, or stops it at once if the time is 0
float RS_animHandlerGetTrackPartValue(ANIMhandler *handler, int part, int track); // the value of a part on this track
float RS_animHandlerGetPartValue(ANIMhandler *handler, int part); // the value of a part on the first track that is used
void RS_animHandlerSetPartValue(ANIMhandler *handler, int part, float value); // sets it on all tracks
void RS_animHandlerSetPartVector(ANIMhandler *handler, int part, const Vec3 *value); // the same for three numbers
void RS_animHandlerStopAll(ANIMhandler *handler); // stops everything

// Loaded animations. The first four do what those of RS_animDataMgr... with the same name do, for anim_data_manager.
int RS_animDataCreateGroup(const char *class_name, int count);
int RS_animDataFreeGroup(int block);
int RS_animDataEmptyGroup(int block);
int RS_animDataAddClip(int block, const void *file, int size);
int RS_animDataInit(); // makes anim_data_manager and clears loaded_ast_clips; always returns 1
void RS_animDataFree(); // frees both, with all animations
AnimClipBlocks *RS_animDataMgrCreate(); // makes the table of the blocks
void RS_animDataMgrDelete(AnimClipBlocks *blocks); // frees it, but not the blocks
int RS_animDataMgrCreateGroup(AnimClipBlocks *blocks, const char *class_name, int count); // makes a block and gives its number; -1 if there is one with that name
void RS_animDataMgrSplitClipId(AnimClipBlocks *blocks, u32 clip_id, int *block, int *entry); // takes an id apart
int RS_animDataMgrFreeGroup(AnimClipBlocks *blocks, int block); // frees a block if it is empty; returns whether it was
int RS_animDataMgrEmptyGroup(AnimClipBlocks *blocks, int block); // empties a block; returns how many entries it had
int RS_animDataMgrAddClip(AnimClipBlocks *blocks, int block, const void *file, int size); // adds an animation and gives its id
const void *RS_animDataMgrGetFile(AnimClipBlocks *blocks, u32 clip_id); // the file of an animation
void RS_astClipsInit(AstClipsTable *table); // clears it
void RS_astClipsFreeAll(AstClipsTable *table); // frees everything in it
AstClips *RS_astClipsLoad(AstClipsTable *table, int number, const char *class_name, const char *const *names, int count); // loads clips, or adds a user
void RS_astClipsRelease(AstClipsTable *table, int number); // the opposite

void *RS_animationFindFile(const char *name, unsigned int *size); // finds the file of an animation

// Sorts tracks by their share. ranks and order: one of the two in the ranking.
void RS_trackRankingQuickSort(TrackRanking *ranking, TrackRank *ranks, signed char *order, int first, int last);
void RS_trackRankingSort(TrackRanking *ranking); // sorts both

// AstPlayer
void RS_astPlayerPlay(AstPlayer *player, int animation, float speed, int flags, float time); // plays another animation
void RS_astPlayerSetSpeed(AstPlayer *player, float speed, int flags); // sets the speed
void RS_astPlayerUpdate(AstPlayer *player, const int *model_instance, float seconds); // moves it on
Vec3 RS_astPlayerGetAnimationVelocity(AstPlayer *player); // how its clips move the model
Vec3 RS_astPlayerGetPartsVelocity(AstPlayer *player); // the same with the speed
Vec3 RS_astPlayerGetFirstAnimationVelocity(AstPlayer *player); // only the first animation
float RS_astPlayerGetFrame(AstPlayer *player); // where the first animation is
float RS_astPlayerGetLastFrame(AstPlayer *player); // the last frame of its loop
float RS_astPlayerGetProgress(AstPlayer *player); // how much of it is over, from 0 to 1
void RS_astPlayerSetProgress(AstPlayer *player, float progress); // lets it go on from another place, from 0 to 1
void RS_astPlayerRestart(AstPlayer *player); // starts it from the beginning again
float RS_astPlayerGetOverlayProgress(AstPlayer *player); // how much of the second animation is over
float RS_astPlayerGetSpeed(AstPlayer *player); // the speed of the first one; 1: 24 frames per second
int RS_astPlayerTrackCallback(ANIMtrack *track, TrackEvent *event); // the TrackCallback of all its tracks
int RS_astPlayerOnTrackEvent(AstPlayer *player, ANIMtrack *track, TrackEvent *event); // what that does
void RS_astPlayerStartOverlay(AstPlayer *player, int animation, float speed, int weights, float time); // starts another animation on top of the first one
void RS_astPlayerFadeOutOverlay(AstPlayer *player, float time); // fades it out
void RS_astPlayerAllowOverlayFades(AstPlayer *player); // lets one second animation fade into another

// AstBlendPlayer
void RS_astPlayerUpdateBlend(AstBlendPlayer *player, float seconds); // moves the blend towards its target
void RS_astPlayerStartBlend(AstBlendPlayer *player, int first, int second); // blends two animations in
void RS_astPlayerFindMovedParts(AstBlendPlayer *player, ANIMtrack *track, float *weights); // finds out which joints and nodes an animation moves
float RS_astPlayerGetBlend(AstPlayer *player); // how far they are blended in, from 0 to 1; 1 if it is no AstBlendPlayer
void RS_astPlayerStopBlend(AstBlendPlayer *player); // blends them out

// AstHandler. RS_astLoadAnimations, RS_astStartPlaying, RS_astPlay, RS_astSetSpeed, RS_astGetProgress and others are in character.h.
void RS_astFree(AstHandler &handler); // frees everything it has
void RS_astChangeAnimation(AstHandler &handler, unsigned char animation, float speed, int flags, int is_between); // starts an animation the way its transition says
void RS_astOnTrackEvent(AstHandler *handler, unsigned char animation, unsigned char kind); // does nothing

}

inline AstClips::AstClips(int number, const char *class_name, const char *const *names, int count)
    : class_name(class_name), names(names), count(count), users(0), number(number)
{
    block = RS_animDataCreateGroup(class_name, count);
    clip_ids = (int *)RS_memAlloc(this->count * sizeof(int), 0);
    for (int i = 0; i < this->count; i++) {
        unsigned int size;
        void *file = RS_animationFindFile(this->names[i], &size);

        if (file)
            clip_ids[i] = RS_animDataAddClip(block, file, size);
        else
            clip_ids[i] = -1;
    }
}

inline AstClips::~AstClips()
{
    RS_animDataEmptyGroup(block);
    RS_animDataFreeGroup(block);
    RS_memFree(clip_ids);
}

inline int AstPlayer::RS_start(int group, int animation, float speed, float time, ANIMtrack **result)
{
    int clip = loaded_ast_clips.RS_getClipId(clips, animation);
    ANIMtrack *started;

    if (time != 0.0f)
        started = RS_animHandlerFadeTo(mixer, group, 0, clip, animation, 0.0f, 1.0f, time, time, 1, 0.0f, RS_astPlayerTrackCallback);
    else
        started = RS_animHandlerPlay(mixer, group, clip, animation, 0.0f, RS_astPlayerTrackCallback);
    RS_animTrackSetStopsAtEnd(started, true);
    started->speed = speed;
    if (result)
        *result = started;
    return clip;
}

inline AnimState *AstPlayer::RS_getAnimState() const
{
    return &RS_modelInstance(*handler->model_instance)->animation;
}

inline Vec3 AstPlayer::RS_getClipVelocity()
{
    if (track && RS_astPlayerGetProgress(this) <= 1.0f)
        return track->clip_velocity;

    Vec3 none;
    none.u.values[0] = 0.0f;
    none.u.values[1] = 0.0f;
    none.u.values[2] = 0.0f;
    return none;
}

inline AnimClipBlocks::AnimClipBlocks()
{
    RS_memClear(this, sizeof(AnimClipBlocks));
    clip_blocks_for_debugger = this;
}

inline void AstHandler::RS_deletePlayer()
{
    if (player_kind & AST_BLENDS)
        delete (AstBlendPlayer *)ast_player;
    else
        delete ast_player;
}

inline void AstHandler::RS_deleteSecondPlayer()
{
    if (player_kind & AST_BLENDS)
        delete (AstBlendPlayer *)second_player;
    else
        delete second_player;
}

inline int AstHandler::RS_findTransition(int to) const
{
    int i;

    for (i = 0; i < animations->transition_count; i++)
        if (animations->transitions[i].from == current_animation && animations->transitions[i].to == to)
            break;
    return i;
}

inline int ANIMtrack::RS_notify(int kind)
{
    TrackEvent event;

    event.kind = kind;
    event.player = handler->player;
    event.frame = frame;
    event.frames_over = frame - loop_last_frame;
    return callback(this, &event);
}

inline void ANIMgroup::RS_stopTrack(int slot, int notify)
{
    if (tracks[slot]) {
        RS_animTrackStop(tracks[slot], 1, notify);
        tracks[slot] = 0;
        count--;
    }
}

inline void ANIMgroup::RS_stopAll(int notify)
{
    if (count > 0)
        for (int i = 0; i < max_count && count > 0; i++)
            RS_stopTrack(i, notify);
}

inline ANIMtrack *ANIMgroup::RS_start(ANIMtrack *track, int clip_id, int number, TrackCallback callback, float progress)
{
    tracks[0] = RS_animTrackStart(track, index, 0, clip_id, number, progress, callback);
    count++;
    return tracks[0];
}

inline ANIMtrack *ANIMgroup::RS_findTrack(int clip_id, int *slot)
{
    if (count > 0) {
        for (int i = 0; i < max_count; i++) {
            if (tracks[i] && tracks[i]->clip_id == clip_id) {
                if (slot)
                    *slot = i;
                return tracks[i];
            }
        }
    }
    return 0;
}

inline void ANIMgroup::RS_stopClip(int clip_id, float time)
{
    int slot;
    ANIMtrack *track = RS_findTrack(clip_id, &slot);

    if (track) {
        if (time > 0.0f)
            RS_animTrackFadeTo(track, 0.0f, time, CURVE_SQUARE);
        else
            RS_stopTrack(slot, 1);
    }
}

inline void ANIMgroup::RS_stopWeakest()
{
    if (count > 0) {
        float smallest = 1000000.0f;
        int weakest = -1;

        for (int i = 0; i < max_count; i++) {
            if (tracks[i] && tracks[i]->weight.value < smallest) {
                smallest = tracks[i]->weight.value;
                weakest = i;
            }
        }
        if (weakest != -1)
            RS_stopTrack(weakest, 1);
    }
}

inline void TrackRanking::RS_add(ANIMtrack *track)
{
    TrackRank *rank;

    if (RS_curveGetEnd(&track->weight) <= 0.000001f) {
        rank = &fading[fading_count];
        fading_order[fading_count] = fading_count;
        fading_count++;
    } else {
        rank = &playing[playing_count];
        playing_order[playing_count] = playing_count;
        playing_count++;
    }

    const Curve *weight = &track->weight;

    rank->progress = weight->progress;
    rank->index = track->index;
    rank->share = track->share;
    rank->age = track->age;
}

// RS_trackRankingQuickSort, which the game also has inside of RS_trackRankingSort.
inline void TrackRanking::RS_quickSort(TrackRank *ranks, signed char *order, int first, int last)
{
    if (first >= last)
        return;

    RS_swap(order, first, (first + last) >> 1);

    int middle = first;

    for (int i = first + 1; i <= last; i++) {
        if (ranks[order[i]].share < ranks[order[first]].share) {
            middle++;
            RS_swap(order, middle, i);
        }
    }
    RS_swap(order, first, middle);
    RS_trackRankingQuickSort(this, ranks, order, first, middle - 1);
    RS_trackRankingQuickSort(this, ranks, order, middle + 1, last);
}

extern "C" {
extern const AnimationSet darth_vader_animations; // the animations of Darth Vader
extern const char *const darth_vader_animation_names[]; // their names
}

#endif

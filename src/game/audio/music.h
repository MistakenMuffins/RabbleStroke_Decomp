#ifndef MUSIC_H
#define MUSIC_H

// The music of the game: songs of different importance, of which only one is heard.

#include "audio/audio.h"

// SongEffect::slot: where the event plays its song.
enum {
    SONG_SLOT_THEME = 128,
    SONG_SLOT_ZONE = 129,
    SONG_SLOT_ZONE_STOP = 130, // it has no song, but ends that of the slot for the zone
    SONG_SLOT_INTERLUDE = 131,
    SONG_SLOT_CUTSCENE_LOWER = 132,
    SONG_SLOT_CUTSCENE_MIDDLE = 133,
    SONG_SLOT_CUTSCENE_MIDDLE_STOP = 134, // the same for the middle one of the slots for cutscenes
    SONG_SLOT_CUTSCENE_UPPER = 135,
    SONG_SLOT_PAUSE_MENU = 136
};

// What a slot plays, or plays next.
struct MusicSong {
    SND_GROUPID group;
    SND_SONGID song;
    float min_time; // it goes on for so many seconds before another one of the same slot may start
    unsigned char volume;
    unsigned short fade_in; // in milliseconds
};

// The song of MusicSlot::next, if it isn't a song.
#define MUSIC_NO_SONG 0xffff // nothing is to follow
#define MUSIC_STOP 0xfffe // none, but the one that plays has to stop

enum {
    MUSIC_COMMAND_PLAY = 0,
    MUSIC_COMMAND_STOP = 1,
    MUSIC_COMMAND_SUSPEND = 2,
    MUSIC_COMMAND_RESUME = 3
};

// Something that a slot has to do at the next update. Its times are in milliseconds, but for min_time, which is as in MusicSong.
struct MusicCommand {
    int type; // MUSIC_COMMAND_...
    union {
        struct {
            SND_GROUPID group;
            SND_SONGID song;
            unsigned char volume;
            unsigned short fade_out;
            unsigned short fade_in;
            float min_time;
        } play;
        struct {
            unsigned short time;
            int is_at_once; // or else its minimum time goes by first
        } stop;
        unsigned short time;
    };
};

// The slots, by the functions below that use them.
enum {
    MUSIC_SLOT_THEME = 0,
    MUSIC_SLOT_ZONE = 1,
    MUSIC_SLOT_INTERLUDE = 2,
    MUSIC_SLOT_CUTSCENE_LOWER = 3,
    MUSIC_SLOT_CUTSCENE_MIDDLE = 4,
    MUSIC_SLOT_CUTSCENE_UPPER = 5,
    MUSIC_SLOT_PAUSE_MENU = 6
};

enum {
    MUSIC_SLOT_COUNT = 7,
    MUSIC_MAX_COMMANDS = 4
};

struct MusicPlayer;
struct MusicSlot;

extern "C" {

void RS_musicSlotQueueSuspend(MusicSlot *slot, u16 time); // these two add a command that suspends its song, or begins it again
void RS_musicSlotQueueResume(MusicSlot *slot, u16 time);

}

struct MusicSlot {
    SND_SEQID sequence; // SND_ID_ERROR: it has no song
    float time; // since the song has started
    unsigned char is_heard; // it is MusicPlayer::current
    unsigned char is_suspended; // its song has been stopped, and begins again when the slot is heard
    MusicSong song;
    MusicSong next; // after the minimum time of song
    unsigned char index;
    MusicPlayer *player;
    MusicCommand commands[MUSIC_MAX_COMMANDS];
    unsigned char command_count;
    unsigned char is_waiting; // its commands are not carried out now
    unsigned char is_held; // it is silent for three seconds after a streamed song has failed, see RS_musicPlayerUpdate

    void RS_init(MusicPlayer *owner, u8 number);
    // Begins its song again, if the slot is heard.
    void RS_restart(u16 fade_in);
    void RS_setHeard(u16 fade_in); // it is heard from now on
    int RS_plays(SND_SEQID song) const
    {
        return sequence == song;
    }

    int RS_isAudible(); // whether MusyX plays its song
    void RS_addTime(float seconds) { time += seconds; }
    int RS_isMinTimeOver() const { return time >= song.min_time; }
    void RS_stop(u16 time, int is_at_once);
    void RS_suspend(u16 time); // stops its song, until RS_restart
};

// The slots with a higher number are more important. A slot that isn't heard keeps its song, but MusyX doesn't play it.
struct MusicPlayer {
    MusicSlot slots[MUSIC_SLOT_COUNT];
    unsigned char current; // the one that is heard
    unsigned char lowest; // those below it are never heard
    unsigned char is_slot_0_kept; // these four: the next RS_musicStopAll doesn't stop that slot
    unsigned char is_slot_1_kept;
    unsigned char is_slot_2_kept;
    unsigned char is_slot_6_kept;
    float hold_time; // until the slots go on
    SND_SEQID failed_song; // a streamed song that has failed since the last update; SND_ID_ERROR: none
    unsigned char is_holding; // they are silent

    void RS_change(unsigned char slot, u16 fade_out, u16 fade_in); // another slot is heard
    u8 RS_findNext(unsigned char slot) const;
    void RS_setLowest(u8 lowest);
    void RS_init();
    void RS_stopAll();
    void RS_play(int slot, SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_out, u16 fade_in, float min_time);
    void RS_stop(int slot, u16 time, int is_at_once);

    void RS_suspend(int slot, u16 time)
    {
        RS_musicSlotQueueSuspend(&slots[slot], time);
    }

    void RS_resume(int slot, u16 time)
    {
        RS_musicSlotQueueResume(&slots[slot], time);
    }

    int RS_getSong(int slot, SND_GROUPID *group, SND_SONGID *song) const;
};

extern "C" {

extern MusicPlayer music_player;

void RS_musicSlotPlay(MusicSlot *slot, SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_out, u16 fade_in, float min_time); // plays a song, or keeps it for later
void RS_musicSlotRunCommands(MusicSlot *slot); // carries out its commands
void RS_musicSlotSetHeld(MusicSlot *slot, int is_held); // makes it silent, or lets it go on
void RS_musicSlotReset(MusicSlot *slot); // stops it at once
void RS_musicSlotUpdate(MusicSlot *slot, float seconds); // the next song, if the time has come
void RS_musicPlayerUpdate(MusicPlayer *player, float seconds); // once in a frame
void RS_musicPlayerSetLowestSlot(MusicPlayer *player, u8 lowest); // from which slot on they are heard
void RS_musicInit();
int RS_musicPlayerFindNextSlot(const MusicPlayer *player, u8 slot); // the slot below this one that is heard next
void RS_musicSlotMute(MusicSlot *slot, u16 time); // it isn't heard any more
void RS_musicSlotUnmute(MusicSlot *slot, u16 time); // it is heard now
void RS_musicSlotSuspend(MusicSlot *slot, u16 time); // suspends its song
void RS_musicSlotRestart(MusicSlot *slot, u16 time); // begins its song again
int RS_musicSlotGetSong(const MusicSlot *slot, SND_GROUPID *group, SND_SONGID *song); // the song that will play after its commands; returns 0 if there is none
void RS_musicSlotQueuePlay(MusicSlot *slot, SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_out, u16 fade_in, float min_time); // these two add a command
void RS_musicSlotQueueStop(MusicSlot *slot, u16 time, int is_at_once);
int RS_musicSlotIsAudible(const MusicSlot *slot); // whether its song is heard
int RS_musicSlotIsSuspended(const MusicSlot *slot); // whether it has a song that is suspended
void RS_musicUpdate(float seconds);
void RS_musicOnSongFailed(SND_SEQID sequence); // a streamed song has failed: the music is silent for three seconds, then it begins again

// These start or stop the songs of a slot. While a movie of the title screen plays, they do nothing.
void RS_musicThemePlay(const SongEffect *song, u16 time); // slot 0
void RS_musicZonePlaySong(SND_GROUPID group, SND_SONGID song, u8 volume, u16 time, float min_time); // slot 1, unless it plays already
void RS_musicInterludePlay(const SongEffect *song); // slot 2
void RS_musicPauseMenuPlay(const SongEffect *song, u16 fade_out); // slot 6
void RS_musicPauseMenuStop(u16 time); // slot 6
void RS_musicCutsceneLowerPlay(const SongEffect *song, u16 time); // slot 3
void RS_musicCutsceneMiddlePlay(const SongEffect *song, u16 time, float min_time); // slot 4, unless it plays already
void RS_musicCutsceneUpperPlay(const SongEffect *song); // slot 5
void RS_musicCutsceneLowerStop(u16 time); // slot 3
void RS_musicCutsceneMiddleStop(u16 time); // slot 4
void RS_musicCutscenesStop(); // slots 3 to 5
void RS_musicZonePlayEventSong(const SongEffect *song, float seconds, float min_time); // slot 1
void RS_musicZoneStopByEvent(float seconds); // slot 1

}

inline void MusicSlot::RS_restart(u16 fade_in)
{
    if (sequence != SND_ID_ERROR && is_heard) {
        SND_PLAYPARA settings;

        sndSeqStop(sequence);
        settings.flags = SND_PLAYPARA_VOLUME;
        settings.volume.target = song.volume;
        settings.volume.time = fade_in;
        settings.numFaded = 0;
        sequence = RS_songStart(song.group, song.song, &settings);
        is_suspended = 0;
    }
}

inline void MusicSlot::RS_init(MusicPlayer *owner, u8 number)
{
    index = number;
    player = owner;
    sequence = SND_ID_ERROR;
    next.song = MUSIC_NO_SONG;
    is_suspended = 0;
    is_heard = 0;
    command_count = 0;
    is_waiting = 0;
    is_held = 0;
}

inline void MusicSlot::RS_setHeard(u16 fade_in)
{
    if (!is_heard) {
        is_heard = 1;
        RS_musicSlotRestart(this, fade_in);
    }
}

// Whether MusyX has its song, and it isn't suspended.
inline int MusicSlot::RS_isAudible()
{
    return sndSeqGetValid(sequence) && !is_suspended;
}

// The highest slot below this one that has a suspended song, or else the lowest one.
// BUG: if a slot that isn't heard had no song, the one that RS_musicSlotPlay prepares there isn't marked as suspended, so that slot is passed over.
inline u8 MusicPlayer::RS_findNext(unsigned char slot) const
{
    unsigned char next = lowest;

    for (; slot != lowest; slot--) {
        if (RS_musicSlotIsSuspended(&slots[slot - 1])) {
            next = slot - 1;
            break;
        }
    }
    return next;
}

inline void MusicPlayer::RS_change(unsigned char slot, u16 fade_out, u16 fade_in)
{
    if (current != slot) {
        RS_musicSlotMute(&slots[current], fade_out);
        RS_musicSlotUnmute(&slots[slot], fade_in);
        current = slot;
    }
}

// Stops the song. The next slot that has one is heard then. Unless is_at_once is set, a song that has not had its minimum time yet goes on until then.
inline void MusicSlot::RS_stop(u16 time, int is_at_once)
{
    if (sequence == SND_ID_ERROR)
        return;
    if (!is_at_once && this->time < song.min_time) {
        next.fade_in = time;
        next.song = MUSIC_STOP;
    } else if (is_heard) {
        sndSeqVolume(0, time, sequence, SND_SEQVOL_STOP);
        sequence = SND_ID_ERROR;
        is_suspended = 0;
        player->RS_change(RS_musicPlayerFindNextSlot(player, index), time, 500);
    } else {
        sndSeqStop(sequence);
        sequence = SND_ID_ERROR;
        is_suspended = 0;
    }
}

inline void MusicSlot::RS_suspend(u16 time)
{
    if (sequence != SND_ID_ERROR && !is_suspended) {
        if (is_heard && time)
            sndSeqVolume(0, time, sequence, SND_SEQVOL_STOP);
        else
            sndSeqStop(sequence);
        is_suspended = 1;
    }
}

inline void MusicPlayer::RS_init()
{
    for (u8 i = 0; i < MUSIC_SLOT_COUNT; i++)
        slots[i].RS_init(this, i);
    hold_time = 0.0f;
    failed_song = SND_ID_ERROR;
    is_slot_0_kept = 0;
    is_slot_1_kept = 0;
    is_slot_2_kept = 0;
    is_slot_6_kept = 0;
    is_holding = 0;
    current = 0;
    lowest = 0;
    slots[0].RS_setHeard(0);
}

// Stops all slots at once, but for those that are kept. They are kept only once.
inline void MusicPlayer::RS_stopAll()
{
    if (!only_music_heard) {
        for (u8 i = 0; i < MUSIC_SLOT_COUNT; i++) {
            if (is_slot_1_kept && i == MUSIC_SLOT_ZONE)
                continue;
            if (is_slot_2_kept && i == MUSIC_SLOT_INTERLUDE)
                continue;
            if (is_slot_0_kept && i == MUSIC_SLOT_THEME)
                continue;
            if (is_slot_6_kept && i == MUSIC_SLOT_PAUSE_MENU)
                continue;
            RS_musicSlotReset(&slots[i]);
        }
    }
    is_slot_1_kept = 0;
    is_slot_2_kept = 0;
    is_slot_0_kept = 0;
    is_slot_6_kept = 0;
    hold_time = 0.0f;
    failed_song = SND_ID_ERROR;
}

// From which slot on they are heard. If the current one plays nothing, one of those that are allowed again may be next.
// BUG: RS_findNext looks below the slot that it gets, so the one right below the current one is passed over, unless it is the lowest.
inline void MusicPlayer::RS_setLowest(u8 lowest)
{
    u8 old = this->lowest;

    if (old != lowest) {
        this->lowest = lowest;
        if (lowest > current)
            RS_change(lowest, 300, 0);
        else if (old > lowest && !RS_musicSlotIsAudible(&slots[current]))
            RS_change(RS_findNext(current - 1), 0, 0);
    }
}

// Tells a slot to play or to stop a song, unless a movie of the title screen plays.
inline void MusicPlayer::RS_play(int slot, SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_out, u16 fade_in, float min_time)
{
    if (!only_music_heard)
        RS_musicSlotQueuePlay(&slots[slot], group, song, volume, fade_out, fade_in, min_time);
}

inline void MusicPlayer::RS_stop(int slot, u16 time, int is_at_once)
{
    if (!only_music_heard)
        RS_musicSlotQueueStop(&slots[slot], time, is_at_once);
}

// The song that a slot will play after its commands. Returns 0 if there is none.
inline int MusicPlayer::RS_getSong(int slot, SND_GROUPID *group, SND_SONGID *song) const
{
    return RS_musicSlotGetSong(&slots[slot], group, song);
}

// Plays a song in slot 1, unless it plays there already. time 0: the old song still fades out.
inline void RS_musicPlayMain(SND_GROUPID group, SND_SONGID song, u8 volume, u16 time, float min_time)
{
    SND_GROUPID old_group;
    SND_SONGID old_song;

    has_song_started = 1;
    if (music_player.RS_getSong(MUSIC_SLOT_ZONE, &old_group, &old_song) && old_song == song && old_group == group)
        return;
    music_player.RS_play(MUSIC_SLOT_ZONE, group, song, volume, time ? time : 300, time, min_time);
}

#endif

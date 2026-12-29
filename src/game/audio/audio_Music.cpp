#include "audio/audio.h"
#include "audio/events.h"
#include "audio/music.h"
#include "main/message_box.h"

// Starts a song that gets as loud as volume within fade_in milliseconds.
inline SND_SEQID RS_songStartFaded(SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_in)
{
    SND_PLAYPARA settings;

    settings.flags = SND_PLAYPARA_VOLUME;
    settings.volume.target = volume;
    settings.volume.time = fade_in;
    settings.numFaded = 0;
    return RS_songStart(group, song, &settings);
}

// Starts a song that waits at its beginning.
inline SND_SEQID RS_songStartPaused(SND_GROUPID group, SND_SONGID song, u8 volume)
{
    SND_PLAYPARA settings;

    settings.flags = SND_PLAYPARA_VOLUME | SND_PLAYPARA_PAUSE;
    settings.volume.time = 0;
    settings.volume.target = volume;
    settings.numFaded = 0;
    return RS_songStart(group, song, &settings);
}

extern "C" {

// A slot gets a song. If the one that plays has not had its minimum time yet, the new one is kept for later. A slot below the one that is heard
// prepares its song, but MusyX holds it. Else it starts at once, and the slot is the one that is heard.
void RS_musicSlotPlay(MusicSlot *slot, SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_out, u16 fade_in, float min_time)
{
    if (slot->sequence != SND_ID_ERROR && slot->time < slot->song.min_time) {
        slot->next.group = group;
        slot->next.song = song;
        slot->next.volume = volume;
        slot->next.fade_in = fade_in;
        slot->next.min_time = min_time;
        return;
    }

    if (slot->is_heard) {
        // Starts the song and fades the old one out. If that fails, the next slot is heard.
    play_now:
        if (slot->sequence != SND_ID_ERROR) {
            if (!slot->is_suspended) {
                int were_enabled = OSDisableInterrupts();
                int is_playing = sndSeqGetValid(slot->sequence);

                if (is_playing)
                    RS_songCrossFade(&slot->sequence, slot->sequence, fade_out, fade_in, volume, group, song);
                if (slot->sequence == SND_ID_ERROR) {
                    slot->player->RS_change(RS_musicPlayerFindNextSlot(slot->player, slot->index), fade_out, fade_in);
                    OSRestoreInterrupts(were_enabled);
                    return;
                }
                OSRestoreInterrupts(were_enabled);
                if (is_playing)
                    goto started;
            }
            if (slot->sequence != SND_ID_ERROR)
                sndSeqStop(slot->sequence);
        }
        slot->sequence = RS_songStartFaded(group, song, volume, fade_in);
    } else if (slot->player->current > slot->index) {
        if (slot->sequence != SND_ID_ERROR)
            sndSeqStop(slot->sequence);
        slot->sequence = RS_songStartPaused(group, song, volume);
    } else {
        slot->player->RS_change(slot->index, fade_out, fade_in);
        goto play_now;
    }

started:
    slot->song.group = group;
    slot->song.song = song;
    slot->song.volume = volume;
    slot->song.min_time = min_time;
    slot->song.fade_in = fade_in;
    slot->next.song = MUSIC_NO_SONG;
    slot->time = 0.0f;
}

// Carries out the commands of a slot, unless it has to wait.
void RS_musicSlotRunCommands(MusicSlot *slot)
{
    if (slot->is_waiting)
        return;

    for (u8 i = 0; i < slot->command_count; i++) {
        MusicCommand *command = &slot->commands[i];

        switch (command->type) {
        case MUSIC_COMMAND_PLAY:
            RS_musicSlotPlay(slot, command->play.group, command->play.song, command->play.volume, command->play.fade_out, command->play.fade_in,
                        command->play.min_time);
            break;
        case MUSIC_COMMAND_STOP:
            slot->RS_stop(command->stop.time, command->stop.is_at_once);
            break;
        case MUSIC_COMMAND_SUSPEND:
            slot->RS_suspend(command->time);
            break;
        case MUSIC_COMMAND_RESUME:
            slot->RS_restart(command->time);
            break;
        }
    }
    slot->command_count = 0;
}

// Stops the song of a slot at once and forgets its commands.
void RS_musicSlotReset(MusicSlot *slot)
{
    slot->command_count = 0;
    slot->is_waiting = 0;
    slot->is_held = 0;
    slot->RS_stop(0, 1);
}

// Looks whether the song of a slot has ended, or whether its minimum time is over and the next one may start.
void RS_musicSlotUpdate(MusicSlot *slot, float seconds)
{
    if (slot->sequence == SND_ID_ERROR)
        return;

    if (!slot->is_suspended && !sndSeqGetValid(slot->sequence)) {
        slot->sequence = SND_ID_ERROR;
        slot->is_suspended = 0;
        if (slot->is_heard) {
            if (slot->next.song != MUSIC_NO_SONG) {
                if (slot->next.song != MUSIC_STOP)
                    RS_musicSlotPlay(slot, slot->next.group, slot->next.song, slot->next.volume, 0, slot->next.fade_in, 0.0f);
                else
                    slot->next.song = MUSIC_NO_SONG;
            } else {
                slot->player->RS_change(RS_musicPlayerFindNextSlot(slot->player, slot->index), 0, 1);
            }
        }
    } else {
        float time = slot->time;

        if (time >= slot->song.min_time && slot->next.song != MUSIC_NO_SONG) {
            if (slot->next.song != MUSIC_STOP) {
                RS_musicSlotPlay(slot, slot->next.group, slot->next.song, slot->next.volume, slot->next.fade_in, slot->next.fade_in, 0.0f);
            } else {
                slot->RS_stop(slot->next.fade_in, 1);
                slot->next.song = MUSIC_NO_SONG;
            }
        } else {
            slot->time = time + seconds;
        }
    }
}

// Updates the music once in a frame. If a streamed song has failed (RS_musicOnSongFailed), its slot is silent for three seconds, then its song begins
// again.
void RS_musicPlayerUpdate(MusicPlayer *player, float seconds)
{
    if (player->failed_song != SND_ID_ERROR) {
        if (!player->is_holding) {
            for (u8 i = 0; i < MUSIC_SLOT_COUNT; i++) {
                if (player->slots[i].RS_plays(player->failed_song)) {
                    if (player->slots[i].RS_isAudible()) {
                        player->hold_time = 0.0f;
                        // BUG: this makes slot i silent again and again. It was meant for slot j, all slots up to that one.
                        for (u8 j = 0; j <= i; j++)
                            RS_musicSlotSetHeld(&player->slots[i], 1);
                    }
                    break;
                }
            }
            player->is_holding = 1;
        }
        player->hold_time = 3.0f;
        player->failed_song = SND_ID_ERROR;
    } else if (player->is_holding) {
        player->hold_time -= seconds;
        if (player->hold_time <= 0.0f) {
            player->is_holding = 0;
            player->hold_time = 3.0f;
            for (signed char slot = MUSIC_SLOT_COUNT - 1; slot >= 0; slot--)
                RS_musicSlotSetHeld(&player->slots[slot], 0);
        }
    }

    signed char i;

    for (i = MUSIC_SLOT_COUNT - 1; i >= 0; i--)
        RS_musicSlotRunCommands(&player->slots[i]);
    for (i = 0; i < MUSIC_SLOT_COUNT; i++)
        RS_musicSlotUpdate(&player->slots[i], seconds);
}

// Makes a slot silent, or lets its song begin again. Its commands wait in between.
void RS_musicSlotSetHeld(MusicSlot *slot, int is_held)
{
    if (is_held) {
        if (!slot->is_held) {
            slot->is_held = 1;
            slot->is_waiting = 1;
            if (slot->sequence != SND_ID_ERROR && !slot->is_suspended) {
                sndSeqStop(slot->sequence);
                slot->is_suspended = 1;
            }
        }
    } else if (slot->is_held) {
        slot->is_held = 0;
        slot->RS_restart(0);
        slot->is_waiting = 0;
    }
}

// Sets the lowest slot that may be heard. If the current one lies below that, the lowest one is heard from now on. If more slots than before are
// allowed and the current one is silent, one below it is heard. The game only calls it with 0, which changes nothing.
void RS_musicPlayerSetLowestSlot(MusicPlayer *player, u8 lowest)
{
    player->RS_setLowest(lowest);
}

// Sets the music player up: no slot has a song, and the first one is heard.
void RS_musicInit()
{
    music_player.RS_init();
}

// Stops the music at once, except in the slots that are to be kept this time.
void RS_musicStopAll()
{
    music_player.RS_stopAll();
    RS_musicPlayerSetLowestSlot(&music_player, 0);
}

// The slot that is heard next when this one is over: the highest one below it that has a suspended song, or else the lowest one.
int RS_musicPlayerFindNextSlot(const MusicPlayer *player, u8 slot)
{
    return player->RS_findNext(slot);
}

// A slot is not heard any more: its song fades out and is suspended.
void RS_musicSlotMute(MusicSlot *slot, u16 time)
{
    if (slot->is_heard) {
        RS_musicSlotSuspend(slot, time);
        slot->is_heard = 0;
    }
}

// A slot is heard from now on: its song begins again.
void RS_musicSlotUnmute(MusicSlot *slot, u16 time)
{
    slot->RS_setHeard(time);
}

// Suspends the song of a slot. It fades out if it is heard.
void RS_musicSlotSuspend(MusicSlot *slot, u16 time)
{
    if (slot->sequence != SND_ID_ERROR && !slot->is_suspended) {
        if (slot->is_heard && time)
            sndSeqVolume(0, time, slot->sequence, SND_SEQVOL_STOP);
        else
            sndSeqStop(slot->sequence);
        slot->is_suspended = 1;
    }
}

// Begins the song of a slot again, if the slot is heard.
void RS_musicSlotRestart(MusicSlot *slot, u16 time)
{
    slot->RS_restart(time);
}

// Finds out which song a slot will play when its commands have been carried out. Returns 0 if there will be none.
int RS_musicSlotGetSong(const MusicSlot *slot, SND_GROUPID *group, SND_SONGID *song)
{
    int is_stopped = 0;
    int play = -1; // the last command that starts a song

    for (int i = 0; i < slot->command_count; i++) {
        switch (slot->commands[i].type) {
        case MUSIC_COMMAND_PLAY:
            play = i;
            is_stopped = 0;
            break;
        case MUSIC_COMMAND_STOP:
            play = -1;
            is_stopped = 1;
            break;
        }
    }
    if (play != -1 && (slot->sequence == SND_ID_ERROR || slot->time >= slot->song.min_time)) {
        *group = slot->commands[play].play.group;
        *song = slot->commands[play].play.song;
        return 1;
    }
    if (is_stopped || slot->sequence == SND_ID_ERROR)
        return 0;
    *group = slot->song.group;
    *song = slot->song.song;
    return 1;
}

// Tells a slot to play a song. The command is lost if four wait already.
void RS_musicSlotQueuePlay(MusicSlot *slot, SND_GROUPID group, SND_SONGID song, u8 volume, u16 fade_out, u16 fade_in, float min_time)
{
    if (slot->command_count < MUSIC_MAX_COMMANDS) {
        MusicCommand *command = &slot->commands[slot->command_count++];

        command->type = MUSIC_COMMAND_PLAY;
        command->play.group = group;
        command->play.song = song;
        command->play.volume = volume;
        command->play.fade_out = fade_out;
        command->play.fade_in = fade_in;
        command->play.min_time = min_time;
    }
}

// Tells a slot to stop its song. The command is lost if four wait already.
void RS_musicSlotQueueStop(MusicSlot *slot, u16 time, int is_at_once)
{
    if (slot->command_count < MUSIC_MAX_COMMANDS) {
        MusicCommand *command = &slot->commands[slot->command_count++];

        command->type = MUSIC_COMMAND_STOP;
        command->stop.time = time;
        command->stop.is_at_once = is_at_once;
    }
}

// Tells a slot to suspend its song. The command is lost if four wait already.
void RS_musicSlotQueueSuspend(MusicSlot *slot, u16 time)
{
    if (slot->command_count < MUSIC_MAX_COMMANDS) {
        MusicCommand *command = &slot->commands[slot->command_count++];

        command->type = MUSIC_COMMAND_SUSPEND;
        command->time = time;
    }
}

// Tells a slot to resume its song. The command is lost if four wait already.
void RS_musicSlotQueueResume(MusicSlot *slot, u16 time)
{
    if (slot->command_count < MUSIC_MAX_COMMANDS) {
        MusicCommand *command = &slot->commands[slot->command_count++];

        command->type = MUSIC_COMMAND_RESUME;
        command->time = time;
    }
}

// Whether the song of a slot is heard: it hasn't ended and is not suspended.
int RS_musicSlotIsAudible(const MusicSlot *slot)
{
    return sndSeqGetValid(slot->sequence) && !slot->is_suspended;
}

// Whether a slot has a song that is suspended.
int RS_musicSlotIsSuspended(const MusicSlot *slot)
{
    return slot->sequence != SND_ID_ERROR && slot->is_suspended;
}

// A song that is streamed from the disc has failed, for example because the disc was too slow or can't be read, or because no stream was free. The next
// update looks for its slot, see RS_musicPlayerUpdate.
void RS_musicOnSongFailed(SND_SEQID sequence)
{
    music_player.failed_song = sequence;
}

// The disc can't be read: if the music is silent since a song has failed, it stays so for three more seconds.
void RS_musicOnDiscError()
{
    if (music_player.is_holding)
        music_player.hold_time = 3.0f;
}

// UNUSED: does nothing.
void RS_musicOnDiscErrorOver()
{
}

// The game is paused: the music of the two lowest slots is suspended and that of slot 2 is stopped. Afterwards the two begin again.
void RS_musicSetPaused(int is_paused)
{
    if (is_paused) {
        music_player.RS_suspend(MUSIC_SLOT_THEME, 500);
        music_player.RS_suspend(MUSIC_SLOT_ZONE, 500);
        music_player.RS_stop(MUSIC_SLOT_INTERLUDE, 500, 1);
    } else {
        music_player.RS_resume(MUSIC_SLOT_ZONE, 500);
        music_player.RS_resume(MUSIC_SLOT_THEME, 500);
    }
}

// The next time that all music is stopped, slot 1 is left alone.
void RS_musicKeepZone()
{
    music_player.is_slot_1_kept = 1;
}

// The next time that all music is stopped, the highest slot is left alone.
void RS_musicKeepPauseMenu()
{
    music_player.is_slot_6_kept = 1;
}

// Updates the music once in a frame.
void RS_musicUpdate(float seconds)
{
    RS_musicPlayerUpdate(&music_player, seconds);
}

// Plays a song in the lowest slot, that of the level's own music.
void RS_musicThemePlay(const SongEffect *song, u16 time)
{
    music_player.RS_play(MUSIC_SLOT_THEME, song->group, song->song, song->volume, time, time, 0.0f);
}

// Plays a song in slot 1, unless it plays there already. A time of 0 is only for the new song: the old one fades out within 0.3 seconds.
void RS_musicZonePlaySong(SND_GROUPID group, SND_SONGID song, u8 volume, u16 time, float min_time)
{
    RS_musicPlayMain(group, song, volume, time, min_time);
}

// Plays a song in slot 2, above the music of the level.
void RS_musicInterludePlay(const SongEffect *song)
{
    music_player.RS_play(MUSIC_SLOT_INTERLUDE, song->group, song->song, song->volume, 500, 0, 0.0f);
}

// Plays a song in the highest slot, so that it is the only one that is heard.
void RS_musicPauseMenuPlay(const SongEffect *song, u16 fade_out)
{
    music_player.RS_play(MUSIC_SLOT_PAUSE_MENU, song->group, song->song, song->volume, fade_out, 0, 0.0f);
}

// Stops the song of the lowest slot.
void RS_musicThemeStop(u16 time)
{
    music_player.RS_stop(MUSIC_SLOT_THEME, time, 1);
}

// Stops the song of slot 1, as soon as its minimum time is over.
void RS_musicZoneStop(u16 time)
{
    music_player.RS_stop(MUSIC_SLOT_ZONE, time, 0);
}

// Stops the song of slot 2 without fading it out.
void RS_musicInterludeStop()
{
    music_player.RS_stop(MUSIC_SLOT_INTERLUDE, 0, 1);
}

// Stops the song of the highest slot.
void RS_musicPauseMenuStop(u16 time)
{
    music_player.RS_stop(MUSIC_SLOT_PAUSE_MENU, time, 1);
}

// Plays a song in slot 3.
void RS_musicCutsceneLowerPlay(const SongEffect *song, u16 time)
{
    music_player.RS_play(MUSIC_SLOT_CUTSCENE_LOWER, song->group, song->song, song->volume, time, time, 0.0f);
}

// Plays a song in slot 4, unless it plays there already.
void RS_musicCutsceneMiddlePlay(const SongEffect *song, u16 time, float min_time)
{
    SND_GROUPID old_group;
    SND_SONGID old_song;

    if (music_player.RS_getSong(MUSIC_SLOT_CUTSCENE_MIDDLE, &old_group, &old_song) && old_song == song->song && old_group == song->group)
        return;
    music_player.RS_play(MUSIC_SLOT_CUTSCENE_MIDDLE, song->group, song->song, song->volume, time, time, min_time);
}

// Plays a song in slot 5.
void RS_musicCutsceneUpperPlay(const SongEffect *song)
{
    music_player.RS_play(MUSIC_SLOT_CUTSCENE_UPPER, song->group, song->song, song->volume, 500, 0, 0.0f);
}

// Stops the song of slot 3.
void RS_musicCutsceneLowerStop(u16 time)
{
    music_player.RS_stop(MUSIC_SLOT_CUTSCENE_LOWER, time, 1);
}

// Stops the song of slot 4, as soon as its minimum time is over.
void RS_musicCutsceneMiddleStop(u16 time)
{
    music_player.RS_stop(MUSIC_SLOT_CUTSCENE_MIDDLE, time, 0);
}

// Stops the songs of the slots 3 to 5.
void RS_musicCutscenesStop()
{
    music_player.RS_stop(MUSIC_SLOT_CUTSCENE_LOWER, 0, 1);
    music_player.RS_stop(MUSIC_SLOT_CUTSCENE_MIDDLE, 0, 0);
    music_player.RS_stop(MUSIC_SLOT_CUTSCENE_UPPER, 0, 1);
}

// Finds a song by its name and gives the two numbers that MusyX knows it by. Returns whether there is one.
int RS_audioFindSong(const char *name, SND_GROUPID *group, SND_SONGID *song)
{
    return RS_audioSdmFindSong(&audio_sdm, name, group, song);
}

// Plays the song of an event in slot 1, unless it plays there already.
void RS_musicZonePlayEventSong(const SongEffect *song, float seconds, float min_time)
{
    RS_musicPlayMain(song->group, song->song, song->volume, (u16)(seconds * 1000.0f), min_time);
}

// Stops the song of slot 1, as soon as its minimum time is over.
void RS_musicZoneStopByEvent(float seconds)
{
    music_player.RS_stop(MUSIC_SLOT_ZONE, (u16)(seconds * 1000.0f), 0);
}

}

// The class OBJservices.

class type_info;
#pragma implementation "OBJservices"

#include "audio/audio.h"
#include "hud/pause.h"
#include "objects/object.h"

// Starts a song that is loaded. Without settings it plays at full volume. Returns SND_ID_ERROR if it isn't loaded.
SND_SEQID RS_songStart(SND_GROUPID group, SND_SONGID song, SND_PLAYPARA *settings)
{
    SND_PLAYPARA full_volume;
    void *data = RS_audioSongDataGetSong(&audio_song_data, group, song);

    if (data) {
        if (!settings) {
            settings = &full_volume;
            settings->flags = SND_PLAYPARA_VOLUME;
            settings->volume.time = 0;
            settings->volume.target = SND_VOLUME_MAX;
            settings->numFaded = 0;
        }
        return sndSeqPlayEx(group, song, data, settings, 0);
    }
    return SND_ID_ERROR;
}

// Fades from one song to another. If the new one isn't loaded, the old one only fades out and *new_song is SND_ID_ERROR.
void RS_songCrossFade(SND_SEQID *new_song, SND_SEQID old_song, u16 old_time, u16 new_time, u8 volume, SND_GROUPID group, SND_SONGID song)
{
    SND_CROSSFADE fade;

    fade.arr2 = RS_audioSongDataGetSong(&audio_song_data, group, song);
    if (fade.arr2) {
        fade.seqId1 = old_song;
        fade.time1 = old_time;
        fade.time2 = new_time;
        fade.vol2 = volume;
        fade.gid2 = group;
        fade.sid2 = song;
        fade.studio2 = 0;
        fade.flags = 0;
        sndSeqCrossFade(&fade, new_song);
    } else {
        sndSeqVolume(0, old_time, old_song, SND_SEQVOL_STOP);
        *new_song = SND_ID_ERROR;
    }
}

// The player has changed the volume of the music in the sound settings. Does nothing, unlike the next two.
void RS_audioTestMusicVolume(int)
{
}

// The player has changed the volume of the effects in the sound settings: plays a sound with it, so that he hears what he has chosen.
void RS_audioTestEffectVolume(int is_heard)
{
    u16 sound = RS_audioGetEventSound("frontend_testtone_sfx");

    if (sound != SOUND_NO_ID && is_heard)
        effect_volume_test_voice = sndFXStartEx(sound, (u8)(sound_volumes.effects.setting.value * SND_VOLUME_MAX), SND_PAN_CENTER, 0);
}

// The same for the volume of the speech.
void RS_audioTestSpeechVolume(int is_heard)
{
    u16 sound = RS_audioGetEventSound("frontend_testtone_voice");

    if (sound != SOUND_NO_ID && is_heard)
        speech_volume_test_voice = sndFXStartEx(sound, (u8)(sound_volumes.speech.setting.value * SND_VOLUME_MAX), SND_PAN_CENTER, 0);
}

// The camera jumps, for example in a cutscene: its way in the next frame is not a movement.
void RS_audioOnCameraCut(int viewport)
{
    RS_signalListenerJump(viewport);
}

// While one of the demo movies plays, which the menu starts by itself, only the music is heard, and nobody can change volumes or music.
void RS_audioSetOnlyMusic(int is_only_music)
{
    if (!only_music_heard) {
        if (is_only_music) {
            RS_soundVolumesFade(&sound_volumes, 1.0f, 0.0f, 0.0f, 0.0f);
            only_music_heard = 1;
        }
    } else if (!is_only_music) {
        only_music_heard = 0;
        RS_soundVolumesFade(&sound_volumes, 1.0f, 1.0f, 1.0f, 0.0f);
    }
}

// Objects have no answer for the sounds unless their class says otherwise.
int AUD::OBJservices::RS_answerSoundQuestion(int, ServiceAnswer *)
{
    return 0;
}

// Does nothing: only some classes have sounds for their feet.
void AUD::OBJservices::RS_playFootSound(int, int, int)
{
}

// Does nothing: only some classes have a sound that can be turned on and off.
void AUD::OBJservices::RS_setSoundOn(int)
{
}

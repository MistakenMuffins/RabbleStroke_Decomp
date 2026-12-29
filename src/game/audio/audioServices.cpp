#include "audio/audio.h"
#include "main/message_box.h"

// Sets all volumes to their first values, before the player's settings are known.
void RS_soundVolumesInit(SoundVolumes *volumes)
{
    volumes->music.level.RS_fadeTo(1.0f, 0.0f);
    volumes->music.during_speech.RS_fadeTo(1.0f, 0.0f);
    volumes->music.setting.RS_fadeTo(115.0f / SND_VOLUME_MAX, 0.0f);
    volumes->effects.level.RS_fadeTo(1.0f, 0.0f);
    volumes->effects.during_speech.RS_fadeTo(1.0f, 0.0f);
    volumes->effects.setting.RS_fadeTo(103.0f / SND_VOLUME_MAX, 0.0f);
    volumes->speech.level.RS_fadeTo(1.0f, 0.0f);
    volumes->speech.during_speech.RS_fadeTo(1.0f, 0.0f);
    volumes->speech.setting.RS_fadeTo(100.0f / SND_VOLUME_MAX, 0.0f);
    RS_soundVolumesUpdate(volumes, 0.0f);
}

// Moves all volumes on and tells MusyX how loud music and effects are now. Both get quieter while somebody speaks, more so the louder speech is.
void RS_soundVolumesUpdate(SoundVolumes *volumes, float seconds)
{
    volumes->music.level.RS_update(seconds);
    volumes->music.during_speech.RS_update(seconds);
    volumes->music.setting.RS_update(seconds);
    volumes->effects.level.RS_update(seconds);
    volumes->effects.during_speech.RS_update(seconds);
    volumes->effects.setting.RS_update(seconds);
    volumes->speech.level.RS_update(seconds);
    volumes->speech.setting.RS_update(seconds);

    if (!volumes->is_off) {
        float music = RS_soundVolumesGetSpeech(volumes) * (volumes->music.during_speech.value - 1.0f) + 1.0f;
        float effects = RS_soundVolumesGetSpeech(volumes) * (volumes->effects.during_speech.value - 1.0f) + 1.0f;
        sndVolume((u8)(volumes->music.setting.value * SND_VOLUME_MAX * volumes->music.level.value * music), 0, SND_MUSIC_VOLGROUPS);
        sndVolume((u8)(volumes->effects.setting.value * SND_VOLUME_MAX * volumes->effects.level.value * effects), 0, SND_FX_VOLGROUPS);
    } else {
        sndVolume(0, 0, SND_MUSIC_VOLGROUPS);
        sndVolume(0, 0, SND_FX_VOLGROUPS);
    }
}

// Sets the volumes from the sound settings, at once. One below 0 stays as it is. This and the next two do nothing while only_music_heard is set.
void RS_soundVolumesSetSettings(SoundVolumes *volumes, float music, float effects, float speech)
{
    if (only_music_heard)
        return;
    if (music >= 0.0f)
        volumes->music.setting.RS_fadeTo(music, 0.0f);
    if (effects >= 0.0f)
        volumes->effects.setting.RS_fadeTo(effects, 0.0f);
    if (speech >= 0.0f)
        volumes->speech.setting.RS_fadeTo(speech, 0.0f);
}

// Turns the three kinds of sounds down or up within some time.
void RS_soundVolumesFade(SoundVolumes *volumes, float music, float effects, float speech, float seconds)
{
    if (only_music_heard)
        return;
    volumes->music.level.RS_fadeTo(music, seconds);
    volumes->effects.level.RS_fadeTo(effects, seconds);
    volumes->speech.level.RS_fadeTo(speech, seconds);
}

// Sets how loud music and effects are while somebody speaks. 1: as loud as ever.
void RS_soundVolumesSetDuringSpeech(SoundVolumes *volumes, float music, float effects, float seconds)
{
    if (only_music_heard)
        return;
    volumes->music.during_speech.RS_fadeTo(music, seconds);
    volumes->effects.during_speech.RS_fadeTo(effects, seconds);
}

// Returns how loud speech is, from 0 to 1.
float RS_soundVolumesGetSpeech(const SoundVolumes *volumes)
{
    if (volumes->is_off)
        return 0.0f;
    return volumes->speech.setting.value * volumes->speech.level.value;
}

// Returns how loud movies are: 1, or 0 if all sounds are off or only the music may be heard.
float RS_soundVolumesGetMovies(const SoundVolumes *volumes)
{
    if (volumes->is_off)
        return 0.0f;
    return only_music_heard ? 0.0f : 1.0f;
}

// Returns how loud effects are, from 0 to 1, for sounds that MusyX doesn't play itself.
float RS_soundVolumesGetEffects(const SoundVolumes *volumes)
{
    if (volumes->is_off)
        return 0.0f;
    return volumes->effects.setting.value * volumes->effects.level.value;
}

// Turns all sounds off or on again.
void RS_audioSetOff(int is_off)
{
    sound_volumes.is_off = is_off;
}

// Chooses between mono and stereo, for which MusyX's surround mode is used.
void RS_audioSetStereo(int is_stereo)
{
    sndOutputMode(sound_output_modes[is_stereo]);
}

#include "audio/sound_emitter.h"

// Plays a sound at a place. MusyX makes the emitter for it, so it can't move. If unk_61e of the level is 1, the sound also gets a filter against high tones, but at
// the highest frequency that MusyX has for it. Returns SND_ID_ERROR if nothing plays.
SND_VOICEID RS_soundPlayAtPlace(SoundEffect *effect, const Transform *place, int is_without_itd, int has_reverb)
{
    if (effect && effect->fxid != SOUND_NO_ID) {
        if (current_game->unk_61e != 1) {
            SND_VOICEID voice = sndAddEmitter(0, (const SND_FVECTOR *)&place->position, (const SND_FVECTOR *)&place->velocity,
                                              effect->max_distance, effect->curve, is_without_itd ? 0 : SND_EMITTER_ITD, effect->fxid,
                                              effect->max_volume, effect->min_volume, 0);

            if (voice != SND_ID_ERROR && has_reverb)
                RS_addReverb(voice);
            return voice;
        } else {
            u32 flags = is_without_itd ? 0 : SND_EMITTER_ITD;
            SND_PARAMETER parameters[2];
            SND_PARAMETER_INFO parameter_info;

            flags |= SND_EMITTER_UNK_100;
            parameter_info.numPara = 0;
            parameter_info.paraArray = parameters;
            fn_7F6441E4(&parameter_info, 1, 16000);
            SND_VOICEID voice = sndAddEmitterPara(0, (const SND_FVECTOR *)&place->position, (const SND_FVECTOR *)&place->velocity,
                                                  effect->max_distance, effect->curve, flags, effect->fxid, effect->max_volume,
                                                  effect->min_volume, 0, &parameter_info);

            if (voice != SND_ID_ERROR && has_reverb)
                RS_addReverb(voice);
            return voice;
        }
    }
    return SND_ID_ERROR;
}

// Plays a sound that has no place, and puts it on the list of those that are stopped while the game is paused.
SND_VOICEID RS_soundPlayPausable(SoundEffect *effect, AUD::EVENTmanager::HANDLE_BASE *handle, int has_reverb)
{
    if (effect && effect->fxid != SOUND_NO_ID) {
        SND_VOICEID voice = sndFXStartEx(effect->fxid, effect->max_volume, SND_PAN_CENTER, 0);

        if (voice != SND_ID_ERROR) {
            if (has_reverb)
                RS_addReverb(voice);

            AUD::PauseNode *node = new AUD::PauseNode;

            node->handle = handle;
            node->is_voice = 1;
            node->effect = effect;
            node->voice = voice;
            RS_pausableSoundsAdd(node);
        }
        return voice;
    }
    return SND_ID_ERROR;
}

// Plays a sound that has no place, only a side that it comes from: pan from the left to the right, surround_pan from the front to the back. volume: up to SND_VOLUME_MAX.
SND_VOICEID RS_soundPlayPanned(SoundEffect *effect, u8 pan, int surround_pan, int volume, int has_reverb)
{
    if (effect && effect->fxid != SOUND_NO_ID) {
        SND_VOICEID voice = sndFXStartPara(effect->fxid, effect->max_volume, pan, 0, 2, SND_MIDICTRL_SURROUND_PAN, surround_pan,
                                           SND_MIDICTRL_EXPRESSION, volume << 7); // this controller has 14 bits

        if (voice != SND_ID_ERROR && has_reverb)
            RS_addReverb(voice);
        return voice;
    }
    return SND_ID_ERROR;
}

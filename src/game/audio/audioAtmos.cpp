// The classes ATMOGENERIC, ATMO3, ATMO6, ATMO7 and ATMOBASE.

class type_info;
#pragma implementation "ATMOGENERIC"
#pragma implementation "ATMOBASE"
#pragma implementation "ATMO3"
#pragma implementation "ATMO6"
#pragma implementation "ATMO7"

#include "audio/atmosphere.h"
#include "graphics/view.h"
#include "math_asm.h"

// Works out how loud the two background sounds are by the height of the camera above the ground. The low one is heard at the ground, and the high one
// takes its place up to a height of 180. Then that one gets quieter, too, and at 600 both are silent.
void AUD::ATMO6::RS_updateVolumes(float seconds)
{
    ViewCamera *camera = current_view->camera;
    float ground;

    if (RS_landscapeSampleHeight(camera->draw_position.u.values[0], camera->draw_position.u.values[2], &ground, 0)) {
        float nearness = RS_clamp((camera->draw_position.u.values[1] - ground) * (1.0f / 600.0f), 0.0f, 1.0f);

        nearness = 1.0f - nearness;

        float speed = 0.0f; // the low sound would get quieter with it
        float low = 1.0f - RS_min(RS_abs(speed) * 0.04f, 1.0f);

        low *= RS_clamp((nearness - 0.7f) * 3.33333325f, 0.0f, 1.0f);
        high_volume = nearness * (1.0f - low);
        low_volume_target = nearness * low;
    }
    if (low_volume_target > low_volume)
        low_volume = RS_min(low_volume + seconds * 2.0f, low_volume_target);
    else
        low_volume = RS_clamp(low_volume - seconds * 2.0f, low_volume_target, 1.0f);
}

// Does nothing. The background sound with a place has a function of its own.
void AUD::ATMOBASE::RS_start(int)
{
}

// Destructor of the background sound: stops it.
AUD::ATMOGENERIC::~ATMOGENERIC()
{
    sndFXKeyOff(voice);
}

// Starts the background sound again whenever it has ended, unless it is stopped.
void AUD::ATMOGENERIC::RS_update(float)
{
    voice = sndFXCheck(voice);
    if (!is_stopped && voice == SND_ID_ERROR)
        voice = RS_soundPlayPanned(effect, SND_PAN_CENTER, SND_PAN_CENTER, SND_VOLUME_MAX, 0);
}

// Stops the background sound.
void AUD::ATMOGENERIC::RS_stop()
{
    if (!is_stopped) {
        sndFXKeyOff(voice);
        voice = SND_ID_ERROR;
        is_stopped = 1;
    }
}

// The background sound may be heard again: the next update starts it.
void AUD::ATMOGENERIC::RS_resume()
{
    is_stopped = 0;
}

// Destructor of the background sound: stops it.
AUD::ATMO3::~ATMO3()
{
    sndFXKeyOff(voice);
}

// Looks whether the background sound still plays.
void AUD::ATMO3::RS_update(float)
{
    voice = sndFXCheck(voice);
}

// Stops the background sound.
void AUD::ATMO3::RS_stop()
{
    if (!is_stopped) {
        sndFXKeyOff(voice);
        voice = SND_ID_ERROR;
        is_stopped = 1;
    }
}

// The background sound may be heard again.
void AUD::ATMO3::RS_resume()
{
    is_stopped = 0;
}

// Destructor of the background sound: stops both.
AUD::ATMO6::~ATMO6()
{
    sndFXKeyOff(voices[0]);
    sndFXKeyOff(voices[1]);
}

// Looks whether the two background sounds still play, and works out how loud they are.
void AUD::ATMO6::RS_update(float seconds)
{
    voices[0] = sndFXCheck(voices[0]);
    voices[1] = sndFXCheck(voices[1]);
    AUD::ATMO6::RS_updateVolumes(seconds);
}

// Stops the two background sounds.
void AUD::ATMO6::RS_stop()
{
    if (!is_stopped) {
        sndFXKeyOff(voices[0]);
        sndFXKeyOff(voices[1]);
        voices[0] = SND_ID_ERROR;
        voices[1] = SND_ID_ERROR;
        is_stopped = 1;
    }
}

// The two background sounds may be heard again.
void AUD::ATMO6::RS_resume()
{
    is_stopped = 0;
}

// Destructor of the background sound: stops it if it was started.
AUD::ATMO7::~ATMO7()
{
    if (is_started)
        RS_soundEmitterStop(&sound);
}

// Turns the background sound off.
void AUD::ATMO7::RS_stop()
{
    if (!is_stopped) {
        RS_soundEmitterTurnOff(&this->sound);
        is_stopped = 1;
    }
}

// Turns the background sound on again.
void AUD::ATMO7::RS_resume()
{
    if (is_stopped) {
        RS_soundEmitterTurnOn(&this->sound);
        is_stopped = 0;
    }
}

// Updates the background sound once in a frame.
void AUD::ATMO7::RS_update(float)
{
    if (is_started)
        RS_soundEmitterUpdate(&this->sound, &place, SND_VOLUME_MAX);
}

// With 0 the background sound is started: from then on it is updated.
void AUD::ATMO7::RS_start(int unk_r4)
{
    if (unk_r4 == 0)
        is_started = 1;
}

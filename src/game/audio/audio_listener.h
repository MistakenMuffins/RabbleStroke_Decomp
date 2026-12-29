#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include "audio/audio.h"

// Gives MusyX a new listener. He stands in the middle of the world until the next frame. surround_distance: how far a sound must be before it
// is only at one side.
static inline void RS_listenerAdd(AudioListener *listener, float volume_offset, float surround_distance)
{
    listener->is_jumping = 1;
    listener->is_jump_signalled = 1;
    sndAddListenerEx(&listener->listener, &listener_start_position, &listener_start_position, &listener_start_heading, &listener_start_up, surround_distance, surround_distance, 2500.0f,
                     volume_offset, SND_LISTENER_DOPPLERFX, SND_VOLUME_MAX, 0);
}

#endif

#include "audio/audio.h"
#include "audio/audio_listener.h"
#include "globals.h"
#include "graphics/view.h"
#include "math/vector.h"
#include "math_asm.h"
#include "weapons/laser.h"

// Tells MusyX where a listener is now.
static inline void RS_listenerUpdate(AudioListener *listener, const Transform *place, float volume_offset, float surround_distance)
{
    // If the camera zooms fast, it has jumped as well. This makes no difference in the game: the speed of place is always 0.
    if (RS_abs(listener->listener.volPosOff - volume_offset) > 2.0f)
        listener->is_jumping = 1;
    else
        listener->is_jumping = listener->is_jump_signalled;
    listener->is_jump_signalled = 0;
    listener->listener.volPosOff = volume_offset;
    listener->listener.surroundDisFront = surround_distance;
    listener->listener.surroundDisBack = surround_distance;

    // MusyX has a vector type of its own
    sndUpdateListener(&listener->listener, (const SND_FVECTOR *)&place->position,
                      listener->is_jumping ? &listener_no_velocity : (const SND_FVECTOR *)&place->velocity, (const SND_FVECTOR *)&place->rotation[2],
                      (const SND_FVECTOR *)&place->rotation[1], SND_VOLUME_MAX, 0);
}

// Once in a frame: there is one listener for each part of the screen, who is a little in front of its camera.
void RS_listenersUpdate()
{
    if (RS_viewGetCount() != audio_listeners.num_active) {
        int view_count = RS_viewGetCount();

        switch (view_count) {
        case 1:
            sndRemoveListener(&audio_listeners.listeners[1].listener);
            audio_listeners.num_active = view_count;
            break;
        case 2:
            RS_listenerAdd(&audio_listeners.listeners[1], 0.0f, 15.0f);
            audio_listeners.num_active = view_count;
            break;
        }
    }

    for (u8 i = 0; i < audio_listeners.num_active; i++) {
        ViewCamera *camera = RS_viewGet(i)->camera;
        Transform transform;

        transform.position = camera->draw_position;
        transform.rotation[2] = camera->forward[0];
        transform.rotation[1] = camera->up[0];
        transform.velocity.u.values[0] = transform.velocity.u.values[1] = transform.velocity.u.values[2] = transform.speed = 0.0f;

        float ahead = current_game->has_no_landscape ? 30.0f : 3.0f;
        Vec3 ear;
        ear.RS_setAlong(transform.position, transform.rotation[2], ahead);

        float volume_offset = RS_vec3Distance(&ear, &camera->draw_position) * camera->distance_factor;
        float surround_distance = current_game->has_no_landscape ? 15.0f : 3.0f;
        RS_listenerUpdate(&audio_listeners.listeners[i], &transform, volume_offset, surround_distance);
    }
}

// Returns who hears the sounds of a part of the screen.
SND_LISTENER *RS_listenersGet(int viewport)
{
    return &audio_listeners.listeners[viewport].listener;
}

// The same as RS_listenersGet, but with a byte, like the counter below.
inline SND_LISTENER *RS_getActiveListener(u8 viewport)
{
    return &audio_listeners.listeners[viewport].listener;
}

// MusyX has a vector type of its own.
inline const Vec3 *RS_getListenerPosition(const SND_LISTENER *listener)
{
    return (const Vec3 *)&listener->pos;
}

// Finds the listener (one for each part of the screen) that is nearest to a place, and how far away he is.
SND_LISTENER *RS_listenersFindNearest(const Vec3 *position, float *distance)
{
    SND_LISTENER *nearest = 0;
    float nearest_square = 1e37f;

    for (u8 i = 0; i < audio_listeners.num_active; i++) {
        float square = RS_vec3DistanceSquared(position, RS_getListenerPosition(&audio_listeners.listeners[i].listener));

        if (nearest_square > square) {
            nearest = RS_getActiveListener(i);
            nearest_square = square;
        }
    }
    *distance = RS_sqrt(nearest_square);
    return nearest;
}

// Makes the listener of the first part of the screen; the second one comes when the screen is split.
void RS_listenersInit()
{
    audio_listeners.num_active = 1;
    RS_listenerAdd(&audio_listeners.listeners[0], 0.0f, 15.0f);
}

// The camera jumps: its way in the next frame is not a movement. This makes no difference in the game, see AudioListener::is_jumping.
void RS_signalListenerJump(int viewport)
{
    AudioListener *listener = &audio_listeners.listeners[viewport];

    listener->is_jump_signalled = 1;
}

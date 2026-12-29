#include "audio/sound_emitter.h"
#include "globals.h"

// The emitters for sounds that end by themselves.
SoundEmitterPool sound_emitter_pool;

// Once in a frame: gives the sound to MusyX if it was started or turned on, and tells it where the sound is now.
void RS_soundEmitterUpdate(SoundEmitter *sound, const Transform *place, int volume)
{
    unsigned char state = sound->flags;

    if (!(state & SOUND_EMITTER_STARTED))
        return;

    sound->parameters[0].paraData.value14 = volume << 7; // the controller has 14 bits, a volume 7
    if (state & SOUND_EMITTER_PLAYING) {
        sndUpdateEmitter(&sound->emitter, (const SND_FVECTOR *)&place->position, (const SND_FVECTOR *)&place->velocity, sound->effect->max_volume, 0);
        if (!(sound->flags & SOUND_EMITTER_RESTARTABLE) && !sndCheckEmitter(&sound->emitter)) {
            sndRemoveEmitter(&sound->emitter);
            sound->flags &= ~SOUND_EMITTER_PLAYING;
        }
    } else {
        // Nothing starts while it is turned off, or while the level's sounds have to wait.
        if (sound->flags & SOUND_EMITTER_OFF)
            return;
        if (RS_audioIsStartDelayed())
            return;
        if (!(sound->flags & SOUND_EMITTER_WAITING))
            return;

        u32 flags = SND_EMITTER_CONTINOUS | SND_EMITTER_DOPPLERFX | SND_EMITTER_ITD;

        if (sound->flags & SOUND_EMITTER_NO_ITD)
            flags = SND_EMITTER_CONTINOUS | SND_EMITTER_DOPPLERFX;
        if (sound->flags & SOUND_EMITTER_RESTARTABLE)
            flags |= SND_EMITTER_RESTARTABLE | SND_EMITTER_PAUSABLE;
        if (current_game->unk_61e)
            flags |= SND_EMITTER_UNK_100;
        sndAddEmitterPara(&sound->emitter, (const SND_FVECTOR *)&place->position, (const SND_FVECTOR *)&place->velocity, sound->effect->max_distance,
                          sound->effect->curve, flags, sound->effect->fxid, sound->effect->max_volume, sound->effect->min_volume, 0,
                          &sound->parameter_info);
        sound->flags |= SOUND_EMITTER_PLAYING;
        sound->flags &= ~SOUND_EMITTER_WAITING;
    }
}

// Finds a free emitter for a sound of this priority. If there is none, the oldest one with a lower priority is stopped.
SoundEmitterNode *RS_soundEmitterPoolTake(SoundEmitterPool *pool, int priority)
{
    SoundEmitterNode *node = pool->free;

    if (!node)
        goto steal;

use:
    pool->free = pool->free->next;
    if (pool->free)
        pool->free->prev = 0;
    node->prev = 0;
    node->next = pool->first[priority];
    if (node->next)
        node->next->prev = node;
    else
        pool->last[priority] = node;
    pool->first[priority] = node;
    return node;

steal:
    if (priority == 0)
        return 0;
    if (pool->first[0]) {
        pool->RS_remove(pool->last[0], 0);
        node = pool->free;
        goto use;
    }
    if (priority == 1 || !pool->first[1])
        return 0;
    pool->RS_remove(pool->last[1], 1);
    node = pool->free;
    goto use;
}

// Once in a frame: the sounds that have ended make their emitters free, and those that move go on.
// BUG: MusyX gets the direction of those in place of their velocity, so how fast they are makes no difference for their pitch.
void RS_soundEmitterPoolUpdate()
{
    SoundEmitterPool *pool = &sound_emitter_pool;

    for (signed char priority = SOUND_PRIORITY_COUNT - 1; priority >= 0; priority--) {
        SoundEmitterNode *next;

        for (SoundEmitterNode *node = pool->first[priority]; node; node = next) {
            next = node->next;
            if (!sndCheckEmitter(&node->emitter)) {
                RS_soundEmitterPoolRemove(pool, node, priority);
            } else if (node->moves & 1) {
                node->position.RS_addScaled(node->direction, node->speed * frame_seconds);
                sndUpdateEmitter(&node->emitter, (const SND_FVECTOR *)&node->position, (const SND_FVECTOR *)&node->direction, node->volume, 0);
            }
        }
    }
}

// Starts a sound that goes on until it is stopped. It is heard from the next update on.
void RS_soundEmitterStart(SoundEmitter *sound, SoundEffect *effect, int volume, int is_without_itd, int is_restartable, int object,
                 AUD::EVENTmanager::HANDLE_BASE *handle)
{
    int is_started = (sound->flags & SOUND_EMITTER_STARTED) != 0;

    if (is_started)
        return;

    sound->effect = effect;
    if (effect && effect->fxid != SOUND_NO_ID) {
        sound->parameters[0].paraData.value14 = volume << 7;
        sound->flags |= SOUND_EMITTER_STARTED | SOUND_EMITTER_WAITING;
        if (is_without_itd)
            sound->flags |= SOUND_EMITTER_NO_ITD;
        if (is_restartable)
            sound->flags |= SOUND_EMITTER_RESTARTABLE;

        AUD::PauseNode *node = new AUD::PauseNode;

        node->handle = handle;
        node->is_voice = 0;
        node->emitter = sound;
        node->object = object;
        RS_pausableSoundsAdd(node);
    }
}

// Stops a sound.
void RS_soundEmitterStop(SoundEmitter *sound)
{
    if (sound->flags & SOUND_EMITTER_STARTED) {
        RS_pausableSoundsRemoveEmitter(sound);
        if (sound->flags & SOUND_EMITTER_PLAYING) {
            sndRemoveEmitter(&sound->emitter);
            sound->flags &= ~SOUND_EMITTER_PLAYING;
        }
        sound->flags &= ~SOUND_EMITTER_STARTED;
    }
}

// Turns a sound off, for example while the game is paused.
void RS_soundEmitterTurnOff(SoundEmitter *sound)
{
    sound->flags |= SOUND_EMITTER_OFF;
    if (sound->flags & SOUND_EMITTER_PLAYING) {
        sndRemoveEmitter(&sound->emitter);
        sound->flags &= ~SOUND_EMITTER_PLAYING;
    }
}

// Turns a sound on again.
void RS_soundEmitterTurnOn(SoundEmitter *sound)
{
    if (sound->flags & SOUND_EMITTER_OFF) {
        sound->flags &= ~SOUND_EMITTER_OFF;
        sound->flags |= SOUND_EMITTER_WAITING;
    }
}

// Stops a sound and makes its emitter free.
void RS_soundEmitterPoolRemove(SoundEmitterPool *pool, SoundEmitterNode *node, int priority)
{
    pool->RS_remove(node, priority);
}

// Plays a sound that ends by itself. If moves is set, it goes on straight ahead from its place, with the speed that this has. Without a free
// emitter it stays where it is, and MusyX makes one for it.
void RS_soundEmitterPoolPlay(SoundEffect *effect, const Transform *place, int is_without_itd, int moves, int priority)
{
    SoundEmitterPool *pool = &sound_emitter_pool;

    if (effect->fxid == SOUND_NO_ID)
        return;

    SoundEmitterNode *node = RS_soundEmitterPoolTake(pool, priority);

    if (node) {
        sndAddEmitter(&node->emitter, (const SND_FVECTOR *)&place->position, (const SND_FVECTOR *)&place->velocity, effect->max_distance,
                      effect->curve,
                      is_without_itd ? SND_EMITTER_CONTINOUS | SND_EMITTER_DOPPLERFX | SND_EMITTER_HARDSTART | SND_EMITTER_NOSILENTSTART
                                     : SND_EMITTER_CONTINOUS | SND_EMITTER_DOPPLERFX | SND_EMITTER_ITD | SND_EMITTER_HARDSTART | SND_EMITTER_NOSILENTSTART,
                      effect->fxid, effect->max_volume, effect->min_volume, 0);
        node->moves = moves;
        if (moves & 1) {
            node->position = place->position;
            node->direction = place->rotation[2];
            node->speed = place->speed;
            node->volume = effect->max_volume;
        }
    } else {
        RS_soundPlayAtPlace(effect, place, is_without_itd, 0);
    }
}

// Sets up the emitters for sounds that end by themselves.
void RS_soundEmitterPoolInit()
{
    sound_emitter_pool.RS_reset();
}

// Stops all sounds that would end by themselves.
void RS_soundEmitterPoolClear()
{
    SoundEmitterPool *pool = &sound_emitter_pool;

    RS_soundEmitterPoolStopAll(pool);
    RS_soundEmitterPoolReset(pool);
}

// Makes all emitters free, without stopping their sounds.
void RS_soundEmitterPoolReset(SoundEmitterPool *pool)
{
    pool->RS_reset();
}

// Stops all sounds that would end by themselves. RS_soundEmitterPoolReset makes the emitters free afterwards.
void RS_soundEmitterPoolStopAll(SoundEmitterPool *pool)
{
    for (u8 i = 0; i < SOUND_PRIORITY_COUNT; i++) {
        for (SoundEmitterNode *node = pool->first[i]; node; node = node->next) {
            if (sndCheckEmitter(&node->emitter))
                sndRemoveEmitter(&node->emitter);
        }
        pool->first[i] = 0;
    }
    pool->free = 0;
}

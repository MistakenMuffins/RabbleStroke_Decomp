// The class EVENTmanager.

class type_info;
#pragma implementation "EVENTmanager"

#include "audio/events.h"
#include "audio/sound_events.h"
#include "effects/effect.h"
#include "globals.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "objects/object.h"
#include "player/player.h"
#include "stdlib.h"

// Destructor of a sound with a place: it ends, and so does its event.
AUD::EVENTmanager::HANDLE_EMITTER::~HANDLE_EMITTER()
{
    RS_soundEmitterStop(&emitter);
    RS_eventManagerRemove(event_manager, event);
}

// Updates the sound of an engine: its pitch follows the speed of the object, between the two speeds that its class gives. Without these it stays in
// the middle. That of a TIE only changes while it falls: it gets higher and higher.
void AUD::EVENTmanager::HANDLE_ENGINE::RS_update(float seconds)
{
    if (this->object == -1)
        return;

    R3Object *object = RS_handleToObject(this->object);

    if (object) {
        const Transform *place = &object->transform;

        RS_soundEmitterUpdate(&emitter, place, SND_VOLUME_MAX);
        if (emitter.RS_isPlaying()) {
            OBJtieCraft<OBJcraft> *tie = dynamic_cast<OBJtieCraft<OBJcraft> *>(object);

            if (tie) {
                if (!OBJtieCraft__RS_isFalling(tie))
                    return;
                pitch = (u16)(pitch + seconds * 2000.0f);
                if (pitch > SND_PITCH_MAX)
                    pitch = SND_PITCH_MAX;
            } else {
                AUD::ServiceAnswer answer;

                if (object->RS_answerSoundQuestion(AUD::SOUND_QUESTION_ENGINE_SPEEDS, &answer) && answer.engine_speeds.low != answer.engine_speeds.high) {
                    float part = (RS_clamp(place->speed, answer.engine_speeds.low, answer.engine_speeds.high)
                                  - answer.engine_speeds.low) / (answer.engine_speeds.high - answer.engine_speeds.low);

                    pitch = (u16)RS_clamp(part * (float)SND_PITCH_MAX, 0.0f, (float)SND_PITCH_MAX);
                } else {
                    pitch = (u16)RS_clamp((float)SND_PITCH_CENTER, 0.0f, (float)SND_PITCH_MAX);
                }
            }
            emitter.RS_setPitch(pitch);
        }
    } else {
        delete this;
    }
}

// Updates the sound of an object that comes by: it plays once when the object passes the listener in this frame, not too far away and with a speed of
// more than 6 (the listener's own speed is always 0). The sound goes on in the direction in which the object looks. Before it can play again, the
// object has to be out of the sound's range once.
void AUD::EVENTmanager::HANDLE_FLYBY::RS_update(float seconds)
{
    R3Object *object = RS_handleToObject(this->object);

    if (object) {
        if (!RS_pauseIsOpenOrOpening() && !RS_audioIsStartDelayed()) {
            const Transform *place = &object->transform;
            float distance;
            SND_LISTENER *listener = RS_listenersFindNearest(&place->position, &distance);

            if (distance < effect->max_distance) {
                if (is_away) {
                    Vec3 way;

                    if (RS_distanceSquared(*(const Vec3 *)&listener->dir, place->velocity) > 36.0f) {
                        way.RS_setDifference(*(const Vec3 *)&listener->pos, place->position);

                        float ahead = way.RS_dot(place->rotation[2]);
                        float step = place->speed * seconds;

                        if (ahead >= 0.0f && ahead < step
                            && way.RS_lengthSquared() - step * step < effect->max_distance * effect->max_distance * 0.25f) {
                            RS_soundEmitterPoolPlay(effect, place, 1, 1, 0);
                            is_away = 0;
                        }
                    }
                }
            } else {
                is_away = 1;
            }
        }
    } else {
        delete this;
    }
}

// Updates a sound without a place: starts it if it doesn't play yet. Those whose events begin with "atmo" are not started in a cutscene without the
// ambience of the level. The sound of an ion cannon that charges rises for as long as that takes.
void AUD::EVENTmanager::HANDLE_2DCONT::RS_update(float seconds)
{
    if (voice == SND_ID_ERROR && !is_quiet && !RS_pauseIsOpenOrOpening() && !RS_audioIsStartDelayed()) {
        if (!everywhere.is_atmosphere || !RS_csServicesIsPlaying(&current_game->cutscenes) || RS_csServicesHasAmbience(&current_game->cutscenes)) {
            voice = RS_soundPlayPausable(effect, this, 0);
            if (everywhere.is_dagobah_rain) {
                dagobah_rain_voice = voice;
                sndFXCtrl(voice, SND_MIDICTRL_VOLUME, 0);
            }
            if (everywhere.fade_time != 0.0f)
                sndFXCtrl14(voice, SND_MIDICTRL_PITCHBEND, SND_PITCH_MAX);
        }
    } else if (everywhere.fade_time != 0.0f && everywhere.time != everywhere.fade_time) {
        everywhere.time += seconds;
        if (everywhere.time > everywhere.fade_time)
            everywhere.time = everywhere.fade_time;
        sndFXCtrl14(voice, SND_MIDICTRL_PITCHBEND, (u16)(everywhere.time * (float)SND_PITCH_MAX / everywhere.fade_time) - 1);
    }
}

// Gives how long the ion cannon of a player's craft has to charge: that of the B-wing, the Y-wing, the TIE Hunter and the Skyhopper. Returns 0 if the
// object has none.
int AUD::EVENTmanager::HANDLE_2DCONT::RS_getIonChargeTime(int object_handle, float *time)
{
    *time = 0.0f;
    if (object_handle != -1) {
        R3Object *object = RS_handleToObject(object_handle);

        if (object) {
            OBJbWingPlayer *b_wing;
            OBJyWingPlayer *y_wing;
            OBJtieHunterPlayer *tie_hunter;
            OBJskyHopperPlayer *sky_hopper;

            if ((b_wing = dynamic_cast<OBJbWingPlayer *>(object)))
                *time = b_wing->RS_getIonChargeTime();
            else if ((y_wing = dynamic_cast<OBJyWingPlayer *>(object)))
                *time = y_wing->RS_getIonChargeTime();
            else if ((tie_hunter = dynamic_cast<OBJtieHunterPlayer *>(object)))
                *time = tie_hunter->RS_getIonChargeTime();
            else if ((sky_hopper = dynamic_cast<OBJskyHopperPlayer *>(object)))
                *time = sky_hopper->RS_getIonChargeTime();
        }
    }
    return *time != 0.0f;
}

// The constructors of the sounds that go on. Each adds an event that runs, whose callback ends the sound; if there is no room for that, event is 0.

// A sound at a place, which stays there.
inline AUD::EVENTmanager::HANDLE_EMITTER::HANDLE_EMITTER(const char *event_name, SoundEffect *new_effect, const Transform *new_place)
{
    object = -1;
    place = *new_place;
    is_quiet = 0;
    RS_soundEmitterStart(&emitter, new_effect, SND_VOLUME_MAX, 1, 1, object, 0);
    event = RS_eventManagerAdd(event_manager, event_name, RS_handleEmitterOnEvent, 1, this, object);
    if (!event)
        RS_soundEmitterStop(&emitter);
}

// The sound of an object that comes by. It can play at once: the object counts as having been away.
inline AUD::EVENTmanager::HANDLE_FLYBY::HANDLE_FLYBY(const char *event_name, SoundEffect *new_effect, int new_object)
{
    effect = new_effect;
    object = new_object;
    is_quiet = 0;
    is_away = 1;
    event = RS_eventManagerAdd(event_manager, event_name, RS_handleFlybyOnEvent, 1, this, new_object);
}

// A sound without a place. The first update starts it.
inline AUD::EVENTmanager::HANDLE_2DCONT::HANDLE_2DCONT(const char *event_name, SoundEffect *new_effect, int new_object)
{
    effect = new_effect;
    voice = SND_ID_ERROR;
    is_quiet = 0;
    event = RS_eventManagerAdd(event_manager, event_name, RS_handle2dcontOnEvent, 1, this, new_object);

    float time;

    RS_getIonChargeTime(new_object, &time);
    everywhere.fade_time = time;
    everywhere.time = 0.0f;
    everywhere.is_dagobah_rain = !RS_stringCompareNoCase(event_name, "dagobah_rain");
    everywhere.is_atmosphere = !RS_gsysStrncmp(event_name, "atmo", 4);
}

// The sound of an area. It starts at once.
inline AUD::EVENTmanager::HANDLE_AREABOX::HANDLE_AREABOX(const char *event_name, SoundEffect *new_effect, int new_object)
{
    effect = new_effect;
    object = new_object;
    is_quiet = 0;
    voice = SND_ID_ERROR;
    voice = RS_soundPlayPausable(new_effect, this, 0);
    event = RS_eventManagerAdd(event_manager, event_name, RS_handleAreaBoxOnEvent, 1, this, new_object);
}

// The other sound of an area. Nothing starts it.
inline AUD::EVENTmanager::HANDLE_AREADONUT::HANDLE_AREADONUT(const char *event_name, SoundEffect *new_effect, int new_object)
{
    effect = new_effect;
    is_quiet = 0;
    voice = SND_ID_ERROR;
    event = RS_eventManagerAdd(event_manager, event_name, RS_handleAreaDonutOnEvent, 1, this, new_object);
}

// A sound that moves with its object.
AUD::EVENTmanager::HANDLE_EMITTER::HANDLE_EMITTER(const char *event_name, SoundEffect *new_effect, int new_object)
{
    RS_startEmitter(this, event_name, new_effect, new_object);
}

// Starts the sounds or the music of an event, or stops the music. Returns whether something has been started that goes on. EVENT_START only plays the
// sounds that end by themselves, EVENT_TURN_ON also starts those that go on. To turn these off, the manager of the events calls their callbacks.
// When the end of the level has been requested, nothing starts any more, except in a cutscene.
//
// BUG: of several songs only the first one is played, in the slots of all of them.
int RS_soundEventTableOnEvent(SoundEventTable *table, const char *event_name, int action, const EffectPlace *place)
{
    int i = RS_nameTableFind(&table->names, event_name);
    int has_started = 0;

    if (RS_gamehubWasEndRequested() && !RS_csServicesIsPlaying(&current_game->cutscenes))
        return 0;

    if (i != NAME_TABLE_NONE) {
        SoundEvent *event = &table->items[i];

        if (event->is_sound) {
            if (action != EVENT_TURN_OFF) {
                for (EventReference<SoundEffect> *sound = event->RS_getSounds(); sound; sound = sound->next) {
                    switch (sound->effect->kind) {
                    case SOUND_ONCE:
                        if (place->transform && !RS_audioIsStartDelayed()) {
                            int has_reverb = RS_audioEventHasReverb(event_name);

                            RS_soundPlayAtPlace(sound->effect, place->transform, 1, has_reverb);
                        }
                        break;
                    case SOUND_ONCE_UPDATED:
                        if (place->transform && !RS_audioIsStartDelayed())
                            RS_soundEmitterPoolPlay(sound->effect, place->transform, 0, 0, 1);
                        break;
                    case SOUND_ONCE_EVERYWHERE:
                        if (!RS_audioIsStartDelayed())
                            RS_soundPlayPanned(sound->effect, SND_PAN_CENTER, 0, SND_VOLUME_MAX, 0);
                        break;
                    }
                }
            }
            if (action != EVENT_START) {
                if (action == EVENT_TURN_ON) {
                    for (EventReference<SoundEffect> *sound = event->RS_getSounds(); sound; sound = sound->next) {
                        switch (sound->effect->kind) {
                        case SOUND_LOOP: {
                            AUD::EVENTmanager::HANDLE_EMITTER *handle;

                            if (place->owner != -1)
                                handle = new AUD::EVENTmanager::HANDLE_EMITTER(event_name, sound->effect, place->owner);
                            else
                                handle = new AUD::EVENTmanager::HANDLE_EMITTER(event_name, sound->effect, place->transform);
                            if (!handle->event)
                                delete handle;
                            else
                                has_started = 1;
                            break;
                        }
                        case SOUND_ENGINE:
                            if (place->owner != -1) {
                                AUD::EVENTmanager::HANDLE_ENGINE *handle = new AUD::EVENTmanager::HANDLE_ENGINE(event_name, sound->effect,
                                    place->owner);

                                if (!handle->event)
                                    delete handle;
                                else
                                    has_started = 1;
                            }
                            break;
                        case SOUND_FLYBY:
                            if (place->owner != -1) {
                                AUD::EVENTmanager::HANDLE_FLYBY *handle = new AUD::EVENTmanager::HANDLE_FLYBY(event_name, sound->effect,
                                    place->owner);

                                if (!handle->event)
                                    delete handle;
                                else
                                    has_started = 1;
                            }
                            break;
                        case SOUND_AREA_BOX:
                            if (place->owner != -1) {
                                AUD::EVENTmanager::HANDLE_AREABOX *handle = new AUD::EVENTmanager::HANDLE_AREABOX(event_name, sound->effect,
                                    place->owner);

                                if (!handle->event)
                                    delete handle;
                                else
                                    has_started = 1;
                            }
                            break;
                        case SOUND_AREA_DONUT:
                            if (place->owner != -1) {
                                AUD::EVENTmanager::HANDLE_AREADONUT *handle = new AUD::EVENTmanager::HANDLE_AREADONUT(event_name, sound->effect,
                                    place->owner);

                                if (!handle->event)
                                    delete handle;
                                else
                                    has_started = 1;
                            }
                            break;
                        case SOUND_LOOP_EVERYWHERE: {
                            AUD::EVENTmanager::HANDLE_2DCONT *handle = new AUD::EVENTmanager::HANDLE_2DCONT(event_name, sound->effect, place->owner);

                            if (!handle->event)
                                delete handle;
                            else
                                has_started = 1;
                            break;
                        }
                        }
                    }
                }
            }
        } else {
            switch (action) {
            case EVENT_START:
                for (EventReference<SongEffect> *song = event->RS_getSongs(); song; song = song->next) {
                    switch (song->effect->slot) {
                    case SONG_SLOT_PAUSE_MENU: RS_musicPauseMenuPlay(event->RS_getSongs()->effect, 500); break;
                    case SONG_SLOT_THEME: RS_musicThemePlay(event->RS_getSongs()->effect, 0); break;
                    case SONG_SLOT_ZONE: RS_musicZonePlayEventSong(event->RS_getSongs()->effect, 0.0f, 0.0f); break;
                    case SONG_SLOT_ZONE_STOP: RS_musicZoneStopByEvent(0.0f); break;
                    case SONG_SLOT_INTERLUDE: RS_musicInterludePlay(event->RS_getSongs()->effect); break;
                    case SONG_SLOT_CUTSCENE_LOWER: RS_musicCutsceneLowerPlay(event->RS_getSongs()->effect, 0); break;
                    case SONG_SLOT_CUTSCENE_MIDDLE: RS_musicCutsceneMiddlePlay(event->RS_getSongs()->effect, 0, 0.0f); break;
                    case SONG_SLOT_CUTSCENE_MIDDLE_STOP: RS_musicCutsceneMiddleStop(0); break;
                    case SONG_SLOT_CUTSCENE_UPPER: RS_musicCutsceneUpperPlay(event->RS_getSongs()->effect); break;
                    }
                }
                break;
            case EVENT_TURN_ON:
                for (EventReference<SongEffect> *song = event->RS_getSongs(); song; song = song->next) {
                    switch (song->effect->slot) {
                    case SONG_SLOT_PAUSE_MENU: RS_musicPauseMenuPlay(event->RS_getSongs()->effect, 500); break;
                    case SONG_SLOT_THEME: RS_musicThemePlay(event->RS_getSongs()->effect, 0); break;
                    case SONG_SLOT_ZONE: RS_musicZonePlayEventSong(event->RS_getSongs()->effect, 0.0f, 0.0f); break;
                    case SONG_SLOT_INTERLUDE: RS_musicInterludePlay(event->RS_getSongs()->effect); break;
                    case SONG_SLOT_CUTSCENE_LOWER: RS_musicCutsceneLowerPlay(event->RS_getSongs()->effect, 0); break;
                    case SONG_SLOT_CUTSCENE_MIDDLE: RS_musicCutsceneMiddlePlay(event->RS_getSongs()->effect, 0, 0.0f); break;
                    case SONG_SLOT_CUTSCENE_UPPER: RS_musicCutsceneUpperPlay(event->RS_getSongs()->effect); break;
                    }
                }
                break;
            case EVENT_TURN_OFF:
                for (EventReference<SongEffect> *song = event->RS_getSongs(); song; song = song->next) {
                    switch (song->effect->slot) {
                    case SONG_SLOT_PAUSE_MENU: RS_musicPauseMenuStop(500); break;
                    case SONG_SLOT_THEME: RS_musicThemeStop(300); break;
                    case SONG_SLOT_CUTSCENE_LOWER: RS_musicCutsceneLowerStop(300); break;
                    }
                }
                break;
            }
        }
    }
    return has_started;
}

// Updates a sound with a place: it is where its object is, and ends with it.
void AUD::EVENTmanager::HANDLE_EMITTER::RS_update(float)
{
    if (this->object != -1) {
        R3Object *object = RS_handleToObject(this->object);

        if (object)
            RS_soundEmitterUpdate(&emitter, &object->transform, SND_VOLUME_MAX);
        else
            delete this;
    } else {
        RS_soundEmitterUpdate(&emitter, &place, SND_VOLUME_MAX);
    }
}

// The event of a sound with a place has changed: the sound ends when it is turned off, or when all events end.
int RS_handleEmitterOnEvent(void *user, int reason, int is_on)
{
    AUD::EVENTmanager::HANDLE_EMITTER *sound = (AUD::EVENTmanager::HANDLE_EMITTER *)user;

    if ((!is_on && reason == EVENT_CALLBACK_CHANGED) || reason == EVENT_CALLBACK_REMOVE)
        delete sound;
    return 1;
}

// Destructor of the sound of an object that comes by: its event ends.
AUD::EVENTmanager::HANDLE_FLYBY::~HANDLE_FLYBY()
{
    RS_eventManagerRemove(event_manager, event);
}

// The event of the sound of an object that comes by has changed: the sound ends when it is turned off, or when all events end.
int RS_handleFlybyOnEvent(void *user, int reason, int is_on)
{
    AUD::EVENTmanager::HANDLE_FLYBY *sound = (AUD::EVENTmanager::HANDLE_FLYBY *)user;

    if ((!is_on && reason == EVENT_CALLBACK_CHANGED) || reason == EVENT_CALLBACK_REMOVE)
        delete sound;
    return 1;
}

// Destructor of a sound without a place: it ends, and so does its event.
AUD::EVENTmanager::HANDLE_2DCONT::~HANDLE_2DCONT()
{
    RS_pausableSoundsRemoveHandle(this);
    sndFXKeyOff(voice);
    RS_eventManagerRemove(event_manager, event);
}

// The event of a sound without a place has changed: the sound ends when it is turned off, or when all events end.
int RS_handle2dcontOnEvent(void *user, int reason, int is_on)
{
    AUD::EVENTmanager::HANDLE_2DCONT *sound = (AUD::EVENTmanager::HANDLE_2DCONT *)user;

    if ((!is_on && reason == EVENT_CALLBACK_CHANGED) || reason == EVENT_CALLBACK_REMOVE)
        delete sound;
    return 1;
}

// Destructor of the sound of an area: it ends, and so does its event.
AUD::EVENTmanager::HANDLE_AREABOX::~HANDLE_AREABOX()
{
    if (sndFXCheck(voice) != SND_ID_ERROR)
        sndFXKeyOff(voice);
    RS_pausableSoundsRemoveHandle(this);
    RS_eventManagerRemove(event_manager, event);
}

// Updates the sound of an area: it is silent while it has to be, and while the game is paused.
//
// BUG: after a pause it stays silent. RS_pausableSoundsSetPaused makes it loud again when the pause screen begins to close, but as long as that is
// still open, this makes it silent once more.
void AUD::EVENTmanager::HANDLE_AREABOX::RS_update(float)
{
    if (sndFXCheck(voice) != SND_ID_ERROR && (is_quiet || RS_pauseIsOpenOrOpening()))
        sndFXCtrl(voice, SND_MIDICTRL_VOLUME, 0);
}

// The event of the sound of an area has changed: the sound ends when it is turned off, or when all events end.
int RS_handleAreaBoxOnEvent(void *user, int reason, int is_on)
{
    AUD::EVENTmanager::HANDLE_AREABOX *sound = (AUD::EVENTmanager::HANDLE_AREABOX *)user;

    if ((!is_on && reason == EVENT_CALLBACK_CHANGED) || reason == EVENT_CALLBACK_REMOVE)
        delete sound;
    return 1;
}

// Destructor of the other sound of an area, which never plays.
AUD::EVENTmanager::HANDLE_AREADONUT::~HANDLE_AREADONUT()
{
    if (sndFXCheck(voice) != SND_ID_ERROR)
        sndFXKeyOff(voice);
    RS_pausableSoundsRemoveHandle(this);
    RS_eventManagerRemove(event_manager, event);
}

// The update of a sound that is heard in a ring: nothing to do.
void AUD::EVENTmanager::HANDLE_AREADONUT::RS_update(float)
{
}

// The event of the other sound of an area has changed: the sound ends when it is turned off, or when all events end.
int RS_handleAreaDonutOnEvent(void *user, int reason, int is_on)
{
    AUD::EVENTmanager::HANDLE_AREADONUT *sound = (AUD::EVENTmanager::HANDLE_AREADONUT *)user;

    if ((!is_on && reason == EVENT_CALLBACK_CHANGED) || reason == EVENT_CALLBACK_REMOVE)
        delete sound;
    return 1;
}

// Sets up the table of the events that have sounds or music. From now on it hears of all events.
SoundEventTable *RS_soundEventTableInit(SoundEventTable *table)
{
    RS_nameTableInit(&table->names, NAME_TABLE_SIZE, SOUND_EVENT_MAX);
    table->places = RS_placeListCreate(SOUND_EVENT_MAX);
    table->items = new SoundEvent[SOUND_EVENT_MAX];
    table->handle_places = RS_placeListCreate(SOUND_HANDLE_MAX);
    table->handles = (AUD::EVENTmanager::HANDLE_BASE *)RS_memAlloc(SOUND_HANDLE_MAX * sizeof(AUD::EVENTmanager::HANDLE_BASE), 0);
    RS_eventManagerAddHandler(event_manager, RS_soundsOnEvent);
    return table;
}

// Adds what an event plays. If there is something for this name already, that stays.
void RS_soundEventTableAdd(SoundEventTable *table, const char *event_name, const SoundEvent *event)
{
    int place = RS_placeListTake(table->places);

    if (place != NAME_TABLE_NONE) {
        if (RS_nameTableAdd(&table->names, event_name, place) != NAME_TABLE_NONE)
            table->items[place] = *event;
        else
            RS_placeListGiveBack(table->places, place);
    }
}

// Forgets what the events play.
void RS_soundEventTableClear(SoundEventTable *table)
{
    RS_placeListClear(table->places);
    RS_nameTableClear(&table->names);
}

// Memory for a sound that goes on, or 0 if there is none left.
AUD::EVENTmanager::HANDLE_BASE *RS_soundEventTableTakeHandle(SoundEventTable *table)
{
    int place = RS_placeListTake(table->handle_places);

    if (place == NAME_TABLE_NONE)
        return 0;
    else
        return &table->handles[place];
}

// The operator delete of the sounds that go on: gives their memory back.
void RS_soundHandleDelete(void *handle)
{
    RS_soundEventTableFreeHandle(sound_event_table, (AUD::EVENTmanager::HANDLE_BASE *)handle);
}

// Gives the memory of a sound back.
void RS_soundEventTableFreeHandle(SoundEventTable *table, AUD::EVENTmanager::HANDLE_BASE *handle)
{
    u16 place = handle - table->handles;

    RS_placeListGiveBack(table->handle_places, place);
}

// Updates all sounds that go on. One can end while it is updated, so the next one is looked up first.
void RS_soundEventTableUpdate(SoundEventTable *table, float seconds)
{
    int i = RS_placeListFirst(table->handle_places);

    while (i != NAME_TABLE_NONE) {
        int next = RS_placeListNext(table->handle_places, i);

        table->handles[i].RS_update(seconds);
        i = next;
    }
}

// The sounds hear of an event: the handler for the event manager.
int RS_soundsOnEvent(const char *event_name, int action, const EffectPlace *place)
{
    return RS_soundEventTableOnEvent(sound_event_table, event_name, action, place);
}

// Finds the first sound of an event: RS_soundEventTableFindFirstSound for sound_event_table.
SND_FXID RS_soundEventFindFirstSound(const char *event_name)
{
    return RS_soundEventTableFindFirstSound(sound_event_table, event_name);
}

// Finds the first sound of an event. Returns SOUND_NO_ID if it isn't in the table, or has music.
SND_FXID RS_soundEventTableFindFirstSound(SoundEventTable *table, const char *event_name)
{
    int i = RS_nameTableFind(&table->names, event_name);

    if (i != NAME_TABLE_NONE) {
        SoundEvent *event = &table->items[i];

        if (event->is_sound)
            return event->RS_getSounds()->effect->fxid;
    }
    return SOUND_NO_ID;
}

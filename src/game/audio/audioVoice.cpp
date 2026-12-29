// The speech: AUD::STREAM_MGR plays it, and VoiceQueue has what waits. Also the classes OBJtrooperCharacter and OBJtychoCharacter.

class type_info;
#pragma implementation "STREAM_MGR"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJtychoCharacter"

#include "audio/audio.h"
#include "audio/events.h"
#include "audio/voice_directory.h"
#include "audio/voice_stream.h"
#include "characters/character.h"
#include "data/data_manager.h"
#include "number_formats.h"
#include "globals.h"
#include "hud/captions.h"
#include "hud/hud.h"
#include "menus/level_select.h"
#include "objects/object_search.h"
#include "console.h"
#include "player/player.h"

enum { SPEECH_NAME_SIZE = 10 };

#define COUNT(names) (sizeof(names) / sizeof((names)[0]))

// What troopers say when Global_800A0908::has_other_enemy_speech is set.
static const char other_trooper_names[10][SPEECH_NAME_SIZE] = {"ST300G028", "ST300G031", "ST300G038", "ST300G40", "ST300G057", "ST300G129", "ST300G019",
    "ST300G025", "ST300G024", "ST300G020"};

// UNUSED, like unused_trooper_names: the choice for them in RS_speechPlayForCharacter is always 0.
static const char unused_other_trooper_names[8][SPEECH_NAME_SIZE] = {"ST300G009", "ST300G001", "ST300G004", "ST300G005", "ST300G002", "ST300G151",
    "ST300G150", "ST300G029"};

// What they say else.
static const char trooper_names[7][SPEECH_NAME_SIZE] = {"ST300G003", "ST300G032", "ST300G059", "ST300G130", "ST300G015", "ST300G026", "ST300G031"};

// UNUSED, see above
static const char unused_trooper_names[7][SPEECH_NAME_SIZE] = {"ST300G027", "ST300G126", "ST300G154", "ST300G155", "ST300G125", "ST300G001", "ST300G003"};

// SPEECH_KIND_REBEL and SPEECH_KIND_TYCHO
static const char rebel_names[7][SPEECH_NAME_SIZE] = {"RS1BH009", "RS1BH024", "RS1BH027", "RS1BH028", "RS1BH035", "RS1BH038", "RS1BH055"};
static const char tycho_names[4][SPEECH_NAME_SIZE] = {"RW318004", "RW318005", "TYOL2062", "TYOW5026"};

// SPEECH_KIND_PLAYER: Leia, Luke, Wedge and Han
static const char leia_names[3][SPEECH_NAME_SIZE] = {"LEABH042", "LEABH043", "LEABH044"};
static const char luke_names[4][SPEECH_NAME_SIZE] = {"LUK18027", "LUK18029", "LUK18030", "LUK18031"};
static const char wedge_names[3][SPEECH_NAME_SIZE] = {"WEDW5219", "WEDW5217", "WEDL1151"};
static const char han_names[2][SPEECH_NAME_SIZE] = {"HANE2038", "HANE2037"};

// SPEECH_KIND_R2D2
static const char r2d2_names[3][SPEECH_NAME_SIZE] = {"R2D2_DIE1", "R2D2_DIE2", "R2D2_DIE3"};

extern "C" {

// MusyX has played some samples of a stream and wants to know how many new ones there are: as many, always. This moves the place where it plays, asks for more
// samples when there is room for them, and ends the stream when it has run dry.
u32 RS_speechStreamCallback(void *, u32 len1, void *, u32 len2, void *user)
{
    static FastCastSetup fast_cast;
    AUD::STREAM_MGR::STREAM *stream = (AUD::STREAM_MGR::STREAM *)user;

    fast_cast.RS_setUp();
    if (stream->voice_state != AUD::STREAM_MGR::STATE_FREE && stream->voice_state != AUD::STREAM_MGR::STATE_WAITS
        && stream->voice_state != AUD::STREAM_MGR::STATE_STOPS) {
        stream->play_position = (stream->play_position + len1 + len2) % AUD::STREAM_MGR::SAMPLE_COUNT;
        switch (stream->voice_state) {
        case AUD::STREAM_MGR::STATE_PLAYS:
            stream->free_count += len1 + len2;
            RS_speechStreamApplyVolume(stream);
            if (stream->free_count >= AUD::STREAM_MGR::ASK_COUNT)
                RS_vaudStreamRequestPacket(stream->RS_getBase());

            unsigned int left; // between here and where new ones go

            if (stream->play_position <= stream->write_position) {
                left = stream->write_position - stream->play_position;
            } else {
                left = stream->write_position + AUD::STREAM_MGR::SAMPLE_COUNT;
                left -= stream->play_position;
            }
            if (left <= AUD::STREAM_MGR::END_COUNT) {
                stream->voice_state = AUD::STREAM_MGR::STATE_RUNS_OUT;
                stream->RS_stopPlaying();
                RS_vaudStreamClose(stream->RS_getBase(), 0);
            }
            break;
        case AUD::STREAM_MGR::STATE_ENDS:
        case AUD::STREAM_MGR::STATE_RUNS_OUT:
            if (stream->free_count > 0) {
                stream->free_count -= len1 + len2;
                if (stream->free_count <= 0)
                    stream->RS_mute();
                else
                    RS_speechStreamApplyVolume(stream);
            } else if (stream->voice_state == AUD::STREAM_MGR::STATE_RUNS_OUT) {
                fn_7F648704(stream->stream);
                stream->is_playing = 0;
                RS_vaudStreamClose(stream->RS_getBase(), 0);
            }
            break;
        }
    }
    return len1 + len2;
}

// A stream has got new samples: copies them to MusyX's memory, in two parts if they go over the end of the ring. Only whole blocks of 32 bytes are taken.
// Returns how many bytes were used.
int AUD__STREAM_MGR__STREAM__RS_onSamples(AUD::STREAM_MGR::STREAM *stream, unsigned char **samples, unsigned int size, int, int is_last)
{
    size &= ~31;
    if (stream->voice_state == AUD::STREAM_MGR::STATE_STOPS || stream->voice_state == AUD::STREAM_MGR::STATE_RUNS_OUT) {
        RS_vaudStreamReleaseSampleBuffer(stream->RS_getBase());
        return size;
    }

    unsigned char *memory = samples[0]; // only one channel
    unsigned int count = size / sizeof(s16);
    unsigned int room;
    void *address;

    fn_7F64527C(stream->stream, &address);
    room = AUD::STREAM_MGR::SAMPLE_COUNT - stream->write_position;
    if (room >= count) {
        ARQPostRequest(&stream->transfers[0], (u32)stream, ARAM_DIR_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)memory,
                       (u32)address + stream->write_position * sizeof(s16), size, RS_speechStreamUploadCallback);
    } else {
        unsigned int first_size = room * sizeof(s16);

        ARQPostRequest(&stream->transfers[0], (u32)stream, ARAM_DIR_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)memory,
                       (u32)address + stream->write_position * sizeof(s16), first_size, 0);
        ARQPostRequest(&stream->transfers[1], (u32)stream, ARAM_DIR_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)memory + first_size, (u32)address, size - first_size, RS_speechStreamUploadCallback);
    }
    stream->is_transferring = 1;
    stream->write_position = (stream->write_position + count) % AUD::STREAM_MGR::SAMPLE_COUNT;
    if (stream->voice_state == AUD::STREAM_MGR::STATE_PLAYS)
        stream->free_count -= count;
    if (is_last) {
        unsigned int silence = RS_vaudStreamGetEndSilence(stream->RS_getBase());
        unsigned int left;

        if (stream->write_position > stream->play_position) {
            left = stream->write_position - stream->play_position - silence;
        } else {
            unsigned int all = stream->write_position + AUD::STREAM_MGR::SAMPLE_COUNT;

            all -= stream->play_position;
            left = all - silence;
        }
        stream->free_count = left;
        stream->voice_state = AUD::STREAM_MGR::STATE_ENDS;
    }
    return size;
}

// The last samples of a stream have arrived in MusyX's memory: starts to play it when there are enough, and asks for more while it fills up.
void AUD__STREAM_MGR__STREAM__RS_onRoom(AUD::STREAM_MGR::STREAM *stream)
{
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();
    RS_vaudStreamReleaseSampleBuffer(stream->RS_getBase());
    stream->is_transferring = 0;
    switch (stream->voice_state) {
    case AUD::STREAM_MGR::STATE_FILLS:
        if (stream->write_position >= AUD::STREAM_MGR::START_COUNT) {
            stream->voice_state = AUD::STREAM_MGR::STATE_PLAYS;
            stream->RS_startPlaying();
        }
        RS_vaudStreamRequestPacket(stream->RS_getBase());
        break;
    case AUD::STREAM_MGR::STATE_ENDS:
        stream->voice_state = AUD::STREAM_MGR::STATE_RUNS_OUT;
        if (!stream->is_playing)
            stream->RS_startPlaying();
        break;
    case AUD::STREAM_MGR::STATE_WAITS:
        stream->voice_state = AUD::STREAM_MGR::STATE_STOPS;
        RS_vaudStreamClose(stream->RS_getBase(), 0);
        break;
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
}

// Finds a stream that is free and gives it a handle that no other one has.
int RS_speechStreamsFindFree(AUD::STREAM_MGR *streams, AUD::STREAM_MGR::STREAM **stream)
{
    for (unsigned int i = 0; i < AUD::STREAM_MGR::STREAM_COUNT; i++) {
        if (!streams->streams[i].is_used) {
            int handle = streams->RS_newHandle();

            streams->streams[i].is_used = 1;
            streams->streams[i].handle = handle;
            *stream = &streams->streams[i];
            return handle;
        }
    }
    return AUD::STREAM_MGR::NO_HANDLE;
}

// Starts a piece of speech: finds its name in the list, a stream that is free, and the recording that is to be used. Then it reads from its place in the file with
// the speech.
int RS_speechStreamsStart(AUD::STREAM_MGR *streams, const char *name, int volume, int pan, int span, int filter, int speaker, int version)
{
    int entry;
    int high = speech_list->count;
    AUD::STREAM_MGR::STREAM *stream;
    int handle;

    // the names are in order
    if (high) {
        int low = 1;

        do {
            int middle = (low + high) >> 1;
            int order;

            entry = middle - 1;
            order = RS_stringCompareNoCase(name, speech_list->entries[entry].name);
            if (order == 0)
                goto found;
            if (order < 0)
                high = entry;
            else
                low = middle + 1;
        } while (low <= high);
    }
    return AUD::STREAM_MGR::NO_HANDLE;

found:
    streams->RS_lock();
    handle = RS_speechStreamsFindFree(streams, &stream);
    if (handle != AUD::STREAM_MGR::NO_HANDLE) {
        int number;
        unsigned char wanted;

        if (version == VOICE_ANY_VERSION) {
            for (unsigned int i = 0; i < streams->version_count; i++) {
                if (RS_gsysStrncmpNoCase(streams->versions[i].name, name, RS_gsysStrlen(streams->versions[i].name)) == 0) {
                    version = streams->versions[i].version;
                    break;
                }
            }
        }

        number = 0; // if there is no such recording
        if (version == VOICE_ANY_VERSION)
            wanted = speech_list->entries[entry].recordings->usual_version;
        else
            wanted = version;
        for (unsigned char i = 0;; i++) {
            if (speech_list->entries[entry].recordings->items[i].version == VOICE_ANY_VERSION)
                break;
            if (speech_list->entries[entry].recordings->items[i].version == wanted) {
                number = i;
                break;
            }
        }
        stream->speaker = speaker;
        stream->version = version;
        stream->volume = volume;
        stream->pan = pan;
        stream->span = span;
        stream->filter = filter;
        stream->has_place = 0;
        stream->auxa = 0;
        stream->auxb = 0;
        stream->RS_start(speech_list->RS_getRecording(entry, number)->position);
    }
    streams->RS_unlock();
    return handle;
}

// Starts a piece of speech at a place: how loud it is and from where it comes depends on the listener. RS_speechStreamsUpdatePlaces keeps that up to date.
int RS_speechStreamsStartAt(AUD::STREAM_MGR *streams, const char *name, const Vec3 *place, float max_distance, float curve, unsigned char max_volume, unsigned char min_volume,
                unsigned char auxa, unsigned char auxb, int speaker, int version)
{
    SND_FVECTOR way = {0.0f, 0.0f, 0.0f};
    SND_3DINFO info;
    int filter;
    int handle;

    streams->RS_lock();
    fn_7F655BE4(&info, (const SND_FVECTOR *)place, &way, max_distance, curve, max_volume, min_volume, 0);
    filter = RS_getFilter(&info);
    handle = RS_speechStreamsStart(streams, name, info.vol, info.pan, info.span, filter, speaker, version);
    if (handle != AUD::STREAM_MGR::NO_HANDLE) {
        int i = streams->RS_findStream(handle);

        streams->streams[i].has_place = 1;
        streams->streams[i].place.u.values[0] = place->u.values[0];
        streams->streams[i].place.u.values[1] = place->u.values[1];
        streams->streams[i].place.u.values[2] = place->u.values[2];
        streams->streams[i].min_volume = min_volume;
        streams->streams[i].max_volume = max_volume;
        streams->streams[i].curve = curve;
        streams->streams[i].max_distance = max_distance;
        streams->streams[i].auxa = auxa;
        streams->streams[i].auxb = auxb;
    }
    streams->RS_unlock();
    return handle;
}

// Works out again how loud each piece of speech with a place is, and from where it comes.
void RS_speechStreamsUpdatePlaces(AUD::STREAM_MGR *streams)
{
    for (unsigned int i = 0; i < AUD::STREAM_MGR::STREAM_COUNT; i++) {
        if (streams->streams[i].is_used && streams->streams[i].has_place)
            streams->streams[i].RS_updatePlace();
    }
}

// Stops what one speaker says.
void RS_speechStreamsStopSpeaker(AUD::STREAM_MGR *streams, int speaker)
{
    streams->RS_lock();
    for (unsigned int i = 0; i < AUD::STREAM_MGR::STREAM_COUNT; i++) {
        if (streams->streams[i].is_used && streams->streams[i].speaker == speaker)
            streams->streams[i].RS_stop();
    }
    streams->RS_unlock();
}

// Stops all speech.
void RS_speechStreamsStopAll(AUD::STREAM_MGR *streams)
{
    streams->RS_lock();
    for (unsigned int i = 0; i < AUD::STREAM_MGR::STREAM_COUNT; i++) {
        if (streams->streams[i].is_used)
            streams->streams[i].RS_stop();
    }
    streams->RS_unlock();
}

// The list of the speech has been read: turns the distances in it into addresses. The first time it makes the streams, too.
void RS_speechListOnRead(void *memory, unsigned int size, void *)
{
    VoiceDirectory *directory = (VoiceDirectory *)memory;

    for (unsigned int i = 0; i < directory->count; i++) {
        directory->entries[i].recordings = (VoiceRecordings *)((unsigned int)directory->entries[i].recordings + (unsigned int)directory);
        directory->entries[i].name = (const char *)((unsigned int)directory->entries[i].name + directory->names + (unsigned int)directory);
    }
    if (!speech_streams)
        new AUD::STREAM_MGR;
    RS_vmEvict(directory, size);
    speech_list = directory;
}

// Gets the speech ready: chooses the languages, takes memory for the largest of the lists of the speech, and reads the one of the language.
void RS_speechInit()
{
    unsigned int size;

    RS_updateCaptionLanguage();
    RS_updateSpeechLanguage();
    size = 0;
    // BUG: the last of the five lists is left out. It is no problem as long as it is not the largest one.
    for (unsigned int i = 0; i < VOICES_COM; i++) {
        unsigned int other = RS_gsysGetResourceSize(speech_list_names[i], 0, 0, 0);
        if (other > size)
            size = other;
    }
    speech_list_memory = RS_memAlloc(size, 1);
    speech_list = 0;
    speech_streams = 0;
    RS_speechReloadList();
}

// The language of the speech has changed: reads its list in the background.
void RS_speechReloadList()
{
    if (speech_list_memory) {
        RS_updateSpeechLanguage();
        speech_list = 0;
        RS_dataManReadInto(speech_list_memory, speech_list_names[speech_language], 0, 0, 0, 0, RS_speechListOnRead, 0);
    }
}

// Returns whether the speech is quiet after RS_speechEnd has stopped it: nothing plays any more, there is no list of the speech, or the developers'
// commentary is on. After two seconds it says so in any case, but nothing new can start until a later call finds that it is really quiet.
int RS_speechHasEnded()
{
    int is_quiet;

    if (!is_speech_ending)
        return 1;
    is_quiet = 0;
    if (!speech_list || is_commentary_on || !speech_streams->RS_isPlaying())
        is_quiet = 1;
    if (is_quiet)
        is_speech_ending = 0;
    else if ((double)(OSGetTick() - speech_end_tick) / OS_TIMER_CLOCK > 2.0)
        is_quiet = 1;
    return is_quiet;
}

// Now and then, not more often than every five seconds, lets somebody on the player's side who is near him say something. Returns whether one was near
// enough: in half of the cases he says nothing then (chance).
int RS_speechUpdateChatter(float seconds)
{
    chatter_time += seconds;
    if (chatter_time - last_chatter_time < 5.0f)
        return 0;
    if (RS_playerStateGet(&player_manager->entries[0].player->player_state) == PLAYER_IS_DESTROYED)
        return 0;

    const Vec3 *ear = (const Vec3 *)&RS_listenersGet(0)->pos; // MusyX has a vector type of its own
    ObjectIterator iterator;

    for (int handle = RS_objectIterFirst(GRP_AI_REBEL_GROUND, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        TrooperCharacter *trooper = dynamic_cast<TrooperCharacter *>(RS_handleToObject(handle));

        if (trooper) {
            // BUG: a dead one ends the search, so those behind him in the list say nothing.
            if (trooper->action == CHARACTER_IS_DEAD)
                return 0;

            Vec3 place = trooper->transform.position;

            if (RS_vec3Distance(&place, ear) < 10.0f) {
                CharacterSpeech speech;

                last_chatter_time = chatter_time;
                speech.kind = SPEECH_KIND_REBEL;
                speech.place = place;
                speech.chance = 50;
                speech.min_volume = 60;
                speech.max_volume = 127;
                speech.curve = 1.0f;
                speech.max_distance = 100.0f;
                speech.unk_20 = 0;
                speech.unk_24 = 255;
                RS_speechPlayForCharacter(&speech, 0);
                return 1;
            }
        }
    }
    return 0;
}

// A character says something: chooses one of the pieces of speech for this kind of character at random and plays it at his place. Troopers, rebels and Tycho never
// say the same twice in a row. R2-D2 is heard without a place, and the player's own character only if no other speech waits. Returns the handle of the
// speech, or -1, as always for R2-D2. is_certain: speech->chance does not matter.
int RS_speechPlayForCharacter(CharacterSpeech *speech, int is_certain)
{
    int result = AUD::STREAM_MGR::NO_HANDLE;

    if (RS_pauseIsOpenOrOpening() || RS_csServicesIsPlaying(&current_game->cutscenes))
        return AUD::STREAM_MGR::NO_HANDLE;
    if (is_certain)
        speech->chance = 100;
    if (RS_randIntMax(100) <= speech->chance) {
        unsigned char number;
        int is_unused = 0;
        unsigned char auxa = 0; // how much of it gets reverb
        int has_other_speech = current_game->has_other_enemy_speech;

        if (current_game->has_reverb || current_game->has_speech_reverb)
            auxa = 64;
        switch (speech->kind) {
        case SPEECH_KIND_TROOPER:
            if (current_game->has_trooper_speech) {
                if (has_other_speech) {
                    if (is_unused) {
                        number = RS_randIntMax(COUNT(unused_other_trooper_names) - 1);
                        if (number == last_unused_other_trooper_name)
                            number++;
                        if (number == COUNT(unused_other_trooper_names))
                            number = 0;
                        result = RS_playSpeech(unused_other_trooper_names[number], &speech->place, speech->max_distance, speech->curve,
                                               speech->max_volume, speech->min_volume, auxa, 0, 0, VOICE_ANY_VERSION);
                        last_unused_other_trooper_name = number;
                    } else {
                        number = RS_randIntMax(COUNT(other_trooper_names) - 1);
                        if (number == last_other_trooper_name)
                            number++;
                        if (number == COUNT(other_trooper_names))
                            number = 0;
                        result = RS_playSpeech(other_trooper_names[number], &speech->place, speech->max_distance, speech->curve,
                                               speech->max_volume, speech->min_volume, auxa, 0, 0, VOICE_ANY_VERSION);
                        last_other_trooper_name = number;
                    }
                } else {
                    if (is_unused) {
                        number = RS_randIntMax(COUNT(unused_trooper_names) - 1);
                        if (number == last_unused_trooper_name)
                            number++;
                        if (number == COUNT(unused_trooper_names))
                            number = 0;
                        result = RS_playSpeech(unused_trooper_names[number], &speech->place, speech->max_distance, speech->curve,
                                               speech->max_volume, speech->min_volume, auxa, 0, 0, VOICE_ANY_VERSION);
                        last_unused_trooper_name = number;
                    } else {
                        number = RS_randIntMax(COUNT(trooper_names) - 1);
                        if (number == last_trooper_name)
                            number++;
                        if (number == COUNT(trooper_names))
                            number = 0;
                        result = RS_playSpeech(trooper_names[number], &speech->place, speech->max_distance, speech->curve,
                                               speech->max_volume, speech->min_volume, auxa, 0, 0, VOICE_ANY_VERSION);
                        last_trooper_name = number;
                    }
                }
            }
            break;
        case SPEECH_KIND_REBEL:
            if (current_game->has_rebel_speech) {
                number = RS_randIntMax(COUNT(rebel_names) - 1);
                if (number == last_rebel_name)
                    number++;
                if (number == COUNT(rebel_names))
                    number = 0;
                result = RS_playSpeech(rebel_names[number], &speech->place, speech->max_distance, speech->curve,
                                       speech->max_volume, speech->min_volume, auxa, 0, 0, VOICE_ANY_VERSION);
                last_rebel_name = number;
            }
            break;
        case SPEECH_KIND_TYCHO:
            number = RS_randIntMax(COUNT(tycho_names) - 1);
            if (number == last_tycho_name)
                number++;
            if (number == COUNT(tycho_names))
                number = 0;
            result = RS_playSpeech(tycho_names[number], &speech->place, speech->max_distance, speech->curve,
                                   speech->max_volume, speech->min_volume, auxa, 0, 0, VOICE_ANY_VERSION);
            last_tycho_name = number;
            break;
        case SPEECH_KIND_R2D2:
            number = RS_randIntMax(COUNT(r2d2_names) - 1);
            RS_playSpeechWithoutPlace(r2d2_names[number], AUD::STREAM_MGR::MIDDLE, 0, AUD::STREAM_MGR::NO_FILTER, 0, VOICE_ANY_VERSION);
            break;
        case SPEECH_KIND_PLAYER:
            if (RS_isSpeechQueueEmpty()) {
                int type = RS_playerGetCraftType(0);

                if (type >= PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER && type <= PLAYER::PLAYER_TYPE_LUKE_RALLTIIR) {
                    number = RS_randIntMax(COUNT(luke_names) - 1);
                    result = RS_playSpeech(luke_names[number], &speech->place, speech->max_distance, speech->curve,
                                           speech->max_volume, speech->min_volume, auxa, 0, 1, 0);
                } else if (type == PLAYER::PLAYER_TYPE_HAN_ENDOR || type == PLAYER::PLAYER_TYPE_HAN_EMPIRE) {
                    number = RS_randIntMax(COUNT(han_names) - 1);
                    result = RS_playSpeech(han_names[number], &speech->place, speech->max_distance, speech->curve,
                                           speech->max_volume, speech->min_volume, auxa, 0, 1, 0);
                } else if (type == PLAYER::PLAYER_TYPE_WEDGE) {
                    number = RS_randIntMax(COUNT(wedge_names) - 1);
                    result = RS_playSpeech(wedge_names[number], &speech->place, speech->max_distance, speech->curve,
                                           speech->max_volume, speech->min_volume, auxa, 0, 1, 0);
                } else if (type == PLAYER::PLAYER_TYPE_LEIA_BESPIN) {
                    number = RS_randIntMax(COUNT(leia_names) - 1);
                    result = RS_playSpeech(leia_names[number], &speech->place, speech->max_distance, speech->curve,
                                           speech->max_volume, speech->min_volume, auxa, 0, 1, 0);
                }
            }
            break;
        }
    }
    return result;
}

}

// Destructor of a stream for speech: gives MusyX its own stream back.
AUD::STREAM_MGR::STREAM::~STREAM()
{
    fn_7F6479D8(stream);
    stream = SND_ID_ERROR;
}

extern "C" {

// The last samples of a stream are in MusyX's memory. An interrupt calls it.
void RS_speechStreamUploadCallback(ARQ_REQUEST *request)
{
    AUD::STREAM_MGR::STREAM *stream = (AUD::STREAM_MGR::STREAM *)request->owner;

    if (stream->voice_state != AUD::STREAM_MGR::STATE_FREE)
        RS_vaudStreamOnSamplesTaken(stream->RS_getBase());
}

// A packet has a caption in one of the languages: shows it if it is the language of the captions.
void AUD__STREAM_MGR__STREAM__RS_onText(AUD::STREAM_MGR::STREAM *stream, int language, float seconds, int length, const unsigned short *text)
{
    if (language == caption_language)
        RS_captionsAdd(&caption_queue, length, text, seconds, stream->speaker);
}

// Gives MusyX the filter and the volumes of a stream.
void RS_speechStreamApplyVolume(AUD::STREAM_MGR::STREAM *stream)
{
    fn_7F6474A4(stream->stream, stream->filter != AUD::STREAM_MGR::NO_FILTER ? 1 : 0, stream->filter);
    fn_7F646220(stream->stream, (unsigned char)((float)stream->volume * RS_soundVolumesGetSpeech(&sound_volumes)), stream->pan, stream->span, stream->auxa, stream->auxb);
}

// A stream has been closed: it is free again.
void AUD__STREAM_MGR__STREAM__RS_onClosed(AUD::STREAM_MGR::STREAM *stream)
{
    stream->RS_setFree();
}

// The disc can't be read: ends a stream.
void AUD__STREAM_MGR__STREAM__RS_onReadError(AUD::STREAM_MGR::STREAM *stream)
{
    int were_enabled = OSDisableInterrupts();

    if (stream->is_playing)
        stream->RS_stopPlaying();
    if (stream->is_transferring)
        RS_vaudStreamReleaseSampleBuffer(stream->RS_getBase());
    stream->RS_setFree();
    OSRestoreInterrupts(were_enabled);
}

// Forgets which recordings are to be used.
void RS_speechStreamsClearVersions(AUD::STREAM_MGR *streams)
{
    streams->RS_clearVersions();
}

// Once in a frame: a character may say something, what waits goes on, and speech with a place is heard from there.
void RS_speechUpdate(float seconds)
{
    if (current_game->has_rebel_speech)
        RS_speechUpdateChatter(seconds);
    if (speech_list) {
        RS_speechQueueUpdate(&speech_queue, seconds);
        RS_speechStreamsUpdatePlaces(speech_streams);
    }
}

}

// Whether a stream still has the handle.
static inline int RS_isHandleUsed(AUD::STREAM_MGR *streams, int handle)
{
    int is_used = 0;

    streams->RS_lock();
    int index = streams->RS_findStream(handle);
    if (index != -1)
        is_used = streams->streams[index].is_used;
    streams->RS_unlock();
    return is_used;
}

extern "C" {

// Updates the speech that waits, once in a frame: when what plays is over, it lets the music and the effects become loud again. After its delay the next one starts, and
// makes them quieter; the developers' commentary more so.
inline void RS_speechQueueUpdate(VoiceQueue *queue, float seconds)
{
    if (queue->handle != AUD::STREAM_MGR::NO_HANDLE) {
        if (RS_isHandleUsed(speech_streams, queue->handle))
            return;
        queue->handle = AUD::STREAM_MGR::NO_HANDLE;
        RS_soundVolumesSetDuringSpeech(&sound_volumes, 1.0f, 1.0f, 0.5f);
    }

    queue->delay -= seconds;
    if (queue->delay <= 0.0f) {
        queue->delay = 0.0f;
        if (queue->first != queue->end) {
            queue->handle = RS_speechPlay(queue->items[queue->first].name, queue->items[queue->first].pan, 0, AUD::STREAM_MGR::NO_FILTER,
                                         queue->items[queue->first].speaker, VOICE_ANY_VERSION);
            queue->delay = queue->items[queue->first].delay;
            queue->first = (queue->first + 1) % VOICE_QUEUE_SIZE;
            if (queue->handle != AUD::STREAM_MGR::NO_HANDLE) {
                if (!is_commentary_on)
                    RS_soundVolumesSetDuringSpeech(&sound_volumes, 0.6f, 0.7f, 0.3f);
                else
                    RS_soundVolumesSetDuringSpeech(&sound_volumes, 0.4f, 0.4f, 0.3f);
            } else {
                queue->delay = 0.0f;
            }
        }
    }
}

// Starts a piece of speech without a place, at full volume.
int RS_speechPlay(const char *name, int pan, int span, int filter, int speaker, int version)
{
    return RS_playSpeechWithoutPlace(name, pan, span, filter, speaker, version);
}

// Stops all speech and takes its captions away.
void RS_speechStop()
{
    RS_stopSpeech();
}

// Stops what one speaker says and takes his captions away.
void RS_speechStopSpeaker(int speaker)
{
    if (speech_list) {
        RS_speechStreamsStopSpeaker(speech_streams, speaker);
        RS_captionsRemoveByHandle(&caption_queue, speaker);
    }
}

// Returns whether somebody speaks.
int RS_speechIsPlaying()
{
    if (speech_list)
        return speech_streams->RS_isPlaying();
    return 0;
}

// Returns whether one speaker speaks.
int RS_speechIsSpeakerPlaying(int speaker)
{
    if (speech_list)
        return speech_streams->RS_isSpeaking(speaker);
    return 0;
}

// Ends all speech, also what waits, and notes the time: RS_speechHasEnded tells when it is quiet. Not while the developers' commentary plays.
void RS_speechEnd()
{
    if (speech_list && !is_commentary_on) {
        speech_end_tick = OSGetTick();
        is_speech_ending = 1;
        RS_speechQueueClear();
        RS_stopSpeech();
    }
}

// These speakers must be silent from now on, until it is called with 0: what they are to say is not taken by RS_speechQueueAdd.
void RS_speechSetMuted(const int *speakers, int count)
{
    if (speech_list)
        speech_queue.RS_setMuted(speakers, count);
}

// Lets somebody say something after what waits already, with a pause before the next one. Returns 0 if he is one of those who must be silent, or if there is no room.
int RS_speechQueueAdd(const char *name, int pan, int speaker, int, float delay)
{
    if (!speech_list)
        RS_debugPrint("STREAMDIR NULL");
    if (speech_list && !is_speech_ending)
        return speech_queue.RS_add(name, pan, speaker, delay);
    return 0;
}

// Forgets what waits and belongs to one speaker; the others move up.
void RS_speechQueueRemoveSpeaker(int speaker)
{
    if (speech_list)
        speech_queue.RS_removeSpeaker(speaker);
}

// Forgets everything that waits.
void RS_speechQueueClear()
{
    if (speech_list)
        speech_queue.RS_clear();
}

// Returns whether something of one speaker waits.
int RS_speechQueueHasSpeaker(int speaker)
{
    if (speech_list)
        return speech_queue.RS_hasSpeaker(speaker);
    return 0;
}

// Sets which recording is used of the pieces of speech whose names begin with this one.
void RS_speechSetVersion(const char *name, int version)
{
    if (speech_list)
        speech_streams->RS_setVersion(name, version);
}

// Forgets which recordings are to be used, if there is any speech.
void RS_speechClearVersions()
{
    if (speech_list)
        speech_streams->RS_clearVersions();
}

}

template struct OBJtrooperCharacter<WPNgenericTrooper, OBJcharacterType1>;
template struct OBJtychoCharacter<TrooperCharacter>;

extern "C" {

// Gives what a player does now, PLAYER_...
int RS_playerStateGet(PlayerStates *state)
{
    return state->state;
}

}

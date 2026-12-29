#ifndef VOICE_DIRECTORY_H
#define VOICE_DIRECTORY_H

// The list of all pieces of speech ("audio/voiceDir_..."), and the ones that wait until those before them are over.

#include "hud/captions.h"
#include "main/game_state.h"
#include "audio/narrator.h"
#include "shading/texts.h"
#include "audio/voice_stream.h"

// One of the recordings of a piece of speech. This struct and the next one are packed.
struct VoiceRecording {
    unsigned char version;
    unsigned char unk_1[2];
    unsigned int position; // in the file with the speech
    unsigned int unk_7;
} __attribute__((packed));

enum { VOICE_ANY_VERSION = 255 }; // the usual one; also the end of VoiceRecordings::items

struct VoiceRecordings {
    unsigned char usual_version;
    VoiceRecording items[1]; // as many as there are: VOICE_ANY_VERSION ends them
} __attribute__((packed));

struct VoiceEntry {
    VoiceRecordings *recordings; // in the file: the distance from its start
    const char *name; // in the file: the distance from VoiceDirectory::names
};

struct VoiceDirectory {
    unsigned int names; // where the names begin
    unsigned int unk_4[2];
    unsigned int count;
    VoiceEntry entries[1]; // by name; the real length is count

    const VoiceRecording *RS_getRecording(int entry, int number) const { return &entries[entry].recordings->items[number]; }
};

// The languages of the speech.
enum { VOICES_ENGLISH = 0, VOICES_GERMAN = 1, VOICES_FRENCH = 2, VOICES_JAPANESE = 3, VOICES_COM = 4 /* the developers' commentary, by its file's name */ };

// The languages of the captions in the file with the speech: in another order than LANGUAGE_... in texts.h.
enum { VOICE_TEXTS_ENGLISH = 0, VOICE_TEXTS_JAPANESE = 1, VOICE_TEXTS_GERMAN = 2, VOICE_TEXTS_SPANISH = 3, VOICE_TEXTS_FRENCH = 4, VOICE_TEXTS_ITALIAN = 5 };

enum { VOICE_QUEUE_SIZE = 16 };

// Something that somebody will say as soon as those before him are ready.
struct QueuedVoice {
    const char *name;
    unsigned char pan;
    int speaker;
    float delay; // the pause after it, in seconds
};

struct VoiceQueue {
    unsigned char first;
    unsigned char end;
    unsigned char muted_count;
    int muted[8]; // who must be silent
    int handle; // of what is spoken now, or -1
    float delay; // before the next one
    QueuedVoice items[VOICE_QUEUE_SIZE]; // as a ring

    int RS_isEmpty() const { return first == end; }

    void RS_clear()
    {
        first = end = 0;
        delay = 0.0f;
    }

    void RS_setMuted(const int *speakers, int count)
    {
        if (count == 0 || !speakers) {
            muted_count = 0;
        } else {
            muted_count = count;
            RS_memCopy(muted, speakers, count * sizeof(int));
        }
    }

    // Adds something at the end; returns 0 if there is no room, or if the speaker must be silent.
    int RS_add(const char *name, int pan, int speaker, float delay)
    {
        for (unsigned char i = 0; i < muted_count; i++) {
            if (muted[i] == speaker)
                return 0;
        }

        unsigned char next = (end + 1) % VOICE_QUEUE_SIZE;

        if (next == first)
            return 0;
        items[end].name = name;
        items[end].pan = pan;
        items[end].speaker = speaker;
        items[end].delay = delay;
        end = next;
        return 1;
    }

    // Takes out what belongs to a speaker; the others move up.
    void RS_removeSpeaker(int speaker)
    {
        unsigned char to = first;

        for (unsigned char from = first; from != end; from = (from + 1) & (VOICE_QUEUE_SIZE - 1)) {
            if (items[from].speaker != speaker) {
                items[to] = items[from];
                to = (to + 1) & (VOICE_QUEUE_SIZE - 1);
            }
        }
        end = to;
    }

    int RS_hasSpeaker(int speaker) const
    {
        for (unsigned char i = first; i != end; i = (i + 1) & (VOICE_QUEUE_SIZE - 1)) {
            if (items[i].speaker == speaker)
                return 1;
        }
        return 0;
    }
};

extern "C" {

extern const char *speech_file_names[5]; // the files with the speech, for each language
extern const char *speech_list_names[5]; // and with their lists
extern VoiceQueue speech_queue;
extern void *speech_list_memory; // room for the list
extern VoiceDirectory *speech_list; // 0 until it has been read
extern unsigned char is_speech_ending; // the speech is being stopped: nothing new starts
extern float last_chatter_time; // RS_speechUpdateChatter: when somebody spoke last, and the time now, in seconds
extern float chatter_time;
// RS_speechPlayForCharacter: the numbers of the names that were chosen last, for each of its tables
extern unsigned char last_unused_other_trooper_name;
extern unsigned char last_unused_trooper_name;
extern unsigned char last_trooper_name;
extern unsigned char last_other_trooper_name;
extern unsigned char last_rebel_name;
extern unsigned char last_tycho_name;
extern unsigned int speech_end_tick; // when RS_speechEnd was called, by OSGetTick
extern int speech_language; // the language of the speech, a VOICES_...
extern int caption_language; // the language of the captions, a VOICE_TEXTS_...

void RS_speechListOnRead(void *memory, unsigned int size, void *user); // the list has been read
int RS_speechUpdateChatter(float seconds); // now and then lets a rebel near the player say something; returns whether one was near enough
int RS_speechPlay(const char *name, int pan, int span, int filter, int speaker, int version); // plays a piece of speech without a place; returns its handle, or -1
void RS_speechQueueUpdate(VoiceQueue *queue, float seconds); // starts the next one when it is time

}

inline int RS_isSpeechQueueEmpty() { return speech_list ? speech_queue.RS_isEmpty() : 1; }

// The body of RS_speechPlay, which RS_speechPlayForCharacter has in it as well.
inline int RS_playSpeechWithoutPlace(const char *name, int pan, int span, int filter, int speaker, int version)
{
    if (speech_list && !is_speech_ending)
        return RS_speechStreamsStart(speech_streams, name, 127, pan, span, filter, speaker, version);
    return AUD::STREAM_MGR::NO_HANDLE;
}

// Plays a piece of speech at a place. Returns its handle, or -1.
inline int RS_playSpeech(const char *name, const Vec3 *place, float max_distance, float curve, unsigned char max_volume, unsigned char min_volume, unsigned char auxa,
                         unsigned char auxb, int speaker, int version)
{
    if (speech_list && !is_speech_ending)
        return RS_speechStreamsStartAt(speech_streams, name, place, max_distance, curve, max_volume, min_volume, auxa, auxb, speaker, version);
    return AUD::STREAM_MGR::NO_HANDLE;
}

// The body of RS_speechStop, which RS_speechEnd has in it as well.
inline void RS_stopSpeech()
{
    if (speech_list) {
        RS_speechStreamsStopAll(speech_streams);
        RS_captionsRemoveAll(&caption_queue);
    }
}

// Takes the language of the captions from the settings.
inline void RS_updateCaptionLanguage()
{
    switch (RS_gamehubGetLanguage(SETTING_CAPTIONS)) {
    case LANGUAGE_US_ENGLISH:
    case LANGUAGE_ENGLISH:
        caption_language = VOICE_TEXTS_ENGLISH;
        break;
    case LANGUAGE_GERMAN:
        caption_language = VOICE_TEXTS_GERMAN;
        break;
    case LANGUAGE_SPANISH:
        caption_language = VOICE_TEXTS_SPANISH;
        break;
    case LANGUAGE_FRENCH:
        caption_language = VOICE_TEXTS_FRENCH;
        break;
    case LANGUAGE_ITALIAN:
        caption_language = VOICE_TEXTS_ITALIAN;
        break;
    case LANGUAGE_JAPANESE:
        caption_language = VOICE_TEXTS_JAPANESE;
        break;
    }
}

// Starts to read from this place.
inline void AUD::STREAM_MGR::STREAM::RS_start(unsigned int position)
{
    voice_state = STATE_FILLS;
    play_position = 0;
    write_position = 0;
    free_count = 0;
    is_playing = 0;
    is_transferring = 0;
    RS_updateCaptionLanguage();
    RS_vaudStreamStart(this, speech_file_names[speech_language], position, 0, 0);
}

// Takes the language of the speech from the settings. There is none in Spanish and Italian: these get the English one.
inline void RS_updateSpeechLanguage()
{
    switch (RS_gamehubGetLanguage(SETTING_SPEECH)) {
    case LANGUAGE_US_ENGLISH:
    case LANGUAGE_ENGLISH:
        speech_language = VOICES_ENGLISH;
        break;
    case LANGUAGE_GERMAN:
        speech_language = VOICES_GERMAN;
        break;
    case LANGUAGE_SPANISH:
        speech_language = VOICES_ENGLISH;
        break;
    case LANGUAGE_FRENCH:
        speech_language = VOICES_FRENCH;
        break;
    case LANGUAGE_ITALIAN:
        speech_language = VOICES_ENGLISH;
        break;
    case LANGUAGE_JAPANESE:
        speech_language = VOICES_JAPANESE;
        break;
    case LANGUAGE_COMMENTARY:
        speech_language = VOICES_COM;
        break;
    }
}

#endif

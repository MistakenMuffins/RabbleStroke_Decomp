#ifndef VOICE_STREAM_H
#define VOICE_STREAM_H

// Speech that is read from one large file on the disc ("rogue3/r3voice_...vdy") while it plays.
//
// VAUDSTREAMbase reads and unpacks: the disc's thread fills the blocks of a DiscRing, and a thread of the streams' own unpacks packet after packet, which is
// Vorbis, and hands the samples to the class that is derived from it. AUD::STREAM_MGR::STREAM gives them to MusyX.

#include "sound_hardware.h"
#include "system/disc_file.h"
#include "system/memory_heap.h"
#include "models/model.h"
#include "sound_library.h"
#include "player/player_config.h"
#include "system/disc_thread.h"
#include "math/vector.h"

struct VAUDSTREAMbase;

// ---- What is read ----

typedef void (*RingReadDone)(int result, int number); // result: READ_EVENT_DONE, or READ_EVENT_DISC_ERROR; number: DiscRing::number

#define RING_ONLY_WAITS 0xffffffff // DiscRing::waiting_size: nobody wants bytes, only to know when the disc is ready
// What DiscRing::RS_stop returns.
enum {
    RING_IDLE = 0, // the disc reads nothing for it
    RING_TELLS = 1, // it reads a block; done will be called
    RING_READS = 2 // it reads a block, and somebody waits for bytes: done won't be called, but the function that he has given
};

// A part of a file on its way through a ring of blocks: the disc fills one while another one is emptied. Threads and interrupts share it.
struct DiscRing {
    unsigned int block_count;
    unsigned int block_size;
    unsigned char **blocks;
    volatile unsigned int read_block; // what is used next
    volatile unsigned int write_block; // what is filled next
    volatile unsigned int read_position; // in read_block
    volatile int is_last; // nothing more is asked for
    DVDFileInfo *volatile file;
    volatile int number; // VAUDSTREAMbase::number
    volatile unsigned int file_position;
    int error; // of the last block
    volatile int handle; // of the request for the disc's thread
    volatile int priority;
    volatile int is_reading;
    void *volatile waiting_memory; // who asked for more than there is gets it here as soon as it has been read; 0: nobody
    volatile unsigned int waiting_size;
    volatile RingReadDone waiting_done;
    void (*release)(void *memory);

    DiscRing(unsigned int count, unsigned int size, int priority, void *(*allocate)(unsigned int size), void (*release)(void *memory))
    {
        block_count = count;
        block_size = size;
        blocks = (unsigned char **)allocate(block_count * sizeof(unsigned char *));
        for (unsigned int i = 0; i < block_count; i++)
            blocks[i] = (unsigned char *)allocate(block_size);
        this->release = release;
        write_block = 0;
        read_block = 0;
        read_position = 0;
        file_position = 0;
        waiting_memory = 0;
        is_reading = 0;
        this->priority = priority;
        is_last = 0;
        file = 0;
        handle = 0;
        error = 0;
    }

    ~DiscRing()
    {
        for (unsigned int i = 0; i < block_count; i++)
            release(blocks[i]);
        release(blocks);
    }

    // Starts anew with another file.
    void RS_start(DVDFileInfo *file, unsigned int position, int number)
    {
        int were_enabled = OSDisableInterrupts();
        file_position = position;
        write_block = 0;
        read_block = 0;
        read_position = 0;
        this->file = file;
        this->number = number;
        is_last = 0;
        error = 0;
        OSRestoreInterrupts(were_enabled);
    }

    // How many bytes can be taken now.
    unsigned int RS_getAvailable()
    {
        unsigned int read = read_block;
        unsigned int write = write_block;
        unsigned int size;

        if (read <= write)
            size = write - read;
        else
            size = block_count - read + write;
        size = size * block_size - read_position;
        return size;
    }

    // Stops reading. done is called when the disc is ready with the last block, if nobody waits for bytes already.
    int RS_stop(RingReadDone done)
    {
        int result;
        int were_enabled = OSDisableInterrupts();
        if (is_reading && !waiting_memory) {
            waiting_size = RING_ONLY_WAITS;
            waiting_memory = blocks[0];
            waiting_done = done;
            result = RING_TELLS;
        } else {
            result = is_reading ? RING_READS : RING_IDLE;
        }
        is_last = 1;
        OSRestoreInterrupts(were_enabled);
        return result;
    }

    // Takes bytes out of the blocks. They have to be there.
    void RS_take(unsigned char *memory, unsigned int size, RingReadDone done, int number)
    {
        while (size) {
            unsigned int left = block_size - read_position;

            if (left <= size) {
                RS_memCopy(memory, blocks[read_block] + read_position, left);
                size -= left;
                memory += left;
                read_position = 0;
                read_block = (read_block + 1) % block_count;
            } else {
                RS_memCopy(memory, blocks[read_block] + read_position, size);
                read_position += size;
                size = 0;
            }
        }
        done(error, number);
    }
};

// ---- What the file has ----

// What every part of the file starts with.
struct VoiceChunk {
    int tag; // four letters
    unsigned int size; // with this
    int unk_8;
};

struct VoiceInfo {
    unsigned int frequency;
    unsigned char channels;
    unsigned char unk_5;
    unsigned short size; // of this; what the decoder of Vorbis needs to start is behind it
    int unk_8;
    int decoder_block_size;
    int unk_10;
    unsigned int packet_count;
};

// The first packet
struct VoiceStart {
    VoiceChunk chunk;
    int unk_c;
    VoiceChunk info_chunk;
    VoiceInfo info;
};

struct VoiceSamples {
    int unk_0;
    unsigned short size; // of this; the samples are behind it
};

// A chunk with the tag "SUBT": the text of what is said
struct VoiceText {
    VoiceChunk chunk;
    float seconds;
    int length;
    // the text is behind it
};

// The others. More chunks can come behind the one with the samples.
struct VoicePacket {
    VoiceChunk chunk;
    unsigned char unk_c[32 - 12];
    VoiceChunk samples_chunk;
    VoiceSamples samples;

    // A chunk behind the samples. Where it is comes from the sizes in the file, so it is known at run time only, as in L3Dobject::RS_getAddress (level_data.h).
    const VoiceText *RS_getText(unsigned int distance) const { return (const VoiceText *)(distance + (unsigned int)this); }
};

// ---- Memory that the streams share ----

enum { STREAM_BUFFER_WAITERS = 8, STREAM_NO_OWNER = -1 };

// Only one stream at a time has it; the others wait for it.
struct StreamBuffer {
    unsigned char *memory;
    unsigned int used_size; // 0: nobody has asked for the memory yet
    unsigned int size;
    int owner; // VAUDSTREAMbase::number, or STREAM_NO_OWNER
    void (*callbacks[STREAM_BUFFER_WAITERS])(StreamBuffer *buffer, VAUDSTREAMbase *stream); // called when it is their turn; the first one that came is at the end
    int waiting_numbers[STREAM_BUFFER_WAITERS];
    VAUDSTREAMbase *waiting[STREAM_BUFFER_WAITERS];
    int waiting_count;

    StreamBuffer(unsigned int size)
    {
        this->size = size;
        used_size = 0;
        owner = STREAM_NO_OWNER;
        waiting_count = 0;
        memory = (unsigned char *)RS_memAlloc(size, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    }

    // Takes it if nobody has it. Returns whether that worked.
    int RS_take(int number)
    {
        int is_taken;
        int were_enabled = OSDisableInterrupts();
        OSDisableScheduler();
        if (owner != STREAM_NO_OWNER) {
            is_taken = 0;
        } else {
            owner = number;
            is_taken = 1;
        }
        OSEnableScheduler();
        OSRestoreInterrupts(were_enabled);
        return is_taken;
    }

    // Takes it now or when it is this one's turn, and calls callback then. Without callback it doesn't wait for its turn.
    void RS_waitFor(int number, void (*callback)(StreamBuffer *buffer, VAUDSTREAMbase *stream), VAUDSTREAMbase *stream)
    {
        int were_enabled = OSDisableInterrupts();
        OSDisableScheduler();
        if (owner != STREAM_NO_OWNER) {
            if (callback) {
                waiting_count++;
                callbacks[STREAM_BUFFER_WAITERS - waiting_count] = callback;
                waiting[STREAM_BUFFER_WAITERS - waiting_count] = stream;
                waiting_numbers[STREAM_BUFFER_WAITERS - waiting_count] = number;
            }
        } else {
            owner = number;
            if (callback)
                callback(this, stream);
        }
        OSEnableScheduler();
        OSRestoreInterrupts(were_enabled);
    }

    // Its memory, if it has so much; else 0.
    unsigned char *RS_getMemory(unsigned int wanted)
    {
        if (wanted > size)
            return 0;
        used_size = wanted;
        return memory;
    }

    // The memory that somebody has asked for already.
    unsigned char *RS_getUsedMemory() { return used_size ? memory : 0; }

    // The same, and how much it is.
    unsigned char *RS_getUsedMemory(unsigned int *size)
    {
        *size = used_size;
        return RS_getUsedMemory();
    }

    // Takes it away from its owner and gives it to the one who came last. number: UNUSED.
    void RS_release(int number)
    {
        int were_enabled = OSDisableInterrupts();
        OSDisableScheduler();
        owner = STREAM_NO_OWNER;
        if (waiting_count) {
            int index = STREAM_BUFFER_WAITERS - waiting_count;
            waiting_count--;
            owner = waiting_numbers[index];
            callbacks[index](this, waiting[index]);
        }
        OSEnableScheduler();
        OSRestoreInterrupts(were_enabled);
    }
};

enum { STREAM_PACKET_BUFFERS = 2, STREAM_NO_BUFFER = 255 };

// ---- A stream ----

// What the streams' thread is told.
#define STREAM_MESSAGE_NEXT 0xffff0000    // the next packet is wanted
#define STREAM_MESSAGE_START 0xffff0001
#define STREAM_MESSAGE_ROOM 0xffff0002    // the samples of the last packet have been taken
#define STREAM_MESSAGE_READ 0xffff0003    // the ring has delivered
#define STREAM_MESSAGE_ERROR 0xffff0004   // the disc can't be read
#define STREAM_MESSAGE_STOP 0xffff0005

struct StreamMessage {
    int number; // VAUDSTREAMbase::number
    unsigned int command; // STREAM_MESSAGE_...
};

enum { STREAM_MAX_CHANNELS = 2, STREAM_HEADER_SIZE = 32, STREAM_CHANNEL_SIZE = 0x8000 /* bytes */, STREAM_DECODER_MEMORY = 153600 };

// VAUDSTREAMbase::state.
enum {
    STREAM_READS_START = 0,
    STREAM_READS_INFO = 1,
    STREAM_READS_PACKET = 2,
    STREAM_HAS_PACKET = 3, // it has unpacked one, and waits until the next one is wanted
    STREAM_ENDED = 4,
    STREAM_STOPS_START = 5, // stopped in one of the first three; it is closed when the ring has delivered
    STREAM_WAITS_FOR_DISC = 6, // stopped; the same
    STREAM_OPENS_DECODER = 7,
    STREAM_OPENS_AND_WAITS = 8, // stopped meanwhile, and the disc still reads
    STREAM_OPENS_AND_ENDS = 9, // stopped meanwhile
    STREAM_UNPACKS = 10,
    STREAM_WAITS_FOR_MEMORY = 11, // for the samples
    STREAM_UNPACKS_AND_WAITS = 12, // as 8 and 9
    STREAM_UNPACKS_AND_ENDS = 13
};

struct VAUDSTREAMbase {
    StreamMessage start_message; // each kind has its own place, so that one can't overwrite another
    StreamMessage stop_message;
    StreamMessage room_message;
    StreamMessage next_message;
    StreamMessage read_message;
    VAUDSTREAMbase *next;
    VAUDSTREAMbase *prev;
    DiscRing ring;
    DVDFileInfo file;
    volatile int is_open;
    volatile int unk_b8; // only set to 0
    volatile unsigned int position; // in the file
    volatile unsigned char buffer; // which of stream_packet_buffers it has, or STREAM_NO_BUFFER
    unsigned char next_header[STREAM_HEADER_SIZE]; // of the packet that comes next: it is read together with the one before
    unsigned int packet_count;
    unsigned int packet; // how many of them have been asked for
    volatile int number; // another one each time it starts; -1: none
    volatile int state;
    void *decoder; // for Vorbis
    unsigned int sample_bytes; // how much is in the buffer for the samples, for each channel
    volatile unsigned int rest_bytes; // how much of it nobody wanted yet
    unsigned char rest[STREAM_MAX_CHANNELS][32]; // and what that is
    volatile int is_busy; // with a packet
    volatile unsigned int packet_size;
    volatile int is_delivering; // RS_onSamples runs
    volatile int is_asked_again; // RS_vaudStreamRequestPacket was called meanwhile
    void (*callback)(StreamBuffer *buffer, VAUDSTREAMbase *stream); // is called when it has a buffer for a packet
    unsigned int frequency;
    unsigned char channels; // in the file
    unsigned char used_channels; // of these: at most STREAM_MAX_CHANNELS

    VAUDSTREAMbase(unsigned int block_size, unsigned int block_count, int priority) NAMED(VAUDSTREAMbase__ctor);

    // Gets samples; returns how many bytes of them it has used, for each channel.
    virtual int RS_onSamples(unsigned char **samples, unsigned int size, int channels, int is_last) = 0;
    virtual void RS_onClosed() = 0; // it has been closed
    virtual void RS_onReadError() = 0; // the disc can't be read
    virtual void RS_onText(int index, float seconds, int length, const unsigned short *text); // the packet has a text. index: its language, VOICE_TEXTS_... (voice_directory.h)
    virtual void RS_onRoom() = 0; // STREAM_MESSAGE_ROOM has come
    virtual ~VAUDSTREAMbase();

    // These are used by several functions of the thread.
    void RS_releaseBuffer();
    void RS_close();
    void RS_askForPacket(); // the same as RS_vaudStreamRequestPacket
};

namespace AUD {

struct STREAM_MGR {
    // How far a stream is.
    enum {
        STATE_FREE = 0,
        STATE_FILLS = 1, // nothing is heard until there is enough
        STATE_PLAYS = 2,
        STATE_ENDS = 3, // the last samples are on their way to MusyX's memory
        STATE_RUNS_OUT = 4, // they are there
        STATE_WAITS = 5, // it has been stopped, but samples are still on their way
        STATE_STOPS = 6
    };

    enum {
        SAMPLE_COUNT = 32000, // that MusyX has room for, as a ring
        START_COUNT = 8000, // it starts to play when so many are there
        ASK_COUNT = 4000, // and asks for more when there is room for so many
        END_COUNT = 2000, // it has run dry when no more are left
        NORMAL_FREQUENCY = 16000,
        MIDDLE = 64, // for pan
        NO_FILTER = -1,
        NO_HANDLE = -1
    };

    // Plays one piece of speech.
    struct STREAM : protected VAUDSTREAMbase {
        ARQ_REQUEST transfers[2]; // to MusyX's memory; two if it goes over the end of the ring
        volatile int voice_state; // STATE_...
        volatile int is_playing;
        volatile int is_transferring;
        volatile unsigned int play_position; // in samples
        volatile unsigned int write_position;
        volatile int free_count; // STATE_PLAYS: how many samples have been played since then, less those that came meanwhile; later: how many are left
        volatile int is_used;
        int handle;
        unsigned int stream; // MusyX's number for it
        int unk_1c4;
        int speaker;
        int version; // which recording was asked for, or VOICE_ANY_VERSION
        volatile unsigned char volume;
        unsigned char pan;
        unsigned char span; // between front and back
        int filter; // the frequency of a filter, for a voice that is far away, or NO_FILTER
        unsigned char auxa; // these two: how much of it goes to MusyX's two effects; the first one is reverb
        unsigned char auxb;
        int has_place; // the volume and the sides come from the listener
        Vec3 place;
        unsigned char min_volume;
        unsigned char max_volume;
        float curve;
        float max_distance;

        STREAM();
        virtual int RS_onSamples(unsigned char **samples, unsigned int size, int channels, int is_last);
        virtual void RS_onClosed();
        virtual void RS_onReadError();
        virtual void RS_onText(int index, float seconds, int length, const unsigned short *text);
        virtual void RS_onRoom();
        virtual ~STREAM();

        void RS_mute() { fn_7F646220(stream, 0, MIDDLE, 0, 0, 0); }

        void RS_stopPlaying()
        {
            RS_mute();
            fn_7F648704(stream);
            is_playing = 0;
        }

        // The part of the stream that reads and unpacks.
        VAUDSTREAMbase *RS_getBase() { return this; }

        void RS_setFree()
        {
            voice_state = STATE_FREE;
            handle = NO_HANDLE;
            is_used = 0;
        }

        void RS_start(unsigned int position); // voice_directory.h
        void RS_updatePlace();
        void RS_startPlaying();
        void RS_stop();
    };

    enum { STREAM_COUNT = 1, VERSION_COUNT = 32 };

    // Which recording of a piece of speech is to be used.
    struct Version {
        char name[12];
        int version;
    };

    STREAM streams[STREAM_COUNT];
    int next_handle;
    int were_enabled; // the interrupts, before the first lock
    int lock_count;
    Version versions[VERSION_COUNT];
    unsigned int version_count;

    STREAM_MGR();

    void RS_clearVersions() { version_count = 0; }

    // Of the pieces of speech whose names begin with this one. BUG: it doesn't look whether there is room for another name.
    void RS_setVersion(const char *name, int version)
    {
        for (unsigned int i = 0; i < version_count; i++) {
            if (RS_stringCompareNoCase(name, versions[i].name) == 0) {
                versions[i].version = version;
                return;
            }
        }
        RS_gsysStrncpy(versions[version_count].name, name, sizeof(versions[0].name));
        versions[version_count].name[sizeof(versions[0].name) - 1] = 0;
        versions[version_count++].version = version;
    }

    // Nobody else changes the streams until the last RS_unlock.
    void RS_lock()
    {
        if (++lock_count == 1)
            were_enabled = OSDisableInterrupts();
    }
    void RS_unlock()
    {
        if (--lock_count == 0)
            OSRestoreInterrupts(were_enabled);
    }

    // Which stream has the handle; -1: none.
    int RS_findStream(int handle) const
    {
        for (unsigned int i = 0; i < STREAM_COUNT; i++) {
            if (streams[i].is_used && handle == streams[i].handle)
                return i;
        }
        return -1;
    }

    int RS_isUsed(unsigned int i) const { return streams[i].is_used; }

    int RS_isPlaying()
    {
        RS_lock();
        for (unsigned int i = 0; i < STREAM_COUNT; i++) {
            if (RS_isUsed(i)) {
                RS_unlock();
                return 1;
            }
        }
        RS_unlock();
        return 0;
    }

    int RS_isSpeaking(int speaker)
    {
        RS_lock();
        for (unsigned int i = 0; i < STREAM_COUNT; i++) {
            if (RS_isUsed(i) && streams[i].speaker == speaker) {
                RS_unlock();
                return 1;
            }
        }
        RS_unlock();
        return 0;
    }

    // A handle that no stream has.
    int RS_newHandle()
    {
        int handle;
        unsigned int i;

        do {
            handle = next_handle++;
            if (handle == NO_HANDLE)
                handle = next_handle++;
            for (i = 0; i < STREAM_COUNT; i++) {
                if (streams[i].is_used && streams[i].handle == handle)
                    break;
            }
        } while (i != STREAM_COUNT);
        return handle;
    }
};

}

extern "C" {

extern StreamBuffer *stream_packet_buffers[STREAM_PACKET_BUFFERS]; // for packets
extern StreamBuffer *stream_sample_buffer; // for samples: STREAM_CHANNEL_SIZE for each channel
extern Thread *stream_thread; // the streams' own
extern int next_stream_number; // the next number for a stream
extern VAUDSTREAMbase *all_vaud_streams; // all of them
extern AUD::STREAM_MGR *speech_streams; // is made when the list of the speech has been loaded for the first time

// DiscRing
void RS_discRingStart(DiscRing *ring, const void *start, unsigned int size); // copies what is known of the file already into it, and reads the rest of that block
void RS_discRingOnBlockRead(DiscRing *ring, int result, int handle); // a block has been read
int RS_discRingReadBlock(DiscRing *ring); // reads the next block, if there is room; returns 0 if the disc's thread doesn't take the request
int RS_discRingRequest(DiscRing *ring, unsigned char *memory, unsigned int size, RingReadDone done, int is_last); // gives the next bytes, now or later; returns 0 if that fails
void RS_discRingReadCallback(int result, int handle); // the disc's thread calls it
void RS_discRingDeliver(DiscRing *ring, unsigned char *memory, unsigned int size, RingReadDone done, int number); // takes bytes that are there
void *RS_vaudStreamAlloc(unsigned int size); // these two: the memory of streams
void RS_vaudStreamFree(void *memory);

// VAUDSTREAMbase
void RS_vaudStreamsInit(); // makes the shared memory and starts the thread
int RS_vaudStreamTakePacketBuffer(VAUDSTREAMbase *stream, void (*callback)(StreamBuffer *buffer, VAUDSTREAMbase *stream)); // waits for a buffer for a packet; returns whether there was one
void RS_vaudStreamCloseNow(VAUDSTREAMbase *stream); // closes it
void RS_vaudStreamThread(void *argument); // the thread
int RS_vaudStreamReadPacket(VAUDSTREAMbase *stream); // reads the next packet; returns 0 if there is none
void RS_vaudStreamOnDataRead(VAUDSTREAMbase *stream); // goes on with what the ring has delivered
void RS_vaudStreamUnpackPacket(VAUDSTREAMbase *stream); // unpacks a packet
void RS_vaudStreamOnBuffer(StreamBuffer *buffer, VAUDSTREAMbase *stream); // it is its turn to have a buffer for a packet
void RS_vaudStreamStart(VAUDSTREAMbase *stream, const char *file_name, unsigned int position, const void *start, unsigned int start_size); // starts to read. start: what is known of it already
void RS_vaudStreamReadHeader(StreamBuffer *buffer, VAUDSTREAMbase *stream); // reads the header of the file
void RS_vaudStreamClose(VAUDSTREAMbase *stream, int is_now); // closes it; is_now 0: the thread does it
void RS_vaudStreamReset(VAUDSTREAMbase *stream); // it reads nothing
int RS_vaudStreamRequestPacket(VAUDSTREAMbase *stream); // asks for the next packet; returns 0 if it is busy
void RS_vaudStreamOnPacketBuffer(StreamBuffer *buffer, VAUDSTREAMbase *stream); // reads the next packet behind its header
void RS_vaudStreamOnRingRead(int result, int number); // the ring has delivered to a stream
void RS_vaudStreamTellThread(VAUDSTREAMbase *stream, int result); // tells the thread
void RS_vaudStreamOnSampleBuffer(StreamBuffer *buffer, VAUDSTREAMbase *stream); // RS_vaudStreamUnpackPacket, when it is its turn to have the buffer for samples
int RS_vaudStreamGetEndSilence(VAUDSTREAMbase *stream); // how many samples at the end of a stream are left out when it is worked out how long it still plays: half of the silence there
void RS_vaudStreamReleaseSampleBuffer(VAUDSTREAMbase *stream); // doesn't need the buffer for samples any more
int RS_vaudStreamVorbisCallback(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user); // these two add unpacked samples; return 0 if there is no room
int RS_vaudStreamAddSamples(VAUDSTREAMbase *stream, unsigned int channel_count, s16 *const *samples, unsigned int count);
void RS_vaudStreamOnSamplesTaken(VAUDSTREAMbase *stream); // its samples have been taken

// AUD::STREAM_MGR
u32 RS_speechStreamCallback(void *buffer1, u32 len1, void *buffer2, u32 len2, void *user); // MusyX has played so many samples
int RS_speechStreamsFindFree(AUD::STREAM_MGR *streams, AUD::STREAM_MGR::STREAM **stream); // finds a stream that is free; returns its handle, or NO_HANDLE
// Starts a piece of speech; returns the handle, or NO_HANDLE. With a place, the volume, the side and the filter come from the listener.
int RS_speechStreamsStart(AUD::STREAM_MGR *streams, const char *name, int volume, int pan, int span, int filter, int speaker, int version);
int AUD__STREAM_MGR__STREAM__RS_onSamples(AUD::STREAM_MGR::STREAM *stream, unsigned char **samples, unsigned int size, int channels, int is_last);
int RS_speechStreamsStartAt(AUD::STREAM_MGR *streams, const char *name, const Vec3 *place, float max_distance, float curve, unsigned char max_volume, unsigned char min_volume,
                unsigned char auxa, unsigned char auxb, int speaker, int version);
void RS_speechStreamsUpdatePlaces(AUD::STREAM_MGR *streams); // updates how those with a place are heard
void RS_speechStreamsStopSpeaker(AUD::STREAM_MGR *streams, int speaker); // stops what one speaker says
void RS_speechStreamsStopAll(AUD::STREAM_MGR *streams); // stops everything
void RS_speechStreamUploadCallback(ARQ_REQUEST *request); // samples have arrived in MusyX's memory
void RS_speechStreamApplyVolume(AUD::STREAM_MGR::STREAM *stream); // gives MusyX the volumes
void RS_speechStreamsClearVersions(AUD::STREAM_MGR *streams); // forgets which recordings are to be used

}

inline void VAUDSTREAMbase::RS_releaseBuffer()
{
    int were_enabled = OSDisableInterrupts();
    int index = buffer;

    buffer = STREAM_NO_BUFFER;
    stream_packet_buffers[index]->RS_release(number);
    OSRestoreInterrupts(were_enabled);
}

inline void VAUDSTREAMbase::RS_close()
{
    int still_open = 0;

    DVDClose(&file);
    is_open = still_open;
    RS_onClosed();
    RS_vaudStreamReset(this);
}

inline void VAUDSTREAMbase::RS_askForPacket()
{
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();
    if (is_delivering) {
        is_asked_again = 1;
    } else if (!is_busy) {
        is_busy = 1;
        next_message.number = number;
        next_message.command = STREAM_MESSAGE_NEXT;
        RS_gsysSendMsgThread(stream_thread, &next_message, 0);
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
}

// The stream with a number, or 0.
inline VAUDSTREAMbase *RS_findStream(int number)
{
    for (VAUDSTREAMbase *stream = all_vaud_streams; stream; stream = stream->next) {
        if (stream->number == number)
            return stream;
    }
    return 0;
}

inline void AUD::STREAM_MGR::STREAM::RS_startPlaying()
{
    is_playing = 1;
    fn_7F646E3C(stream, frequency);
    RS_speechStreamApplyVolume(this);
    fn_7F6480AC(stream);
}

inline void AUD::STREAM_MGR::STREAM::RS_stop()
{
    int were_enabled = OSDisableInterrupts();
    if (is_used && voice_state != STATE_FREE && voice_state != STATE_WAITS && voice_state != STATE_STOPS) {
        if (voice_state != STATE_FILLS && is_playing)
            RS_stopPlaying();
        if (is_transferring) {
            voice_state = STATE_WAITS;
        } else {
            voice_state = STATE_STOPS;
            RS_vaudStreamClose(this, 0);
        }
    }
    OSRestoreInterrupts(were_enabled);
}

inline AUD::STREAM_MGR::STREAM::STREAM() : VAUDSTREAMbase(8192, 4, 100), is_used(0)
{
    stream = fn_7F645A7C(119, 0, SAMPLE_COUNT, NORMAL_FREQUENCY, 0, MIDDLE, 0, 0, 0, 0, SND_STREAM_COPIES_ITSELF | SND_STREAM_INACTIVE, RS_speechStreamCallback, this, 0);
    voice_state = STATE_FREE;
}

inline AUD::STREAM_MGR::STREAM_MGR()
{
    speech_streams = this;
    RS_vaudStreamsInit();
    next_handle = 0;
    lock_count = 0;
    RS_speechStreamsClearVersions(this);
}

// The filter for a voice at this place. SND_3DINFO::unk_06 was worked out for SND_PITCH_MAX as the normal frequency, the streams have NORMAL_FREQUENCY.
inline int RS_getFilter(const SND_3DINFO *info)
{
    return (unsigned int)(info->unk_06 * ((float)AUD::STREAM_MGR::NORMAL_FREQUENCY / (float)SND_PITCH_MAX));
}

// Works out again how loud it is and from where it comes: the listener has moved.
inline void AUD::STREAM_MGR::STREAM::RS_updatePlace()
{
    SND_FVECTOR way = {0.0f, 0.0f, 0.0f};
    SND_3DINFO info;
    int new_filter;

    fn_7F655BE4(&info, (const SND_FVECTOR *)&place, &way, max_distance, curve, max_volume, min_volume, 0);
    new_filter = RS_getFilter(&info);
    volume = info.vol;
    pan = info.pan;
    span = info.span;
    filter = new_filter;
}

#endif

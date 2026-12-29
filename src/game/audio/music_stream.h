#ifndef MUSIC_STREAM_H
#define MUSIC_STREAM_H

// Music that is read from the disc while it plays. It has two sides, the left and the right one. A song of MusyX plays a virtual sample for each,
// whose buffer the stream fills.

#include "sound_hardware.h"
#include "audio/audio.h"
#include "audio/music.h"
#include "sound_library.h"
#include "audio/voice_stream.h"

namespace AUD {

struct VAUDSTREAMmusic : VAUDSTREAMbase {
    // How far it is, as AUD::STREAM_MGR's.
    enum {
        STATE_FREE = 0,
        STATE_HAS_ONE_SIDE = 1, // MusyX has not started the other one yet
        STATE_PLAYS = 2,
        STATE_ENDS = 3, // the last samples are on their way to MusyX's memory
        STATE_RUNS_OUT = 4, // they are there
        STATE_WAITS = 5, // it has been stopped, but samples are still on their way
        STATE_STOPS = 6 // the streams' thread has to close it
    };

    enum {
        SAMPLE_COUNT = 32000, // that MusyX has room for, as a ring
        ASK_COUNT = 500, // it asks for more when there is room for so many
        START_FREE_COUNT = 9000, // free_count at the start. It is more than ASK_COUNT, so that the stream asks at once
        END_COUNT = 250, // it stops when fewer are left
        SIDE_COUNT = 2
    };

    struct Side {
        volatile u16 instance; // MusyX's number for the virtual sample
        volatile SND_SEQID sequence; // the song, the same for both sides
        volatile int is_over; // MusyX has been told that nothing more comes
    };

    // The beginning of the music, which is in memory already: it is played while the disc delivers the rest.
    struct Start {
        unsigned int size;
        unsigned char bytes[1]; // size of them
    };

    Side sides[SIDE_COUNT];
    int music_state; // STATE_...
    SpeechStreamFile stream_file;
    Start *start; // MusyX gives it with the left side
    ARQ_REQUEST transfers[SIDE_COUNT][2]; // to MusyX's memory; two if it goes over the end of the ring
    volatile int is_transferring;
    volatile unsigned int write_position; // in samples
    volatile unsigned int play_position;
    volatile int free_count; // STATE_PLAYS: how much room there is; then how many samples are left

    VAUDSTREAMmusic() : VAUDSTREAMbase(16384, 4, 101)
    {
        is_transferring = 0;
        write_position = 0;
        play_position = 0;
        music_state = STATE_FREE;
        free_count = 0;
    }
    virtual int RS_onSamples(unsigned char **samples, unsigned int size, int channels, int is_last) NAMED(AUD__VAUDSTREAMmusic__RS_onSamples);
    virtual void RS_onClosed() NAMED(AUD__VAUDSTREAMmusic__RS_onClosed);
    virtual void RS_onReadError() NAMED(AUD__VAUDSTREAMmusic__RS_onReadError);
    virtual void RS_onRoom() NAMED(AUD__VAUDSTREAMmusic__RS_onRoom);
    virtual ~VAUDSTREAMmusic();

    bool RS_isFree() const NAMED(AUD__VAUDSTREAMmusic__RS_isFree); // whether it has nothing to do

    // Whether it has the first side of this music, and waits for the other one.
    bool RS_waitsFor(const SpeechStreamFile *file, SND_SEQID sequence) const
    {
        bool result = false;

        if (music_state == STATE_HAS_ONE_SIDE && file->left == stream_file.left && file->right == stream_file.right
            && (sides[0].sequence == sequence || sides[1].sequence == sequence))
            result = true;
        return result;
    }

    // Whether one of its sides is this virtual sample.
    bool RS_hasInstance(u16 instance) const
    {
        bool result = false;

        if (!RS_isFree() && (sides[0].instance == instance || sides[1].instance == instance))
            result = true;
        return result;
    }

    // How many samples have been written, but not played.
    unsigned int RS_getDistance()
    {
        if (write_position >= play_position)
            return write_position - play_position;
        unsigned int end = write_position + SAMPLE_COUNT;
        return end - play_position;
    }

    // After MusyX has been told that nothing more comes.
    void RS_stop()
    {
        if (is_transferring) {
            music_state = STATE_WAITS;
        } else {
            music_state = STATE_STOPS;
            RS_vaudStreamClose(this, 0);
        }
    }
};

}

enum { MUSIC_STREAM_COUNT = 3 };

extern "C" {

extern AUD::VAUDSTREAMmusic *music_streams[MUSIC_STREAM_COUNT];

void RS_musicStreamUploadCallback(ARQ_REQUEST *request); // samples have arrived in MusyX's memory
u32 RS_musicStreamOnSample(AUD::VAUDSTREAMmusic *stream, u8 reason, const SND_VIRTUALSAMPLE_INFO *info, const SpeechStreamFile *file); // RS_musicStreamsSampleCallback for one stream
u32 RS_musicStreamsSampleCallback(u8 reason, const SND_VIRTUALSAMPLE_INFO *info); // MusyX calls it: a virtual sample starts, needs more, or ends

}

#endif

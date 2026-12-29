class type_info;
#pragma implementation "VAUDSTREAMmusic"

#include "audio/music_stream.h"
#include "number_formats.h"

// Takes samples for the music: copies them into the buffers that MusyX has for its two sides, in two parts if they go over the end of the ring. If the last ones are still
// on their way, these are lost, and what was at their place in the ring stays there. Returns how many bytes of them it has used, for each side.
int AUD::VAUDSTREAMmusic::RS_onSamples(unsigned char **samples, unsigned int size, int, int is_last)
{
    int were_enabled = OSDisableInterrupts();

    size &= ~31;
    if (music_state == STATE_STOPS) {
        RS_vaudStreamReleaseSampleBuffer(this);
    } else {
        unsigned int count = size / sizeof(s16);

        if (is_transferring) {
            RS_vaudStreamReleaseSampleBuffer(this);
        } else {
            unsigned int room = SAMPLE_COUNT - write_position; // up to the end of the ring

            if (room >= count) {
                void *buffers[SIDE_COUNT];

                if (fn_7F652B48(sides[0].instance, &buffers[0]) && fn_7F652B48(sides[1].instance, &buffers[1])) {
                    for (unsigned int i = 0; i < SIDE_COUNT; i++) {
                        unsigned char *data = samples[i];

                        ARQPostRequest(&transfers[i][0], (u32)this, ARAM_DIR_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)data,
                                       (u32)buffers[i] + write_position * sizeof(s16), size, i == 1 ? RS_musicStreamUploadCallback : 0);
                    }
                    is_transferring = 1;
                }
            } else {
                void *buffers[SIDE_COUNT];

                if (fn_7F652B48(sides[0].instance, &buffers[0]) && fn_7F652B48(sides[1].instance, &buffers[1])) {
                    unsigned int first_size = room << 1; // in bytes, like the next one
                    unsigned int second_size = size - first_size;

                    for (unsigned int i = 0; i < SIDE_COUNT; i++) {
                        unsigned char *data = samples[i];

                        ARQPostRequest(&transfers[i][0], (u32)this, ARAM_DIR_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)data,
                                       (u32)buffers[i] + write_position * sizeof(s16), first_size, 0);
                        ARQPostRequest(&transfers[i][1], (u32)this, ARAM_DIR_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (u32)data + first_size, (u32)buffers[i],
                                       second_size, i == 1 ? RS_musicStreamUploadCallback : 0);
                    }
                    is_transferring = 1;
                }
            }
            if (!is_transferring)
                RS_vaudStreamReleaseSampleBuffer(this);
        }

        write_position = (write_position + count) % SAMPLE_COUNT;
        if (is_last) {
            int silence = RS_vaudStreamGetEndSilence(this) * 2;
            int left;

            if (write_position >= play_position) {
                left = write_position - play_position - silence;
            } else {
                unsigned int end = write_position + SAMPLE_COUNT;
                left = end - play_position - silence;
            }
            free_count = left;
            music_state = is_transferring ? STATE_ENDS : STATE_RUNS_OUT;
        } else {
            free_count -= count;
            if (free_count >= ASK_COUNT)
                RS_vaudStreamRequestPacket(this);
        }
    }
    OSRestoreInterrupts(were_enabled);
    return size;
}

extern "C" {

// What a stream does when MusyX starts, plays or ends one of its two sides. It reads from the disc once both have started. When it ends, each side is told how many of its
// samples still count. Returns 0 for a side that starts, and for one that plays how many samples have been played.
u32 RS_musicStreamOnSample(AUD::VAUDSTREAMmusic *stream, u8 reason, const SND_VIRTUALSAMPLE_INFO *info, const SpeechStreamFile *file)
{
    typedef AUD::VAUDSTREAMmusic Music;
    u32 result = 0;

    if (reason == SND_VIRTUALSAMPLE_REASON_INIT) {
        if (stream->music_state == Music::STATE_FREE) {
            stream->stream_file = *file;
            if (info->data.extraData) { // only the left side has it
                stream->sides[0].instance = info->instID;
                stream->sides[0].sequence = info->seqId;
                stream->sides[1].instance = (u16)-1; // none yet
                stream->sides[1].sequence = SND_ID_ERROR;
                stream->start = (Music::Start *)info->data.extraData;
            } else {
                stream->sides[0].instance = (u16)-1; // none yet
                stream->sides[0].sequence = SND_ID_ERROR;
                stream->sides[1].instance = info->instID;
                stream->sides[1].sequence = info->seqId;
                stream->start = 0;
            }
            stream->is_transferring = 0;
            stream->play_position = 0;
            stream->write_position = 0;
            stream->free_count = Music::START_FREE_COUNT;
            stream->sides[0].is_over = 0;
            stream->sides[1].is_over = 0;
            stream->music_state = Music::STATE_HAS_ONE_SIDE;
        } else {
            if (info->data.extraData) {
                stream->sides[0].instance = info->instID;
                stream->sides[0].sequence = info->seqId;
                stream->start = (Music::Start *)info->data.extraData;
            } else {
                stream->sides[1].instance = info->instID;
                stream->sides[1].sequence = info->seqId;
            }
            stream->music_state = Music::STATE_PLAYS;
            RS_vaudStreamStart(stream, stream->stream_file.path, stream->stream_file.left->position, stream->start->bytes, stream->start->size);
        }
    } else {
        switch (reason) {
        case SND_VIRTUALSAMPLE_REASON_UPDATE: {
            int count = info->data.update.len1 + info->data.update.len2;

            if (stream->sides[0].instance == info->instID) {
                stream->play_position = (stream->play_position + count) % Music::SAMPLE_COUNT;
                switch (stream->music_state) {
                case Music::STATE_PLAYS:
                    stream->free_count += count;
                    if (stream->free_count >= Music::ASK_COUNT)
                        RS_vaudStreamRequestPacket(stream);
                    if (stream->RS_getDistance() < Music::END_COUNT) { // the disc was too slow
                        fn_7F652A74(stream->sides[0].instance, 0, 0);
                        stream->sides[0].is_over = 1;
                        fn_7F652A74(stream->sides[1].instance, 0, 0);
                        stream->sides[1].is_over = 1;
                        RS_musicOnSongFailed(stream->sides[0].sequence);
                        stream->RS_stop();
                    }
                    break;
                case Music::STATE_ENDS:
                case Music::STATE_RUNS_OUT:
                    if (stream->free_count >= 0) {
                        stream->free_count -= count;
                        if (stream->free_count <= 0) {
                            count += stream->free_count;
                            fn_7F652A74(stream->sides[0].instance, 1, count);
                            stream->sides[0].is_over = 1;
                            if (stream->sides[1].is_over)
                                stream->RS_stop();
                        }
                    }
                    break;
                case Music::STATE_HAS_ONE_SIDE: // the other side has not started
                    fn_7F652A74(stream->sides[0].instance, 0, 0);
                    RS_musicOnSongFailed(stream->sides[0].sequence);
                    stream->music_state = Music::STATE_FREE;
                    break;
                case Music::STATE_WAITS:
                case Music::STATE_STOPS:
                    break;
                }
            } else {
                switch (stream->music_state) {
                case Music::STATE_ENDS:
                case Music::STATE_RUNS_OUT:
                    if (stream->sides[0].is_over) {
                        count += stream->free_count;
                        fn_7F652A74(stream->sides[1].instance, 1, count);
                        stream->sides[1].is_over = 1;
                        stream->RS_stop();
                    } else if (stream->free_count < count) {
                        count = stream->free_count;
                        fn_7F652A74(stream->sides[1].instance, 1, count);
                        stream->sides[1].is_over = 1;
                    }
                    break;
                case Music::STATE_HAS_ONE_SIDE: // as above
                    fn_7F652A74(stream->sides[1].instance, 0, 0);
                    RS_musicOnSongFailed(stream->sides[1].sequence);
                    stream->music_state = Music::STATE_FREE;
                    break;
                case Music::STATE_WAITS:
                case Music::STATE_STOPS:
                    break;
                }
            }
            result = count;
            break;
        }

        case SND_VIRTUALSAMPLE_REASON_SAMPLEFREE:
            int state = stream->music_state;
            if (state == Music::STATE_WAITS || state == Music::STATE_STOPS)
                return 0;
            stream->RS_stop();
            break;
        }
    }
    return result;
}

// MusyX calls this for the virtual samples of the music: finds the stream that a sample belongs to, or a free one for a new sample, and lets it do the rest. Without a
// free stream it returns 1, so that MusyX does not play the sample, and the song counts as failed.
u32 RS_musicStreamsSampleCallback(u8 reason, const SND_VIRTUALSAMPLE_INFO *info)
{
    static FastCastSetup setup;
    setup.RS_setUp();

    u32 result = 0;

    if (reason == SND_VIRTUALSAMPLE_REASON_INIT) {
        const SpeechStreamFile *file = RS_audioFindSpeech(info->smpID);
        unsigned int i;

        for (i = 0; i < MUSIC_STREAM_COUNT; i++) {
            if (music_streams[i]->RS_waitsFor(file, info->seqId)) {
                result = RS_musicStreamOnSample(music_streams[i], reason, info, file);
                break;
            }
        }
        if (i == MUSIC_STREAM_COUNT) {
            for (i = 0; i < MUSIC_STREAM_COUNT; i++) {
                if (music_streams[i]->music_state == AUD::VAUDSTREAMmusic::STATE_FREE) {
                    result = RS_musicStreamOnSample(music_streams[i], reason, info, file);
                    break;
                }
            }
            if (i == MUSIC_STREAM_COUNT) {
                RS_musicOnSongFailed(info->seqId);
                result = 1;
            }
        }
    } else {
        for (unsigned int i = 0; i < MUSIC_STREAM_COUNT; i++) {
            if (music_streams[i]->RS_hasInstance(info->instID)) {
                result = RS_musicStreamOnSample(music_streams[i], reason, info, 0);
                break;
            }
        }
    }
    return result;
}

}

// Whether a stream for music has nothing to do.
bool AUD::VAUDSTREAMmusic::RS_isFree() const
{
    return music_state == STATE_FREE;
}

// Destructor of a stream for music: it has nothing to do beside its base class's.
AUD::VAUDSTREAMmusic::~VAUDSTREAMmusic()
{
}

extern "C" {

// Samples of the music have arrived in MusyX's memory: tells the stream.
void RS_musicStreamUploadCallback(ARQ_REQUEST *request)
{
    RS_vaudStreamOnSamplesTaken((VAUDSTREAMbase *)request->owner);
}

}

// The samples have arrived in MusyX's memory: gives the buffer that they were in back, and goes on with the end if they were the last ones.
void AUD::VAUDSTREAMmusic::RS_onRoom()
{
    int were_enabled = OSDisableInterrupts();
    OSDisableScheduler();

    is_transferring = 0;
    RS_vaudStreamReleaseSampleBuffer(this);
    switch (music_state) {
    case STATE_ENDS:
        music_state = STATE_RUNS_OUT;
        break;
    case STATE_WAITS:
        music_state = STATE_STOPS;
        RS_vaudStreamClose(this, 0);
        break;
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
}

// The file has been closed: the stream is free for other music.
void AUD::VAUDSTREAMmusic::RS_onClosed()
{
    music_state = STATE_FREE;
}

// The disc can't be read: the song has failed, and both of its virtual samples end.
void AUD::VAUDSTREAMmusic::RS_onReadError()
{
    RS_musicOnSongFailed(sides[0].sequence);
    fn_7F652A74(sides[0].instance, 0, 0);
    fn_7F652A74(sides[1].instance, 0, 0);
    if (is_transferring)
        RS_vaudStreamReleaseSampleBuffer(this);
    music_state = STATE_FREE;
}

extern "C" {

// Makes the streams for music, with the buffers that MusyX has for them. Returns whether there was room for these.
int RS_musicStreamsInit()
{
    if (sndVirtualSampleAllocateBuffers(MUSIC_STREAM_COUNT * AUD::VAUDSTREAMmusic::SIDE_COUNT, AUD::VAUDSTREAMmusic::SAMPLE_COUNT, SND_VIRTUALSAMPLE_PCM)) {
        for (unsigned int i = 0; i < MUSIC_STREAM_COUNT; i++)
            music_streams[i] = new AUD::VAUDSTREAMmusic;
        sndVirtualSampleSetCallback(RS_musicStreamsSampleCallback);
        return 1;
    }
    return 0;
}

}

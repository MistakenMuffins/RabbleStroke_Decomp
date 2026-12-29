class type_info;
#pragma implementation "VAUDSTREAMbase"

#include "audio/voice_stream.h"
#include "movie_library.h"
#include "number_formats.h"
#include "models/model.h"
#include "movie/video.h"
#include "system/memory_heap.h"

enum {
    STREAM_PACKET_MEMORY = 0x4000, // how much there is for a packet with its header
    STREAM_SILENCE = 1344 // so many samples of silence follow the last ones of a stream
};

extern "C" {

// Copies the start of a file, which is in memory already, into the ring. If the last block is not full then, the disc reads the rest of it. What does not fit into the ring
// is left out.
void RS_discRingStart(DiscRing *ring, const void *start, unsigned int size)
{
    const unsigned char *from = (const unsigned char *)start;
    unsigned int block = 0;
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();
    while (size && block < ring->block_count - 1) {
        if (size < ring->block_size) {
            RS_memCopy(ring->blocks[block], from, size);

            unsigned int left = ring->block_size - size;

            ring->write_block = block;

            ReadRequest request;

            unsigned int position = ring->file_position;
            unsigned char *memory = ring->blocks[ring->write_block] + size;

            RS_readRequestFromDvdFile(&request, ring->file, position, left, memory);
            RS_readRequestSetUser(&request, ring);
            RS_readRequestSetPriority(&request, ring->priority);
            ring->file_position += left;
            ring->is_reading = 1;
            RS_gsysstreamStart((int *)&ring->handle, &request, RS_discRingReadCallback, READ_TELLS_ERROR | READ_DIRECT);
            OSEnableScheduler();
            OSRestoreInterrupts(were_enabled);
            OSYieldThread();
            return;
        }
        RS_memCopy(ring->blocks[block], from, ring->block_size);
        block++;
        from += ring->block_size;
        size -= ring->block_size;
        ring->write_block = (ring->write_block + 1) % ring->block_count;
    }
    ring->write_block = block;
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
}

// The disc has read a block of the ring, or could not. Whoever waits for bytes gets them if there are enough now, and the next block is read.
void RS_discRingOnBlockRead(DiscRing *ring, int result, int handle)
{
    int were_enabled = OSDisableInterrupts();

    ring->is_reading = 0;
    ring->error = result;
    if (result == READ_EVENT_DONE) {
        ring->write_block = (ring->write_block + 1) % ring->block_count;
        if (ring->waiting_memory && ring->waiting_size == RING_ONLY_WAITS) {
            ring->waiting_memory = 0;
            ring->waiting_done(READ_EVENT_DONE, ring->number);
        } else {
            if (ring->waiting_memory && ring->RS_getAvailable() >= ring->waiting_size) {
                if (!ring->is_last && !RS_discRingReadBlock(ring))
                    goto failed;

                unsigned char *memory = (unsigned char *)ring->waiting_memory;

                ring->waiting_memory = 0;

                int number = ring->number;

                RS_discRingDeliver(ring, memory, ring->waiting_size, ring->waiting_done, number);
            }
            if (!ring->is_last && !RS_discRingReadBlock(ring))
                goto failed;
        }
    } else if (result == READ_EVENT_DISC_ERROR) {
failed:
        ring->is_last = 1;
        RS_gsysstreamCancel(handle, 0, 0);
        if (ring->waiting_memory) {
            ring->waiting_memory = 0;
            // BUG: if RS_discRingReadBlock has failed, result is still READ_EVENT_DONE, though nothing has been delivered.
            ring->waiting_done(result, ring->number);
        }
    }
    OSRestoreInterrupts(were_enabled);
}

// Reads the next block of the ring, if none is being read, the ring isn't full and the file isn't over. Returns 0 if the disc's thread doesn't take the request.
int RS_discRingReadBlock(DiscRing *ring)
{
    int is_ok = 1;
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();

    unsigned int next = (ring->write_block + 1) % ring->block_count;

    if (!ring->is_reading && next != ring->read_block) {
        ReadRequest request;
        DVDFileInfo *file = ring->file;
        unsigned int size = ring->block_size;
        unsigned int left = file->length - ring->file_position;

        if (size > left)
            size = left;
        if (size) {
            RS_readRequestFromDvdFile(&request, file, ring->file_position, size, ring->blocks[ring->write_block]);
            RS_readRequestSetUser(&request, ring);
            RS_readRequestSetPriority(&request, ring->priority);
            ring->file_position += size;
            ring->is_reading = 1;
            if (RS_gsysstreamStart((int *)&ring->handle, &request, RS_discRingReadCallback, READ_TELLS_ERROR | READ_DIRECT)) {
                ring->is_reading = 0;
                is_ok = 0;
                ring->file_position -= size;
            }
        }
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
    return is_ok;
}

// Gives the next bytes of the file. done is called when they are in memory: at once if the ring has them, else as soon as the disc has read them. is_last: nothing
// more will be wanted, so nothing more is read; done is not called then before the disc is ready. Returns 0 if the disc's thread doesn't take a request.
int RS_discRingRequest(DiscRing *ring, unsigned char *memory, unsigned int size, RingReadDone done, int is_last)
{
    int is_ok = 1;
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();
    if (ring->RS_getAvailable() >= size) {
        if (!is_last) {
            if (!ring->is_last && !RS_discRingReadBlock(ring))
                goto failed;
            ring->RS_take(memory, size, done, ring->number);
            if (!ring->is_last && !RS_discRingReadBlock(ring))
                goto failed;
        } else {
            if (!ring->is_reading) {
                ring->RS_take(memory, size, done, ring->number);
            } else {
                ring->waiting_size = size;
                ring->waiting_done = done;
                ring->waiting_memory = memory;
            }
            ring->is_last = 1;
        }
        OSEnableScheduler();
        OSRestoreInterrupts(were_enabled);
        return 1;
    }
    if (!ring->error) {
        ring->waiting_size = size;
        ring->waiting_done = done;
        ring->waiting_memory = memory;
        if (!ring->is_last) {
            if (is_last)
                ring->is_last = 1;
            if (!RS_discRingReadBlock(ring))
failed:
                is_ok = 0;
        }
    } else {
        done(ring->error, ring->number);
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
    return is_ok;
}

// Makes the memory that all streams share, and starts their thread.
void RS_vaudStreamsInit()
{
    for (unsigned int i = 0; i < STREAM_PACKET_BUFFERS; i++)
        stream_packet_buffers[i] = new StreamBuffer(STREAM_PACKET_MEMORY);
    stream_sample_buffer = new StreamBuffer(STREAM_MAX_CHANNELS * STREAM_CHANNEL_SIZE);
    stream_thread = RS_gsysCreateThread(32, 0x4000, 9, RS_vaudStreamThread);
    RS_gsysStartThread(stream_thread, 0);
}

// Takes a buffer for the next packet. callback is called when the stream has one: at once if one is free, else it waits for one of
// them, which is chosen at random. Returns whether one was free.
int RS_vaudStreamTakePacketBuffer(VAUDSTREAMbase *stream, void (*callback)(StreamBuffer *buffer, VAUDSTREAMbase *stream))
{
    int were_enabled = OSDisableInterrupts();

    stream->callback = callback;
    for (unsigned char i = 0; i < STREAM_PACKET_BUFFERS; i++) {
        if (stream_packet_buffers[i]->RS_take(stream->number)) {
            RS_vaudStreamOnBuffer(stream_packet_buffers[i], stream);
            OSRestoreInterrupts(were_enabled);
            return 1;
        }
    }
    stream_packet_buffers[RS_randInt() & 1]->RS_waitFor(stream->number, RS_vaudStreamOnBuffer, stream);
    OSRestoreInterrupts(were_enabled);
    return 0;
}

// Closes a stream. If the disc still reads for it, or its thread is just unpacking, it is only marked: the thread closes it later.
void RS_vaudStreamCloseNow(VAUDSTREAMbase *stream)
{
    if (stream->is_open) {
        int were_enabled = OSDisableInterrupts();

        if (stream->state != STREAM_ENDED) {
            if (stream->state == STREAM_WAITS_FOR_DISC || stream->state == STREAM_UNPACKS_AND_WAITS || stream->state == STREAM_OPENS_AND_WAITS
                || stream->state == STREAM_UNPACKS_AND_ENDS || stream->state == STREAM_OPENS_AND_ENDS)
                goto done;

            int ring_state = stream->ring.RS_stop(RS_vaudStreamOnRingRead);

            if (stream->state == STREAM_READS_START || stream->state == STREAM_READS_INFO || stream->state == STREAM_READS_PACKET) {
                stream->state = STREAM_STOPS_START;
                goto done;
            }
            if (ring_state == RING_TELLS) {
                switch (stream->state) {
                case STREAM_OPENS_DECODER:
                    stream->state = STREAM_OPENS_AND_WAITS;
                    break;
                case STREAM_UNPACKS:
                case STREAM_WAITS_FOR_MEMORY:
                    stream->state = STREAM_UNPACKS_AND_WAITS;
                    break;
                default:
                    stream->state = STREAM_WAITS_FOR_DISC;
                    break;
                }
                goto done;
            }
            switch (stream->state) {
            case STREAM_OPENS_DECODER:
                stream->state = STREAM_OPENS_AND_ENDS;
                goto done;
            case STREAM_UNPACKS:
            case STREAM_WAITS_FOR_MEMORY:
                stream->state = STREAM_UNPACKS_AND_ENDS;
                goto done;
            }
            stream->state = STREAM_ENDED;
        }
        stream->RS_close();
done:
        OSRestoreInterrupts(were_enabled);
    }
}

// The streams' thread: does what the messages to the streams say. A message to a stream that has started again meanwhile is ignored.
void RS_vaudStreamThread(void *)
{
    static FastCastSetup setup;

    setup.RS_setUp();
    for (;;) {
        StreamMessage *message = (StreamMessage *)RS_gsysReceiveMsgCurrentThread();

        for (VAUDSTREAMbase *stream = all_vaud_streams; stream; stream = stream->next) {
            if (message->number == stream->number) {
                switch (message->command) {
                case STREAM_MESSAGE_NEXT:
                    if (stream->state == STREAM_READS_PACKET || stream->state == STREAM_HAS_PACKET)
                        RS_vaudStreamTakePacketBuffer(stream, RS_vaudStreamOnPacketBuffer);
                    break;
                case STREAM_MESSAGE_START:
                    RS_vaudStreamTakePacketBuffer(stream, RS_vaudStreamReadHeader);
                    break;
                case STREAM_MESSAGE_ROOM: {
                    int were_enabled = OSDisableInterrupts();

                    OSDisableScheduler();
                    stream->is_busy = 0;
                    if (stream->is_asked_again) {
                        stream->is_asked_again = 0;
                        stream->RS_askForPacket();
                    }
                    stream->RS_onRoom();
                    OSEnableScheduler();
                    OSRestoreInterrupts(were_enabled);
                    break;
                }
                case STREAM_MESSAGE_READ:
                    RS_vaudStreamOnDataRead(stream);
                    break;
                case STREAM_MESSAGE_ERROR: {
                    int were_enabled = OSDisableInterrupts();

                    OSDisableScheduler();
                    stream->RS_releaseBuffer();
                    stream->is_busy = 0;
                    stream->state = STREAM_ENDED;
                    DVDClose(&stream->file);
                    stream->is_open = 0;
                    stream->RS_onReadError();
                    RS_vaudStreamReset(stream);
                    OSEnableScheduler();
                    OSRestoreInterrupts(were_enabled);
                    break;
                }
                case STREAM_MESSAGE_STOP:
                    RS_vaudStreamCloseNow(stream);
                    break;
                }
                break;
            }
        }
    }
}

// Reads the next packet, behind the header that is in the buffer already, together with the header of the one after it. The last one has none after it. Returns 0 if
// there is no packet left or it can't be read.
int RS_vaudStreamReadPacket(VAUDSTREAMbase *stream)
{
    int is_ok;

    if (stream->packet >= stream->packet_count)
        return 0;
    if (stream->packet < stream->packet_count - 1) {
        stream->packet++;
        stream->position += stream->packet_size;
        stream->state = STREAM_READS_PACKET;
        is_ok = RS_discRingRequest(&stream->ring, stream_packet_buffers[stream->buffer]->RS_getMemory(stream->packet_size + STREAM_HEADER_SIZE) + STREAM_HEADER_SIZE,
                            stream->packet_size, RS_vaudStreamOnRingRead, 0);
    } else {
        stream->packet++;
        stream->position += stream->packet_size - STREAM_HEADER_SIZE;
        stream->state = STREAM_READS_PACKET;
        is_ok = RS_discRingRequest(&stream->ring, stream_packet_buffers[stream->buffer]->RS_getMemory(stream->packet_size + STREAM_HEADER_SIZE) + STREAM_HEADER_SIZE,
                            stream->packet_size - STREAM_HEADER_SIZE, RS_vaudStreamOnRingRead, 1);
    }
    return is_ok;
}

// The ring has delivered what a stream has asked for: goes on with the next step.
void RS_vaudStreamOnDataRead(VAUDSTREAMbase *stream)
{
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();

    int state = stream->state;

    stream->unk_b8 = 0;
    switch (state) {
    case STREAM_READS_START: {
        // The header of the file and that of the first packet are there. The second one moves to the start, the rest of its packet is read behind it.
        unsigned char *memory = stream_packet_buffers[stream->buffer]->RS_getUsedMemory();
        unsigned int size = ((VoicePacket *)memory)->samples_chunk.size;

        RS_memMove(memory, memory + STREAM_HEADER_SIZE, STREAM_HEADER_SIZE);
        stream->state = STREAM_READS_INFO;
        stream->position += size;
        RS_discRingRequest(&stream->ring, stream_packet_buffers[stream->buffer]->RS_getMemory(size + STREAM_HEADER_SIZE) + STREAM_HEADER_SIZE, size, RS_vaudStreamOnRingRead, 0);
        break;
    }
    case STREAM_READS_INFO: {
        // The first packet is there, with the header of the next one behind it. It has no samples, but what the decoder needs.
        unsigned int size;
        unsigned char *memory = stream_packet_buffers[stream->buffer]->RS_getUsedMemory(&size);
        const VoiceInfo *info = &((VoiceStart *)memory)->info;

        stream->packet_size = ((VoiceChunk *)&memory[size - STREAM_HEADER_SIZE])->size;
        stream->packet_count = info->packet_count;
        stream->packet = 0;
        stream->frequency = info->frequency;
        stream->channels = info->channels;
        stream->used_channels = stream->channels > STREAM_MAX_CHANNELS ? STREAM_MAX_CHANNELS : stream->channels;
        // Interrupts are on again while the decoder starts, so the stream can be closed meanwhile; then its state is another one afterwards.
        stream->state = STREAM_OPENS_DECODER;
        OSEnableScheduler();

        int were_enabled_before = OSEnableInterrupts();
        unsigned int end = size - STREAM_HEADER_SIZE - (sizeof(VoiceStart) - sizeof(VoiceInfo));
        unsigned int start = info->size + sizeof(VoiceStart) - sizeof(VoiceInfo);

        VAUDInitDecoder(stream->decoder, &memory[start], end - info->size, info->decoder_block_size);
        OSRestoreInterrupts(were_enabled_before);
        OSDisableScheduler();
        if (stream->state == STREAM_OPENS_DECODER) {
            RS_memMove(memory, &memory[size - STREAM_HEADER_SIZE], STREAM_HEADER_SIZE);
            stream->is_busy = 1;
            if (!RS_vaudStreamReadPacket(stream)) {
                stream->RS_releaseBuffer();
                stream->is_busy = 0;
                stream->state = STREAM_ENDED;
                stream->RS_close();
            }
        } else {
            stream->RS_releaseBuffer();
            stream->is_busy = 0;
            if (stream->state == STREAM_OPENS_AND_WAITS) {
                stream->state = STREAM_WAITS_FOR_DISC;
            } else if (stream->state == STREAM_OPENS_AND_ENDS) {
                stream->state = STREAM_ENDED;
                stream->RS_close();
            }
        }
        break;
    }
    case STREAM_READS_PACKET:
        stream->state = STREAM_WAITS_FOR_MEMORY;
        stream_sample_buffer->RS_waitFor(stream->number, RS_vaudStreamOnSampleBuffer, stream);
        break;
    case STREAM_STOPS_START:
        stream->RS_releaseBuffer();
        stream->is_busy = 0;
        stream->state = STREAM_ENDED;
        stream->RS_close();
        break;
    case STREAM_OPENS_AND_WAITS:
        stream->state = STREAM_OPENS_AND_ENDS;
        break;
    case STREAM_UNPACKS_AND_WAITS:
        stream->state = STREAM_UNPACKS_AND_ENDS;
        break;
    case STREAM_WAITS_FOR_DISC:
        stream->is_busy = 0;
        stream->state = STREAM_ENDED;
        stream->RS_close();
        break;
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
}

// Unpacks the packet that is in the buffer of a stream, and hands over its samples and texts. What is not taken of the samples comes first the next time. While the
// decoder works, interrupts are on, and the stream can be closed.
void RS_vaudStreamUnpackPacket(VAUDSTREAMbase *stream)
{
    unsigned int size;
    unsigned char *memory = stream_packet_buffers[stream->buffer]->RS_getUsedMemory(&size);
    const VoicePacket *packet = (const VoicePacket *)memory;
    unsigned char *samples[STREAM_MAX_CHANNELS];
    int text_count = 0;
    const VoiceSamples *info = &packet->samples;
    unsigned int i;

    stream->packet_size = ((VoiceChunk *)&memory[size - STREAM_HEADER_SIZE])->size;
    for (unsigned int offset = packet->samples_chunk.size + STREAM_HEADER_SIZE; offset < packet->chunk.size;) {
        int tag = ((const VoiceChunk *)&memory[offset])->tag;
        const VoiceText *text = packet->RS_getText(offset);

        if (tag == *(const int *)"SUBT")
            stream->RS_onText(text_count++, text->seconds, text->length, (const unsigned short *)&memory[offset + sizeof(VoiceText)]);
        offset += text->chunk.size;
    }

    samples[0] = stream_sample_buffer->RS_getMemory(stream->used_channels * STREAM_CHANNEL_SIZE);
    for (i = 1; i < stream->used_channels; i++)
        samples[i] = samples[i - 1] + STREAM_CHANNEL_SIZE;
    stream->sample_bytes = stream->rest_bytes;
    if (stream->sample_bytes) {
        for (i = 0; i < stream->used_channels; i++)
            RS_memCopy(samples[i], stream->rest[i], stream->rest_bytes);
    }

    if (stream->state == STREAM_WAITS_FOR_MEMORY) {
        stream->state = STREAM_UNPACKS;
        OSEnableScheduler();

        int were_enabled = OSEnableInterrupts();
        unsigned int end = size - STREAM_HEADER_SIZE;
        unsigned int start = info->size + sizeof(VoicePacket) - sizeof(VoiceSamples);

        VAUDDecode(stream->decoder, &memory[start], end - start, 0, RS_vaudStreamVorbisCallback, stream);
        OSRestoreInterrupts(were_enabled);
        OSDisableScheduler();
        if (stream->state == STREAM_UNPACKS) {
            stream->state = STREAM_HAS_PACKET;
            goto deliver;
        }
    }
    stream->RS_releaseBuffer();
    stream_sample_buffer->RS_release(stream->number);
    stream->is_busy = 0;
    if (stream->state == STREAM_UNPACKS_AND_WAITS) {
        stream->state = STREAM_WAITS_FOR_DISC;
    } else {
        stream->state = STREAM_ENDED;
        stream->RS_close();
    }
    return;

deliver:
    unsigned int bytes = stream->sample_bytes;

    if (stream->packet == stream->packet_count) {
        // Silence behind the last ones
        bytes = ((bytes + 31) & ~31) + STREAM_SILENCE * sizeof(s16);
        for (i = 0; i < stream->used_channels; i++)
            RS_memClear(samples[i] + stream->sample_bytes, bytes - stream->sample_bytes);
    }
    for (i = 0; i < stream->used_channels; i++)
        DCStoreRange(samples[i], bytes);
    stream->is_asked_again = 0;
    stream->is_delivering = 1;

    unsigned int used = stream->RS_onSamples(samples, bytes, stream->channels, stream->packet == stream->packet_count);

    stream->is_delivering = 0;

    unsigned int rest = bytes - used;

    stream->rest_bytes = rest;
    if (rest) {
        for (i = 0; i < stream->used_channels; i++)
            RS_memCopy(stream->rest[i], samples[i] + used, stream->rest_bytes);
    }
    if (stream->packet != stream->packet_count)
        RS_memMove(stream->next_header, &memory[size - STREAM_HEADER_SIZE], STREAM_HEADER_SIZE);
    else
        stream->state = STREAM_ENDED;
    stream->RS_releaseBuffer();
}

// The thread that reads from the disc has read a block of a ring, or could not.
void RS_discRingReadCallback(int result, int handle)
{
    ReadState state;
    DiscRing *ring = (DiscRing *)RS_gsysstreamGetState(handle, &state)->user;

    if (ring)
        RS_discRingOnBlockRead(ring, result, handle);
}

// Takes bytes that have been read out of a ring of blocks, and tells who asked for them.
void RS_discRingDeliver(DiscRing *ring, unsigned char *memory, unsigned int size, RingReadDone done, int number)
{
    while (size) {
        unsigned int left = ring->block_size - ring->read_position;

        if (left <= size) {
            RS_memCopy(memory, ring->blocks[ring->read_block] + ring->read_position, left);
            size -= left;
            memory += left;
            ring->read_position = 0;
            ring->read_block = (ring->read_block + 1) % ring->block_count;
        } else {
            RS_memCopy(memory, ring->blocks[ring->read_block] + ring->read_position, size);
            ring->read_position += size;
            size = 0;
        }
    }
    done(ring->error, number);
}

// Gets memory for a stream.
void *RS_vaudStreamAlloc(unsigned int size)
{
    return RS_memAlloc(size, MEMORY_FLAG_PRIORITY | MEMORY_FLAG_UNUSED_1);
}

// Frees memory of a stream.
void RS_vaudStreamFree(void *memory)
{
    RS_memFree(memory);
}

}

// Makes a stream that reads nothing yet, with its ring of blocks and its decoder, and puts it into the list of all streams.
VAUDSTREAMbase::VAUDSTREAMbase(unsigned int block_size, unsigned int block_count, int priority)
    : ring(block_count, block_size, priority, RS_vaudStreamAlloc, RS_vaudStreamFree)
{
    RS_vaudStreamReset(this);

    int were_enabled = OSDisableInterrupts();
    decoder = VAUDCreateDecoder(RS_vaudStreamAlloc, RS_vaudStreamFree, STREAM_DECODER_MEMORY);
    next = all_vaud_streams;
    if (next)
        next->prev = this;
    prev = 0;
    all_vaud_streams = this;
    OSRestoreInterrupts(were_enabled);
}

// Destructor of a stream: closes it, takes it off the list of all streams and frees its decoder and its ring of blocks.
VAUDSTREAMbase::~VAUDSTREAMbase()
{
    if (is_open)
        RS_vaudStreamClose(this, 1);

    int were_enabled = OSDisableInterrupts();
    if (prev)
        prev->next = next;
    else
        all_vaud_streams = next;
    if (next)
        next->prev = prev;
    VAUDDeleteDecoder(decoder);
    decoder = 0;
    OSRestoreInterrupts(were_enabled);
}

extern "C" {

// It is a stream's turn to have one of the buffers for packets: notes which one it is, and goes on with what it waited for.
void RS_vaudStreamOnBuffer(StreamBuffer *buffer, VAUDSTREAMbase *stream)
{
    for (unsigned char i = 0; i < STREAM_PACKET_BUFFERS; i++) {
        if (stream_packet_buffers[i] == buffer) {
            stream->buffer = i;
            break;
        }
    }
    stream->callback(buffer, stream);
}

// A number that no other stream has.
inline int RS_newStreamNumber()
{
    VAUDSTREAMbase *other;
    int number;

    do {
        other = all_vaud_streams;
        while (other && other->number != next_stream_number)
            other = other->next;
        number = next_stream_number;
        next_stream_number++;
    } while (other || number == -1);
    return number;
}

// Starts a stream: gives it a number that no other one has, opens the file and lets the thread read from a place in it. The beginning may be in memory already.
void RS_vaudStreamStart(VAUDSTREAMbase *stream, const char *file_name, unsigned int position, const void *start, unsigned int start_size)
{
    int were_enabled = OSDisableInterrupts();

    OSDisableScheduler();
    stream->position = position;
    stream->number = RS_newStreamNumber();
    DVDOpen(file_name, &stream->file);
    stream->state = STREAM_READS_START;
    stream->is_open = 1;
    stream->ring.RS_start(&stream->file, stream->position, stream->number);
    if (start_size)
        RS_discRingStart(&stream->ring, start, start_size);
    stream->start_message.number = stream->number;
    stream->start_message.command = STREAM_MESSAGE_START;
    RS_gsysSendMsgThread(stream_thread, &stream->start_message, 0);
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
}

// A stream that has just been started has got a buffer: reads the first 64 bytes, the header of the speech and that of its first packet.
void RS_vaudStreamReadHeader(StreamBuffer *buffer, VAUDSTREAMbase *stream)
{
    stream->position += 2 * STREAM_HEADER_SIZE;
    RS_discRingRequest(&stream->ring, buffer->RS_getMemory(2 * STREAM_HEADER_SIZE), 2 * STREAM_HEADER_SIZE, RS_vaudStreamOnRingRead, 0);
}

// Closes a stream, at once or in its thread.
void RS_vaudStreamClose(VAUDSTREAMbase *stream, int is_now)
{
    if (is_now) {
        RS_vaudStreamCloseNow(stream);
    } else {
        stream->stop_message.number = stream->number;
        stream->stop_message.command = STREAM_MESSAGE_STOP;
        RS_gsysSendMsgThread(stream_thread, &stream->stop_message, 0);
    }
}

// Sets a stream back to one that reads nothing.
void RS_vaudStreamReset(VAUDSTREAMbase *stream)
{
    stream->number = -1;
    stream->is_busy = 0;
    stream->rest_bytes = 0;
    stream->buffer = STREAM_NO_BUFFER;
    stream->is_open = 0;
    stream->unk_b8 = 0;
}

// Asks the thread for the next packet of a stream. Returns 0 if it still has work with the last one. While the last samples are being handed over, it only notes
// that it was asked; RS_vaudStreamThread does it later.
int RS_vaudStreamRequestPacket(VAUDSTREAMbase *stream)
{
    int were_enabled = OSDisableInterrupts();
    int is_accepted;

    OSDisableScheduler();
    if (stream->is_delivering) {
        stream->is_asked_again = 1;
        is_accepted = 1;
    } else if (!stream->is_busy) {
        stream->is_busy = 1;
        stream->next_message.number = stream->number;
        stream->next_message.command = STREAM_MESSAGE_NEXT;
        RS_gsysSendMsgThread(stream_thread, &stream->next_message, 0);
        is_accepted = 1;
    } else {
        is_accepted = 0;
    }
    OSEnableScheduler();
    OSRestoreInterrupts(were_enabled);
    return is_accepted;
}

// A stream has got a buffer for its next packet: puts the header into it, which came together with the last packet, and reads the rest.
void RS_vaudStreamOnPacketBuffer(StreamBuffer *buffer, VAUDSTREAMbase *stream)
{
    RS_memCopy(buffer->RS_getMemory(stream->packet_size), stream->next_header, STREAM_HEADER_SIZE);
    RS_vaudStreamReadPacket(stream);
}

// A ring has delivered what a stream asked for, or could not read it. The stream may be gone by now.
void RS_vaudStreamOnRingRead(int result, int number)
{
    VAUDSTREAMbase *stream = RS_findStream(number);

    if (stream)
        RS_vaudStreamTellThread(stream, result);
}

// Tells the thread that the ring has delivered, or that the disc can't be read.
void RS_vaudStreamTellThread(VAUDSTREAMbase *stream, int result)
{
    if (result == READ_EVENT_DONE) {
        stream->read_message.number = stream->number;
        stream->read_message.command = STREAM_MESSAGE_READ;
        RS_gsysSendMsgThread(stream_thread, &stream->read_message, 0);
    } else if (result == READ_EVENT_DISC_ERROR) {
        stream->read_message.number = stream->number;
        stream->read_message.command = STREAM_MESSAGE_ERROR;
        RS_gsysSendMsgThread(stream_thread, &stream->read_message, 0);
    }
}

// A stream has got the buffer for samples: unpacks its packet.
void RS_vaudStreamOnSampleBuffer(StreamBuffer *, VAUDSTREAMbase *stream)
{
    RS_vaudStreamUnpackPacket(stream);
}

// How many samples at the end of a stream are left out when it is worked out how long it still plays: half of the silence that RS_vaudStreamUnpackPacket adds there. The music
// takes it twice.
int RS_vaudStreamGetEndSilence(VAUDSTREAMbase *)
{
    return STREAM_SILENCE / 2;
}

// A stream doesn't need the buffer for samples any more: the next one that waits gets it.
void RS_vaudStreamReleaseSampleBuffer(VAUDSTREAMbase *stream)
{
    stream_sample_buffer->RS_release(stream->number);
}

// The Vorbis decoder gives samples: adds them to those of the stream.
int RS_vaudStreamVorbisCallback(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user)
{
    return RS_vaudStreamAddSamples((VAUDSTREAMbase *)user, channel_count, samples, count);
}

// Adds samples to the buffer, where each channel has its own part. Returns 0 if there is no room.
int RS_vaudStreamAddSamples(VAUDSTREAMbase *stream, unsigned int channel_count, s16 *const *samples, unsigned int count)
{
    if (count * sizeof(s16) > STREAM_CHANNEL_SIZE - stream->sample_bytes)
        return 0;
    for (unsigned int i = 0; i < channel_count; i++)
        RS_memCopy(&stream_sample_buffer->RS_getUsedMemory()[i * STREAM_CHANNEL_SIZE + stream->sample_bytes], samples[i], count * sizeof(s16));
    stream->sample_bytes += count * sizeof(s16);
    return 1;
}

// Tells the thread that the last samples of a stream have been taken. An interrupt does that.
void RS_vaudStreamOnSamplesTaken(VAUDSTREAMbase *stream)
{
    stream->room_message.number = stream->number;
    stream->room_message.command = STREAM_MESSAGE_ROOM;
    RS_gsysSendMsgThread(stream_thread, &stream->room_message, 0);
}

// A packet has a text. The music has no use for it; the speech has its own function.
void VAUDSTREAMbase__RS_onText(VAUDSTREAMbase *, int, float, int, const unsigned short *)
{
}

}

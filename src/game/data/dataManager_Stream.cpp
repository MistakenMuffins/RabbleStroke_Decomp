#include "data/zip_stream.h"
#include "data/zip_unpacking.h"

// Waits for the next packed data of a stream. The buffer that was handed out last is free from now on. Returns 0 at the end.
int RS_zipStreamWaitForData(ZipStream *stream, u8 **data, unsigned int *size)
{
    if (stream->input) {
        if (stream->input(data, size, stream->user)) {
            stream->delivered += *size;
            stream->requested += *size;
            return 1;
        }
        stream->input = 0;
        if (!RS_zipStreamReadNextBuffer(stream))
            return 0;
    }
    if (stream->has_buffer) {
        RS_gsysLockMutex(stream->mutex);
        stream->used_count++;
        if (!stream->pending_count)
            RS_zipStreamReadNextBuffer(stream);
        RS_gsysUnlockMutex(stream->mutex);
    }
    if (stream->delivered >= stream->size)
        return 0;

    RS_gsysReceiveMsgQueue(stream->queue);
    *data = stream->buffers + stream->used_count % stream->buffer_count * stream->buffer_size;
    if (stream->requested - stream->delivered > stream->buffer_size)
        *size = stream->buffer_size;
    else
        *size = stream->requested - stream->delivered;
    stream->delivered += *size;
    stream->has_buffer = 1;
    return 1;
}

// Starts to read the next part of a stream's file into the next buffer. Returns 0 if nothing is left.
int RS_zipStreamReadNextBuffer(ZipStream *stream)
{
    ReadRequest request;

    if (stream->input)
        return 1;
    if (stream->is_closed || stream->requested >= stream->size)
        return 0;

    unsigned int size = stream->size - stream->requested;
    if (size > stream->buffer_size)
        size = stream->buffer_size;
    if (stream->resource != RESOURCE_PENDING)
        RS_readRequestFromResource(&request, stream->resource, stream->offset + stream->requested, size,
            stream->buffers + stream->started_count % stream->buffer_count * stream->buffer_size);
    else
        RS_readRequestFromFile(&request, stream->file, stream->offset + stream->requested, size,
            stream->buffers + stream->started_count % stream->buffer_count * stream->buffer_size);
    RS_readRequestSetUser(&request, stream);
    RS_zipStreamCheckError(stream, RS_gsysstreamStart(&stream->request, &request, RS_zipStreamReadCallback, READ_DIRECT));
    stream->pending_count++;
    stream->requested += size;
    stream->started_count++;
    return 1;
}

// Reads from a packed file: unpacks the next bytes. Returns how many it were; 0 at the end or if the packed data is damaged.
int RS_streamReadInflate(ZipStream *stream, u8 *memory, unsigned int size)
{
    u8 *data;
    unsigned int data_size;

    if (stream->done + size > stream->unpacked_size)
        size = stream->unpacked_size - stream->done;
    if (!size)
        return 0;

    stream->zip.next_out = memory;
    stream->zip.avail_out = size;
    while (stream->zip.avail_out) {
        if (!stream->zip.avail_in) {
            RS_zipStreamWaitForData(stream, &data, &data_size);
            if (stream->has_checksums && !stream->are_checksums_read) {
                unsigned int checksum_size = RS_getChecksumSize(stream->packed_size);
                RS_memCopy(stream->checksums, data, checksum_size);
                stream->block_checksum = adler32(0, 0, 0);
                stream->checked = 0;
                stream->are_checksums_read = 1;
                data += checksum_size;
                data_size -= checksum_size;
            }
            if (stream->has_checksums) {
                for (unsigned int i = 0; i < data_size;) {
                    if (stream->checked % CHECKSUM_BLOCK_SIZE == 0)
                        stream->block_checksum = adler32(0, 0, 0);
                    unsigned int part = CHECKSUM_BLOCK_SIZE - stream->checked % CHECKSUM_BLOCK_SIZE;
                    if (part > data_size - i)
                        part = data_size - i;
                    stream->block_checksum = adler32(stream->block_checksum, data + i, part);
                    if ((stream->checked + part) % CHECKSUM_BLOCK_SIZE == 0 || stream->checked + part == stream->packed_size) {
                        unsigned int block = stream->checked / CHECKSUM_BLOCK_SIZE;
                        if (stream->checksums[block] != stream->block_checksum) {
                            RS_debugPrint("ERROR: Nonmatching block checksum: block %ld (offs %ld-%ld of %ld)\n", block, block * CHECKSUM_BLOCK_SIZE,
                                stream->checked + part, stream->packed_size);
                            stream->has_failed = 1;
                            return 0;
                        }
                    }
                    i += part;
                    stream->checked += part;
                }
            }
            stream->zip.next_in = data;
            stream->zip.avail_in = data_size;
        }
        inflate(&stream->zip, Z_SYNC_FLUSH);
    }
    stream->checksum = adler32(stream->checksum, memory, size);
    stream->done += size;
    return size;
}

// Sets a function that gives a stream its first packed data. When it has no more, the file is read.
void RS_zipStreamSetInput(ZipStream *stream, StreamInput input, void *user)
{
    stream->input = input;
    stream->user = user;
}

// Called when the disc has read a part of a stream's file.
void RS_zipStreamReadCallback(int result, int handle)
{
    ReadState state;

    RS_gsysstreamGetState(handle, &state);
    ZipStream *stream = (ZipStream *)state.user;
    if (result == READ_EVENT_DONE)
        RS_zipStreamOnBufferFull(stream);
}

// A buffer of a stream is full: starts to read into the next one if that is free, and lets the reader know.
int RS_zipStreamOnBufferFull(ZipStream *stream)
{
    RS_gsysLockMutex(stream->mutex);
    unsigned int buffer = stream->started_count - stream->pending_count;
    stream->pending_count--;
    if (stream->started_count - stream->used_count < stream->buffer_count)
        RS_zipStreamReadNextBuffer(stream);
    RS_gsysSendMsgQueue(stream->queue, (void *)buffer, 0);
    RS_gsysUnlockMutex(stream->mutex);
    return 0;
}

// Gets the error of each request for a stream. Empty: does nothing.
void RS_zipStreamCheckError(ZipStream *stream, int error)
{
}

// Gets a stream ready, with so many buffers of this size.
void RS_zipStreamInit(ZipStream *stream, unsigned int buffer_size, unsigned int buffer_count)
{
    stream->buffer_size = buffer_size;
    stream->buffer_count = buffer_count;
    stream->buffers = (u8 *)RS_memAlloc(buffer_size * buffer_count, 0);
    stream->queue = RS_gsysCreateMsgQueue(stream->buffer_count);
    stream->mutex = RS_gsysCreateMutex(0);
    stream->input = 0;
}

// Frees the buffers of a stream.
void RS_zipStreamFree(ZipStream *stream)
{
    RS_gsysDeleteMsgQueue(stream->queue);
    RS_gsysDeleteMutex(stream->mutex);
    RS_memFree(stream->buffers);
    stream->buffers = 0;
    stream->queue = 0;
}

// Opens a stream for a part of a file in a package. Returns 0 if there is nothing to read.
int RS_zipStreamOpenResource(ZipStream *stream, Resource *resource, unsigned int offset, unsigned int packed_size, unsigned int unpacked_size,
                             int has_checksums)
{
    unsigned int checksum_size;
    if (has_checksums)
        checksum_size = RS_getChecksumSize(packed_size);
    else
        checksum_size = 0;
    RS_clearReading(stream);
    stream->size = packed_size + checksum_size;
    stream->resource = resource;
    stream->file = 0;
    stream->offset = offset;
    if (RS_zipStreamReadNextBuffer(stream)) {
        RS_startUnpackingFile(stream, packed_size, unpacked_size, has_checksums);
        return 1;
    }
    return 0;
}

// Opens a stream for a part of a file that is open. Returns 0 if there is nothing to read.
int RS_zipStreamOpenFile(ZipStream *stream, void *file, unsigned int offset, unsigned int packed_size, unsigned int unpacked_size, int has_checksums)
{
    unsigned int checksum_size;
    if (has_checksums)
        checksum_size = RS_getChecksumSize(packed_size);
    else
        checksum_size = 0;
    RS_clearReading(stream);
    stream->size = packed_size + checksum_size;
    stream->resource = RESOURCE_PENDING;
    stream->file = file;
    stream->offset = offset;
    if (RS_zipStreamReadNextBuffer(stream)) {
        RS_startUnpackingFile(stream, packed_size, unpacked_size, has_checksums);
        return 1;
    }
    return 0;
}

// Opens a stream for packed data that is in memory already.
int RS_zipStreamOpenMemory(ZipStream *stream, const u8 *memory, unsigned int packed_size, int has_checksums)
{
    unsigned int checksum_size = has_checksums ? RS_getChecksumSize(packed_size) : 0;

    stream->memory = memory;
    stream->zip.avail_in = packed_size;
    stream->zip.avail_out = 0;
    stream->zip.next_in = (u8 *)&memory[checksum_size];
    stream->zip.next_out = 0;
    stream->zip.opaque = 0;
    stream->zip.total_out = 0;
    stream->zip.zalloc = RS_zlibAlloc;
    stream->zip.zfree = RS_zlibFree;
    inflateInit(&stream->zip);
    stream->packed_size = packed_size;
    stream->done = 0;
    stream->unpacked_size = 0x7FFFFFFF; // not known
    stream->checksum = adler32(0, 0, 0);
    stream->has_checksums = has_checksums;
    stream->has_failed = 0;
    stream->are_checksums_read = 0;
    if (stream->has_checksums) {
        RS_memCopy(stream->checksums, memory, checksum_size);
        stream->block_checksum = adler32(0, 0, 0);
        stream->checked = 0;
        stream->are_checksums_read = 1;
    }
    return 1;
}

// Closes a stream; waits for what is still being read.
void RS_zipStreamClose(ZipStream *stream)
{
    inflateEnd(&stream->zip);
    if (!stream->memory) {
        if (stream->has_buffer)
            stream->used_count++;
        RS_gsysLockMutex(stream->mutex);
        stream->is_closed = 1;
        RS_gsysUnlockMutex(stream->mutex);
        while (stream->pending_count)
            RS_gsysReceiveMsgQueue(stream->queue);
        RS_gsysClearMsgQueue(stream->queue);
        stream->input = 0;
    }
    stream->memory = 0;
}

// Allocates memory for zlib, and counts it.
void *RS_zlibAlloc(void *user, unsigned int count, unsigned int size)
{
    zlib_memory_used += count * size;
    return RS_memAlloc(count * size, 0);
}

// Frees memory that zlib has used.
void RS_zlibFree(void *user, void *memory)
{
    zlib_memory_used -= RS_memGetSize(memory);
    RS_memFree(memory);
}

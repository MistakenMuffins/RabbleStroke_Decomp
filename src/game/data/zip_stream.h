#ifndef ZIP_STREAM_H
#define ZIP_STREAM_H

// A file on the disc that was packed with zlib and is unpacked while it is read. A few buffers are filled in the background, one after the other.

#include "models/model.h"
#include "system/resource.h"
#include "system/thread.h"
#include "movie/video.h"
#include "../../zlib/zlib.h"

// Gives the next packed data in another way than from the disc; returns 0 if there is none left.
typedef int (*StreamInput)(u8 **data, unsigned int *size, void *user);

enum {
    CHECKSUM_BLOCK_SIZE = 32768, // of the packed data; each has a checksum
    MAX_CHECKSUM_BLOCKS = 640
};

struct ZipStream {
    // Reading
    Mutex *mutex;
    MessageQueue *queue; // gets a message for each buffer that is full
    unsigned int buffer_size;
    unsigned int buffer_count;
    u8 *buffers;
    int request; // the last one
    Resource *resource; // a file in a package, or RESOURCE_PENDING: file is used
    void *file; // an open one
    unsigned int offset; // where it starts in the file
    unsigned int size; // of what is read, with the checksums
    unsigned int requested; // bytes
    unsigned int delivered;
    volatile unsigned int used_count; // buffers that are free again. These three are changed by the disc's callback as well.
    volatile unsigned int started_count; // buffers that were asked for
    volatile unsigned int pending_count; // buffers that are being read
    int has_buffer; // one has been handed out and is not free again
    int is_closed; // nothing more is read
    StreamInput input;
    void *user;

    // Unpacking
    z_stream zip;
    unsigned long checksum; // of the unpacked data
    unsigned int packed_size;
    unsigned int unpacked_size;
    unsigned int done; // unpacked bytes
    const u8 *memory; // the packed data, if it is not read from a file
    u8 has_checksums; // the packed data starts with a checksum for each of its blocks
    u8 are_checksums_read;
    u8 has_failed; // a checksum was wrong
    unsigned int checksums[MAX_CHECKSUM_BLOCKS];
    unsigned long block_checksum; // of the current block so far
    unsigned int checked; // packed bytes
};

extern "C" {

extern unsigned int zlib_memory_used; // how much memory zlib uses

int RS_zipStreamWaitForData(ZipStream *stream, u8 **data, unsigned int *size); // waits for the next packed data; returns 0 at the end
int RS_zipStreamReadNextBuffer(ZipStream *stream); // starts to read into the next buffer; returns 0 if nothing is left
int RS_streamReadInflate(ZipStream *stream, u8 *memory, unsigned int size); // returns how much it was
void RS_zipStreamSetInput(ZipStream *stream, StreamInput input, void *user);
void RS_zipStreamReadCallback(int result, int handle);
int RS_zipStreamOnBufferFull(ZipStream *stream); // a buffer is full
void RS_zipStreamCheckError(ZipStream *stream, int error);
void RS_zipStreamInit(ZipStream *stream, unsigned int buffer_size, unsigned int buffer_count);
void RS_zipStreamFree(ZipStream *stream); // frees what RS_zipStreamInit has made
int RS_zipStreamOpenResource(ZipStream *stream, Resource *resource, unsigned int offset, unsigned int packed_size, unsigned int unpacked_size, int has_checksums);
int RS_zipStreamOpenFile(ZipStream *stream, void *file, unsigned int offset, unsigned int packed_size, unsigned int unpacked_size, int has_checksums);
int RS_zipStreamOpenMemory(ZipStream *stream, const u8 *memory, unsigned int packed_size, int has_checksums);
void RS_zipStreamClose(ZipStream *stream); // closes it
void *RS_zlibAlloc(void *user, unsigned int count, unsigned int size); // allocates memory for zlib
void RS_zlibFree(void *user, void *memory);

}

// The size of the checksums at the start.
inline unsigned int RS_getChecksumSize(unsigned int packed_size) { return (packed_size + CHECKSUM_BLOCK_SIZE - 1) / CHECKSUM_BLOCK_SIZE * 4; }

// Nothing has been read.
inline void RS_clearReading(ZipStream *stream)
{
    stream->started_count = 0;
    stream->memory = 0;
    stream->used_count = stream->started_count;
    stream->delivered = 0;
    stream->pending_count = 0;
    stream->requested = 0;
    stream->is_closed = 0;
    stream->has_buffer = 0;
}

#endif

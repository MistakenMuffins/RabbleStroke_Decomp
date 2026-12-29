#ifndef ZIP_UNPACKING_H
#define ZIP_UNPACKING_H

// For the functions that open a ZipStream.

#include "data/zip_stream.h"

inline void RS_startUnpacking(ZipStream *stream)
{
    stream->zip.avail_in = 0;
    stream->zip.avail_out = 0;
    stream->zip.next_in = 0;
    stream->zip.next_out = 0;
    stream->zip.opaque = 0;
    stream->zip.total_out = 0;
    stream->zip.zalloc = RS_zlibAlloc;
    stream->zip.zfree = RS_zlibFree;
    inflateInit(&stream->zip);
}

inline void RS_startUnpackingFile(ZipStream *stream, unsigned int packed_size, unsigned int unpacked_size, int has_checksums)
{
    RS_startUnpacking(stream);
    stream->packed_size = packed_size;
    stream->unpacked_size = unpacked_size;
    stream->done = 0;
    stream->checksum = adler32(0, 0, 0);
    stream->has_checksums = has_checksums;
    stream->has_failed = 0;
    stream->are_checksums_read = 0;
}

#endif

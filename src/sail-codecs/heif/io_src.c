/*  This file is part of SAIL (https://github.com/HappySeaFox/sail)

    Copyright (c) 2025 Dmitry Baryshev

    The MIT License

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
*/

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <sail-common/sail-common.h>

#include "io_src.h"

int64_t heif_private_reader_get_position(void* user_data)
{
    struct sail_heif_reader_context* context = user_data;

    size_t position;
    sail_status_t status = context->io->tell(context->io->stream, &position);

    return (status == SAIL_OK) ? (int64_t)position : -1;
}

int heif_private_reader_read(void* data, size_t size, void* user_data)
{
    struct sail_heif_reader_context* context = user_data;

    size_t bytes_read;
    sail_status_t status = context->io->tolerant_read(context->io->stream, data, size, &bytes_read);

    if (status != SAIL_OK && status != SAIL_ERROR_EOF)
    {
        return -1;
    }

    /*
     * libheif expects the whole requested chunk. Reporting success after a short read leaves the tail
     * of 'data' uninitialized and libheif parses it as if it came from the file.
     */
    return (bytes_read == size) ? 0 : -1;
}

int heif_private_reader_seek(int64_t position, void* user_data)
{
    struct sail_heif_reader_context* context = user_data;

/* Seeking takes a long, which is too narrow for the whole offset range on some platforms. */
#if LONG_MAX < INT64_MAX
    if (position > LONG_MAX || position < LONG_MIN)
    {
        SAIL_LOG_ERROR("HEIF: Position %lld is too large to seek to", (long long)position);
        return -1;
    }
#endif

    sail_status_t status = context->io->seek(context->io->stream, (long)position, SEEK_SET);

    return (status == SAIL_OK) ? 0 : -1;
}

enum heif_reader_grow_status heif_private_reader_wait_for_file_size(int64_t target_size, void* user_data)
{
    struct sail_heif_reader_context* context = user_data;

    size_t size;
    SAIL_TRY_OR_EXECUTE(sail_io_size(context->io, &size),
                        /* on error */ return heif_reader_grow_status_size_beyond_eof);

    /*
     * Our input never grows, so anything past its end will never be reachable. libheif relies on this
     * to stop parsing at the end of the file.
     */
    return (target_size >= 0 && (uint64_t)target_size <= (uint64_t)size) ? heif_reader_grow_status_size_reached
                                                                         : heif_reader_grow_status_size_beyond_eof;
}

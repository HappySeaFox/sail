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

#pragma once

#include <string>
#include <tuple>

#include <sail-common/common.h>
#include <sail-common/status.h>

#include <OpenEXR/ImfChannelList.h>
#include <OpenEXR/ImfCompression.h>
#include <OpenEXR/ImfFrameBuffer.h>
#include <OpenEXR/ImfHeader.h>
#include <OpenEXR/ImfIO.h>
#include <OpenEXR/ImfPixelType.h>

struct sail_io;

namespace sail::openexr
{

/*
 * Information about OpenEXR file channels.
 */
struct ChannelInfo
{
    bool has_y;                                     // Grayscale (Y channel) or Luminance
    bool has_r, has_g, has_b;                       // RGB channels
    bool has_ry, has_by;                            // Chroma channels (YCbCr format)
    bool has_a;                                     // Alpha channel
    OPENEXR_IMF_INTERNAL_NAMESPACE::PixelType type; // HALF, FLOAT, or UINT
    int num_channels;                               // Total number of channels
    int ry_xsampling, ry_ysampling;                 // RY channel subsampling
    int by_xsampling, by_ysampling;                 // BY channel subsampling
    int a_xsampling, a_ysampling;                   // A channel subsampling
};

/*
 * Reads an OpenEXR file straight from a SAIL I/O object. Requires a seekable I/O.
 */
class SailIStream : public OPENEXR_IMF_INTERNAL_NAMESPACE::IStream
{
public:
    explicit SailIStream(struct sail_io* io);

    bool read(char c[], int n) override;
    uint64_t tellg() override;
    void seekg(uint64_t pos) override;

private:
    struct sail_io* m_io;
    uint64_t m_size;
};

/*
 * Writes an OpenEXR file straight into a SAIL I/O object. Requires a seekable I/O as OpenEXR
 * comes back to patch the line offset table.
 */
class SailOStream : public OPENEXR_IMF_INTERNAL_NAMESPACE::OStream
{
public:
    explicit SailOStream(struct sail_io* io);

    void write(const char c[], int n) override;
    uint64_t tellp() override;
    void seekp(uint64_t pos) override;

private:
    struct sail_io* m_io;
};

SailPixelFormat pixel_type_to_sail(int pixel_type, int channel_count);

std::tuple<int, int> sail_to_pixel_type(SailPixelFormat pixel_format);

SailCompression compression_to_sail(int compression);

int sail_compression_to_exr(SailCompression compression);

const char* compression_to_string(int compression);

ChannelInfo analyze_channels(const OPENEXR_IMF_INTERNAL_NAMESPACE::ChannelList& channels);

SailPixelFormat determine_pixel_format(const ChannelInfo& info);

void setup_framebuffer_read(OPENEXR_IMF_INTERNAL_NAMESPACE::FrameBuffer& fb,
                            const ChannelInfo& info,
                            void* pixels,
                            unsigned width,
                            unsigned height,
                            const Imath::Box2i& data_window);

void read_ycbcr_and_convert(OPENEXR_IMF_INTERNAL_NAMESPACE::InputFile& file,
                             const ChannelInfo& info,
                             void* pixels,
                             unsigned width,
                             unsigned height,
                             const IMATH_INTERNAL_NAMESPACE::Box2i& data_window);

void setup_header_write(OPENEXR_IMF_INTERNAL_NAMESPACE::Header& header,
                        SailPixelFormat pixel_format,
                        int width,
                        int height,
                        SailCompression compression);

size_t bytes_per_pixel(const ChannelInfo& info);

} // namespace sail::openexr

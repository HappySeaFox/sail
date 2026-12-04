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

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

#include <Imath/ImathBox.h>
#include <Imath/half.h>
#include <OpenEXR/ImfChannelList.h>
#include <OpenEXR/ImfCompression.h>
#include <OpenEXR/ImfFrameBuffer.h>
#include <OpenEXR/ImfHeader.h>
#include <OpenEXR/ImfInputFile.h>
#include <OpenEXR/ImfPixelType.h>

#include <sail-common/sail-common.h>

#include "helpers.h"

namespace sail::openexr
{

SailPixelFormat pixel_type_to_sail(int pixel_type, int channel_count)
{
    switch (pixel_type)
    {
    case OPENEXR_IMF_INTERNAL_NAMESPACE::HALF:
        switch (channel_count)
        {
        case 1: return SAIL_PIXEL_FORMAT_BPP16_GRAYSCALE_HALF;
        case 2: return SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_ALPHA_HALF;
        case 3: return SAIL_PIXEL_FORMAT_BPP48_RGB_HALF;
        case 4: return SAIL_PIXEL_FORMAT_BPP64_RGBA_HALF;
        }
        break;

    case OPENEXR_IMF_INTERNAL_NAMESPACE::FLOAT:
        switch (channel_count)
        {
        case 1: return SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_FLOAT;
        case 2: return SAIL_PIXEL_FORMAT_BPP64_GRAYSCALE_ALPHA_FLOAT;
        case 3: return SAIL_PIXEL_FORMAT_BPP96_RGB_FLOAT;
        case 4: return SAIL_PIXEL_FORMAT_BPP128_RGBA_FLOAT;
        }
        break;

    case OPENEXR_IMF_INTERNAL_NAMESPACE::UINT:
        switch (channel_count)
        {
        case 1: return SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_UINT;
        case 2: return SAIL_PIXEL_FORMAT_BPP64_GRAYSCALE_ALPHA_UINT;
        case 3: return SAIL_PIXEL_FORMAT_BPP96_RGB_UINT;
        case 4: return SAIL_PIXEL_FORMAT_BPP128_RGBA_UINT;
        }
        break;
    }

    return SAIL_PIXEL_FORMAT_UNKNOWN;
}

std::tuple<int, int> sail_to_pixel_type(SailPixelFormat pixel_format)
{
    switch (pixel_format)
    {
    // HALF formats
    case SAIL_PIXEL_FORMAT_BPP16_GRAYSCALE_HALF:       return {OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, 1};
    case SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_ALPHA_HALF: return {OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, 2};
    case SAIL_PIXEL_FORMAT_BPP48_RGB_HALF:             return {OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, 3};
    case SAIL_PIXEL_FORMAT_BPP64_RGBA_HALF:            return {OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, 4};

    // FLOAT formats
    case SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_FLOAT:       return {OPENEXR_IMF_INTERNAL_NAMESPACE::FLOAT, 1};
    case SAIL_PIXEL_FORMAT_BPP64_GRAYSCALE_ALPHA_FLOAT: return {OPENEXR_IMF_INTERNAL_NAMESPACE::FLOAT, 2};
    case SAIL_PIXEL_FORMAT_BPP96_RGB_FLOAT:             return {OPENEXR_IMF_INTERNAL_NAMESPACE::FLOAT, 3};
    case SAIL_PIXEL_FORMAT_BPP128_RGBA_FLOAT:           return {OPENEXR_IMF_INTERNAL_NAMESPACE::FLOAT, 4};

    // UINT formats
    case SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_UINT:       return {OPENEXR_IMF_INTERNAL_NAMESPACE::UINT, 1};
    case SAIL_PIXEL_FORMAT_BPP64_GRAYSCALE_ALPHA_UINT: return {OPENEXR_IMF_INTERNAL_NAMESPACE::UINT, 2};
    case SAIL_PIXEL_FORMAT_BPP96_RGB_UINT:             return {OPENEXR_IMF_INTERNAL_NAMESPACE::UINT, 3};
    case SAIL_PIXEL_FORMAT_BPP128_RGBA_UINT:           return {OPENEXR_IMF_INTERNAL_NAMESPACE::UINT, 4};

    default: throw std::runtime_error("Unsupported pixel format");
    }
}

SailCompression compression_to_sail(int compression)
{
    switch (compression)
    {
    case OPENEXR_IMF_INTERNAL_NAMESPACE::NO_COMPRESSION:    return SAIL_COMPRESSION_NONE;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::RLE_COMPRESSION:   return SAIL_COMPRESSION_RLE;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::ZIPS_COMPRESSION:  return SAIL_COMPRESSION_ZIPS;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::ZIP_COMPRESSION:   return SAIL_COMPRESSION_ZIP;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::PIZ_COMPRESSION:   return SAIL_COMPRESSION_PIZ;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::PXR24_COMPRESSION: return SAIL_COMPRESSION_PXR24;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::B44_COMPRESSION:   return SAIL_COMPRESSION_B44;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::B44A_COMPRESSION:  return SAIL_COMPRESSION_B44A;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::DWAA_COMPRESSION:  return SAIL_COMPRESSION_DWAA;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::DWAB_COMPRESSION:  return SAIL_COMPRESSION_DWAB;
    default: return SAIL_COMPRESSION_UNKNOWN;
    }
}

int sail_compression_to_exr(SailCompression compression)
{
    switch (compression)
    {
    case SAIL_COMPRESSION_NONE:  return OPENEXR_IMF_INTERNAL_NAMESPACE::NO_COMPRESSION;
    case SAIL_COMPRESSION_RLE:   return OPENEXR_IMF_INTERNAL_NAMESPACE::RLE_COMPRESSION;
    case SAIL_COMPRESSION_ZIPS:  return OPENEXR_IMF_INTERNAL_NAMESPACE::ZIPS_COMPRESSION;
    case SAIL_COMPRESSION_ZIP:   return OPENEXR_IMF_INTERNAL_NAMESPACE::ZIP_COMPRESSION;
    case SAIL_COMPRESSION_PIZ:   return OPENEXR_IMF_INTERNAL_NAMESPACE::PIZ_COMPRESSION;
    case SAIL_COMPRESSION_PXR24: return OPENEXR_IMF_INTERNAL_NAMESPACE::PXR24_COMPRESSION;
    case SAIL_COMPRESSION_B44:   return OPENEXR_IMF_INTERNAL_NAMESPACE::B44_COMPRESSION;
    case SAIL_COMPRESSION_B44A:  return OPENEXR_IMF_INTERNAL_NAMESPACE::B44A_COMPRESSION;
    case SAIL_COMPRESSION_DWAA:  return OPENEXR_IMF_INTERNAL_NAMESPACE::DWAA_COMPRESSION;
    case SAIL_COMPRESSION_DWAB:  return OPENEXR_IMF_INTERNAL_NAMESPACE::DWAB_COMPRESSION;
    default: return OPENEXR_IMF_INTERNAL_NAMESPACE::ZIP_COMPRESSION;
    }
}

const char* compression_to_string(int compression)
{
    switch (compression)
    {
    case OPENEXR_IMF_INTERNAL_NAMESPACE::NO_COMPRESSION: return "NONE";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::RLE_COMPRESSION: return "RLE";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::ZIPS_COMPRESSION: return "ZIPS";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::ZIP_COMPRESSION: return "ZIP";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::PIZ_COMPRESSION: return "PIZ";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::PXR24_COMPRESSION: return "PXR24";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::B44_COMPRESSION: return "B44";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::B44A_COMPRESSION: return "B44A";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::DWAA_COMPRESSION: return "DWAA";
    case OPENEXR_IMF_INTERNAL_NAMESPACE::DWAB_COMPRESSION: return "DWAB";
    default: return "UNKNOWN";
    }
}

namespace
{

void seek_io(sail_io* io, uint64_t position)
{
/* Seeking takes a long, which is too narrow for the whole offset range on some platforms. */
#if LONG_MAX < INT64_MAX
    if (position > static_cast<uint64_t>(LONG_MAX))
    {
        throw std::runtime_error("Position is too large to seek to");
    }
#endif

    if (io->seek(io->stream, static_cast<long>(position), SEEK_SET) != SAIL_OK)
    {
        throw std::runtime_error("Failed to seek the I/O stream");
    }
}

uint64_t tell_io(sail_io* io)
{
    size_t position;

    if (io->tell(io->stream, &position) != SAIL_OK)
    {
        throw std::runtime_error("Failed to get the I/O stream position");
    }

    return position;
}

} // namespace

SailIStream::SailIStream(struct sail_io* io)
    : OPENEXR_IMF_INTERNAL_NAMESPACE::IStream("SAIL I/O")
    , m_io(io)
    , m_size(0)
{
    size_t size;

    if (sail_io_size(m_io, &size) != SAIL_OK)
    {
        throw std::runtime_error("Failed to get the I/O stream size");
    }

    m_size = size;

    /* Don't rely on the stream being positioned at the beginning. */
    seek_io(m_io, 0);
}

bool SailIStream::read(char c[], int n)
{
    if (n < 0)
    {
        throw std::runtime_error("Negative number of bytes to read");
    }

    if (m_io->strict_read(m_io->stream, c, static_cast<size_t>(n)) != SAIL_OK)
    {
        throw std::runtime_error("Failed to read from the I/O stream");
    }

    /* OpenEXR expects false when the last byte of the stream has just been read. */
    return tell_io(m_io) < m_size;
}

uint64_t SailIStream::tellg()
{
    return tell_io(m_io);
}

void SailIStream::seekg(uint64_t pos)
{
    seek_io(m_io, pos);
}

SailOStream::SailOStream(struct sail_io* io)
    : OPENEXR_IMF_INTERNAL_NAMESPACE::OStream("SAIL I/O")
    , m_io(io)
{
    /* Don't rely on the stream being positioned at the beginning. */
    seek_io(m_io, 0);
}

void SailOStream::write(const char c[], int n)
{
    if (n < 0)
    {
        throw std::runtime_error("Negative number of bytes to write");
    }

    if (m_io->strict_write(m_io->stream, c, static_cast<size_t>(n)) != SAIL_OK)
    {
        throw std::runtime_error("Failed to write to the I/O stream");
    }
}

uint64_t SailOStream::tellp()
{
    return tell_io(m_io);
}

void SailOStream::seekp(uint64_t pos)
{
    seek_io(m_io, pos);
}

ChannelInfo analyze_channels(const OPENEXR_IMF_INTERNAL_NAMESPACE::ChannelList& channels)
{
    ChannelInfo info{};
    info.num_channels = 0;

    // Check for standard channels
    auto* y_channel  = channels.findChannel("Y");
    auto* r_channel  = channels.findChannel("R");
    auto* g_channel  = channels.findChannel("G");
    auto* b_channel  = channels.findChannel("B");
    auto* ry_channel = channels.findChannel("RY");
    auto* by_channel = channels.findChannel("BY");
    auto* a_channel  = channels.findChannel("A");

    info.has_y  = (y_channel != nullptr);
    info.has_r  = (r_channel != nullptr);
    info.has_g  = (g_channel != nullptr);
    info.has_b  = (b_channel != nullptr);
    info.has_ry = (ry_channel != nullptr);
    info.has_by = (by_channel != nullptr);
    info.has_a  = (a_channel != nullptr);

    // Store subsampling factors for chroma channels
    if (info.has_ry)
    {
        info.ry_xsampling = ry_channel->xSampling;
        info.ry_ysampling = ry_channel->ySampling;
    }
    else
    {
        info.ry_xsampling = 1;
        info.ry_ysampling = 1;
    }

    if (info.has_by)
    {
        info.by_xsampling = by_channel->xSampling;
        info.by_ysampling = by_channel->ySampling;
    }
    else
    {
        info.by_xsampling = 1;
        info.by_ysampling = 1;
    }

    if (info.has_a)
    {
        info.a_xsampling = a_channel->xSampling;
        info.a_ysampling = a_channel->ySampling;
    }
    else
    {
        info.a_xsampling = 1;
        info.a_ysampling = 1;
    }

    // Determine pixel type (use first available channel)
    const OPENEXR_IMF_INTERNAL_NAMESPACE::Channel* first_channel = nullptr;

    if (info.has_y && info.has_ry && info.has_by)
    {
        first_channel     = y_channel;
        info.num_channels = 3; // Will be converted to RGB
    }
    else if (info.has_y && !info.has_ry && !info.has_by)
    {
        first_channel     = y_channel;
        info.num_channels = 1;
    }
    else if (info.has_r && info.has_g && info.has_b)
    {
        first_channel     = r_channel;
        info.num_channels = 3;
    }

    if (info.has_a)
    {
        info.num_channels++;
        if (!first_channel)
        {
            first_channel = a_channel;
        }
    }

    if (first_channel)
    {
        info.type = first_channel->type;
    }
    else
    {
        // Fallback: iterate through all channels
        auto it = channels.begin();
        if (it != channels.end())
        {
            info.type         = it.channel().type;
            info.num_channels = 1;
        }
        else
        {
            throw std::runtime_error("No channels found in OpenEXR file");
        }
    }

    return info;
}

SailPixelFormat determine_pixel_format(const ChannelInfo& info)
{
    return pixel_type_to_sail(static_cast<int>(info.type), info.num_channels);
}

size_t bytes_per_pixel(const ChannelInfo& info)
{
    size_t bytes_per_channel = 0;

    switch (info.type)
    {
    case OPENEXR_IMF_INTERNAL_NAMESPACE::HALF:  bytes_per_channel = 2; break;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::FLOAT: bytes_per_channel = 4; break;
    case OPENEXR_IMF_INTERNAL_NAMESPACE::UINT:  bytes_per_channel = 4; break;
    default: bytes_per_channel = 2; break;
    }

    return bytes_per_channel * info.num_channels;
}

void setup_framebuffer_read(
    OPENEXR_IMF_INTERNAL_NAMESPACE::FrameBuffer& fb, const ChannelInfo& info, void* pixels, unsigned width, unsigned height, const Imath::Box2i& data_window)
{
    (void)height; // May be unused

    char* base              = static_cast<char*>(pixels);
    const size_t pixel_size = bytes_per_pixel(info);
    const size_t x_stride   = pixel_size;
    const size_t y_stride   = width * pixel_size;

    // Adjust base pointer for data window
    base = base - data_window.min.x * x_stride - data_window.min.y * y_stride;

    if (info.has_y && info.has_ry && info.has_by)
    {
        throw std::runtime_error("YCbCr should be handled via read_ycbcr_and_convert()");
    }
    else if (info.has_y && !info.has_ry && !info.has_by)
    {
        fb.insert("Y", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(info.type, base, x_stride, y_stride));

        if (info.has_a)
        {
            const size_t bytes_per_channel = (info.type == OPENEXR_IMF_INTERNAL_NAMESPACE::HALF) ? 2 : 4;
            fb.insert("A", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(info.type, base + bytes_per_channel, x_stride, y_stride));
        }
    }
    else if (info.has_r && info.has_g && info.has_b)
    {
        const size_t bytes_per_channel = (info.type == OPENEXR_IMF_INTERNAL_NAMESPACE::HALF) ? 2 : 4;
        fb.insert("R", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(info.type, base + 0 * bytes_per_channel, x_stride, y_stride));
        fb.insert("G", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(info.type, base + 1 * bytes_per_channel, x_stride, y_stride));
        fb.insert("B", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(info.type, base + 2 * bytes_per_channel, x_stride, y_stride));

        if (info.has_a)
        {
            fb.insert("A", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(info.type, base + 3 * bytes_per_channel, x_stride, y_stride));
        }
    }
    else
    {
        throw std::runtime_error("Unsupported channel configuration in OpenEXR file");
    }
}

void read_ycbcr_and_convert(OPENEXR_IMF_INTERNAL_NAMESPACE::InputFile& file,
                             const ChannelInfo& info,
                             void* pixels,
                             unsigned width,
                             unsigned height,
                             const Imath::Box2i& data_window)
{
    if (info.type != OPENEXR_IMF_INTERNAL_NAMESPACE::HALF)
    {
        throw std::runtime_error("Only HALF YCbCr is currently supported");
    }

    if (info.ry_xsampling < 1 || info.ry_ysampling < 1 || info.by_xsampling < 1 || info.by_ysampling < 1)
    {
        throw std::runtime_error("Invalid chroma subsampling factors in OpenEXR file");
    }

    // Calculate subsampled dimensions. RY and BY carry their own sampling factors, so a buffer sized
    // after one of them doesn't fit the other.
    const unsigned ry_width  = (width + info.ry_xsampling - 1) / info.ry_xsampling;
    const unsigned ry_height = (height + info.ry_ysampling - 1) / info.ry_ysampling;
    const unsigned by_width  = (width + info.by_xsampling - 1) / info.by_xsampling;
    const unsigned by_height = (height + info.by_ysampling - 1) / info.by_ysampling;

    const auto alpha_width  = info.has_a ? (width + info.a_xsampling - 1) / info.a_xsampling : 0u;
    const auto alpha_height = info.has_a ? (height + info.a_ysampling - 1) / info.a_ysampling : 0u;

    // Allocate temporary buffers for Y, RY, BY and A channels
    std::vector<Imath::half> y_buffer((size_t)width * height);
    std::vector<Imath::half> ry_buffer((size_t)ry_width * ry_height);
    std::vector<Imath::half> by_buffer((size_t)by_width * by_height);
    std::vector<Imath::half> a_buffer((size_t)alpha_width * alpha_height);

    auto* y_base  = reinterpret_cast<char*>(y_buffer.data());
    auto* ry_base = reinterpret_cast<char*>(ry_buffer.data());
    auto* by_base = reinterpret_cast<char*>(by_buffer.data());

    y_base = y_base - data_window.min.x * sizeof(Imath::half) - data_window.min.y * (size_t)width * sizeof(Imath::half);
    ry_base = ry_base - (data_window.min.x / info.ry_xsampling) * sizeof(Imath::half)
              - (data_window.min.y / info.ry_ysampling) * (size_t)ry_width * sizeof(Imath::half);
    by_base = by_base - (data_window.min.x / info.by_xsampling) * sizeof(Imath::half)
              - (data_window.min.y / info.by_ysampling) * (size_t)by_width * sizeof(Imath::half);

    OPENEXR_IMF_INTERNAL_NAMESPACE::FrameBuffer fb;
    fb.insert("Y", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, y_base,
                                                         sizeof(Imath::half), width * sizeof(Imath::half), 1, 1));
    fb.insert("RY", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, ry_base,
                                                          sizeof(Imath::half), ry_width * sizeof(Imath::half),
                                                          info.ry_xsampling, info.ry_ysampling));
    fb.insert("BY", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, by_base,
                                                          sizeof(Imath::half), by_width * sizeof(Imath::half),
                                                          info.by_xsampling, info.by_ysampling));

    if (info.has_a)
    {
        auto* a_base = reinterpret_cast<char*>(a_buffer.data())
                       - (data_window.min.x / info.a_xsampling) * sizeof(Imath::half)
                       - (data_window.min.y / info.a_ysampling) * (size_t)alpha_width * sizeof(Imath::half);

        fb.insert("A", OPENEXR_IMF_INTERNAL_NAMESPACE::Slice(OPENEXR_IMF_INTERNAL_NAMESPACE::HALF, a_base,
                                                             sizeof(Imath::half), alpha_width * sizeof(Imath::half),
                                                             info.a_xsampling, info.a_ysampling));
    }

    file.setFrameBuffer(fb);
    file.readPixels(data_window.min.y, data_window.max.y);

    // Luminance weights
    const auto yw_r = 0.2126f;
    const auto yw_g = 0.7152f;
    const auto yw_b = 0.0722f;

    // Convert YCA to RGB with bilinear upsampling for chroma
    Imath::half* dest = static_cast<Imath::half*>(pixels);

    for (unsigned y = 0; y < height; y++)
    {
        for (unsigned x = 0; x < width; x++)
        {
            // Get Y value (full resolution)
            auto Y = static_cast<float>(y_buffer[y * width + x]);

            // Get RY and BY with bilinear upsampling, each in its own resolution
            const auto ry_cx      = x / info.ry_xsampling;
            const auto ry_cy      = y / info.ry_ysampling;
            const auto ry_cx_next = std::min(ry_cx + 1u, ry_width - 1);
            const auto ry_cy_next = std::min(ry_cy + 1u, ry_height - 1);

            const auto by_cx      = x / info.by_xsampling;
            const auto by_cy      = y / info.by_ysampling;
            const auto by_cx_next = std::min(by_cx + 1u, by_width - 1);
            const auto by_cy_next = std::min(by_cy + 1u, by_height - 1);

            // Bilinear interpolation weights
            const auto ry_fx = (x % info.ry_xsampling) / static_cast<float>(info.ry_xsampling);
            const auto ry_fy = (y % info.ry_ysampling) / static_cast<float>(info.ry_ysampling);
            const auto by_fx = (x % info.by_xsampling) / static_cast<float>(info.by_xsampling);
            const auto by_fy = (y % info.by_ysampling) / static_cast<float>(info.by_ysampling);

            // Interpolate RY
            auto ry00 = static_cast<float>(ry_buffer[ry_cy * ry_width + ry_cx]);
            auto ry10 = static_cast<float>(ry_buffer[ry_cy * ry_width + ry_cx_next]);
            auto ry01 = static_cast<float>(ry_buffer[ry_cy_next * ry_width + ry_cx]);
            auto ry11 = static_cast<float>(ry_buffer[ry_cy_next * ry_width + ry_cx_next]);
            auto RY   = ry00 * (1 - ry_fx) * (1 - ry_fy) + ry10 * ry_fx * (1 - ry_fy) + ry01 * (1 - ry_fx) * ry_fy
                      + ry11 * ry_fx * ry_fy;

            // Interpolate BY
            auto by00 = static_cast<float>(by_buffer[by_cy * by_width + by_cx]);
            auto by10 = static_cast<float>(by_buffer[by_cy * by_width + by_cx_next]);
            auto by01 = static_cast<float>(by_buffer[by_cy_next * by_width + by_cx]);
            auto by11 = static_cast<float>(by_buffer[by_cy_next * by_width + by_cx_next]);
            auto BY   = by00 * (1 - by_fx) * (1 - by_fy) + by10 * by_fx * (1 - by_fy) + by01 * (1 - by_fx) * by_fy
                      + by11 * by_fx * by_fy;

            float r, g, b;
            if (RY == 0.0f && BY == 0.0f)
            {
                r = g = b = Y;
            }
            else
            {
                r = (RY + 1.0f) * Y;
                b = (BY + 1.0f) * Y;
                g = (Y - r * yw_r - b * yw_b) / yw_g;
            }

            *dest++ = Imath::half(r);
            *dest++ = Imath::half(g);
            *dest++ = Imath::half(b);

            if (info.has_a)
            {
                /* Alpha is not interpolated: it is either full resolution or deliberately coarse. */
                const auto ax = std::min(x / info.a_xsampling, alpha_width - 1);
                const auto ay = std::min(y / info.a_ysampling, alpha_height - 1);

                *dest++ = a_buffer[ay * alpha_width + ax];
            }
        }
    }
}


void setup_header_write(
    OPENEXR_IMF_INTERNAL_NAMESPACE::Header& header, SailPixelFormat pixel_format, int width, int height, SailCompression compression)
{
    (void)width;
    (void)height;

    const auto [pixel_type, channel_count] = sail_to_pixel_type(pixel_format);
    const auto exr_pixel_type = static_cast<OPENEXR_IMF_INTERNAL_NAMESPACE::PixelType>(pixel_type);

    // Add channels based on format
    if (pixel_format == SAIL_PIXEL_FORMAT_BPP16_GRAYSCALE_HALF
        || pixel_format == SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_FLOAT
        || pixel_format == SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_UINT
        || pixel_format == SAIL_PIXEL_FORMAT_BPP32_GRAYSCALE_ALPHA_HALF
        || pixel_format == SAIL_PIXEL_FORMAT_BPP64_GRAYSCALE_ALPHA_FLOAT
        || pixel_format == SAIL_PIXEL_FORMAT_BPP64_GRAYSCALE_ALPHA_UINT)
    {
        // Grayscale or Grayscale+Alpha
        header.channels().insert("Y", OPENEXR_IMF_INTERNAL_NAMESPACE::Channel(exr_pixel_type));

        if (channel_count == 2)
        {
            header.channels().insert("A", OPENEXR_IMF_INTERNAL_NAMESPACE::Channel(exr_pixel_type));
        }
    }
    else
    {
        // RGB or RGBA
        header.channels().insert("R", OPENEXR_IMF_INTERNAL_NAMESPACE::Channel(exr_pixel_type));
        header.channels().insert("G", OPENEXR_IMF_INTERNAL_NAMESPACE::Channel(exr_pixel_type));
        header.channels().insert("B", OPENEXR_IMF_INTERNAL_NAMESPACE::Channel(exr_pixel_type));

        if (channel_count == 4)
        {
            header.channels().insert("A", OPENEXR_IMF_INTERNAL_NAMESPACE::Channel(exr_pixel_type));
        }
    }

    // Set compression
    header.compression() = static_cast<OPENEXR_IMF_INTERNAL_NAMESPACE::Compression>(sail_compression_to_exr(compression));
}

} // namespace sail::openexr

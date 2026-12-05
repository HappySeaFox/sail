find_package(libheif CONFIG ${SAIL_CODEC_HEIF_REQUIRED_OPTION})

if (NOT libheif_FOUND)
    return()
endif()

# This will add the following CMake rules to the CMake config for static builds so a client
# application links against the required dependencies:
#
# find_dependency(libheif REQUIRED)
# set_property(TARGET SAIL::sail-codecs APPEND PROPERTY INTERFACE_LINK_LIBRARIES heif)
#
set(SAIL_CODECS_FIND_DEPENDENCIES ${SAIL_CODECS_FIND_DEPENDENCIES} "find_dependency,libheif,heif" PARENT_SCOPE)

# Check HEIF encoder backend bit depth support
# Depends on available backends (x265, kvazaar, etc.) and their configuration
#
cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LIBRARIES heif)

    # Test 8-bit support (always available)
    set(HEIF_CODEC_INFO_PIXEL_FORMATS_8BIT "BPP8-GRAYSCALE;BPP24-RGB;BPP32-RGBA;BPP24-YUV")

    # Test 16-bit support. The packed 10- and 12-bit YUV formats cannot be laid out for libheif
    # planes, so the codec doesn't save them and there is nothing to detect for those depths.
    check_c_source_runs(
        "
        #include <libheif/heif.h>
        int main() {
            struct heif_context* ctx = heif_context_alloc();
            struct heif_encoder* encoder;
            heif_context_get_encoder_for_format(ctx, heif_compression_HEVC, &encoder);
            struct heif_image* img;
            heif_image_create(100, 100, heif_colorspace_monochrome, heif_chroma_monochrome, &img);
            heif_image_add_plane(img, heif_channel_Y, 100, 100, 16);
            struct heif_image_handle* handle;
            struct heif_error err = heif_context_encode_image(ctx, img, encoder, NULL, &handle);
            heif_image_release(img);
            heif_encoder_release(encoder);
            heif_context_free(ctx);
            return (err.code == heif_error_Ok) ? 0 : 1;
        }
        "
        HEIF_HAS_16BIT
    )
cmake_pop_check_state()

# Build pixel format list based on detected bit depths
#
set(HEIF_CODEC_INFO_SAVE_PIXEL_FORMATS "${HEIF_CODEC_INFO_PIXEL_FORMATS_8BIT}")

if (HEIF_HAS_16BIT)
    set(HEIF_CODEC_INFO_SAVE_PIXEL_FORMATS "${HEIF_CODEC_INFO_SAVE_PIXEL_FORMATS};BPP16-GRAYSCALE;BPP48-RGB;BPP64-RGBA;BPP48-YUV")
endif()

# Common codec configuration
#
sail_codec(NAME heif
            SOURCES helpers.h helpers.c io_src.h io_src.c io_dest.h io_dest.c heif.c
            ICON heif.png
            DEPENDENCY_LIBS heif)

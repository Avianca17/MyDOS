#define ZSTD_STATIC_LINKING_ONLY
#include <zstd.h>
#include <pkg/pkg.h>
#include "zstd_alloc.h"
#include <ff.h>

static void *zstd_custom_alloc(void *opaque, size_t size)
{
    (void)opaque;
    return mydos_zstd_malloc((unsigned int)size);
}

static void zstd_custom_free(void *opaque, void *pointer)
{
    (void)opaque;
    mydos_zstd_free(pointer);
}

int mydos_zstd_decompress(const unsigned char *source, unsigned int source_size,
                          unsigned char *destination, unsigned int capacity,
                          unsigned int *destination_size)
{
    if (source == 0 || destination == 0 || destination_size == 0)
    {
        return 0;
    }
    *destination_size = 0;

    mydos_zstd_reset();
    ZSTD_customMem memory = {zstd_custom_alloc, zstd_custom_free, 0};
    ZSTD_DCtx *context = ZSTD_createDCtx_advanced(memory);
    if (context == 0)
    {
        return 0;
    }

    size_t result = ZSTD_decompressDCtx(context, destination, capacity,
                                        source, source_size);
    ZSTD_freeDCtx(context);
    if (ZSTD_isError(result) || result > capacity)
    {
        return 0;
    }
    *destination_size = (unsigned int)result;
    return 1;
}

int mydos_zstd_decompress_stream(FIL *source, unsigned int compressed_size,
                                 FIL *destination, unsigned int output_limit)
{
    if (source == 0 || destination == 0 || compressed_size == 0)
    {
        return 0;
    }

    mydos_zstd_reset();
    ZSTD_customMem mem = {zstd_custom_alloc, zstd_custom_free, 0};
    ZSTD_DStream *stream = ZSTD_createDStream_advanced(mem);
    if (stream == 0)
    {
        return 0;
    }

    size_t result = ZSTD_initDStream(stream);
    if (ZSTD_isError(result))
    {
        ZSTD_freeDStream(stream);
        return 0;
    }

    unsigned char input_buffer[4096];
    unsigned char output_buffer[4096];
    unsigned int input_remaining = compressed_size;
    unsigned int output_total = 0;
    int frame_complete = 0;

    while (input_remaining > 0 && !frame_complete)
    {
        UINT bytes_to_read = input_remaining > sizeof(input_buffer)
                                 ? sizeof(input_buffer)
                                 : input_remaining;
        UINT bytes_read = 0;

        if (f_read(source, input_buffer, bytes_to_read, &bytes_read) != FR_OK ||
            bytes_read != bytes_to_read)
        {
            ZSTD_freeDStream(stream);
            return 0;
        }
        input_remaining -= bytes_read;
        ZSTD_inBuffer input = {input_buffer, bytes_read, 0};

        size_t output_produced;
        do
        {
            size_t input_before = input.pos;
            ZSTD_outBuffer output = {
                output_buffer, sizeof(output_buffer), 0};
            result = ZSTD_decompressStream(stream, &output, &input);
            if (ZSTD_isError(result))
            {
                ZSTD_freeDStream(stream);
                return 0;
            }
            if (output_total > output_limit ||
                output.pos > output_limit - output_total)
            {
                ZSTD_freeDStream(stream);
                return 0;
            }
            if (output.pos != 0)
            {
                UINT bytes_written = 0;
                if (f_write(destination, output_buffer, (UINT)output.pos,
                            &bytes_written) != FR_OK ||
                    bytes_written != output.pos)
                {
                    ZSTD_freeDStream(stream);
                    return 0;
                }
                output_total += (unsigned int)output.pos;
            }

            output_produced = output.pos;
            if (result == 0)
            {
                if (input.pos != input.size || input_remaining != 0)
                {
                    ZSTD_freeDStream(stream);
                    return 0;
                }
                frame_complete = 1;
            }
            else if (input.pos == input_before && output.pos == 0)
            {
                if (input.pos < input.size)
                {
                    ZSTD_freeDStream(stream);
                    return 0;
                }
                break;
            }
        } while (!frame_complete &&
                 (input.pos < input.size ||
                  output_produced == sizeof(output_buffer)));
    }

    ZSTD_freeDStream(stream);
    return frame_complete;
}

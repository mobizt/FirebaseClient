/*
 * SPDX-FileCopyrightText: 2026 Suwatchai K. <suwatchai@outlook.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef CORE_ASYNC_CLIENT_GZIP_DECODER_H
#define CORE_ASYNC_CLIENT_GZIP_DECODER_H

#include <Arduino.h>
#include "./core/AsyncClient/RequestHandler.h"

#if defined(ENABLE_GZIP)

// The maximum deflate window (back reference distance) that the server can use.
#define FIREBASE_GZIP_WINDOW_SIZE 32768
// The output size of each decoding step.
#define FIREBASE_GZIP_OUT_SIZE 256
// The dictionary (history) ring buffer. It is larger than the window so that the bytes
// that were written by a step that was rolled back are never referenced by the redo.
#define FIREBASE_GZIP_DICT_SIZE (FIREBASE_GZIP_WINDOW_SIZE + 4 * FIREBASE_GZIP_OUT_SIZE)
// The input buffer that holds the unconsumed compressed data.
#define FIREBASE_GZIP_IN_SIZE 2048

/**
 * Streaming gzip decoder (uzlib).
 *
 * The compressed data arrives in pieces, while uzlib expects the input of a decoding step to be complete.
 * The decoder state is saved before each step. If the input runs out in the middle of the step,
 * the state is restored and the step is redone when more input arrives.
 */
class GzipDecoder
{
public:
    enum gzip_result
    {
        gzip_continue, // More input is needed.
        gzip_done,     // The end of the compressed stream was reached and the checksum matched.
        gzip_stopped,  // The output function returned false.
        gzip_error     // Invalid or incomplete compressed data.
    };

    // The output function, return false to stop.
    typedef bool (*OutputFunc)(uint8_t *data, size_t len, void *context);

    GzipDecoder() {}
    ~GzipDecoder() { end(); }

    // Not copyable, it owns the buffers.
    GzipDecoder(const GzipDecoder &) = delete;
    GzipDecoder &operator=(const GzipDecoder &) = delete;

    /**
     * Allocate the buffers and initialize the decoder.
     * @return bool false when there is not enough memory.
     */
    bool begin()
    {
        end();
        state = (TINF_DATA *)malloc(sizeof(TINF_DATA));
        saved = (TINF_DATA *)malloc(sizeof(TINF_DATA));
        dict = (uint8_t *)malloc(FIREBASE_GZIP_DICT_SIZE);
        in = (uint8_t *)malloc(FIREBASE_GZIP_IN_SIZE);
        out = (uint8_t *)malloc(FIREBASE_GZIP_OUT_SIZE + 1); // + 1 for null terminator.

        if (!state || !saved || !dict || !in || !out)
        {
            end();
            return false;
        }

        uzlib_init();
        memset(state, 0, sizeof(TINF_DATA));
        uzlib_uncompress_init(state, dict, FIREBASE_GZIP_DICT_SIZE);
        state->source_read_cb = nullptr;
        in_len = 0;
        header_parsed = false;
        done = false;
        return true;
    }

    // Free the buffers.
    void end()
    {
        freeMem(state);
        freeMem(saved);
        freeMem(dict);
        freeMem(in);
        freeMem(out);
        in_len = 0;
        header_parsed = false;
        done = false;
    }

    bool isActive() const { return state != nullptr; }

    bool isDone() const { return done; }

    /**
     * Decode the compressed data.
     * @param data The compressed data.
     * @param len The length of the compressed data.
     * @param last Set true when no more compressed data follows.
     * @param func The output function that receives the decompressed data.
     * The output data buffer has one extra byte after len for the null terminator.
     * @param context The context that passes to the output function.
     * @return gzip_result The result.
     */
    gzip_result write(const uint8_t *data, size_t len, bool last, OutputFunc func, void *context)
    {
        if (!state)
            return gzip_error;

        // The bytes after the end of the compressed stream are ignored.
        if (done)
            return gzip_done;

        if (len)
        {
            if (in_len + len > FIREBASE_GZIP_IN_SIZE)
                return gzip_error;
            memcpy(in + in_len, data, len);
            in_len += len;
        }

        while (true)
        {
            memcpy(saved, state, sizeof(TINF_DATA));

            state->source = in;
            state->source_limit = in + in_len;
            state->eof = false;
            state->dest_start = state->dest = out;
            state->dest_limit = out + FIREBASE_GZIP_OUT_SIZE;

            int res = header_parsed ? uzlib_uncompress_chksum(state) : uzlib_gzip_parse_header(state);

            // The input ran out in the middle of the step, restore and wait for more input.
            if (state->eof)
            {
                memcpy(state, saved, sizeof(TINF_DATA));
                return last ? gzip_error : gzip_continue;
            }

            size_t consumed = state->source - in;
            if (consumed < in_len)
                memmove(in, in + consumed, in_len - consumed);
            in_len -= consumed;

            if (res < 0)
                return gzip_error;

            if (!header_parsed)
            {
                header_parsed = true;
                continue;
            }

            size_t outLen = state->dest - out;
            if (outLen > 0 && !func(out, outLen, context))
                return gzip_stopped;

            if (res == TINF_DONE)
            {
                done = true;
                return gzip_done;
            }
        }
    }

private:
    TINF_DATA *state = nullptr, *saved = nullptr;
    uint8_t *dict = nullptr, *in = nullptr, *out = nullptr;
    size_t in_len = 0;
    bool header_parsed = false, done = false;

    template <typename T>
    void freeMem(T *&p)
    {
        if (p)
            free(p);
        p = nullptr;
    }
};

#endif
#endif

// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "whisper.h"
#include <atomic>
#include <cstring>
#include <string>
#include <vector>
#include <cstdint>
#include <exception>
#include <memory>

#define EXPORT __attribute__((visibility("default")))

static std::atomic<bool> cancelled(false);

static bool abort_callback(void *) {
    return cancelled.load();
}

extern "C" {

EXPORT void lingua_whisper_cancel() {
    cancelled.store(true);
}

EXPORT void lingua_whisper_prepare() {
    cancelled.store(false);
}

EXPORT int lingua_whisper_transcribe(
    const char *model,
    const int16_t *pcm,
    int samples,
    const char *language,
    int threads,
    char *output,
    int capacity
) {
    if (!model || !pcm || samples <= 0 ||
        !output || capacity < 2)
        return -1;

    output[0] = '\0';

    try {
        if (cancelled.load())
            return -2;

        whisper_context_params cp =
            whisper_context_default_params();

        cp.use_gpu = false;

        std::unique_ptr<whisper_context,
                        decltype(&whisper_free)> ctx(
            whisper_init_from_file_with_params(model, cp),
            &whisper_free
        );

        if (!ctx)
            return -3;

        std::vector<float> audio(samples);

        for (int i = 0; i < samples; ++i)
            audio[i] = pcm[i] / 32768.0f;

        whisper_full_params params =
            whisper_full_default_params(
                WHISPER_SAMPLING_GREEDY
            );

        params.n_threads = threads < 1 ? 1 :
                           threads > 4 ? 4 : threads;

        params.language = language;
        params.translate = false;
        params.print_progress = false;
        params.print_realtime = false;
        params.print_timestamps = false;
        params.print_special = false;
        params.no_context = true;
        params.greedy.best_of = 1;
        params.abort_callback = abort_callback;
        params.abort_callback_user_data = nullptr;

        if (cancelled.load())
            return -2;

        int rc = whisper_full(
            ctx.get(), params,
            audio.data(), samples
        );

        if (cancelled.load())
            return -2;

        if (rc != 0)
            return -4;

        std::string result;

        int segments =
            whisper_full_n_segments(ctx.get());

        for (int i = 0; i < segments; ++i) {
            const char *text =
                whisper_full_get_segment_text(
                    ctx.get(), i
                );

            if (text)
                result += text;
        }

        if (result.size() >=
            static_cast<size_t>(capacity))
            return -5;

        std::memcpy(
            output,
            result.c_str(),
            result.size() + 1
        );

        return 0;
    } catch (...) {
        return -6;
    }
}

}

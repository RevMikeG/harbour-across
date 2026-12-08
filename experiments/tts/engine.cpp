// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "sherpa-onnx/c-api/c-api.h"

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>

#define EXPORT __attribute__((visibility("default")))

static std::atomic<bool> cancelled(false);

static int32_t progress_callback(
    const float *, int32_t, float
) {
    return cancelled.load() ? 0 : 1;
}

extern "C" {

EXPORT void lingua_tts_prepare() {
    cancelled.store(false);
}

EXPORT void lingua_tts_cancel() {
    cancelled.store(true);
}

EXPORT void lingua_tts_free(void *audio) {
    std::free(audio);
}

EXPORT int lingua_tts_generate(
    const char *model,
    const char *tokens,
    const char *data_dir,
    const char *text,
    int threads,
    float speed,
    int16_t **output,
    int *samples,
    int *sample_rate
) {
    if (!output || !samples || !sample_rate)
        return -1;

    *output = nullptr;
    *samples = 0;
    *sample_rate = 0;

    if (!model || !tokens || !data_dir ||
        !text || !text[0])
        return -1;

    try {
        if (cancelled.load())
            return -2;

        SherpaOnnxOfflineTtsConfig config{};

        config.model.vits.model = model;
        config.model.vits.tokens = tokens;
        config.model.vits.data_dir = data_dir;
        config.model.vits.noise_scale = 0.667f;
        config.model.vits.noise_scale_w = 0.8f;
        config.model.vits.length_scale = 1.0f;

        config.model.num_threads =
            std::max(1, std::min(4, threads));

        config.model.provider = "cpu";
        config.model.debug = 0;
        config.max_num_sentences = 1;
        config.silence_scale = 0.2f;

        std::unique_ptr<
            const SherpaOnnxOfflineTts,
            decltype(&SherpaOnnxDestroyOfflineTts)
        > tts(
            SherpaOnnxCreateOfflineTts(&config),
            &SherpaOnnxDestroyOfflineTts
        );

        if (!tts)
            return -3;

        if (cancelled.load())
            return -2;

        speed = std::max(0.5f, std::min(2.0f, speed));

        std::unique_ptr<
            const SherpaOnnxGeneratedAudio,
            decltype(&SherpaOnnxDestroyOfflineTtsGeneratedAudio)
        > audio(
            SherpaOnnxOfflineTtsGenerateWithProgressCallback(
                tts.get(),
                text,
                0,
                speed,
                progress_callback
            ),
            &SherpaOnnxDestroyOfflineTtsGeneratedAudio
        );

        if (cancelled.load())
            return -2;

        if (!audio || !audio->samples ||
            audio->n <= 0 || audio->sample_rate <= 0)
            return -4;

        // Limit returned audio to five minutes.
        if (int64_t(audio->n) >
            int64_t(audio->sample_rate) * 300)
            return -5;

        auto *pcm = static_cast<int16_t *>(
            std::malloc(
                size_t(audio->n) * sizeof(int16_t)
            )
        );

        if (!pcm)
            return -6;

        for (int32_t i = 0; i < audio->n; ++i) {
            float value = audio->samples[i];

            if (!std::isfinite(value))
                value = 0.0f;

            value = std::max(
                -1.0f, std::min(1.0f, value)
            );

            pcm[i] = static_cast<int16_t>(
                value * 32767.0f
            );
        }

        *output = pcm;
        *samples = audio->n;
        *sample_rate = audio->sample_rate;

        return 0;

    } catch (...) {
        return -7;
    }
}

}

// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.

#include <piper.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#define EXPORT __attribute__((visibility("default")))

namespace {

std::atomic<bool> cancelled{false};

std::mutex engineMutex;

using SynthPtr = std::unique_ptr<
    piper_synthesizer,
    decltype(&piper_free)
>;

SynthPtr cachedSynth(nullptr, &piper_free);

std::string cachedModel;
std::string cachedConfig;
std::string cachedData;

void clearCache()
{
    cachedSynth.reset();

    cachedModel.clear();
    cachedConfig.clear();
    cachedData.clear();
}

}

extern "C" {

EXPORT void lingua_tts_prepare()
{
    cancelled.store(false);
}

EXPORT void lingua_tts_cancel()
{
    cancelled.store(true);
}

EXPORT void lingua_tts_free(void *audio)
{
    std::free(audio);
}

EXPORT void across_piper_clear_cache()
{
    std::lock_guard<std::mutex> lock(engineMutex);

    clearCache();
}

EXPORT int lingua_tts_generate(
    const char *model,
    const char *config,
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

    if (!model || !config || !data_dir ||
        !text || !text[0] ||
        !std::isfinite(speed))
        return -1;

    // Piper's current public API does not expose
    // a thread-count setting.
    (void)threads;

    std::lock_guard<std::mutex> lock(engineMutex);

    try {
        if (cancelled.load())
            return -2;

        if (!cachedSynth ||
            cachedModel != model ||
            cachedConfig != config ||
            cachedData != data_dir) {

            clearCache();

            cachedSynth.reset(
                piper_create(model, config, data_dir)
            );

            if (!cachedSynth)
                return -3;

            cachedModel = model;
            cachedConfig = config;
            cachedData = data_dir;
        }

        if (cancelled.load()) {
            clearCache();
            return -2;
        }

        auto options =
            piper_default_synthesize_options(
                cachedSynth.get()
            );

        speed = std::clamp(speed, 0.5f, 2.0f);

        options.length_scale /= speed;

        if (piper_synthesize_start(
                cachedSynth.get(),
                text,
                &options
            ) != PIPER_OK) {

            clearCache();
            return -4;
        }

        std::vector<int16_t> pcm;

        int rate = 0;
        int chunks = 0;

        for (;;) {
            if (cancelled.load()) {
                clearCache();
                return -2;
            }

            piper_audio_chunk chunk{};

            int status = piper_synthesize_next(
                cachedSynth.get(),
                &chunk
            );

            if (cancelled.load()) {
                clearCache();
                return -2;
            }

            if (status != PIPER_OK &&
                status != PIPER_DONE) {
                clearCache();
                return -4;
            }

            if (++chunks > 1000) {
                clearCache();
                return -5;
            }

            if (chunk.num_samples > 0) {

                if (!chunk.samples ||
                    chunk.sample_rate <= 0 ||
                    chunk.sample_rate > 192000) {

                    clearCache();
                    return -4;
                }

                if (rate &&
                    rate != chunk.sample_rate) {

                    clearCache();
                    return -4;
                }

                rate = chunk.sample_rate;

                const size_t limit =
                    std::min<size_t>(
                        size_t(rate) * 300,
                        19999999
                    );

                if (pcm.size() > limit ||
                    chunk.num_samples >
                        limit - pcm.size()) {

                    clearCache();
                    return -5;
                }

                for (size_t i = 0;
                     i < chunk.num_samples; ++i) {

                    float value = chunk.samples[i];

                    if (!std::isfinite(value))
                        value = 0.0f;

                    value = std::clamp(
                        value, -1.0f, 1.0f
                    );

                    pcm.push_back(
                        static_cast<int16_t>(
                            value * 32767.0f
                        )
                    );
                }
            }

            // PIPER_DONE may contain the final
            // chunk of valid audio.
            if (status == PIPER_DONE)
                break;
        }

        if (cancelled.load()) {
            clearCache();
            return -2;
        }

        if (pcm.empty() || rate <= 0) {
            clearCache();
            return -4;
        }

        auto *result = static_cast<int16_t *>(
            std::malloc(
                pcm.size() * sizeof(int16_t)
            )
        );

        if (!result)
            return -6;

        std::memcpy(
            result,
            pcm.data(),
            pcm.size() * sizeof(int16_t)
        );

        *output = result;
        *samples = static_cast<int>(pcm.size());
        *sample_rate = rate;

        return 0;

    } catch (...) {
        clearCache();
        return -7;
    }
}

}

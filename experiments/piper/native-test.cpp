#include <piper.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>

int main(int argc, char **argv)
{
    if (argc != 6) {
        std::cerr
            << "Usage: native-test MODEL CONFIG DATA OUTPUT TEXT\n";
        return 1;
    }

    std::cout << "Piper version: " << piper_version() << "\n";

    using Clock = std::chrono::steady_clock;

    auto loadStart = Clock::now();

    std::unique_ptr<piper_synthesizer, decltype(&piper_free)>
        synth(piper_create(argv[1], argv[2], argv[3]),
              piper_free);

    if (!synth) {
        std::cerr << "Failed to create synthesizer\n";
        return 2;
    }

    double loadSeconds =
        std::chrono::duration<double>(
            Clock::now() - loadStart).count();

    auto options =
        piper_default_synthesize_options(synth.get());

    std::cout << "Length scale: "
              << options.length_scale << "\n";
    std::cout << "Noise scale: "
              << options.noise_scale << "\n";
    std::cout << "Noise W: "
              << options.noise_w_scale << "\n";

    auto start = Clock::now();

    if (piper_synthesize_start(
            synth.get(), argv[5], &options) != PIPER_OK) {
        std::cerr << "Synthesis start failed\n";
        return 3;
    }

    std::vector<int16_t> audio;
    int sampleRate = 0;
    int chunks = 0;
    double peak = 0;

    while (true) {
        piper_audio_chunk chunk{};

        int status =
            piper_synthesize_next(synth.get(), &chunk);

        if (status < 0) {
            std::cerr << "Synthesis failed\n";
            return 4;
        }

        ++chunks;

        if (chunk.num_samples > 0) {
            if (chunk.sample_rate <= 0 ||
                !chunk.samples) {
                return 5;
            }

            if (sampleRate &&
                sampleRate != chunk.sample_rate) {
                return 5;
            }

            sampleRate = chunk.sample_rate;
        }

        std::cout << "Chunk " << chunks
                  << ": " << chunk.num_samples
                  << " samples\n";

        std::cout << "Phoneme IDs:";

        for (size_t i = 0;
             i < chunk.num_phoneme_ids; ++i) {
            std::cout << " " << chunk.phoneme_ids[i];
        }

        std::cout << "\n";

        for (size_t i = 0; i < chunk.num_samples; ++i) {
            float sample = chunk.samples[i];

            if (!std::isfinite(sample)) {
                std::cerr << "Invalid audio sample\n";
                return 6;
            }

            peak = std::max(
                peak, static_cast<double>(std::abs(sample)));

            sample = std::clamp(sample, -1.0f, 1.0f);

            audio.push_back(
                static_cast<int16_t>(sample * 32767));
        }

        if (status == PIPER_DONE)
            break;

        if (status != PIPER_OK || chunks > 1000)
            return 7;
    }

    double seconds =
        std::chrono::duration<double>(
            Clock::now() - start).count();

    if (audio.empty() || sampleRate <= 0 || peak == 0)
        return 8;

    std::ofstream out(argv[4], std::ios::binary);

    if (!out)
        return 9;

    auto u16 = [&](uint16_t n) {
        out.put(n & 255);
        out.put((n >> 8) & 255);
    };

    auto u32 = [&](uint32_t n) {
        for (int i = 0; i < 4; ++i)
            out.put((n >> (8 * i)) & 255);
    };

    uint32_t bytes = audio.size() * sizeof(int16_t);

    out.write("RIFF", 4);
    u32(36 + bytes);
    out.write("WAVEfmt ", 8);
    u32(16);
    u16(1);
    u16(1);
    u32(sampleRate);
    u32(sampleRate * 2);
    u16(2);
    u16(16);
    out.write("data", 4);
    u32(bytes);

    for (int16_t sample : audio)
        u16(static_cast<uint16_t>(sample));

    out.close();

    if (!out)
        return 9;

    double duration =
        static_cast<double>(audio.size()) / sampleRate;

    std::cout << "Model load seconds: " << loadSeconds << "\n";
    std::cout << "Synthesis seconds: " << seconds << "\n";
    std::cout << "Audio duration: " << duration << "\n";
    std::cout << "Real-time factor: " << seconds / duration << "\n";
    std::cout << "Peak amplitude: " << peak << "\n";
    std::cout << "Sample rate: " << sampleRate << "\n";
    std::cout << "PASS: Audio generated\n";

    return 0;
}

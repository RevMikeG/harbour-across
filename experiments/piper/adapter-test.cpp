// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 Mike Green and contributors.

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <algorithm>

extern "C" {
    void lingua_tts_prepare();
    void lingua_tts_cancel();
    void lingua_tts_free(void *);
    void across_piper_clear_cache();

    int lingua_tts_generate(
        const char *, const char *, const char *,
        const char *, int, float,
        int16_t **, int *, int *
    );
}

struct Result {
    int code;
    int samples;
    int rate;
    double seconds;
    bool valid;
};

Result generate(
    const std::string &root,
    const std::string &data,
    const std::string &text,
    float speed,
    bool prepare = true
) {
    if (prepare)
        lingua_tts_prepare();

    int16_t *pcm = nullptr;
    int samples = 0;
    int rate = 0;

    auto start = std::chrono::steady_clock::now();

    int code = lingua_tts_generate(
        (root + "/model.onnx").c_str(),
        (root + "/model.onnx.json").c_str(),
        data.c_str(),
        text.c_str(),
        4,
        speed,
        &pcm,
        &samples,
        &rate
    );

    double seconds =
        std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start
        ).count();

    bool valid = false;

    if (code == 0 && pcm && samples > 0 && rate > 0) {
        valid = std::any_of(
            pcm, pcm + samples,
            [](int16_t sample) { return sample != 0; }
        );
    }

    lingua_tts_free(pcm);

    std::cout
        << "Code: " << code
        << " | Samples: " << samples
        << " | Rate: " << rate
        << " | Seconds: " << seconds
        << " | Audio: "
        << (rate > 0 ? double(samples) / rate : 0)
        << "\n";

    return {code, samples, rate, seconds, valid};
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        std::cerr
            << "Usage: adapter-test MODEL1 MODEL2 DATA\n";
        return 1;
    }

    std::string model1 = argv[1];
    std::string model2 = argv[2];
    std::string data = argv[3];

    const std::string text =
        "Welcome to Across. My boy saw a brown cow today.";

    int passed = 0;
    int failed = 0;

    auto check = [&](bool success, const char *name) {
        std::cout << (success ? "PASS: " : "FAIL: ")
                  << name << "\n\n";

        if (success)
            ++passed;
        else
            ++failed;
    };

    across_piper_clear_cache();

    std::cout << "=== Cold synthesis ===\n";
    auto cold = generate(model1, data, text, 1.0f);
    check(cold.valid, "Cold synthesis");

    std::cout << "=== Warm synthesis ===\n";
    auto warm = generate(model1, data, text, 1.0f);
    check(warm.valid, "Repeated synthesis");

    if (warm.seconds > 0)
        std::cout << "Cold/warm speed ratio: "
                  << cold.seconds / warm.seconds
                  << "\n\n";

    std::cout << "=== Slow speech ===\n";
    auto slow = generate(model1, data, text, 0.5f);
    check(slow.valid, "Slow speech");

    std::cout << "=== Fast speech ===\n";
    auto fast = generate(model1, data, text, 2.0f);
    check(fast.valid, "Fast speech");

    check(
        slow.valid && warm.valid && fast.valid &&
        slow.samples > warm.samples &&
        fast.samples < warm.samples,
        "Speech speed changes audio duration"
    );

    std::cout << "=== Pre-cancelled request ===\n";
    lingua_tts_prepare();
    lingua_tts_cancel();

    auto cancelled = generate(
        model1, data, text, 1.0f, false
    );

    check(
        cancelled.code == -2 &&
        cancelled.samples == 0 &&
        !cancelled.valid,
        "Cancellation before inference"
    );

    std::cout << "=== Cancellation during synthesis ===\n";

    std::string longText;

    for (int i = 0; i < 15; ++i)
        longText += text + " ";

    lingua_tts_prepare();

    std::thread cancelThread([] {
        std::this_thread::sleep_for(
            std::chrono::milliseconds(100)
        );
        lingua_tts_cancel();
    });

    auto interrupted = generate(
        model1, data, longText, 1.0f, false
    );

    cancelThread.join();

    check(
        interrupted.code == -2 &&
        interrupted.samples == 0 &&
        !interrupted.valid,
        "Cancellation during synthesis"
    );

    std::cout << "=== Recovery after cancellation ===\n";
    check(
        generate(model1, data, text, 1.0f).valid,
        "Recovery after cancellation"
    );

    std::cout << "=== Switch voice ===\n";
    check(
        generate(
            model2, data,
            "Guten Morgen. Heute scheint die Sonne.",
            1.0f
        ).valid,
        "Switch to German voice"
    );

    std::cout << "=== Switch back ===\n";
    check(
        generate(model1, data, text, 1.0f).valid,
        "Switch back to English voice"
    );

    std::cout << "=== Clear cache ===\n";
    across_piper_clear_cache();

    check(
        generate(model1, data, text, 1.0f).valid,
        "Synthesis after cache cleared"
    );

    std::cout << "=== Missing model ===\n";
    auto missing = generate(
        "/nonexistent/across-model",
        data, text, 1.0f
    );

    check(
        missing.code != 0 && !missing.valid,
        "Missing model rejected"
    );

    check(
        generate(model1, data, text, 1.0f).valid,
        "Recovery after invalid model"
    );

    across_piper_clear_cache();

    std::cout << "\n=== FINAL RESULTS ===\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    return failed == 0 ? 0 : 1;
}

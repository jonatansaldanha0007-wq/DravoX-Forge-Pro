#include "TuneEngine.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

using namespace mixaura;

int main() {
    TuneEngine engine;
    engine.prepare(48000.0, QualityMode::LowLatency);
    if (engine.getLatencySamples() <= 0) {
        std::fprintf(stderr, "FAIL: valid sample rate produced invalid latency\n");
        return 3;
    }

    // Invalid host sample rates and quality enum values must fall back safely.
    TuneEngine defensiveEngine;
    defensiveEngine.prepare(std::numeric_limits<double>::quiet_NaN(),
                            static_cast<QualityMode>(77));
    if (defensiveEngine.getLatencySamples() <= 0 ||
        defensiveEngine.getQuality() != QualityMode::LowLatency) {
        std::fprintf(stderr, "FAIL: invalid sample rate/quality did not fall back safely\n");
        return 4;
    }

    EngineParams p;
    p.key = 999;
    p.scale = static_cast<ScaleType>(999);
    p.enabledNotes = 0xFFFF;
    p.retuneMs = std::numeric_limits<float>::quiet_NaN();
    p.amount = std::numeric_limits<float>::infinity();
    p.flexTune = -50.0f;
    p.humanize = 50.0f;
    p.naturalVibrato = std::numeric_limits<float>::quiet_NaN();
    p.tracking = 4.0f;
    p.fineTuneCents = std::numeric_limits<float>::infinity();
    p.transposeSemitones = std::numeric_limits<float>::quiet_NaN();
    p.mix = -2.0f;
    p.mode = static_cast<CorrectionMode>(99);
    p.autoKey = static_cast<AutoKeyMode>(99);
    engine.setParams(p);

    constexpr int block = 256;
    std::vector<float> left(48000), right(48000);
    double phase = 0.0;
    for (size_t i = 0; i < left.size(); ++i) {
        phase += 6.283185307179586 * 220.0 / 48000.0;
        left[i] = 0.25f * static_cast<float>(std::sin(phase));
        right[i] = left[i];
    }
    for (size_t pos = 0; pos < left.size(); pos += block) {
        const int n = static_cast<int>(std::min<size_t>(block, left.size() - pos));
        float* channels[2] = { left.data() + pos, right.data() + pos };
        engine.process(channels, 2, n);
    }

    for (size_t i = 0; i < left.size(); ++i) {
        if (!std::isfinite(left[i]) || !std::isfinite(right[i])) {
            std::fprintf(stderr, "FAIL: non-finite output at sample %zu\n", i);
            return 1;
        }
    }
    if (engine.telemetry.activeMask.load() & 0xF000) {
        std::fprintf(stderr, "FAIL: active note mask escaped 12-bit domain\n");
        return 2;
    }
    std::puts("PASS: invalid host rate/quality fallback; NaN/Inf, out-of-range floats, invalid enums and 12-bit note mask sanitized; 48000 stereo samples finite.");
    return 0;
}

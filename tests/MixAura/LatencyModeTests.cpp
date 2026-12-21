#include "TuneEngine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace mixaura;


static bool detectsTone(double sr, QualityMode mode, double hz)
{
    TuneEngine engine;
    engine.prepare(sr, mode);
    EngineParams params;
    params.scale = ScaleType::Chromatic;
    params.mode = CorrectionMode::HardTune;
    params.retuneMs = 0.1f;
    params.amount = 1.0f;
    params.flexTune = params.humanize = params.naturalVibrato = 0.0f;
    engine.setParams(params);
    const int frames = (int) sr;
    std::vector<float> left((size_t) frames), right((size_t) frames);
    double phase = 0.0;
    for (int i = 0; i < frames; ++i)
    {
        phase += hz / sr;
        left[(size_t) i] = right[(size_t) i] = (float) (0.2 * std::sin(2.0 * 3.141592653589793 * phase));
    }
    for (int offset = 0; offset < frames; offset += 128)
    {
        const int count = std::min(128, frames - offset);
        float* channels[2] = { left.data() + offset, right.data() + offset };
        engine.process(channels, 2, count);
    }
    return engine.telemetry.voiced.load();
}

static bool runRate(double sr)
{
    TuneEngine engine;
    engine.prepare(sr, QualityMode::LowLatency);
    const double liveMs = 1000.0 * engine.getLatencySamples() / sr;
    if (liveMs > 25.0 || liveMs < 20.0)
    {
        std::printf("FAIL LIVE latency sr=%.0f: %.3f ms\n", sr, liveMs);
        return false;
    }

    engine.setQuality(QualityMode::HighQuality);
    const double studioMs = 1000.0 * engine.getLatencySamples() / sr;
    if (studioMs < 33.0 || studioMs > 36.0)
    {
        std::printf("FAIL QUALITY latency sr=%.0f: %.3f ms\n", sr, studioMs);
        return false;
    }

    engine.setQuality(QualityMode::LowLatency);
    if (1000.0 * engine.getLatencySamples() / sr > 25.0)
    {
        std::printf("FAIL return to LIVE sr=%.0f\n", sr);
        return false;
    }

    EngineParams params;
    params.scale = ScaleType::Chromatic;
    params.enabledNotes = 0x0FFF;
    params.mode = CorrectionMode::HardTune;
    params.retuneMs = 0.1f;
    params.amount = 1.0f;
    params.flexTune = 0.0f;
    params.humanize = 0.0f;
    params.naturalVibrato = 0.0f;
    engine.setParams(params);

    const int frames = (int) (sr * 1.5);
    std::vector<float> left((size_t) frames), right((size_t) frames);
    double phase = 0.0;
    for (int i = 0; i < frames; ++i)
    {
        const double t = (double) i / sr;
        const double hz = t < 0.5 ? 73.0 : (t < 1.0 ? 110.0 : 220.0);
        phase += hz / sr;
        const float x = (float) (0.2 * std::sin(2.0 * 3.141592653589793 * phase)
                               + 0.04 * std::sin(4.0 * 3.141592653589793 * phase));
        left[(size_t) i] = x;
        right[(size_t) i] = x * 0.98f;
    }

    for (int offset = 0; offset < frames; offset += 127)
    {
        const int count = std::min(127, frames - offset);
        float* channels[2] = { left.data() + offset, right.data() + offset };
        engine.process(channels, 2, count);
    }

    float peak = 0.0f;
    for (int i = 0; i < frames; ++i)
    {
        if (!std::isfinite(left[(size_t) i]) || !std::isfinite(right[(size_t) i]))
        {
            std::printf("FAIL non-finite output sr=%.0f sample=%d\n", sr, i);
            return false;
        }
        peak = std::max(peak, std::max(std::abs(left[(size_t) i]), std::abs(right[(size_t) i])));
    }
    if (peak >= 1.0f)
    {
        std::printf("FAIL peak sr=%.0f: %.4f\n", sr, peak);
        return false;
    }

    std::printf("PASS sr=%.0f LIVE=%.3f ms QUALITY=%.3f ms peak=%.4f\n", sr, liveMs, studioMs, peak);
    return true;
}

int main()
{
    int failures = 0;
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
        if (!runRate(sr)) ++failures;
    // Explicit, documented tradeoff: LIVE protects the 25 ms budget by passing sub-80.5 Hz
    // material without pitch correction; QUALITY keeps the lower register available.
    const bool liveSkipsBass = !detectsTone(44100.0, QualityMode::LowLatency, 70.0);
    const bool qualityTracksBass = detectsTone(44100.0, QualityMode::HighQuality, 70.0);
    if (!liveSkipsBass || !qualityTracksBass)
    {
        std::puts("FAIL low-bass coverage policy (LIVE pass-through / QUALITY tracks 70 Hz)");
        ++failures;
    }
    else
        std::puts("PASS low-bass coverage policy: LIVE protects <80.5 Hz; QUALITY tracks 70 Hz");
    std::printf("Latency mode tests: %s (%d failures)\n", failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}

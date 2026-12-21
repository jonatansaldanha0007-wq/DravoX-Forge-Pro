#include "TuneEngine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace mixaura;

namespace
{
std::vector<float> makeTone (double sampleRate, double seconds)
{
    std::vector<float> signal ((size_t) (sampleRate * seconds));
    double phase = 0.0;
    for (size_t i = 0; i < signal.size(); ++i)
    {
        phase += 220.0 * std::pow (2.0, 20.0 / 1200.0) / sampleRate;
        signal[i] = (float) (0.24 * std::sin (6.283185307179586 * phase)
                           + 0.08 * std::sin (12.566370614359172 * phase));
    }
    return signal;
}

void processInVariableBlocks (TuneEngine& engine, std::vector<float>& signal)
{
    constexpr int blockSizes[] { 1, 16, 64, 127, 256, 512 };
    size_t position = 0;
    size_t blockIndex = 0;
    while (position < signal.size())
    {
        const auto count = std::min ((size_t) blockSizes[blockIndex % 6], signal.size() - position);
        float* channels[] { signal.data() + position };
        engine.process (channels, 1, (int) count);
        position += count;
        ++blockIndex;
    }
}

bool testTransposeAndLivePitchHistory()
{
    TuneEngine engine;
    engine.prepare (48000.0, QualityMode::LowLatency);
    EngineParams params;
    params.scale = ScaleType::Chromatic;
    params.mode = CorrectionMode::HardTune;
    params.retuneMs = 0.1f;
    params.flexTune = 0.0f;
    params.transposeSemitones = 3.0f;
    engine.setParams (params);
    auto signal = makeTone (48000.0, 1.5);
    processInVariableBlocks (engine, signal);

    const float outputMidi = engine.telemetry.outputMidi.load (std::memory_order_relaxed);
    const float targetMidi = engine.telemetry.targetMidi.load (std::memory_order_relaxed);
    const auto historyEnd = engine.telemetry.pitchHistoryWrite.load (std::memory_order_acquire);
    if (std::abs (targetMidi - 60.0f) > 0.01f || std::abs (outputMidi - 60.0f) > 0.15f
        || historyEnd < 8)
    {
        std::printf ("FAIL transpose/history: target=%.3f output=%.3f history=%u\n",
                     targetMidi, outputMidi, historyEnd);
        return false;
    }

    const auto lastSlot = (historyEnd - 1) % Telemetry::pitchHistorySize;
    const float inputMidi = engine.telemetry.inputPitchHistory[lastSlot].load (std::memory_order_relaxed);
    const float outputHistoryMidi = engine.telemetry.outputPitchHistory[lastSlot].load (std::memory_order_relaxed);
    if (std::abs (inputMidi - 57.2f) > 0.15f || std::abs (outputHistoryMidi - 60.0f) > 0.15f)
    {
        std::printf ("FAIL measured pitch trace: input=%.3f output=%.3f\n", inputMidi, outputHistoryMidi);
        return false;
    }
    return true;
}

bool testPresenceControlChangesAudio()
{
    TuneEngine neutral, shaped;
    neutral.prepare (48000.0, QualityMode::LowLatency);
    shaped.prepare (48000.0, QualityMode::LowLatency);
    EngineParams base;
    base.scale = ScaleType::Chromatic;
    base.amount = 0.0f;
    base.flexTune = 0.0f;
    neutral.setParams (base);
    base.formant = 1.0f;
    shaped.setParams (base);

    auto a = makeTone (48000.0, 0.8);
    auto b = a;
    processInVariableBlocks (neutral, a);
    processInVariableBlocks (shaped, b);
    double difference = 0.0;
    for (size_t i = 2000; i < a.size(); ++i)
        difference += std::abs ((double) a[i] - b[i]);
    difference /= (double) (a.size() - 2000);
    if (!std::isfinite (difference) || difference < 0.0001)
    {
        std::printf ("FAIL vocal presence control had no measurable audio effect: %.8f\n", difference);
        return false;
    }
    return true;
}

bool testDryMixTelemetry()
{
    TuneEngine engine;
    engine.prepare (48000.0, QualityMode::LowLatency);
    EngineParams params;
    params.scale = ScaleType::Chromatic;
    params.mode = CorrectionMode::HardTune;
    params.retuneMs = 0.1f;
    params.flexTune = 0.0f;
    params.mix = 0.0f;
    engine.setParams (params);
    auto signal = makeTone (48000.0, 1.5);
    processInVariableBlocks (engine, signal);
    const float inputMidi = engine.telemetry.inputMidi.load (std::memory_order_relaxed);
    const float outputMidi = engine.telemetry.outputMidi.load (std::memory_order_relaxed);
    if (std::abs (inputMidi - outputMidi) > 0.1f)
    {
        std::printf ("FAIL dry mix telemetry reports corrected pitch: input=%.3f output=%.3f\n",
                     inputMidi, outputMidi);
        return false;
    }
    return true;
}
}

int main()
{
    const bool transpose = testTransposeAndLivePitchHistory();
    const bool presence = testPresenceControlChangesAudio();
    const bool dryMix = testDryMixTelemetry();
    std::printf ("Engine feature checks: transpose/history=%s, presence tone=%s, dry mix telemetry=%s\n",
                 transpose ? "PASS" : "FAIL", presence ? "PASS" : "FAIL", dryMix ? "PASS" : "FAIL");
    return transpose && presence && dryMix ? 0 : 1;
}

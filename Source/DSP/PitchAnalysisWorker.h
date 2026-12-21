#pragma once
#include <JuceHeader.h>
#include "PitchDetector.h"
#include <array>
#include <atomic>

namespace dravox
{
// Single-producer (audio thread), single-consumer (analysis thread) pitch telemetry.
// The audio callback only writes mono samples into a preallocated ring; detection
// runs on this worker and never blocks the host's audio thread.
class PitchAnalysisWorker final : private juce::Thread
{
public:
    PitchAnalysisWorker();
    ~PitchAnalysisWorker() override;

    void prepare(double sampleRate);
    void stop();
    void pushMonoSamples(const float* samples, int count) noexcept;
    float getDetectedHz() const noexcept { return detectedHz.load(std::memory_order_relaxed); }
    float getPitchConfidence() const noexcept { return detectedConfidence.load(std::memory_order_relaxed); }
    void reset() noexcept;

private:
    void run() override;

    static constexpr uint32_t capacity = 16384;
    static constexpr uint32_t mask = capacity - 1;
    static constexpr int windowSize = 2048;
    static constexpr uint32_t hopSize = 512;
    uint32_t decimationFactor = 1;

    std::array<float, capacity> fifo {};
    std::array<float, windowSize> analysisWindow {};
    std::atomic<uint32_t> writeIndex { 0 };
    std::atomic<uint32_t> readIndex { 0 };
    std::atomic<float> detectedHz { 0.0f };
    std::atomic<float> detectedConfidence { 0.0f };
    PitchDetector detector;
};
}

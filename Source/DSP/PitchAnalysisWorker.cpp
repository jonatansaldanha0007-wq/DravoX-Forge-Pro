#include "PitchAnalysisWorker.h"
#include <cmath>

namespace dravox
{
PitchAnalysisWorker::PitchAnalysisWorker() : juce::Thread ("DRAVOX pitch analysis") {}

PitchAnalysisWorker::~PitchAnalysisWorker()
{
    stopThread (1000);
}

void PitchAnalysisWorker::prepare (double sampleRate)
{
    stopThread (1000);
    // Keep analysis cost and latency stable at high host sample rates. A short
    // boxcar decimator is sufficient for F0 tracking; the audio path is untouched.
    decimationFactor = static_cast<uint32_t> (juce::jmax (1, static_cast<int> (std::round (sampleRate / 48000.0))));
    detector.prepare (sampleRate / static_cast<double> (decimationFactor), windowSize);
    reset();
    startThread();
}

void PitchAnalysisWorker::stop()
{
    stopThread (1000);
    reset();
}

void PitchAnalysisWorker::reset() noexcept
{
    writeIndex.store (0, std::memory_order_relaxed);
    readIndex.store (0, std::memory_order_relaxed);
    detectedHz.store (0.0f, std::memory_order_relaxed);
    detectedConfidence.store (0.0f, std::memory_order_relaxed);
    analysisWindow.fill (0.0f);
    detector.reset();
}

void PitchAnalysisWorker::pushMonoSamples (const float* samples, int count) noexcept
{
    if (samples == nullptr || count <= 0)
        return;

    auto write = writeIndex.load (std::memory_order_relaxed);
    const auto read = readIndex.load (std::memory_order_acquire);
    for (int i = 0; i < count; ++i)
    {
        if (static_cast<uint32_t> (write - read) >= capacity - 1)
            break; // Drop telemetry samples rather than ever blocking audio.
        fifo[write & mask] = samples[i];
        ++write;
    }
    writeIndex.store (write, std::memory_order_release);
}

void PitchAnalysisWorker::run()
{
    while (! threadShouldExit())
    {
        auto read = readIndex.load (std::memory_order_relaxed);
        const auto write = writeIndex.load (std::memory_order_acquire);
        const uint32_t rawWindow = static_cast<uint32_t> (windowSize) * decimationFactor;
        if (static_cast<uint32_t> (write - read) >= rawWindow)
        {
            for (int i = 0; i < windowSize; ++i)
            {
                float sum = 0.0f;
                const uint32_t base = read + static_cast<uint32_t> (i) * decimationFactor;
                for (uint32_t k = 0; k < decimationFactor; ++k)
                    sum += fifo[(base + k) & mask];
                analysisWindow[static_cast<size_t> (i)] = sum / static_cast<float> (decimationFactor);
            }

            read += hopSize * decimationFactor;
            readIndex.store (read, std::memory_order_release);
            detectedHz.store (detector.detect (analysisWindow.data(), windowSize), std::memory_order_relaxed);
            detectedConfidence.store (detector.getConfidence(), std::memory_order_relaxed);
        }
        else
        {
            wait (4);
        }
    }
}
}

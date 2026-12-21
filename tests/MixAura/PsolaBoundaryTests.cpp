#include "PsolaShifter.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

int main() {
    constexpr int sampleRate = 48000;
    constexpr int sampleCount = sampleRate * 3;
    constexpr int maxPeriod = 960;
    constexpr int latency = 2 * maxPeriod + 4;

    mixaura::PsolaShifter shifter;
    shifter.allocate(16384, maxPeriod);
    shifter.setLatency(latency);
    shifter.reset();

    float previous = 0.0f;
    float maxStep = 0.0f;
    double energy = 0.0;
    int finiteSamples = 0;

    for (int i = 0; i < sampleCount; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        const double frequency = t < 1.0 ? 220.0 : (t < 2.0 ? 330.0 : 196.0);
        const float input = static_cast<float>(0.25 * std::sin(2.0 * 3.141592653589793 * frequency * t));
        const float period = static_cast<float>(sampleRate / frequency);
        const float ratio = t < 1.0 ? 1.0f : (t < 2.0 ? 1.35f : 0.72f);
        const float output = shifter.process(input, period, ratio);

        if (i >= latency) {
            if (!std::isfinite(output)) {
                std::puts("FAIL: non-finite PSOLA output");
                return 1;
            }
            maxStep = std::max(maxStep, std::abs(output - previous));
            energy += static_cast<double>(output) * output;
            ++finiteSamples;
        }
        previous = output;
    }

    const double rms = std::sqrt(energy / std::max(1, finiteSamples));
    const bool ok = finiteSamples > 0 && maxStep < 0.08f && rms > 0.01 && rms < 0.4;
    std::printf("%s: samples=%d rms=%.6f max_sample_step=%.6f\n",
                ok ? "PASS" : "FAIL", finiteSamples, rms, maxStep);
    return ok ? 0 : 1;
}

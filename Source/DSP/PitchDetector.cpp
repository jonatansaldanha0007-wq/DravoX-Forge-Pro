#include "PitchDetector.h"
#include <cmath>
#include <algorithm>

namespace dravox
{
void PitchDetector::prepare(double sampleRate, int)
{
    sr = juce::jmax(8000.0, sampleRate);
    // Tuned for typical lead vocals while retaining useful low and high notes.
    minLag = juce::jmax(2, static_cast<int>(std::floor(sr / 1200.0)));
    maxLag = juce::jmax(minLag + 2, static_cast<int>(std::ceil(sr / 55.0)));
    difference.assign(static_cast<size_t>(maxLag + 2), 0.0f);
    reset();
}

void PitchDetector::reset()
{
    lastHz = 0.0f;
    confidence = 0.0f;
    std::fill(difference.begin(), difference.end(), 0.0f);
}

float PitchDetector::detect(const float* x, int n)
{
    confidence = 0.0f;
    if (x == nullptr || n < 2 * minLag + 8 || difference.size() <= static_cast<size_t>(maxLag))
        return 0.0f;

    // Reject silence/noise floor and remove DC bias without allocating a copy.
    double mean = 0.0;
    double energy = 0.0;
    for (int i = 0; i < n; ++i) mean += x[i];
    mean /= static_cast<double>(n);
    for (int i = 0; i < n; ++i)
    {
        const double v = static_cast<double>(x[i]) - mean;
        energy += v * v;
    }
    const float rms = static_cast<float>(std::sqrt(energy / static_cast<double>(n)));
    if (! std::isfinite(rms) || rms < 0.0035f)
    {
        lastHz = 0.0f;
        return 0.0f;
    }

    const int upperLag = juce::jmin(maxLag, n / 2);
    if (upperLag <= minLag + 2)
        return 0.0f;

    // YIN difference function. The loop is intentionally on the worker thread.
    difference[0] = 1.0f;
    double runningSum = 0.0;
    for (int tau = 1; tau <= upperLag; ++tau)
    {
        double d = 0.0;
        const int limit = n - tau;
        for (int i = 0; i < limit; ++i)
        {
            const double a = static_cast<double>(x[i]) - mean;
            const double b = static_cast<double>(x[i + tau]) - mean;
            const double delta = a - b;
            d += delta * delta;
        }
        runningSum += d;
        difference[static_cast<size_t>(tau)] = runningSum > 1.0e-20
            ? static_cast<float>(d * static_cast<double>(tau) / runningSum)
            : 1.0f;
    }

    // First convincing local minimum avoids octave errors better than choosing
    // the absolute minimum in strongly harmonic vocal signals.
    constexpr float yinThreshold = 0.14f;
    int bestTau = -1;
    for (int tau = minLag; tau < upperLag; ++tau)
    {
        const float value = difference[static_cast<size_t>(tau)];
        if (value < yinThreshold && value <= difference[static_cast<size_t>(tau + 1)])
        {
            bestTau = tau;
            while (bestTau + 1 < upperLag &&
                   difference[static_cast<size_t>(bestTau + 1)] < difference[static_cast<size_t>(bestTau)])
                ++bestTau;
            break;
        }
    }

    // A relaxed fallback is useful for breathy voices, but low-confidence
    // estimates are never published as a stable note.
    if (bestTau < 0)
    {
        float best = 0.22f;
        for (int tau = minLag; tau <= upperLag; ++tau)
        {
            const float v = difference[static_cast<size_t>(tau)];
            if (v < best) { best = v; bestTau = tau; }
        }
    }
    if (bestTau < 0)
    {
        lastHz = 0.0f;
        return 0.0f;
    }

    // Parabolic interpolation around the YIN minimum for sub-sample accuracy.
    const float left = difference[static_cast<size_t>(juce::jmax(minLag, bestTau - 1))];
    const float centre = difference[static_cast<size_t>(bestTau)];
    const float right = difference[static_cast<size_t>(juce::jmin(upperLag, bestTau + 1))];
    const float denom = left - 2.0f * centre + right;
    const float offset = std::abs(denom) > 1.0e-9f
        ? juce::jlimit(-0.5f, 0.5f, 0.5f * (left - right) / denom) : 0.0f;
    const float period = static_cast<float>(bestTau) + offset;
    const float hz = static_cast<float>(sr) / period;
    confidence = juce::jlimit(0.0f, 1.0f, 1.0f - centre);

    if (! std::isfinite(hz) || hz < 55.0f || hz > 1200.0f || confidence < 0.78f)
    {
        lastHz = 0.0f;
        return 0.0f;
    }

    lastHz = hz;
    return hz;
}
}

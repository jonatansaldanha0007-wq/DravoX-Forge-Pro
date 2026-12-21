#include "PitchShifter.h"
#include <cmath>

namespace dravox
{
void PitchShifter::prepare(double sampleRate, int channels, int)
{
    sr = sampleRate;
    delaySize = juce::jmax(4096, (int) (sr * 0.12));
    delay.setSize(juce::jmax(1, channels), delaySize);
    reset();
}
void PitchShifter::reset() { delay.clear(); writePos = 0; phase = 0.0f; }
void PitchShifter::setRatio(float r) { ratio = juce::jlimit(0.5f, 2.0f, r); }
float PitchShifter::readSample(int ch, float pos) const
{
    const int i0 = ((int) std::floor(pos) % delaySize + delaySize) % delaySize;
    const int i1 = (i0 + 1) % delaySize;
    const float f = pos - std::floor(pos);
    return delay.getSample(ch, i0) + f * (delay.getSample(ch, i1) - delay.getSample(ch, i0));
}
void PitchShifter::process(juce::AudioBuffer<float>& b)
{
    const int channels = juce::jmin(b.getNumChannels(), delay.getNumChannels());
    const int n = b.getNumSamples();
    const float baseDelay = (float) (sr * 0.045);
    for (int i = 0; i < n; ++i)
    {
        phase += (1.0f - ratio) / baseDelay;
        if (phase >= 1.0f) phase -= 1.0f;
        if (phase < 0.0f) phase += 1.0f;
        float p1 = std::fmod((float) writePos - baseDelay + phase * baseDelay + (float) delaySize, (float) delaySize);
        float p2 = std::fmod((float) writePos - baseDelay + (phase + 0.5f - std::floor(phase + 0.5f)) * baseDelay + (float) delaySize, (float) delaySize);
        if (p1 < 0.0f) p1 += (float) delaySize;
        if (p2 < 0.0f) p2 += (float) delaySize;
        const float w1 = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * phase);
        for (int ch = 0; ch < channels; ++ch)
        {
            const float in = b.getSample(ch, i);
            delay.setSample(ch, writePos, in);
            const float a = readSample(ch, p1);
            const float c = readSample(ch, p2);
            b.setSample(ch, i, a * w1 + c * (1.0f - w1));
        }
        writePos = (writePos + 1) % delaySize;
    }
}
}

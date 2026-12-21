#pragma once
#include <JuceHeader.h>

namespace dravox
{
// Prototype dual-head delay pitch shifter. This is a development engine, not a
// phase-coherent studio-grade shifter. Replaceable behind this interface.
class PitchShifter
{
public:
    void prepare(double sampleRate, int channels, int maxBlockSize);
    void reset();
    void setRatio(float newRatio);
    void process(juce::AudioBuffer<float>& buffer);
private:
    juce::AudioBuffer<float> delay;
    double sr = 44100.0;
    int writePos = 0;
    int delaySize = 0;
    float ratio = 1.0f;
    float phase = 0.0f;
    float readSample(int channel, float position) const;
};
}

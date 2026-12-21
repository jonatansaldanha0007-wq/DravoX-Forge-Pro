#pragma once
#include <JuceHeader.h>
#include "DSP/PitchAnalysisWorker.h"
#include "DSP/MixAura/TuneEngine.h"

class DravoxAudioProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    using juce::AudioProcessor::processBlock;
    DravoxAudioProcessor();
    ~DravoxAudioProcessor() override;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return factoryPresets.size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    mixaura::TuneEngine tuneEngine;
    bool syncDetectedKeySelection();
    bool confirmDetectedScale();
    float getDetectedHz() const noexcept { return pitchAnalysis.getDetectedHz(); }
    int getReportedLatencySamples() const noexcept { return reportedLatencySamples.load(std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return postGainOutputLevel.load(std::memory_order_relaxed); }
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    dravox::PitchAnalysisWorker pitchAnalysis;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGain;
    juce::Array<juce::var> factoryPresets;
    int currentProgram = 0;
    void applyFactoryPreset (int index);
    void timerCallback() override;
    std::atomic<int> pendingLatencySamples { 0 }, reportedLatencySamples { 0 };
    std::atomic<int> activeProcessingMode { -1 };
    std::atomic<bool> latencyUpdatePending { false };
    std::atomic<float> postGainOutputLevel { 0.0f };
    int64_t quietSamplesForModeSwitch = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DravoxAudioProcessor)
};

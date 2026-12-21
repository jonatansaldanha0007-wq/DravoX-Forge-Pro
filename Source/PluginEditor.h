#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <memory>
#include <vector>

class DravoxVisualPanel;

class DravoxAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DravoxAudioProcessorEditor (DravoxAudioProcessor&);
    ~DravoxAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawDragonEyeAnimation (juce::Graphics&, juce::Rectangle<float>, float amount, float shimmer);
    static float smoothStep (float) noexcept;
    void createControls();
    void addSlider (const juce::String& id, const juce::String& name,
                    juce::Rectangle<int> bounds);

    DravoxAudioProcessor& processor;
    juce::Random random;
    double nextBlinkMs = 0.0;
    double blinkStartMs = -1.0;
    double animationEpochMs = 0.0;
    float blinkAmount = 0.0f;
    float shimmerPhase = 0.0f;

    static constexpr int designWidth = 1593;
    static constexpr int designHeight = 827;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::TextButton> buttons;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::LookAndFeel_V4> lookAndFeel;
    std::unique_ptr<DravoxVisualPanel> visualPanel;
    juce::TextButton* confirmKeyButton = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DravoxAudioProcessorEditor)
};

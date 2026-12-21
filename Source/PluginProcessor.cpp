#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>
#include <array>

namespace
{
const juce::StringArray noteNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const juce::StringArray scaleNames {
    "Major", "Minor", "Chromatic", "Harmonic Minor", "Melodic Minor",
    "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian",
    "Major Pentatonic", "Minor Pentatonic", "Blues"
};

mixaura::ScaleType scaleTypeForChoice (int choice)
{
    static constexpr mixaura::ScaleType choices[] {
        mixaura::ScaleType::Major, mixaura::ScaleType::NaturalMinor,
        mixaura::ScaleType::Chromatic, mixaura::ScaleType::HarmonicMinor,
        mixaura::ScaleType::MelodicMinor, mixaura::ScaleType::Dorian,
        mixaura::ScaleType::Phrygian, mixaura::ScaleType::Lydian,
        mixaura::ScaleType::Mixolydian, mixaura::ScaleType::Locrian,
        mixaura::ScaleType::MajorPentatonic, mixaura::ScaleType::MinorPentatonic,
        mixaura::ScaleType::Blues
    };
    return juce::isPositiveAndBelow (choice, (int) std::size (choices))
        ? choices[choice] : mixaura::ScaleType::Chromatic;
}

juce::Array<juce::var> readFactoryPresets()
{
    const auto jsonText = juce::String::fromUTF8 (BinaryData::Dravox_Presets_50_json,
                                                   BinaryData::Dravox_Presets_50_jsonSize);
    const auto root = juce::JSON::parse (jsonText);
    if (auto* object = root.getDynamicObject())
        if (auto* presets = object->getProperty ("presets").getArray())
            return *presets;
    return {};
}

void setParameterActual (juce::AudioProcessorValueTreeState& state,
                         const juce::String& id, float actual)
{
    if (auto* p = state.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (actual));
}
}

DravoxAudioProcessor::DravoxAudioProcessor()
: AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                   .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
  parameters (*this, nullptr, "DRAVOX_STATE", createParameterLayout()),
  factoryPresets (readFactoryPresets())
{
    if (factoryPresets.isEmpty())
        factoryPresets.add (juce::var (new juce::DynamicObject()));
    startTimerHz (20);
}

DravoxAudioProcessor::~DravoxAudioProcessor()
{
    stopTimer();
}

juce::AudioProcessorValueTreeState::ParameterLayout DravoxAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "tuneOn", 1 }, "Tune On", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "autoKey", 1 }, "Auto-Key", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "scaleConfirmed", 1 }, "Scale Confirmed", false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Correction Mode", StringArray { "Natural", "Hard Tune" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "processingMode", 1 }, "Processing / Latency", StringArray { "Ao Vivo - Baixa Latência", "Qualidade" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key", noteNames, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", scaleNames, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "correction", 1 }, "Correction", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "retune", 1 }, "Retune Speed", NormalisableRange<float> (0.0f, 400.0f, 0.1f), 15.0f, "ms"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "fineTune", 1 }, "Fine Tune", NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, "ct"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "transpose", 1 }, "Transpose", NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f, "st"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "flex", 1 }, "Flex Tune", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "humanize", 1 }, "Humanize", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "vibrato", 1 }, "Vibrato", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "naturalTracking", 1 }, "Natural Tracking", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 70.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "formant", 1 }, "Vocal Presence", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "throat", 1 }, "Vocal Body", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix / Amount", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, "dB"));
    for (int i = 0; i < 12; ++i)
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "note" + String (i), 1 }, "Allow " + noteNames[i], true));
    return { p.begin(), p.end() };
}

bool DravoxAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    if (input != output) return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void DravoxAudioProcessor::prepareToPlay (double sampleRate, int)
{
    const int quality = (int) parameters.getRawParameterValue ("processingMode")->load();
    tuneEngine.prepare (sampleRate, quality == 0 ? mixaura::QualityMode::LowLatency : mixaura::QualityMode::HighQuality);
    activeProcessingMode.store (quality, std::memory_order_relaxed);
    reportedLatencySamples.store (tuneEngine.getLatencySamples(), std::memory_order_relaxed);
    setLatencySamples (tuneEngine.getLatencySamples());

    pitchAnalysis.prepare (sampleRate);
    outputGain.reset (sampleRate, 0.025);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("output")->load()));
}

void DravoxAudioProcessor::releaseResources()
{
    pitchAnalysis.stop();
}

void DravoxAudioProcessor::timerCallback()
{
    if (! latencyUpdatePending.exchange (false, std::memory_order_acq_rel))
        return;
    const int latency = pendingLatencySamples.load (std::memory_order_relaxed);
    setLatencySamples (latency);
    reportedLatencySamples.store (latency, std::memory_order_relaxed);
}

void DravoxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (buffer.getNumChannels(), mixaura::TuneEngine::kMaxChannels);
    const int samples = buffer.getNumSamples();
    if (channels <= 0 || samples <= 0) return;

    // Existing worker remains active for the UI pitch readout. The correction
    // engine performs its own time-aligned YIN analysis in the audio pipeline.
    std::array<float, 1024> monoChunk {};
    for (int start = 0; start < samples; start += (int) monoChunk.size())
    {
        const int count = juce::jmin ((int) monoChunk.size(), samples - start);
        for (int i = 0; i < count; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < channels; ++ch) mono += buffer.getSample (ch, start + i);
            monoChunk[(size_t) i] = mono / (float) channels;
        }
        pitchAnalysis.pushMonoSamples (monoChunk.data(), count);
    }

    // A LIVE/STUDIO switch changes the engine's fixed latency. Apply it only
    // while transport is stopped and input is silent, never mid-phrase.
    const int requestedMode = (int) parameters.getRawParameterValue ("processingMode")->load();
    if (requestedMode != activeProcessingMode.load (std::memory_order_relaxed))
    {
        // Live mode is latency-critical: switch to the low-latency engine
        // immediately. Studio mode remains deferred until stopped and quiet
        // because its longer analysis window can invalidate the current tail.
        if (requestedMode == 0)
        {
            tuneEngine.setQuality (mixaura::QualityMode::LowLatency);
            activeProcessingMode.store (0, std::memory_order_relaxed);
            quietSamplesForModeSwitch = 0;
            pendingLatencySamples.store (tuneEngine.getLatencySamples(), std::memory_order_relaxed);
            latencyUpdatePending.store (true, std::memory_order_release);
        }
        else
        {
            bool hostPositionAvailable = false, transportPlaying = true;
            if (auto* hostPlayHead = getPlayHead())
                if (auto position = hostPlayHead->getPosition())
                {
                    hostPositionAvailable = true;
                    transportPlaying = position->getIsPlaying();
                }
            float peak = 0.0f;
            for (int ch = 0; ch < channels; ++ch)
                for (int i = 0; i < samples; ++i)
                    peak = juce::jmax (peak, std::abs (buffer.getReadPointer (ch)[i]));
            quietSamplesForModeSwitch = peak < 0.001f ? quietSamplesForModeSwitch + samples : 0;
            if ((! hostPositionAvailable || ! transportPlaying) &&
                quietSamplesForModeSwitch >= (int64_t) (getSampleRate() * 0.1))
            {
                tuneEngine.setQuality (mixaura::QualityMode::HighQuality);
                activeProcessingMode.store (requestedMode, std::memory_order_relaxed);
                quietSamplesForModeSwitch = 0;
                pendingLatencySamples.store (tuneEngine.getLatencySamples(), std::memory_order_relaxed);
                latencyUpdatePending.store (true, std::memory_order_release);
            }
        }
    }
    else quietSamplesForModeSwitch = 0;

    mixaura::EngineParams ep;
    ep.key = (int) parameters.getRawParameterValue ("key")->load();
    const int scaleChoice = (int) parameters.getRawParameterValue ("scale")->load();
    ep.scale = scaleTypeForChoice (scaleChoice);
    uint16_t enabled = 0;
    for (int i = 0; i < 12; ++i)
        if (parameters.getRawParameterValue ("note" + juce::String (i))->load() > 0.5f)
            enabled = (uint16_t) (enabled | (1u << i));
    ep.enabledNotes = enabled;
    ep.retuneMs = parameters.getRawParameterValue ("retune")->load();
    ep.amount = parameters.getRawParameterValue ("correction")->load() * 0.01f;
    ep.fineTuneCents = parameters.getRawParameterValue ("fineTune")->load();
    ep.transposeSemitones = parameters.getRawParameterValue ("transpose")->load();
    ep.flexTune = parameters.getRawParameterValue ("flex")->load() * 0.01f;
    ep.humanize = parameters.getRawParameterValue ("humanize")->load() * 0.01f;
    ep.naturalVibrato = parameters.getRawParameterValue ("vibrato")->load() * 0.01f;
    ep.tracking = parameters.getRawParameterValue ("naturalTracking")->load() * 0.01f;
    ep.formant = parameters.getRawParameterValue ("formant")->load() * 0.01f;
    ep.throat = parameters.getRawParameterValue ("throat")->load() * 0.01f;
    ep.mix = parameters.getRawParameterValue ("mix")->load() * 0.01f;
    ep.mode = parameters.getRawParameterValue ("mode")->load() >= 0.5f
            ? mixaura::CorrectionMode::HardTune : mixaura::CorrectionMode::Natural;
    ep.autoKey = parameters.getRawParameterValue ("autoKey")->load() >= 0.5f
               ? mixaura::AutoKeyMode::Detect : mixaura::AutoKeyMode::Off;
    ep.scaleConfirmed = parameters.getRawParameterValue ("scaleConfirmed")->load() >= 0.5f;
    ep.bypass = parameters.getRawParameterValue ("tuneOn")->load() < 0.5f;
    tuneEngine.setParams (ep);
    tuneEngine.process (buffer.getArrayOfWritePointers(), channels, samples);

    const auto targetDb = parameters.getRawParameterValue ("output")->load();
    outputGain.setTargetValue (juce::Decibels::decibelsToGain (targetDb));
    float outputPeak = 0.0f;
    for (int i = 0; i < samples; ++i)
    {
        const auto gain = outputGain.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& sample = buffer.getWritePointer (ch)[i];
            sample *= gain;
            outputPeak = juce::jmax (outputPeak, std::abs (sample));
        }
    }
    postGainOutputLevel.store (outputPeak, std::memory_order_relaxed);
}

void DravoxAudioProcessor::applyFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, factoryPresets.size())) return;
    const auto preset = factoryPresets.getReference (index);
    if (auto* obj = preset.getDynamicObject())
    {
        const auto mode = obj->getProperty ("mode").toString().toLowerCase();
        setParameterActual (parameters, "mode", mode == "hard" ? 1.0f : 0.0f);

        const auto root = obj->getProperty ("root").toString();
        const int keyIndex = noteNames.indexOf (root);
        if (keyIndex >= 0) setParameterActual (parameters, "key", (float) keyIndex);

        const auto scale = obj->getProperty ("scale").toString();
        const int scaleIndex = scaleNames.indexOf (scale, true);
        if (scaleIndex >= 0) setParameterActual (parameters, "scale", (float) scaleIndex);

        const auto setFloat = [this, obj] (const juce::String& jsonName, const juce::String& parameterId)
        {
            const auto value = obj->getProperty (jsonName);
            if (! value.isVoid())
                setParameterActual (parameters, parameterId, (float) value);
        };
        setFloat ("retune_ms", "retune");
        setFloat ("flex_tune_pct", "flex");
        setFloat ("humanize_pct", "humanize");
        setFloat ("formant_pct", "formant");
        setFloat ("throat_pct", "throat");
        setFloat ("mix_pct", "mix");
        setParameterActual (parameters, "correction", 100.0f);
        setParameterActual (parameters, "vibrato", mode == "hard" ? 0.0f : 50.0f);
        setParameterActual (parameters, "naturalTracking", 70.0f);
    }
}

void DravoxAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, factoryPresets.size())) return;
    currentProgram = index;
    applyFactoryPreset (currentProgram);
}

const juce::String DravoxAudioProcessor::getProgramName (int index)
{
    if (! juce::isPositiveAndBelow (index, factoryPresets.size())) return {};
    if (auto* obj = factoryPresets.getReference (index).getDynamicObject())
        return obj->getProperty ("name").toString();
    return "Preset " + juce::String (index + 1);
}

void DravoxAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}

void DravoxAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml && xml->hasTagName (parameters.state.getType()))
    {
        auto restored = juce::ValueTree::fromXml (*xml);
        currentProgram = juce::jlimit (0, factoryPresets.size() - 1, static_cast<int> (restored.getProperty ("currentProgram", 0)));
        restored.removeProperty ("currentProgram", nullptr);
        parameters.replaceState (restored);
    }
}

bool DravoxAudioProcessor::syncDetectedKeySelection()
{
    if (! tuneEngine.telemetry.keyConfirmed.load (std::memory_order_relaxed)) return false;
    const int key = tuneEngine.telemetry.detectedKey.load (std::memory_order_relaxed);
    const int scale = tuneEngine.telemetry.detectedMinor.load (std::memory_order_relaxed) ? 1 : 0;
    setParameterActual (parameters, "key", (float) key);
    setParameterActual (parameters, "scale", (float) scale);
    return true;
}

bool DravoxAudioProcessor::confirmDetectedScale()
{
    if (! tuneEngine.telemetry.keyConfirmed.load (std::memory_order_relaxed)) return false;
    setParameterActual (parameters, "scaleConfirmed", 1.0f);
    return true;
}

juce::AudioProcessorEditor* DravoxAudioProcessor::createEditor() { return new DravoxAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DravoxAudioProcessor(); }

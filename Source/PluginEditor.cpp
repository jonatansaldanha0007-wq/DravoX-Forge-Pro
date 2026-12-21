#include "PluginEditor.h"
#include <cmath>

namespace
{
class MetalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStart, float rotaryEnd,
                           juce::Slider&) override
    {
        juce::ignoreUnused (sliderPos);
        auto r = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        const float cx = r.getCentreX(), cy = r.getCentreY();
        const float radius = juce::jmin (r.getWidth(), r.getHeight()) * 0.43f;
        g.setColour (juce::Colour (0xff080b0e));
        g.fillEllipse (cx - radius - 4.0f, cy - radius + 5.0f, 2.0f * radius + 8.0f, 2.0f * radius + 8.0f);
        juce::ColourGradient metal (juce::Colour (0xff9da9af), cx - radius, cy - radius,
                                    juce::Colour (0xff252c31), cx + radius, cy + radius, false);
        metal.addColour (0.24, juce::Colour (0xffdfe6e8));
        metal.addColour (0.58, juce::Colour (0xff59636a));
        metal.addColour (0.82, juce::Colour (0xff15191c));
        g.setGradientFill (metal);
        g.fillEllipse (cx - radius, cy - radius, 2.0f * radius, 2.0f * radius);
        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.drawEllipse (cx - radius + 1.0f, cy - radius + 1.0f, 2.0f * radius - 2.0f, 2.0f * radius - 2.0f, 1.0f);

        const float angle = rotaryStart + sliderPos * (rotaryEnd - rotaryStart);
        const float px = cx + std::sin (angle) * radius * 0.62f;
        const float py = cy - std::cos (angle) * radius * 0.62f;
        g.setColour (juce::Colour (0xff67d7ff));
        g.drawLine (cx, cy, px, py, 3.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool, bool) override
    {
        auto r = button.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = button.getToggleState();
        juce::ColourGradient bg (on ? juce::Colour (0xff1b6f78) : juce::Colour (0xff343b40),
                                 r.getX(), r.getY(),
                                 on ? juce::Colour (0xff08191d) : juce::Colour (0xff111417),
                                 r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (on ? juce::Colour (0xff78efff) : juce::Colour (0xff9aa6ac));
        g.drawRoundedRectangle (r, 7.0f, 1.2f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        juce::Rectangle<float> r (0.0f, 0.0f, (float) width, (float) height);
        juce::ColourGradient bg (juce::Colour (0xff313940), r.getX(), r.getY(),
                                 juce::Colour (0xff101417), r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r.reduced (1.0f), 7.0f);
        g.setColour (juce::Colour (0xff88eaff));
        g.drawRoundedRectangle (r.reduced (1.0f), 7.0f, 1.0f);
        g.drawText (box.getText(), r.reduced (8.0f), juce::Justification::centredLeft);
        juce::Path arrow;
        arrow.addTriangle ((float) width - 18.0f, (float) height * 0.43f,
                           (float) width - 8.0f, (float) height * 0.43f,
                           (float) width - 13.0f, (float) height * 0.60f);
        g.setColour (juce::Colour (0xff88eaff));
        g.fillPath (arrow);
    }
};

const juce::StringArray noteNames { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const juce::StringArray scaleNames {
    "Major", "Minor", "Chromatic", "Harmonic Minor", "Melodic Minor",
    "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian",
    "Major Pentatonic", "Minor Pentatonic", "Blues"
};
}

class DravoxVisualPanel final : public juce::Component
{
public:
    explicit DravoxVisualPanel (DravoxAudioProcessor& p) : processor (p) {}

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xd90a1014));
        g.fillRoundedRectangle (r, 12.0f);
        g.setColour (juce::Colour (0xff74cbdb).withAlpha (0.45f));
        g.drawRoundedRectangle (r.reduced (1.0f), 12.0f, 1.2f);

        const float left = r.getX() + 38.0f;
        const float top = r.getY() + 26.0f;
        const float w = r.getWidth() - 76.0f;
        const float h = r.getHeight() - 48.0f;
        for (int i = 0; i <= 12; ++i)
        {
            const float x = left + w * i / 12.0f;
            g.setColour (i % 2 ? juce::Colour (0x22a6dce8) : juce::Colour (0x44a6dce8));
            g.drawLine (x, top, x, top + h, 1.0f);
        }
        for (int i = 0; i <= 6; ++i)
        {
            const float y = top + h * i / 6.0f;
            g.setColour (juce::Colour (0x44a6dce8));
            g.drawLine (left, y, left + w, y, 1.0f);
        }

        const auto& telemetry = processor.tuneEngine.telemetry;
        const auto historyEnd = telemetry.pitchHistoryWrite.load (std::memory_order_acquire);
        const auto historyCount = juce::jmin ((uint32_t) mixaura::Telemetry::pitchHistorySize, historyEnd);
        const bool voiced = telemetry.voiced.load (std::memory_order_relaxed);
        const float inputMidi = telemetry.inputMidi.load (std::memory_order_relaxed);
        const float outputMidi = telemetry.outputMidi.load (std::memory_order_relaxed);
        const float graphTop = top + 22.0f;
        const float graphHeight = h - 74.0f;
        auto yForMidi = [graphTop, graphHeight] (float midi) {
            return graphTop + graphHeight * (1.0f - (midi - 36.0f) / 48.0f);
        };
        for (int midi = 36; midi <= 84; midi += 12)
        {
            const float y = yForMidi ((float) midi);
            g.setColour (juce::Colour (0x5598bdc5));
            g.drawHorizontalLine (juce::roundToInt (y), left, left + w);
            g.setColour (juce::Colour (0xffa8bec3));
            g.setFont (10.0f);
            g.drawText (juce::MidiMessage::getMidiNoteName (midi, true, false, 4),
                        juce::Rectangle<float> (r.getX() + 3.0f, y - 8.0f, 31.0f, 16.0f),
                        juce::Justification::centredRight);
        }
        juce::Path inputCurve, outputCurve;
        bool inputConnected = false, outputConnected = false;
        for (uint32_t i = 0; i < historyCount; ++i)
        {
            const auto slot = (historyEnd - historyCount + i) % mixaura::Telemetry::pitchHistorySize;
            const float inMidi = telemetry.inputPitchHistory[slot].load (std::memory_order_relaxed);
            const float outMidi = telemetry.outputPitchHistory[slot].load (std::memory_order_relaxed);
            const float x = left + w * (float) i / (float) juce::jmax (1u, historyCount - 1);
            if (inMidi >= 36.0f && inMidi <= 84.0f)
            {
                if (! inputConnected) inputCurve.startNewSubPath (x, yForMidi (inMidi));
                else inputCurve.lineTo (x, yForMidi (inMidi));
                inputConnected = true;
            }
            else inputConnected = false;
            if (outMidi >= 36.0f && outMidi <= 84.0f)
            {
                if (! outputConnected) outputCurve.startNewSubPath (x, yForMidi (outMidi));
                else outputCurve.lineTo (x, yForMidi (outMidi));
                outputConnected = true;
            }
            else outputConnected = false;
        }
        g.setColour (juce::Colour (0xff51d1ed));
        g.strokePath (inputCurve, juce::PathStrokeType (2.0f));
        g.setColour (juce::Colour (0xff9effbb));
        g.strokePath (outputCurve, juce::PathStrokeType (2.0f));

        g.setColour (juce::Colour (0xffb6f1ff));
        g.setFont (13.0f);
        const auto noteName = voiced
            ? juce::MidiMessage::getMidiNoteName (juce::roundToInt (inputMidi), true, false, 4)
            : juce::String ("NO SIGNAL");
        g.drawText ("DETECTED " + noteName + "   →   OUTPUT "
                        + (voiced ? juce::MidiMessage::getMidiNoteName (juce::roundToInt (outputMidi), true, false, 4)
                                  : juce::String ("--")),
                    juce::Rectangle<float> (left, r.getY() + 5.0f, w * 0.72f, 18.0f),
                    juce::Justification::centredLeft);
        g.drawText (voiced ? "TRACKING" : "NO SIGNAL",
                    juce::Rectangle<float> (left + w * 0.72f, r.getY() + 5.0f, w * 0.28f, 18.0f),
                    juce::Justification::centredRight);

        const float meterY = top + h - 20.0f;
        const float meterW = w * 0.43f;
        const float inLevel = juce::jlimit (0.0f, 1.0f, telemetry.inLevel.load (std::memory_order_relaxed));
        const float outLevel = juce::jlimit (0.0f, 1.0f, processor.getOutputLevel());
        g.setColour (juce::Colour (0xff233239));
        g.fillRoundedRectangle (left + 50.0f, meterY, meterW, 9.0f, 4.0f);
        g.fillRoundedRectangle (left + w * 0.53f + 50.0f, meterY, meterW, 9.0f, 4.0f);
        g.setColour (juce::Colour (0xff51d1ed));
        g.fillRoundedRectangle (left + 50.0f, meterY, meterW * inLevel, 9.0f, 4.0f);
        g.setColour (juce::Colour (0xff9effbb));
        g.fillRoundedRectangle (left + w * 0.53f + 50.0f, meterY, meterW * outLevel, 9.0f, 4.0f);
        g.setColour (juce::Colour (0xffb6f1ff));
        g.setFont (10.0f);
        g.drawText ("IN", left, meterY - 4.0f, 42.0f, 16.0f, juce::Justification::centredLeft);
        g.drawText ("OUT", left + w * 0.53f, meterY - 4.0f, 44.0f, 16.0f, juce::Justification::centredLeft);
    }

private:
    DravoxAudioProcessor& processor;
};

float DravoxAudioProcessorEditor::smoothStep (float x) noexcept
{
    x = juce::jlimit (0.0f, 1.0f, x);
    return x * x * (3.0f - 2.0f * x);
}

DravoxAudioProcessorEditor::DravoxAudioProcessorEditor (DravoxAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lookAndFeel = std::make_unique<MetalLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());
    setResizable (true, true);
    setResizeLimits (1000, 520, 2200, 1142);
    setSize (1593, 827);
    animationEpochMs = juce::Time::getMillisecondCounterHiRes();
    nextBlinkMs = animationEpochMs + 3200.0 + random.nextDouble() * 3600.0;
    createControls();
    startTimerHz (30);
}

DravoxAudioProcessorEditor::~DravoxAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void DravoxAudioProcessorEditor::createControls()
{
    visualPanel = std::make_unique<DravoxVisualPanel> (processor);
    addAndMakeVisible (*visualPanel);

    auto addCombo = [this] (const juce::String& id, juce::Rectangle<int> bounds) {
        auto* c = combos.add (new juce::ComboBox());
        c->setBounds (bounds);
        c->getProperties().set ("designX", bounds.getX());
        c->getProperties().set ("designY", bounds.getY());
        c->getProperties().set ("designW", bounds.getWidth());
        c->getProperties().set ("designH", bounds.getHeight());
        c->setTextWhenNothingSelected (id);
        addAndMakeVisible (c);
        comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
                                    (processor.parameters, id, *c));
        return c;
    };

    addSlider ("correction", "CORRECTION", { 45, 560, 150, 120 });
    addSlider ("retune", "RETUNE", { 205, 560, 150, 120 });
    addSlider ("humanize", "HUMANIZE", { 365, 560, 150, 120 });
    addSlider ("flex", "FLEX TUNE", { 525, 560, 150, 120 });
    addSlider ("vibrato", "VIBRATO", { 685, 560, 150, 120 });
    addSlider ("formant", "PRESENCE", { 845, 560, 150, 120 });
    addSlider ("throat", "BODY", { 1005, 560, 150, 120 });
    addSlider ("mix", "MIX", { 1165, 560, 150, 120 });
    addSlider ("output", "OUTPUT", { 1325, 560, 150, 120 });
    addSlider ("fineTune", "FINE TUNE", { 45, 700, 150, 120 });
    addSlider ("naturalTracking", "TRACKING", { 205, 700, 150, 120 });
    addSlider ("transpose", "TRANSPOSE", { 365, 700, 150, 120 });

    auto* key = addCombo ("key", { 45, 70, 150, 34 });
    key->addItemList (noteNames, 1);
    auto* scale = addCombo ("scale", { 205, 70, 170, 34 });
    scale->addItemList (scaleNames, 1);
    auto* mode = addCombo ("mode", { 385, 70, 170, 34 });
    mode->addItemList (juce::StringArray { "Natural", "Hard Tune" }, 1);
    auto* live = addCombo ("processingMode", { 565, 70, 210, 34 });
    live->addItemList (juce::StringArray { "Live - Low Latency", "Studio - Quality" }, 1);

    auto* preset = combos.add (new juce::ComboBox());
    preset->setBounds (960, 70, 420, 34);
    preset->getProperties().set ("designX", 960);
    preset->getProperties().set ("designY", 70);
    preset->getProperties().set ("designW", 420);
    preset->getProperties().set ("designH", 34);
    preset->setEditableText (false);
    preset->setTextWhenNothingSelected ("SELECT PRESET");
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        preset->addItem (processor.getProgramName (i), i + 1);
    preset->setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
    preset->onChange = [this, preset] {
        processor.setCurrentProgram (preset->getSelectedItemIndex());
    };
    addAndMakeVisible (preset);

    auto addToggle = [this] (const juce::String& id, const juce::String& text, juce::Rectangle<int> bounds) {
        auto* b = buttons.add (new juce::TextButton (text));
        b->setBounds (bounds);
        b->getProperties().set ("designX", bounds.getX());
        b->getProperties().set ("designY", bounds.getY());
        b->getProperties().set ("designW", bounds.getWidth());
        b->getProperties().set ("designH", bounds.getHeight());
        b->setClickingTogglesState (true);
        addAndMakeVisible (b);
        buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
                                     (processor.parameters, id, *b));
        return b;
    };
    addToggle ("tuneOn", "TUNE", { 765, 70, 80, 34 });
    auto* autoKeyButton = addToggle ("autoKey", "AUTO-KEY", { 855, 70, 95, 34 });
    autoKeyButton->onClick = [this, autoKeyButton] {
        if (autoKeyButton->getToggleState())
            if (auto* confirmed = processor.parameters.getParameter ("scaleConfirmed"))
                confirmed->setValueNotifyingHost (confirmed->convertTo0to1 (0.0f));
    };
    confirmKeyButton = buttons.add (new juce::TextButton ("CONFIRM KEY"));
    confirmKeyButton->setBounds (1385, 70, 160, 34);
    confirmKeyButton->getProperties().set ("designX", 1385);
    confirmKeyButton->getProperties().set ("designY", 70);
    confirmKeyButton->getProperties().set ("designW", 160);
    confirmKeyButton->getProperties().set ("designH", 34);
    confirmKeyButton->onClick = [this] {
        if (processor.syncDetectedKeySelection())
            processor.confirmDetectedScale();
    };
    confirmKeyButton->setEnabled (false);
    addAndMakeVisible (confirmKeyButton);

    for (int i = 0; i < 12; ++i)
    {
        auto* b = buttons.add (new juce::TextButton (noteNames[i]));
        b->setBounds (385 + i * 78, 510, 68, 28);
        b->getProperties().set ("designX", 385 + i * 78);
        b->getProperties().set ("designY", 510);
        b->getProperties().set ("designW", 68);
        b->getProperties().set ("designH", 28);
        b->setClickingTogglesState (true);
        addAndMakeVisible (b);
        buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
                                     (processor.parameters, "note" + juce::String (i), *b));
    }
}

void DravoxAudioProcessorEditor::addSlider (const juce::String& id, const juce::String& name,
                                             juce::Rectangle<int> bounds)
{
    auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag,
                                              juce::Slider::NoTextBox));
    s->setName (name);
    s->setBounds (bounds);
    s->getProperties().set ("designX", bounds.getX());
    s->getProperties().set ("designY", bounds.getY());
    s->getProperties().set ("designW", bounds.getWidth());
    s->getProperties().set ("designH", bounds.getHeight());
    s->setTextValueSuffix (id == "fineTune" ? " ct" : id == "output" ? " dB" : id == "retune" ? " ms" : " %");
    addAndMakeVisible (s);
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                                 (processor.parameters, id, *s));
}

void DravoxAudioProcessorEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    shimmerPhase = (float) std::fmod ((now - animationEpochMs) * 0.00022,
                                      juce::MathConstants<double>::twoPi);
    if (blinkStartMs < 0.0 && now >= nextBlinkMs) blinkStartMs = now;
    if (blinkStartMs >= 0.0)
    {
        const double elapsed = now - blinkStartMs;
        if (elapsed < 390.0) blinkAmount = smoothStep ((float) elapsed / 390.0f);
        else if (elapsed < 495.0) blinkAmount = 1.0f;
        else if (elapsed < 1065.0) blinkAmount = 1.0f - smoothStep ((float) (elapsed - 495.0) / 570.0f);
        else
        {
            blinkAmount = 0.0f;
            blinkStartMs = -1.0;
            nextBlinkMs = now + 3900.0 + random.nextDouble() * 5100.0;
        }
    }
    repaint();
    if (visualPanel)
    {
        visualPanel->repaint();
        if (confirmKeyButton)
            confirmKeyButton->setEnabled (processor.tuneEngine.telemetry.keyConfirmed.load (std::memory_order_relaxed));
    }
}

void DravoxAudioProcessorEditor::drawDragonEyeAnimation (juce::Graphics& g,
                                                          juce::Rectangle<float> eye,
                                                          float amount, float shimmer)
{
    const float close = smoothStep (amount);
    const float cx = eye.getCentreX(), cy = eye.getCentreY();
    const float w = eye.getWidth(), h = eye.getHeight();
    const float glintX = cx + std::sin (shimmer) * w * 0.105f;
    const float glintY = cy - h * 0.235f;
    g.setColour (juce::Colour (0xffffd7a0).withAlpha (0.10f * (1.0f - close)));
    g.fillEllipse (glintX - w * 0.055f, glintY - h * 0.025f, w * 0.11f, h * 0.05f);
    if (close < 0.002f) return;
    juce::Graphics::ScopedSaveState state (g);
    juce::Path clip;
    clip.addEllipse (eye);
    g.reduceClipRegion (clip);
    const float seam = cy;
    const float open = 1.0f - close;
    juce::Path upper;
    upper.startNewSubPath (eye.getX() - w * 0.04f, eye.getY() - h * 0.04f);
    upper.lineTo (eye.getRight() + w * 0.04f, eye.getY() - h * 0.04f);
    upper.lineTo (eye.getRight() + w * 0.04f, cy - h * 0.50f * open);
    upper.cubicTo (cx + w * 0.30f, cy - h * 0.40f * open,
                   cx + w * 0.12f, seam - h * 0.015f, cx, seam);
    upper.cubicTo (cx - w * 0.12f, seam - h * 0.015f,
                   cx - w * 0.30f, cy - h * 0.40f * open,
                   eye.getX() - w * 0.04f, cy - h * 0.50f * open);
    upper.closeSubPath();
    juce::ColourGradient grad (juce::Colour (0xff090303), cx, eye.getY(),
                               juce::Colour (0xff45100a), cx, cy, false);
    g.setGradientFill (grad);
    g.fillPath (upper);
}

void DravoxAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient background (juce::Colour (0xff242c32), 0.0f, 0.0f,
                                     juce::Colour (0xff070a0d), (float) getWidth(), (float) getHeight(), false);
    background.addColour (0.38, juce::Colour (0xff11191e));
    g.setGradientFill (background);
    g.fillAll();
    auto frame = getLocalBounds().toFloat().reduced (8.0f);
    g.setColour (juce::Colour (0xff87969b).withAlpha (0.75f));
    g.drawRoundedRectangle (frame, 13.0f, 1.4f);
    g.setColour (juce::Colour (0xff050708).withAlpha (0.75f));
    g.drawRoundedRectangle (frame.reduced (5.0f), 10.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.setFont (juce::Font (juce::FontOptions (21.0f, juce::Font::bold)));
    g.drawText ("DRAVOX  |  FORGE PRO 2027",
                juce::Rectangle<float> (45.0f, 18.0f, 900.0f, 38.0f),
                juce::Justification::left);

    const float sx = getWidth() / (float) designWidth;
    const float sy = getHeight() / (float) designHeight;
    juce::Rectangle<float> eye (designWidth * 0.425f, designHeight * 0.355f,
                                designWidth * 0.150f, designHeight * 0.245f);
    eye = { eye.getX() * sx, eye.getY() * sy, eye.getWidth() * sx, eye.getHeight() * sy };
    drawDragonEyeAnimation (g, eye, blinkAmount, shimmerPhase);

    g.setColour (juce::Colour (0xff9eddeb));
    g.setFont (11.0f);
    for (auto* s : sliders)
    {
        const auto bounds = s->getBounds();
        g.setColour (juce::Colour (0xffa8d5df));
        g.drawText (s->getName(), bounds.getX(), bounds.getY() - 18, bounds.getWidth(), 16,
                    juce::Justification::centred);
        g.setColour (juce::Colour (0xffecf8fa));
        g.drawText (s->getTextFromValue (s->getValue()) + s->getTextValueSuffix(),
                    bounds.getX(), bounds.getBottom() - 18, bounds.getWidth(), 16,
                    juce::Justification::centred);
    }
}

void DravoxAudioProcessorEditor::resized()
{
    const float sx = getWidth() / (float) designWidth;
    const float sy = getHeight() / (float) designHeight;
    if (visualPanel)
        visualPanel->setBounds (juce::roundToInt (365 * sx), juce::roundToInt (120 * sy),
                                juce::roundToInt (865 * sx), juce::roundToInt (330 * sy));
    for (auto* c : combos)
    {
        const int x = (int) c->getProperties()["designX"];
        const int y = (int) c->getProperties()["designY"];
        const int w = (int) c->getProperties()["designW"];
        const int h = (int) c->getProperties()["designH"];
        c->setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                      juce::roundToInt (w * sx), juce::roundToInt (h * sy));
    }
    for (auto* b : buttons)
    {
        const int x = (int) b->getProperties()["designX"];
        const int y = (int) b->getProperties()["designY"];
        const int w = (int) b->getProperties()["designW"];
        const int h = (int) b->getProperties()["designH"];
        b->setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                      juce::roundToInt (w * sx), juce::roundToInt (h * sy));
    }
    for (auto* s : sliders)
    {
        const int x = (int) s->getProperties()["designX"];
        const int y = (int) s->getProperties()["designY"];
        const int w = (int) s->getProperties()["designW"];
        const int h = (int) s->getProperties()["designH"];
        s->setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                      juce::roundToInt (w * sx), juce::roundToInt (h * sy));
    }
}

#pragma once
// Motor completo: deteccao -> decisao musical -> suavizacao -> PSOLA.
// C++17 puro, sem dependencia de JUCE (testavel offline).
#include "KeyDetector.h"
#include "PitchDetector.h"
#include "PsolaShifter.h"
#include "Scales.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <vector>

namespace mixaura {

enum class QualityMode : int { LowLatency = 0, HighQuality = 1 };
enum class CorrectionMode : int { Natural = 0, HardTune = 1 };
enum class AutoKeyMode : int { Off = 0, Detect = 1 };

struct EngineParams {
    int key = 0;
    ScaleType scale = ScaleType::Major;
    uint16_t enabledNotes = 0x0FFF;   // 12 notas, C = bit 0
    float retuneMs = 15.0f;           // 0 .. 400 ms
    float amount = 1.0f;              // intensidade da correcao 0..1
    float flexTune = 0.55f;           // 0..1
    float humanize = 0.25f;           // 0..1
    float naturalVibrato = 0.5f;      // 0..1 (0.5 = vibrato original, 0 = removido, 1 = dobrado)
    float tracking = 1.0f;            // 0 exigente .. 1 relaxado
    float formant = 0.5f;             // 0..1
    float throat = 0.5f;              // 0..1
    float fineTuneCents = 0.0f;        // ajuste global em cents
    float transposeSemitones = 0.0f;   // -12..12 semitons
    float mix = 1.0f;                  // 0 dry .. 1 wet
    CorrectionMode mode = CorrectionMode::Natural;
    AutoKeyMode autoKey = AutoKeyMode::Off;
    bool scaleConfirmed = false;
    bool bypass = false;
};

struct Telemetry {
    std::atomic<float> inputMidi { 0.0f }, outputMidi { 0.0f }, targetMidi { -1.0f };
    std::atomic<float> inLevel { 0.0f }, outLevel { 0.0f };
    std::atomic<bool> voiced { false };
    static constexpr uint32_t pitchHistorySize = 512;
    std::array<std::atomic<float>, pitchHistorySize> inputPitchHistory {};
    std::array<std::atomic<float>, pitchHistorySize> outputPitchHistory {};
    std::atomic<uint32_t> pitchHistoryWrite { 0 };
    std::atomic<int> activeMask { 0x0FFF };
    std::atomic<int> detectedKey { -1 };
    std::atomic<bool> detectedMinor { false }, keyConfirmed { false };
    std::atomic<float> keyConfidence { 0.0f }, keyEvidence { 0.0f };
};

class TuneEngine {
public:
    static constexpr int kMaxChannels = 2;

    void prepare(double sampleRate, QualityMode q); // aloca (thread de mensagens / prepareToPlay)
    void setQuality(QualityMode q);                 // sem alocacao
    QualityMode getQuality() const { return quality; }
    int getLatencySamples() const { return latency; }
    void setParams(const EngineParams& p) {
        // Sanitize at the API boundary: malformed automation/state must never
        // inject NaN/Inf into the real-time DSP or poison its smoothing state.
        const auto finiteOr = [](float value, float fallback) {
            return std::isfinite(value) ? value : fallback;
        };
        EngineParams clean = p;
        clean.key = std::clamp(clean.key, 0, 11);
        const int scaleValue = static_cast<int>(clean.scale);
        if (scaleValue < 0 || scaleValue >= static_cast<int>(ScaleType::NumScales))
            clean.scale = ScaleType::Chromatic;
        clean.enabledNotes = static_cast<uint16_t>(clean.enabledNotes & 0x0FFFu);
        clean.retuneMs = std::clamp(finiteOr(clean.retuneMs, 15.0f), 0.0f, 400.0f);
        clean.amount = std::clamp(finiteOr(clean.amount, 1.0f), 0.0f, 1.0f);
        clean.flexTune = std::clamp(finiteOr(clean.flexTune, 0.55f), 0.0f, 1.0f);
        clean.humanize = std::clamp(finiteOr(clean.humanize, 0.25f), 0.0f, 1.0f);
        clean.naturalVibrato = std::clamp(finiteOr(clean.naturalVibrato, 0.5f), 0.0f, 1.0f);
        clean.tracking = std::clamp(finiteOr(clean.tracking, 1.0f), 0.0f, 1.0f);
        clean.formant = std::clamp(finiteOr(clean.formant, 0.5f), 0.0f, 1.0f);
        clean.throat = std::clamp(finiteOr(clean.throat, 0.5f), 0.0f, 1.0f);
        clean.fineTuneCents = std::clamp(finiteOr(clean.fineTuneCents, 0.0f), -100.0f, 100.0f);
        clean.transposeSemitones = std::clamp(finiteOr(clean.transposeSemitones, 0.0f), -12.0f, 12.0f);
        clean.mix = std::clamp(finiteOr(clean.mix, 1.0f), 0.0f, 1.0f);
        if (clean.mode != CorrectionMode::Natural && clean.mode != CorrectionMode::HardTune)
            clean.mode = CorrectionMode::Natural;
        if (clean.autoKey != AutoKeyMode::Off && clean.autoKey != AutoKeyMode::Detect)
            clean.autoKey = AutoKeyMode::Off;

        if (clean.autoKey != params.autoKey) {
            keyDetector.reset();
            telemetry.keyConfirmed.store(false);
            telemetry.detectedKey.store(-1);
            telemetry.detectedMinor.store(false);
            telemetry.keyConfidence.store(0.0f);
            telemetry.keyEvidence.store(0.0f);
        }
        params = clean;
    }
    void process(float* const* channels, int numChannels, int numSamples);
    void reset();

    Telemetry telemetry;

private:
    void analyseHop();
    void applyControl(const PitchDetector::Result& r);
    uint16_t currentMask() const;
    int chooseTarget(float midi, uint16_t mask) const;
    float coefForMs(float ms) const;

    static constexpr float kHighQualityMinHz = 57.5f, kLowLatencyMinHz = 80.5f, kMaxHz = 1100.0f;
    static constexpr int kFifo = 16;

    EngineParams params;
    QualityMode quality = QualityMode::LowLatency;
    double sr = 44100.0;
    int latency = 0, hop = 256, hopCounter = 0, maxPeriod = 512;

    PitchDetector detector;
    KeyDetector keyDetector;
    std::array<PsolaShifter, kMaxChannels> shifters;

    std::vector<float> analysisRing, frame;
    int64_t aMask = 0, aw = 0;
    std::array<PitchDetector::Result, kFifo> fifo {};
    int64_t fifoW = 0;
    std::array<float, 3> medianBuf {};
    int medianCount = 0;

    // estado musical
    float centre = 0.0f;
    bool wasVoiced = false;
    int currentTarget = -1;
    float sustainSec = 0.0f, unvoicedSec = 0.0f;

    // alvos (por hop) e valores suavizados (por amostra)
    float desiredShift = 0.0f, desiredVib = 0.0f, targetPeriod = 245.0f, retuneCoef = 1.0f;
    float shiftSlow = 0.0f, vibTerm = 0.0f, period = 245.0f, bypassGain = 1.0f;
    float fastCoef = 1.0f, periodCoef = 1.0f, bypassCoef = 1.0f;
    float toneLowA = 0.0f, toneHighA = 0.0f;
    std::array<float, kMaxChannels> lowState {}, lowShelfState {};
};

} // namespace mixaura

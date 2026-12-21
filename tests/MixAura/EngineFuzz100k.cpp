#include "TuneEngine.h"
#include "Presets.h"
#include <algorithm>
#include <array>
#include <set>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_set>

using namespace mixaura;

static uint32_t rngState = 0x51A7C0DEu;
static uint32_t nextU32() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return rngState; }
static float unit() { return (nextU32() & 0x00FFFFFFu) / 16777215.0f; }
static int rangeInt(int lo, int hi) { return lo + (int)(nextU32() % (uint32_t)(hi - lo + 1)); }

int main() {
    // Audit every factory preset: stable unique names, finite values and valid domains.
    std::unordered_set<std::string> names;
    std::set<std::array<float, 7>> profiles;
    for (const auto& p : kPresets) {
        if (!p.name || !*p.name || !names.insert(p.name).second) {
            std::fprintf(stderr, "Preset name missing/duplicated: %s\n", p.name ? p.name : "<null>"); return 1;
        }
        const float v[] = {p.retuneMs,p.amount,p.flexTune,p.humanize,p.vibrato,p.tracking};
        const std::array<float, 7> profile { p.retuneMs, p.amount, p.flexTune, p.humanize,
                                             p.vibrato, p.tracking, (float) p.mode };
        if (!profiles.insert(profile).second) {
            std::fprintf(stderr, "Duplicate parameter profile: %s\n", p.name); return 6;
        }
        for (float x : v) if (!std::isfinite(x)) { std::fprintf(stderr,"Non-finite preset: %s\n",p.name); return 2; }
        if (p.retuneMs < 0 || p.retuneMs > 400 || p.amount < 0 || p.amount > 100 ||
            p.flexTune < 0 || p.flexTune > 100 || p.humanize < 0 || p.humanize > 100 ||
            p.vibrato < 0 || p.vibrato > 100 || p.tracking < 0 || p.tracking > 100 ||
            (p.mode != 0 && p.mode != 1)) {
            std::fprintf(stderr,"Preset out of range: %s\n",p.name); return 3;
        }
    }
    if (names.size() != kPresets.size()) { std::fprintf(stderr,"Expected %zu unique presets, got %zu\n",kPresets.size(),names.size()); return 4; }
    if (profiles.size() != kPresets.size()) { std::fprintf(stderr,"Duplicate factory profiles detected\n"); return 7; }

    TuneEngine engine;
    double sr = 48000.0;
    engine.prepare(sr, QualityMode::LowLatency);
    double phase = 0.0;
    uint64_t samples = 0;
    float peak = 0.0f;
    constexpr int cases = 120000;
    for (int i = 0; i < cases; ++i) {
        if (i == 25000 || i == 50000 || i == 75000) {
            sr = (i == 25000 ? 44100.0 : (i == 50000 ? 96000.0 : 48000.0));
            engine.prepare(sr, (i & 1) ? QualityMode::HighQuality : QualityMode::LowLatency);
        }
        if (i % 4096 == 0 && i != 0) engine.setQuality((i & 4096) ? QualityMode::HighQuality : QualityMode::LowLatency);

        EngineParams p;
        p.key = rangeInt(0,11);
        p.scale = (ScaleType)rangeInt(0,(int)ScaleType::NumScales-1);
        p.enabledNotes = (uint16_t)(nextU32() & 0x0FFFu);
        if (p.enabledNotes == 0) p.enabledNotes = 0x0FFF;
        p.retuneMs = unit() * 400.0f;
        p.amount = unit(); p.flexTune = unit(); p.humanize = unit();
        p.naturalVibrato = unit(); p.tracking = unit();
        p.mode = (CorrectionMode)rangeInt(0,1);
        p.autoKey = (AutoKeyMode)rangeInt(0,1);
        p.scaleConfirmed = (nextU32() & 1u) != 0;
        p.bypass = (nextU32() % 97u) == 0;
        engine.setParams(p);

        const int n = rangeInt(16,64);
        float left[64], right[64];
        const float f0 = 65.0f + unit() * 700.0f;
        const float amp = (i % 101 == 0) ? 0.0f : (0.02f + unit() * 0.85f);
        for (int j=0;j<n;++j) {
            phase += 6.283185307179586 * f0 / sr;
            const float noise = ((unit()*2.0f)-1.0f) * 0.015f;
            const float tone = (float)std::sin(phase) * amp;
            left[j] = tone + noise;
            right[j] = tone * 0.93f - noise * 0.5f;
        }
        float* channels[2] = {left,right};
        engine.process(channels,2,n);
        for (int j=0;j<n;++j) {
            if (!std::isfinite(left[j]) || !std::isfinite(right[j])) {
                std::fprintf(stderr,"Non-finite output at case %d sample %d\n",i,j); return 5;
            }
            peak = std::max(peak,std::max(std::abs(left[j]),std::abs(right[j])));
        }
        samples += (uint64_t)n;
    }
    std::printf("PASS: %d randomized DSP blocks; %llu samples; factory presets unique/in-range; peak=%.6f\n",
                cases,(unsigned long long)samples,peak);
    return 0;
}

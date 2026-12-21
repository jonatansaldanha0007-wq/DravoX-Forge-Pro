// Stress offline do TuneEngine: 20.000 blocos variaveis em 4 sample rates.
// Verifica estabilidade numerica e alternancia de parametros/modos; nao substitui teste em DAW.
#include "TuneEngine.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>
using namespace mixaura;
int main() {
    std::mt19937 rng(20261217);
    std::uniform_int_distribution<int> qdist(0,1), cdist(1,2);
    std::uniform_real_distribution<float> unit(0.0f,1.0f), noise(-1.0f,1.0f);
    const double rates[] = {44100.0,48000.0,88200.0,96000.0};
    int blocks=0, samples=0, invalid=0; double peak=0.0;
    for (double sr : rates) {
        TuneEngine engine; engine.prepare(sr, QualityMode::LowLatency);
        EngineParams p; p.scale=ScaleType::Chromatic; p.retuneMs=5.0f; p.flexTune=0.2f;
        engine.setParams(p); double phase=0.0;
        for (int b=0;b<5000;++b) {
            if (b%127==0) {
                engine.setQuality((QualityMode)qdist(rng));
                p.retuneMs=400.0f*unit(rng); p.amount=unit(rng); p.flexTune=unit(rng);
                p.humanize=unit(rng); p.naturalVibrato=unit(rng); p.tracking=unit(rng);
                p.mode=(CorrectionMode)qdist(rng); p.bypass=(b%254)==0; engine.setParams(p);
            }
            const int n=16; const int channels=cdist(rng);
            std::vector<float> left(n),right(n);
            for(int i=0;i<n;++i) {
                const double f=80.0+420.0*unit(rng); phase+=6.283185307179586*f/sr;
                const float v=(float)(0.22*std::sin(phase)+0.015*noise(rng));
                left[i]=v; right[i]=v*0.97f;
            }
            float* ptrs[2]={left.data(),right.data()}; engine.process(ptrs,channels,n);
            for(int i=0;i<n;++i) for(int c=0;c<channels;++c) {
                const float v=c==0?left[i]:right[i];
                if(!std::isfinite(v)) ++invalid;
                peak=std::max(peak,(double)std::abs(v));
            }
            ++blocks; samples+=n;
        }
    }
    std::printf("blocks=%d samples=%d invalid=%d max_abs_peak=%.6f\n",blocks,samples,invalid,peak);
    return invalid==0 ? 0 : 1;
}


#include "TuneEngine.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>
int main() {
  for (auto q : {mixaura::QualityMode::LowLatency, mixaura::QualityMode::HighQuality}) {
    mixaura::TuneEngine e; e.prepare(48000.0, q);
    mixaura::EngineParams p; p.mode=mixaura::CorrectionMode::HardTune; p.amount=1.0f; p.retuneMs=0.0f; p.flexTune=0.0f; p.humanize=0.0f; p.autoKey=mixaura::AutoKeyMode::Off;
    e.setParams(p);
    std::vector<float> l(48000), r(48000);
    float* ch[2]={l.data(),r.data()};
    for(int i=0;i<48000;i++){ float x=0.12f*std::sin(2.0*3.141592653589793*220.0*i/48000.0); l[i]=x; r[i]=x; }
    e.process(ch,2,48000);
    float peak=0; for(int i=0;i<48000;i++){ if(!std::isfinite(l[i])||!std::isfinite(r[i])) return 3; peak=std::max(peak,std::abs(l[i]));}
    std::printf("mode=%d latency=%d samples (%.2f ms), peak=%.6f, finite=OK\\n",(int)q,e.getLatencySamples(),1000.0*e.getLatencySamples()/48000.0,peak);
  }
}

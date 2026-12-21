#include "TuneEngine.h"
#include "Presets.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace mixaura;

static bool runOne(double sr, QualityMode q, const PresetDef& pr) {
    TuneEngine e; e.prepare(sr,q);
    EngineParams p; p.scale=ScaleType::Chromatic; p.key=0;
    p.retuneMs=pr.retuneMs; p.amount=pr.amount/100.0f; p.flexTune=pr.flexTune/100.0f;
    p.humanize=pr.humanize/100.0f; p.naturalVibrato=pr.vibrato/100.0f;
    p.tracking=pr.tracking/100.0f; p.mode=pr.mode?CorrectionMode::HardTune:CorrectionMode::Natural;
    e.setParams(p);
    const int n=(int)(sr*0.35); std::vector<float> l(n),r(n);
    double phase=0;
    for(int i=0;i<n;++i){
        const double t=i/sr;
        const double f=220.0*std::pow(2.0,(0.28+0.18*std::sin(2*3.141592653589793*5.2*t))/12.0);
        phase += f/sr;
        const float x=(float)(0.18*std::sin(2*3.141592653589793*phase)+0.025*std::sin(2*3.141592653589793*2*phase));
        l[i]=x; r[i]=x*0.97f;
    }
    for(int pos=0;pos<n;pos+=127){
        const int count=std::min(127,n-pos); float* ch[2]={l.data()+pos,r.data()+pos}; e.process(ch,2,count);
    }
    float peak=0; for(int i=0;i<n;++i){ if(!std::isfinite(l[i])||!std::isfinite(r[i])) return false; peak=std::max(peak,std::max(std::abs(l[i]),std::abs(r[i]))); }
    return peak < 1.0f && e.getLatencySamples()>0;
}
static bool testRoboticPitchConvergence() {
    TuneEngine e;
    e.prepare(44100.0, QualityMode::HighQuality);
    EngineParams p;
    p.scale = ScaleType::Chromatic;
    p.mode = CorrectionMode::HardTune;
    p.retuneMs = 0.1f;
    p.amount = 1.0f;
    p.flexTune = 0.0f;
    p.humanize = 0.0f;
    p.naturalVibrato = 0.0f;
    p.tracking = 0.58f;
    e.setParams(p);

    constexpr int total = 44100 * 3;
    std::vector<float> voice((size_t) total);
    double phase = 0.0;
    const double frequency = 220.0 * std::pow(2.0, 35.0 / 1200.0); // A3 + 35 cents
    for (int i = 0; i < total; ++i) {
        phase += frequency / 44100.0;
        voice[(size_t) i] = (float) (0.30 * std::sin(2.0 * 3.141592653589793 * phase)
            + 0.03 * std::sin(4.0 * 3.141592653589793 * phase));
    }

    for (int pos = 0; pos < total; pos += 256) {
        const int count = std::min(256, total - pos);
        float* channels[1] = { voice.data() + pos };
        e.process(channels, 1, count);
    }

    const float input = e.telemetry.inputMidi.load();
    const float target = e.telemetry.targetMidi.load();
    const float output = e.telemetry.outputMidi.load();
    const bool corrected = std::abs(input - output) >= 0.25f;
    const bool converged = target >= 0.0f && std::abs(output - target) < 0.05f;
    if (!corrected || !converged) {
        std::printf("FAIL robotic convergence: input=%.3f target=%.3f output=%.3f\n", input, target, output);
        return false;
    }
    return true;
}

int main(){
    int failed=0;
    if (!testRoboticPitchConvergence()) ++failed;
    if(kPresets.size()!=48){std::puts("FAIL preset count");++failed;}
    int roboticCount=0;
    for(const auto& p:kPresets){
        if(std::string(p.category)=="Robótico"){
            ++roboticCount;
            if(p.mode!=1 || p.retuneMs<0.1f || p.retuneMs>2.0f || p.flexTune!=0.0f || p.humanize!=0.0f || p.vibrato!=0.0f){
                std::printf("FAIL robotic profile configuration: %s\n",p.name); ++failed;
            }
        }
        if(p.amount<99.9f || p.retuneMs>8.0f || p.flexTune>12.0f || p.humanize>5.0f){
            std::printf("FAIL preset profile: %s\n",p.name); ++failed;
        }
        for(double sr:{44100.0,48000.0,88200.0,96000.0}) for(auto q:{QualityMode::LowLatency,QualityMode::HighQuality})
            if(!runOne(sr,q,p)){std::printf("FAIL DSP: %s sr=%.0f q=%d\n",p.name,sr,(int)q);++failed;}
    }
    if(roboticCount!=5){std::printf("FAIL robotic preset count: %d\n",roboticCount);++failed;}
    // Trocas repetidas de qualidade exercitam reset logico e buffers prealocados.
    TuneEngine e; e.prepare(48000,QualityMode::LowLatency);
    std::vector<float> l(256,0.1f),r(256,0.1f);
    for(int k=0;k<1000;++k){e.setQuality((k&1)?QualityMode::HighQuality:QualityMode::LowLatency);float* ch[2]={l.data(),r.data()};e.process(ch,2,256);}
    for(float x:l) if(!std::isfinite(x)){++failed;break;}
    std::printf("Presets=%zu; casos DSP=%d; convergencia pitch robótico=checked; trocas LIVE/STUDIO=1000; falhas=%d\n",kPresets.size(),(int)kPresets.size()*8,failed);
    return failed?1:0;
}

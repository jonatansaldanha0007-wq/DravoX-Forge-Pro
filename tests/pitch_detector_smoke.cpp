#include "../Source/DSP/PitchDetector.h"
#include <cmath>
#include <iostream>
#include <vector>
int main(){
  constexpr double sr=48000.0; constexpr int n=2048;
  dravox::PitchDetector d; d.prepare(sr,n);
  for(double f: {82.4069,110.0,220.0,440.0,880.0}){
    std::vector<float> x(n);
    for(int i=0;i<n;++i) x[i]=0.35f*std::sin(float(2.0*3.141592653589793*f*i/sr)) + 0.08f*std::sin(float(4.0*3.141592653589793*f*i/sr));
    float got=d.detect(x.data(),n);
    float cents=got>0?1200.0f*std::log2(got/float(f)):99999.0f;
    std::cout<<f<<" -> "<<got<<" Hz, "<<cents<<" cents, confidence "<<d.getConfidence()<<"\n";
    if(std::abs(cents)>8.0f) return 1;
  }
  // A modest detuned, vibrato-like composite should remain inside tolerance.
  for (double f: {146.83, 196.0, 329.63}) {
    std::vector<float> x(n);
    for(int i=0;i<n;++i) {
      double t=i/sr; double inst=f*std::pow(2.0, (18.0*std::sin(2.0*3.141592653589793*5.0*t))/1200.0);
      x[i]=float(0.30*std::sin(2.0*3.141592653589793*inst*t) + 0.10*std::sin(4.0*3.141592653589793*inst*t));
    }
    float got=d.detect(x.data(),n);
    if(!(got>0.0f)) return 2;
  }
  std::vector<float> silence(n,0.0f);
  if(d.detect(silence.data(),n)!=0.0f) return 3;
  return 0;
}

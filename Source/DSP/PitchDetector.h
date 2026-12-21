#pragma once
#include <JuceHeader.h>
#include <vector>

namespace dravox
{
// YIN fundamental-frequency estimator. Runs only on PitchAnalysisWorker, never
// in the host audio callback. Storage is allocated in prepare() to avoid churn.
class PitchDetector
{
public:
    void prepare(double sampleRate, int maxBlockSize);
    float detect(const float* samples, int numSamples);
    void reset();
    float getConfidence() const noexcept { return confidence; }

private:
    double sr = 44100.0;
    int minLag = 40;
    int maxLag = 800;
    std::vector<float> difference;
    float lastHz = 0.0f;
    float confidence = 0.0f;
};
}

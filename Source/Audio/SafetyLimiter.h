#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

// Transparent output-stage safety limiter.
//
// Keeps every channel at or below a fixed ceiling so EQ boosts, plugins or hot
// masters never hard-clip at the device. It is a look-ahead peak limiter that
// works on all channels at once (so the stereo/speaker image does not shift):
//
//   1. the needed gain for each sample is min(1, ceiling / peak);
//   2. a sliding minimum over the look-ahead window sees peaks coming;
//   3. a smooth release lets the gain recover afterwards;
//   4. a moving average over the same window ramps the gain down so that it
//      reaches its target exactly when the delayed peak arrives.
//
// Audio below the ceiling passes untouched (gain exactly 1), only delayed by
// the look-ahead time. A final clamp guarantees the ceiling regardless.
class SafetyLimiter
{
public:
    static constexpr float defaultCeiling = 0.966f;    // about -0.3 dBFS
    static constexpr double lookAheadSeconds = 0.0015;
    static constexpr double releaseSeconds = 0.08;

    // Not real-time safe (allocates); call before audio starts.
    void prepare(double sampleRate, int maxChannels);
    void reset();

    // Real-time safe. Channels beyond the prepared count are left untouched.
    void process(juce::AudioBuffer<float>& buffer, int numChannels, int numSamples);

    int getLatencySamples() const { return lookAhead; }

    // Current gain reduction (1 = none); for metering and tests.
    float getCurrentGain() const { return lastGain; }

private:
    float ceiling = defaultCeiling;
    int lookAhead = 0;
    int numPrepared = 0;
    float releaseCoeff = 0.0f;

    // Per-channel delay lines, lookAhead samples long.
    std::vector<std::vector<float>> delay;
    int delayPos = 0;

    // Sliding minimum of the required gain (monotonic deque in a ring buffer).
    std::vector<float> minValues;
    std::vector<long long> minIndices;
    int minHead = 0, minCount = 0;
    long long sampleIndex = 0;

    float envelope = 1.0f;

    // Moving average of the envelope over the look-ahead window.
    std::vector<float> averageRing;
    int averagePos = 0;
    double averageSum = 0.0;

    float lastGain = 1.0f;
};

#include "SafetyLimiter.h"

#include <cmath>

void SafetyLimiter::prepare(double sampleRate, int maxChannels)
{
    const double rate = juce::jmax(1.0, sampleRate);
    lookAhead = juce::jmax(1, (int) std::lround(lookAheadSeconds * rate));
    numPrepared = juce::jmax(0, maxChannels);
    releaseCoeff = (float) (1.0 - std::exp(-1.0 / (releaseSeconds * rate)));

    delay.assign((size_t) numPrepared, std::vector<float>((size_t) lookAhead, 0.0f));
    minValues.assign((size_t) lookAhead + 1, 1.0f);
    minIndices.assign((size_t) lookAhead + 1, 0);
    averageRing.assign((size_t) lookAhead, 1.0f);
    reset();
}

void SafetyLimiter::reset()
{
    for (auto& line : delay)
        std::fill(line.begin(), line.end(), 0.0f);
    std::fill(averageRing.begin(), averageRing.end(), 1.0f);

    delayPos = 0;
    minHead = 0;
    minCount = 0;
    sampleIndex = 0;
    envelope = 1.0f;
    averagePos = 0;
    averageSum = (double) lookAhead;
    lastGain = 1.0f;
}

void SafetyLimiter::process(juce::AudioBuffer<float>& buffer, int numChannels, int numSamples)
{
    const int channels = juce::jmin(numChannels, numPrepared, buffer.getNumChannels());
    if (channels <= 0 || lookAhead <= 0)
        return;

    const int ringSize = (int) minValues.size();
    float* const* data = buffer.getArrayOfWritePointers();

    for (int i = 0; i < numSamples; ++i)
    {
        // 1. Gain this incoming sample needs to stay under the ceiling.
        float peak = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float v = std::abs(data[ch][i]);
            if (! (v <= peak)) // also catches NaN
                peak = v;
        }

        float required = 1.0f;
        if (peak > ceiling)
            required = ceiling / peak;
        else if (! std::isfinite(peak))
            required = 0.0f;

        // 2. Sliding minimum over the last lookAhead + 1 samples.
        while (minCount > 0)
        {
            const int back = (minHead + minCount - 1) % ringSize;
            if (minValues[(size_t) back] < required)
                break;
            --minCount;
        }
        {
            const int slot = (minHead + minCount) % ringSize;
            minValues[(size_t) slot] = required;
            minIndices[(size_t) slot] = sampleIndex;
            ++minCount;
        }
        while (minIndices[(size_t) minHead] <= sampleIndex - (lookAhead + 1))
        {
            minHead = (minHead + 1) % ringSize;
            --minCount;
        }
        const float windowMin = minValues[(size_t) minHead];

        // 3. Instant drop, smooth release.
        if (windowMin < envelope)
            envelope = windowMin;
        else
            envelope += (windowMin - envelope) * releaseCoeff;

        // 4. Moving average ramps the gain into each peak.
        averageSum += (double) envelope - (double) averageRing[(size_t) averagePos];
        averageRing[(size_t) averagePos] = envelope;
        averagePos = (averagePos + 1) % lookAhead;

        float gain = (float) (averageSum / (double) lookAhead);
        if (envelope >= 1.0f && gain > 0.999999f)
            gain = 1.0f; // avoid float drift colouring unlimited audio
        gain = juce::jmin(1.0f, gain);

        // Delay the signal by lookAhead samples and apply the gain.
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& line = delay[(size_t) ch];
            const float delayed = line[(size_t) delayPos];
            line[(size_t) delayPos] = data[ch][i];
            data[ch][i] = juce::jlimit(-ceiling, ceiling, delayed * gain);
        }

        delayPos = (delayPos + 1) % lookAhead;
        ++sampleIndex;
        lastGain = gain;
    }

    // The running sum is updated incrementally; resync it now and then.
    if ((sampleIndex & 0xffff) < numSamples)
    {
        double sum = 0.0;
        for (float v : averageRing)
            sum += v;
        averageSum = sum;
    }
}

#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "../Parameters.h"

namespace bassamp
{
class BassAmpEngine
{
public:
    struct BiquadCoefficients
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    };

    void prepare(double newSampleRate, int maximumBlockSize, int channelCount);
    void reset();
    void process(juce::AudioBuffer<float>& buffer, const EngineParameters& parameters);

    [[nodiscard]] int getLatencySamples() const noexcept { return maximumLatency; }

private:
    class SmoothedBiquad
    {
    public:
        void reset() noexcept;
        void setTarget(BiquadCoefficients next, int rampSamples) noexcept;
        float process(float input) noexcept;

    private:
        BiquadCoefficients current, target, increment;
        double z1 = 0.0, z2 = 0.0;
        int remaining = 0;
        bool initialised = false;
    };

    class IntegerDelay
    {
    public:
        void prepare(int maximumDelay);
        void reset() noexcept;
        float process(float input, int delaySamples) noexcept;

    private:
        std::vector<float> storage;
        size_t writePosition = 0;
    };

    struct ChannelState
    {
        double dcInput = 0.0;
        double dcOutput = 0.0;
        double compressorEnvelope = 0.0;
        double sagEnvelope = 0.0;
        double preampLowpass = 0.0;
        double splitLowpass = 0.0;
        double transformerLowpass = 0.0;
        std::array<SmoothedBiquad, 4> equaliser;
        std::array<SmoothedBiquad, 4> cabinet;
        IntegerDelay cleanDelay;
        IntegerDelay wetDelay;
    };

    struct AmpRuntime
    {
        double sampleRate = 48000.0;
        double preampAlpha = 0.0;
        double splitAlpha = 0.0;
        double transformerAlpha = 0.0;
        double sagAttack = 0.0;
        double sagRelease = 0.0;
    };

    static BiquadCoefficients makeLowShelf(double sampleRate, double frequency, double gainDb);
    static BiquadCoefficients makeHighShelf(double sampleRate, double frequency, double gainDb);
    static BiquadCoefficients makePeak(double sampleRate, double frequency, double q, double gainDb);
    static BiquadCoefficients makeHighPass(double sampleRate, double frequency, double q);
    static BiquadCoefficients makeLowPass(double sampleRate, double frequency, double q);

    void updateFilterTargets(const EngineParameters& parameters);
    int resolveCabinet(const EngineParameters& parameters) const noexcept;
    float processAmplifierSample(float input, ChannelState& state, float drive,
                                 int profile, const AmpRuntime& runtime) noexcept;
    static float applySafetyLimiter(float input) noexcept;

    double sampleRate = 48000.0;
    int channels = 2;
    int maxBlock = 512;
    int trackingLatency = 0;
    int mixLatency = 0;
    int maximumLatency = 0;
    bool filtersInitialised = false;

    std::unique_ptr<juce::dsp::Oversampling<float>> trackingOversampler;
    std::unique_ptr<juce::dsp::Oversampling<float>> mixOversampler;
    juce::AudioBuffer<float> cleanBuffer;
    std::vector<ChannelState> channelStates;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGain;
    juce::SmoothedValue<float> compressionAmount;
    juce::SmoothedValue<float> blendAmount;
    juce::SmoothedValue<float> trackingDrive;
    juce::SmoothedValue<float> mixDrive;
};
}

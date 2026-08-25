#include "BassAmpEngine.h"

#include <algorithm>
#include <cmath>

namespace bassamp
{
namespace
{
constexpr double pi = juce::MathConstants<double>::pi;

bool coefficientsMatch(const BassAmpEngine::BiquadCoefficients& a,
                       const BassAmpEngine::BiquadCoefficients& b) noexcept
{
    constexpr double epsilon = 1.0e-10;
    return std::abs(a.b0 - b.b0) < epsilon && std::abs(a.b1 - b.b1) < epsilon
        && std::abs(a.b2 - b.b2) < epsilon && std::abs(a.a1 - b.a1) < epsilon
        && std::abs(a.a2 - b.a2) < epsilon;
}

BassAmpEngine::BiquadCoefficients normalise(double b0, double b1, double b2,
                                             double a0, double a1, double a2)
{
    return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
}
}

void BassAmpEngine::SmoothedBiquad::reset() noexcept
{
    z1 = 0.0;
    z2 = 0.0;
    remaining = 0;
}

void BassAmpEngine::SmoothedBiquad::setTarget(BiquadCoefficients next, int rampSamples) noexcept
{
    if (! initialised || rampSamples <= 0)
    {
        current = target = next;
        increment = {};
        increment.b0 = 0.0;
        initialised = true;
        remaining = 0;
        return;
    }

    if (coefficientsMatch(target, next))
        return;

    target = next;
    remaining = rampSamples;
    const auto denominator = static_cast<double>(remaining);
    increment = {
        (target.b0 - current.b0) / denominator,
        (target.b1 - current.b1) / denominator,
        (target.b2 - current.b2) / denominator,
        (target.a1 - current.a1) / denominator,
        (target.a2 - current.a2) / denominator
    };
}

float BassAmpEngine::SmoothedBiquad::process(float input) noexcept
{
    if (remaining > 0)
    {
        current.b0 += increment.b0;
        current.b1 += increment.b1;
        current.b2 += increment.b2;
        current.a1 += increment.a1;
        current.a2 += increment.a2;

        if (--remaining == 0)
            current = target;
    }

    const auto x = static_cast<double>(input);
    const auto output = current.b0 * x + z1;
    z1 = current.b1 * x - current.a1 * output + z2;
    z2 = current.b2 * x - current.a2 * output;
    return static_cast<float>(output);
}

void BassAmpEngine::IntegerDelay::prepare(int maximumDelay)
{
    storage.assign(static_cast<size_t>(std::max(1, maximumDelay + 1)), 0.0f);
    writePosition = 0;
}

void BassAmpEngine::IntegerDelay::reset() noexcept
{
    std::fill(storage.begin(), storage.end(), 0.0f);
    writePosition = 0;
}

float BassAmpEngine::IntegerDelay::process(float input, int delaySamples) noexcept
{
    if (storage.empty())
        return input;

    storage[writePosition] = input;
    const auto delay = static_cast<size_t>(juce::jlimit(0, static_cast<int>(storage.size()) - 1,
                                                       delaySamples));
    const auto readPosition = (writePosition + storage.size() - delay) % storage.size();
    const auto output = storage[readPosition];
    writePosition = (writePosition + 1) % storage.size();
    return output;
}

void BassAmpEngine::prepare(double newSampleRate, int maximumBlockSize, int channelCount)
{
    sampleRate = std::max(1.0, newSampleRate);
    maxBlock = std::max(1, maximumBlockSize);
    channels = juce::jlimit(1, 2, channelCount);

    trackingOversampler = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(channels), 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, true);
    mixOversampler = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(channels), 2,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);

    trackingOversampler->initProcessing(static_cast<size_t>(maxBlock));
    mixOversampler->initProcessing(static_cast<size_t>(maxBlock));
    trackingLatency = static_cast<int>(std::lround(trackingOversampler->getLatencyInSamples()));
    mixLatency = static_cast<int>(std::lround(mixOversampler->getLatencyInSamples()));
    maximumLatency = std::max(trackingLatency, mixLatency);

    cleanBuffer.setSize(channels, maxBlock, false, true, false);
    channelStates.clear();
    channelStates.resize(static_cast<size_t>(channels));
    for (auto& state : channelStates)
    {
        state.cleanDelay.prepare(maximumLatency + 2);
        state.wetDelay.prepare(maximumLatency + 2);
    }

    inputGain.reset(sampleRate, 0.02);
    outputGain.reset(sampleRate, 0.02);
    compressionAmount.reset(sampleRate, 0.02);
    blendAmount.reset(sampleRate, 0.02);
    trackingDrive.reset(sampleRate * 2.0, 0.02);
    mixDrive.reset(sampleRate * 4.0, 0.02);

    inputGain.setCurrentAndTargetValue(1.0f);
    outputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(-3.0f));
    compressionAmount.setCurrentAndTargetValue(0.25f);
    blendAmount.setCurrentAndTargetValue(0.8f);
    trackingDrive.setCurrentAndTargetValue(0.35f);
    mixDrive.setCurrentAndTargetValue(0.35f);
    filtersInitialised = false;
    reset();
}

void BassAmpEngine::reset()
{
    if (trackingOversampler != nullptr)
        trackingOversampler->reset();
    if (mixOversampler != nullptr)
        mixOversampler->reset();

    for (auto& state : channelStates)
    {
        state.dcInput = state.dcOutput = 0.0;
        state.compressorEnvelope = state.sagEnvelope = 0.0;
        state.preampLowpass = state.splitLowpass = state.transformerLowpass = 0.0;
        for (auto& filter : state.equaliser)
            filter.reset();
        for (auto& filter : state.cabinet)
            filter.reset();
        state.cleanDelay.reset();
        state.wetDelay.reset();
    }
}

void BassAmpEngine::process(juce::AudioBuffer<float>& buffer, const EngineParameters& parameters)
{
    juce::ScopedNoDenormals noDenormals;
    const auto numChannels = std::min(buffer.getNumChannels(), channels);
    const auto numSamples = buffer.getNumSamples();
    jassert(numSamples <= maxBlock);

    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (parameters.bypass)
    {
        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* samples = buffer.getWritePointer(channel);
            auto& delay = channelStates[static_cast<size_t>(channel)].cleanDelay;
            for (int sample = 0; sample < numSamples; ++sample)
                samples[sample] = delay.process(samples[sample], maximumLatency);
        }
        return;
    }

    inputGain.setTargetValue(juce::Decibels::decibelsToGain(parameters.inputDb));
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(parameters.outputDb));
    compressionAmount.setTargetValue(juce::jlimit(0.0f, 1.0f, parameters.compression * 0.01f));
    blendAmount.setTargetValue(juce::jlimit(0.0f, 1.0f, parameters.blend * 0.01f));
    trackingDrive.setTargetValue(juce::jlimit(0.0f, 1.0f, parameters.drive * 0.01f));
    mixDrive.setTargetValue(juce::jlimit(0.0f, 1.0f, parameters.drive * 0.01f));
    updateFilterTargets(parameters);

    const auto dcCoefficient = std::exp(-2.0 * pi * 25.0 / sampleRate);
    const auto compressorAttack = std::exp(-1.0 / (0.010 * sampleRate));
    const auto compressorRelease = std::exp(-1.0 / (0.120 * sampleRate));

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto gain = inputGain.getNextValue();
        const auto amount = compressionAmount.getNextValue();
        const auto threshold = -6.0f - 24.0f * amount;
        const auto ratio = 1.0f + 5.0f * amount;

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto& state = channelStates[static_cast<size_t>(channel)];
            auto value = buffer.getSample(channel, sample) * gain;

            const auto dcBlocked = value - static_cast<float>(state.dcInput)
                                 + static_cast<float>(dcCoefficient * state.dcOutput);
            state.dcInput = value;
            state.dcOutput = dcBlocked;
            value = dcBlocked;

            const auto level = std::abs(static_cast<double>(value));
            const auto envelopeCoefficient = level > state.compressorEnvelope
                                           ? compressorAttack : compressorRelease;
            state.compressorEnvelope = envelopeCoefficient * state.compressorEnvelope
                                     + (1.0 - envelopeCoefficient) * level;

            const auto levelDb = juce::Decibels::gainToDecibels(
                static_cast<float>(state.compressorEnvelope), -120.0f);
            const auto overDb = std::max(0.0f, levelDb - threshold);
            const auto reductionDb = -overDb * (1.0f - 1.0f / ratio);
            const auto makeupDb = amount * 3.0f;
            value *= juce::Decibels::decibelsToGain(reductionDb + makeupDb);

            buffer.setSample(channel, sample, value);
            cleanBuffer.setSample(channel, sample, value);
        }
    }

    const auto useMixQuality = parameters.quality > 0;
    auto& oversampler = useMixQuality ? *mixOversampler : *trackingOversampler;
    auto& driveSmoother = useMixQuality ? mixDrive : trackingDrive;
    const auto oversamplingFactor = useMixQuality ? 4.0 : 2.0;
    const auto selectedLatency = useMixQuality ? mixLatency : trackingLatency;
    const auto profile = juce::jlimit(0, 4, parameters.profile);

    AmpRuntime runtime;
    runtime.sampleRate = sampleRate * oversamplingFactor;
    runtime.preampAlpha = std::exp(-2.0 * pi * 7200.0 / runtime.sampleRate);
    runtime.splitAlpha = std::exp(-2.0 * pi * 170.0 / runtime.sampleRate);
    runtime.transformerAlpha = std::exp(-2.0 * pi * 24.0 / runtime.sampleRate);
    runtime.sagAttack = std::exp(-1.0 / (0.004 * runtime.sampleRate));
    runtime.sagRelease = std::exp(-1.0 / (0.090 * runtime.sampleRate));

    juce::dsp::AudioBlock<float> baseBlock(buffer);
    auto oversampledBlock = oversampler.processSamplesUp(baseBlock);
    for (size_t sample = 0; sample < oversampledBlock.getNumSamples(); ++sample)
    {
        const auto drive = driveSmoother.getNextValue();
        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* samples = oversampledBlock.getChannelPointer(static_cast<size_t>(channel));
            samples[sample] = processAmplifierSample(
                samples[sample], channelStates[static_cast<size_t>(channel)], drive, profile, runtime);
        }
    }
    oversampler.processSamplesDown(baseBlock);

    const auto wetDelaySamples = maximumLatency - selectedLatency;
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto blend = blendAmount.getNextValue();
        const auto cleanGain = std::cos(blend * static_cast<float>(pi * 0.5));
        const auto wetGain = std::sin(blend * static_cast<float>(pi * 0.5));
        const auto finalGain = outputGain.getNextValue();

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto& state = channelStates[static_cast<size_t>(channel)];
            auto wet = buffer.getSample(channel, sample);
            for (auto& filter : state.equaliser)
                wet = filter.process(wet);
            for (auto& filter : state.cabinet)
                wet = filter.process(wet);

            wet = state.wetDelay.process(wet, wetDelaySamples);
            const auto clean = state.cleanDelay.process(cleanBuffer.getSample(channel, sample),
                                                        maximumLatency);
            const auto mixed = (clean * cleanGain + wet * wetGain) * finalGain;
            buffer.setSample(channel, sample, applySafetyLimiter(mixed));
        }
    }
}

void BassAmpEngine::updateFilterTargets(const EngineParameters& parameters)
{
    const auto rampSamples = filtersInitialised ? static_cast<int>(sampleRate * 0.02) : 0;
    const std::array<BiquadCoefficients, 4> eqCoefficients {{
        makeLowShelf(sampleRate, 80.0, parameters.bassDb),
        makePeak(sampleRate, 250.0, 0.8, parameters.lowMidDb),
        makePeak(sampleRate, 1200.0, 0.8, parameters.highMidDb),
        makeHighShelf(sampleRate, 4000.0, parameters.trebleDb)
    }};

    std::array<BiquadCoefficients, 4> cabCoefficients;
    switch (resolveCabinet(parameters))
    {
        case 1:
            cabCoefficients = { makeHighPass(sampleRate, 38.0, 0.72),
                                makePeak(sampleRate, 82.0, 0.9, 2.8),
                                makePeak(sampleRate, 720.0, 0.8, -1.6),
                                makeLowPass(sampleRate, 3800.0, 0.72) };
            break;
        case 2:
            cabCoefficients = { makeHighPass(sampleRate, 45.0, 0.72),
                                makePeak(sampleRate, 108.0, 0.9, 1.8),
                                makePeak(sampleRate, 680.0, 0.9, 1.2),
                                makeLowPass(sampleRate, 5200.0, 0.72) };
            break;
        case 3:
            cabCoefficients = { makeHighPass(sampleRate, 50.0, 0.72),
                                makePeak(sampleRate, 122.0, 0.9, 2.2),
                                makePeak(sampleRate, 880.0, 0.9, 1.4),
                                makeLowPass(sampleRate, 4500.0, 0.72) };
            break;
        default:
            cabCoefficients = {};
            break;
    }

    for (auto& state : channelStates)
    {
        for (size_t filter = 0; filter < state.equaliser.size(); ++filter)
        {
            state.equaliser[filter].setTarget(eqCoefficients[filter], rampSamples);
            state.cabinet[filter].setTarget(cabCoefficients[filter], rampSamples);
        }
    }
    filtersInitialised = true;
}

int BassAmpEngine::resolveCabinet(const EngineParameters& parameters) const noexcept
{
    if (parameters.cabinet != 0)
        return juce::jlimit(1, 4, parameters.cabinet);

    constexpr std::array<int, 5> matchedCabinet { 1, 3, 2, 2, 2 };
    return matchedCabinet[static_cast<size_t>(juce::jlimit(0, 4, parameters.profile))];
}

float BassAmpEngine::processAmplifierSample(float input, ChannelState& state, float drive,
                                             int profile, const AmpRuntime& runtime) noexcept
{
    const auto x = static_cast<double>(input);
    const auto driveAmount = static_cast<double>(juce::jlimit(0.0f, 1.0f, drive));
    double shaped = 0.0;

    const auto updateSag = [&state, &runtime](double level)
    {
        const auto coefficient = level > state.sagEnvelope ? runtime.sagAttack : runtime.sagRelease;
        state.sagEnvelope = coefficient * state.sagEnvelope + (1.0 - coefficient) * level;
    };

    switch (profile)
    {
        case 0: // warm tube combo
        {
            const auto gain = 2.0 + driveAmount * 12.0;
            updateSag(std::abs(x * gain));
            const auto supply = 1.0 / (1.0 + 0.38 * driveAmount * state.sagEnvelope);
            const auto bias = 0.11;
            const auto first = std::tanh(x * gain * supply + bias) - std::tanh(bias);
            shaped = 0.88 * std::tanh(first * (1.35 + 1.7 * driveAmount));
            break;
        }
        case 1: // large multi-stage tube stack
        {
            const auto gain = 2.8 + driveAmount * 18.0;
            updateSag(std::abs(x * gain));
            const auto supply = 1.0 / (1.0 + 0.24 * driveAmount * state.sagEnvelope);
            const auto first = std::tanh(x * gain * 0.42);
            const auto second = std::tanh((first + 0.035) * (1.7 + 2.4 * driveAmount))
                              - std::tanh(0.035 * (1.7 + 2.4 * driveAmount));
            shaped = 0.82 * std::tanh(second * supply * (1.25 + driveAmount));
            break;
        }
        case 2: // split-frequency solid-state rig
        {
            state.splitLowpass = runtime.splitAlpha * state.splitLowpass
                               + (1.0 - runtime.splitAlpha) * x;
            const auto low = state.splitLowpass;
            const auto high = x - low;
            const auto cleanLow = std::tanh(low * (1.15 + 0.9 * driveAmount));
            const auto drivenHigh = std::tanh(high * (2.0 + 22.0 * driveAmount));
            shaped = 0.95 * cleanLow + 0.82 * drivenHigh;
            updateSag(std::abs(shaped));
            break;
        }
        case 3: // high-headroom modern preamp
        {
            const auto gain = 1.35 + driveAmount * 7.0;
            const auto normaliser = std::max(0.001, std::atan(gain));
            const auto first = std::atan(x * gain) / normaliser;
            shaped = 0.94 * std::tanh(first * (1.0 + 0.55 * driveAmount));
            updateSag(std::abs(shaped) * 0.25);
            break;
        }
        default: // parallel clean low end and aggressive upper band
        {
            state.splitLowpass = runtime.splitAlpha * state.splitLowpass
                               + (1.0 - runtime.splitAlpha) * x;
            const auto low = state.splitLowpass;
            const auto high = x - low;
            const auto first = std::tanh(high * (4.0 + 34.0 * driveAmount));
            const auto grind = std::tanh(first * (1.8 + 5.0 * driveAmount));
            shaped = 0.98 * std::tanh(low * (1.1 + driveAmount)) + 0.74 * grind;
            updateSag(std::abs(grind) * 0.35);
            break;
        }
    }

    state.preampLowpass = runtime.preampAlpha * state.preampLowpass
                        + (1.0 - runtime.preampAlpha) * shaped;
    shaped = state.preampLowpass;

    state.transformerLowpass = runtime.transformerAlpha * state.transformerLowpass
                             + (1.0 - runtime.transformerAlpha) * shaped;
    const auto transformerHighPassed = shaped - state.transformerLowpass;
    const auto transformerDrive = 1.0 + 0.35 * driveAmount;
    const auto transformerNormaliser = std::tanh(transformerDrive);
    return static_cast<float>(0.92 * std::tanh(transformerHighPassed * transformerDrive)
                              / transformerNormaliser);
}

float BassAmpEngine::applySafetyLimiter(float input) noexcept
{
    constexpr float knee = 0.98f;
    constexpr float headroom = 0.019f;
    const auto magnitude = std::abs(input);
    if (magnitude <= knee)
        return input;

    return std::copysign(knee + headroom * std::tanh((magnitude - knee) / headroom), input);
}

BassAmpEngine::BiquadCoefficients BassAmpEngine::makeLowShelf(double rate, double frequency,
                                                               double gainDb)
{
    const auto a = std::pow(10.0, gainDb / 40.0);
    const auto omega = 2.0 * pi * frequency / rate;
    const auto cosine = std::cos(omega);
    const auto sine = std::sin(omega);
    const auto alpha = sine * std::sqrt(2.0) * 0.5;
    const auto twoRootAAlpha = 2.0 * std::sqrt(a) * alpha;
    return normalise(a * ((a + 1.0) - (a - 1.0) * cosine + twoRootAAlpha),
                     2.0 * a * ((a - 1.0) - (a + 1.0) * cosine),
                     a * ((a + 1.0) - (a - 1.0) * cosine - twoRootAAlpha),
                     (a + 1.0) + (a - 1.0) * cosine + twoRootAAlpha,
                     -2.0 * ((a - 1.0) + (a + 1.0) * cosine),
                     (a + 1.0) + (a - 1.0) * cosine - twoRootAAlpha);
}

BassAmpEngine::BiquadCoefficients BassAmpEngine::makeHighShelf(double rate, double frequency,
                                                                double gainDb)
{
    const auto a = std::pow(10.0, gainDb / 40.0);
    const auto omega = 2.0 * pi * frequency / rate;
    const auto cosine = std::cos(omega);
    const auto sine = std::sin(omega);
    const auto alpha = sine * std::sqrt(2.0) * 0.5;
    const auto twoRootAAlpha = 2.0 * std::sqrt(a) * alpha;
    return normalise(a * ((a + 1.0) + (a - 1.0) * cosine + twoRootAAlpha),
                     -2.0 * a * ((a - 1.0) + (a + 1.0) * cosine),
                     a * ((a + 1.0) + (a - 1.0) * cosine - twoRootAAlpha),
                     (a + 1.0) - (a - 1.0) * cosine + twoRootAAlpha,
                     2.0 * ((a - 1.0) - (a + 1.0) * cosine),
                     (a + 1.0) - (a - 1.0) * cosine - twoRootAAlpha);
}

BassAmpEngine::BiquadCoefficients BassAmpEngine::makePeak(double rate, double frequency,
                                                           double q, double gainDb)
{
    const auto a = std::pow(10.0, gainDb / 40.0);
    const auto omega = 2.0 * pi * frequency / rate;
    const auto alpha = std::sin(omega) / (2.0 * q);
    const auto cosine = std::cos(omega);
    return normalise(1.0 + alpha * a, -2.0 * cosine, 1.0 - alpha * a,
                     1.0 + alpha / a, -2.0 * cosine, 1.0 - alpha / a);
}

BassAmpEngine::BiquadCoefficients BassAmpEngine::makeHighPass(double rate, double frequency,
                                                               double q)
{
    const auto omega = 2.0 * pi * frequency / rate;
    const auto alpha = std::sin(omega) / (2.0 * q);
    const auto cosine = std::cos(omega);
    return normalise((1.0 + cosine) * 0.5, -(1.0 + cosine), (1.0 + cosine) * 0.5,
                     1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
}

BassAmpEngine::BiquadCoefficients BassAmpEngine::makeLowPass(double rate, double frequency,
                                                              double q)
{
    const auto omega = 2.0 * pi * frequency / rate;
    const auto alpha = std::sin(omega) / (2.0 * q);
    const auto cosine = std::cos(omega);
    return normalise((1.0 - cosine) * 0.5, 1.0 - cosine, (1.0 - cosine) * 0.5,
                     1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
}
}

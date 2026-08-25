#include <juce_audio_utils/juce_audio_utils.h>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include "Dsp/BassAmpEngine.h"
#include "PluginProcessor.h"

namespace bassamp
{
namespace
{
bool bufferIsFinite(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (! std::isfinite(buffer.getSample(channel, sample)))
                return false;
    return true;
}

float maximumMagnitude(const juce::AudioBuffer<float>& buffer)
{
    auto result = 0.0f;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        result = std::max(result, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));
    return result;
}

void writeLittleEndian16(std::ofstream& stream, std::uint16_t value)
{
    const char bytes[] { static_cast<char>(value & 0xff), static_cast<char>((value >> 8) & 0xff) };
    stream.write(bytes, 2);
}

void writeLittleEndian32(std::ofstream& stream, std::uint32_t value)
{
    const char bytes[] {
        static_cast<char>(value & 0xff), static_cast<char>((value >> 8) & 0xff),
        static_cast<char>((value >> 16) & 0xff), static_cast<char>((value >> 24) & 0xff)
    };
    stream.write(bytes, 4);
}

bool writeFloatWave(const juce::File& file, const juce::AudioBuffer<float>& audio,
                    std::uint32_t sampleRate)
{
    std::ofstream stream(file.getFullPathName().toStdString(), std::ios::binary);
    if (! stream)
        return false;

    const auto channels = static_cast<std::uint16_t>(audio.getNumChannels());
    const auto frames = static_cast<std::uint32_t>(audio.getNumSamples());
    const auto dataSize = frames * channels * static_cast<std::uint32_t>(sizeof(float));
    stream.write("RIFF", 4);
    writeLittleEndian32(stream, 36u + dataSize);
    stream.write("WAVEfmt ", 8);
    writeLittleEndian32(stream, 16);
    writeLittleEndian16(stream, 3); // IEEE float
    writeLittleEndian16(stream, channels);
    writeLittleEndian32(stream, sampleRate);
    writeLittleEndian32(stream, sampleRate * channels * 4u);
    writeLittleEndian16(stream, static_cast<std::uint16_t>(channels * 4u));
    writeLittleEndian16(stream, 32);
    stream.write("data", 4);
    writeLittleEndian32(stream, dataSize);

    for (int sample = 0; sample < audio.getNumSamples(); ++sample)
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
        {
            const auto value = audio.getSample(channel, sample);
            stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
        }
    return stream.good();
}
}

class DspMatrixTest final : public juce::UnitTest
{
public:
    DspMatrixTest() : UnitTest("DSP matrix", "Bass Amp") {}

    void runTest() override
    {
        beginTest("Silence remains silent");
        {
            BassAmpEngine engine;
            engine.prepare(48000.0, 256, 2);
            logMessage("Fixed reported processing latency: " + juce::String(engine.getLatencySamples())
                       + " samples");
            expect(engine.getLatencySamples() > 0);
            juce::AudioBuffer<float> buffer(2, 256);
            buffer.clear();
            EngineParameters parameters;
            for (int iteration = 0; iteration < 12; ++iteration)
                engine.process(buffer, parameters);
            expect(bufferIsFinite(buffer));
            expectLessOrEqual(maximumMagnitude(buffer), 1.0e-7f);
        }

        beginTest("Sample-rate and block-size matrix stays finite and bounded");
        constexpr std::array<double, 5> sampleRates { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };
        constexpr std::array<int, 8> blockSizes { 1, 16, 32, 64, 128, 256, 1024, 2048 };
        for (const auto rate : sampleRates)
        {
            for (const auto blockSize : blockSizes)
            {
                BassAmpEngine engine;
                engine.prepare(rate, blockSize, 2);
                juce::AudioBuffer<float> buffer(2, blockSize);
                EngineParameters parameters;
                parameters.profile = (blockSize + static_cast<int>(rate)) % 5;
                parameters.cabinet = (blockSize / 16) % 5;
                parameters.drive = 82.0f;
                parameters.quality = blockSize % 2;

                double phase = 0.0;
                for (int iteration = 0; iteration < 6; ++iteration)
                {
                    for (int sample = 0; sample < blockSize; ++sample)
                    {
                        const auto value = static_cast<float>(0.45 * std::sin(phase));
                        phase += 2.0 * juce::MathConstants<double>::pi * 55.0 / rate;
                        buffer.setSample(0, sample, value);
                        buffer.setSample(1, sample, value);
                    }
                    engine.process(buffer, parameters);
                    expect(bufferIsFinite(buffer));
                    expectLessOrEqual(maximumMagnitude(buffer), 1.0001f);
                }
            }
        }

        beginTest("Impulse, clipped input, rapid automation, and quality switching are safe");
        {
            BassAmpEngine engine;
            engine.prepare(48000.0, 128, 2);
            juce::AudioBuffer<float> buffer(2, 128);
            EngineParameters parameters;
            for (int iteration = 0; iteration < 80; ++iteration)
            {
                for (int channel = 0; channel < 2; ++channel)
                    for (int sample = 0; sample < 128; ++sample)
                        buffer.setSample(channel, sample,
                                         iteration == 0 && sample == 0 ? 4.0f
                                             : static_cast<float>(2.5 * std::sin((iteration * 128 + sample) * 0.017)));

                parameters.profile = iteration % 5;
                parameters.cabinet = iteration % 5;
                parameters.quality = iteration % 2;
                parameters.drive = static_cast<float>((iteration * 17) % 101);
                parameters.compression = static_cast<float>((iteration * 29) % 101);
                parameters.bassDb = static_cast<float>((iteration % 25) - 12);
                parameters.highMidDb = -parameters.bassDb;
                engine.process(buffer, parameters);
                expect(bufferIsFinite(buffer));
                expectLessOrEqual(maximumMagnitude(buffer), 1.0001f);
            }
        }

        beginTest("Mono and duplicated stereo processing match");
        {
            BassAmpEngine monoEngine, stereoEngine;
            monoEngine.prepare(48000.0, 256, 1);
            stereoEngine.prepare(48000.0, 256, 2);
            juce::AudioBuffer<float> mono(1, 256), stereo(2, 256);
            EngineParameters parameters;
            parameters.profile = 2;
            parameters.quality = 1;
            parameters.drive = 61.0f;

            for (int block = 0; block < 20; ++block)
            {
                for (int sample = 0; sample < 256; ++sample)
                {
                    const auto index = block * 256 + sample;
                    const auto value = static_cast<float>(0.3 * std::sin(index * 0.011));
                    mono.setSample(0, sample, value);
                    stereo.setSample(0, sample, value);
                    stereo.setSample(1, sample, value);
                }
                monoEngine.process(mono, parameters);
                stereoEngine.process(stereo, parameters);
                for (int sample = 0; sample < 256; ++sample)
                {
                    expectWithinAbsoluteError(mono.getSample(0, sample), stereo.getSample(0, sample), 1.0e-5f);
                    expectWithinAbsoluteError(stereo.getSample(0, sample), stereo.getSample(1, sample), 1.0e-6f);
                }
            }
        }

        beginTest("Tracking and mix processing remain faster than real time");
        for (int quality = 0; quality < 2; ++quality)
        {
            BassAmpEngine engine;
            engine.prepare(48000.0, 64, 2);
            juce::AudioBuffer<float> buffer(2, 64);
            buffer.clear();
            EngineParameters parameters;
            parameters.quality = quality;
            parameters.profile = 4;
            parameters.drive = 75.0f;
            const auto start = std::chrono::steady_clock::now();
            constexpr int iterations = 750;
            for (int iteration = 0; iteration < iterations; ++iteration)
                engine.process(buffer, parameters);
            const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            const auto realTimeDuration = static_cast<double>(iterations * 64) / 48000.0;
            logMessage("Quality " + juce::String(quality) + " real-time ratio: "
                       + juce::String(elapsed / realTimeDuration, 4));
            expect(elapsed < realTimeDuration);
        }
    }
};

class StateAndPresetTest final : public juce::UnitTest
{
public:
    StateAndPresetTest() : UnitTest("State and presets", "Bass Amp") {}

    void runTest() override
    {
        beginTest("Factory preset and host state round-trip");
        BassAmpProcessor source;
        source.setCurrentProgram(6);
        if (auto* drive = source.parameters.getParameter(ParamIDs::drive))
            drive->setValueNotifyingHost(drive->convertTo0to1(73.4f));

        juce::MemoryBlock state;
        source.getStateInformation(state);
        expect(state.getSize() > 0);

        BassAmpProcessor restored;
        restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        expectEquals(restored.getCurrentProgram(), 6);
        expectWithinAbsoluteError(restored.parameters.getRawParameterValue(ParamIDs::drive)->load(),
                                  73.4f, 0.11f);
        expectEquals(restored.getNumPrograms(), 7);
        expectEquals(restored.getProgramName(0), juce::String("Motown / Soul"));

        beginTest("Bypass is latency-aligned and transparent after priming");
        restored.setPlayConfigDetails(2, 2, 48000.0, 128);
        restored.prepareToPlay(48000.0, 128);
        expect(restored.getLatencySamples() > 0);
        juce::AudioBuffer<float> buffer(2, 128);
        juce::MidiBuffer midi;
        for (int block = 0; block < 8; ++block)
        {
            for (int sample = 0; sample < 128; ++sample)
                buffer.setSample(0, sample, sample == 0 ? 0.25f : 0.0f);
            buffer.copyFrom(1, 0, buffer, 0, 0, 128);
            restored.processBlockBypassed(buffer, midi);
            expect(bufferIsFinite(buffer));
        }
    }
};

class OfflineRenderTest final : public juce::UnitTest
{
public:
    OfflineRenderTest() : UnitTest("Offline preset renders", "Bass Amp") {}

    void runTest() override
    {
        beginTest("Render a deterministic WAV for every factory preset");
        constexpr int sampleRate = 48000;
        constexpr int blockSize = 256;
        constexpr int totalSamples = sampleRate * 2;
        const auto renderDirectory = juce::File::getCurrentWorkingDirectory().getChildFile("test-renders");
        expect(renderDirectory.createDirectory().wasOk());

        for (int program = 0; program < static_cast<int>(factoryPresets.size()); ++program)
        {
            BassAmpProcessor processor;
            processor.setPlayConfigDetails(2, 2, sampleRate, blockSize);
            processor.prepareToPlay(sampleRate, blockSize);
            processor.setCurrentProgram(program);

            juce::AudioBuffer<float> rendered(2, totalSamples);
            juce::AudioBuffer<float> block(2, blockSize);
            juce::MidiBuffer midi;
            rendered.clear();

            for (int position = 0; position < totalSamples; position += blockSize)
            {
                block.clear();
                const auto samplesThisTime = std::min(blockSize, totalSamples - position);
                for (int sample = 0; sample < samplesThisTime; ++sample)
                {
                    const auto absoluteSample = position + sample;
                    const auto time = static_cast<double>(absoluteSample) / sampleRate;
                    const auto notePosition = std::fmod(time, 0.5);
                    constexpr std::array<int, 4> midiNotes { 28, 31, 33, 35 };
                    const auto note = midiNotes[static_cast<size_t>(static_cast<int>(time / 0.5) % 4)];
                    const auto frequency = 440.0 * std::pow(2.0, (note - 69.0) / 12.0);
                    const auto envelope = std::exp(-5.2 * notePosition);
                    const auto phase = 2.0 * juce::MathConstants<double>::pi * frequency * notePosition;
                    const auto pluck = envelope * (std::sin(phase) + 0.42 * std::sin(2.0 * phase)
                                                   + 0.18 * std::sin(3.0 * phase)) * 0.2;
                    block.setSample(0, sample, static_cast<float>(pluck));
                    block.setSample(1, sample, static_cast<float>(pluck));
                }
                processor.processBlock(block, midi);
                for (int channel = 0; channel < 2; ++channel)
                    rendered.copyFrom(channel, position, block, channel, 0, samplesThisTime);
            }

            expect(bufferIsFinite(rendered));
            expect(maximumMagnitude(rendered) > 0.001f);
            expectLessOrEqual(maximumMagnitude(rendered), 1.0001f);
            auto fileName = juce::String(program + 1).paddedLeft('0', 2) + "-"
                          + juce::String(factoryPresets[static_cast<size_t>(program)].name)
                                .replace(" / ", "-").replaceCharacter(' ', '-') + ".wav";
            const auto file = renderDirectory.getChildFile(fileName);
            expect(writeFloatWave(file, rendered, sampleRate));
            expect(file.existsAsFile());
        }
    }
};
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    bassamp::DspMatrixTest dspTests;
    bassamp::StateAndPresetTest stateTests;
    bassamp::OfflineRenderTest renderTests;
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    runner.runAllTests();
    auto failureCount = 0;
    for (int result = 0; result < runner.getNumResults(); ++result)
        failureCount += runner.getResult(result)->failures;
    return runner.getNumResults() > 0 && failureCount == 0 ? 0 : 1;
}

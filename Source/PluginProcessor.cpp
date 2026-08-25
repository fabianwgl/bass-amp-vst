#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace bassamp
{
BassAmpProcessor::BassAmpProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "BASS_AMP_STATE", createParameterLayout())
{
}

void BassAmpProcessor::prepareToPlay(double newSampleRate, int samplesPerBlock)
{
    engine.prepare(newSampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples(engine.getLatencySamples());
}

void BassAmpProcessor::releaseResources()
{
    engine.reset();
}

bool BassAmpProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return input == output && (output == juce::AudioChannelSet::mono()
                            || output == juce::AudioChannelSet::stereo());
}

void BassAmpProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    processInternal(buffer, false);
}

void BassAmpProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    processInternal(buffer, true);
}

void BassAmpProcessor::processInternal(juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    for (int channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    auto inputPeak = 0.0f;
    for (int channel = 0; channel < std::min(buffer.getNumChannels(), getTotalNumInputChannels()); ++channel)
        inputPeak = std::max(inputPeak, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));

    engine.process(buffer, readEngineParameters(forceBypass));

    auto outputPeak = 0.0f;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        outputPeak = std::max(outputPeak, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));

    inputLevel.store(inputPeak, std::memory_order_relaxed);
    outputLevel.store(outputPeak, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* BassAmpProcessor::createEditor()
{
    return new BassAmpEditor(*this);
}

int BassAmpProcessor::getNumPrograms()
{
    return static_cast<int>(factoryPresets.size());
}

int BassAmpProcessor::getCurrentProgram()
{
    return currentProgram.load(std::memory_order_relaxed);
}

void BassAmpProcessor::setCurrentProgram(int index)
{
    const auto safeIndex = juce::jlimit(0, getNumPrograms() - 1, index);
    const auto& preset = factoryPresets[static_cast<size_t>(safeIndex)].parameters;

    setPlainParameterValue(ParamIDs::input, preset.inputDb);
    setPlainParameterValue(ParamIDs::profile, static_cast<float>(preset.profile));
    setPlainParameterValue(ParamIDs::drive, preset.drive);
    setPlainParameterValue(ParamIDs::compression, preset.compression);
    setPlainParameterValue(ParamIDs::bass, preset.bassDb);
    setPlainParameterValue(ParamIDs::lowMid, preset.lowMidDb);
    setPlainParameterValue(ParamIDs::highMid, preset.highMidDb);
    setPlainParameterValue(ParamIDs::treble, preset.trebleDb);
    setPlainParameterValue(ParamIDs::cabinet, static_cast<float>(preset.cabinet));
    setPlainParameterValue(ParamIDs::blend, preset.blend);
    setPlainParameterValue(ParamIDs::quality, static_cast<float>(preset.quality));
    setPlainParameterValue(ParamIDs::output, preset.outputDb);
    setPlainParameterValue(ParamIDs::bypass, preset.bypass ? 1.0f : 0.0f);
    currentProgram.store(safeIndex, std::memory_order_relaxed);
}

const juce::String BassAmpProcessor::getProgramName(int index)
{
    if (! juce::isPositiveAndBelow(index, getNumPrograms()))
        return {};
    return factoryPresets[static_cast<size_t>(index)].name;
}

void BassAmpProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    auto state = parameters.copyState();
    state.setProperty("factoryProgram", getCurrentProgram(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void BassAmpProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(parameters.state.getType()))
        {
            auto state = juce::ValueTree::fromXml(*xml);
            currentProgram.store(static_cast<int>(state.getProperty("factoryProgram", 0)),
                                 std::memory_order_relaxed);
            parameters.replaceState(state);
        }
    }
}

juce::AudioProcessorParameter* BassAmpProcessor::getBypassParameter() const
{
    return parameters.getParameter(ParamIDs::bypass);
}

juce::AudioProcessorValueTreeState::ParameterLayout BassAmpProcessor::createParameterLayout()
{
    using FloatParameter = juce::AudioParameterFloat;
    using ChoiceParameter = juce::AudioParameterChoice;
    using BoolParameter = juce::AudioParameterBool;
    using ParameterID = juce::ParameterID;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> layout;
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::input, 1), "Input",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f, "dB"));
    layout.push_back(std::make_unique<ChoiceParameter>(ParameterID(ParamIDs::profile, 1), "Profile",
        profileNames, 0));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::drive, 1), "Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f, "%"));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::compression, 1), "Compression",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 25.0f, "%"));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::bass, 1), "Bass",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::lowMid, 1), "Low Mid",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::highMid, 1), "High Mid",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::treble, 1), "Treble",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.push_back(std::make_unique<ChoiceParameter>(ParameterID(ParamIDs::cabinet, 1), "Cabinet",
        cabinetNames, 0));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::blend, 1), "Clean / Amp Blend",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 80.0f, "%"));
    layout.push_back(std::make_unique<ChoiceParameter>(ParameterID(ParamIDs::quality, 1), "Quality",
        qualityNames, 0));
    layout.push_back(std::make_unique<FloatParameter>(ParameterID(ParamIDs::output, 1), "Output",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), -3.0f, "dB"));
    layout.push_back(std::make_unique<BoolParameter>(ParameterID(ParamIDs::bypass, 1), "Bypass", false));
    return { layout.begin(), layout.end() };
}

EngineParameters BassAmpProcessor::readEngineParameters(bool forceBypass) const noexcept
{
    EngineParameters result;
    result.inputDb = parameters.getRawParameterValue(ParamIDs::input)->load();
    result.profile = static_cast<int>(parameters.getRawParameterValue(ParamIDs::profile)->load());
    result.drive = parameters.getRawParameterValue(ParamIDs::drive)->load();
    result.compression = parameters.getRawParameterValue(ParamIDs::compression)->load();
    result.bassDb = parameters.getRawParameterValue(ParamIDs::bass)->load();
    result.lowMidDb = parameters.getRawParameterValue(ParamIDs::lowMid)->load();
    result.highMidDb = parameters.getRawParameterValue(ParamIDs::highMid)->load();
    result.trebleDb = parameters.getRawParameterValue(ParamIDs::treble)->load();
    result.cabinet = static_cast<int>(parameters.getRawParameterValue(ParamIDs::cabinet)->load());
    result.blend = parameters.getRawParameterValue(ParamIDs::blend)->load();
    result.quality = static_cast<int>(parameters.getRawParameterValue(ParamIDs::quality)->load());
    result.outputDb = parameters.getRawParameterValue(ParamIDs::output)->load();
    result.bypass = forceBypass || parameters.getRawParameterValue(ParamIDs::bypass)->load() >= 0.5f;
    return result;
}

void BassAmpProcessor::setPlainParameterValue(const char* parameterId, float plainValue)
{
    if (auto* parameter = parameters.getParameter(parameterId))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(plainValue));
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new bassamp::BassAmpProcessor();
}

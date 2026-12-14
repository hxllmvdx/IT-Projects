// SPDX-License-Identifier: AGPL-3.0-only
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::AudioParameterFloatAttributes percentLabel()
{
    return juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); })
        .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() * 0.01f; });
}
}

BreadboardProcessor::BreadboardProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "BreadboardState", createParameters())
{
    drive = parameters.getRawParameterValue ("drive");
    tone = parameters.getRawParameterValue ("tone");
    level = parameters.getRawParameterValue ("level");
    macro = parameters.getRawParameterValue ("macro");
    mode = parameters.getRawParameterValue ("mode");
    bypass = parameters.getRawParameterValue ("bypass");

    for (size_t i = 0; i < pedal::modes.size(); ++i)
    {
        const auto& circuit = pedal::modes[i];
        circuitParameters[i] = { parameters.getRawParameterValue (circuit.capId),
                                 parameters.getRawParameterValue (circuit.clipId),
                                 parameters.getRawParameterValue (circuit.filterId),
                                 parameters.getRawParameterValue (circuit.macroId) };
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout BreadboardProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto addControl = [&layout] (const char* id, const char* name, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
            defaultValue, percentLabel()));
    };
    addControl ("drive", "Drive", 0.42f);
    addControl ("tone", "Tone", 0.5f);
    addControl ("macro", "Custom control", 0.5f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "level", 1 }, "Level", juce::NormalisableRange<float> (-30.0f, 12.0f, 0.1f), -6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 }, "Mode",
        juce::StringArray { pedal::modeNames[0], pedal::modeNames[1], pedal::modeNames[2] }, 1));

    for (size_t i = 0; i < pedal::modes.size(); ++i)
    {
        const auto& circuit = pedal::modes[i];
        const juce::String name (pedal::modeNames[i]);
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { circuit.capId, 1 }, name + " input capacitor",
            juce::StringArray { pedal::capNames[0], pedal::capNames[1], pedal::capNames[2] }, circuit.defaultCap));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { circuit.clipId, 1 }, name + " clipping",
            juce::StringArray { circuit.clipOptions[0], circuit.clipOptions[1] }, 0));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { circuit.filterId, 1 }, name + " output filter", true));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { circuit.macroId, 1 }, name + " custom control",
            juce::StringArray { "None", circuit.macroName, "Filter cutoff" }, 0));
    }
    return layout;
}

pedal::Settings BreadboardProcessor::readSettings() const noexcept
{
    const auto get = [] (Raw value) { return value->load (std::memory_order_relaxed); };
    pedal::Settings settings;
    settings.drive = get (drive);
    settings.tone = get (tone);
    settings.level = juce::Decibels::decibelsToGain (get (level));
    settings.macro = get (macro);
    settings.mode = juce::roundToInt (get (mode));
    settings.bypass = get (bypass);

    for (size_t i = 0; i < circuitParameters.size(); ++i)
    {
        const auto& circuit = circuitParameters[i];
        settings.circuits[i] = { juce::roundToInt (get (circuit.cap)), get (circuit.clip),
                                 get (circuit.filter), juce::roundToInt (get (circuit.macro)) };
    }
    return settings;
}

void BreadboardProcessor::prepareToPlay (double sampleRate, int maxBlockSize)
{
    engine.prepare (sampleRate, getTotalNumInputChannels(), juce::jmax (1, maxBlockSize), readSettings());
    setLatencySamples (engine.getLatency());
}

bool BreadboardProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto out = layout.getMainOutputChannelSet();
    return out == layout.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void BreadboardProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    render (audio, false);
}

void BreadboardProcessor::processBlockBypassed (juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    render (audio, true);
}

void BreadboardProcessor::render (juce::AudioBuffer<float>& audio, bool hostBypass)
{
    juce::ScopedNoDenormals noDenormals;
    auto settings = readSettings();
    if (hostBypass)
        settings.bypass = 1.0f;
    if (audio.getNumSamples() > 0)
    {
        auto* const* channels = audio.getArrayOfWritePointers();
        juce::AudioBuffer<float> mainBus (channels, getTotalNumInputChannels(), audio.getNumSamples());
        engine.process (mainBus, settings);
    }
}

juce::AudioProcessorParameter* BreadboardProcessor::getBypassParameter() const
{
    return parameters.getParameter ("bypass");
}

juce::AudioProcessorEditor* BreadboardProcessor::createEditor()
{
    return new BreadboardEditor (*this);
}

void BreadboardProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void BreadboardProcessor::setStateInformation (const void* data, int bytes)
{
    if (const auto xml = getXmlFromBinary (data, bytes))
        if (xml->hasTagName (parameters.state.getType().toString()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BreadboardProcessor();
}

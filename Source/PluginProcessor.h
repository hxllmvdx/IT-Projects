// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "PedalDSP.h"
#include <juce_audio_processors/juce_audio_processors.h>

class BreadboardProcessor final : public juce::AudioProcessor
{
public:
    BreadboardProcessor();

    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Breadboard"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.18; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    using Raw = const std::atomic<float>*;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    pedal::Settings readSettings() const noexcept;
    void render (juce::AudioBuffer<float>&, bool hostBypass);

    Raw drive = nullptr, tone = nullptr, level = nullptr, macro = nullptr;
    Raw bypass = nullptr, mode = nullptr;
    struct CircuitParameters { Raw cap, clip, filter, macro; };
    std::array<CircuitParameters, pedal::modeCount> circuitParameters {};
    pedal::Engine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BreadboardProcessor)
};

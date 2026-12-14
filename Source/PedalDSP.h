// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "PedalSettings.h"
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace pedal
{
class Engine
{
public:
    void prepare (double sampleRate, int channels, int blockSize, const Settings& settings)
    {
        oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            static_cast<size_t> (channels), 2,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        capacity = blockSize;
        oversampling->initProcessing (static_cast<size_t> (capacity));
        latency = juce::roundToInt (oversampling->getLatencyInSamples());
        dryDelay.setMaximumDelayInSamples (latency + 1);
        dryDelay.prepare ({ sampleRate, static_cast<juce::uint32> (capacity),
                            static_cast<juce::uint32> (channels) });
        dryDelay.setDelay (static_cast<float> (latency));
        dry.setSize (channels, capacity);

        const auto upsampledRate = sampleRate * 4.0;
        coefficientScale = static_cast<float> (-juce::MathConstants<double>::twoPi / upsampledRate);
        dcCoefficient = coefficient (15.0f);

        for (auto& circuit : circuits)
        {
            circuit = {};
            circuit.gain.reset (upsampledRate, 0.018);
            circuit.cap.reset (upsampledRate, 0.018);
            circuit.clip.reset (upsampledRate, 0.018);
            circuit.character.reset (upsampledRate, 0.018);
            circuit.tone.reset (upsampledRate, 0.018);
            circuit.output.reset (upsampledRate, 0.018);
            circuit.filter.reset (upsampledRate, 0.018);
            circuit.weight.reset (upsampledRate, 0.025);
        }

        level.reset (sampleRate, 0.018);
        bypass.reset (sampleRate, 0.018);
        setTargets (settings, true);
    }

    int getLatency() const noexcept { return latency; }

    void process (juce::AudioBuffer<float>& buffer, const Settings& settings) noexcept
    {
        if (oversampling == nullptr)
            return;

        setTargets (settings, false);
        juce::dsp::AudioBlock<float> fullBlock (buffer);
        const auto samples = buffer.getNumSamples();

        for (int offset = 0; offset < samples;)
        {
            const auto count = juce::jmin (capacity, samples - offset);
            auto block = fullBlock.getSubBlock (static_cast<size_t> (offset),
                                               static_cast<size_t> (count));
            processBlock (block);
            offset += count;
        }
    }

private:
    using Ramp = juce::SmoothedValue<float>;

    struct LowPass
    {
        float tick (float sample, float coeff) noexcept
        {
            history += coeff * (sample - history);
            return history;
        }

        float history = 0.0f;
    };

    struct Channel
    {
        LowPass input, dc, tone, output;
    };

    struct Circuit
    {
        Ramp gain, cap, clip, character, tone, output, filter, weight;
        std::array<Channel, 2> channels;
    };

    float coefficient (float hz) const noexcept
    {
        return -std::expm1 (coefficientScale * hz);
    }

    void setTargets (const Settings& settings, bool initialise) noexcept
    {
        const auto apply = [initialise] (Ramp& ramp, float value)
        {
            if (initialise)
                ramp.setCurrentAndTargetValue (value);
            else
                ramp.setTargetValue (value);
        };

        constexpr std::array minDriveDb { 13.0f, 8.0f, 2.0f };
        constexpr std::array driveSpanDb { 35.0f, 33.0f, 27.0f };
        const auto toneScale = std::exp2 ((settings.tone - 0.5f) * 3.0f);

        for (size_t i = 0; i < circuits.size(); ++i)
        {
            auto& circuit = circuits[i];
            const auto& config = settings.circuits[i];
            const auto voicing = config.assignment == 1 ? settings.macro : 0.5f;
            const auto cutoff = config.assignment == 2 ? std::exp2 ((settings.macro - 0.5f) * 4.0f)
                                                       : 1.0f;

            apply (circuit.gain, juce::Decibels::decibelsToGain (minDriveDb[i] + driveSpanDb[i] * settings.drive));
            apply (circuit.cap, coefficient (capCutoffs[static_cast<size_t> (config.cap)]));
            apply (circuit.clip, config.clip);
            apply (circuit.character, voicing);
            apply (circuit.tone, coefficient (modes[i].defaultToneCutoff * toneScale));
            apply (circuit.output, coefficient (modes[i].defaultToneCutoff * cutoff));
            apply (circuit.filter, config.filter);
            apply (circuit.weight, static_cast<int> (i) == settings.mode ? 1.0f : 0.0f);
        }

        apply (level, settings.level);
        apply (bypass, settings.bypass);
    }

    static float clipSample (size_t mode, float sample, float choice, float character) noexcept
    {
        switch (mode)
        {
            case 0:
            {
                const auto bias = juce::jmap (character, 0.15f, 2.1f) + choice * 1.45f;
                const auto curvature = 1.0f + choice * 1.6f;
                return 0.83f * (std::tanh (curvature * sample + bias) - std::tanh (bias));
            }
            case 1:
            {
                const auto threshold = juce::jmap (character, 0.30f, 0.98f);
                const auto negative = threshold * (1.0f - 0.65f * choice);
                return juce::jlimit (-negative, threshold, sample);
            }
            default:
            {
                const auto threshold = juce::jmap (character, 0.58f, 1.42f) * (0.53f + 0.75f * choice);
                const auto normalised = sample / threshold;
                return sample / std::sqrt (1.0f + normalised * normalised);
            }
        }
    }

    void processBlock (juce::dsp::AudioBlock<float> block) noexcept
    {
        const auto channelCount = block.getNumChannels();
        const auto samples = block.getNumSamples();
        for (size_t ch = 0; ch < channelCount; ++ch)
        {
            auto* delayed = dry.getWritePointer (static_cast<int> (ch));
            const auto* input = block.getChannelPointer (ch);
            for (size_t n = 0; n < samples; ++n)
            {
                dryDelay.pushSample (static_cast<int> (ch), input[n]);
                delayed[n] = dryDelay.popSample (static_cast<int> (ch));
            }
        }

        auto up = oversampling->processSamplesUp (block);
        for (size_t n = 0; n < up.getNumSamples(); ++n)
        {
            std::array<float, 2> mix {};
            for (size_t i = 0; i < circuits.size(); ++i)
            {
                auto& circuit = circuits[i];
                const auto gain = circuit.gain.getNextValue();
                const auto cap = circuit.cap.getNextValue();
                const auto clip = circuit.clip.getNextValue();
                const auto character = circuit.character.getNextValue();
                const auto tone = circuit.tone.getNextValue();
                const auto output = circuit.output.getNextValue();
                const auto filter = circuit.filter.getNextValue();
                const auto weight = circuit.weight.getNextValue();

                for (size_t ch = 0; ch < channelCount; ++ch)
                {
                    auto& state = circuit.channels[ch];
                    const auto input = up.getChannelPointer (ch)[n];
                    const auto highPassed = gain * (input - state.input.tick (input, cap));
                    const auto clipped = clipSample (i, highPassed, clip, character);
                    const auto centred = clipped - state.dc.tick (clipped, dcCoefficient);
                    const auto lowPassed = state.tone.tick (centred, tone);
                    const auto filtered = state.output.tick (lowPassed, output);
                    mix[ch] += weight * (lowPassed + filter * (filtered - lowPassed));
                }
            }

            for (size_t ch = 0; ch < channelCount; ++ch)
                up.getChannelPointer (ch)[n] = mix[ch];
        }

        oversampling->processSamplesDown (block);
        for (size_t n = 0; n < samples; ++n)
        {
            const auto gain = level.getNextValue();
            const auto blend = bypass.getNextValue();
            for (size_t ch = 0; ch < channelCount; ++ch)
            {
                auto& dest = block.getChannelPointer (ch)[n];
                const auto wet = gain * dest;
                dest = wet + blend * (dry.getReadPointer (static_cast<int> (ch))[n] - wet);
            }
        }
    }

    std::array<Circuit, modeCount> circuits;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
    juce::AudioBuffer<float> dry;
    Ramp level, bypass;
    float coefficientScale = 0.0f;
    float dcCoefficient = 0.0f;
    int latency = 0;
    int capacity = 0;
};
}

// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "PluginProcessor.h"

class BreadboardEditor final : public juce::AudioProcessorEditor
{
public:
    explicit BreadboardEditor (BreadboardProcessor&);
    ~BreadboardEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Theme final : public juce::LookAndFeel_V4
    {
    public:
        Theme();
        void setAccent (juce::Colour);
        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float position, float start, float end, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                                   bool highlighted, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
        void drawComboBox (juce::Graphics&, int width, int height, bool, int, int, int, int,
                           juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;

        juce::Colour accent;
    };

    using State = juce::AudioProcessorValueTreeState;
    void selectMode (int);
    void refreshAssignment();
    void setCircuitVisible (bool);
    juce::Rectangle<int> knobBounds (int) const;

    State& state;
    Theme theme;
    std::array<juce::TextButton, 3> modeButtons;
    std::array<juce::Slider, 4> knobs;
    juce::TextButton bypass { "Bypass" }, drawer { "Hide circuit" }, outputFilter { "On" };
    juce::ComboBox capacitor, clipping, assignment;
    std::array<std::unique_ptr<State::SliderAttachment>, 4> knobAttachments;
    std::unique_ptr<State::ButtonAttachment> bypassAttachment, filterAttachment;
    std::unique_ptr<State::ComboBoxAttachment> capAttachment, clipAttachment, assignmentAttachment;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment, macroListener, filterListener;
    int mode = -1;
    bool circuitVisible = true;
    bool macroVisible = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BreadboardEditor)
};

// SPDX-License-Identifier: AGPL-3.0-only
#include "PluginEditor.h"

namespace
{
const juce::Colour background (0xff121617), panel (0xff1a2020), border (0xff353f3c),
                   ink (0xfff0eee3), muted (0xffa5aea6);
const std::array accents { juce::Colour (0xfff09d78), juce::Colour (0xffe6c374), juce::Colour (0xff9ed5a1) };
constexpr int width = 726, expandedHeight = 575, collapsedHeight = 348;
constexpr std::array knobNames { "Drive", "Tone", "Level", "Custom control" };
constexpr std::array knobIds { "drive", "tone", "level", "macro" };
constexpr std::array stageLabels { "Input capacitor", "Clipping", "Output filter" };
constexpr std::array stageHelp { "Bass into the drive", "Shape of the overload", "Extra high-end roll-off" };

juce::Font type (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

void label (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, float size,
            juce::Colour colour, bool bold = false, juce::Justification align = juce::Justification::centredLeft)
{
    g.setColour (colour);
    g.setFont (type (size, bold));
    g.drawText (text, area, align);
}

void card (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour fill)
{
    g.setColour (fill);
    g.fillRoundedRectangle (area, 9.0f);
    g.setColour (border);
    g.drawRoundedRectangle (area.reduced (0.5f), 9.0f, 1.0f);
}

void stageSymbol (juce::Graphics& g, int index, float x, float y, juce::Colour accent)
{
    juce::Path symbol;
    symbol.startNewSubPath (x, y + 9.0f);
    if (index == 0)
    {
        symbol.lineTo (x + 7.0f, y + 9.0f);
        symbol.startNewSubPath (x + 7.0f, y + 2.0f);
        symbol.lineTo (x + 7.0f, y + 16.0f);
        symbol.startNewSubPath (x + 12.0f, y + 2.0f);
        symbol.lineTo (x + 12.0f, y + 16.0f);
        symbol.startNewSubPath (x + 12.0f, y + 9.0f);
        symbol.lineTo (x + 19.0f, y + 9.0f);
    }
    else if (index == 1)
    {
        symbol.lineTo (x + 5.0f, y + 9.0f);
        symbol.lineTo (x + 9.0f, y + 3.0f);
        symbol.lineTo (x + 14.0f, y + 3.0f);
        symbol.lineTo (x + 19.0f, y + 9.0f);
    }
    else
    {
        symbol.lineTo (x + 8.0f, y + 9.0f);
        symbol.lineTo (x + 19.0f, y + 16.0f);
    }
    g.setColour (accent);
    g.strokePath (symbol, juce::PathStrokeType (1.45f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
}

BreadboardEditor::Theme::Theme()
{
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedTextColourId, background);
    setAccent (accents[1]);
}

void BreadboardEditor::Theme::setAccent (juce::Colour colour)
{
    accent = colour;
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colour);
}

void BreadboardEditor::Theme::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                                float position, float start, float end, juce::Slider& slider)
{
    const auto area = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                              static_cast<float> (w), static_cast<float> (h));
    const auto c = area.getCentre();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.43f;
    const auto angle = start + position * (end - start);
    const auto active = slider.isEnabled() ? accent : muted;
    juce::Path track, filled;
    track.addCentredArc (c.x, c.y, radius, radius, 0.0f, start, end, true);
    filled.addCentredArc (c.x, c.y, radius, radius, 0.0f, start, angle, true);
    const juce::PathStrokeType stroke (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (border);
    g.strokePath (track, stroke);
    g.setColour (active);
    g.strokePath (filled, stroke);

    const auto face = area.withSizeKeepingCentre (radius * 1.56f, radius * 1.56f);
    g.setColour (juce::Colours::black.withAlpha (0.42f));
    g.fillEllipse (face.translated (0.0f, 3.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff48504a), face.getTopLeft(),
                                           juce::Colour (0xff222826), face.getBottomRight(), false));
    g.fillEllipse (face);
    g.setColour (juce::Colour (0xff606961));
    g.drawEllipse (face.reduced (0.5f), 1.0f);
    g.setColour (juce::Colour (0xff2a302d));
    g.drawEllipse (face.reduced (5.0f), 1.0f);

    const juce::Point<float> direction (std::sin (angle), -std::cos (angle));
    g.setColour (active);
    g.drawLine ({ c + direction * radius * 0.45f, c + direction * radius * 0.68f }, 2.4f);
    if (slider.hasKeyboardFocus (true))
        g.drawEllipse (area.withSizeKeepingCentre (radius * 2.17f, radius * 2.17f), 1.0f);
}

void BreadboardEditor::Theme::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                     const juce::Colour&, bool highlighted, bool down)
{
    const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
    const auto selected = button.getToggleState();
    const auto fill = selected ? accent : juce::Colour (0xff252c2a);
    g.setColour (fill.brighter (down ? 0.16f : highlighted ? 0.08f : 0.0f));
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (selected || button.hasKeyboardFocus (true) ? accent : border);
    g.drawRoundedRectangle (area, 6.0f, 1.0f);
}

void BreadboardEditor::Theme::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    label (g, button.getButtonText(), button.getLocalBounds(), 14.0f,
           button.getToggleState() ? background : ink, true, juce::Justification::centred);
}

void BreadboardEditor::Theme::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int,
                                             juce::ComboBox& box)
{
    const auto area = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (w) - 1.0f,
                                             static_cast<float> (h) - 1.0f);
    g.setColour (juce::Colour (0xff242b28));
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (box.hasKeyboardFocus (true) ? accent : border);
    g.drawRoundedRectangle (area, 6.0f, 1.0f);
    const auto x = area.getRight() - 15.0f;
    const auto y = area.getCentreY();
    juce::Path arrow;
    arrow.startNewSubPath (x - 3.5f, y - 2.0f);
    arrow.lineTo (x, y + 2.0f);
    arrow.lineTo (x + 3.5f, y - 2.0f);
    g.setColour (accent);
    g.strokePath (arrow, juce::PathStrokeType (1.35f));
}

juce::Font BreadboardEditor::Theme::getComboBoxFont (juce::ComboBox&)
{
    return type (14.0f);
}

BreadboardEditor::BreadboardEditor (BreadboardProcessor& owner)
    : AudioProcessorEditor (owner), state (owner.parameters)
{
    setOpaque (true);
    setLookAndFeel (&theme);

    for (size_t i = 0; i < modeButtons.size(); ++i)
    {
        auto& button = modeButtons[i];
        button.setButtonText (pedal::modeNames[i]);
        button.onClick = [this, i] { modeAttachment->setValueAsCompleteGesture (static_cast<float> (i)); };
        addAndMakeVisible (button);
    }

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& knob = knobs[i];
        knob.setTitle (knobNames[i]);
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob.setRotaryParameters (3.90f, 8.66f, true);
        knob.onValueChange = [this] { repaint (22, 111, 682, 185); };
        addAndMakeVisible (knob);
        knobAttachments[i] = std::make_unique<State::SliderAttachment> (state, knobIds[i], knob);
    }

    bypass.setClickingTogglesState (true);
    addAndMakeVisible (bypass);
    bypassAttachment = std::make_unique<State::ButtonAttachment> (state, "bypass", bypass);
    drawer.onClick = [this] { setCircuitVisible (! circuitVisible); };
    addAndMakeVisible (drawer);

    capacitor.setTitle ("Input capacitor");
    clipping.setTitle ("Clipping type");
    assignment.setTitle ("Custom control assignment");
    outputFilter.setTitle ("Output filter");
    outputFilter.setClickingTogglesState (true);
    addAndMakeVisible (capacitor);
    addAndMakeVisible (clipping);
    addAndMakeVisible (outputFilter);
    addAndMakeVisible (assignment);

    modeAttachment = std::make_unique<juce::ParameterAttachment> (
        *state.getParameter ("mode"), [this] (float value) { selectMode (juce::roundToInt (value)); }, nullptr);
    modeAttachment->sendInitialUpdate();
    setCircuitVisible (true);
}

BreadboardEditor::~BreadboardEditor()
{
    setLookAndFeel (nullptr);
}

void BreadboardEditor::selectMode (int next)
{
    if (mode == next)
        return;

    macroListener.reset();
    filterListener.reset();
    capAttachment.reset();
    clipAttachment.reset();
    filterAttachment.reset();
    assignmentAttachment.reset();
    mode = next;
    const auto index = static_cast<size_t> (mode);
    const auto& circuit = pedal::modes[index];
    theme.setAccent (accents[index]);
    for (size_t i = 0; i < modeButtons.size(); ++i)
        modeButtons[i].setToggleState (i == index, juce::dontSendNotification);

    capacitor.clear (juce::dontSendNotification);
    clipping.clear (juce::dontSendNotification);
    assignment.clear (juce::dontSendNotification);
    capacitor.addItemList ({ pedal::capNames[0], pedal::capNames[1], pedal::capNames[2] }, 1);
    clipping.addItemList ({ circuit.clipOptions[0], circuit.clipOptions[1] }, 1);
    assignment.addItemList ({ "None", circuit.macroName, "Filter cutoff" }, 1);

    capAttachment = std::make_unique<State::ComboBoxAttachment> (state, circuit.capId, capacitor);
    clipAttachment = std::make_unique<State::ComboBoxAttachment> (state, circuit.clipId, clipping);
    filterAttachment = std::make_unique<State::ButtonAttachment> (state, circuit.filterId, outputFilter);
    assignmentAttachment = std::make_unique<State::ComboBoxAttachment> (state, circuit.macroId, assignment);
    macroListener = std::make_unique<juce::ParameterAttachment> (
        *state.getParameter (circuit.macroId), [this] (float) { refreshAssignment(); }, nullptr);
    filterListener = std::make_unique<juce::ParameterAttachment> (
        *state.getParameter (circuit.filterId), [this] (float) { refreshAssignment(); }, nullptr);
    refreshAssignment();
}

void BreadboardEditor::refreshAssignment()
{
    const auto& circuit = pedal::modes[static_cast<size_t> (mode)];
    const auto* assignmentParameter = state.getParameter (circuit.macroId);
    const auto target = juce::roundToInt (assignmentParameter->convertFrom0to1 (assignmentParameter->getValue()));
    const auto filterOn = state.getParameter (circuit.filterId)->getValue() >= 0.5f;
    assignment.setItemEnabled (3, filterOn);
    outputFilter.setButtonText (filterOn ? "On" : "Off");
    macroVisible = target == 1 || (target == 2 && filterOn);
    knobs.back().setVisible (macroVisible);
    knobs.back().setTitle (target == 1 ? circuit.macroName : "Filter cutoff");
    resized();
    repaint();
}

void BreadboardEditor::setCircuitVisible (bool visible)
{
    circuitVisible = visible;
    drawer.setButtonText (visible ? "Hide circuit" : "Open circuit");
    capacitor.setVisible (visible);
    clipping.setVisible (visible);
    outputFilter.setVisible (visible);
    assignment.setVisible (visible);
    setSize (width, visible ? expandedHeight : collapsedHeight);
    repaint();
}

juce::Rectangle<int> BreadboardEditor::knobBounds (int index) const
{
    const auto count = macroVisible ? 4 : 3;
    const auto slot = 630 / count;
    return { 48 + index * slot + (slot - 118) / 2, 152, 118, 100 };
}

void BreadboardEditor::resized()
{
    bypass.setBounds (600, 25, 103, 34);
    for (size_t i = 0; i < modeButtons.size(); ++i)
        modeButtons[i].setBounds (22 + static_cast<int> (i) * 230, 77, 222, 34);
    for (size_t i = 0; i < knobs.size(); ++i)
        knobs[i].setBounds (knobBounds (static_cast<int> (i)));

    drawer.setBounds (573, 306, 130, 32);
    capacitor.setBounds (35, 430, 180, 34);
    clipping.setBounds (273, 430, 180, 34);
    outputFilter.setBounds (511, 430, 179, 34);
    assignment.setBounds (516, 507, 172, 34);
}

void BreadboardEditor::paint (juce::Graphics& g)
{
    const auto& circuit = pedal::modes[static_cast<size_t> (juce::jmax (0, mode))];
    g.fillAll (background);
    card (g, { 22.0f, 24.0f, 38.0f, 37.0f }, panel);
    stageSymbol (g, 1, 31.0f, 34.0f, theme.accent);
    label (g, "Breadboard", { 72, 22, 270, 37 }, 32.0f, ink, true);

    card (g, { 22.0f, 121.0f, 682.0f, 173.0f }, panel);
    label (g, circuit.character, { 34, 128, 658, 22 }, 13.0f, muted, false, juce::Justification::centred);

    for (int i = 0; i < (macroVisible ? 4 : 3); ++i)
    {
        const auto bounds = knobBounds (i);
        const auto& knob = knobs[static_cast<size_t> (i)];
        label (g, knob.getTitle(), { bounds.getX(), 251, bounds.getWidth(), 18 }, 14.5f, ink, true,
               juce::Justification::centred);
        const auto number = i == 2 ? juce::String (knob.getValue(), 1) + " dB"
                                   : juce::String (juce::roundToInt (knob.getValue() * 100.0)) + "%";
        label (g, number, { bounds.getX(), 270, bounds.getWidth(), 16 }, 12.0f, muted, false,
               juce::Justification::centred);
    }

    label (g, "Circuit", { 22, 307, 220, 30 }, 20.0f, ink, true);
    if (! circuitVisible)
        return;

    for (int i = 0; i < 3; ++i)
    {
        const auto x = 22 + i * 238;
        card (g, { static_cast<float> (x), 350.0f, 206.0f, 126.0f }, panel);
        stageSymbol (g, i, static_cast<float> (x) + 13.0f, 364.0f, theme.accent);
        label (g, stageLabels[static_cast<size_t> (i)], { x + 40, 361, 154, 23 }, 15.0f, ink, true);
        label (g, stageHelp[static_cast<size_t> (i)], { x + 13, 394, 181, 21 }, 13.0f, muted);
        if (i < 2)
        {
            const auto lineX = static_cast<float> (x) + 214.0f;
            g.setColour (theme.accent.withAlpha (0.65f));
            g.drawHorizontalLine (413, lineX, lineX + 15.0f);
            g.drawLine (lineX + 11.0f, 409.0f, lineX + 15.0f, 413.0f, 1.2f);
            g.drawLine (lineX + 11.0f, 417.0f, lineX + 15.0f, 413.0f, 1.2f);
        }
    }

    card (g, { 22.0f, 495.0f, 682.0f, 58.0f }, panel);
    label (g, "Custom control", { 36, 501, 180, 23 }, 15.0f, ink, true);
    label (g, "Choose an extra knob for the pedal.", { 36, 524, 395, 19 }, 13.0f, muted);
}

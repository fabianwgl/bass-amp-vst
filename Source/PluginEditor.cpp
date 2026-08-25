#include "PluginEditor.h"

#include <cmath>

namespace bassamp
{
namespace Colours
{
const auto charcoal = juce::Colour::fromRGB(24, 22, 20);
const auto panel = juce::Colour::fromRGB(42, 37, 32);
const auto panelLight = juce::Colour::fromRGB(58, 49, 40);
const auto cream = juce::Colour::fromRGB(230, 216, 180);
const auto brass = juce::Colour::fromRGB(184, 132, 55);
const auto amber = juce::Colour::fromRGB(239, 151, 40);
const auto oxblood = juce::Colour::fromRGB(82, 27, 29);
const auto nearBlack = juce::Colour::fromRGB(10, 10, 9);
}

VintageLookAndFeel::VintageLookAndFeel()
{
    setColour(juce::Label::textColourId, Colours::cream);
    setColour(juce::Slider::textBoxTextColourId, Colours::cream);
    setColour(juce::Slider::textBoxBackgroundColourId, Colours::nearBlack.withAlpha(0.65f));
    setColour(juce::Slider::textBoxOutlineColourId, Colours::brass.withAlpha(0.35f));
    setColour(juce::ComboBox::textColourId, Colours::cream);
    setColour(juce::ComboBox::backgroundColourId, Colours::nearBlack);
    setColour(juce::ComboBox::outlineColourId, Colours::brass.withAlpha(0.7f));
    setColour(juce::PopupMenu::backgroundColourId, Colours::charcoal);
    setColour(juce::PopupMenu::textColourId, Colours::cream);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colours::oxblood);
    setColour(juce::TextButton::buttonColourId, Colours::panelLight);
    setColour(juce::TextButton::buttonOnColourId, Colours::oxblood);
}

void VintageLookAndFeel::drawRotarySlider(juce::Graphics& graphics, int x, int y, int width,
                                           int height, float sliderPosition,
                                           float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height))
                    .reduced(8.0f);
    const auto diameter = std::min(bounds.getWidth(), bounds.getHeight());
    auto knob = juce::Rectangle<float>(diameter, diameter).withCentre(bounds.getCentre());
    const auto angle = rotaryStartAngle + sliderPosition * (rotaryEndAngle - rotaryStartAngle);

    graphics.setColour(Colours::nearBlack.withAlpha(0.65f));
    graphics.fillEllipse(knob.translated(2.5f, 3.5f));

    juce::ColourGradient metal(Colours::panelLight.brighter(0.18f), knob.getX(), knob.getY(),
                               Colours::nearBlack, knob.getRight(), knob.getBottom(), false);
    graphics.setGradientFill(metal);
    graphics.fillEllipse(knob);
    graphics.setColour(Colours::brass.withAlpha(slider.isEnabled() ? 0.9f : 0.35f));
    graphics.drawEllipse(knob, 2.0f);

    juce::Path arc;
    arc.addCentredArc(knob.getCentreX(), knob.getCentreY(), diameter * 0.58f, diameter * 0.58f,
                      0.0f, rotaryStartAngle, angle, true);
    graphics.setColour(Colours::amber.withAlpha(0.8f));
    graphics.strokePath(arc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    juce::Path pointer;
    const auto pointerLength = diameter * 0.31f;
    const auto pointerWidth = std::max(2.0f, diameter * 0.045f);
    pointer.addRoundedRectangle(-pointerWidth * 0.5f, -pointerLength, pointerWidth,
                                pointerLength * 0.7f, pointerWidth * 0.5f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle)
                               .translated(knob.getCentreX(), knob.getCentreY()));
    graphics.setColour(Colours::cream);
    graphics.fillPath(pointer);
}

void VintageLookAndFeel::drawComboBox(juce::Graphics& graphics, int width, int height,
                                       bool isButtonDown, int, int, int, int,
                                       juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width),
                                         static_cast<float>(height)).reduced(0.5f);
    graphics.setColour(isButtonDown ? Colours::oxblood : Colours::nearBlack.withAlpha(0.86f));
    graphics.fillRoundedRectangle(bounds, 4.0f);
    graphics.setColour(Colours::brass.withAlpha(0.75f));
    graphics.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    juce::Path arrow;
    const auto centreX = static_cast<float>(width - 14);
    const auto centreY = static_cast<float>(height) * 0.5f;
    arrow.startNewSubPath(centreX - 4.0f, centreY - 2.0f);
    arrow.lineTo(centreX, centreY + 2.0f);
    arrow.lineTo(centreX + 4.0f, centreY - 2.0f);
    graphics.setColour(Colours::amber);
    graphics.strokePath(arrow, juce::PathStrokeType(1.8f));
    box.setColour(juce::ComboBox::textColourId, Colours::cream);
}

void VintageLookAndFeel::drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button,
                                           bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto colour = button.getToggleState() ? Colours::oxblood : Colours::panelLight;
    if (highlighted || down)
        colour = colour.brighter(0.12f);
    graphics.setColour(colour);
    graphics.fillRoundedRectangle(bounds, 5.0f);
    graphics.setColour(button.getToggleState() ? Colours::amber : Colours::brass);
    graphics.drawRoundedRectangle(bounds, 5.0f, 1.5f);
    graphics.setColour(Colours::cream);
    graphics.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    graphics.drawFittedText(button.getButtonText(), button.getLocalBounds(),
                            juce::Justification::centred, 1);
}

void LevelMeter::setLevels(float input, float output)
{
    inputLevel = juce::jlimit(0.0f, 1.0f, input);
    outputLevel = juce::jlimit(0.0f, 1.0f, output);
    repaint();
}

void LevelMeter::paint(juce::Graphics& graphics)
{
    auto area = getLocalBounds().reduced(4);
    auto labels = area.removeFromBottom(16);
    const auto meterWidth = std::max(7, area.getWidth() / 4);
    auto left = juce::Rectangle<int>(area.getCentreX() - meterWidth - 4, area.getY(),
                                     meterWidth, area.getHeight());
    auto right = juce::Rectangle<int>(area.getCentreX() + 4, area.getY(),
                                      meterWidth, area.getHeight());

    const auto drawMeter = [&graphics](juce::Rectangle<int> bounds, float value)
    {
        graphics.setColour(Colours::nearBlack);
        graphics.fillRoundedRectangle(bounds.toFloat(), 2.0f);
        const auto fillHeight = juce::roundToInt(static_cast<float>(bounds.getHeight())
                                                * std::sqrt(value));
        auto fill = bounds.withTop(bounds.getBottom() - fillHeight);
        juce::ColourGradient glow(Colours::amber, 0.0f, static_cast<float>(bounds.getBottom()),
                                  Colours::cream, 0.0f, static_cast<float>(bounds.getY()), false);
        graphics.setGradientFill(glow);
        graphics.fillRoundedRectangle(fill.toFloat(), 2.0f);
        graphics.setColour(Colours::brass.withAlpha(0.7f));
        graphics.drawRoundedRectangle(bounds.toFloat(), 2.0f, 1.0f);
    };

    drawMeter(left, inputLevel);
    drawMeter(right, outputLevel);
    graphics.setColour(Colours::cream.withAlpha(0.75f));
    graphics.setFont(juce::FontOptions(9.0f));
    graphics.drawText("IN", labels.removeFromLeft(labels.getWidth() / 2),
                      juce::Justification::centred);
    graphics.drawText("OUT", labels, juce::Justification::centred);
}

BassAmpEditor::BassAmpEditor(BassAmpProcessor& owner)
    : AudioProcessorEditor(owner), pluginProcessor(owner)
{
    setLookAndFeel(&vintageLook);
    setSize(1040, 600);
    setResizable(true, true);
    setResizeLimits(820, 500, 1440, 900);

    titleLabel.setText("BASS AMP", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(30.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, Colours::cream);
    subtitleLabel.setText("PROTOTYPE  /  FIVE VOICINGS", juce::dontSendNotification);
    subtitleLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    subtitleLabel.setColour(juce::Label::textColourId, Colours::amber.withAlpha(0.9f));
    addAndMakeVisible(titleLabel);
    addAndMakeVisible(subtitleLabel);

    const auto configureComboLabel = [this](juce::Label& label, const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        label.setColour(juce::Label::textColourId, Colours::cream.withAlpha(0.72f));
        addAndMakeVisible(label);
    };

    configureComboLabel(presetLabel, "STYLE PRESET");
    configureComboLabel(profileLabel, "AMP PROFILE");
    configureComboLabel(qualityLabel, "QUALITY");
    configureComboLabel(cabinetLabel, "CABINET");

    for (const auto& preset : factoryPresets)
        presetCombo.addItem(preset.name, presetCombo.getNumItems() + 1);
    profileCombo.addItemList(profileNames, 1);
    qualityCombo.addItemList(qualityNames, 1);
    cabinetCombo.addItemList(cabinetNames, 1);
    for (auto* combo : { &presetCombo, &profileCombo, &qualityCombo, &cabinetCombo })
        addAndMakeVisible(*combo);

    presetCombo.setSelectedItemIndex(pluginProcessor.getCurrentProgram(), juce::dontSendNotification);
    presetCombo.onChange = [this]
    {
        if (presetCombo.getSelectedItemIndex() >= 0)
            pluginProcessor.setCurrentProgram(presetCombo.getSelectedItemIndex());
    };

    configureSlider(inputSlider, inputLabel, "INPUT", "Input trim before the amplifier", ParamIDs::input);
    configureSlider(driveSlider, driveLabel, "DRIVE", "Profile-specific preamp and power saturation", ParamIDs::drive);
    configureSlider(compressionSlider, compressionLabel, "COMP", "Musical preamp compression", ParamIDs::compression);
    configureSlider(blendSlider, blendLabel, "BLEND", "Equal-power clean and amplified blend", ParamIDs::blend);
    configureSlider(outputSlider, outputLabel, "OUTPUT", "Final output trim", ParamIDs::output);
    configureSlider(bassSlider, bassLabel, "BASS", "80 Hz low shelf", ParamIDs::bass);
    configureSlider(lowMidSlider, lowMidLabel, "LOW MID", "250 Hz bell", ParamIDs::lowMid);
    configureSlider(highMidSlider, highMidLabel, "HIGH MID", "1.2 kHz bell", ParamIDs::highMid);
    configureSlider(trebleSlider, trebleLabel, "TREBLE", "4 kHz high shelf", ParamIDs::treble);

    profileAttachment = std::make_unique<ComboAttachment>(pluginProcessor.parameters, ParamIDs::profile, profileCombo);
    qualityAttachment = std::make_unique<ComboAttachment>(pluginProcessor.parameters, ParamIDs::quality, qualityCombo);
    cabinetAttachment = std::make_unique<ComboAttachment>(pluginProcessor.parameters, ParamIDs::cabinet, cabinetCombo);
    bypassAttachment = std::make_unique<ButtonAttachment>(pluginProcessor.parameters, ParamIDs::bypass, bypassButton);
    addAndMakeVisible(bypassButton);
    addAndMakeVisible(meter);
    startTimerHz(30);
}

BassAmpEditor::~BassAmpEditor()
{
    setLookAndFeel(nullptr);
}

void BassAmpEditor::configureSlider(juce::Slider& slider, juce::Label& label,
                                    const juce::String& name, const juce::String& tooltip,
                                    const char* parameterId)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 20);
    slider.setDoubleClickReturnValue(true, pluginProcessor.parameters.getParameterRange(parameterId)
                                                   .convertFrom0to1(pluginProcessor.parameters
                                                       .getParameter(parameterId)->getDefaultValue()));
    slider.setTooltip(tooltip);
    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, Colours::cream.withAlpha(0.88f));
    addAndMakeVisible(slider);
    addAndMakeVisible(label);
    sliderAttachments.push_back(std::make_unique<SliderAttachment>(pluginProcessor.parameters,
                                                                    parameterId, slider));
}

void BassAmpEditor::paint(juce::Graphics& graphics)
{
    juce::ColourGradient background(juce::Colour::fromRGB(48, 32, 24), 0.0f, 0.0f,
                                    Colours::charcoal, 0.0f, static_cast<float>(getHeight()), false);
    graphics.setGradientFill(background);
    graphics.fillAll();

    graphics.setColour(juce::Colour::fromRGB(98, 62, 39).withAlpha(0.22f));
    for (int y = 4; y < getHeight(); y += 9)
    {
        const auto wobble = static_cast<int>(3.0 * std::sin(static_cast<double>(y) * 0.18));
        graphics.drawLine(0.0f, static_cast<float>(y), static_cast<float>(getWidth()),
                          static_cast<float>(y + wobble), 1.0f);
    }

    auto header = juce::Rectangle<int>(18, 15, getWidth() - 36, 78);
    graphics.setColour(Colours::nearBlack.withAlpha(0.78f));
    graphics.fillRoundedRectangle(header.toFloat(), 8.0f);
    graphics.setColour(Colours::brass.withAlpha(0.65f));
    graphics.drawRoundedRectangle(header.toFloat(), 8.0f, 1.2f);

    auto content = juce::Rectangle<int>(18, 108, getWidth() - 36, getHeight() - 126);
    const auto leftWidth = juce::roundToInt(static_cast<float>(content.getWidth()) * 0.59f);
    auto ampPanel = content.removeFromLeft(leftWidth).reduced(0, 0);
    content.removeFromLeft(12);
    auto eqPanel = content;

    for (const auto panelBounds : { ampPanel, eqPanel })
    {
        graphics.setColour(Colours::panel.withAlpha(0.94f));
        graphics.fillRoundedRectangle(panelBounds.toFloat(), 9.0f);
        graphics.setColour(Colours::brass.withAlpha(0.48f));
        graphics.drawRoundedRectangle(panelBounds.toFloat(), 9.0f, 1.0f);
    }

    graphics.setColour(Colours::oxblood.withAlpha(0.62f));
    auto grille = ampPanel.reduced(14).removeFromBottom(69).toFloat();
    graphics.fillRoundedRectangle(grille, 5.0f);
    graphics.setColour(Colours::nearBlack.withAlpha(0.42f));
    for (float x = grille.getX() + 3.0f; x < grille.getRight(); x += 7.0f)
        graphics.drawVerticalLine(static_cast<int>(x), grille.getY() + 2.0f, grille.getBottom() - 2.0f);

    graphics.setColour(Colours::cream.withAlpha(0.7f));
    graphics.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    graphics.drawText("PREAMP  /  POWER  /  MIX", ampPanel.reduced(14).removeFromTop(24),
                      juce::Justification::centredLeft);
    graphics.drawText("ACTIVE FOUR-BAND EQ", eqPanel.reduced(14).removeFromTop(24),
                      juce::Justification::centredLeft);
}

void BassAmpEditor::resized()
{
    auto header = juce::Rectangle<int>(30, 22, getWidth() - 60, 64);
    auto titleArea = header.removeFromLeft(235);
    titleLabel.setBounds(titleArea.removeFromTop(39));
    subtitleLabel.setBounds(titleArea);

    auto meterArea = header.removeFromRight(62);
    meter.setBounds(meterArea.expanded(0, 4));
    header.removeFromRight(8);
    bypassButton.setBounds(header.removeFromRight(82).reduced(2, 15));
    header.removeFromRight(8);

    const auto placeHeaderCombo = [](juce::Rectangle<int> area, juce::Label& label, juce::ComboBox& combo)
    {
        label.setBounds(area.removeFromTop(18));
        combo.setBounds(area.removeFromTop(34));
    };

    const auto qualityWidth = std::max(105, header.getWidth() / 5);
    auto qualityArea = header.removeFromRight(qualityWidth);
    header.removeFromRight(8);
    auto profileArea = header.removeFromRight(std::max(145, header.getWidth() / 3));
    header.removeFromRight(8);
    auto presetArea = header;
    placeHeaderCombo(presetArea, presetLabel, presetCombo);
    placeHeaderCombo(profileArea, profileLabel, profileCombo);
    placeHeaderCombo(qualityArea, qualityLabel, qualityCombo);

    auto content = juce::Rectangle<int>(18, 108, getWidth() - 36, getHeight() - 126);
    const auto leftWidth = juce::roundToInt(static_cast<float>(content.getWidth()) * 0.59f);
    auto ampPanel = content.removeFromLeft(leftWidth).reduced(12);
    content.removeFromLeft(12);
    auto eqPanel = content.reduced(12);
    ampPanel.removeFromTop(30);
    eqPanel.removeFromTop(30);

    auto ampKnobs = ampPanel.removeFromTop(std::max(180, ampPanel.getHeight() - 84));
    const auto ampKnobWidth = ampKnobs.getWidth() / 5;
    layoutKnob(ampKnobs.removeFromLeft(ampKnobWidth), inputSlider, inputLabel);
    layoutKnob(ampKnobs.removeFromLeft(ampKnobWidth), driveSlider, driveLabel);
    layoutKnob(ampKnobs.removeFromLeft(ampKnobWidth), compressionSlider, compressionLabel);
    layoutKnob(ampKnobs.removeFromLeft(ampKnobWidth), blendSlider, blendLabel);
    layoutKnob(ampKnobs, outputSlider, outputLabel);

    auto cabinetArea = ampPanel.removeFromBottom(52).reduced(16, 0);
    cabinetLabel.setBounds(cabinetArea.removeFromLeft(76));
    cabinetCombo.setBounds(cabinetArea.reduced(0, 8));

    const auto eqRowHeight = eqPanel.getHeight() / 2;
    auto eqTop = eqPanel.removeFromTop(eqRowHeight);
    auto eqBottom = eqPanel;
    const auto eqWidth = eqTop.getWidth() / 2;
    layoutKnob(eqTop.removeFromLeft(eqWidth), bassSlider, bassLabel);
    layoutKnob(eqTop, lowMidSlider, lowMidLabel);
    layoutKnob(eqBottom.removeFromLeft(eqWidth), highMidSlider, highMidLabel);
    layoutKnob(eqBottom, trebleSlider, trebleLabel);
}

void BassAmpEditor::layoutKnob(juce::Rectangle<int> area, juce::Slider& slider, juce::Label& label)
{
    area.reduce(3, 0);
    label.setBounds(area.removeFromTop(21));
    slider.setBounds(area);
}

void BassAmpEditor::timerCallback()
{
    meter.setLevels(pluginProcessor.getInputLevel(), pluginProcessor.getOutputLevel());
}
}

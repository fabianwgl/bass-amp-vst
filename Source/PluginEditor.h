#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <array>
#include <memory>
#include "PluginProcessor.h"

namespace bassamp
{
class VintageLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    VintageLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosition, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonWidth, int buttonHeight,
                      juce::ComboBox&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted,
                          bool down) override;
};

class LevelMeter final : public juce::Component
{
public:
    void setLevels(float input, float output);
    void paint(juce::Graphics&) override;

private:
    float inputLevel = 0.0f;
    float outputLevel = 0.0f;
};

class BassAmpEditor final : public juce::AudioProcessorEditor,
                            private juce::Timer
{
public:
    explicit BassAmpEditor(BassAmpProcessor&);
    ~BassAmpEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void configureSlider(juce::Slider&, juce::Label&, const juce::String& name,
                         const juce::String& tooltip, const char* parameterId);
    void layoutKnob(juce::Rectangle<int> area, juce::Slider&, juce::Label&);

    BassAmpProcessor& pluginProcessor;
    VintageLookAndFeel vintageLook;
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label presetLabel;
    juce::Label profileLabel;
    juce::Label qualityLabel;
    juce::Label cabinetLabel;
    juce::ComboBox presetCombo;
    juce::ComboBox profileCombo;
    juce::ComboBox qualityCombo;
    juce::ComboBox cabinetCombo;
    juce::ToggleButton bypassButton { "BYPASS" };
    LevelMeter meter;

    juce::Slider inputSlider, driveSlider, compressionSlider, blendSlider, outputSlider;
    juce::Slider bassSlider, lowMidSlider, highMidSlider, trebleSlider;
    juce::Label inputLabel, driveLabel, compressionLabel, blendLabel, outputLabel;
    juce::Label bassLabel, lowMidLabel, highMidLabel, trebleLabel;

    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::unique_ptr<ComboAttachment> profileAttachment;
    std::unique_ptr<ComboAttachment> qualityAttachment;
    std::unique_ptr<ComboAttachment> cabinetAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassAmpEditor)
};
}

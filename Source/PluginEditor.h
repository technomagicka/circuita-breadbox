#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class IndustrialLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                         juce::Slider& slider) override;
};

class SaturationMeter : public juce::Component, public juce::Timer
{
public:
    SaturationMeter(NinetyNineDistortionAudioProcessor& processor);
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    
private:
    NinetyNineDistortionAudioProcessor& audioProcessor;
    float currentLevel = 0.0f;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SaturationMeter)
};

class NinetyNineDistortionAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    NinetyNineDistortionAudioProcessorEditor(NinetyNineDistortionAudioProcessor&);
    ~NinetyNineDistortionAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    NinetyNineDistortionAudioProcessor& audioProcessor;

    IndustrialLookAndFeel industrialLookAndFeel;

    juce::Slider driveSlider;
    juce::Slider filterSlider;
    juce::Slider mixSlider;
    juce::Slider outputSlider;
    juce::ToggleButton autoGainButton;
    
    juce::Label driveLabel;
    juce::Label filterLabel;
    juce::Label mixLabel;
    juce::Label outputLabel;
    juce::Label autoGainLabel;
    
    SaturationMeter saturationMeter;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NinetyNineDistortionAudioProcessorEditor)
};
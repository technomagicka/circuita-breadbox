#pragma once

#include "BreadboxProcessorSimple.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace Breadbox {

//==============================================================================
class BreadboxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BreadboxLookAndFeel(juce::Image knobImg) : knobImage(knobImg) {}
    
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                         float sliderPosProportional, float rotaryStartAngle,
                         float rotaryEndAngle, juce::Slider& slider) override;
                         
private:
    juce::Image knobImage;
};

//==============================================================================
class BreadboxAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    BreadboxAudioProcessorEditor(BreadboxAudioProcessor& p);
    ~BreadboxAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    BreadboxAudioProcessor& audioProcessor;
    
    juce::Label versionLabel;
    
    // Control knobs
    juce::Slider driveSlider;
    juce::Slider toneSlider; 
    juce::Slider outputSlider;
    
    // Component selection dropdowns
    juce::ComboBox opAmpCombo;
    juce::ComboBox diode1Combo;
    juce::ComboBox diode2Combo;
    juce::ComboBox powerSupplyCombo;
    
    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    
    // Background image
    juce::Image backgroundImage;
    
    // Knob image
    juce::Image knobImage;
    
    // Custom look and feel
    std::unique_ptr<BreadboxLookAndFeel> customLookAndFeel;

    void setupComponentLists();
    void updateComponentSelection();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BreadboxAudioProcessorEditor)
};

} // namespace Breadbox
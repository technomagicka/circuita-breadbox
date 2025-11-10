#include "PluginProcessor.h"
#include "PluginEditor.h"

void IndustrialLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto radius = static_cast<float>(juce::jmin(width / 2, height / 2)) - 4.0f;
    auto centreX = static_cast<float>(x + width) * 0.5f;
    auto centreY = static_cast<float>(y + height) * 0.5f;
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillEllipse(rx, ry, rw, rw);
    
    g.setColour(juce::Colour(0xff333333));
    g.drawEllipse(rx, ry, rw, rw, 2.0f);
    
    g.setColour(juce::Colour(0xff666666));
    g.drawEllipse(rx + 2, ry + 2, rw - 4, rw - 4, 1.0f);
    
    juce::Path p;
    auto pointerLength = radius * 0.6f;
    auto pointerThickness = 3.0f;
    p.addRectangle(-pointerThickness * 0.5f, -radius, pointerThickness, pointerLength);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
    
    g.setColour(juce::Colour(0xffcccccc));
    g.fillPath(p);
}

SaturationMeter::SaturationMeter(NinetyNineDistortionAudioProcessor& processor)
    : audioProcessor(processor)
{
    startTimerHz(30);
}

void SaturationMeter::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1a1a));
    
    auto bounds = getLocalBounds().reduced(2);
    
    g.setColour(juce::Colour(0xff333333));
    g.drawRect(bounds, 1);
    
    if (currentLevel > 0.0f)
    {
        auto meterWidth = bounds.getWidth() * juce::jlimit(0.0f, 1.0f, currentLevel);
        auto meterBounds = bounds.withWidth(static_cast<int>(meterWidth));
        
        juce::ColourGradient gradient(
            juce::Colour(0xff00ff00), 0.0f, 0.0f,
            juce::Colour(0xffff0000), static_cast<float>(bounds.getWidth()), 0.0f,
            false);
        
        g.setGradientFill(gradient);
        g.fillRect(meterBounds);
    }
}

void SaturationMeter::resized()
{
}

void SaturationMeter::timerCallback()
{
    float newLevel = audioProcessor.getCurrentSaturationLevel();
    currentLevel = currentLevel * 0.8f + newLevel * 0.2f;
    repaint();
}

NinetyNineDistortionAudioProcessorEditor::NinetyNineDistortionAudioProcessorEditor(NinetyNineDistortionAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), saturationMeter(p)
{
    setSize(800, 220);
    
    driveSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    driveSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    driveSlider.setLookAndFeel(&industrialLookAndFeel);
    addAndMakeVisible(driveSlider);
    
    filterSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    filterSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    filterSlider.setLookAndFeel(&industrialLookAndFeel);
    addAndMakeVisible(filterSlider);
    
    mixSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    mixSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    mixSlider.setLookAndFeel(&industrialLookAndFeel);
    addAndMakeVisible(mixSlider);
    
    outputSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    outputSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    outputSlider.setLookAndFeel(&industrialLookAndFeel);
    addAndMakeVisible(outputSlider);
    
    // Auto-gain button removed - was causing noise
    // autoGainButton.setButtonText("AUTO-GAIN");
    // addAndMakeVisible(autoGainButton);
    
    driveLabel.setText("DRIVE", juce::dontSendNotification);
    driveLabel.setJustificationType(juce::Justification::centred);
    driveLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    driveLabel.setFont(juce::Font("Microgramma", 12.0f, juce::Font::bold));
    addAndMakeVisible(driveLabel);
    
    filterLabel.setText("FILTER", juce::dontSendNotification);
    filterLabel.setJustificationType(juce::Justification::centred);
    filterLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    filterLabel.setFont(juce::Font("Microgramma", 12.0f, juce::Font::bold));
    addAndMakeVisible(filterLabel);
    
    mixLabel.setText("MIX", juce::dontSendNotification);
    mixLabel.setJustificationType(juce::Justification::centred);
    mixLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    mixLabel.setFont(juce::Font("Microgramma", 12.0f, juce::Font::bold));
    addAndMakeVisible(mixLabel);
    
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    outputLabel.setJustificationType(juce::Justification::centred);
    outputLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    outputLabel.setFont(juce::Font("Microgramma", 12.0f, juce::Font::bold));
    addAndMakeVisible(outputLabel);
    
    // Auto-gain label removed
    // autoGainLabel.setText("AUTO-GAIN", juce::dontSendNotification);
    // autoGainLabel.setJustificationType(juce::Justification::centred);
    // autoGainLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    // addAndMakeVisible(autoGainLabel);
    
    addAndMakeVisible(saturationMeter);
    
    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "drive", driveSlider);
    filterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "filter", filterSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "mix", mixSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "output", outputSlider);
    // Auto-gain attachment removed
    // autoGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
    //     audioProcessor.getValueTreeState(), "autoGain", autoGainButton);
}

NinetyNineDistortionAudioProcessorEditor::~NinetyNineDistortionAudioProcessorEditor()
{
    driveSlider.setLookAndFeel(nullptr);
    filterSlider.setLookAndFeel(nullptr);
    mixSlider.setLookAndFeel(nullptr);
    outputSlider.setLookAndFeel(nullptr);
}

void NinetyNineDistortionAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff2a2a2a));
    
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font("Microgramma", 24.0f, juce::Font::bold));
    g.drawFittedText("BREADBOX", 10, 10, getWidth() - 20, 30, juce::Justification::centred, 1);
    
    g.setFont(juce::Font("Microgramma", 12.0f, juce::Font::plain));
    g.setColour(juce::Colours::lightgrey);
    g.drawFittedText("Virtual Electronics Workbench", 10, 35, getWidth() - 20, 15, juce::Justification::centred, 1);
}

void NinetyNineDistortionAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    
    saturationMeter.setBounds(10, 45, bounds.getWidth() - 20, 20);
    
    auto controlsArea = bounds.withTop(80).reduced(20, 10);
    auto knobWidth = controlsArea.getWidth() / 4; // Changed back to 4 knobs
    auto knobSize = 80;
    auto labelHeight = 20;
    auto knobY = controlsArea.getY() + 10;
    auto labelY = knobY + knobSize + 5;
    
    auto driveX = controlsArea.getX() + (knobWidth - knobSize) / 2;
    driveSlider.setBounds(driveX, knobY, knobSize, knobSize);
    driveLabel.setBounds(controlsArea.getX(), labelY, knobWidth, labelHeight);
    
    auto filterX = controlsArea.getX() + knobWidth + (knobWidth - knobSize) / 2;
    filterSlider.setBounds(filterX, knobY, knobSize, knobSize);
    filterLabel.setBounds(controlsArea.getX() + knobWidth, labelY, knobWidth, labelHeight);
    
    auto mixX = controlsArea.getX() + knobWidth * 2 + (knobWidth - knobSize) / 2;
    mixSlider.setBounds(mixX, knobY, knobSize, knobSize);
    mixLabel.setBounds(controlsArea.getX() + knobWidth * 2, labelY, knobWidth, labelHeight);
    
    auto outputX = controlsArea.getX() + knobWidth * 3 + (knobWidth - knobSize) / 2;
    outputSlider.setBounds(outputX, knobY, knobSize, knobSize);
    outputLabel.setBounds(controlsArea.getX() + knobWidth * 3, labelY, knobWidth, labelHeight);
    
    // Auto-gain button/label positioning removed
    // autoGainButton.setBounds(controlsArea.getCentreX() - 50, labelY + 30, 100, 30);
    // autoGainLabel.setBounds(controlsArea.getCentreX() - 50, labelY + 65, 100, 20);
}
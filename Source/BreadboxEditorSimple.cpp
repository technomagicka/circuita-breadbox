#include "BreadboxEditorSimple.h"
#include "BinaryData.h"

namespace Breadbox {

void BreadboxLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPosProportional, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    if (knobImage.isValid())
    {
        // Draw the knob image without rotation (stationary)
        g.drawImage(knobImage, x, y, width, height, 0, 0, knobImage.getWidth(), knobImage.getHeight());
        
        // Calculate angle for the rotating white dot
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        
        // Calculate center point
        const float centerX = x + width * 0.5f;
        const float centerY = y + height * 0.5f;
        
        // Calculate dot position (radius is about 35% of knob size from center)
        const float radius = width * 0.35f;
        const float dotX = centerX + radius * std::cos(angle - juce::MathConstants<float>::halfPi);
        const float dotY = centerY + radius * std::sin(angle - juce::MathConstants<float>::halfPi);
        
        // Draw white dot
        g.setColour(juce::Colours::white);
        const float dotSize = width * 0.08f; // Dot size as percentage of knob size
        g.fillEllipse(dotX - dotSize * 0.5f, dotY - dotSize * 0.5f, dotSize, dotSize);
    }
    else
    {
        // Fallback to default if image fails to load
        juce::LookAndFeel_V4::drawRotarySlider(g, x, y, width, height, sliderPosProportional, 
                                               rotaryStartAngle, rotaryEndAngle, slider);
    }
}

}

namespace Breadbox {

//==============================================================================
BreadboxAudioProcessorEditor::BreadboxAudioProcessorEditor(BreadboxAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(versionLabel);
    versionLabel.setText("v0.4", juce::dontSendNotification);
    versionLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    versionLabel.setJustificationType(juce::Justification::bottomRight);
    versionLabel.setColour(juce::Label::textColourId, juce::Colours::darkgrey);
    
    // Control knobs (no text labels)
    addAndMakeVisible(driveSlider);
    driveSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    driveSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    driveSlider.setRange(0.0, 1.0, 0.01);
    
    addAndMakeVisible(toneSlider);
    toneSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    toneSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    toneSlider.setRange(0.0, 1.0, 0.01);
    
    addAndMakeVisible(outputSlider);
    outputSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    outputSlider.setRange(0.0, 1.0, 0.01);
    
    
    // Component selection dropdowns
    addAndMakeVisible(opAmpCombo);
    addAndMakeVisible(diode1Combo);
    addAndMakeVisible(diode2Combo);
    addAndMakeVisible(powerSupplyCombo);
    
    
    // Setup component lists and callbacks
    setupComponentLists();
    
    // Parameter attachments
    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "drive", driveSlider);
    toneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "tone", toneSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "output", outputSlider);
    
    // Load background image
    backgroundImage = juce::ImageCache::getFromMemory(BinaryData::breadbox_bg3_png, BinaryData::breadbox_bg3_pngSize);
    
    // Load knob image
    knobImage = juce::ImageCache::getFromMemory(BinaryData::breadbox_knob1_png, BinaryData::breadbox_knob1_pngSize);
    
    // Create custom look and feel with knob image
    customLookAndFeel = std::make_unique<BreadboxLookAndFeel>(knobImage);
    
    // Apply custom look and feel to sliders
    driveSlider.setLookAndFeel(customLookAndFeel.get());
    toneSlider.setLookAndFeel(customLookAndFeel.get());
    outputSlider.setLookAndFeel(customLookAndFeel.get());
        
    setSize(800, 434);
}

void BreadboxAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Draw background image
    if (backgroundImage.isValid())
    {
        g.drawImage(backgroundImage, getLocalBounds().toFloat());
    }
    else
    {
        // Fallback if image fails to load
        g.fillAll(juce::Colour(0xFF2D2D2D));
        g.setColour(juce::Colour(0xFFFF6B35));
        g.drawRect(getLocalBounds(), 2);
    }
}

void BreadboxAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    
    // Version label in bottom right corner
    versionLabel.setBounds(bounds.removeFromBottom(20).removeFromRight(60));
    
    // Position knobs using Drive knob as reference
    auto knobSize = 90; // Scaled from 198px in full-size image
    auto knobY = 288; // Y position from your coordinates
    
    // Drive knob - keep at the perfect position
    auto driveX = 164; // Your perfect positioning
    driveSlider.setBounds(driveX - knobSize/2, knobY - knobSize/2, knobSize, knobSize);
    
    // Calculate equal spacing - Tone in center, Output on right with equal distances
    auto windowWidth = getWidth(); // 800px
    auto windowCenter = windowWidth / 2; // 400px
    
    // Distance from Drive to center
    auto driveToCenter = windowCenter - driveX; // 400 - 164 = 236px
    
    // Tone knob - at window center
    auto toneX = windowCenter; // 400px
    toneSlider.setBounds(toneX - knobSize/2, knobY - knobSize/2, knobSize, knobSize);
    
    // Output knob - same distance from center as Drive (but on right side)
    auto outputX = windowCenter + driveToCenter; // 400 + 236 = 636px
    outputSlider.setBounds(outputX - knobSize/2, knobY - knobSize/2, knobSize, knobSize);
    
    // Component selection section - positioned at specific coordinates (no labels)
    // Original coordinates: 160 from top, 320 from left, max width 1440 from left
    // Scaled: 73 from top, 146 from left, 658 max width
    auto dropdownY = 93; // Scaled from 160px, lowered by 45px scaled (20px)
    auto dropdownStartX = 146; // Scaled from 320px
    auto dropdownMaxX = 658; // Scaled from 1440px
    auto availableWidth = dropdownMaxX - dropdownStartX; // 512px
    auto comboWidth = availableWidth / 4; // 128px each
    auto comboHeight = 25;
    
    // Power supply selection - first position
    powerSupplyCombo.setBounds(dropdownStartX, dropdownY, comboWidth - 5, comboHeight);
    
    // Op-amp selection - second position
    auto opAmpX = dropdownStartX + comboWidth;
    opAmpCombo.setBounds(opAmpX, dropdownY, comboWidth - 5, comboHeight);
    
    // Diode 1 selection - third position
    auto diode1X = dropdownStartX + (comboWidth * 2);
    diode1Combo.setBounds(diode1X, dropdownY, comboWidth - 5, comboHeight);
    
    // Diode 2 selection - fourth position
    auto diode2X = dropdownStartX + (comboWidth * 3);
    diode2Combo.setBounds(diode2X, dropdownY, comboWidth - 5, comboHeight);
}

void BreadboxAudioProcessorEditor::setupComponentLists()
{
    auto& componentLibrary = audioProcessor.getEngine().getComponentLibrary();
    
    // Populate op-amp list
    opAmpCombo.clear();
    auto opAmpNames = componentLibrary.getOpAmpNames();
    for (int i = 0; i < static_cast<int>(opAmpNames.size()); ++i)
    {
        opAmpCombo.addItem(opAmpNames[static_cast<size_t>(i)], i + 1);
    }
    opAmpCombo.setSelectedId(1); // Default to first item
    
    // Populate diode lists
    diode1Combo.clear();
    diode2Combo.clear();
    auto diodeNames = componentLibrary.getDiodeNames();
    for (int i = 0; i < static_cast<int>(diodeNames.size()); ++i)
    {
        auto& name = diodeNames[static_cast<size_t>(i)];
        diode1Combo.addItem(name, i + 1);
        diode2Combo.addItem(name, i + 1);
    }
    diode1Combo.setSelectedId(1);
    diode2Combo.setSelectedId(1);
    
    // Populate power supply list
    powerSupplyCombo.clear();
    auto powerNames = componentLibrary.getPowerSupplyNames();
    for (int i = 0; i < static_cast<int>(powerNames.size()); ++i)
    {
        powerSupplyCombo.addItem(powerNames[static_cast<size_t>(i)], i + 1);
    }
    powerSupplyCombo.setSelectedId(1);
    
    // Setup callbacks for component changes
    opAmpCombo.onChange = [this]() { updateComponentSelection(); };
    diode1Combo.onChange = [this]() { updateComponentSelection(); };
    diode2Combo.onChange = [this]() { updateComponentSelection(); };
    powerSupplyCombo.onChange = [this]() { updateComponentSelection(); };
}

void BreadboxAudioProcessorEditor::updateComponentSelection()
{
    auto& engine = audioProcessor.getEngine();
    auto& componentLibrary = engine.getComponentLibrary();
    
    // Update op-amp
    if (opAmpCombo.getSelectedId() > 0)
    {
        auto opAmpNames = componentLibrary.getOpAmpNames();
        auto selectedIndex = opAmpCombo.getSelectedId() - 1;
        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(opAmpNames.size()))
        {
            engine.setOpAmp(opAmpNames[static_cast<size_t>(selectedIndex)]);
        }
    }
    
    // Update diode 1
    if (diode1Combo.getSelectedId() > 0)
    {
        auto diodeNames = componentLibrary.getDiodeNames();
        auto selectedIndex = diode1Combo.getSelectedId() - 1;
        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(diodeNames.size()))
        {
            engine.setClippingDiode1(diodeNames[static_cast<size_t>(selectedIndex)]);
        }
    }
    
    // Update diode 2
    if (diode2Combo.getSelectedId() > 0)
    {
        auto diodeNames = componentLibrary.getDiodeNames();
        auto selectedIndex = diode2Combo.getSelectedId() - 1;
        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(diodeNames.size()))
        {
            engine.setClippingDiode2(diodeNames[static_cast<size_t>(selectedIndex)]);
        }
    }
    
    // Update power supply
    if (powerSupplyCombo.getSelectedId() > 0)
    {
        auto powerNames = componentLibrary.getPowerSupplyNames();
        auto selectedIndex = powerSupplyCombo.getSelectedId() - 1;
        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(powerNames.size()))
        {
            engine.setPowerSupply(powerNames[static_cast<size_t>(selectedIndex)]);
        }
    }
}

} // namespace Breadbox
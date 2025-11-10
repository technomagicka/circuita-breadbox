#include "BreadboxEditor.h"
#include "BreadboxProcessor.h"
#include <iomanip>
#include <sstream>

namespace Breadbox {

// ============================================================================
// BREADBOX LOOK AND FEEL
// ============================================================================

BreadboxLookAndFeel::BreadboxLookAndFeel()
{
    // Set color scheme
    setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xFF1E1E1E));
    setColour(juce::ComboBox::backgroundColourId, breadboxGray);
    setColour(juce::ComboBox::textColourId, juce::Colours::white);
    setColour(juce::ComboBox::outlineColourId, breadboxOrange);
    setColour(juce::Slider::backgroundColourId, breadboxGray);
    setColour(juce::Slider::thumbColourId, breadboxOrange);
    setColour(juce::Slider::trackColourId, breadboxBlue);
    setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF2A2A2A));
    setColour(juce::TextEditor::textColourId, juce::Colours::white);
    setColour(juce::TextEditor::outlineColourId, breadboxBlue);
}

void BreadboxLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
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

    // Draw body
    g.setColour(breadboxGray);
    g.fillEllipse(rx, ry, rw, rw);
    
    // Draw outline
    g.setColour(breadboxOrange);
    g.drawEllipse(rx, ry, rw, rw, 2.0f);
    
    // Draw inner circle
    g.setColour(juce::Colour(0xFF3A3A3A));
    g.fillEllipse(rx + 4, ry + 4, rw - 8, rw - 8);
    
    // Draw pointer
    juce::Path p;
    auto pointerLength = radius * 0.7f;
    auto pointerThickness = 3.0f;
    p.addRectangle(-pointerThickness * 0.5f, -radius + 8, pointerThickness, pointerLength);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
    
    g.setColour(breadboxOrange);
    g.fillPath(p);
    
    // Draw center dot
    g.setColour(breadboxOrange);
    g.fillEllipse(centreX - 3, centreY - 3, 6, 6);
}

void BreadboxLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int buttonX, int buttonY, int buttonWidth, int buttonHeight,
                                      juce::ComboBox& box)
{
    auto cornerSize = box.findColour(juce::ComboBox::outlineColourId).isOpaque() ? 3.0f : 0.0f;
    juce::Rectangle<int> boxBounds(0, 0, width, height);

    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(boxBounds.toFloat(), cornerSize);

    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(boxBounds.toFloat().reduced(0.5f, 0.5f), cornerSize, 1.0f);

    juce::Rectangle<int> arrowZone(width - 30, 0, 20, height);
    juce::Path path;
    path.startNewSubPath(static_cast<float>(arrowZone.getX() + 3), static_cast<float>(arrowZone.getCentreY() - 3));
    path.lineTo(static_cast<float>(arrowZone.getCentreX()), static_cast<float>(arrowZone.getCentreY() + 3));
    path.lineTo(static_cast<float>(arrowZone.getRight() - 3), static_cast<float>(arrowZone.getCentreY() - 3));

    g.setColour(box.findColour(juce::ComboBox::arrowColourId).withAlpha(box.isEnabled() ? 0.9f : 0.2f));
    g.strokePath(path, juce::PathStrokeType(2.0f));
}

void BreadboxLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(juce::Colour(0xFF2A2A2A));
    g.setColour(breadboxOrange);
    g.drawRect(0, 0, width, height, 1);
}

void BreadboxLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                           bool isSeparator, bool isActive, bool isHighlighted,
                                           bool isTicked, bool hasSubMenu, const juce::String& text,
                                           const juce::String& shortcutKeyText,
                                           const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        auto r = area.reduced(5, 0);
        r.removeFromTop(juce::roundToInt((static_cast<float>(r.getHeight()) * 0.5f) - 0.5f));

        g.setColour(juce::Colour(0xFF4A4A4A));
        g.fillRect(r.removeFromTop(1));
    }
    else
    {
        if (isHighlighted && isActive)
        {
            g.setColour(breadboxOrange.withAlpha(0.2f));
            g.fillRect(area);
        }

        auto r = area.reduced(1);

        auto textColor = textColour != nullptr ? *textColour : 
                        (isActive ? juce::Colours::white : juce::Colours::grey);

        r.removeFromRight(3);
        g.setColour(textColor);
        g.setFont(14.0f);
        g.drawFittedText(text, r, juce::Justification::centredLeft, 1);

        if (shortcutKeyText.isNotEmpty())
        {
            g.setFont(12.0f);
            g.setColour(juce::Colours::grey);
            g.drawText(shortcutKeyText, r, juce::Justification::centredRight, false);
        }
    }
}

// ============================================================================
// COMPONENT SELECTOR
// ============================================================================

ComponentSelector::ComponentSelector(const juce::String& compType, const juce::String& titleText)
    : componentType(compType), title(titleText)
{
    // Setup title label
    titleLabel.setText(title, juce::dontSendNotification);
    titleLabel.setFont(juce::Font("Microgramma", 14.0f, juce::Font::bold));
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xFFFF6B35));
    addAndMakeVisible(titleLabel);
    
    // Setup selector combo box
    selector.setTextWhenNoChoicesAvailable("No " + componentType + " available");
    selector.setTextWhenNothingSelected("Select " + componentType + "...");
    addAndMakeVisible(selector);
    
    // Setup description box
    descriptionBox.setMultiLine(true);
    descriptionBox.setReadOnly(true);
    descriptionBox.setFont(juce::Font("Consolas", 11.0f, juce::Font::plain));
    descriptionBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF1A1A1A));
    descriptionBox.setColour(juce::TextEditor::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(descriptionBox);
    
    // Setup selection callback
    selector.onChange = [this]() {
        updateDescription();
        if (onSelectionChanged) {
            onSelectionChanged(selector.getText());
        }
    };
}

void ComponentSelector::resized()
{
    auto area = getLocalBounds();
    
    titleLabel.setBounds(area.removeFromTop(25));
    area.removeFromTop(5);
    
    selector.setBounds(area.removeFromTop(25));
    area.removeFromTop(5);
    
    descriptionBox.setBounds(area);
}

void ComponentSelector::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF2D2D2D));
    g.setColour(juce::Colour(0xFF4A4A4A));
    g.drawRect(getLocalBounds(), 1);
}

void ComponentSelector::setOpAmps(const std::vector<std::string>& names, const ComponentLibrary& library)
{
    selector.clear();
    componentInfo.clear();
    
    for (const auto& name : names) {
        const auto* opamp = library.getOpAmp(name);
        if (opamp) {
            selector.addItem(juce::String(name), selector.getNumItems() + 1);
            
            ComponentInfo info;
            info.name = name;
            info.description = opamp->description;
            formatOpAmpSpecs(*opamp, info.specs);
            
            componentInfo.push_back(info);
        }
    }
    
    if (selector.getNumItems() > 0) {
        selector.setSelectedItemIndex(0);
        updateDescription();
    }
}

void ComponentSelector::setDiodes(const std::vector<std::string>& names, const ComponentLibrary& library)
{
    selector.clear();
    componentInfo.clear();
    
    for (const auto& name : names) {
        const auto* diode = library.getDiode(name);
        if (diode) {
            selector.addItem(juce::String(name), selector.getNumItems() + 1);
            
            ComponentInfo info;
            info.name = name;
            info.description = diode->description;
            formatDiodeSpecs(*diode, info.specs);
            
            componentInfo.push_back(info);
        }
    }
    
    if (selector.getNumItems() > 0) {
        selector.setSelectedItemIndex(0);
        updateDescription();
    }
}

void ComponentSelector::setCapacitors(const std::vector<std::string>& names, const ComponentLibrary& library)
{
    selector.clear();
    componentInfo.clear();
    
    for (const auto& name : names) {
        const auto* cap = library.getCapacitor(name);
        if (cap) {
            selector.addItem(juce::String(name), selector.getNumItems() + 1);
            
            ComponentInfo info;
            info.name = name;
            info.description = cap->description;
            formatCapacitorSpecs(*cap, info.specs);
            
            componentInfo.push_back(info);
        }
    }
    
    if (selector.getNumItems() > 0) {
        selector.setSelectedItemIndex(0);
        updateDescription();
    }
}

void ComponentSelector::setPowerSupplies(const std::vector<std::string>& names, const ComponentLibrary& library)
{
    selector.clear();
    componentInfo.clear();
    
    for (const auto& name : names) {
        const auto* psu = library.getPowerSupply(name);
        if (psu) {
            selector.addItem(juce::String(name), selector.getNumItems() + 1);
            
            ComponentInfo info;
            info.name = name;
            info.description = psu->description;
            formatPowerSupplySpecs(*psu, info.specs);
            
            componentInfo.push_back(info);
        }
    }
    
    if (selector.getNumItems() > 0) {
        selector.setSelectedItemIndex(0);
        updateDescription();
    }
}

juce::String ComponentSelector::getCurrentSelection() const
{
    return selector.getText();
}

void ComponentSelector::setCurrentSelection(const juce::String& selection)
{
    for (int i = 0; i < selector.getNumItems(); ++i) {
        if (selector.getItemText(i) == selection) {
            selector.setSelectedItemIndex(i);
            updateDescription();
            break;
        }
    }
}

void ComponentSelector::updateDescription()
{
    int selectedIndex = selector.getSelectedItemIndex();
    if (selectedIndex >= 0 && selectedIndex < static_cast<int>(componentInfo.size())) {
        const auto& info = componentInfo[selectedIndex];
        
        juce::String fullDescription = info.description + "\n\n" + info.specs;
        descriptionBox.setText(fullDescription);
    } else {
        descriptionBox.clear();
    }
}

void ComponentSelector::formatOpAmpSpecs(const OpAmp& opamp, juce::String& specs)
{
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "SPECIFICATIONS:\n";
    ss << "• Slew Rate: " << opamp.slew_rate << " V/µs\n";
    ss << "• GBP: " << opamp.gain_bandwidth_product << " MHz\n";
    ss << "• Input Bias: " << opamp.input_bias_current << " nA\n";
    ss << "• Offset: " << opamp.input_offset_voltage << " mV\n";
    ss << "• Supply: " << opamp.supply_current << " mA\n";
    ss << "• THD: " << opamp.thd_at_1khz << "%\n";
    ss << "• Noise: " << opamp.noise_voltage_density << " nV/√Hz\n";
    if (opamp.requires_compensation) {
        ss << "• Compensation: " << opamp.compensation_cap << " pF (external)\n";
    } else {
        ss << "• Compensation: Internal\n";
    }
    ss << "• Supply Range: " << opamp.min_supply_voltage << "V to " << opamp.max_supply_voltage << "V\n";
    ss << "• Output Swing: +" << (opamp.max_output_swing_pos * 100) << "% / -" << (opamp.max_output_swing_neg * 100) << "%";
    
    specs = juce::String(ss.str());
}

void ComponentSelector::formatDiodeSpecs(const Diode& diode, juce::String& specs)
{
    std::stringstream ss;
    ss << std::fixed << std::setprecision(3);
    
    ss << "SPECIFICATIONS:\n";
    ss << "• Type: " << diode.type << "\n";
    ss << "• Forward Voltage: " << diode.forward_voltage_typ << "V @ " << diode.test_current << "mA\n";
    ss << "• Reverse Leakage: " << diode.reverse_leakage_current << "µA @ " << diode.reverse_voltage_test << "V\n";
    ss << "• Junction Cap: " << diode.junction_capacitance << "pF\n";
    ss << "• Recovery Time: " << diode.reverse_recovery_time << "ns\n";
    ss << "• Temp Coeff: " << diode.temp_coefficient << "mV/°C\n";
    ss << "• Series R: " << diode.series_resistance << "mΩ\n";
    if (!diode.led_color.empty()) {
        ss << "• Color: " << diode.led_color << "\n";
    }
    ss << "• Knee Softness: " << (diode.knee_softness * 100) << "%\n";
    ss << "• Breakdown: " << diode.breakdown_voltage << "V";
    
    specs = juce::String(ss.str());
}

void ComponentSelector::formatCapacitorSpecs(const Capacitor& cap, juce::String& specs)
{
    std::stringstream ss;
    ss << std::fixed << std::setprecision(3);
    
    ss << "SPECIFICATIONS:\n";
    ss << "• Type: " << cap.dielectric_type << "\n";
    ss << "• Value: " << (cap.nominal_capacitance * 1000) << "nF ±" << cap.tolerance << "%\n";
    ss << "• Voltage: " << cap.max_voltage << "V\n";
    ss << "• ESR: " << cap.esr << "mΩ @ 100kHz\n";
    ss << "• ESL: " << cap.esl << "nH\n";
    ss << "• Temp Coeff: " << cap.temp_coefficient << "ppm/°C\n";
    ss << "• Voltage Coeff: " << cap.voltage_coefficient << "ppm/V\n";
    ss << "• Distortion: " << cap.distortion_factor << "x reference\n";
    if (cap.is_polarized) {
        ss << "• Polarized: Yes\n";
        ss << "• Leakage: " << cap.leakage_current << "nA\n";
    }
    ss << "• Character: " << cap.sonic_character;
    
    specs = juce::String(ss.str());
}

void ComponentSelector::formatPowerSupplySpecs(const PowerSupply& psu, juce::String& specs)
{
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "SPECIFICATIONS:\n";
    ss << "• Type: " << psu.type << "\n";
    ss << "• Voltage: " << psu.nominal_voltage << "V ±" << psu.voltage_tolerance << "%\n";
    ss << "• Internal R: " << psu.internal_resistance << "mΩ\n";
    ss << "• Max Current: " << psu.max_current << "mA\n";
    if (psu.capacity > 0 && psu.capacity < 10000) {
        ss << "• Capacity: " << psu.capacity << "mAh\n";
        ss << "• End Voltage: " << psu.end_voltage << "V\n";
    }
    ss << "• Sag Response: " << psu.sag_response_time << "ms\n";
    ss << "• Recovery: " << psu.recovery_time << "ms\n";
    ss << "• Noise: " << psu.voltage_noise_density << "µV/√Hz\n";
    if (psu.ripple_frequency > 0) {
        ss << "• Ripple: " << psu.ripple_amplitude << "mV @ " << psu.ripple_frequency << "Hz\n";
    }
    if (psu.has_reverse_protection) {
        ss << "• Reverse Protection: Yes";
    }
    
    specs = juce::String(ss.str());
}

// ============================================================================
// CIRCUIT DISPLAY
// ============================================================================

CircuitDisplay::CircuitDisplay(BreadboxAudioProcessor& proc) : audioProcessor(proc)
{
    startTimerHz(30); // 30fps update rate
}

CircuitDisplay::~CircuitDisplay()
{
    stopTimer();
}

void CircuitDisplay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF1A1A1A));
    
    auto area = getLocalBounds();
    
    // Split into schematic and meters
    auto schematicArea = area.removeFromLeft(area.getWidth() * 2 / 3);
    auto metersArea = area;
    
    drawCircuitSchematic(g, schematicArea);
    drawMeters(g, metersArea);
    
    // Draw border
    g.setColour(juce::Colour(0xFF4A4A4A));
    g.drawRect(getLocalBounds(), 1);
}

void CircuitDisplay::resized()
{
    // Nothing to resize - drawing is dynamic
}

void CircuitDisplay::timerCallback()
{
    // Update visual state from processor
    auto state = audioProcessor.getCircuitState(0); // Use left channel
    
    visualState.inputLevel = state.input_voltage;
    visualState.preGainLevel = state.pre_gain_voltage;
    visualState.postGainLevel = state.post_gain_voltage;
    visualState.clippingAmount = state.clipping_amount;
    visualState.postToneLevel = state.post_tone_voltage;
    visualState.outputLevel = state.output_voltage;
    visualState.supplyVoltage = state.supply_voltage;
    visualState.supplyCurrent = state.supply_current;
    visualState.clippingPositive = state.clipping_positive;
    visualState.clippingNegative = state.clipping_negative;
    
    repaint();
}

void CircuitDisplay::updateComponentSelection(const juce::String& opamp, const juce::String& diode1, 
                                            const juce::String& diode2, const juce::String& capacitor,
                                            const juce::String& powerSupply)
{
    selectedOpAmp = opamp;
    selectedDiode1 = diode1;
    selectedDiode2 = diode2;
    selectedCapacitor = capacitor;
    selectedPowerSupply = powerSupply;
    repaint();
}

void CircuitDisplay::drawCircuitSchematic(juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour(juce::Colours::white);
    g.setFont(10.0f);
    
    // Simplified DS-1 schematic representation
    float centerY = area.getCentreY();
    float startX = area.getX() + 20;
    float endX = area.getRight() - 20;
    float stageWidth = (endX - startX) / 5.0f;
    
    // Draw signal path
    juce::Point<float> inputPoint(startX, centerY);
    juce::Point<float> bufferPoint(startX + stageWidth, centerY);
    juce::Point<float> gainPoint(startX + stageWidth * 2, centerY);
    juce::Point<float> clipPoint(startX + stageWidth * 3, centerY);
    juce::Point<float> tonePoint(startX + stageWidth * 4, centerY);
    juce::Point<float> outputPoint(endX, centerY);
    
    // Draw stages
    drawOpAmp(g, bufferPoint);
    drawOpAmp(g, gainPoint);
    drawOpAmp(g, tonePoint);
    
    // Draw clipping diodes
    juce::Point<float> clipTop(clipPoint.x, clipPoint.y - 20);
    juce::Point<float> clipBottom(clipPoint.x, clipPoint.y + 20);
    drawDiode(g, clipPoint, clipTop, selectedDiode1.contains("LED"));
    drawDiode(g, clipBottom, clipPoint, selectedDiode2.contains("LED"));
    
    // Draw power supply
    juce::Point<float> powerPoint(area.getCentreX(), area.getY() + 30);
    drawBattery(g, powerPoint, visualState.supplyVoltage);
    
    // Draw signal connections with level indication
    drawSignalPath(g, inputPoint, bufferPoint, visualState.inputLevel);
    drawSignalPath(g, bufferPoint, gainPoint, visualState.preGainLevel);
    drawSignalPath(g, gainPoint, clipPoint, visualState.postGainLevel, visualState.clippingAmount > 0.1f);
    drawSignalPath(g, clipPoint, tonePoint, visualState.postToneLevel);
    drawSignalPath(g, tonePoint, outputPoint, visualState.outputLevel);
    
    // Component labels
    g.setFont(8.0f);
    g.setColour(juce::Colours::lightgrey);
    g.drawText(selectedOpAmp, bufferPoint.x - 30, bufferPoint.y + 25, 60, 12, juce::Justification::centred);
    g.drawText(selectedDiode1, clipPoint.x - 20, clipPoint.y - 40, 40, 12, juce::Justification::centred);
    g.drawText(selectedDiode2, clipPoint.x - 20, clipPoint.y + 30, 40, 12, juce::Justification::centred);
}

void CircuitDisplay::drawSignalFlow(juce::Graphics& g, juce::Rectangle<int> area)
{
    // This would draw animated signal flow - simplified for now
}

void CircuitDisplay::drawComponentLabels(juce::Graphics& g, juce::Rectangle<int> area)
{
    // Component labels are drawn in drawCircuitSchematic
}

void CircuitDisplay::drawMeters(juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour(juce::Colours::white);
    g.setFont(12.0f);
    g.drawText("METERS", area.getX() + 10, area.getY() + 10, 100, 20, juce::Justification::left);
    
    auto meterArea = area.reduced(10, 30);
    int meterHeight = 15;
    int spacing = 25;
    
    // Input level meter
    drawMeter(g, meterArea.removeFromTop(meterHeight), "INPUT", visualState.inputLevel, 1.0f);
    meterArea.removeFromTop(spacing - meterHeight);
    
    // Post-gain level meter
    drawMeter(g, meterArea.removeFromTop(meterHeight), "GAIN", visualState.postGainLevel, 5.0f);
    meterArea.removeFromTop(spacing - meterHeight);
    
    // Clipping meter
    drawMeter(g, meterArea.removeFromTop(meterHeight), "CLIP", visualState.clippingAmount, 1.0f, 
             visualState.clippingAmount > 0.1f ? juce::Colours::red : juce::Colours::green);
    meterArea.removeFromTop(spacing - meterHeight);
    
    // Output level meter
    drawMeter(g, meterArea.removeFromTop(meterHeight), "OUTPUT", visualState.outputLevel, 2.0f);
    meterArea.removeFromTop(spacing - meterHeight);
    
    // Supply voltage meter
    drawMeter(g, meterArea.removeFromTop(meterHeight), "SUPPLY", visualState.supplyVoltage, 10.0f);
    
    // Supply current text
    g.setFont(10.0f);
    g.setColour(juce::Colours::lightgrey);
    g.drawText(juce::String(visualState.supplyCurrent, 1) + " mA", 
              meterArea.getX(), meterArea.getY() + 30, meterArea.getWidth(), 15, juce::Justification::left);
}

void CircuitDisplay::drawMeter(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& label, 
                              float value, float maxValue, juce::Colour color)
{
    // Draw label
    g.setColour(juce::Colours::lightgrey);
    g.setFont(10.0f);
    auto labelArea = area.removeFromLeft(50);
    g.drawText(label, labelArea, juce::Justification::centredLeft);
    
    // Draw meter background
    g.setColour(juce::Colour(0xFF3A3A3A));
    g.fillRect(area);
    
    // Draw meter level
    float level = std::abs(value) / maxValue;
    level = std::clamp(level, 0.0f, 1.0f);
    
    if (level > 0.01f) {
        auto fillArea = area.withWidth(static_cast<int>(area.getWidth() * level));
        g.setColour(color);
        g.fillRect(fillArea);
    }
    
    // Draw border
    g.setColour(juce::Colours::grey);
    g.drawRect(area, 1);
}

// Helper drawing functions
void CircuitDisplay::drawOpAmp(juce::Graphics& g, juce::Point<float> center, float scale)
{
    juce::Path opampPath;
    float size = 15.0f * scale;
    
    opampPath.startNewSubPath(center.x - size, center.y - size);
    opampPath.lineTo(center.x - size, center.y + size);
    opampPath.lineTo(center.x + size, center.y);
    opampPath.closeSubPath();
    
    g.setColour(juce::Colour(0xFF4A4A4A));
    g.fillPath(opampPath);
    g.setColour(juce::Colours::white);
    g.strokePath(opampPath, juce::PathStrokeType(1.0f));
    
    // Draw + and - signs
    g.setFont(8.0f);
    g.drawText("+", center.x - size + 3, center.y - size/2 - 4, 8, 8, juce::Justification::centred);
    g.drawText("-", center.x - size + 3, center.y + size/2 - 4, 8, 8, juce::Justification::centred);
}

void CircuitDisplay::drawDiode(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end, bool isLED)
{
    juce::Path diodePath;
    auto center = (start + end) * 0.5f;
    auto direction = (end - start).normalised();
    auto perpendicular = juce::Point<float>(-direction.y, direction.x);
    
    // Draw triangle (anode)
    diodePath.startNewSubPath(center + direction * 5);
    diodePath.lineTo(center - direction * 5 + perpendicular * 5);
    diodePath.lineTo(center - direction * 5 - perpendicular * 5);
    diodePath.closeSubPath();
    
    g.setColour(isLED ? juce::Colours::orange : juce::Colours::white);
    g.fillPath(diodePath);
    
    // Draw cathode line
    g.drawLine(center.x + direction.x * 5, center.y + direction.y * 5 - 5,
               center.x + direction.x * 5, center.y + direction.y * 5 + 5, 2.0f);
    
    // Draw connecting lines
    g.setColour(juce::Colours::white);
    g.drawLine(start.x, start.y, center.x - direction.x * 5, center.y - direction.y * 5, 1.0f);
    g.drawLine(end.x, end.y, center.x + direction.x * 5, center.y + direction.y * 5, 1.0f);
}

void CircuitDisplay::drawCapacitor(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end, bool isPolarized)
{
    auto center = (start + end) * 0.5f;
    auto direction = (end - start).normalised();
    auto perpendicular = juce::Point<float>(-direction.y, direction.x);
    
    g.setColour(juce::Colours::white);
    
    // Draw two parallel lines
    g.drawLine(center.x - perpendicular.x * 8, center.y - perpendicular.y * 8,
               center.x + perpendicular.x * 8, center.y + perpendicular.y * 8, 2.0f);
    g.drawLine(center.x - perpendicular.x * 8 + direction.x * 3, center.y - perpendicular.y * 8 + direction.y * 3,
               center.x + perpendicular.x * 8 + direction.x * 3, center.y + perpendicular.y * 8 + direction.y * 3, 2.0f);
    
    // Draw connecting wires
    g.drawLine(start.x, start.y, center.x - direction.x * 1.5f, center.y - direction.y * 1.5f, 1.0f);
    g.drawLine(end.x, end.y, center.x + direction.x * 1.5f, center.y + direction.y * 1.5f, 1.0f);
    
    if (isPolarized) {
        g.setFont(8.0f);
        g.drawText("+", center.x - direction.x * 10, center.y - direction.y * 10 - 4, 8, 8, juce::Justification::centred);
    }
}

void CircuitDisplay::drawResistor(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end)
{
    juce::Path resistorPath;
    auto direction = (end - start).normalised();
    auto perpendicular = juce::Point<float>(-direction.y, direction.x);
    auto center = (start + end) * 0.5f;
    
    // Draw zigzag resistor
    resistorPath.startNewSubPath(center + direction * -10);
    resistorPath.lineTo(center + direction * -6 + perpendicular * 3);
    resistorPath.lineTo(center + direction * -2 + perpendicular * -3);
    resistorPath.lineTo(center + direction * 2 + perpendicular * 3);
    resistorPath.lineTo(center + direction * 6 + perpendicular * -3);
    resistorPath.lineTo(center + direction * 10);
    
    g.setColour(juce::Colours::white);
    g.strokePath(resistorPath, juce::PathStrokeType(1.0f));
    
    // Draw connecting lines
    g.drawLine(start.x, start.y, center.x - direction.x * 10, center.y - direction.y * 10, 1.0f);
    g.drawLine(end.x, end.y, center.x + direction.x * 10, center.y + direction.y * 10, 1.0f);
}

void CircuitDisplay::drawBattery(juce::Graphics& g, juce::Point<float> center, float voltage)
{
    g.setColour(juce::Colours::white);
    
    // Draw battery symbol
    g.drawLine(center.x - 10, center.y - 5, center.x - 10, center.y + 5, 3.0f); // Negative terminal
    g.drawLine(center.x + 10, center.y - 8, center.x + 10, center.y + 8, 2.0f); // Positive terminal
    
    // Draw voltage text
    g.setFont(10.0f);
    g.drawText(juce::String(voltage, 1) + "V", center.x - 15, center.y - 20, 30, 12, juce::Justification::centred);
    
    // Color code based on voltage
    if (voltage < 7.0f) {
        g.setColour(juce::Colours::red);
    } else if (voltage < 8.0f) {
        g.setColour(juce::Colours::orange);
    } else {
        g.setColour(juce::Colours::green);
    }
    
    // Draw voltage indicator
    g.fillEllipse(center.x - 2, center.y + 15, 4, 4);
}

void CircuitDisplay::drawSignalPath(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end, 
                                   float level, bool isClipping)
{
    // Draw connection line
    g.setColour(juce::Colours::grey);
    g.drawLine(start.x, start.y, end.x, end.y, 1.0f);
    
    // Draw signal level indicator
    float normalizedLevel = std::clamp(std::abs(level) / 1.0f, 0.0f, 1.0f);
    
    if (normalizedLevel > 0.01f) {
        if (isClipping) {
            g.setColour(juce::Colours::red);
        } else {
            g.setColour(juce::Colours::green.withAlpha(0.7f));
        }
        
        float thickness = 1.0f + normalizedLevel * 3.0f;
        g.drawLine(start.x, start.y, end.x, end.y, thickness);
    }
}

// ============================================================================
// MAIN EDITOR IMPLEMENTATION  
// ============================================================================

BreadboxAudioProcessorEditor::BreadboxAudioProcessorEditor(BreadboxAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), mainTabs(juce::TabbedButtonBar::TabsAtTop)
{
    setLookAndFeel(&breadboxLookAndFeel);
    
    setupCircuitTab();
    setupControlsTab();
    setupAnalysisTab();
    setupPresetManagement();
    
    addAndMakeVisible(mainTabs);
    addAndMakeVisible(presetSelector);
    addAndMakeVisible(savePresetButton);
    addAndMakeVisible(loadPresetButton);
    
    setSize(1000, 700);
}

BreadboxAudioProcessorEditor::~BreadboxAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void BreadboxAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF1E1E1E));
    
    // Draw title
    g.setColour(juce::Colour(0xFFFF6B35));
    g.setFont(juce::Font("Microgramma", 28.0f, juce::Font::bold));
    g.drawText("BREADBOX", 20, 10, 300, 40, juce::Justification::left);
    
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font("Microgramma", 14.0f, juce::Font::plain));
    g.drawText("Virtual Electronics Workbench", 20, 45, 300, 20, juce::Justification::left);
}

void BreadboxAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    
    // Title area
    auto titleArea = area.removeFromTop(70);
    
    // Preset management area
    auto presetArea = titleArea.removeFromRight(300).reduced(10, 15);
    presetSelector.setBounds(presetArea.removeFromLeft(150));
    presetArea.removeFromLeft(10);
    savePresetButton.setBounds(presetArea.removeFromLeft(65));
    presetArea.removeFromLeft(5);
    loadPresetButton.setBounds(presetArea);
    
    // Main tabs area
    mainTabs.setBounds(area.reduced(10));
}

void BreadboxAudioProcessorEditor::setupCircuitTab()
{
    circuitTab = std::make_unique<juce::Component>();
    
    // Create component selectors
    opampSelector = std::make_unique<ComponentSelector>("Op-Amp", "OP-AMP");
    diode1Selector = std::make_unique<ComponentSelector>("Diode", "DIODE 1 (+)");
    diode2Selector = std::make_unique<ComponentSelector>("Diode", "DIODE 2 (-)");
    capacitorSelector = std::make_unique<ComponentSelector>("Capacitor", "COUPLING CAP");
    powerSupplySelector = std::make_unique<ComponentSelector>("Power Supply", "POWER SUPPLY");
    
    // Create circuit display
    circuitDisplay = std::make_unique<CircuitDisplay>(audioProcessor);
    
    // Add components to circuit tab
    circuitTab->addAndMakeVisible(*opampSelector);
    circuitTab->addAndMakeVisible(*diode1Selector);
    circuitTab->addAndMakeVisible(*diode2Selector);
    circuitTab->addAndMakeVisible(*capacitorSelector);
    circuitTab->addAndMakeVisible(*powerSupplySelector);
    circuitTab->addAndMakeVisible(*circuitDisplay);
    
    // Populate selectors with components
    auto& library = BreadboxEngine::getComponentLibrary();
    opampSelector->setOpAmps(library.getOpAmpNames(), library);
    diode1Selector->setDiodes(library.getDiodeNames(), library);
    diode2Selector->setDiodes(library.getDiodeNames(), library);
    capacitorSelector->setCapacitors(library.getCapacitorNames(), library);
    powerSupplySelector->setPowerSupplies(library.getPowerSupplyNames(), library);
    
    // Set up callbacks
    opampSelector->onSelectionChanged = [this](const juce::String& selection) { onOpAmpChanged(selection); };
    diode1Selector->onSelectionChanged = [this](const juce::String& selection) { onDiode1Changed(selection); };
    diode2Selector->onSelectionChanged = [this](const juce::String& selection) { onDiode2Changed(selection); };
    capacitorSelector->onSelectionChanged = [this](const juce::String& selection) { onCapacitorChanged(selection); };
    powerSupplySelector->onSelectionChanged = [this](const juce::String& selection) { onPowerSupplyChanged(selection); };
    
    // Layout circuit tab
    circuitTab->setComponentID("CircuitTab");
    
    // Add to main tabs
    mainTabs.addTab("CIRCUIT", juce::Colour(0xFF004E89), circuitTab.get(), false);
}

void BreadboxAudioProcessorEditor::setupControlsTab()
{
    controlsTab = std::make_unique<juce::Component>();
    
    // Create control sliders
    driveSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    driveSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    driveSlider.setRange(0.0, 1.0, 0.01);
    driveSlider.setValue(0.3);
    
    toneSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    toneSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    toneSlider.setRange(0.0, 1.0, 0.01);
    toneSlider.setValue(0.5);
    
    outputSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    outputSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    outputSlider.setRange(0.0, 1.0, 0.01);
    outputSlider.setValue(0.7);
    
    // Create labels
    driveLabel.setText("DRIVE", juce::dontSendNotification);
    driveLabel.setFont(juce::Font("Microgramma", 14.0f, juce::Font::bold));
    driveLabel.setJustificationType(juce::Justification::centred);
    
    toneLabel.setText("TONE", juce::dontSendNotification);
    toneLabel.setFont(juce::Font("Microgramma", 14.0f, juce::Font::bold));
    toneLabel.setJustificationType(juce::Justification::centred);
    
    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    outputLabel.setFont(juce::Font("Microgramma", 14.0f, juce::Font::bold));
    outputLabel.setJustificationType(juce::Justification::centred);
    
    // Add to controls tab
    controlsTab->addAndMakeVisible(driveSlider);
    controlsTab->addAndMakeVisible(toneSlider);
    controlsTab->addAndMakeVisible(outputSlider);
    controlsTab->addAndMakeVisible(driveLabel);
    controlsTab->addAndMakeVisible(toneLabel);
    controlsTab->addAndMakeVisible(outputLabel);
    
    // Create parameter attachments
    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "drive", driveSlider);
    toneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "tone", toneSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "output", outputSlider);
    
    // Add to main tabs
    mainTabs.addTab("CONTROLS", juce::Colour(0xFF1A936F), controlsTab.get(), false);
}

void BreadboxAudioProcessorEditor::setupAnalysisTab()
{
    analysisTab = std::make_unique<juce::Component>();
    
    // Create spectrum analyzer
    spectrumAnalyzer = std::make_unique<SpectrumAnalyzer>(audioProcessor);
    analysisTab->addAndMakeVisible(*spectrumAnalyzer);
    
    // Add to main tabs
    mainTabs.addTab("ANALYSIS", juce::Colour(0xFF6A994E), analysisTab.get(), false);
}

void BreadboxAudioProcessorEditor::setupPresetManagement()
{
    presetSelector.setTextWhenNoChoicesAvailable("No presets");
    presetSelector.setTextWhenNothingSelected("Select preset...");
    
    savePresetButton.setButtonText("SAVE");
    loadPresetButton.setButtonText("LOAD");
    
    savePresetButton.onClick = [this] { onSavePreset(); };
    loadPresetButton.onClick = [this] { onLoadPreset(); };
    
    populatePresetSelector();
}

// Component selection callbacks
void BreadboxAudioProcessorEditor::onOpAmpChanged(const juce::String& selection)
{
    audioProcessor.setOpAmp(selection.toStdString());
    circuitDisplay->updateComponentSelection(
        selection, 
        diode1Selector->getCurrentSelection(),
        diode2Selector->getCurrentSelection(),
        capacitorSelector->getCurrentSelection(),
        powerSupplySelector->getCurrentSelection()
    );
}

void BreadboxAudioProcessorEditor::onDiode1Changed(const juce::String& selection)
{
    audioProcessor.setClippingDiode1(selection.toStdString());
    circuitDisplay->updateComponentSelection(
        opampSelector->getCurrentSelection(),
        selection,
        diode2Selector->getCurrentSelection(),
        capacitorSelector->getCurrentSelection(),
        powerSupplySelector->getCurrentSelection()
    );
}

void BreadboxAudioProcessorEditor::onDiode2Changed(const juce::String& selection)
{
    audioProcessor.setClippingDiode2(selection.toStdString());
    circuitDisplay->updateComponentSelection(
        opampSelector->getCurrentSelection(),
        diode1Selector->getCurrentSelection(),
        selection,
        capacitorSelector->getCurrentSelection(),
        powerSupplySelector->getCurrentSelection()
    );
}

void BreadboxAudioProcessorEditor::onCapacitorChanged(const juce::String& selection)
{
    audioProcessor.setCouplingCapacitor(selection.toStdString());
    circuitDisplay->updateComponentSelection(
        opampSelector->getCurrentSelection(),
        diode1Selector->getCurrentSelection(),
        diode2Selector->getCurrentSelection(),
        selection,
        powerSupplySelector->getCurrentSelection()
    );
}

void BreadboxAudioProcessorEditor::onPowerSupplyChanged(const juce::String& selection)
{
    audioProcessor.setPowerSupply(selection.toStdString());
    circuitDisplay->updateComponentSelection(
        opampSelector->getCurrentSelection(),
        diode1Selector->getCurrentSelection(),
        diode2Selector->getCurrentSelection(),
        capacitorSelector->getCurrentSelection(),
        selection
    );
}

void BreadboxAudioProcessorEditor::onSavePreset()
{
    // TODO: Implement preset saving
}

void BreadboxAudioProcessorEditor::onLoadPreset()
{
    // TODO: Implement preset loading
}

void BreadboxAudioProcessorEditor::populatePresetSelector()
{
    auto presets = getBuiltInPresets();
    
    presetSelector.clear();
    for (const auto& preset : presets) {
        presetSelector.addItem(preset.name, presetSelector.getNumItems() + 1);
    }
}

std::vector<BreadboxAudioProcessorEditor::CircuitPreset> BreadboxAudioProcessorEditor::getBuiltInPresets()
{
    return {
        {"Classic RAT", "Original RAT pedal emulation", "LM308", "1N914", "1N914", "Panasonic_ECQ_47nF", "Duracell_9V_Fresh", 0.6f, 0.7f, 0.8f},
        {"Tube Screamer", "TS808 style overdrive", "JRC4558", "MA150", "MA150", "Panasonic_ECQ_47nF", "Duracell_9V_Fresh", 0.4f, 0.6f, 0.7f},
        {"Germanium Fuzz", "Vintage germanium clipping", "LM741", "1N34A", "1N34A", "Sprague_Vitamin_Q_047uF", "Generic_9V_Dying", 0.8f, 0.3f, 0.9f},
        {"LED Clipper", "Soft LED clipping", "TL071", "Red_LED_5mm", "Red_LED_5mm", "Murata_X7R_100nF", "Linear_Regulated_9V", 0.5f, 0.5f, 0.6f},
        {"Asymmetric Chaos", "Mixed diode types", "CA3130", "Blue_LED_5mm", "1N34A", "AVX_TAJ_22uF", "Dual_9V_18V", 0.7f, 0.8f, 0.8f}
    };
}

void BreadboxAudioProcessorEditor::loadCircuitPreset(const CircuitPreset& preset)
{
    opampSelector->setCurrentSelection(preset.opamp);
    diode1Selector->setCurrentSelection(preset.diode1);
    diode2Selector->setCurrentSelection(preset.diode2);
    capacitorSelector->setCurrentSelection(preset.capacitor);
    powerSupplySelector->setCurrentSelection(preset.powerSupply);
    
    driveSlider.setValue(preset.drive);
    toneSlider.setValue(preset.tone);
    outputSlider.setValue(preset.output);
}

} // namespace Breadbox
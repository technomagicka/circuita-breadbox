#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "BreadboxProcessor.h"
#include "ComponentLibrary.h"

namespace Breadbox {

// Custom look and feel for the Breadbox interface
class BreadboxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BreadboxLookAndFeel();
    
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                         juce::Slider& slider) override;
                         
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                     int buttonX, int buttonY, int buttonWidth, int buttonHeight,
                     juce::ComboBox& box) override;
                     
    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                          bool isSeparator, bool isActive, bool isHighlighted,
                          bool isTicked, bool hasSubMenu, const juce::String& text,
                          const juce::String& shortcutKeyText,
                          const juce::Drawable* icon, const juce::Colour* textColour) override;
    
private:
    juce::Colour breadboxOrange = juce::Colour(0xFFFF6B35);
    juce::Colour breadboxBlue = juce::Colour(0xFF004E89);
    juce::Colour breadboxGreen = juce::Colour(0xFF1A936F);
    juce::Colour breadboxGray = juce::Colour(0xFF2D2D2D);
};

// Component selector with description display
class ComponentSelector : public juce::Component
{
public:
    ComponentSelector(const juce::String& componentType, const juce::String& title);
    
    void resized() override;
    void paint(juce::Graphics& g) override;
    
    // Component selection
    void setOpAmps(const std::vector<std::string>& names, const ComponentLibrary& library);
    void setDiodes(const std::vector<std::string>& names, const ComponentLibrary& library);
    void setCapacitors(const std::vector<std::string>& names, const ComponentLibrary& library);
    void setPowerSupplies(const std::vector<std::string>& names, const ComponentLibrary& library);
    
    // Selection callbacks
    std::function<void(const juce::String&)> onSelectionChanged;
    
    // Get current selection
    juce::String getCurrentSelection() const;
    void setCurrentSelection(const juce::String& selection);
    
private:
    juce::String componentType;
    juce::String title;
    
    juce::ComboBox selector;
    juce::TextEditor descriptionBox;
    juce::Label titleLabel;
    
    // Component data for descriptions
    struct ComponentInfo {
        std::string name;
        std::string description;
        std::string specs;
    };
    
    std::vector<ComponentInfo> componentInfo;
    
    void updateDescription();
    void formatOpAmpSpecs(const OpAmp& opamp, juce::String& specs);
    void formatDiodeSpecs(const Diode& diode, juce::String& specs);
    void formatCapacitorSpecs(const Capacitor& cap, juce::String& specs);
    void formatPowerSupplySpecs(const PowerSupply& psu, juce::String& specs);
};

// Circuit visualization component
class CircuitDisplay : public juce::Component, public juce::Timer
{
public:
    CircuitDisplay(BreadboxAudioProcessor& processor);
    ~CircuitDisplay() override;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    
    void updateComponentSelection(const juce::String& opamp, const juce::String& diode1, 
                                 const juce::String& diode2, const juce::String& capacitor,
                                 const juce::String& powerSupply);
    
private:
    BreadboxAudioProcessor& audioProcessor;
    
    // Circuit state for visualization
    struct VisualState {
        float inputLevel = 0.0f;
        float preGainLevel = 0.0f;
        float postGainLevel = 0.0f;
        float clippingAmount = 0.0f;
        float postToneLevel = 0.0f;
        float outputLevel = 0.0f;
        float supplyVoltage = 9.0f;
        float supplyCurrent = 0.0f;
        bool clippingPositive = false;
        bool clippingNegative = false;
    } visualState;
    
    // Component labels for display
    juce::String selectedOpAmp = "NE5532";
    juce::String selectedDiode1 = "1N4148";
    juce::String selectedDiode2 = "1N4148";
    juce::String selectedCapacitor = "Panasonic_ECQ_47nF";
    juce::String selectedPowerSupply = "Duracell_9V_Fresh";
    
    void drawCircuitSchematic(juce::Graphics& g, juce::Rectangle<int> area);
    void drawSignalFlow(juce::Graphics& g, juce::Rectangle<int> area);
    void drawComponentLabels(juce::Graphics& g, juce::Rectangle<int> area);
    void drawMeters(juce::Graphics& g, juce::Rectangle<int> area);
    
    // Helper drawing functions
    void drawOpAmp(juce::Graphics& g, juce::Point<float> center, float scale = 1.0f);
    void drawDiode(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end, bool isLED = false);
    void drawCapacitor(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end, bool isPolarized = false);
    void drawResistor(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end);
    void drawBattery(juce::Graphics& g, juce::Point<float> center, float voltage);
    void drawSignalPath(juce::Graphics& g, juce::Point<float> start, juce::Point<float> end, float level, bool isClipping = false);
};

// Real-time spectrum analyzer for frequency response analysis
class SpectrumAnalyzer : public juce::Component, public juce::Timer
{
public:
    SpectrumAnalyzer(BreadboxAudioProcessor& processor);
    ~SpectrumAnalyzer() override;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    
private:
    BreadboxAudioProcessor& audioProcessor;
    
    // FFT analysis
    static constexpr int fftSize = 2048;
    static constexpr int scopeSize = fftSize / 2;
    
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    
    std::array<float, fftSize> fftData;
    std::array<float, scopeSize> scopeData;
    std::array<float, scopeSize> smoothedScopeData;
    
    int fifoIndex = 0;
    bool nextFFTBlockReady = false;
    
    void pushNextSampleIntoFifo(float sample);
    void drawNextFrameOfSpectrum();
    void drawFrequencyResponse(juce::Graphics& g, juce::Rectangle<int> area);
};

// Main Breadbox editor component
class BreadboxAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    BreadboxAudioProcessorEditor(BreadboxAudioProcessor& processor);
    ~BreadboxAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    BreadboxAudioProcessor& audioProcessor;
    BreadboxLookAndFeel breadboxLookAndFeel;

    // Main control sections
    juce::TabbedComponent mainTabs;
    
    // Circuit tab components
    std::unique_ptr<juce::Component> circuitTab;
    std::unique_ptr<ComponentSelector> opampSelector;
    std::unique_ptr<ComponentSelector> diode1Selector;
    std::unique_ptr<ComponentSelector> diode2Selector;
    std::unique_ptr<ComponentSelector> capacitorSelector;
    std::unique_ptr<ComponentSelector> powerSupplySelector;
    std::unique_ptr<CircuitDisplay> circuitDisplay;
    
    // Controls tab components  
    std::unique_ptr<juce::Component> controlsTab;
    juce::Slider driveSlider;
    juce::Slider toneSlider;
    juce::Slider outputSlider;
    juce::Label driveLabel;
    juce::Label toneLabel;
    juce::Label outputLabel;
    
    // Analysis tab components
    std::unique_ptr<juce::Component> analysisTab;
    std::unique_ptr<SpectrumAnalyzer> spectrumAnalyzer;
    
    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    
    // Preset management
    juce::ComboBox presetSelector;
    juce::TextButton savePresetButton;
    juce::TextButton loadPresetButton;
    
    void setupCircuitTab();
    void setupControlsTab();
    void setupAnalysisTab();
    void setupPresetManagement();
    
    // Component selection callbacks
    void onOpAmpChanged(const juce::String& selection);
    void onDiode1Changed(const juce::String& selection);
    void onDiode2Changed(const juce::String& selection);
    void onCapacitorChanged(const juce::String& selection);
    void onPowerSupplyChanged(const juce::String& selection);
    
    // Preset management callbacks
    void onSavePreset();
    void onLoadPreset();
    void populatePresetSelector();
    
    // Circuit presets
    struct CircuitPreset {
        juce::String name;
        juce::String description;
        juce::String opamp;
        juce::String diode1;
        juce::String diode2;
        juce::String capacitor;
        juce::String powerSupply;
        float drive;
        float tone;
        float output;
    };
    
    void loadCircuitPreset(const CircuitPreset& preset);
    std::vector<CircuitPreset> getBuiltInPresets();
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BreadboxAudioProcessorEditor)
};

} // namespace Breadbox
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BreadboxEngine.h"

namespace Breadbox {

//==============================================================================
/**
    Breadbox Audio Processor - Virtual Electronics Workbench for Distortion Pedal Design
    
    Allows hot-swapping of circuit components (op-amps, diodes, capacitors, power supplies)
    with accurate datasheet-based modeling of each component's characteristics.
*/
class BreadboxAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    BreadboxAudioProcessor();
    ~BreadboxAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    // Component selection interface
    void setOpAmp(const juce::String& opampName);
    void setClippingDiode1(const juce::String& diodeName);
    void setClippingDiode2(const juce::String& diodeName);
    void setCouplingCapacitor(const juce::String& capacitorName);
    void setPowerSupply(const juce::String& powerSupplyName);
    
    // Get current selections
    juce::String getCurrentOpAmp() const;
    juce::String getCurrentDiode1() const;
    juce::String getCurrentDiode2() const;
    juce::String getCurrentCapacitor() const;
    juce::String getCurrentPowerSupply() const;
    
    // Circuit state for visualization
    BreadboxEngine::CircuitState getCircuitState(int channel) const;
    
    // Get component library for UI
    ComponentLibrary& getComponentLibrary();

    // Parameter tree state for automation
    juce::AudioProcessorValueTreeState& getValueTreeState() { return valueTreeState; }

private:
    //==============================================================================
    // DSP engine
    BreadboxEngine breadboxEngine;
    
    // Parameter management
    juce::AudioProcessorValueTreeState valueTreeState;
    
    // Current component selections (for state save/restore)
    juce::String currentOpAmp = "NE5532";
    juce::String currentDiode1 = "1N4148";
    juce::String currentDiode2 = "1N4148";
    juce::String currentCapacitor = "Panasonic_ECQ_47nF";
    juce::String currentPowerSupply = "Duracell_9V_Fresh";
    
    // Parameter helpers
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BreadboxAudioProcessor)
};

} // namespace Breadbox
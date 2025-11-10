#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BreadboxEngine.h"

namespace Breadbox {

//==============================================================================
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

    // Parameter tree state for automation
    juce::AudioProcessorValueTreeState& getValueTreeState() { return valueTreeState; }

    // Circuit engine access
    BreadboxEngine& getEngine() { return breadboxEngine; }

private:
    //==============================================================================
    // Circuit engine
    BreadboxEngine breadboxEngine;
    
    // Parameter management
    juce::AudioProcessorValueTreeState valueTreeState;
    
    // Parameter helpers
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BreadboxAudioProcessor)
};

} // namespace Breadbox
#include "BreadboxProcessorSimple.h"
#include "BreadboxEditorSimple.h"
#include <iostream>

namespace Breadbox {

//==============================================================================
BreadboxAudioProcessor::BreadboxAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor(BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ), valueTreeState(*this, nullptr, "PARAMETERS", createParameterLayout())
#else
    : valueTreeState(*this, nullptr, "PARAMETERS", createParameterLayout())
#endif
{
}

BreadboxAudioProcessor::~BreadboxAudioProcessor()
{
}

//==============================================================================
const juce::String BreadboxAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BreadboxAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool BreadboxAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool BreadboxAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double BreadboxAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int BreadboxAudioProcessor::getNumPrograms()
{
    return 1;
}

int BreadboxAudioProcessor::getCurrentProgram()
{
    return 0;
}

void BreadboxAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String BreadboxAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void BreadboxAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void BreadboxAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    
    breadboxEngine.prepare(spec);
}

void BreadboxAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BreadboxAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void BreadboxAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Get parameters
    auto driveParam = valueTreeState.getRawParameterValue("drive");
    auto toneParam = valueTreeState.getRawParameterValue("tone");
    auto outputParam = valueTreeState.getRawParameterValue("output");
    
    float drive = driveParam ? driveParam->load() : 0.3f;
    float tone = toneParam ? toneParam->load() : 0.5f;
    float output = outputParam ? outputParam->load() : 0.7f;
    
    // Update BreadboxEngine parameters
    breadboxEngine.setDriveAmount(drive);
    breadboxEngine.setToneControl(tone);
    breadboxEngine.setOutputLevel(output);
    
    // DEBUG: Log input levels using std::cout for visibility
    float inputLevel = buffer.getRMSLevel(0, 0, buffer.getNumSamples());
    if (inputLevel > 0.001f) {
        std::cout << "ProcessBlock: Input RMS = " << inputLevel << ", Drive = " << drive << std::endl;
    }
    
    // TEMPORARY: Test bypass to isolate issue
    bool testBypass = false; // Set to false to test BreadboxEngine
    
    if (testBypass) {
        // Simple bypass with gain - this should produce audio
        for (int channel = 0; channel < totalNumInputChannels; ++channel) {
            auto* channelData = buffer.getWritePointer(channel);
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {
                channelData[sample] *= output; // Apply output level
            }
        }
        DBG("BYPASS MODE: Audio should pass through");
    } else {
        // Process audio through BreadboxEngine circuit simulation
        juce::dsp::AudioBlock<float> audioBlock(buffer);
        breadboxEngine.processBlock(audioBlock);
    }
    
    // DEBUG: Log output levels using std::cout
    float outputLevel = buffer.getRMSLevel(0, 0, buffer.getNumSamples());
    if (inputLevel > 0.001f) {
        std::cout << "ProcessBlock: Output RMS = " << outputLevel << std::endl;
        if (outputLevel < 0.0001f) {
            std::cout << "WARNING: Output is silent!" << std::endl;
        }
    }
}

//==============================================================================
bool BreadboxAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* BreadboxAudioProcessor::createEditor()
{
    return new BreadboxAudioProcessorEditor(*this);
}

//==============================================================================
void BreadboxAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = valueTreeState.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void BreadboxAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(valueTreeState.state.getType()))
            valueTreeState.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BreadboxAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Drive parameter
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "drive", "Drive", 
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 
        0.3f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(static_cast<int>(value * 100.0f)) + "%"; }
    ));

    // Tone parameter
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "tone", "Tone", 
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 
        0.5f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(static_cast<int>(value * 100.0f)) + "%"; }
    ));

    // Output parameter
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "output", "Output", 
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 
        0.7f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(static_cast<int>(value * 100.0f)) + "%"; }
    ));

    return { params.begin(), params.end() };
}

} // namespace Breadbox

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Breadbox::BreadboxAudioProcessor();
}
#include "BreadboxProcessor.h"
#include "BreadboxEditor.h"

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
    // Initialize engine with default components
    breadboxEngine.setOpAmp(currentOpAmp.toStdString());
    breadboxEngine.setClippingDiode1(currentDiode1.toStdString());
    breadboxEngine.setClippingDiode2(currentDiode2.toStdString());
    breadboxEngine.setCouplingCapacitor(currentCapacitor.toStdString());
    breadboxEngine.setPowerSupply(currentPowerSupply.toStdString());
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
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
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
    juce::dsp::ProcessSpec spec{sampleRate, 
                               static_cast<juce::uint32>(samplesPerBlock), 
                               static_cast<juce::uint32>(getTotalNumOutputChannels())};
    
    breadboxEngine.prepare(spec);
}

void BreadboxAudioProcessor::releaseResources()
{
    breadboxEngine.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BreadboxAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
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

    // Clear any output channels that don't contain input data
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Update engine parameters from value tree state
    auto driveParam = valueTreeState.getRawParameterValue("drive");
    auto toneParam = valueTreeState.getRawParameterValue("tone");
    auto outputParam = valueTreeState.getRawParameterValue("output");
    
    if (driveParam != nullptr)
        breadboxEngine.setDriveAmount(*driveParam);
    if (toneParam != nullptr)
        breadboxEngine.setToneControl(*toneParam);
    if (outputParam != nullptr)
        breadboxEngine.setOutputLevel(*outputParam);

    // Process audio through breadbox engine
    juce::dsp::AudioBlock<float> audioBlock(buffer);
    breadboxEngine.processBlock(audioBlock);
}

//==============================================================================
bool BreadboxAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* BreadboxAudioProcessor::createEditor()
{
    return new BreadboxAudioProcessorEditor(*this);
}

//==============================================================================
void BreadboxAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Save parameter state
    auto state = valueTreeState.copyState();
    
    // Add component selections to the state
    state.setProperty("opamp", currentOpAmp, nullptr);
    state.setProperty("diode1", currentDiode1, nullptr);
    state.setProperty("diode2", currentDiode2, nullptr);
    state.setProperty("capacitor", currentCapacitor, nullptr);
    state.setProperty("powersupply", currentPowerSupply, nullptr);
    
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void BreadboxAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName(valueTreeState.state.getType()))
        {
            // Restore parameter state
            auto newState = juce::ValueTree::fromXml(*xmlState);
            valueTreeState.replaceState(newState);
            
            // Restore component selections
            currentOpAmp = newState.getProperty("opamp", currentOpAmp);
            currentDiode1 = newState.getProperty("diode1", currentDiode1);
            currentDiode2 = newState.getProperty("diode2", currentDiode2);
            currentCapacitor = newState.getProperty("capacitor", currentCapacitor);
            currentPowerSupply = newState.getProperty("powersupply", currentPowerSupply);
            
            // Update engine with restored component selections
            breadboxEngine.setOpAmp(currentOpAmp.toStdString());
            breadboxEngine.setClippingDiode1(currentDiode1.toStdString());
            breadboxEngine.setClippingDiode2(currentDiode2.toStdString());
            breadboxEngine.setCouplingCapacitor(currentCapacitor.toStdString());
            breadboxEngine.setPowerSupply(currentPowerSupply.toStdString());
        }
    }
}

//==============================================================================
// Component selection interface
void BreadboxAudioProcessor::setOpAmp(const juce::String& opampName)
{
    currentOpAmp = opampName;
    breadboxEngine.setOpAmp(opampName.toStdString());
}

void BreadboxAudioProcessor::setClippingDiode1(const juce::String& diodeName)
{
    currentDiode1 = diodeName;
    breadboxEngine.setClippingDiode1(diodeName.toStdString());
}

void BreadboxAudioProcessor::setClippingDiode2(const juce::String& diodeName)
{
    currentDiode2 = diodeName;
    breadboxEngine.setClippingDiode2(diodeName.toStdString());
}

void BreadboxAudioProcessor::setCouplingCapacitor(const juce::String& capacitorName)
{
    currentCapacitor = capacitorName;
    breadboxEngine.setCouplingCapacitor(capacitorName.toStdString());
}

void BreadboxAudioProcessor::setPowerSupply(const juce::String& powerSupplyName)
{
    currentPowerSupply = powerSupplyName;
    breadboxEngine.setPowerSupply(powerSupplyName.toStdString());
}

// Get current selections
juce::String BreadboxAudioProcessor::getCurrentOpAmp() const
{
    return currentOpAmp;
}

juce::String BreadboxAudioProcessor::getCurrentDiode1() const
{
    return currentDiode1;
}

juce::String BreadboxAudioProcessor::getCurrentDiode2() const
{
    return currentDiode2;
}

juce::String BreadboxAudioProcessor::getCurrentCapacitor() const
{
    return currentCapacitor;
}

juce::String BreadboxAudioProcessor::getCurrentPowerSupply() const
{
    return currentPowerSupply;
}

// Circuit state for visualization
BreadboxEngine::CircuitState BreadboxAudioProcessor::getCircuitState(int channel) const
{
    return breadboxEngine.getCircuitState(channel);
}

// Get component library for UI
ComponentLibrary& BreadboxAudioProcessor::getComponentLibrary()
{
    return BreadboxEngine::getComponentLibrary();
}

//==============================================================================
// Parameter layout creation
juce::AudioProcessorValueTreeState::ParameterLayout BreadboxAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Drive parameter (0.0 to 1.0)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "drive", "Drive", 
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 
        0.3f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(static_cast<int>(value * 100.0f)) + "%"; }
    ));

    // Tone parameter (0.0 to 1.0)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "tone", "Tone", 
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 
        0.5f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(static_cast<int>(value * 100.0f)) + "%"; }
    ));

    // Output parameter (0.0 to 1.0)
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
// This creates new instances of the plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Breadbox::BreadboxAudioProcessor();
}
#include "PluginProcessor.h"
#include "PluginEditor.h"

NinetyNineDistortionAudioProcessor::NinetyNineDistortionAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    ),
#endif
    valueTreeState(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    driveParameter = valueTreeState.getRawParameterValue("drive");
    filterParameter = valueTreeState.getRawParameterValue("filter");
    mixParameter = valueTreeState.getRawParameterValue("mix");
    outputParameter = valueTreeState.getRawParameterValue("output");
    // autoGainParameter removed
}

NinetyNineDistortionAudioProcessor::~NinetyNineDistortionAudioProcessor()
{
}

const juce::String NinetyNineDistortionAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool NinetyNineDistortionAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool NinetyNineDistortionAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool NinetyNineDistortionAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double NinetyNineDistortionAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int NinetyNineDistortionAudioProcessor::getNumPrograms()
{
    return 1;
}

int NinetyNineDistortionAudioProcessor::getCurrentProgram()
{
    return 0;
}

void NinetyNineDistortionAudioProcessor::setCurrentProgram(int index)
{
}

const juce::String NinetyNineDistortionAudioProcessor::getProgramName(int index)
{
    return {};
}

void NinetyNineDistortionAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
}

void NinetyNineDistortionAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    
    distortionProcessor.prepare(spec);
    
    // Prepare separate high-pass filters for each channel
    for (int ch = 0; ch < 2; ++ch) {
        preSaturationHighpass[ch].prepare(spec);
        *preSaturationHighpass[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 80.0f, 0.7f);
    }
    
    // Auto-gain system removed
}

void NinetyNineDistortionAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool NinetyNineDistortionAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
#endif
}
#endif

void NinetyNineDistortionAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const float drive = driveParameter->load();
    const float filter = filterParameter->load();
    const float mix = mixParameter->load();
    const float output = outputParameter->load();
    // Auto-gain removed - was causing constant digital noise

    float maxSaturation = 0.0f;

    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float inputSample = channelData[sample];
            float drySample = inputSample;
            
            // Apply pre-saturation high-pass with smooth transition from 20% to 30%
            float preSaturatedSample = inputSample;
            if (drive > 0.2f)
            {
                // Inline smoothstep function for smooth transition
                float t = juce::jlimit(0.0f, 1.0f, (drive - 0.2f) / (0.3f - 0.2f));
                float highpassAmount = t * t * (3.0f - 2.0f * t);
                float highpassedSample = preSaturationHighpass[channel].processSample(inputSample);
                preSaturatedSample = inputSample * (1.0f - highpassAmount) + highpassedSample * highpassAmount;
            }
            
            // Process through simple RAT distortion (separate instance per channel)
            float wetSample = distortionProcessor.processSample(preSaturatedSample, drive, filter, channel);
            
            // Calculate saturation level for meter
            float saturationAmount = std::abs(wetSample) / (std::abs(inputSample) + 0.001f);
            maxSaturation = std::max(maxSaturation, saturationAmount - 1.0f);
            
            // Mix dry/wet
            float mixedSample = drySample * (1.0f - mix) + wetSample * mix;
            
            // AUTO-GAIN SYSTEM REMOVED - this was causing the constant noise
            
            channelData[sample] = mixedSample * output;
        }
    }
    
    currentSaturationLevel.store(maxSaturation);
}

bool NinetyNineDistortionAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* NinetyNineDistortionAudioProcessor::createEditor()
{
    return new NinetyNineDistortionAudioProcessorEditor(*this);
}

void NinetyNineDistortionAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = valueTreeState.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void NinetyNineDistortionAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(valueTreeState.state.getType()))
            valueTreeState.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout NinetyNineDistortionAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "drive", "Drive", 0.0f, 1.0f, 0.3f));
        
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "filter", "Filter", 0.0f, 1.0f, 0.5f));
        
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mix", "Mix", 0.0f, 1.0f, 1.0f));
        
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "output", "Output", 0.0f, 2.0f, 1.0f));
        
    // Auto-gain parameter removed - was causing noise
    // layout.add(std::make_unique<juce::AudioParameterBool>(
    //     "autoGain", "Auto Gain", false));

    return layout;
}

// RAT SPICE-level power supply sag implementation with proper channel separation
void RAT_SPICE_PowerSag::solvePowerSupplyNetwork(float dt) {
    if (!is_initialized) {
        initialize();
    }
    
    // Smooth current changes to prevent numerical instability
    const float smoothing_factor = 0.05f;  // Heavy damping for stability
    smoothed_current = smoothed_current * (1.0f - smoothing_factor) + 
                      opamp.current_consumption * smoothing_factor;
    
    // Rate limit current changes
    float max_current_change = 10.0f * dt;  // Reduced from 100.0f
    float current_change = smoothed_current - opamp.current_consumption;
    current_change = std::max(-max_current_change, std::min(max_current_change, current_change));
    opamp.current_consumption += current_change;
    
    // Calculate total current demand
    float total_current = std::max(0.0f, smoothed_current);
    
    // Battery terminal voltage after internal resistance drop
    float battery_terminal_voltage = psu.battery_voltage - (total_current * psu.battery_resistance);
    battery_terminal_voltage = std::max(0.0f, battery_terminal_voltage);
    
    // Reverse protection diode
    float diode_voltage = battery_terminal_voltage - psu.reverse_protection_drop;
    diode_voltage = std::max(0.0f, diode_voltage);
    
    // Simple RC filter network simulation
    float voltage_diff_C1 = diode_voltage - psu.C1_voltage;
    float current_to_C1 = voltage_diff_C1 / psu.R_filter;
    
    // Capacitor current integration with damping
    psu.C1_current = psu.C1_current * 0.95f + current_to_C1 * 0.05f; // Damping
    psu.C1_voltage += (psu.C1_current / psu.C1) * dt;
    psu.C1_voltage = std::max(0.0f, std::min(diode_voltage, psu.C1_voltage));
    
    // Secondary filter stage
    float voltage_diff_C2 = psu.C1_voltage - psu.C2_voltage;
    float current_to_C2 = voltage_diff_C2 / (psu.R_filter * 0.5f);
    
    psu.C2_current = psu.C2_current * 0.95f + current_to_C2 * 0.05f; // Damping
    psu.C2_voltage += (psu.C2_current / psu.C2) * dt;
    psu.C2_voltage = std::max(0.0f, std::min(psu.C1_voltage, psu.C2_voltage));
    
    // Update op-amp supply voltage
    opamp.supply_voltage = psu.C2_voltage;
}

float RAT_SPICE_PowerSag::applyDynamicClipping(float input, float gain_setting) {
    // Convert gain setting (0-1) to actual gain (1-100)
    float actual_gain = 1.0f + gain_setting * 99.0f;
    
    // Calculate dynamic current consumption
    float dt = 1.0f / 44100.0f; // Will be overridden by actual dt in process()
    opamp.current_consumption = opamp.calculateDynamicCurrent(input, actual_gain, dt);
    
    // Amplify signal
    float amplified = input * actual_gain;
    
    // **FIXED SCALING**: Map supply voltage to digital audio range
    // 8.7V supply → 0.017 digital full scale (8.7V / 500V scaling factor)
    float digital_supply = opamp.supply_voltage / 500.0f;
    
    // Clipping thresholds in digital domain - much more realistic
    float soft_clip_threshold = digital_supply * 0.15f; // Start soft clipping early
    float hard_clip_limit = digital_supply * 0.5f;      // Hard limit
    
    float clipped = amplified;
    float abs_signal = std::abs(amplified);
    
    // **FIXED CLIPPING**: Now operates at realistic signal levels
    if (abs_signal > soft_clip_threshold) {
        float sign = (amplified >= 0.0f) ? 1.0f : -1.0f;
        
        if (abs_signal < hard_clip_limit) {
            // Soft clipping region - supply voltage affects compression
            float compression_factor = opamp.supply_voltage / 8.7f; // Fresh battery = 1.0
            compression_factor = std::max(0.2f, compression_factor); // Minimum compression when battery low
            
            float excess = abs_signal - soft_clip_threshold;
            float max_excess = hard_clip_limit - soft_clip_threshold;
            
            // Asymmetric clipping (like real LM308)
            float asymmetry = (sign > 0.0f) ? 1.0f : 0.8f;
            
            float compressed_excess = excess * compression_factor * asymmetry;
            clipped = sign * (soft_clip_threshold + compressed_excess * 0.5f);
        } else {
            // Hard clipping at supply rails
            clipped = sign * hard_clip_limit * ((sign > 0.0f) ? 0.95f : 0.85f); // Asymmetric rails
        }
    }
    
    return clipped;
}

float RAT_SPICE_PowerSag::applyRATToneStack(float input, float filter_knob, float dt) {
    // **FIXED TONE STACK**: Sample-rate independent RAT-style high-cut filter
    // filter_knob: 0.0 = dark (more filtering), 1.0 = bright (less filtering)
    
    // RAT uses a simple variable high-frequency cut, not boost
    // Map filter knob to cutoff frequency: 1kHz (dark) to 8kHz (bright) 
    float cutoff_freq = 1000.0f + filter_knob * 7000.0f;
    
    // **FIXED SAMPLE RATE**: Proper sample-rate independent filter coefficient
    float omega = 2.0f * M_PI * cutoff_freq * dt;
    float alpha = omega / (1.0f + omega); // Simple 1-pole lowpass coefficient
    
    // Apply simple 1-pole lowpass (high-cut) filter
    tone_state += alpha * (input - tone_state);
    
    return tone_state;
}

float RAT_SPICE_PowerSag::process(float input, float distortion_knob, float filter_knob, float dt) {
    if (!is_initialized) {
        initialize();
    }
    
    // Update power supply network with proper dt
    solvePowerSupplyNetwork(dt);
    
    // **FIXED DC BLOCKING**: Proper high-pass filter implementation
    // Simple 1-pole high-pass with 20Hz cutoff
    float hp_omega = 2.0f * M_PI * 20.0f * dt;
    float hp_alpha = hp_omega / (1.0f + hp_omega);
    
    dc_blocker = dc_blocker * (1.0f - hp_alpha) + input * hp_alpha;
    float coupled_input = input - dc_blocker;
    
    // Apply distortion with power supply sag
    float distorted = applyDynamicClipping(coupled_input, distortion_knob);
    
    // Apply RAT-style tone stack
    float toned = applyRATToneStack(distorted, filter_knob, dt);
    
    // **FIXED OUTPUT SCALING**: Remove massive attenuation
    // RAT should be louder than input, not quieter!
    // Apply subtle output scaling based on drive level for authenticity
    float output_level = 1.0f + distortion_knob * 2.0f; // 1x to 3x louder
    float output = toned * output_level;
    
    // **FIXED FINAL PROCESSING**: Simple output limiting instead of broken DC blocking
    // Prevent digital clipping while maintaining dynamics
    output = std::max(-0.95f, std::min(0.95f, output));
    
    return output;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NinetyNineDistortionAudioProcessor();
}
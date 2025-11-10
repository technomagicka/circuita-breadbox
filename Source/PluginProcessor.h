#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>

// RAT SPICE-level power supply sag modeling with proper channel separation
struct RAT_SPICE_PowerSag {
    // POWER SUPPLY NETWORK
    struct PowerSupply {
        float battery_voltage = 9.0f;          // Fresh 9V battery
        float battery_resistance = 2.0f;       // Internal resistance (Ω)
        float reverse_protection_drop = 0.3f;  // Diode voltage drop
        
        // Filter network (critical for sag behavior)
        float C1 = 470e-6f;    // Main filter cap
        float C2 = 47e-6f;     // Secondary filter  
        float R_filter = 10.0f; // Filter resistance
        
        // Capacitor state variables
        float C1_voltage = 8.7f;  // Battery minus diode
        float C2_voltage = 8.7f;
        float C1_current = 0.0f;
        float C2_current = 0.0f;
    } psu;
    
    // OP-AMP POWER CONSUMPTION MODEL
    struct LM308_PowerModel {
        float quiescent_current = 0.8e-3f;    // 0.8mA idle current
        float supply_voltage = 8.7f;          // Current rail voltage
        float current_consumption = 0.0f;      // Dynamic current draw
        float last_output_voltage = 0.0f;     // For slew rate calculation
        
        float calculateDynamicCurrent(float input_signal, float gain, float dt) {
            // Higher gain = more current consumption
            float signal_dependent = std::abs(input_signal) * gain * 0.5e-3f;
            
            // Op-amp works harder at higher output voltages
            float output_voltage = input_signal * gain;
            float output_current = std::abs(output_voltage) / 10000.0f; // Output loading
            
            // Slew rate limiting increases current draw
            float slew_rate = std::abs(output_voltage - last_output_voltage) / dt;
            float slew_current = std::min(slew_rate * 1e-6f, 2e-3f); // Max 2mA
            last_output_voltage = output_voltage;
            
            return quiescent_current + signal_dependent + output_current + slew_current;
        }
    } opamp;
    
    // State variables
    float tone_state = 0.0f;
    float dc_blocker = 0.0f;
    bool is_initialized = false;
    float prev_input = 0.0f;
    float smoothed_current = 0.0f;
    float last_process_output = 0.0f;
    
    void initialize() {
        // Initialize capacitors to steady-state values
        float steady_state_voltage = psu.battery_voltage - psu.reverse_protection_drop;
        psu.C1_voltage = steady_state_voltage;
        psu.C2_voltage = steady_state_voltage;
        opamp.supply_voltage = steady_state_voltage;
        opamp.current_consumption = opamp.quiescent_current;
        
        // Initialize state variables
        tone_state = 0.0f;
        dc_blocker = 0.0f;
        prev_input = 0.0f;
        smoothed_current = opamp.quiescent_current;
        last_process_output = 0.0f;
        opamp.last_output_voltage = 0.0f;
        is_initialized = true;
    }
    
    void reset() {
        is_initialized = false;
        tone_state = 0.0f;
        dc_blocker = 0.0f;
        prev_input = 0.0f;
        smoothed_current = 0.0f;
        last_process_output = 0.0f;
        opamp.last_output_voltage = 0.0f;
    }
    
    void solvePowerSupplyNetwork(float dt);
    float applyDynamicClipping(float input, float gain_setting);
    float applyRATToneStack(float input, float filter_knob, float dt);
    float process(float input, float distortion_knob, float filter_knob, float dt);
};

class SimpleSPICEDistortion
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        sampleRate = spec.sampleRate;
        // Reset separate SPICE instances for each channel
        for (int ch = 0; ch < 2; ++ch) {
            ratCircuit[ch].reset();
        }
    }
    
    float processSample(float inputSample, float drive, float filter, int channel) {
        float dt = 1.0f / static_cast<float>(sampleRate);
        return ratCircuit[channel].process(inputSample, drive, filter, dt);
    }
    
private:
    RAT_SPICE_PowerSag ratCircuit[2];  // Separate SPICE instances per channel
    double sampleRate = 44100.0;
};

class NinetyNineDistortionAudioProcessor : public juce::AudioProcessor
{
public:
    NinetyNineDistortionAudioProcessor();
    ~NinetyNineDistortionAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() { return valueTreeState; }

    enum ParameterID
    {
        driveParamID,
        filterParamID,
        mixParamID,
        outputParamID
        // autoGainParamID removed
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    float getCurrentSaturationLevel() const { return currentSaturationLevel.load(); }

private:
    juce::AudioProcessorValueTreeState valueTreeState;
    
    std::atomic<float>* driveParameter = nullptr;
    std::atomic<float>* filterParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    // autoGainParameter removed - was causing noise

    std::atomic<float> currentSaturationLevel { 0.0f };
    
    // DSP Components
    SimpleSPICEDistortion distortionProcessor;
    
    // Separate filters for each channel to prevent state corruption
    juce::dsp::IIR::Filter<float> preSaturationHighpass[2];
    
    // Auto-gain system removed - was causing constant digital noise
    
    // Sample rate
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NinetyNineDistortionAudioProcessor)
};
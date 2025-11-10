#pragma once

#include "ComponentLibrary.h"
#include <juce_dsp/juce_dsp.h>
#include <memory>

namespace Breadbox {

// Forward declarations
class CircuitStage;

// RAT circuit topology engine with ground-referenced diode clipping
class BreadboxEngine {
public:
    BreadboxEngine();
    ~BreadboxEngine();
    
    // Setup and configuration
    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();
    
    // Component selection (hot-swappable)
    void setOpAmp(const std::string& opampName);
    void setClippingDiode1(const std::string& diodeName); // Positive clipping
    void setClippingDiode2(const std::string& diodeName); // Negative clipping (can be different)
    void setCouplingCapacitor(const std::string& capacitorName);
    void setPowerSupply(const std::string& powerSupplyName);
    
    // Control parameters
    void setDriveAmount(float drive);    // 0.0 to 1.0
    void setToneControl(float tone);     // 0.0 to 1.0 
    void setOutputLevel(float output);   // 0.0 to 1.0
    
    // Processing
    float processSample(float inputSample, int channel);
    void processBlock(juce::dsp::AudioBlock<float>& block);
    
    // Circuit analysis (for visualization/metering)
    struct CircuitState {
        float input_voltage;
        float pre_gain_voltage;
        float post_gain_voltage;
        float clipping_amount;
        float post_tone_voltage;
        float output_voltage;
        float supply_voltage;
        float supply_current;
        bool clipping_positive;
        bool clipping_negative;
    };
    
    CircuitState getCircuitState(int channel) const;
    
    // Get component library for UI
    static ComponentLibrary& getComponentLibrary();
    
    // Get current component selections (for processor access)
    std::string getCurrentOpAmp() const;
    std::string getCurrentDiode1() const;
    std::string getCurrentDiode2() const; 
    std::string getCurrentCouplingCap() const;
    std::string getCurrentPowerSupply() const;
    
    // Denormal protection utility (public for circuit stages)
    static inline float killDenormals(float value) {
        // Use bit manipulation to detect and zero denormal numbers
        // Denormals have exponent = 0 and mantissa != 0
        const int32_t bits = *reinterpret_cast<const int32_t*>(&value);
        const int32_t exponent = bits & 0x7F800000;
        return (exponent == 0) ? 0.0f : value;
    }
    
    // Voltage-dependent capacitance calculation
    static inline float calculateVoltageDependentCapacitance(const Capacitor* cap, float voltage) {
        if (!cap) return 0.0f;
        
        // C(V) = C_nominal * (1 + voltage_coefficient * |V| / 1e6)
        // voltage_coefficient is in ppm/V, so divide by 1e6 to get fractional change
        float voltageEffect = cap->voltage_coefficient * std::abs(voltage) / 1e6f;
        float actualCapacitance = cap->nominal_capacitance * (1.0f + voltageEffect);
        
        // Ensure capacitance doesn't go negative or unreasonably high
        return std::max(actualCapacitance, cap->nominal_capacitance * 0.1f);
    }
    
private:
    // Circuit stages (RAT topology)
    std::unique_ptr<CircuitStage> inputBuffer;
    std::unique_ptr<CircuitStage> gainStage;
    std::unique_ptr<CircuitStage> clippingStage;
    std::unique_ptr<CircuitStage> toneStage;
    std::unique_ptr<CircuitStage> outputStage;
    
    // Selected components
    const OpAmp* selectedOpAmp;
    const Diode* selectedDiode1; // Positive rail clipping
    const Diode* selectedDiode2; // Negative rail clipping
    const Capacitor* selectedCoupling;
    const PowerSupply* selectedPowerSupply;
    
    // Circuit state per channel
    static constexpr int MAX_CHANNELS = 2;
    CircuitState circuitState[MAX_CHANNELS];
    
    // Control values
    float driveAmount;
    float toneControl;
    float outputLevel;
    
    // Current component names for UI access
    std::string currentOpAmp;
    std::string currentDiode1;
    std::string currentDiode2;
    std::string currentCouplingCap;
    std::string currentPowerSupply;
    
    // DSP state
    double sampleRate;
    float dt; // Sample period
    
    // Oversampling for high-quality processing
    static constexpr int OVERSAMPLING_FACTOR = 8; // 8x oversampling (e.g., 48kHz -> 384kHz)
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    
    // Component library instance
    static std::unique_ptr<ComponentLibrary> componentLibrary;
    
    // Private methods
    void initializeDefaultComponents();
    void updateCircuitParameters();
    
    // DC management
    void applyStateLeakage(float dt);
};

// Base class for circuit stages
class CircuitStage {
public:
    CircuitStage() = default;
    virtual ~CircuitStage() = default;
    
    virtual void prepare(double sampleRate, int maxChannels) = 0;
    virtual void reset() = 0;
    virtual float process(float input, int channel, float dt) = 0;
    
    // Component-aware processing
    virtual void setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                              const Capacitor* coupling, const PowerSupply* power) {}
    virtual void setParameters(float param1, float param2 = 0.0f, float param3 = 0.0f) {}
};

// Input buffer stage - impedance conversion and coupling
class InputBufferStage : public CircuitStage {
public:
    void prepare(double sampleRate, int maxChannels) override;
    void reset() override;
    float process(float input, int channel, float dt) override;
    void setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                      const Capacitor* coupling, const PowerSupply* power) override;
    
private:
    const Capacitor* couplingCap = nullptr;
    const OpAmp* bufferOpAmp = nullptr;
    
    // DC blocking filter state per channel
    float dcBlockerState[2] = {0.0f, 0.0f};
    
    // Input impedance simulation
    float inputLoadingFilter[2] = {0.0f, 0.0f};
};

// Gain stage - non-inverting op-amp with variable gain
class GainStage : public CircuitStage {
public:
    void prepare(double sampleRate, int maxChannels) override;
    void reset() override;
    float process(float input, int channel, float dt) override;
    void setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                      const Capacitor* coupling, const PowerSupply* power) override;
    void setParameters(float driveAmount, float param2 = 0.0f, float param3 = 0.0f) override;
    
private:
    const OpAmp* opAmp = nullptr;
    const PowerSupply* powerSupply = nullptr;
    float gain = 1.0f;
    float driveAmount = 0.3f;
    
    // Op-amp modeling state per channel
    float lastOutput[2] = {0.0f, 0.0f};
    float currentConsumption[2] = {0.0f, 0.0f};
    float thermalState[2] = {25.0f, 25.0f}; // Temperature in °C
    
    // Gain-bandwidth product modeling (frequency-dependent gain)
    float gbpFilterState[2] = {0.0f, 0.0f}; // First-order low-pass filter state
    double currentSampleRate = 48000.0;
    
    // Slew rate limiting
    void applySlewRateLimit(float& output, int channel, float dt);
    
    // Gain-bandwidth product frequency response
    float applyGainBandwidthLimit(float input, int channel, float currentGain);
    
    // Op-amp specific distortion characteristics
    float applyOpAmpCharacteristics(float input, int channel);
    
    // Power consumption modeling
    void updatePowerConsumption(float input, float output, int channel, float dt);
};

// Clipping stage - ground-referenced diode clipping (RAT style)
class ClippingStage : public CircuitStage {
public:
    void prepare(double sampleRate, int maxChannels) override;
    void reset() override;
    float process(float input, int channel, float dt) override;
    void setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                      const Capacitor* coupling, const PowerSupply* power) override;
    
private:
    const Diode* positiveDiode = nullptr;  // Clips positive peaks
    const Diode* negativeDiode = nullptr;  // Clips negative peaks
    const PowerSupply* powerSupply = nullptr; // Affects clipping thresholds
    
    // Diode modeling state per channel
    float diodeTemp[2] = {25.0f, 25.0f};
    float diode1State[2] = {0.0f, 0.0f}; // For junction capacitance modeling
    float diode2State[2] = {0.0f, 0.0f};
    
    // Numerical artifact detection and cleanup
    float lastGoodOutput[2] = {0.0f, 0.0f};   // Last clean solver output
    float lastInput[2] = {0.0f, 0.0f};         // Previous input for change detection
    float secondLastInput[2] = {0.0f, 0.0f};   // For high-frequency detection
    
    // SPICE-level diode modeling
    float solveDiodeCurrent(float voltage, const Diode* diode, int channel);
    float calculateDiodeConductance(float voltage, const Diode* diode, int channel);
    
    // Double precision versions for critical calculations
    double solveDiodeCurrentDouble(double voltage, const Diode* diode);
    double calculateDiodeConductanceDouble(double voltage, const Diode* diode);
    
    // Temperature modeling for diodes
    void updateDiodeTemperature(float current, int channel, float dt);
};

// Active tone stage - shelving filters (RAT style)
class ToneStage : public CircuitStage {
public:
    void prepare(double sampleRate, int maxChannels) override;
    void reset() override;
    float process(float input, int channel, float dt) override;
    void setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                      const Capacitor* coupling, const PowerSupply* power) override;
    void setParameters(float toneControl, float param2 = 0.0f, float param3 = 0.0f) override;
    
private:
    const OpAmp* toneOpAmp = nullptr;
    float toneAmount = 0.5f;
    double currentSampleRate = 48000.0; // Store sample rate for filter updates
    
    // Biquad filters for active tone control
    juce::dsp::IIR::Filter<float> lowShelfFilter[2];
    juce::dsp::IIR::Filter<float> highShelfFilter[2];
    
    // Post-clipping low-pass filter to remove harsh highs (RC filter simulation)
    juce::dsp::IIR::Filter<float> postClippingFilter[2];
    
    // Filter coefficient calculation
    void updateToneFilters(double sampleRate);
};

// Output buffer stage - low impedance drive
class OutputStage : public CircuitStage {
public:
    void prepare(double sampleRate, int maxChannels) override;
    void reset() override;
    float process(float input, int channel, float dt) override;
    void setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                      const Capacitor* coupling, const PowerSupply* power) override;
    void setParameters(float outputLevel, float param2 = 0.0f, float param3 = 0.0f) override;
    
private:
    const OpAmp* outputOpAmp = nullptr;
    const Capacitor* outputCoupling = nullptr;
    float level = 0.7f;
    
    // Output coupling and DC blocking
    float outputDcBlocker[2] = {0.0f, 0.0f};
    
    // Output impedance simulation
    float outputFilter[2] = {0.0f, 0.0f};
};

} // namespace Breadbox
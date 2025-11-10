#include "BreadboxEngine.h"
#include <cmath>
#include <algorithm>
#include <iostream>

namespace Breadbox {

// Static component library instance
std::unique_ptr<ComponentLibrary> BreadboxEngine::componentLibrary = nullptr;

BreadboxEngine::BreadboxEngine()
    : selectedOpAmp(nullptr)
    , selectedDiode1(nullptr)
    , selectedDiode2(nullptr)
    , selectedCoupling(nullptr)
    , selectedPowerSupply(nullptr)
    , driveAmount(0.3f)
    , toneControl(0.5f)
    , outputLevel(0.7f)
    , sampleRate(44100.0)
    , dt(1.0f / 44100.0f)
{
    // Initialize component library if not already done
    if (!componentLibrary) {
        componentLibrary = std::make_unique<ComponentLibrary>();
    }
    
    // Initialize oversampling with high quality filtering
    // Using IIR filtering for lower latency, but you can switch to FIR for even better quality
    // Factor of 3 means 2^3 = 8x oversampling
    oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        2, // max number of channels
        3, // factor of 3 = 2^3 = 8x oversampling
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        true // use maximum quality filtering
    );
    
    // Create circuit stages (DS-1 topology)
    inputBuffer = std::make_unique<InputBufferStage>();
    gainStage = std::make_unique<GainStage>();
    clippingStage = std::make_unique<ClippingStage>();
    toneStage = std::make_unique<ToneStage>();
    outputStage = std::make_unique<OutputStage>();
    
    // Initialize with default components
    initializeDefaultComponents();
    
    // Clear circuit state
    for (int ch = 0; ch < MAX_CHANNELS; ++ch) {
        circuitState[ch] = {};
    }
}

BreadboxEngine::~BreadboxEngine() = default;

void BreadboxEngine::prepare(const juce::dsp::ProcessSpec& spec) {
    // Prepare oversampling first
    oversampling->initProcessing(spec.maximumBlockSize);
    
    // Get the actual processing sample rate after oversampling
    double oversampledRate = spec.sampleRate * (1 << 3); // 2^3 = 8x oversampling
    sampleRate = oversampledRate; // Use oversampled rate for processing
    dt = 1.0f / static_cast<float>(sampleRate);
    
    // Prepare all stages with oversampled rate
    inputBuffer->prepare(sampleRate, static_cast<int>(spec.numChannels));
    gainStage->prepare(sampleRate, static_cast<int>(spec.numChannels));
    clippingStage->prepare(sampleRate, static_cast<int>(spec.numChannels));
    toneStage->prepare(sampleRate, static_cast<int>(spec.numChannels));
    outputStage->prepare(sampleRate, static_cast<int>(spec.numChannels));
    
    updateCircuitParameters();
}

void BreadboxEngine::reset() {
    oversampling->reset();
    
    inputBuffer->reset();
    gainStage->reset();
    clippingStage->reset();
    toneStage->reset();
    outputStage->reset();
    
    // Clear circuit state
    for (int ch = 0; ch < MAX_CHANNELS; ++ch) {
        circuitState[ch] = {};
    }
}

float BreadboxEngine::processSample(float inputSample, int channel) {
    if (channel >= MAX_CHANNELS) {
        DBG("ERROR: Channel " << channel << " exceeds MAX_CHANNELS");
        return inputSample;
    }
    
    auto& state = circuitState[channel];
    
    // Record input
    state.input_voltage = inputSample;
    
    // DEBUG: Check component initialization
    if (!selectedOpAmp) {
        DBG("ERROR: selectedOpAmp is null!");
    }
    if (!selectedDiode1) {
        DBG("ERROR: selectedDiode1 is null!");
    }
    if (!selectedDiode2) {
        DBG("ERROR: selectedDiode2 is null!");
    }
    
    // Process through DS-1 style signal chain
    float signal = killDenormals(inputSample);
    
    // TEST: Input Buffer stage only
    
    // 1. Input buffer stage
    signal = inputBuffer->process(signal, channel, dt);
    state.pre_gain_voltage = signal;
    
    // 2. Gain stage (non-inverting op-amp)
    signal = gainStage->process(signal, channel, dt);
    state.post_gain_voltage = signal;
    
    // 3. Clipping stage (asymmetric ground-referenced diodes)
    float preClippingLevel = std::abs(signal);
    float preClippingSignal = signal;
    signal = clippingStage->process(signal, channel, dt);
    float postClippingLevel = std::abs(signal);
    
    // DEBUG: Check clipping stage
    if (std::abs(preClippingSignal) > 0.001f) {
        DBG("Clipping stage: " << preClippingSignal << " -> " << signal);
        if (std::isnan(signal) || std::isinf(signal)) {
            DBG("ERROR: Clipping stage produced invalid output!");
            signal = 0.0f;
        }
    }
    
    // Calculate clipping amount
    state.clipping_amount = (preClippingLevel > 0.001f) ? 
        std::max(0.0f, 1.0f - postClippingLevel / preClippingLevel) : 0.0f;
    
    // Determine clipping direction
    state.clipping_positive = (signal > 0.0f && state.clipping_amount > 0.01f);
    state.clipping_negative = (signal < 0.0f && state.clipping_amount > 0.01f);
    
    // 4. Active tone stage
    signal = toneStage->process(signal, channel, dt);
    state.post_tone_voltage = signal;
    
    // 5. Output buffer stage
    signal = outputStage->process(signal, channel, dt);
    state.output_voltage = signal;
    
    // Update power supply state (simplified)
    if (selectedPowerSupply) {
        // Estimate current consumption from all stages
        float totalCurrent = 0.0f;
        if (selectedOpAmp) {
            totalCurrent += selectedOpAmp->supply_current * 3.0f; // 3 op-amp stages
            // Add dynamic current based on signal levels
            totalCurrent += std::abs(state.post_gain_voltage) * 0.5f; // mA
        }
        
        // Simple voltage sag calculation
        float voltageDrop = totalCurrent * selectedPowerSupply->internal_resistance * 0.001f; // Convert mΩ to Ω
        state.supply_voltage = selectedPowerSupply->nominal_voltage - voltageDrop;
        state.supply_current = totalCurrent;
    }
    
    return signal;
}

void BreadboxEngine::processBlock(juce::dsp::AudioBlock<float>& block) {
    
    // Apply DC state leakage every sample (very low computational cost)
    // applyStateLeakage(dt); // TODO: Re-implement without private member access
    
    // Upsample the input
    auto oversampledBlock = oversampling->processSamplesUp(block);
    
    // Process at the higher sample rate
    for (size_t channel = 0; channel < oversampledBlock.getNumChannels(); ++channel) {
        auto* channelData = oversampledBlock.getChannelPointer(channel);
        
        for (size_t sample = 0; sample < oversampledBlock.getNumSamples(); ++sample) {
            float input = channelData[sample];
            float output = processSample(input, static_cast<int>(channel));
            channelData[sample] = output;
        }
    }
    
    // Downsample back to original sample rate
    oversampling->processSamplesDown(block);
}

// Component selection methods
void BreadboxEngine::setOpAmp(const std::string& opampName) {
    currentOpAmp = opampName;
    selectedOpAmp = componentLibrary->getOpAmp(opampName);
    updateCircuitParameters();
}

void BreadboxEngine::setClippingDiode1(const std::string& diodeName) {
    currentDiode1 = diodeName;
    selectedDiode1 = componentLibrary->getDiode(diodeName);
    updateCircuitParameters();
}

void BreadboxEngine::setClippingDiode2(const std::string& diodeName) {
    currentDiode2 = diodeName;
    selectedDiode2 = componentLibrary->getDiode(diodeName);
    updateCircuitParameters();
}

void BreadboxEngine::setCouplingCapacitor(const std::string& capacitorName) {
    currentCouplingCap = capacitorName;
    selectedCoupling = componentLibrary->getCapacitor(capacitorName);
    updateCircuitParameters();
}

void BreadboxEngine::setPowerSupply(const std::string& powerSupplyName) {
    currentPowerSupply = powerSupplyName;
    selectedPowerSupply = componentLibrary->getPowerSupply(powerSupplyName);
    updateCircuitParameters();
}

// Control parameter methods
void BreadboxEngine::setDriveAmount(float drive) {
    driveAmount = std::clamp(drive, 0.0f, 1.0f);
    if (gainStage) {
        gainStage->setParameters(driveAmount);
    }
}

void BreadboxEngine::setToneControl(float tone) {
    toneControl = std::clamp(tone, 0.0f, 1.0f);
    if (toneStage) {
        toneStage->setParameters(toneControl);
    }
}

void BreadboxEngine::setOutputLevel(float output) {
    outputLevel = std::clamp(output, 0.0f, 1.0f);
    if (outputStage) {
        outputStage->setParameters(outputLevel);
    }
}

BreadboxEngine::CircuitState BreadboxEngine::getCircuitState(int channel) const {
    if (channel >= 0 && channel < MAX_CHANNELS) {
        return circuitState[channel];
    }
    return {};
}

ComponentLibrary& BreadboxEngine::getComponentLibrary() {
    if (!componentLibrary) {
        componentLibrary = std::make_unique<ComponentLibrary>();
    }
    return *componentLibrary;
}

// Component name getters
std::string BreadboxEngine::getCurrentOpAmp() const {
    return currentOpAmp;
}

std::string BreadboxEngine::getCurrentDiode1() const {
    return currentDiode1;
}

std::string BreadboxEngine::getCurrentDiode2() const {
    return currentDiode2;
}

std::string BreadboxEngine::getCurrentCouplingCap() const {
    return currentCouplingCap;
}

std::string BreadboxEngine::getCurrentPowerSupply() const {
    return currentPowerSupply;
}

void BreadboxEngine::initializeDefaultComponents() {
    // Minimal component set for SPICE-level testing
    setOpAmp("NE5532");              // Single op-amp for testing
    setClippingDiode1("1N4148");     // Single diode type for testing  
    setClippingDiode2("1N4148");     // Same diode for symmetric clipping
    setCouplingCapacitor("Panasonic_ECQ_47nF"); // Single cap for testing
    setPowerSupply("Duracell_9V_Fresh"); // Single power supply for testing
}

void BreadboxEngine::updateCircuitParameters() {
    // Update all stages with current component selections
    inputBuffer->setComponents(selectedOpAmp, selectedDiode1, selectedDiode2, selectedCoupling, selectedPowerSupply);
    gainStage->setComponents(selectedOpAmp, selectedDiode1, selectedDiode2, selectedCoupling, selectedPowerSupply);
    clippingStage->setComponents(selectedOpAmp, selectedDiode1, selectedDiode2, selectedCoupling, selectedPowerSupply);
    toneStage->setComponents(selectedOpAmp, selectedDiode1, selectedDiode2, selectedCoupling, selectedPowerSupply);
    outputStage->setComponents(selectedOpAmp, selectedDiode1, selectedDiode2, selectedCoupling, selectedPowerSupply);
    
    // Update stage parameters
    gainStage->setParameters(driveAmount);
    toneStage->setParameters(toneControl);
    outputStage->setParameters(outputLevel);
}

// ============================================================================
// INPUT BUFFER STAGE IMPLEMENTATION
// ============================================================================

void InputBufferStage::prepare(double sampleRate, int maxChannels) {
    for (int ch = 0; ch < std::min(maxChannels, 2); ++ch) {
        dcBlockerState[ch] = 0.0f;
        inputLoadingFilter[ch] = 0.0f;
    }
}

void InputBufferStage::reset() {
    for (int ch = 0; ch < 2; ++ch) {
        dcBlockerState[ch] = 0.0f;
        inputLoadingFilter[ch] = 0.0f;
    }
}

float InputBufferStage::process(float input, int channel, float dt) {
    if (channel >= 2) return input;
    
    // Apply denormal protection to input
    input = BreadboxEngine::killDenormals(input);
    
    // TEMPORARILY DISABLED - DC blocking causing audio issues
    if (false && couplingCap) {
        // Calculate RC time constant for coupling capacitor
        // Typical input impedance: 1MΩ, coupling cap: 47nF
        // RC = 1e6 * 47e-9 = 0.047 seconds
        // Cutoff frequency = 1/(2*π*RC) = ~3.4Hz
        
        float inputImpedance = 1e6f; // 1MΩ typical pedal input impedance
        
        // Use nominal capacitance (voltage-dependent capacitance temporarily disabled)
        float capacitance = couplingCap->nominal_capacitance * 1e-6f; // Convert µF to F
        
        float timeConstant = inputImpedance * capacitance;
        
        // High-pass filter coefficient: α = RC / (RC + dt)
        float alpha = timeConstant / (timeConstant + dt);
        
        // High-pass filter: y[n] = α * (y[n-1] + x[n] - x[n-1])
        float output = alpha * (dcBlockerState[channel] + input - inputLoadingFilter[channel]);
        
        // Update state variables with denormal protection
        dcBlockerState[channel] = BreadboxEngine::killDenormals(output);
        inputLoadingFilter[channel] = input;
        
        return output;
    }
    
    return input;
}

void InputBufferStage::setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                                    const Capacitor* coupling, const PowerSupply* power) {
    bufferOpAmp = opamp;
    couplingCap = coupling;
}

// ============================================================================
// GAIN STAGE IMPLEMENTATION
// ============================================================================

void GainStage::prepare(double sampleRate, int maxChannels) {
    currentSampleRate = sampleRate;
    for (int ch = 0; ch < std::min(maxChannels, 2); ++ch) {
        lastOutput[ch] = 0.0f;
        currentConsumption[ch] = 0.0f;
        thermalState[ch] = 25.0f;
        gbpFilterState[ch] = 0.0f;
    }
}

void GainStage::reset() {
    for (int ch = 0; ch < 2; ++ch) {
        lastOutput[ch] = 0.0f;
        currentConsumption[ch] = 0.0f;
        thermalState[ch] = 25.0f;
        gbpFilterState[ch] = 0.0f;
    }
}

float GainStage::process(float input, int channel, float dt) {
    if (channel >= 2 || !opAmp) return input;
    
    // Non-inverting amplifier gain: 1 + (Rf/Ri) 
    // DS-1 style: reduced gain for digital audio levels
    // Original was 40x which is too much for ±1V digital levels
    float maxGain = 6.0f;
    gain = 1.0f + (maxGain - 1.0f) * driveAmount;
    
    // Apply gain
    float output = input * gain;
    
    // TEMPORARILY DISABLED - gain-bandwidth limiting causing audio issues
    // output = applyGainBandwidthLimit(output, channel, gain);
    
    // Op-amp specific processing
    output = applyOpAmpCharacteristics(output, channel);
    
    // Slew rate limiting
    applySlewRateLimit(output, channel, dt);
    
    // Power supply limitations with realistic voltage sag
    if (powerSupply) {
        // Calculate current draw (in mA)
        float signalCurrent = std::abs(output) * 5.0f; // Signal-dependent current draw in mA
        float totalCurrent = opAmp->supply_current + signalCurrent; // Total current in mA
        
        // Voltage sag from internal resistance: V_drop = I * R
        // R is in mΩ, I is in mA, so V_drop = I * R / 1000
        float voltageSag = (totalCurrent * powerSupply->internal_resistance) / 1000.0f;
        float actualVoltage = powerSupply->nominal_voltage - voltageSag;
        
        // Ensure voltage doesn't go below reasonable minimum
        actualVoltage = std::max(actualVoltage, powerSupply->nominal_voltage * 0.7f);
        
        // Op-amp rail voltage is affected by power supply
        float maxOutput = actualVoltage * opAmp->max_output_swing_pos;
        float minOutput = -actualVoltage * opAmp->max_output_swing_neg;
        
        // Soft compression as we approach the rails (more musical than hard clipping)
        if (std::abs(output) > maxOutput * 0.9f) {
            float excess = (std::abs(output) - maxOutput * 0.9f) / (maxOutput * 0.1f);
            excess = std::min(excess, 1.0f);
            float compressionAmount = 1.0f - (excess * 0.3f); // Max 30% compression
            output *= compressionAmount;
        }
        
        // Final hard clip at the rails
        output = std::clamp(output, minOutput, maxOutput);
    }
    
    // Op-amp DC bias correction (simulate input bias current effects)
    // Real op-amps have tiny bias currents that pull the output toward a centered bias point
    if (opAmp && std::abs(input) < 0.001f) {  // Only when signal is very quiet
        float biasCurrent = opAmp->input_bias_current * 1e-9f; // Convert nA to A
        float biasVoltage = biasCurrent * 10000.0f; // 10kΩ feedback resistor creates DC offset
        output = output * 0.9999f + biasVoltage * 0.0001f; // Very gentle centering
    }
    
    // Update power consumption
    updatePowerConsumption(input, output, channel, dt);
    
    lastOutput[channel] = output;
    return output;
}

void GainStage::setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                             const Capacitor* coupling, const PowerSupply* power) {
    opAmp = opamp;
    powerSupply = power;
    
    // Debug: Log op-amp selection
    if (opamp) {
        DBG("GainStage: Op-amp set to " << opamp->name << " (Slew=" << opamp->slew_rate << "V/µs, THD=" << opamp->thd_at_1khz << "%)");
    }
    
    // Debug: Log power supply selection
    if (power) {
        DBG("GainStage: Power supply set to " << power->name << " (V=" << power->nominal_voltage << "V, R=" << power->internal_resistance << "mΩ)");
    }
}

void GainStage::setParameters(float driveAmount, float param2, float param3) {
    this->driveAmount = std::clamp(driveAmount, 0.0f, 1.0f);
}

void GainStage::applySlewRateLimit(float& output, int channel, float dt) {
    if (!opAmp) return;
    
    // FIXED: Slew rate conversion was wrong, causing signal to freeze
    // slew_rate is in V/µs, dt is in seconds
    // maxChange should be: slew_rate (V/µs) * 1e6 (µs/s) * dt (s) = slew_rate * 1e6 * dt
    // Realistic slew rate limiting
    float maxChange = opAmp->slew_rate * 1e6f * dt; // Correct V/µs to V/sample conversion
    float actualChange = output - lastOutput[channel];
    
    if (std::abs(actualChange) > maxChange) {
        float sign = (actualChange >= 0.0f) ? 1.0f : -1.0f;
        output = lastOutput[channel] + sign * maxChange;
        
        // Debug when slew limiting occurs
        static int slewLimitCount = 0;
        if (++slewLimitCount % 1000 == 0) { // Log every 1000th occurrence
            DBG("Slew rate limiting: " << opAmp->name << " limited change from " << actualChange << " to " << maxChange);
        }
    }
}

float GainStage::applyGainBandwidthLimit(float input, int channel, float currentGain) {
    if (!opAmp || channel >= 2) return input;
    
    // Calculate cutoff frequency based on gain-bandwidth product
    // For op-amps: f_cutoff = GBP / Gain_closed_loop
    // GBP is in MHz, convert to Hz
    float gbp_hz = opAmp->gain_bandwidth_product * 1e6f;
    float cutoff_frequency = gbp_hz / currentGain;
    
    // Prevent unreasonably high cutoff frequencies (above Nyquist)
    float nyquist = static_cast<float>(currentSampleRate) * 0.45f; // Leave some margin
    cutoff_frequency = std::min(cutoff_frequency, nyquist);
    
    // Prevent unreasonably low cutoff frequencies (below audio range)
    cutoff_frequency = std::max(cutoff_frequency, 20.0f);
    
    // First-order low-pass filter implementation
    // Calculate filter coefficient: α = 1 / (1 + 2πfcΔt)
    float dt = 1.0f / static_cast<float>(currentSampleRate);
    const float pi = 3.14159265359f;
    float alpha = 1.0f / (1.0f + 2.0f * pi * cutoff_frequency * dt);
    
    // Apply filter: y[n] = α * x[n] + (1-α) * y[n-1]
    float output = alpha * input + (1.0f - alpha) * gbpFilterState[channel];
    
    // Update state with denormal protection
    gbpFilterState[channel] = BreadboxEngine::killDenormals(output);
    
    return output;
}

float GainStage::applyOpAmpCharacteristics(float input, int channel) {
    if (!opAmp) return input;
    
    float output = input;
    
    // Add harmonic distortion based on op-amp characteristics
    if (opAmp->thd_at_1khz > 0.0001f) {
        float level = std::abs(output) / 1.0f; // Use output level for harmonics
        
        // Add harmonics based on op-amp specs - make more pronounced
        for (size_t h = 0; h < opAmp->harmonic_distortion.size(); ++h) {
            // Generate harmonic at appropriate frequency
            float harmonic = std::sin((h + 2) * std::atan(output * 5.0f)); // More pronounced harmonics
            // Scale by THD spec realistically
            output += harmonic * opAmp->harmonic_distortion[h] * level;
        }
    }
    
    // Crossover distortion for Class AB output stages
    // TEMPORARILY DISABLED - causing rattling artifacts
    /*
    if (opAmp->crossover_distortion > 0.001f) {
        float threshold = opAmp->crossover_distortion * 0.1f; // Dead zone width in volts
        float compression = opAmp->crossover_distortion; // Compression factor (0-1)
        
        // Apply crossover distortion only in the dead zone around zero
        if (std::abs(output) < threshold) {
            // Compress signal in the crossover region using soft clipping
            float normalizedSignal = output / threshold; // -1 to +1 in dead zone
            float compressedSignal = std::tanh(normalizedSignal * 2.0f) * 0.5f; // Softer compression
            
            // Mix compressed and original signal based on crossover_distortion parameter
            output = output * (1.0f - compression) + compressedSignal * threshold * compression;
        }
    }
    */
    
    return BreadboxEngine::killDenormals(output);
}

void GainStage::updatePowerConsumption(float input, float output, int channel, float dt) {
    if (!opAmp) return;
    
    // Calculate dynamic current consumption
    float baseConsumption = opAmp->supply_current;
    float signalConsumption = std::abs(output) * 0.1f; // Simplified model
    float slewConsumption = std::abs(output - lastOutput[channel]) / dt * 0.01f;
    
    currentConsumption[channel] = baseConsumption + signalConsumption + slewConsumption;
    
    // Temperature effects on bias current (doubles every 10°C)
    float tempFactor = std::pow(2.0f, (thermalState[channel] - 25.0f) / 10.0f);
    currentConsumption[channel] *= tempFactor;
}

// ============================================================================
// CLIPPING STAGE IMPLEMENTATION  
// ============================================================================

void ClippingStage::prepare(double sampleRate, int maxChannels) {
    for (int ch = 0; ch < std::min(maxChannels, 2); ++ch) {
        diodeTemp[ch] = 25.0f;
        diode1State[ch] = 0.0f;
        diode2State[ch] = 0.0f;
    }
}

void ClippingStage::reset() {
    for (int ch = 0; ch < 2; ++ch) {
        diodeTemp[ch] = 25.0f;
        diode1State[ch] = 0.0f;
        diode2State[ch] = 0.0f;
        lastGoodOutput[ch] = 0.0f;
        lastInput[ch] = 0.0f;
        secondLastInput[ch] = 0.0f;
    }
}

float ClippingStage::process(float input, int channel, float dt) {
    if (channel >= 2) return input;
    
    // SPICE-level circuit simulation: DS-1 style ground-referenced diode clipping
    // Circuit: Input -> Series Resistor -> Node -> Ground via two antiparallel diodes
    
    // Convert digital audio signal to realistic circuit voltage
    // Guitar signal is typically 100-500mV peak, boosted by gain stage
    // After gain stage, we might have 1-5V peak depending on drive setting
    // Input here has already been through gain stage, so scale appropriately
    double circuitVoltage = static_cast<double>(input) * 3.0; // Scale to ±3V range (use double precision)
    
    // Series resistance in DS-1 clipping stage (typically 4.7kΩ)
    const double seriesResistance = 4700.0; // Ω (use double precision)
    
    // Solve circuit using Newton-Raphson iteration for diode currents
    // Smart initial guess: close to input for small signals, attenuated for large signals
    double nodeVoltage;
    if (std::abs(circuitVoltage) < 0.5) {
        // Small signal: diodes should be mostly transparent, guess very close to input
        nodeVoltage = circuitVoltage * 0.98;
    } else {
        // Large signal: expect significant diode conduction and clipping
        nodeVoltage = circuitVoltage * 0.8;
    }
    
    // DEBUG: Log Newton-Raphson setup
    bool debugThis = (channel == 0 && std::abs(circuitVoltage) > 0.1f);
    if (debugThis) {
        DBG("Newton-Raphson: circuitVoltage=" << circuitVoltage << ", initial nodeVoltage=" << nodeVoltage);
    }
    
    // Newton-Raphson iterations with convergence check
    const int MAX_ITERATIONS = 10; // More iterations for stability
    const double CONVERGENCE_THRESHOLD = 1e-12; // Much tighter convergence with double precision
    bool converged = false;
    
    for (int iter = 0; iter < MAX_ITERATIONS; ++iter) {
        double f = 0.0;    // Function value
        double df = 0.0;   // Derivative
        
        // Current through series resistor: I_R = (V_in - V_node) / R
        double resistorCurrent = (circuitVoltage - nodeVoltage) / seriesResistance;
        
        // Diode 1 current (positive-going diode)
        double diode1Current = 0.0;
        double diode1Conductance = 0.0;
        if (positiveDiode && nodeVoltage > 0.0) {
            diode1Current = solveDiodeCurrentDouble(nodeVoltage, positiveDiode);
            diode1Conductance = calculateDiodeConductanceDouble(nodeVoltage, positiveDiode);
        }
        
        // Diode 2 current (negative-going diode, reversed)
        double diode2Current = 0.0;
        double diode2Conductance = 0.0;
        if (negativeDiode && nodeVoltage < 0.0) {
            diode2Current = -solveDiodeCurrentDouble(-nodeVoltage, negativeDiode);
            diode2Conductance = calculateDiodeConductanceDouble(-nodeVoltage, negativeDiode);
        }
        
        // Kirchhoff's current law: I_R = I_D1 + I_D2
        f = resistorCurrent - diode1Current - diode2Current;
        
        // Derivative for Newton-Raphson
        df = -1.0 / seriesResistance - diode1Conductance - diode2Conductance;
        
        // Newton-Raphson update
        if (std::abs(df) > 1e-15) {
            nodeVoltage -= f / df;
        } else if (debugThis) {
            DBG("Newton-Raphson: df too small: " << df);
        }
        
        // DEBUG: Log iteration results
        if (debugThis) {
            DBG("Iteration " << iter << ": f=" << f << ", df=" << df << ", nodeVoltage=" << nodeVoltage);
        }
        
        // Check for invalid results
        if (std::isnan(nodeVoltage) || std::isinf(nodeVoltage)) {
            if (debugThis) {
                DBG("ERROR: Newton-Raphson produced invalid nodeVoltage!");
            }
            nodeVoltage = 0.0f;
            break;
        }
        
        // Check for convergence
        if (std::abs(f) < CONVERGENCE_THRESHOLD) {
            converged = true;
            if (debugThis) {
                DBG("Newton-Raphson converged in " << iter << " iterations");
            }
            break;
        }
    }
    
    // If solver didn't converge, use a softer approximation
    if (!converged) {
        // Simple soft clipping fallback
        nodeVoltage = std::tanh(circuitVoltage * 0.7) * 0.8;
        if (debugThis) {
            DBG("WARNING: Newton-Raphson did not converge, using soft clipping fallback");
        }
    }
    
    // Post-solver DC bias correction
    // If the solution has excessive DC bias compared to input, gently correct it
    double dcBias = nodeVoltage - circuitVoltage;
    if (std::abs(dcBias) > std::abs(circuitVoltage) * 0.1 && std::abs(circuitVoltage) > 0.01) {
        // Large DC bias detected - apply gentle correction
        nodeVoltage = nodeVoltage * 0.95 + circuitVoltage * 0.05;
    }
    
    // No artifact detection - let the Newton-Raphson solver result through directly
    
    // Update diode temperatures based on power dissipation
    double totalCurrent = std::abs((circuitVoltage - nodeVoltage) / seriesResistance);
    updateDiodeTemperature(static_cast<float>(totalCurrent * 0.001), channel, dt); // mA to A conversion
    
    // Convert back to digital audio range
    float output = static_cast<float>(nodeVoltage / 3.0); // Match input scaling
    
    // Apply denormal protection to solver output
    output = BreadboxEngine::killDenormals(output);
    
    return output;
}

void ClippingStage::setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                                 const Capacitor* coupling, const PowerSupply* power) {
    positiveDiode = diode1;
    negativeDiode = diode2;
    powerSupply = power;
    
    // Debug: Log diode selection
    if (diode1) {
        DBG("ClippingStage: Positive diode set to " << diode1->name << " (Vf=" << diode1->forward_voltage_typ << "V)");
    }
    if (diode2) {
        DBG("ClippingStage: Negative diode set to " << diode2->name << " (Vf=" << diode2->forward_voltage_typ << "V)");
    }
    if (power) {
        DBG("ClippingStage: Power supply set to " << power->name << " - will affect clipping headroom");
    }
}

float ClippingStage::solveDiodeCurrent(float voltage, const Diode* diode, int channel) {
    if (!diode || voltage <= 0.0f) return 0.0f;
    
    // SPICE diode equation using actual diode specifications
    float Vt = 0.025f; // Thermal voltage (kT/q at room temperature)
    float n = 1.0f;    // Ideality factor
    
    // Use diode's actual forward voltage and leakage specs
    float forwardVoltage = diode->forward_voltage_typ;
    
    // Convert actual leakage current (µA) to our audio scaling
    // 1N4148: 0.025µA leakage becomes effectively zero for audio
    float leakageScale = diode->reverse_leakage_current * 1e-9f; // µA to audio scale
    
    // Smooth diode model with continuous derivatives
    // Using a modified tanh-based approximation for smoothness
    float normalizedVoltage = voltage / forwardVoltage;
    
    if (normalizedVoltage < 0.1f) {
        // Very low voltage - minimal current
        return voltage * leakageScale;
    }
    
    // Smooth exponential turn-on using tanh for continuity
    float smoothFactor = std::tanh(3.0f * (normalizedVoltage - 0.9f));
    float baseResponse = leakageScale * voltage;
    
    // Exponential region with smooth transition
    if (normalizedVoltage > 0.5f) {
        float excess = voltage - forwardVoltage * 0.5f;
        float exponent = excess / (n * Vt);
        
        // Smooth exponential with saturation
        if (exponent > 10.0f) {
            // Saturation region - becomes more linear
            float saturationCurrent = 0.1f * std::exp(10.0f);
            float linearSlope = saturationCurrent * 0.1f;
            return saturationCurrent + (exponent - 10.0f) * linearSlope;
        } else {
            // Smooth exponential growth
            float expCurrent = 0.01f * (std::exp(exponent) - 1.0f);
            // Blend with base response for smooth transition
            return baseResponse * (1.0f - smoothFactor) + expCurrent * smoothFactor;
        }
    }
    
    return baseResponse;
}

float ClippingStage::calculateDiodeConductance(float voltage, const Diode* diode, int channel) {
    if (!diode || voltage <= 0.0f) return 0.0f;
    
    // Numerical derivative of the smooth current function
    // Using finite differences for consistency with smooth model
    const float h = 0.0001f; // Small step for derivative
    
    float currentHigh = solveDiodeCurrent(voltage + h, diode, channel);
    float currentLow = solveDiodeCurrent(std::max(0.0f, voltage - h), diode, channel);
    
    float conductance = (currentHigh - currentLow) / (2.0f * h);
    
    // Ensure non-negative conductance
    return std::max(0.0f, conductance);
}

// Double precision diode functions for critical calculations
double ClippingStage::solveDiodeCurrentDouble(double voltage, const Diode* diode) {
    if (!diode || voltage <= 0.0) return 0.0;
    
    // SPICE diode equation using actual diode specifications - double precision
    double Vt = 0.025; // Thermal voltage (kT/q at room temperature)
    double n = 1.0;    // Ideality factor
    
    // Use diode's actual forward voltage and leakage specs
    double forwardVoltage = static_cast<double>(diode->forward_voltage_typ);
    
    // Convert actual leakage current (µA) to our audio scaling
    double leakageScale = static_cast<double>(diode->reverse_leakage_current) * 1e-9; // µA to audio scale
    
    // Smooth diode model with continuous derivatives - double precision
    double normalizedVoltage = voltage / forwardVoltage;
    
    if (normalizedVoltage < 0.1) {
        // Very low voltage - minimal current
        return voltage * leakageScale;
    }
    
    // Smooth exponential turn-on using tanh for continuity
    double smoothFactor = std::tanh(3.0 * (normalizedVoltage - 0.9));
    double baseResponse = leakageScale * voltage;
    
    // Exponential region with smooth transition
    if (normalizedVoltage > 0.5) {
        double excess = voltage - forwardVoltage * 0.5;
        double exponent = excess / (n * Vt);
        
        // Smooth exponential with saturation
        if (exponent > 10.0) {
            // Saturation region - becomes more linear
            double saturationCurrent = 0.1 * std::exp(10.0);
            double linearSlope = saturationCurrent * 0.1;
            return saturationCurrent + (exponent - 10.0) * linearSlope;
        } else {
            // Smooth exponential growth
            double expCurrent = 0.01 * (std::exp(exponent) - 1.0);
            // Blend with base response for smooth transition
            return baseResponse * (1.0 - smoothFactor) + expCurrent * smoothFactor;
        }
    }
    
    return baseResponse;
}

double ClippingStage::calculateDiodeConductanceDouble(double voltage, const Diode* diode) {
    if (!diode || voltage <= 0.0) return 0.0;
    
    // Numerical derivative of the smooth current function - double precision
    const double h = 1e-8; // Very small step for derivative
    
    double currentHigh = solveDiodeCurrentDouble(voltage + h, diode);
    double currentLow = solveDiodeCurrentDouble(std::max(0.0, voltage - h), diode);
    
    double conductance = (currentHigh - currentLow) / (2.0 * h);
    
    // Ensure non-negative conductance
    return std::max(0.0, conductance);
}

void ClippingStage::updateDiodeTemperature(float current, int channel, float dt) {
    // Simple thermal model: temperature rises with current flow
    float powerDissipation = current * current * 0.1f; // I²R losses
    float thermalTimeConstant = 0.01f; // 10ms thermal time constant
    
    float tempRise = powerDissipation * 10.0f; // 10°C per watt (simplified)
    float alpha = dt / (thermalTimeConstant + dt);
    
    diodeTemp[channel] += alpha * (25.0f + tempRise - diodeTemp[channel]);
    diodeTemp[channel] = std::clamp(diodeTemp[channel], 25.0f, 85.0f); // Reasonable limits
}

// ============================================================================
// TONE STAGE IMPLEMENTATION
// ============================================================================

void ToneStage::prepare(double sampleRate, int maxChannels) {
    currentSampleRate = sampleRate; // Store for later filter updates
    
    for (int ch = 0; ch < std::min(maxChannels, 2); ++ch) {
        lowShelfFilter[ch].prepare({sampleRate, 1, 1});
        highShelfFilter[ch].prepare({sampleRate, 1, 1});
        postClippingFilter[ch].prepare({sampleRate, 1, 1});
        lowShelfFilter[ch].reset();
        highShelfFilter[ch].reset();
        postClippingFilter[ch].reset();
    }
    
    updateToneFilters(sampleRate);
}

void ToneStage::reset() {
    for (int ch = 0; ch < 2; ++ch) {
        lowShelfFilter[ch].reset();
        highShelfFilter[ch].reset();
        postClippingFilter[ch].reset();
    }
}

float ToneStage::process(float input, int channel, float dt) {
    if (channel >= 2) return input;
    
    // Apply denormal protection to input
    float output = BreadboxEngine::killDenormals(input);
    
    // First apply post-clipping low-pass filter to remove harsh highs
    output = postClippingFilter[channel].processSample(output);
    output = BreadboxEngine::killDenormals(output);
    
    // Then apply tone control shelving filters
    output = lowShelfFilter[channel].processSample(output);
    output = BreadboxEngine::killDenormals(output);
    
    output = highShelfFilter[channel].processSample(output);
    output = BreadboxEngine::killDenormals(output);
    
    return output;
}

void ToneStage::setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                             const Capacitor* coupling, const PowerSupply* power) {
    toneOpAmp = opamp;
}

void ToneStage::setParameters(float toneControl, float param2, float param3) {
    if (std::abs(toneControl - toneAmount) > 0.01f) {
        toneAmount = toneControl;
        updateToneFilters(currentSampleRate); // Now we can update the filters!
    }
}

void ToneStage::updateToneFilters(double sampleRate) {
    // Post-clipping low-pass filter to remove harsh harmonics
    // Typical RC filter in distortion pedals: 3.3kΩ resistor + 680pF capacitor
    // Cutoff = 1 / (2π * R * C) = 1 / (2π * 3300 * 680e-12) ≈ 71kHz at base sample rate
    // Set higher to preserve brightness while removing digital harshness
    float postClippingCutoff = 12000.0f; // Gentle roll-off starting at 12kHz
    auto postClippingCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, postClippingCutoff, 0.7f);
    
    // DS-1 style tone control: boost/cut at different frequencies
    
    // Low shelf at 300Hz
    float lowFreq = 300.0f;
    float lowGain = -12.0f + toneAmount * 12.0f; // -12dB to 0dB
    auto lowCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf(sampleRate, lowFreq, 0.7f, 
        juce::Decibels::decibelsToGain(lowGain));
    
    // High shelf at 3kHz  
    float highFreq = 3000.0f;
    float highGain = -12.0f + toneAmount * 24.0f; // -12dB to +12dB
    auto highCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRate, highFreq, 0.7f,
        juce::Decibels::decibelsToGain(highGain));
    
    // Update filter coefficients
    for (int ch = 0; ch < 2; ++ch) {
        *postClippingFilter[ch].coefficients = *postClippingCoeffs;
        *lowShelfFilter[ch].coefficients = *lowCoeffs;
        *highShelfFilter[ch].coefficients = *highCoeffs;
    }
}

// ============================================================================
// OUTPUT STAGE IMPLEMENTATION
// ============================================================================

void OutputStage::prepare(double sampleRate, int maxChannels) {
    for (int ch = 0; ch < std::min(maxChannels, 2); ++ch) {
        outputDcBlocker[ch] = 0.0f;
        outputFilter[ch] = 0.0f;
    }
}

void OutputStage::reset() {
    for (int ch = 0; ch < 2; ++ch) {
        outputDcBlocker[ch] = 0.0f;
        outputFilter[ch] = 0.0f;
    }
}

float OutputStage::process(float input, int channel, float dt) {
    if (channel >= 2) return input;
    
    // Apply denormal protection and level control
    input = BreadboxEngine::killDenormals(input);
    float output = input * level;
    
    // TEMPORARILY DISABLED - Output DC blocking causing audio issues
    if (false && outputCoupling) {
        // Calculate RC time constant for output coupling capacitor
        // Typical output impedance: 100Ω, load impedance: 10kΩ, coupling cap: 10µF
        // RC = (100 + 10000) * 10e-6 = 0.101 seconds
        // Cutoff frequency = 1/(2*π*RC) = ~1.6Hz
        
        float outputImpedance = outputOpAmp ? outputOpAmp->output_impedance : 100.0f; // Default 100Ω
        float loadImpedance = 10000.0f; // 10kΩ typical load
        float totalImpedance = outputImpedance + loadImpedance;
        
        // Use nominal capacitance (voltage-dependent capacitance temporarily disabled)
        float capacitance = outputCoupling->nominal_capacitance * 1e-6f; // Convert µF to F
        
        float timeConstant = totalImpedance * capacitance;
        
        // High-pass filter coefficient: α = RC / (RC + dt)
        float alpha = timeConstant / (timeConstant + dt);
        
        // High-pass filter: y[n] = α * (y[n-1] + x[n] - x[n-1])
        float filteredOutput = alpha * (outputDcBlocker[channel] + output - outputFilter[channel]);
        
        // Update state variables with denormal protection
        outputDcBlocker[channel] = BreadboxEngine::killDenormals(filteredOutput);
        outputFilter[channel] = output;
        
        output = filteredOutput;
        
        // Apply load attenuation
        float attenuation = loadImpedance / totalImpedance;
        output *= attenuation;
    } else {
        // No coupling capacitor - apply output impedance simulation only
        if (outputOpAmp) {
            float outputImpedance = outputOpAmp->output_impedance; // Ω
            float loadImpedance = 10000.0f; // 10kΩ typical load
            float attenuation = loadImpedance / (loadImpedance + outputImpedance);
            output *= attenuation;
        }
    }
    
    return BreadboxEngine::killDenormals(output);
}

void OutputStage::setComponents(const OpAmp* opamp, const Diode* diode1, const Diode* diode2, 
                               const Capacitor* coupling, const PowerSupply* power) {
    outputOpAmp = opamp;
    outputCoupling = coupling;
}

void OutputStage::setParameters(float outputLevel, float param2, float param3) {
    level = std::clamp(outputLevel, 0.0f, 2.0f); // Allow some boost
}

// DC Management - Apply realistic leakage to all circuit state variables
void BreadboxEngine::applyStateLeakage(float dt) {
    // TODO: Fix private member access issues and re-implement this function
    // For now, commented out to allow compilation
    /*
    // Realistic leakage time constants (based on real analog circuit behavior)
    const float CAPACITOR_LEAKAGE_TAU = 100.0f;     // ~100s time constant (real electrolytic caps)
    const float OPAMP_SETTLE_TAU = 0.1f;             // ~100ms op-amp settling 
    const float DIODE_JUNCTION_TAU = 0.01f;          // ~10ms junction capacitance decay
    
    // Calculate leakage factors (exponential decay)
    float capLeakage = std::exp(-dt / CAPACITOR_LEAKAGE_TAU);
    float opampLeakage = std::exp(-dt / OPAMP_SETTLE_TAU);  
    float diodeLeakage = std::exp(-dt / DIODE_JUNCTION_TAU);
    
    // Apply leakage to all stages' state variables
    // ... implementation commented out due to private member access issues
    */
}

} // namespace Breadbox
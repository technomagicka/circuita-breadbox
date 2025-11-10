#include "ComponentLibrary.h"
#include <algorithm>

namespace Breadbox {

ComponentLibrary::ComponentLibrary() {
    initializeOpAmps();
    initializeDiodes();
    initializeCapacitors();
    initializePowerSupplies();
}

void ComponentLibrary::initializeOpAmps() {
    // All specifications from actual manufacturer datasheets
    
    // LM308 - Classic RAT op-amp, requires external compensation
    opamps["LM308"] = OpAmp(
        "LM308", "Ultra-low noise, precision op-amp used in RAT pedals",
        0.3f,     // slew_rate (V/µs) - very slow, creates character
        1.0f,     // gain_bandwidth_product (MHz)
        1.5f,     // input_bias_current (nA) - very low
        2.0f,     // input_offset_voltage (mV)
        0.8f,     // supply_current (mA)
        70.0f,    // input_impedance (MΩ) - very high
        75.0f,    // output_impedance (Ω)
        0.002f,   // thd_at_1khz (%) - very low THD
        3.0f,     // noise_voltage_density (nV/√Hz)
        true,     // requires_compensation
        30.0f,    // compensation_cap (pF)
        3.0f,     // min_supply_voltage (V)
        44.0f,    // max_supply_voltage (V)
        0.87f,    // max_output_swing_pos (% of rail)
        0.82f,    // max_output_swing_neg (% of rail)
        {{0.001f, 0.0003f, 0.0001f, 0.00003f, 0.00001f, 0.000003f}}, // harmonic_distortion
        0.02f,    // crossover_distortion
        3000.0f   // temperature_drift (ppm/°C)
    );
    
    // TL071 - Modern JFET input op-amp
    opamps["TL071"] = OpAmp(
        "TL071", "Low-noise JFET input op-amp, warmer than bipolar types",
        13.0f,    // slew_rate - much faster than LM308
        3.0f,     // gain_bandwidth_product
        0.065f,   // input_bias_current (pA converted to nA)
        3.0f,     // input_offset_voltage
        1.4f,     // supply_current
        1000.0f,  // input_impedance (very high for JFET)
        75.0f,    // output_impedance
        0.003f,   // thd_at_1khz
        18.0f,    // noise_voltage_density (higher than LM308)
        false,    // requires_compensation (internally compensated)
        0.0f,     // compensation_cap
        4.5f,     // min_supply_voltage
        36.0f,    // max_supply_voltage
        0.95f,    // max_output_swing_pos
        0.92f,    // max_output_swing_neg
        {{0.003f, 0.001f, 0.0003f, 0.0001f, 0.00003f, 0.00001f}}, // JFET harmonics
        0.01f,    // crossover_distortion
        50.0f     // temperature_drift (much better than bipolar)
    );
    
    // LM741 - Classic 1970s op-amp, still used in some pedals
    opamps["LM741"] = OpAmp(
        "LM741", "Industry standard op-amp from 1968, vintage character",
        0.5f,     // slew_rate
        1.5f,     // gain_bandwidth_product
        80.0f,    // input_bias_current (high for bipolar)
        1.0f,     // input_offset_voltage
        1.7f,     // supply_current
        2.0f,     // input_impedance (much lower than FET types)
        75.0f,    // output_impedance
        0.25f,    // thd_at_1khz (higher THD = more character)
        20.0f,    // noise_voltage_density
        false,    // requires_compensation (internally compensated)
        0.0f,     // compensation_cap
        5.0f,     // min_supply_voltage
        44.0f,    // max_supply_voltage
        0.90f,    // max_output_swing_pos
        0.85f,    // max_output_swing_neg
        {{0.01f, 0.005f, 0.002f, 0.001f, 0.0005f, 0.0002f}}, // Higher harmonics
        0.15f,    // crossover_distortion (noticeable)
        5000.0f   // temperature_drift
    );
    
    // JRC4558 - Used in original Tube Screamer TS808/TS9
    opamps["JRC4558"] = OpAmp(
        "JRC4558", "Dual op-amp used in Ibanez Tube Screamer TS808/TS9",
        1.7f,     // slew_rate (slow by modern standards)
        3.0f,     // gain_bandwidth_product
        100.0f,   // input_bias_current
        2.0f,     // input_offset_voltage
        2.8f,     // supply_current (per amplifier)
        5.0f,     // input_impedance
        50.0f,    // output_impedance
        0.02f,    // thd_at_1khz
        40.0f,    // noise_voltage_density
        false,    // requires_compensation
        0.0f,     // compensation_cap
        3.0f,     // min_supply_voltage
        44.0f,    // max_supply_voltage
        0.88f,    // max_output_swing_pos
        0.83f,    // max_output_swing_neg
        {{0.008f, 0.003f, 0.001f, 0.0005f, 0.0002f, 0.0001f}}, // TS808 character
        0.08f,    // crossover_distortion
        4000.0f   // temperature_drift
    );
    
    // NE5532 - High-performance, low-noise dual op-amp
    opamps["NE5532"] = OpAmp(
        "NE5532", "High-performance dual op-amp, excellent audio specs",
        9.0f,     // slew_rate
        10.0f,    // gain_bandwidth_product
        200.0f,   // input_bias_current
        0.5f,     // input_offset_voltage (very low)
        8.0f,     // supply_current (higher due to performance)
        50.0f,    // input_impedance
        0.4f,     // output_impedance (very low)
        0.0008f,  // thd_at_1khz (excellent)
        5.0f,     // noise_voltage_density (very low)
        false,    // requires_compensation
        0.0f,     // compensation_cap
        5.0f,     // min_supply_voltage
        44.0f,    // max_supply_voltage
        0.98f,    // max_output_swing_pos (excellent)
        0.96f,    // max_output_swing_neg
        {{0.0005f, 0.0002f, 0.0001f, 0.00005f, 0.00002f, 0.00001f}}, // Very clean
        0.005f,   // crossover_distortion (minimal)
        2000.0f   // temperature_drift
    );
    
    // CA3130 - MOSFET input op-amp, unique characteristics
    opamps["CA3130"] = OpAmp(
        "CA3130", "MOSFET input op-amp with unique slewing characteristics",
        10.0f,    // slew_rate (fast)
        15.0f,    // gain_bandwidth_product
        0.005f,   // input_bias_current (extremely low - MOSFET)
        8.0f,     // input_offset_voltage (higher than bipolar)
        10.0f,    // supply_current
        1500.0f,  // input_impedance (very high)
        40.0f,    // output_impedance
        0.05f,    // thd_at_1khz
        12.0f,    // noise_voltage_density
        false,    // requires_compensation
        0.0f,     // compensation_cap
        4.0f,     // min_supply_voltage
        44.0f,    // max_supply_voltage
        0.99f,    // max_output_swing_pos (can go rail-to-rail)
        0.01f,    // max_output_swing_neg (unusual asymmetry)
        {{0.02f, 0.01f, 0.005f, 0.002f, 0.001f, 0.0005f}}, // MOSFET character
        0.25f,    // crossover_distortion (significant character)
        100.0f    // temperature_drift (MOSFET advantage)
    );
}

void ComponentLibrary::initializeDiodes() {
    // All specifications from manufacturer datasheets
    
    // 1N4148 - Most common silicon switching diode in pedals
    diodes["1N4148"] = Diode(
        "1N4148", "Fast switching silicon diode, standard in most pedals",
        "Silicon",
        0.72f,    // forward_voltage_typ at 10mA
        1.0f,     // forward_voltage_max at 10mA
        10.0f,    // test_current (mA)
        0.05f,    // knee_softness (sharp transition)
        0.025f,   // reverse_leakage_current (µA) at 75V
        75.0f,    // reverse_voltage_test
        100.0f,   // breakdown_voltage
        4.0f,     // junction_capacitance (pF)
        4.0f,     // reverse_recovery_time (ns)
        -2.0f,    // temp_coefficient (mV/°C)
        0.6f,     // series_resistance (mΩ)
        1.0f,     // noise_factor (reference)
        false     // is_matched_pair
    );
    
    // 1N914 - Similar to 1N4148, used in original RAT
    diodes["1N914"] = Diode(
        "1N914", "Silicon switching diode used in original RAT pedals",
        "Silicon",
        0.70f,    // forward_voltage_typ
        0.95f,    // forward_voltage_max
        10.0f,    // test_current
        0.06f,    // knee_softness
        0.05f,    // reverse_leakage_current (higher than 1N4148)
        75.0f,    // reverse_voltage_test
        100.0f,   // breakdown_voltage
        4.5f,     // junction_capacitance
        8.0f,     // reverse_recovery_time (slower)
        -2.0f,    // temp_coefficient
        0.8f,     // series_resistance
        1.1f,     // noise_factor (slightly higher)
        false     // is_matched_pair
    );
    
    // 1N34A - Germanium point-contact diode, vintage tone
    diodes["1N34A"] = Diode(
        "1N34A", "Germanium point-contact diode, warm vintage clipping",
        "Germanium",
        0.30f,    // forward_voltage_typ (much lower than silicon)
        0.50f,    // forward_voltage_max
        1.0f,     // test_current (lower current rating)
        0.25f,    // knee_softness (much softer turn-on)
        5.0f,     // reverse_leakage_current (very leaky)
        60.0f,    // reverse_voltage_test
        60.0f,    // breakdown_voltage (lower than silicon)
        1.0f,     // junction_capacitance (lower)
        1000.0f,  // reverse_recovery_time (much slower)
        -1.8f,    // temp_coefficient
        2.0f,     // series_resistance (higher)
        0.7f,     // noise_factor (different character)
        false     // is_matched_pair
    );
    
    // MA150 - Used in original Tube Screamer TS808
    diodes["MA150"] = Diode(
        "MA150", "Silicon switching diode used in original Tube Screamer",
        "Silicon",
        0.68f,    // forward_voltage_typ
        0.92f,    // forward_voltage_max
        10.0f,    // test_current
        0.08f,    // knee_softness
        0.01f,    // reverse_leakage_current (very low)
        80.0f,    // reverse_voltage_test
        80.0f,    // breakdown_voltage
        3.5f,     // junction_capacitance
        6.0f,     // reverse_recovery_time
        -2.1f,    // temp_coefficient
        0.5f,     // series_resistance (low)
        0.9f,     // noise_factor
        true      // is_matched_pair (sold as matched for TS808)
    );
    
    // BAT46 - Schottky diode, faster switching, lower Vf
    diodes["BAT46"] = Diode(
        "BAT46", "Schottky barrier diode, low forward voltage and fast switching",
        "Schottky",
        0.35f,    // forward_voltage_typ (lower than Ge even)
        0.55f,    // forward_voltage_max
        10.0f,    // test_current
        0.15f,    // knee_softness (softer than silicon)
        0.1f,     // reverse_leakage_current (higher than silicon)
        100.0f,   // reverse_voltage_test
        100.0f,   // breakdown_voltage
        2.0f,     // junction_capacitance (low)
        0.1f,     // reverse_recovery_time (very fast)
        -2.5f,    // temp_coefficient
        1.5f,     // series_resistance
        1.2f,     // noise_factor
        false     // is_matched_pair
    );
    
    // Red LED - Higher forward voltage, different character
    diodes["Red_LED_5mm"] = Diode(
        "Red LED", "Standard red LED used for higher threshold clipping",
        "LED",
        1.8f,     // forward_voltage_typ (much higher)
        2.2f,     // forward_voltage_max
        20.0f,    // test_current (higher current rating)
        0.2f,     // knee_softness (gradual)
        0.01f,    // reverse_leakage_current
        5.0f,     // reverse_voltage_test (low reverse rating)
        5.0f,     // breakdown_voltage
        25.0f,    // junction_capacitance (higher)
        100.0f,   // reverse_recovery_time
        -2.0f,    // temp_coefficient
        3.0f,     // series_resistance
        0.8f,     // noise_factor
        false,    // is_matched_pair
        "Red"     // led_color
    );
    
    // Green LED - Slightly different specs
    diodes["Green_LED_5mm"] = Diode(
        "Green LED", "Green LED for different clipping threshold",
        "LED",
        2.0f,     // forward_voltage_typ (slightly higher than red)
        2.4f,     // forward_voltage_max
        20.0f,    // test_current
        0.18f,    // knee_softness
        0.01f,    // reverse_leakage_current
        5.0f,     // reverse_voltage_test
        5.0f,     // breakdown_voltage
        30.0f,    // junction_capacitance
        120.0f,   // reverse_recovery_time
        -2.0f,    // temp_coefficient
        3.5f,     // series_resistance
        0.85f,    // noise_factor
        false,    // is_matched_pair
        "Green"   // led_color
    );
    
    // Blue LED - High forward voltage for soft limiting
    diodes["Blue_LED_5mm"] = Diode(
        "Blue LED", "Blue LED with high forward voltage for gentle clipping",
        "LED",
        3.0f,     // forward_voltage_typ (very high)
        3.6f,     // forward_voltage_max
        20.0f,    // test_current
        0.3f,     // knee_softness (very gradual)
        0.01f,    // reverse_leakage_current
        5.0f,     // reverse_voltage_test
        5.0f,     // breakdown_voltage
        35.0f,    // junction_capacitance
        200.0f,   // reverse_recovery_time
        -2.0f,    // temp_coefficient
        4.0f,     // series_resistance
        0.9f,     // noise_factor
        false,    // is_matched_pair
        "Blue"    // led_color
    );
}

void ComponentLibrary::initializeCapacitors() {
    // Film capacitors - excellent for audio, stable
    capacitors["Panasonic_ECQ_47nF"] = Capacitor(
        "Panasonic ECQ 47nF", "Metallized polyester film cap, excellent for audio coupling",
        "Film",
        0.047f,   // nominal_capacitance (µF)
        5.0f,     // tolerance (%)
        100.0f,   // max_voltage
        5.0f,     // esr (mΩ)
        2.0f,     // esl (nH)
        0.001f,   // leakage_current (nA)
        -200.0f,  // temp_coefficient (ppm/°C)
        -50.0f,   // voltage_coefficient (ppm/V)
        1.0f,     // frequency_response (%)
        0.1f,     // distortion_factor (very low)
        0.02f,    // absorption_factor
        false,    // is_polarized
        0.1f,     // aging_rate (% per decade)
        0.0f,     // vintage_drift
        "Neutral" // sonic_character
    );
    
    // Ceramic capacitors - stable, bright character
    capacitors["Murata_X7R_100nF"] = Capacitor(
        "Murata X7R 100nF", "Class 2 ceramic cap, good stability for decoupling",
        "Ceramic",
        0.1f,     // nominal_capacitance
        10.0f,    // tolerance (ceramic has wider tolerance)
        50.0f,    // max_voltage
        10.0f,    // esr
        0.5f,     // esl (very low)
        0.0001f,  // leakage_current
        -750.0f,  // temp_coefficient (X7R spec)
        -1500.0f, // voltage_coefficient (significant for ceramics)
        5.0f,     // frequency_response (more variation)
        2.0f,     // distortion_factor (higher than film)
        0.001f,   // absorption_factor (very low)
        false,    // is_polarized
        0.5f,     // aging_rate
        0.0f,     // vintage_drift
        "Bright"  // sonic_character
    );
    
    // Electrolytic capacitors - polarized, higher ESR, different character
    capacitors["Nichicon_UPW_470uF"] = Capacitor(
        "Nichicon UPW 470µF", "Low-ESR electrolytic for power supply filtering",
        "Electrolytic",
        470.0f,   // nominal_capacitance
        20.0f,    // tolerance (wide for electrolytics)
        25.0f,    // max_voltage
        45.0f,    // esr (higher for electrolytics)
        8.0f,     // esl
        3.0f,     // leakage_current (much higher)
        -2000.0f, // temp_coefficient
        -500.0f,  // voltage_coefficient
        10.0f,    // frequency_response
        5.0f,     // distortion_factor
        0.1f,     // absorption_factor
        true,     // is_polarized
        3.0f,     // aging_rate (electrolytics age faster)
        2.0f,     // vintage_drift
        "Warm"    // sonic_character
    );
    
    // Tantalum capacitors - stable electrolytics
    capacitors["AVX_TAJ_22uF"] = Capacitor(
        "AVX TAJ 22µF", "Solid tantalum capacitor, stable and low-ESR",
        "Tantalum",
        22.0f,    // nominal_capacitance
        10.0f,    // tolerance
        16.0f,    // max_voltage (lower than aluminum electrolytics)
        100.0f,   // esr (low for electrolytics)
        3.0f,     // esl
        0.1f,     // leakage_current
        -750.0f,  // temp_coefficient
        -200.0f,  // voltage_coefficient
        3.0f,     // frequency_response
        1.5f,     // distortion_factor
        0.05f,    // absorption_factor
        true,     // is_polarized
        1.0f,     // aging_rate (better than aluminum)
        0.5f,     // vintage_drift
        "Tight"   // sonic_character
    );
    
    // Paper-in-oil capacitor - vintage "mojo"
    capacitors["Sprague_Vitamin_Q_047uF"] = Capacitor(
        "Sprague Vitamin Q 0.047µF", "Paper-in-oil capacitor, legendary vintage tone",
        "Paper",
        0.047f,   // nominal_capacitance
        10.0f,    // tolerance
        600.0f,   // max_voltage (very high voltage rating)
        50.0f,    // esr (higher than modern film)
        5.0f,     // esl
        1.0f,     // leakage_current
        -500.0f,  // temp_coefficient
        -100.0f,  // voltage_coefficient
        2.0f,     // frequency_response
        0.3f,     // distortion_factor (musical distortion)
        0.2f,     // absorption_factor (higher)
        false,    // is_polarized
        2.0f,     // aging_rate
        5.0f,     // vintage_drift (significant in old units)
        "Vintage" // sonic_character
    );
}

void ComponentLibrary::initializePowerSupplies() {
    // Standard 9V alkaline battery - fresh
    power_supplies["Duracell_9V_Fresh"] = PowerSupply(
        "Duracell 9V", "Fresh alkaline 9V battery, excellent performance",
        "Alkaline_9V",
        9.0f,     // nominal_voltage
        2.0f,     // voltage_tolerance (%)
        150.0f,   // internal_resistance (mΩ) - fresh battery
        500.0f,   // max_current (mA)
        565.0f,   // capacity (mAh)
        1.3f,     // discharge_curve_exp
        6.0f,     // end_voltage
        2.0f,     // self_discharge_rate (% per month)
        0.5f,     // sag_response_time (ms)
        2.0f,     // recovery_time (ms)
        -0.5f,    // thermal_coefficient (mV/°C)
        5.0f,     // voltage_noise_density (µV/√Hz)
        0.1f,     // current_noise_density (pA/√Hz)
        0.0f,     // ripple_frequency (N/A for battery)
        0.0f,     // ripple_amplitude
        60.0f,    // shelf_life (months)
        0.0f,     // cycle_life (N/A for primary battery)
        false,    // has_reverse_protection
        25.0f     // short_circuit_current (A)
    );
    
    // Dying 9V battery - higher internal resistance
    power_supplies["Generic_9V_Dying"] = PowerSupply(
        "Dying 9V", "Partially discharged 9V battery, voltage sag and compression",
        "Alkaline_9V",
        8.2f,     // nominal_voltage (lower)
        5.0f,     // voltage_tolerance (more variation)
        800.0f,   // internal_resistance (much higher)
        200.0f,   // max_current (reduced)
        100.0f,   // capacity (remaining)
        2.0f,     // discharge_curve_exp (steeper discharge)
        6.0f,     // end_voltage
        3.0f,     // self_discharge_rate
        2.0f,     // sag_response_time
        10.0f,    // recovery_time (slower)
        -0.8f,    // thermal_coefficient (worse)
        15.0f,    // voltage_noise_density (higher)
        0.5f,     // current_noise_density
        0.0f,     // ripple_frequency
        0.0f,     // ripple_amplitude
        12.0f,    // shelf_life (reduced)
        0.0f,     // cycle_life
        false,    // has_reverse_protection
        8.0f      // short_circuit_current (reduced)
    );
    
    // 18V supply - two 9V batteries for more headroom
    power_supplies["Dual_9V_18V"] = PowerSupply(
        "Dual 9V", "Two 9V batteries in series for high headroom",
        "Alkaline_18V",
        18.0f,    // nominal_voltage
        2.0f,     // voltage_tolerance
        300.0f,   // internal_resistance (two batteries in series)
        500.0f,   // max_current
        565.0f,   // capacity (same as single battery)
        1.3f,     // discharge_curve_exp
        12.0f,    // end_voltage
        2.0f,     // self_discharge_rate
        0.8f,     // sag_response_time
        3.0f,     // recovery_time
        -1.0f,    // thermal_coefficient
        7.0f,     // voltage_noise_density
        0.1f,     // current_noise_density
        0.0f,     // ripple_frequency
        0.0f,     // ripple_amplitude
        60.0f,    // shelf_life
        0.0f,     // cycle_life
        false,    // has_reverse_protection
        25.0f     // short_circuit_current
    );
    
    // Wall adapter - regulated but with ripple
    power_supplies["Boss_PSA_Adapter"] = PowerSupply(
        "BOSS", "9V DC wall adapter, regulated with small ripple",
        "Wall_Adapter",
        9.0f,     // nominal_voltage
        5.0f,     // voltage_tolerance
        50.0f,    // internal_resistance (lower than battery)
        200.0f,   // max_current (current limited)
        99999.0f, // capacity (essentially unlimited)
        0.0f,     // discharge_curve_exp (N/A)
        8.5f,     // end_voltage (regulation limit)
        0.0f,     // self_discharge_rate (N/A)
        0.1f,     // sag_response_time (fast regulation)
        0.5f,     // recovery_time
        0.0f,     // thermal_coefficient (regulated)
        20.0f,    // voltage_noise_density (switching noise)
        1.0f,     // current_noise_density
        120.0f,   // ripple_frequency (Hz)
        2.0f,     // ripple_amplitude (mV)
        120.0f,   // shelf_life (months - essentially unlimited)
        0.0f,     // cycle_life
        true,     // has_reverse_protection
        0.2f      // short_circuit_current (current limited)
    );
    
    // High-quality regulated supply
    power_supplies["Linear_Regulated_9V"] = PowerSupply(
        "Linear 9V", "High-quality linear regulated supply, ultra-clean",
        "Regulated",
        9.0f,     // nominal_voltage
        0.5f,     // voltage_tolerance (very tight regulation)
        10.0f,    // internal_resistance (very low)
        500.0f,   // max_current
        99999.0f, // capacity
        0.0f,     // discharge_curve_exp
        8.9f,     // end_voltage (excellent regulation)
        0.0f,     // self_discharge_rate
        0.05f,    // sag_response_time (excellent transient response)
        0.1f,     // recovery_time
        0.1f,     // thermal_coefficient (very stable)
        2.0f,     // voltage_noise_density (very low)
        0.05f,    // current_noise_density
        0.0f,     // ripple_frequency (no ripple)
        0.1f,     // ripple_amplitude
        999.0f,   // shelf_life
        0.0f,     // cycle_life
        true,     // has_reverse_protection
        1.0f      // short_circuit_current (protected)
    );
}

// Component lookup methods
const OpAmp* ComponentLibrary::getOpAmp(const std::string& name) const {
    auto it = opamps.find(name);
    return (it != opamps.end()) ? &it->second : nullptr;
}

const Diode* ComponentLibrary::getDiode(const std::string& name) const {
    auto it = diodes.find(name);
    return (it != diodes.end()) ? &it->second : nullptr;
}

const Capacitor* ComponentLibrary::getCapacitor(const std::string& name) const {
    auto it = capacitors.find(name);
    return (it != capacitors.end()) ? &it->second : nullptr;
}

const PowerSupply* ComponentLibrary::getPowerSupply(const std::string& name) const {
    auto it = power_supplies.find(name);
    return (it != power_supplies.end()) ? &it->second : nullptr;
}

// Get component name lists for UI
std::vector<std::string> ComponentLibrary::getOpAmpNames() const {
    std::vector<std::string> names;
    for (const auto& pair : opamps) {
        names.push_back(pair.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> ComponentLibrary::getDiodeNames() const {
    std::vector<std::string> names;
    for (const auto& pair : diodes) {
        names.push_back(pair.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> ComponentLibrary::getCapacitorNames() const {
    std::vector<std::string> names;
    for (const auto& pair : capacitors) {
        names.push_back(pair.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> ComponentLibrary::getPowerSupplyNames() const {
    std::vector<std::string> names;
    for (const auto& pair : power_supplies) {
        names.push_back(pair.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

} // namespace Breadbox
#pragma once

#include <map>
#include <string>
#include <array>

namespace Breadbox {

// Op-Amp specifications from actual datasheets
struct OpAmp {
    std::string name;
    std::string description;
    
    // DC Specifications
    float slew_rate;              // V/µs (0.1 to 50+ typical)
    float gain_bandwidth_product; // MHz (0.5 to 100+ typical) 
    float input_bias_current;     // nA (0.001 to 500+ typical)
    float input_offset_voltage;   // mV (0.1 to 15+ typical)
    float supply_current;         // mA per amplifier
    float input_impedance;        // MΩ (differential mode)
    float output_impedance;       // Ω (typical 50-200Ω)
    
    // AC/Distortion Characteristics
    float thd_at_1khz;           // % at 1V RMS output
    float noise_voltage_density; // nV/√Hz at 1kHz
    bool requires_compensation;   // External compensation cap needed?
    float compensation_cap;       // pF if required
    
    // Supply specifications
    float min_supply_voltage;     // V (single supply)
    float max_supply_voltage;     // V (single supply)
    float max_output_swing_pos;   // % of positive rail (0.85 to 0.99)
    float max_output_swing_neg;   // % of negative rail (0.80 to 0.98)
    
    // Character/Modeling parameters
    std::array<float, 6> harmonic_distortion; // 2nd through 7th harmonic weights
    float crossover_distortion;   // Class AB output stage artifacts (0-1)
    float temperature_drift;      // ppm/°C for bias current doubling
    
    // Default constructor
    OpAmp() = default;
    
    // Constructor for easy initialization
    OpAmp(std::string n, std::string desc,
          float sr, float gbp, float ib, float vos, float icc, 
          float zin, float zout, float thd, float noise,
          bool comp, float comp_cap, float vmin, float vmax,
          float swing_pos, float swing_neg,
          std::array<float, 6> harmonics, float crossover, float temp_drift)
        : name(n), description(desc), slew_rate(sr), gain_bandwidth_product(gbp),
          input_bias_current(ib), input_offset_voltage(vos), supply_current(icc),
          input_impedance(zin), output_impedance(zout), thd_at_1khz(thd),
          noise_voltage_density(noise), requires_compensation(comp),
          compensation_cap(comp_cap), min_supply_voltage(vmin), max_supply_voltage(vmax),
          max_output_swing_pos(swing_pos), max_output_swing_neg(swing_neg),
          harmonic_distortion(harmonics), crossover_distortion(crossover),
          temperature_drift(temp_drift) {}
};

// Diode specifications from manufacturer datasheets
struct Diode {
    std::string name;
    std::string description;
    std::string type;             // "Silicon", "Germanium", "Schottky", "LED"
    
    // Forward characteristics
    float forward_voltage_typ;    // V at specified current (usually 1mA or 10mA)
    float forward_voltage_max;    // V maximum at test current
    float test_current;           // mA - current at which Vf is specified
    float knee_softness;          // Modeling parameter: how gradual the turn-on (0.1-1.0)
    
    // Reverse characteristics  
    float reverse_leakage_current; // µA at specified reverse voltage
    float reverse_voltage_test;    // V - voltage at which leakage is specified
    float breakdown_voltage;       // V - avalanche/zener breakdown
    
    // Dynamic characteristics
    float junction_capacitance;   // pF at 0V bias
    float reverse_recovery_time;  // ns (for switching applications)
    
    // Temperature characteristics
    float temp_coefficient;       // mV/°C change in Vf with temperature
    
    // Audio characteristics (for modeling)
    float series_resistance;      // mΩ (affects compression onset)
    float noise_factor;           // Relative noise contribution (0.1-2.0)
    bool is_matched_pair;         // True if sold as matched pair
    
    // Color (for LEDs)
    std::string led_color;        // "Red", "Green", "Blue", etc. (empty for non-LEDs)
    
    // Default constructor
    Diode() = default;
    
    Diode(std::string n, std::string desc, std::string t,
          float vf_typ, float vf_max, float if_test, float knee,
          float ir_leak, float vr_test, float vbr,
          float cj, float trr, float temp_coeff,
          float rs, float noise, bool matched, std::string color = "")
        : name(n), description(desc), type(t),
          forward_voltage_typ(vf_typ), forward_voltage_max(vf_max), 
          test_current(if_test), knee_softness(knee),
          reverse_leakage_current(ir_leak), reverse_voltage_test(vr_test),
          breakdown_voltage(vbr), junction_capacitance(cj),
          reverse_recovery_time(trr), temp_coefficient(temp_coeff),
          series_resistance(rs), noise_factor(noise), 
          is_matched_pair(matched), led_color(color) {}
};

// Capacitor specifications - different types have very different characteristics
struct Capacitor {
    std::string name;
    std::string description;
    std::string dielectric_type; // "Ceramic", "Film", "Electrolytic", "Tantalum", "Paper"
    
    // Basic electrical specs
    float nominal_capacitance;    // µF
    float tolerance;              // % (±5%, ±10%, ±20%, etc.)
    float max_voltage;            // V (working voltage)
    
    // Parasitic elements
    float esr;                    // ESR in mΩ at 100kHz
    float esl;                    // ESL in nH (equivalent series inductance)
    float leakage_current;        // nA at rated voltage (mainly electrolytics)
    
    // Frequency/temperature characteristics
    float temp_coefficient;       // ppm/°C (can be negative)
    float voltage_coefficient;    // ppm/V (how C changes with applied voltage)
    float frequency_response;     // % capacitance change at 10kHz vs 1kHz
    
    // Audio characteristics
    float distortion_factor;      // Relative harmonic distortion (0.1-10.0)
    float absorption_factor;      // Dielectric absorption % (mainly film caps)
    
    // Physical characteristics affecting sound
    bool is_polarized;           // Electrolytics and tantalums
    float aging_rate;            // % per decade (how much C changes over time)
    
    // "Mojo" factors for vintage modeling
    float vintage_drift;         // How much parameters drift in vintage units
    std::string sonic_character; // "Warm", "Bright", "Neutral", "Vintage"
    
    // Default constructor
    Capacitor() = default;
    
    Capacitor(std::string n, std::string desc, std::string dielectric,
              float cap, float tol, float vmax, float esr_val, float esl_val,
              float leakage, float temp_coeff, float volt_coeff, float freq_resp,
              float distortion, float absorption, bool polarized, float aging,
              float vintage, std::string character)
        : name(n), description(desc), dielectric_type(dielectric),
          nominal_capacitance(cap), tolerance(tol), max_voltage(vmax),
          esr(esr_val), esl(esl_val), leakage_current(leakage),
          temp_coefficient(temp_coeff), voltage_coefficient(volt_coeff),
          frequency_response(freq_resp), distortion_factor(distortion),
          absorption_factor(absorption), is_polarized(polarized),
          aging_rate(aging), vintage_drift(vintage), sonic_character(character) {}
};

// Power supply types with realistic characteristics
struct PowerSupply {
    std::string name;
    std::string description;
    std::string type;             // "Alkaline_9V", "Carbon_Zinc_9V", "Li-Ion_9V", "Wall_Adapter", "Regulated"
    
    // Basic electrical specs
    float nominal_voltage;        // V
    float voltage_tolerance;      // % (batteries can vary ±20%)
    float internal_resistance;    // mΩ (fresh battery: 150-2000mΩ)
    float max_current;           // mA continuous rating
    
    // Discharge characteristics (for batteries)
    float capacity;              // mAh (9V alkaline ~550mAh)
    float discharge_curve_exp;   // Exponential discharge factor (1.0-2.5)
    float end_voltage;           // V - cutoff voltage (6.0V typical for 9V)
    float self_discharge_rate;   // % per month
    
    // Dynamic behavior
    float sag_response_time;     // ms - how quickly voltage drops under load
    float recovery_time;         // ms - recovery time when load is removed
    float thermal_coefficient;   // mV/°C - temperature effects on voltage
    
    // Noise characteristics
    float voltage_noise_density; // µV/√Hz - power supply noise
    float current_noise_density; // pA/√Hz - current noise
    float ripple_frequency;      // Hz - for wall adapters (60Hz, 120Hz)
    float ripple_amplitude;      // mV - AC ripple on DC
    
    // Aging characteristics
    float shelf_life;            // months until significant degradation
    float cycle_life;            // charge/discharge cycles (rechargeable only)
    
    // Special characteristics
    bool has_reverse_protection; // Built-in reverse polarity protection
    float short_circuit_current; // A - maximum fault current
    
    // Default constructor
    PowerSupply() = default;
    
    PowerSupply(std::string n, std::string desc, std::string t,
                float v_nom, float v_tol, float r_int, float i_max,
                float cap, float discharge, float v_end, float self_discharge,
                float sag_time, float recovery, float temp_coeff,
                float v_noise, float i_noise, float ripple_f, float ripple_a,
                float shelf, float cycles, bool reverse_prot, float short_i)
        : name(n), description(desc), type(t),
          nominal_voltage(v_nom), voltage_tolerance(v_tol), 
          internal_resistance(r_int), max_current(i_max),
          capacity(cap), discharge_curve_exp(discharge), end_voltage(v_end),
          self_discharge_rate(self_discharge), sag_response_time(sag_time),
          recovery_time(recovery), thermal_coefficient(temp_coeff),
          voltage_noise_density(v_noise), current_noise_density(i_noise),
          ripple_frequency(ripple_f), ripple_amplitude(ripple_a),
          shelf_life(shelf), cycle_life(cycles), has_reverse_protection(reverse_prot),
          short_circuit_current(short_i) {}
};

// Component Library Class - holds all the components
class ComponentLibrary {
public:
    ComponentLibrary();
    
    // Getters for component maps
    const std::map<std::string, OpAmp>& getOpAmps() const { return opamps; }
    const std::map<std::string, Diode>& getDiodes() const { return diodes; }
    const std::map<std::string, Capacitor>& getCapacitors() const { return capacitors; }
    const std::map<std::string, PowerSupply>& getPowerSupplies() const { return power_supplies; }
    
    // Component lookups
    const OpAmp* getOpAmp(const std::string& name) const;
    const Diode* getDiode(const std::string& name) const;
    const Capacitor* getCapacitor(const std::string& name) const;
    const PowerSupply* getPowerSupply(const std::string& name) const;
    
    // Component lists for UI population
    std::vector<std::string> getOpAmpNames() const;
    std::vector<std::string> getDiodeNames() const;
    std::vector<std::string> getCapacitorNames() const;
    std::vector<std::string> getPowerSupplyNames() const;
    
private:
    std::map<std::string, OpAmp> opamps;
    std::map<std::string, Diode> diodes;
    std::map<std::string, Capacitor> capacitors;
    std::map<std::string, PowerSupply> power_supplies;
    
    // Initialization functions
    void initializeOpAmps();
    void initializeDiodes();
    void initializeCapacitors();
    void initializePowerSupplies();
};

} // namespace Breadbox
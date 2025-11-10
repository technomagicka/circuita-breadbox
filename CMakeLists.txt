cmake_minimum_required(VERSION 3.22)

project(CircuitaRodentLab VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

add_subdirectory(JUCE)

juce_add_plugin(CircuitaRodentLab
    COMPANY_NAME "Circuita Labs"
    PLUGIN_MANUFACTURER_CODE "CrLb"
    PLUGIN_CODE "CrRd"
    FORMATS VST3 Standalone
    PRODUCT_NAME "Circuita Rodent Lab"
    PLUGIN_NAME "Circuita Rodent Lab"
    PLUGIN_DESCRIPTION "Virtual RAT Pedal Circuit Laboratory with Hot-Swappable Components"
    BUNDLE_ID com.circuitalabs.rodentlab
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CircuitaRodentLab
    PRIVATE
        Source/BreadboxProcessorSimple.cpp
        Source/BreadboxEditorSimple.cpp
        Source/ComponentLibrary.cpp
        Source/BreadboxEngine.cpp)

juce_add_binary_data(CircuitaAssets
    SOURCES
        Source/breadbox_bg3.png
        Source/breadbox_knob1.png)

target_compile_definitions(CircuitaRodentLab
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(CircuitaRodentLab
    PRIVATE
        CircuitaAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
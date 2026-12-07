cmake_minimum_required(VERSION 3.22)
project(ResonanzSanfona VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ResonanzSanfona
    COMPANY_NAME "Resonanz Audio"
    PLUGIN_MANUFACTURER_CODE Rsnz
    PLUGIN_CODE RsSf
    FORMATS VST3 Standalone
    PRODUCT_NAME "Resonanz Sanfona"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Gera JuceHeader.h e configura os includes dos módulos JUCE para o target.
juce_generate_juce_header(ResonanzSanfona)
target_sources(ResonanzSanfona PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ResonanzSanfona PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ResonanzSanfona PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

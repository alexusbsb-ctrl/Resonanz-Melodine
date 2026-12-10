cmake_minimum_required(VERSION 3.22)
project(ResonanzMelodine VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ResonanzMelodine
    COMPANY_NAME "Resonanz"
    BUNDLE_ID "com.resonanz.melodine"
    PLUGIN_MANUFACTURER_CODE Rsnz
    PLUGIN_CODE RsMd
    FORMATS VST3
    PRODUCT_NAME "Resonanz Melodine"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    VST3_CATEGORIES "Fx" "Pitch Shift"
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(ResonanzMelodine PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(ResonanzMelodine PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ResonanzMelodine PRIVATE
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

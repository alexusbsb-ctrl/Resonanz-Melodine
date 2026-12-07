cmake_minimum_required(VERSION 3.22)
project(ResonanzSanfona VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ResonanzSanfona
  COMPANY_NAME "Resonanz Audio"
  PLUGIN_MANUFACTURER_CODE Rsnz
  PLUGIN_CODE RSan
  FORMATS VST3
  PRODUCT_NAME "Resonanz Sanfona"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  VST3_CATEGORIES Instrument Synth
  COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(ResonanzSanfona PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(ResonanzSanfona PRIVATE Source)
target_compile_definitions(ResonanzSanfona PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ResonanzSanfona PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
if(MSVC)
  target_compile_options(ResonanzSanfona PRIVATE /fp:fast /O2)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(ResonanzSanfonaDspTests Tests/BodyResonatorTests.cpp)
  target_include_directories(ResonanzSanfonaDspTests PRIVATE Source)
  target_compile_features(ResonanzSanfonaDspTests PRIVATE cxx_std_17)
  add_test(NAME ResonanzSanfonaDspTests COMMAND ResonanzSanfonaDspTests)
endif()

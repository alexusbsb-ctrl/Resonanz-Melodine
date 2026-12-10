cmake_minimum_required(VERSION 3.24)
project(ResonanzMelodine VERSION 0.1.0 LANGUAGES CXX)
if(NOT WIN32)
    message(FATAL_ERROR "Resonanz Melodine VST3 supports Windows only. Run the portable DSP tests directly with a C++17 compiler on other systems.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use a Windows x64 toolchain.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 51a8a6d7aeae7326956d747737ccf1575e61e209)
FetchContent_Declare(signalsmith-stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG a670068d9aeb64913331d5cc29337b19a457a7df)
FetchContent_MakeAvailable(JUCE signalsmith-stretch)
juce_add_plugin(ResonanzMelodine
    COMPANY_NAME "Resonanz Audio"
    BUNDLE_ID "audio.resonanz.melodine"
    PLUGIN_MANUFACTURER_CODE RsNz
    PLUGIN_CODE RmDn
    FORMATS VST3
    PRODUCT_NAME "Resonanz Melodine"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx PitchShift
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(ResonanzMelodine PRIVATE
    Source/PluginProcessor.cpp Source/PluginProcessor.h
    Source/PluginEditor.cpp Source/PluginEditor.h
    Source/Safety.h Source/Pitch.h Source/VocalTract.h)
target_include_directories(ResonanzMelodine PUBLIC Source)
target_compile_definitions(ResonanzMelodine PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(ResonanzMelodine PUBLIC
    juce::juce_audio_processors juce::juce_gui_basics signalsmith-stretch)
# Do not use juce_recommended_lto_flags or fast floating-point math: isfinite is mandatory.
if(MSVC)
    target_compile_options(ResonanzMelodine PRIVATE /W4 /fp:precise)
endif()
include(CTest)
if(BUILD_TESTING)
    add_executable(ResonanzDspTests Tests/DspTests.cpp)
    target_include_directories(ResonanzDspTests PRIVATE Source)
    if(MSVC)
        target_compile_options(ResonanzDspTests PRIVATE /W4 /fp:precise)
    endif()
    add_test(NAME DspSafetyAndPitch COMMAND ResonanzDspTests)
    add_executable(ResonanzStretchTests Tests/StretchTests.cpp)
    target_include_directories(ResonanzStretchTests PRIVATE Source)
    target_link_libraries(ResonanzStretchTests PRIVATE signalsmith-stretch)
    if(MSVC)
        target_compile_options(ResonanzStretchTests PRIVATE /W4 /fp:precise)
    endif()
    add_test(NAME SpectralPitchShift COMMAND ResonanzStretchTests)
    add_executable(ResonanzProcessorTests Tests/ProcessorTests.cpp)
    target_link_libraries(ResonanzProcessorTests PRIVATE ResonanzMelodine)
    if(MSVC)
        target_compile_options(ResonanzProcessorTests PRIVATE /W4 /fp:precise)
    endif()
    add_test(NAME ProcessBlockAndBypass COMMAND ResonanzProcessorTests)
endif()

cmake_minimum_required(VERSION 3.22)

project(BigDSynth VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# JUCE: uses ./JUCE if present, otherwise downloads JUCE 8.0.4
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(BIGD_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND BIGD_FORMATS AU)
endif()

juce_add_plugin(BigDSynth
    COMPANY_NAME "Green View"
    COMPANY_WEBSITE ""
    BUNDLE_ID "com.greenview.bigdsynth"
    PLUGIN_MANUFACTURER_CODE Grvw
    PLUGIN_CODE Bgds
    FORMATS ${BIGD_FORMATS}
    PRODUCT_NAME "BigDSynth"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

juce_add_binary_data(BigDSynthData SOURCES
    Resources/logo_black.png
    Resources/Montserrat-ExtraBold.ttf
    Resources/Inter-Regular.ttf
    Resources/Inter-SemiBold.ttf)

target_sources(BigDSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SynthEngine.cpp
    Source/Presets.cpp)

target_compile_definitions(BigDSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(BigDSynth
    PRIVATE
        BigDSynthData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline render test (renders every preset to WAV and checks levels)
option(BIGD_BUILD_TESTS "Build the offline render test" OFF)
if(BIGD_BUILD_TESTS)
    juce_add_console_app(BigDRenderTest PRODUCT_NAME "BigDRenderTest")
    target_sources(BigDRenderTest PRIVATE
        Tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SynthEngine.cpp
        Source/Presets.cpp)
    target_compile_definitions(BigDRenderTest PRIVATE
        JucePlugin_Name="BigDSynth" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(BigDRenderTest PRIVATE
        BigDSynthData juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()

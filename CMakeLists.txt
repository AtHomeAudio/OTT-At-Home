cmake_minimum_required(VERSION 3.22)

# Release version: also bump CHANGELOG.md, and tag the release commit as v<version>
project(OTT_AT_HOME VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically, so users don't need the Visual C++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE: uses a local copy at JUCE_DIR if there is one, otherwise downloads JUCE 9.0.1
set(JUCE_DIR "C:/JUCE" CACHE PATH "Path to a JUCE 9 checkout (downloaded automatically if not found)")
if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    message(STATUS "JUCE not found at ${JUCE_DIR}: downloading JUCE 9.0.1")
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(OttAtHome
    COMPANY_NAME "At Home Audio"
    BUNDLE_ID com.athomeaudio.ottathome
    PLUGIN_MANUFACTURER_CODE Ahom
    PLUGIN_CODE OttH
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    FORMATS VST3 AU Standalone   # AU is only built on macOS
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    PRODUCT_NAME "OTT At Home")

target_sources(OttAtHome PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(OttAtHome PRIVATE Source)

if(MSVC)
    target_compile_options(OttAtHome PUBLIC /utf-8)
endif()

target_compile_definitions(OttAtHome PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(OttAtHome
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline render / screenshot test (not needed to use the plugin)
option(AHA_BUILD_TESTS "Build the offline render test" ON)
if(AHA_BUILD_TESTS)
    add_executable(OttTest tools/RenderTest.cpp)
    target_include_directories(OttTest PRIVATE Source)
    target_link_libraries(OttTest PRIVATE OttAtHome juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats)
    target_compile_definitions(OttTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
endif()

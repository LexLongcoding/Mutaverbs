cmake_minimum_required(VERSION 3.22)

project(Mutaverbs VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# Windows: link the C++ runtime statically so the plugin runs on machines
# without the Visual C++ Redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ------------------------------------------------------------------------------
# JUCE: use a local checkout if you have one (-DJUCE_PATH=/path/to/JUCE),
# otherwise it is downloaded automatically.
# ------------------------------------------------------------------------------
set(JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (optional)")

if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Formats: VST3 everywhere, AU on macOS, plus a Standalone app for quick testing.
set(MUTAVERBS_FORMATS VST3 Standalone CACHE STRING "Plugin formats to build")
if(APPLE)
    set(MUTAVERBS_FORMATS VST3 AU Standalone)
endif()

juce_add_plugin(Mutaverbs
    COMPANY_NAME                "Mutaverbs"
    BUNDLE_ID                   "com.mutaverbs.mutaverbs"
    PLUGIN_MANUFACTURER_CODE    Mtvb
    PLUGIN_CODE                 Mtv1
    PRODUCT_NAME                "Mutaverbs"
    FORMATS                     ${MUTAVERBS_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE      # for MIDI learn
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    AU_MAIN_TYPE                kAudioUnitType_MusicEffect   # AU effects only get MIDI as "music effects"
    VST3_CATEGORIES             Fx Reverb)

target_sources(Mutaverbs PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/MidiLearn.cpp)

target_include_directories(Mutaverbs PRIVATE Source)

target_compile_definitions(Mutaverbs PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Mutaverbs
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional: standalone DSP test (no JUCE)
option(MUTAVERBS_BUILD_TESTS "Build the DSP test harness" OFF)
if(MUTAVERBS_BUILD_TESTS)
    add_executable(mutaverbs_dsp_test tests/dsp_test.cpp)
    target_include_directories(mutaverbs_dsp_test PRIVATE Source)
endif()

# Optional: headless host test (MIDI learn, state, UI snapshot)
option(MUTAVERBS_BUILD_HOST_TEST "Build the headless host test" OFF)
if(MUTAVERBS_BUILD_HOST_TEST)
    juce_add_console_app(mutaverbs_host_test PRODUCT_NAME "mutaverbs_host_test")
    target_sources(mutaverbs_host_test PRIVATE
        tests/host_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/MidiLearn.cpp)
    target_include_directories(mutaverbs_host_test PRIVATE Source)
    target_compile_definitions(mutaverbs_host_test PRIVATE
        JucePlugin_Name="Mutaverbs" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(mutaverbs_host_test PRIVATE
        juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()

cmake_minimum_required(VERSION 3.22)

project(MateoBusCompressor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Statyczny runtime MSVC - wtyczka nie wymaga instalowania Visual C++ Redistributable
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE: lokalna kopia (opcjonalnie) albo automatyczne pobranie z GitHuba
set(JUCE_LOCAL_PATH "" CACHE PATH "Optional path to a local JUCE checkout")

if (JUCE_LOCAL_PATH)
    add_subdirectory(${JUCE_LOCAL_PATH} juce_build)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(MateoBusCompressor
    COMPANY_NAME                "Mateo"
    COMPANY_WEBSITE             ""
    PRODUCT_NAME                "Mateo Bus Compressor"
    PLUGIN_MANUFACTURER_CODE    Mteo
    PLUGIN_CODE                 MBcp
    BUNDLE_ID                   com.mateo.buscompressor
    DESCRIPTION                 "Stereo VCA bus compressor"
    FORMATS                     VST3 Standalone
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

target_sources(MateoBusCompressor PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/BusCompEngine.cpp
    Source/AI/AIAnalyzer.cpp
    Source/AI/AIAssistant.cpp
    Source/Presets/PresetManager.cpp
    Source/GUI/MateoLookAndFeel.cpp
    Source/GUI/Components.cpp
)

target_include_directories(MateoBusCompressor PRIVATE Source)

target_compile_definitions(MateoBusCompressor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

if (MSVC)
    target_compile_options(MateoBusCompressor PRIVATE /utf-8 /MP)
endif()

target_link_libraries(MateoBusCompressor
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

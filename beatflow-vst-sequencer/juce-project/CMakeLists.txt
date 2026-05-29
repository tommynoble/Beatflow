# CMakeLists.txt for BeatFlow JUCE Audio Plugin
cmake_minimum_required(VERSION 3.15)

project(BeatFlowVST VERSION 1.0.0 LANGUAGES CXX)

# Include JUCE (User must point this to their local JUCE directory or use CPM)
# By default, we use modern CMake JUCE inclusion
find_package(JUCE CONFIG REQUIRED)

juce_add_plugin(BeatFlowVST
    COMPANY_NAME "BeatFlow"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE "BtFl"
    PLUGIN_CODE "BtFv"
    FORMATS VST3 AU Standalone
)

target_sources(BeatFlowVST PRIVATE
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
    Source/SynthEngine.h
)

target_compile_definitions(BeatFlowVST PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(BeatFlowVST PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_audio_basics
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_data_structures
    juce::juce_events
    juce::juce_core
)

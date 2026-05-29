cmake_minimum_required(VERSION 3.22)
project(Bones VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Fetch JUCE ──────────────────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.7
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ── Plugin Target ────────────────────────────────────────────────────────────
juce_add_plugin(Bones
    COMPANY_NAME                "BonesAudio"
    PLUGIN_MANUFACTURER_CODE    Bnez
    PLUGIN_CODE                 Bon1
    FORMATS                     VST3 AU Standalone
    PRODUCT_NAME                "Bones"
    BUNDLE_ID                   "com.bonesaudio.bones"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    VST3_CATEGORIES             "Instrument" "Drums"
    AU_MAIN_TYPE                "kAudioUnitType_MusicDevice"
)

# ── Sources ──────────────────────────────────────────────────────────────────
target_sources(Bones PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/engine/SequencerClock.cpp
    src/engine/StepMatrix.cpp
    src/engine/ProbabilityEngine.cpp
    src/engine/SamplerNode.cpp
    src/ipc/IPCBridge.cpp
    src/export/ExportService.cpp
    src/cloud/CloudSyncService.cpp
)

# ── Generate JuceHeader.h (must come after target_sources) ────────────────────
juce_generate_juce_header(Bones)

# ── Include own source root so sub-module headers resolve each other ──────────
target_include_directories(Bones PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# ── Compile Definitions ──────────────────────────────────────────────────────
target_compile_definitions(Bones PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    BONES_VERSION="${PROJECT_VERSION}"
)

# ── Link Libraries ────────────────────────────────────────────────────────────
target_link_libraries(Bones PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_plugin_client
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra
)

target_link_libraries(Bones PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

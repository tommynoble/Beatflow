/**
 * @file PluginProcessor.h
 * @brief JUCE Core Audio Processor module. Handles DAW synchronization, clock timing,
 * and MIDI playhead triggering.
 */

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "SynthEngine.h"

class BeatFlowAudioProcessor : public juce::AudioProcessor {
public:
    BeatFlowAudioProcessor();
    ~BeatFlowAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BeatFlow VST"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int index) override {}
    const juce::String getProgramName (int index) override { return {}; }
    void changeProgramName (int index, const juce::String& newName) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Grid states accessible to Editor and thread-safe
    bool stepMatrix[4][16] = { {false} };
    float stepVelocities[4][16] = { {0.8f} };
    
    double internalBpm = 140.0;
    bool isPlaying = false;
    int activeStep = -1;

    // Mixer Channels
    bool trackMute[4] = { false };
    float masterVolume = 0.75f;

private:
    KickSynthVoice kickVoice;
    SnareSynthVoice snareVoice;
    HiHatSynthVoice hihatVoice;
    PercSynthVoice percVoice;

    // Time Tracking & Host Sync
    double currentSamplePosition = 0;
    double samplesPerSixteenth = 0;
    int lastTriggeredSixteenth = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BeatFlowAudioProcessor)
};

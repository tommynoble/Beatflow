/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import { DrumTrack } from '../types';

export function getCMakeLists(bpm: number, genre: string): string {
  return `# CMakeLists.txt for BeatFlow JUCE Audio Plugin
cmake_minimum_required(VERSION 3.15)

project(BeatFlowVST VERSION 1.0.0 LANGUAGES CXX)

# Include JUCE (User must point this to their local JUCE directory)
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
`;
}

export function getSynthEngineH(): string {
  return `/**
 * @file SynthEngine.h
 * @brief High-fidelity drum synthesizer core in C++ for the BeatFlow JUCE plugin.
 * Mirrors the Web Audio synthesizers with sample-accurate DSP filters and sweeps.
 */

#pragma once

#include <cmath>
#include <random>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class DrumSynthVoice {
public:
    DrumSynthVoice() : sampleRate(44100.0) {}
    virtual ~DrumSynthVoice() = default;

    virtual void prepare(double sampleRateHz) {
        sampleRate = sampleRateHz;
    }

    virtual void trigger(float velocity) = 0;
    virtual float processSample() = 0;
    virtual bool isActive() const = 0;

protected:
    double sampleRate;
};

// 1. Kick Drum Voice
class KickSynthVoice : public DrumSynthVoice {
public:
    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        float ampDecay = std::exp(-timeInSeconds * 12.0f);
        if (ampDecay < 0.001f) {
            active = false;
            return 0.0f;
        }

        float freqSweep = 45.0f + (160.0f - 45.0f) * std::exp(-timeInSeconds * 25.0f);

        phase += (2.0 * M_PI * freqSweep) / sampleRate;
        if (phase > 2.0 * M_PI) phase -= 2.0 * M_PI;

        float cleanSine = std::sin(phase);
        float drive = 2.0f;
        float shaped = std::tanh(cleanSine * drive * triggerVel);

        timeInSeconds += 1.0 / sampleRate;
        return shaped * ampDecay * 0.7f;
    }

    bool isActive() const override { return active; }

private:
    double phase = 0.0;
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;
};

// 2. Snare Drum Voice
class SnareSynthVoice : public DrumSynthVoice {
public:
    SnareSynthVoice() : rd(), gen(rd()), dist(-1.0f, 1.0f) {}

    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        float snapDecay = std::exp(-timeInSeconds * 30.0f);
        float noiseDecay = std::exp(-timeInSeconds * 16.0f);

        if (noiseDecay < 0.001f) {
            active = false;
            return 0.0f;
        }

        float snapFreq = 100.0f + (180.0f - 100.0f) * std::exp(-timeInSeconds * 40.0f);
        snapPhase += (2.0 * M_PI * snapFreq) / sampleRate;
        if (snapPhase > 2.0 * M_PI) snapPhase -= 2.0 * M_PI;

        float snapOsc = std::sin(snapPhase) * snapDecay * 0.35f;
        float randomSample = dist(gen);
        float sizzle = filterNoise(randomSample) * noiseDecay * 0.45f;

        timeInSeconds += 1.0 / sampleRate;
        return (snapOsc + sizzle) * triggerVel;
    }

    bool isActive() const override { return active; }

private:
    float filterNoise(float input) {
        float output = (input - prevInput) * 0.4f + prevOutput * 0.85f;
        prevInput = input;
        prevOutput = output;
        return output;
    }

    double snapPhase = 0.0;
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;

    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> dist;

    float prevInput = 0.0f;
    float prevOutput = 0.0f;
};

// 3. Hi-Hat Voice
class HiHatSynthVoice : public DrumSynthVoice {
public:
    HiHatSynthVoice() : rd(), gen(rd()), dist(-1.0f, 1.0f) {}

    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        float decay = std::exp(-timeInSeconds * 60.0f);
        if (decay < 0.001f) {
            active = false;
            return 0.0f;
        }

        float randomSample = dist(gen);
        float hpSample = (randomSample - prevInput) * 0.75f;
        prevInput = randomSample;

        timeInSeconds += 1.0 / sampleRate;
        return hpSample * decay * triggerVel * 0.25f;
    }

    bool isActive() const override { return active; }

private:
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;
    float prevInput = 0.0f;

    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> dist;
};

// 4. Perc Voice
class PercSynthVoice : public DrumSynthVoice {
public:
    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        float decay = std::exp(-timeInSeconds * 22.0f);
        if (decay < 0.001f) {
            active = false;
            return 0.0f;
        }

        float freq = 320.0f + (480.0f - 320.0f) * std::exp(-timeInSeconds * 50.0f);
        phase += (2.0 * M_PI * freq) / sampleRate;
        if (phase > 2.0 * M_PI) phase -= 2.0 * M_PI;

        timeInSeconds += 1.0 / sampleRate;
        return std::sin(phase) * decay * triggerVel * 0.38f;
    }

    bool isActive() const override { return active; }

private:
    double phase = 0.0;
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;
};
`;
}

export function getPluginProcessorH(): string {
  return `/**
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
    bool stepMatrix[4][32] = { {false} };
    float stepVelocities[4][32] = { {0.8f} };
    
    double internalBpm = 140.0;
    bool isPlaying = false;
    int activeStep = -1;

    bool trackMute[4] = { false };
    float masterVolume = 0.75f;

private:
    KickSynthVoice kickVoice;
    SnareSynthVoice snareVoice;
    HiHatSynthVoice hihatVoice;
    PercSynthVoice percVoice;

    double currentSamplePosition = 0;
    double samplesPerSixteenth = 0;
    int lastTriggeredSixteenth = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BeatFlowAudioProcessor)
};
`;
}

export function getPluginProcessorCPP(tracks: DrumTrack[], bpm: number): string {
  let initialMatrixDeclarations = "";
  tracks.forEach((track, trackIdx) => {
    track.steps.forEach((step, stepIdx) => {
      if (step.active) {
        initialMatrixDeclarations += `    stepMatrix[${trackIdx}][${stepIdx}] = true;\n`;
        initialMatrixDeclarations += `    stepVelocities[${trackIdx}][${stepIdx}] = ${step.velocity.toFixed(3)}f;\n`;
      }
    });
  });

  return `/**
 * @file PluginProcessor.cpp
 * @brief Dynamic code representation hosting the user's active patterns directly as C++ defaults.
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"

BeatFlowAudioProcessor::BeatFlowAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // Auto-embedded default BPM
    internalBpm = ${bpm}.0;

    // Zero matrices out by default
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 32; ++s) {
            stepMatrix[t][s] = false;
            stepVelocities[t][s] = 0.0f;
        }
    }

    // Embed current designed pattern setup from Beatflow Web Canvas:
${initialMatrixDeclarations || "    // Empty sequence designed\n"}
}

BeatFlowAudioProcessor::~BeatFlowAudioProcessor() = default;

void BeatFlowAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    kickVoice.prepare(sampleRate);
    snareVoice.prepare(sampleRate);
    hihatVoice.prepare(sampleRate);
    percVoice.prepare(sampleRate);

    currentSamplePosition = 0;
    lastTriggeredSixteenth = -1;

    double secondsPerBeat = 60.0 / internalBpm;
    double secondsPerSixteenth = secondsPerBeat / 4.0;
    samplesPerSixteenth = secondsPerSixteenth * sampleRate;
}

void BeatFlowAudioProcessor::releaseResources() {}

bool BeatFlowAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutput() != juce::AudioChannelSet::mono()
     && layouts.getMainOutput() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void BeatFlowAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const double currentSampleRate = getSampleRate();

    bool hostIsPlaying = false;
    double hostBpm = internalBpm;
    double ppqPosition = 0;

    if (auto* playHead = getPlayHead())
    {
        if (auto positionInfo = playHead->getPosition())
        {
            if (positionInfo->getIsPlaying()) {
                hostIsPlaying = true;
                isPlaying = true;
            }
            if (auto optionalBpm = positionInfo->getBpm()) {
                hostBpm = *optionalBpm;
                internalBpm = hostBpm;
            }
            if (auto optionalPpq = positionInfo->getPpqPosition()) {
                ppqPosition = *optionalPpq;
            }
        }
    }

    double secondsPerBeat = 60.0 / hostBpm;
    double secondsPerSixteenth = secondsPerBeat / 4.0;
    samplesPerSixteenth = secondsPerSixteenth * currentSampleRate;

    for (int sampleIdx = 0; sampleIdx < numSamples; ++sampleIdx)
    {
        if (isPlaying)
        {
            int sixteenthStep = 0;

            if (hostIsPlaying) {
                double ppqSixteenths = ppqPosition * 4.0;
                sixteenthStep = static_cast<int>(std::floor(ppqSixteenths)) % 32;
            } else {
                sixteenthStep = static_cast<int>(std::floor(currentSamplePosition / samplesPerSixteenth)) % 32;
            }

            activeStep = sixteenthStep;

            if (sixteenthStep != lastTriggeredSixteenth)
            {
                lastTriggeredSixteenth = sixteenthStep;

                if (stepMatrix[0][sixteenthStep] && !trackMute[0]) 
                    kickVoice.trigger(stepVelocities[0][sixteenthStep]);
                
                if (stepMatrix[1][sixteenthStep] && !trackMute[1]) 
                    snareVoice.trigger(stepVelocities[1][sixteenthStep]);
                
                if (stepMatrix[2][sixteenthStep] && !trackMute[2]) 
                    hihatVoice.trigger(stepVelocities[2][sixteenthStep]);
                
                if (stepMatrix[3][sixteenthStep] && !trackMute[3]) 
                    percVoice.trigger(stepVelocities[3][sixteenthStep]);
            }

            currentSamplePosition++;
        }

        float voiceSum = 0.0f;
        voiceSum += kickVoice.processSample();
        voiceSum += snareVoice.processSample();
        voiceSum += hihatVoice.processSample();
        voiceSum += percVoice.processSample();
        voiceSum *= masterVolume;

        for (int channel = 0; channel < totalNumOutputChannels; ++channel)
        {
            auto* channelData = buffer.getWritePointer (channel);
            channelData[sampleIdx] = voiceSum;
        }
    }
}

juce::AudioProcessorEditor* BeatFlowAudioProcessor::createEditor()
{
    return new BeatFlowAudioProcessorEditor (*this);
}

void BeatFlowAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    stream.writeDouble(internalBpm);
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 32; ++s) {
            stream.writeBool(stepMatrix[t][s]);
            stream.writeFloat(stepVelocities[t][s]);
        }
    }
}

void BeatFlowAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    internalBpm = stream.readDouble();
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 32; ++s) {
            stepMatrix[t][s] = stream.readBool();
            stepVelocities[t][s] = stream.readFloat();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BeatFlowAudioProcessor();
}
`;
}

export function getPluginEditorH(): string {
  return `/**
 * @file PluginEditor.h
 * @brief Header definition of the skeuomorphic physical VST layout window editor.
 */

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "BeatFlowLookAndFeel.h"

class BeatFlowAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                      public juce::Timer
{
public:
    BeatFlowAudioProcessorEditor (BeatFlowAudioProcessor&);
    ~BeatFlowAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    
    void timerCallback() override;

private:
    BeatFlowAudioProcessor& audioProcessor;

    juce::TextButton playButton      { "PLAY" };
    juce::TextButton clearButton     { "RESET" };
    juce::TextButton pageToggleButton { "PAGE A" };
    juce::Slider bpmSlider;
    juce::Slider volumeSlider;
    
    bool activePage = false; // false = Page A, true = Page B
    
    struct StepButton : public juce::Button {
        StepButton() : Button("") {}
        bool active = false;
        int trackIdx = 0;
        int stepIdx = 0;
        
        void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    };

    StepButton stepGrid[4][16];
    juce::TextButton muteButtons[4];

    BeatFlowLookAndFeel lookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BeatFlowAudioProcessorEditor)
};
`;
}

export function getPluginEditorCPP(): string {
  return `/**
 * @file PluginEditor.cpp
 * @brief GUI implementation for the Vector VST panel.
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"

BeatFlowAudioProcessorEditor::BeatFlowAudioProcessorEditor (BeatFlowAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (840, 480);

    playButton.setClickingTogglesState(true);
    playButton.onClick = [this] {
        audioProcessor.isPlaying = playButton.getToggleState();
    };
    addAndMakeVisible(playButton);

    clearButton.onClick = [this] {
        for (int t = 0; t < 4; ++t) {
            for (int s = 0; s < 32; ++s) {
                audioProcessor.stepMatrix[t][s] = false;
                audioProcessor.stepVelocities[t][s] = 0.0f;
            }
            for (int s = 0; s < 16; ++s) {
                stepGrid[t][s].active = false;
                stepGrid[t][s].repaint();
            }
        }
    };
    addAndMakeVisible(clearButton);

    pageToggleButton.setButtonText("PAGE A (1-16)");
    pageToggleButton.onClick = [this] {
        activePage = !activePage;
        pageToggleButton.setButtonText(activePage ? "PAGE B (17-32)" : "PAGE A (1-16)");
        for (int t = 0; t < 4; ++t) {
            for (int s = 0; s < 16; ++s) {
                int targetStep = s + (activePage ? 16 : 0);
                stepGrid[t][s].active = audioProcessor.stepMatrix[t][targetStep];
                stepGrid[t][s].repaint();
            }
        }
    };
    addAndMakeVisible(pageToggleButton);

    bpmSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    bpmSlider.setRange(60.0, 180.0, 1.0);
    bpmSlider.setValue(audioProcessor.internalBpm);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    bpmSlider.onValueChange = [this] {
        audioProcessor.internalBpm = bpmSlider.getValue();
    };
    addAndMakeVisible(bpmSlider);

    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setRange(0.0f, 1.0f, 0.01f);
    volumeSlider.setValue(audioProcessor.masterVolume);
    volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.onValueChange = [this] {
        audioProcessor.masterVolume = static_cast<float>(volumeSlider.getValue());
    };
    addAndMakeVisible(volumeSlider);

    for (int t = 0; t < 4; ++t) {
        muteButtons[t].setButtonText("M");
        muteButtons[t].setClickingTogglesState(true);
        muteButtons[t].onClick = [this, t] {
            audioProcessor.trackMute[t] = muteButtons[t].getToggleState();
        };
        addAndMakeVisible(muteButtons[t]);

        for (int s = 0; s < 16; ++s) {
            auto& btn = stepGrid[t][s];
            btn.trackIdx = t;
            btn.stepIdx = s;
            btn.active = audioProcessor.stepMatrix[t][s];
            
            btn.onClick = [this, t, s, &btn] {
                btn.active = !btn.active;
                int targetStep = s + (activePage ? 16 : 0);
                audioProcessor.stepMatrix[t][targetStep] = btn.active;
                audioProcessor.stepVelocities[t][targetStep] = btn.active ? 0.85f : 0.0f;
                btn.repaint();
            };
            addAndMakeVisible(btn);
        }
    }

    startTimerHz(30);
}

BeatFlowAudioProcessorEditor::~BeatFlowAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
    stopTimer();
}

void BeatFlowAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromString ("#FF1A1B1F"));
    g.setColour (juce::Colour::fromString ("#FF3E4147"));
    g.drawRect (getLocalBounds(), 2);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font ("Consolas", 18.0f, juce::Font::bold));
    g.drawText ("BEATFLOW C++ JUCE VST", 20, 15, 300, 30, juce::Justification::left);

    g.setColour (juce::Colour::fromString ("#FF84878D"));
    g.setFont (10.0f);
    g.drawText ("HARDWARE LEVEL SYNTHESIS PROCESSOR", 20, 38, 300, 15, juce::Justification::left);

    juce::String names[] = { "KICK", "SNARE", "HI-HAT", "PERC" };
    for (int t = 0; t < 4; ++t) {
        int y = 140 + t * 68;
        
        g.setColour (juce::Colour::fromString ("#FF24262B"));
        g.fillRoundedRectangle (15.0f, static_cast<float>(y), 110.0f, 56.0f, 4.0f);
        
        g.setColour (juce::Colour::fromString ("#FF3E4147"));
        g.drawRoundedRectangle (15.0f, static_cast<float>(y), 110.0f, 56.0f, 4.0f, 1.0f);

        g.setColour (juce::Colours::white);
        g.setFont (juce::Font ("Consolas", 12.0f, juce::Font::bold));
        g.drawText (names[t], 25, y + 18, 60, 20, juce::Justification::left);
    }
}

void BeatFlowAudioProcessorEditor::resized()
{
    playButton.setBounds (20, 75, 80, 35);
    clearButton.setBounds (110, 75, 80, 35);
    pageToggleButton.setBounds (200, 75, 120, 35);

    bpmSlider.setBounds (710, 15, 100, 100);
    volumeSlider.setBounds (540, 75, 140, 25);

    for (int t = 0; t < 4; ++t) {
        int y = 140 + t * 68;
        muteButtons[t].setBounds (90, y + 18, 24, 20);

        for (int s = 0; s < 16; ++s) {
            int x = 140 + s * 42;
            stepGrid[t][s].setBounds (x, y, 38, 56);
        }
    }
}

void BeatFlowAudioProcessorEditor::timerCallback()
{
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 16; ++s) {
            int targetStep = s + (activePage ? 16 : 0);
            if (stepGrid[t][s].active != audioProcessor.stepMatrix[t][targetStep]) {
                stepGrid[t][s].active = audioProcessor.stepMatrix[t][targetStep];
                stepGrid[t][s].repaint();
            }
        }
    }

    if (playButton.getToggleState() != audioProcessor.isPlaying) {
        playButton.setToggleState (audioProcessor.isPlaying, juce::NotificationType::dontSendNotification);
    }

    repaint();
}

void BeatFlowAudioProcessorEditor::StepButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = getLocalBounds().toFloat();
    juce::Colour c1 = juce::Colour::fromString(active ? "#FF3C3E44" : "#FF24262B");
    juce::Colour c2 = juce::Colour::fromString(active ? "#FF24262B" : "#FF1A1B1F");
    
    juce::ColourGradient grad (c1, 0, 0, c2, 0, bounds.getHeight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour (juce::Colour::fromString(active ? "#FFFFAA22" : "#FF0F1012"));
    g.fillRoundedRectangle (bounds.getX() + 6.0f, bounds.getY() + 6.0f, bounds.getWidth() - 12.0f, 4.0f, 1.0f);

    g.setColour (juce::Colour::fromString(active ? "#FFFFAA22" : "#FF323338"));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
}
`;
}

export function getBeatFlowLookAndFeelH(): string {
  return `/**
 * @file BeatFlowLookAndFeel.h
 * @brief Custom C++ styling engine to replicate the exact web application design in JUCE.
 */

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class BeatFlowLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BeatFlowLookAndFeel()
    {
        // Setup default color table overrides to align with modern web theme
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour::fromString ("#FF1A1B1F"));
        setColour (juce::Label::textColourId, juce::Colour::fromString ("#FFECECEF"));
        
        // Button Colors
        setColour (juce::TextButton::buttonColourId, juce::Colour::fromString ("#FF24262B"));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromString ("#FFFFAA22"));
        setColour (juce::TextButton::textColourOffId, juce::Colour::fromString ("#FFE1E2E5"));
        setColour (juce::TextButton::textColourOnId, juce::Colour::fromString ("#FF1A1B1F"));
        
        // Slider Track Colors
        setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromString ("#FFFFAA22"));
        setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromString ("#FF3E4147"));
        setColour (juce::Slider::trackColourId, juce::Colour::fromString ("#FF3E4147"));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, 
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, 
                               bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        auto cornerSize = 5.0f;

        juce::Colour c1 = backgroundColour;
        juce::Colour c2 = backgroundColour.darker (0.15f);

        if (button.getToggleState() || shouldDrawButtonAsDown)
        {
            c1 = juce::Colour::fromString ("#FFFFB93C");
            c2 = juce::Colour::fromString ("#FFFFAA22");
        }
        else if (shouldDrawButtonAsHighlighted)
        {
            c1 = c1.lighter (0.08f);
            c2 = c2.lighter (0.02f);
        }

        juce::ColourGradient grad (c1, 0, 0, c2, 0, bounds.getHeight(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, cornerSize);

        g.setColour (juce::Colour::fromString ("#FF1A1B1F"));
        g.drawRoundedRectangle (bounds.reduced (0.5f), cornerSize, 1.0f);
        
        g.setColour (juce::Colour::fromString (button.getToggleState() ? "#88FFFFFF" : "#1FFFFFFF"));
        g.drawLine (bounds.getX() + 2, bounds.getY() + 1, bounds.getWidth() - 2, bounds.getY() + 1, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        juce::Font font ("Consolas", static_cast<float> (juce::jmin (11, buttonHeight / 2)), juce::Font::bold);
        font.setExtraKerningFactor (0.05f);
        return font;
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto toX = bounds.getCentreX();
        auto toY = bounds.getCentreY();
        auto lineW = 3.5f;
        auto arcRadius = radius - lineW * 0.5f;

        juce::Path backgroundArc;
        backgroundArc.addCentredArc (toX, toY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour::fromString ("#FF24262B"));
        g.strokePath (backgroundArc, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        auto activeAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        if (activeAngle > rotaryStartAngle)
        {
            juce::Path valueArc;
            valueArc.addCentredArc (toX, toY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, activeAngle, true);
            g.setColour (juce::Colour::fromString ("#FFFFAA22"));
            g.strokePath (valueArc, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        auto knobRadius = radius - 6.0f;
        g.setColour (juce::Colour::fromString ("#FF1C1D22"));
        g.fillEllipse (juce::Rectangle<float> (toX - knobRadius, toY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f));

        g.setColour (juce::Colour::fromString ("#FF3E4147"));
        g.drawEllipse (juce::Rectangle<float> (toX - knobRadius, toY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f), 1.0f);

        juce::Path pointer;
        auto pointerLength = knobRadius * 0.7f;
        pointer.startNewSubPath (toX, toY - pointerLength);
        pointer.lineTo (toX, toY - pointerLength * 0.3f);
        g.setColour (juce::Colour::fromString ("#FFFFAA22"));
        g.strokePath (pointer, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), 
                      juce::AffineTransform::rotation (activeAngle, toX, toY));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        auto trackHeight = 4.0f;

        g.setColour (juce::Colour::fromString ("#FF1C1D22"));
        auto trackY = bounds.getCentreY() - trackHeight * 0.5f;
        g.fillRoundedRectangle (bounds.getX(), trackY, bounds.getWidth(), trackHeight, 2.0f);

        g.setColour (juce::Colour::fromString ("#FFFFAA22"));
        g.fillRoundedRectangle (bounds.getX(), trackY, sliderPos - bounds.getX(), trackHeight, 2.0f);

        auto thumbSize = 14.0f;
        auto thumbX = sliderPos - thumbSize * 0.5f;
        auto thumbY = bounds.getCentreY() - thumbSize * 0.5f;
        g.setColour (juce::Colour::fromString ("#FFE1E2E5"));
        g.fillEllipse (juce::Rectangle<float> (thumbX, thumbY, thumbSize, thumbSize));

        g.setColour (juce::Colour::fromString ("#FFFFAA22"));
        g.drawEllipse (juce::Rectangle<float> (thumbX, thumbY, thumbSize, thumbSize), 1.5f);
    }
};
`;
}

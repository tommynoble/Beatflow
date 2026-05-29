/**
 * @file PluginEditor.h
 * @brief Header definition of the skeuomorphic physical VST layout window editor.
 */

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BeatFlowAudioProcessorEditor)
};

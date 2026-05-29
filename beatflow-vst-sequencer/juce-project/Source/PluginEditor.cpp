/**
 * @file PluginEditor.cpp
 * @brief GUI implementation for the Vector VST panel.
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"

BeatFlowAudioProcessorEditor::BeatFlowAudioProcessorEditor (BeatFlowAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Define window size mimicking standard hardware layout
    setSize (840, 480);

    // Play/Pause Trigger UI
    playButton.setClickingTogglesState(true);
    playButton.onClick = [this] {
        audioProcessor.isPlaying = playButton.getToggleState();
    };
    addAndMakeVisible(playButton);

    // Matrix Reset UI
    clearButton.onClick = [this] {
        for (int t = 0; t < 4; ++t) {
            for (int s = 0; s < 16; ++s) {
                audioProcessor.stepMatrix[t][s] = false;
                stepGrid[t][s].active = false;
                stepGrid[t][s].repaint();
            }
        }
    };
    addAndMakeVisible(clearButton);

    // BPM Speed Dial Slider
    bpmSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    bpmSlider.setRange(60.0, 180.0, 1.0);
    bpmSlider.setValue(audioProcessor.internalBpm);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    bpmSlider.onValueChange = [this] {
        audioProcessor.internalBpm = bpmSlider.getValue();
    };
    addAndMakeVisible(bpmSlider);

    // Master Volume Gain Slider
    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setRange(0.0f, 1.0f, 0.01f);
    volumeSlider.setValue(audioProcessor.masterVolume);
    volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.onValueChange = [this] {
        audioProcessor.masterVolume = static_cast<float>(volumeSlider.getValue());
    };
    addAndMakeVisible(volumeSlider);

    // Build Step Matrix Grids Component bindings
    for (int t = 0; t < 4; ++t) {
        // Mute buttons per channel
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
                audioProcessor.stepMatrix[t][s] = btn.active;
                audioProcessor.stepVelocities[t][s] = btn.active ? 0.85f : 0.0f;
                btn.repaint();
            };
            addAndMakeVisible(btn);
        }
    }

    // High frequency GUI timer callback tracking playhead steps (~30 fps)
    startTimerHz(30);
}

BeatFlowAudioProcessorEditor::~BeatFlowAudioProcessorEditor()
{
    stopTimer();
}

void BeatFlowAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Draw VST Frame background slate matching "Ableton dark dashboard"
    g.fillAll (juce::Colour::fromString ("#FF1A1B1F"));

    // Outer frame highlight borders
    g.setColour (juce::Colour::fromString ("#FF3E4147"));
    g.drawRect (getLocalBounds(), 2);

    // Header Board text
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font ("Consolas", 18.0f, juce::Font::bold));
    g.drawText ("BEATFLOW C++ JUCE VST", 20, 15, 300, 30, juce::Justification::left);

    g.setColour (juce::Colour::fromString ("#FF84878D"));
    g.setFont (10.0f);
    g.drawText ("HARDWARE LEVEL SYNTHESIS PROCESSOR", 20, 38, 300, 15, juce::Justification::left);

    // Draw Channel Instrument Names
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
    // Positions bounds
    playButton.setBounds (20, 75, 80, 35);
    clearButton.setBounds (110, 75, 80, 35);

    bpmSlider.setBounds (710, 15, 100, 100);
    volumeSlider.setBounds (540, 75, 140, 25);

    // Steps Row grids positions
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
    // Redraw timeline LEDs triggered inside processor block
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 16; ++s) {
            // Update active state in case preset loaded since last click
            if (stepGrid[t][s].active != audioProcessor.stepMatrix[t][s]) {
                stepGrid[t][s].active = audioProcessor.stepMatrix[t][s];
                stepGrid[t][s].repaint();
            }
        }
    }

    // Toggle Play toggle-state to mirror host DAW sequencer automatically
    if (playButton.getToggleState() != audioProcessor.isPlaying) {
        playButton.setToggleState (audioProcessor.isPlaying, juce::NotificationType::dontSendNotification);
    }

    // Refresh dynamic active play indicators
    repaint();
}

// Custom Custom Rounder physical Button Painting
void BeatFlowAudioProcessorEditor::StepButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = getLocalBounds().toFloat();
    
    // Background gradient shading
    juce::Colour c1 = juce::Colour::fromString(active ? "#FF3C3E44" : "#FF24262B");
    juce::Colour c2 = juce::Colour::fromString(active ? "#FF24262B" : "#FF1A1B1F");
    
    juce::ColourGradient grad (c1, 0, 0, c2, 0, bounds.getHeight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 4.0f);

    // LED Bar at top
    g.setColour (juce::Colour::fromString(active ? "#FFFF3333" : "#FF0F1012"));
    g.fillRoundedRectangle (bounds.getX() + 6.0f, bounds.getY() + 6.0f, bounds.getWidth() - 12.0f, 4.0f, 1.0f);

    // Highlight border outlines
    g.setColour (juce::Colour::fromString(active ? "#FF52555C" : "#FF323338"));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
}

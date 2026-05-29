#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "BeatFlowLookAndFeel.h"

// Custom LookAndFeel for the Red control sliders (Tempo Rate and Gain Level)
class RedSliderLookAndFeel : public BeatFlowLookAndFeel
{
public:
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        float trackHeight = 6.0f;
        float trackY = bounds.getCentreY() - trackHeight * 0.5f;
        float trackX = minSliderPos;
        float trackW = maxSliderPos - minSliderPos;

        // Background track (dark charcoal)
        g.setColour (juce::Colour (0xFF141518));
        g.fillRoundedRectangle (trackX, trackY, trackW, trackHeight, 3.0f);

        // Progress fill (bright red/orange glow)
        if (sliderPos > trackX)
        {
            g.setColour (juce::Colour (0xFFFF3344));
            g.fillRoundedRectangle (trackX, trackY, sliderPos - trackX, trackHeight, 3.0f);
        }

        // Circular Red Thumb
        float thumbSize = 14.0f;
        float thumbX = sliderPos - thumbSize * 0.5f;
        float thumbY = bounds.getCentreY() - thumbSize * 0.5f;
        
        g.setColour (juce::Colour (0xFFFF3344));
        g.fillEllipse (thumbX, thumbY, thumbSize, thumbSize);

        // Inner thumb core (white dot)
        g.setColour (juce::Colours::white);
        g.fillEllipse (thumbX + 4.5f, thumbY + 4.5f, 5.0f, 5.0f);
    }
};

class ControlBarComponent : public juce::Component, public juce::Timer
{
public:
    ControlBarComponent (BonesAudioProcessor& p) : processor (p)
    {
        setLookAndFeel (&lookAndFeel);

        // 1. Play Button
        playButton.setClickingTogglesState (true);
        playButton.onClick = [this] {
            processor.getSequencerClock().setPlaying (playButton.getToggleState());
        };
        addAndMakeVisible (playButton);

        // 2. Tap Tempo Button
        tapTempoButton.setButtonText ("TAP\nTEMPO");
        tapTempoButton.onClick = [this] {
            triggerTapTempo();
        };
        addAndMakeVisible (tapTempoButton);

        // 3. Generate Beat Button
        generateBeatButton.setButtonText ("GENERATE BEAT");
        generateBeatButton.onClick = [this] {
            auto& matrix = processor.getStepMatrix();
            processor.getProbabilityEngine().mutate (matrix);
            if (onGridChanged) onGridChanged();
        };
        addAndMakeVisible (generateBeatButton);

        // 4. Reset Grid Button
        resetGridButton.setButtonText ("RESET GRID");
        resetGridButton.onClick = [this] {
            auto& matrix = processor.getStepMatrix();
            for (auto& lane : matrix.lanes)
            {
                for (auto& step : lane.steps)
                {
                    step.active = false;
                    step.velocity = 0;
                }
            }
            if (onGridChanged) onGridChanged();
        };
        addAndMakeVisible (resetGridButton);

        // 5. Tempo Slider & Badge
        tempoSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        tempoSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        tempoSlider.setRange (60.0, 180.0, 1.0);
        tempoSlider.setValue (processor.getSequencerClock().getBpm(), juce::dontSendNotification);
        tempoSlider.setLookAndFeel (&redLaf);
        tempoSlider.onValueChange = [this] {
            processor.getSequencerClock().setBpm (tempoSlider.getValue());
            updateTempoBadge();
        };
        addAndMakeVisible (tempoSlider);

        tempoLabel.setText ("TEMPO RATE", juce::dontSendNotification);
        tempoLabel.setFont (juce::FontOptions ("Consolas", 10.0f, juce::Font::bold));
        tempoLabel.setColour (juce::Label::textColourId, juce::Colour (0xFF8C9199));
        addAndMakeVisible (tempoLabel);

        tempoBadge.setFont (juce::FontOptions ("Consolas", 11.0f, juce::Font::bold));
        tempoBadge.setColour (juce::Label::textColourId, juce::Colour (0xFFECECEF));
        tempoBadge.setColour (juce::Label::backgroundColourId, juce::Colour (0xFF141518));
        tempoBadge.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (tempoBadge);
        updateTempoBadge();

        // 6. Gain Slider & Badge
        gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        gainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        gainSlider.setRange (0.0, 1.0, 0.01);
        gainSlider.setValue (processor.masterGain.load(), juce::dontSendNotification);
        gainSlider.setLookAndFeel (&redLaf);
        gainSlider.onValueChange = [this] {
            processor.masterGain.store ((float)gainSlider.getValue());
            updateGainBadge();
        };
        addAndMakeVisible (gainSlider);

        gainLabel.setText ("GAIN LEVEL", juce::dontSendNotification);
        gainLabel.setFont (juce::FontOptions ("Consolas", 10.0f, juce::Font::bold));
        gainLabel.setColour (juce::Label::textColourId, juce::Colour (0xFF8C9199));
        addAndMakeVisible (gainLabel);

        gainBadge.setFont (juce::FontOptions ("Consolas", 11.0f, juce::Font::bold));
        gainBadge.setColour (juce::Label::textColourId, juce::Colour (0xFFECECEF));
        gainBadge.setColour (juce::Label::backgroundColourId, juce::Colour (0xFF141518));
        gainBadge.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (gainBadge);
        updateGainBadge();

        startTimerHz (30);
    }

    ~ControlBarComponent() override
    {
        stopTimer();
        tempoSlider.setLookAndFeel (nullptr);
        gainSlider.setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
    }

    std::function<void()> onGridChanged;

    void timerCallback() override
    {
        // Keep buttons & sliders in sync with actual processor states
        bool isPlaying = processor.getSequencerClock().isPlaying();
        if (playButton.getToggleState() != isPlaying)
        {
            playButton.setToggleState (isPlaying, juce::dontSendNotification);
            repaint();
        }

        double bpm = processor.getSequencerClock().getBpm();
        if (!tempoSlider.isMouseButtonDown() && std::abs (tempoSlider.getValue() - bpm) > 0.01)
        {
            tempoSlider.setValue (bpm, juce::dontSendNotification);
            updateTempoBadge();
        }

        float gain = processor.masterGain.load();
        if (!gainSlider.isMouseButtonDown() && std::abs (gainSlider.getValue() - gain) > 0.01)
        {
            gainSlider.setValue (gain, juce::dontSendNotification);
            updateGainBadge();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        
        // Background panel (dark pill outline matching screenshot)
        g.setColour (juce::Colour (0xFF1A1B1F));
        g.fillRoundedRectangle (bounds, 8.0f);
        
        g.setColour (juce::Colour (0xFF24262B));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);

        // Draw custom Play Button Icon
        drawPlayButtonIcon (g);

        // Draw custom Speaker Icon
        drawSpeakerIcon (g);
    }

    void resized() override
    {
        // Layout: [Play] [Tap Tempo] [Generate] [Reset] [Tempo Slider] [Gain Slider]
        int h = getHeight();
        int margin = 8;
        
        // 1. Play Button: perfectly square, matches height minus margin
        int btnSize = h - margin * 2;
        playButton.setBounds (margin + 4, margin, btnSize, btnSize);

        // 2. Tap Tempo
        int tapW = 60;
        tapTempoButton.setBounds (playButton.getRight() + 8, margin, tapW, btnSize);

        // 3. Generate Beat (Mutate)
        int genW = 140;
        generateBeatButton.setBounds (tapTempoButton.getRight() + 8, margin, genW, btnSize);

        // 4. Reset Grid (Clear)
        int rstW = 100;
        resetGridButton.setBounds (generateBeatButton.getRight() + 8, margin, rstW, btnSize);

        // 5. Tempo Slider section: Label (top), Slider (bottom), Badge (right)
        int tempoX = resetGridButton.getRight() + 16;
        int sliderW = 140;
        
        tempoLabel.setBounds (tempoX, margin - 2, sliderW, 14);
        tempoSlider.setBounds (tempoX, margin + 12, sliderW, 20);
        
        int badgeW = 65;
        tempoBadge.setBounds (tempoX + sliderW + 6, margin + 4, badgeW, btnSize - 8);

        // 6. Gain Slider section: Speaker icon (left), Label (top), Slider (bottom), Badge (right)
        int speakerX = tempoBadge.getRight() + 12;
        speakerIconRect = juce::Rectangle<int> (speakerX, margin + (btnSize - 16) / 2, 16, 16);

        int gainX = speakerX + 22;
        int gainSliderW = 110;
        
        gainLabel.setBounds (gainX, margin - 2, gainSliderW, 14);
        gainSlider.setBounds (gainX, margin + 12, gainSliderW, 20);
        
        int gainBadgeW = 45;
        gainBadge.setBounds (gainX + gainSliderW + 6, margin + 4, gainBadgeW, btnSize - 8);
    }

private:
    void updateTempoBadge()
    {
        tempoBadge.setText (juce::String (juce::roundToInt (tempoSlider.getValue())) + " BPM", juce::dontSendNotification);
    }

    void updateGainBadge()
    {
        gainBadge.setText (juce::String (juce::roundToInt (gainSlider.getValue() * 100.0)) + "%", juce::dontSendNotification);
    }

    void triggerTapTempo()
    {
        double currentTime = juce::Time::getMillisecondCounterHiRes() * 0.001;
        for (int i = tapTimes.size() - 1; i >= 0; --i)
        {
            if (currentTime - tapTimes[i] > 2.0)
                tapTimes.remove (i);
        }
        tapTimes.add (currentTime);

        if (tapTimes.size() >= 2)
        {
            double totalDiff = 0.0;
            for (int i = 1; i < tapTimes.size(); ++i)
                totalDiff += (tapTimes[i] - tapTimes[i - 1]);
            
            double avgInterval = totalDiff / (tapTimes.size() - 1);
            if (avgInterval > 0.0)
            {
                double newBpm = 60.0 / avgInterval;
                newBpm = juce::jlimit (60.0, 180.0, newBpm);
                processor.getSequencerClock().setBpm (newBpm);
                tempoSlider.setValue (newBpm, juce::dontSendNotification);
                updateTempoBadge();
            }
        }
    }

    void drawPlayButtonIcon (juce::Graphics& g)
    {
        auto pb = playButton.getBounds().toFloat();
        
        // Custom draw play button background (light grey box)
        g.setColour (juce::Colour (0xFFE5E7EB));
        g.fillRoundedRectangle (pb, 6.0f);

        // Shadow border
        g.setColour (juce::Colour (0xFF9CA3AF));
        g.drawRoundedRectangle (pb.reduced (0.5f), 6.0f, 1.0f);

        // Draw Triangle Play or Square Stop
        g.setColour (juce::Colour (0xFF111827));
        
        auto center = pb.getCentre();
        if (playButton.getToggleState())
        {
            // Stop Icon: square
            float size = 10.0f;
            g.fillRect (center.x - size*0.5f, center.y - size*0.5f, size, size);
        }
        else
        {
            // Play Icon: triangle
            juce::Path path;
            path.startNewSubPath (center.x - 4.0f, center.y - 6.0f);
            path.lineTo (center.x + 6.0f, center.y);
            path.lineTo (center.x - 4.0f, center.y + 6.0f);
            path.closeSubPath();
            g.fillPath (path);
        }
    }

    void drawSpeakerIcon (juce::Graphics& g)
    {
        auto r = speakerIconRect.toFloat();
        
        g.setColour (juce::Colour (0xFF8C9199));
        
        // Speaker box
        juce::Path p;
        p.startNewSubPath (r.getX(), r.getY() + r.getHeight() * 0.35f);
        p.lineTo (r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.35f);
        p.lineTo (r.getX() + r.getWidth() * 0.65f, r.getY() + r.getHeight() * 0.1f);
        p.lineTo (r.getX() + r.getWidth() * 0.65f, r.getY() + r.getHeight() * 0.9f);
        p.lineTo (r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.65f);
        p.lineTo (r.getX(), r.getY() + r.getHeight() * 0.65f);
        p.closeSubPath();
        g.fillPath (p);

        // Sound waves
        juce::Path wave1;
        wave1.addCentredArc (r.getCentreX() + 2.0f, r.getCentreY(), r.getWidth() * 0.2f, r.getWidth() * 0.2f, 0.0f,
                             -juce::MathConstants<float>::halfPi * 0.5f, juce::MathConstants<float>::halfPi * 0.5f, true);
        g.strokePath (wave1, juce::PathStrokeType (1.0f));

        juce::Path wave2;
        wave2.addCentredArc (r.getCentreX() + 2.0f, r.getCentreY(), r.getWidth() * 0.4f, r.getWidth() * 0.4f, 0.0f,
                             -juce::MathConstants<float>::halfPi * 0.7f, juce::MathConstants<float>::halfPi * 0.7f, true);
        g.strokePath (wave2, juce::PathStrokeType (1.0f));
    }

    BonesAudioProcessor& processor;
    BeatFlowLookAndFeel lookAndFeel;
    RedSliderLookAndFeel redLaf;

    // We make the buttons transparent to overlays so they trigger our custom draw code
    class CustomButton : public juce::TextButton
    {
    public:
        CustomButton() : juce::TextButton() {}
        void paintButton (juce::Graphics&, bool, bool) override {} // Draw custom in parent paint
    };

    CustomButton playButton;
    juce::TextButton tapTempoButton;
    juce::TextButton generateBeatButton;
    juce::TextButton resetGridButton;
    
    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    juce::Label tempoBadge;

    juce::Slider gainSlider;
    juce::Label gainLabel;
    juce::Label gainBadge;
    juce::Rectangle<int> speakerIconRect;

    juce::Array<double> tapTimes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlBarComponent)
};

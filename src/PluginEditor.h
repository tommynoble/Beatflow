#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/BeatFlowLookAndFeel.h"
#include "ui/SequencerLane.h"
#include "ui/ControlBar.h"

//==============================================================================
// Exact SVG strings from index.html (3D metallic radial-gradient hardware icons)
namespace BeatFlowIcons
{
    inline const char* kick() { return
        R"SVG(<svg viewBox="0 0 48 48" xmlns="http://www.w3.org/2000/svg">
            <defs>
              <radialGradient id="kg" cx="38%" cy="32%" r="62%">
                <stop offset="0%" stop-color="#d8d4e0"/>
                <stop offset="50%" stop-color="#908c9c"/>
                <stop offset="100%" stop-color="#38363e"/>
              </radialGradient>
              <radialGradient id="kh" cx="35%" cy="30%" r="62%">
                <stop offset="0%" stop-color="#c0bcc8"/>
                <stop offset="100%" stop-color="#46444e"/>
              </radialGradient>
            </defs>
            <circle cx="24" cy="24" r="18" fill="url(#kg)" stroke="#0a0a0c" stroke-width="1.5"/>
            <circle cx="24" cy="24" r="12" fill="url(#kh)" stroke="rgba(0,0,0,0.6)" stroke-width="1"/>
            <ellipse cx="19" cy="19" rx="5" ry="3" fill="rgba(255,255,255,0.22)" transform="rotate(-20 19 19)"/>
            <line x1="10" y1="39" x2="7" y2="46" stroke="#888" stroke-width="2" stroke-linecap="round"/>
            <line x1="38" y1="39" x2="41" y2="46" stroke="#888" stroke-width="2" stroke-linecap="round"/>
        </svg>)SVG"; }

    inline const char* snare() { return
        R"SVG(<svg viewBox="0 0 48 48" xmlns="http://www.w3.org/2000/svg">
            <defs>
              <linearGradient id="sb" x1="0%" y1="0%" x2="0%" y2="100%">
                <stop offset="0%" stop-color="#9898a6"/>
                <stop offset="100%" stop-color="#363644"/>
              </linearGradient>
              <radialGradient id="sh" cx="35%" cy="30%" r="65%">
                <stop offset="0%" stop-color="#d0ccd8"/>
                <stop offset="100%" stop-color="#585666"/>
              </radialGradient>
            </defs>
            <rect x="8" y="20" width="32" height="11" rx="1" fill="url(#sb)" stroke="#0a0a0c" stroke-width="1"/>
            <ellipse cx="24" cy="20" rx="16" ry="5.5" fill="url(#sh)" stroke="#0a0a0c" stroke-width="1"/>
            <ellipse cx="20" cy="18" rx="5" ry="2" fill="rgba(255,255,255,0.26)" transform="rotate(-10 20 18)"/>
            <ellipse cx="24" cy="31" rx="16" ry="5.5" fill="#282634" stroke="#0a0a0c" stroke-width="1"/>
            <line x1="12" y1="28" x2="36" y2="33" stroke="rgba(255,255,255,0.28)" stroke-width="1"/>
            <line x1="12" y1="33" x2="36" y2="28" stroke="rgba(255,255,255,0.28)" stroke-width="1"/>
        </svg>)SVG"; }

    inline const char* hihat() { return
        R"SVG(<svg viewBox="0 0 48 48" xmlns="http://www.w3.org/2000/svg">
            <defs>
              <radialGradient id="hg" cx="35%" cy="28%" r="65%">
                <stop offset="0%" stop-color="#d0ccd8"/>
                <stop offset="100%" stop-color="#484656"/>
              </radialGradient>
            </defs>
            <ellipse cx="24" cy="17" rx="16" ry="5" fill="url(#hg)" stroke="#0a0a0c" stroke-width="1"/>
            <ellipse cx="20" cy="15" rx="5" ry="1.8" fill="rgba(255,255,255,0.3)" transform="rotate(-5 20 15)"/>
            <ellipse cx="24" cy="23" rx="16" ry="5" fill="#383644" stroke="#0a0a0c" stroke-width="1"/>
            <line x1="24" y1="28" x2="24" y2="44" stroke="#686676" stroke-width="2.5" stroke-linecap="round"/>
            <ellipse cx="24" cy="44" rx="4" ry="2" fill="#484656" stroke="#0a0a0c" stroke-width="1"/>
        </svg>)SVG"; }

    inline const char* perc() { return
        R"SVG(<svg viewBox="0 0 48 48" xmlns="http://www.w3.org/2000/svg">
            <defs>
              <linearGradient id="pg" x1="0%" y1="0%" x2="100%" y2="100%">
                <stop offset="0%" stop-color="#8a8896"/>
                <stop offset="100%" stop-color="#2c2a38"/>
              </linearGradient>
              <radialGradient id="ph" cx="35%" cy="30%" r="65%">
                <stop offset="0%" stop-color="#c4c0cc"/>
                <stop offset="100%" stop-color="#585666"/>
              </radialGradient>
            </defs>
            <path d="M15 14 Q13 32 17 42 Q24 47 31 42 Q35 32 33 14Z" fill="url(#pg)" stroke="#0a0a0c" stroke-width="1"/>
            <ellipse cx="24" cy="14" rx="9" ry="4" fill="url(#ph)" stroke="#0a0a0c" stroke-width="1"/>
            <ellipse cx="20" cy="12" rx="3" ry="1.5" fill="rgba(255,255,255,0.28)" transform="rotate(-10 20 12)"/>
        </svg>)SVG"; }
}

//==============================================================================
class BonesAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer,
                                   public juce::FileDragAndDropTarget
{
public:
    explicit BonesAudioProcessorEditor (BonesAudioProcessor&);
    ~BonesAudioProcessorEditor() override;

    void paint   (juce::Graphics&) override;
    void resized () override;

    // FileDragAndDropTarget overrides
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragMove (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    struct DragOutButton : public juce::Component
    {
        DragOutButton (BonesAudioProcessorEditor& ed) : editor (ed) {}

        bool isHovered = false;

        void mouseEnter (const juce::MouseEvent&) override
        {
            isHovered = true;
            repaint();
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            isHovered = false;
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            const float r = 14.0f; // matches border-radius: 14px in HTML exactly

            // Draw button body background (hovered or normal metallic gradient)
            juce::ColourGradient grad;
            if (isHovered)
            {
                grad = juce::ColourGradient (
                    juce::Colour (0xFF332F3B), 0.f, 0.f,
                    juce::Colour (0xFF201E28), 0.f, b.getHeight(), false);
            }
            else
            {
                grad = juce::ColourGradient (
                    juce::Colour (0xFF2A2830), 0.f, 0.f,
                    juce::Colour (0xFF1A1820), 0.f, b.getHeight(), false);
            }
            g.setGradientFill (grad);
            g.fillRoundedRectangle (b, r);

            // Subtle border: #3a3840
            g.setColour (juce::Colour (0xFF3A3840));
            g.drawRoundedRectangle (b, r, 1.0f);

            // Draw the two vertical lines (|| drag indicator) on the left
            g.setColour (juce::Colours::white.withAlpha (0.2f));
            float linesX = b.getX() + 20.f;
            float centerY = b.getCentreY();
            g.fillRect (linesX, centerY - 14.f, 3.5f, 28.f);
            g.fillRect (linesX + 8.f, centerY - 14.f, 3.5f, 28.f);

            // Draw texts: "DRAG OUT TO DAW" and "(MIDI / AUDIO STEMS)"
            g.setColour (juce::Colour (0xFFC8C4CE)); // #c8c4ce in HTML
            g.setFont (juce::Font (juce::FontOptions ("Helvetica Neue", 12.f, juce::Font::bold))); // 12px in HTML
            g.drawText ("DRAG OUT TO DAW", linesX + 26.f, b.getY() + 12.f, b.getWidth() - linesX - 32.f, 18.f, juce::Justification::centredLeft);

            g.setColour (juce::Colour (0xFF48454F)); // #48454f in HTML
            g.setFont (juce::Font (juce::FontOptions ("Helvetica Neue", 10.f, juce::Font::plain))); // 10px in HTML
            g.drawText ("(MIDI / AUDIO STEMS)", linesX + 26.f, b.getY() + 29.f, b.getWidth() - linesX - 32.f, 14.f, juce::Justification::centredLeft);
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.getDistanceFromDragStart() > 10)
            {
                auto& matrix = editor.processor.getStepMatrix();
                double bpm = editor.processor.getSequencerClock().getBpm();
                auto file = editor.processor.getExportService().exportMIDI (matrix, bpm);
                
                if (file.existsAsFile())
                {
                    juce::StringArray files;
                    files.add (file.getFullPathName());
                    juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
                }
            }
        }

        BonesAudioProcessorEditor& editor;
    };

    //==========================================================================
    void timerCallback() override;
    void refreshStepGrid();
    void paintHeader (juce::Graphics&, juce::Rectangle<int> card);

    //==========================================================================
    BonesAudioProcessor& processor;

    // Sliders & Custom components
    juce::Slider complexitySlider, grooveSlider;
    DragOutButton dragOutButton;

    std::unique_ptr<SequencerLaneComponent> lanes[4];
    ControlBarComponent controlBar;

    bool onPageB = false;
    int hoveredFileDragLane = -1;

    void mouseDown (const juce::MouseEvent& e) override;

    BeatFlowLookAndFeel lookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BonesAudioProcessorEditor)
};


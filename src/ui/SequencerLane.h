#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "StepButton.h"

static constexpr const char *kLaneTrackNames[4] = {"KICK", "SNARE", "HI-HAT", "PERC"};
static constexpr const char *kLaneWavePaths[4] = {
    "M0,12 L5,12 L8,4 L12,20 L16,2 L20,22 L24,8 L28,16 L32,10 L36,14 L40,12 "
    "L44,12 L48,7 L52,17 L56,12 L60,12 L64,9 L68,15 L72,12 L76,12 L80,12",
    "M0,12 L5,12 L8,6 L12,18 L16,4 L20,20 L24,10 L28,14 L32,8 L36,16 L40,12 "
    "L44,12 L48,5 L52,19 L56,12 L60,12 L64,11 L68,13 L72,12 L76,12 L80,12",
    "M0,12 L4,4 L8,20 L12,4 L16,20 L20,4 L24,20 L28,4 L32,20 L36,4 L40,20 "
    "L44,4 L48,20 L52,4 L56,20 L60,4 L64,20 L68,12 L72,12 L76,12 L80,12",
    "M0,12 L5,12 L9,8 L13,16 L17,6 L21,18 L25,10 L29,14 L33,12 L37,12 L41,9 "
    "L45,15 L49,12 L53,12 L57,8 L61,16 L65,12 L69,12 L73,12 L77,12 L80,12"};

class SequencerLaneComponent : public juce::Component
{
public:
    SequencerLaneComponent (int index, BonesAudioProcessor& p) 
        : laneIndex (index), processor (p)
    {
        for (int s = 0; s < 16; ++s)
        {
            auto& btn = steps[s];
            btn.instrument = laneIndex;
            btn.onToggle = [this, s] { handleStepToggle (s); };
            addAndMakeVisible (btn);
        }
    }

    void setPage (bool isPageB)
    {
        if (onPageB != isPageB)
        {
            onPageB = isPageB;
            refreshStepStates();
        }
    }

    void setFileDragHovered (bool hovered)
    {
        if (isFileDragHoveredState != hovered)
        {
            isFileDragHoveredState = hovered;
            repaint();
        }
    }

    void refreshStepStates()
    {
        auto& matrix = processor.getStepMatrix();
        if (laneIndex >= (int)matrix.lanes.size()) return;
        
        const auto& lane = matrix.lanes[(size_t)laneIndex];
        int currentPlayStep = (int)matrix.currentStep;

        for (int s = 0; s < 16; ++s)
        {
            int realIdx = s + (onPageB ? 16 : 0);
            if (realIdx < (int)lane.steps.size())
            {
                const auto& step = lane.steps[(size_t)realIdx];
                steps[s].stepActive = step.active;
                steps[s].velocity   = step.active ? (float)step.velocity / 127.0f : 0.0f;
            }

            // Set playhead state
            steps[s].isPlayhead = (processor.getSequencerClock().isPlaying() && (currentPlayStep == realIdx));
            steps[s].repaint();
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        float w = bounds.getWidth();
        float h = bounds.getHeight();

        auto& matrix = processor.getStepMatrix();
        if (laneIndex >= (int)matrix.lanes.size()) return;
        const auto& laneData = matrix.lanes[(size_t)laneIndex];

        // Mute / Solo logic status
        bool anySoloed = false;
        for (const auto& l : matrix.lanes) { if (l.soloed) { anySoloed = true; break; } }
        
        bool isMuted  = laneData.muted;
        bool isSoloed = laneData.soloed;
        bool isActive = !isMuted && (!anySoloed || isSoloed);

        // LED circle bounds
        const float ledX = 14.f;
        const float ledY = 10.f;
        const float ledSize = 31.f;
        
        // 1. LED indicator background (outer circle)
        g.setColour (juce::Colour(0xFF0F0E12));
        g.fillEllipse (ledX, ledY, ledSize, ledSize);
        g.setColour (juce::Colour(0xFF26242C));
        g.drawEllipse (ledX, ledY, ledSize, ledSize, 1.f);

        // Inner glowing core
        juce::Colour ledOnColor = isSoloed ? juce::Colour(0xFFFFAA22) : (isMuted ? juce::Colour(0xFFEF4444) : juce::Colour(0xFF39D353));
        juce::Colour ledOffColor = ledOnColor.withAlpha (0.15f);
        
        const float coreSize = 13.f;
        g.setColour (isActive ? ledOnColor : ledOffColor);
        g.fillEllipse (ledX + (ledSize - coreSize)/2.f, ledY + (ledSize - coreSize)/2.f, coreSize, coreSize);

        if (isActive)
        {
            const float glowSize = 15.f;
            juce::Colour glowColor = isSoloed ? juce::Colour(0x44FFAA22) : juce::Colour(0x4439D353);
            g.setColour (glowColor);
            g.fillEllipse (ledX - (glowSize - ledSize)/2.f, ledY - (glowSize - ledSize)/2.f, glowSize, glowSize);
        }

        // Soloed / Muted indicator text
        if (isSoloed)
        {
            g.setFont (juce::Font (juce::FontOptions ("Inter", 8.f, juce::Font::bold)));
            g.setColour (juce::Colour(0xFFFFAA22));
            g.drawText ("S", (int)ledX - 12, (int)ledY + 8, 10, 16, juce::Justification::centred);
        }
        else if (isMuted)
        {
            g.setFont (juce::Font (juce::FontOptions ("Inter", 8.f, juce::Font::bold)));
            g.setColour (juce::Colour(0xFFEF4444));
            g.drawText ("M", (int)ledX - 12, (int)ledY + 8, 10, 16, juce::Justification::centred);
        }

        // 2. Drag & Drop Highlight glow
        if (isFileDragHoveredState)
        {
            g.setColour (juce::Colour (0x22A855F7));
            g.fillRoundedRectangle (2.0f, 2.0f, w - 4.0f, h - 4.0f, 8.f);
            g.setColour (juce::Colour (0xFF9F8CF2));
            g.drawRoundedRectangle (2.0f, 2.0f, w - 4.0f, h - 4.0f, 8.f, 1.5f);
        }

        // 3. Track name / Custom sample name label
        g.setFont (juce::Font (juce::FontOptions ("Inter", 11.f, juce::Font::bold)));
        g.setColour (isActive ? juce::Colour(0xFFB8B4BE) : juce::Colour(0xFF55525A));
        const float textX = ledX + ledSize + 12.f; 
        const float textW = 55.f;

        juce::String trackLabel = kLaneTrackNames[laneIndex];
        juce::String sampleName = processor.getSampler().getSampleName (laneIndex);
        if (sampleName.isNotEmpty())
            trackLabel = sampleName;

        g.drawText (trackLabel, (int)textX, 10, (int)textW, 16, juce::Justification::centredLeft);

        // 4. Custom volume bar
        const float volX = textX;
        const float volY = 32.f;
        const float volW = 55.f;
        const float volH = 4.f;

        g.setColour (juce::Colour(0xFF0C0A0E));
        g.fillRoundedRectangle (volX, volY, volW, volH, 2.f);
        g.setColour (juce::Colour(0xFF222026));
        g.drawRoundedRectangle (volX, volY, volW, volH, 2.f, 1.f);

        if (laneData.volume > 0.0f)
        {
            float fillW = volW * laneData.volume;
            g.setColour (isSoloed ? juce::Colour(0xFFFFAA22) : juce::Colour(0xFF9F8CF2));
            g.fillRoundedRectangle (volX, volY, fillW, volH, 2.f);
        }

        // 5. Waveform SVG drawing
        const float wvX  = textX + textW + 14.f;
        const float wvW  = 80.f;
        const float wvY  = h / 2.0f;
        const float wvH  = h * 0.45f;
        const float scX  = 1.0f;
        const float scY  = wvH / 24.f;

        juce::Path wvPath;
        juce::String pathStr (kLaneWavePaths[laneIndex]);
        juce::StringArray tokens;
        tokens.addTokens (pathStr, " ", "");
        bool first = true;
        for (int ti = 0; ti < tokens.size(); ++ti)
        {
            auto tok = tokens[ti].trim();
            if (tok.startsWith ("M") || tok.startsWith ("L"))
                tok = tok.substring (1);
            auto parts = juce::StringArray::fromTokens (tok, ",", "");
            if (parts.size() == 2)
            {
                float px = wvX + parts[0].getFloatValue() * scX;
                float py = wvY + (parts[1].getFloatValue() - 12.f) * scY;
                if (first) { wvPath.startNewSubPath (px, py); first = false; }
                else        wvPath.lineTo (px, py);
            }
        }
        g.setColour (juce::Colour(0xFF4A5268).withAlpha (0.35f));
        g.strokePath (wvPath, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void resized() override
    {
        // Layout step grid starting from x = 222
        int startX = 222;
        int stepW = (getWidth() - startX) / 16;
        int stepH = stepW; // Square buttons
        int stepY = (getHeight() - stepH) / 2;

        for (int s = 0; s < 16; ++s)
        {
            steps[s].setBounds (startX + s * stepW, stepY, stepW, stepH);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const float ledX = 14.f;
        const float ledY = 10.f;
        const float ledSize = 31.f;

        // LED Click: Mute/Solo
        if (e.x >= ledX && e.x <= ledX + ledSize && e.y >= ledY && e.y <= ledY + ledSize)
        {
            auto& matrix = processor.getStepMatrix();
            if (e.mods.isRightButtonDown() || e.mods.isCommandDown() || e.mods.isAltDown())
            {
                matrix.lanes[(size_t)laneIndex].soloed = !matrix.lanes[(size_t)laneIndex].soloed;
            }
            else
            {
                matrix.lanes[(size_t)laneIndex].muted = !matrix.lanes[(size_t)laneIndex].muted;
            }
            repaint();
            return;
        }

        // Volume bar Click
        const float volX = ledX + ledSize + 12.f;
        const float volY = 32.f;
        const float volW = 55.f;
        const float volH = 4.f;

        if (e.x >= volX && e.x <= volX + volW && e.y >= volY - 5.0f && e.y <= volY + volH + 5.0f)
        {
            isDraggingVolume = true;
            updateVolumeFromMouseX (e.x);
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (isDraggingVolume)
        {
            updateVolumeFromMouseX (e.x);
        }
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        isDraggingVolume = false;
    }

    void loadIconForStep (int stepIndex, const char* svgSrc)
    {
        if (stepIndex >= 0 && stepIndex < 16)
        {
            steps[stepIndex].loadIcon (svgSrc);
        }
    }

private:
    void handleStepToggle (int stepIdx)
    {
        auto& matrix = processor.getStepMatrix();
        int realIdx = stepIdx + (onPageB ? 16 : 0);
        if (laneIndex < (int)matrix.lanes.size() && realIdx < NUM_STEPS)
        {
            auto& cell = matrix.lanes[(size_t)laneIndex].steps[(size_t)realIdx];
            cell.active = steps[stepIdx].stepActive;
            cell.velocity = cell.active ? (int)(steps[stepIdx].velocity * 127.f) : 0;
        }
    }

    void updateVolumeFromMouseX (int mouseX)
    {
        const float volX = 14.f + 31.f + 12.f;
        const float volW = 55.f;
        float vol = (float)(mouseX - volX) / volW;
        auto& matrix = processor.getStepMatrix();
        matrix.lanes[(size_t)laneIndex].volume = juce::jlimit (0.f, 1.f, vol);
        repaint();
    }

    int laneIndex;
    BonesAudioProcessor& processor;
    StepButton steps[16];
    bool onPageB = false;
    bool isFileDragHoveredState = false;
    bool isDraggingVolume = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SequencerLaneComponent)
};

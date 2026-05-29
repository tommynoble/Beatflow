/**
 * @file BeatFlowLookAndFeel.h
 * @brief Custom JUCE LookAndFeel_V4 implementing the BeatFlow/Bones design system.
 *
 * Colour palette (from design guide):
 *   Background    #1A1B1F   — primary dark slate
 *   Panel/Card    #24262B   — component surface
 *   Grid Housing  #1C1D22   — inner recessed surfaces
 *   Accent Amber  #FFAA22   — primary interactive glow
 *   Accent Bright #FFC044   — highlight core
 *   Accent Rose   #EF4444   — mute / danger
 *   Subtitle text #8C9199   — secondary labels
 *   Border        #3E4147   — panel borders
 *
 * Drop into any PluginEditor via:
 *   BeatFlowLookAndFeel laf;
 *   setLookAndFeel (&laf);          // constructor
 *   setLookAndFeel (nullptr);       // destructor — MUST be called before ~laf
 */

#pragma once
#include <JuceHeader.h>

class BeatFlowLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BeatFlowLookAndFeel()
    {
        // ── Window / background ─────────────────────────────────────────────
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xFF1A1B1F));

        // ── Labels ──────────────────────────────────────────────────────────
        setColour (juce::Label::textColourId,            juce::Colour (0xFFECECEF));
        setColour (juce::Label::backgroundColourId,      juce::Colour (0x00000000));

        // ── TextButtons ─────────────────────────────────────────────────────
        setColour (juce::TextButton::buttonColourId,     juce::Colour (0xFF24262B));
        setColour (juce::TextButton::buttonOnColourId,   juce::Colour (0xFFFFAA22));
        setColour (juce::TextButton::textColourOffId,    juce::Colour (0xFFE1E2E5));
        setColour (juce::TextButton::textColourOnId,     juce::Colour (0xFF1A1B1F));

        // ── Sliders ─────────────────────────────────────────────────────────
        setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (0xFFFFAA22));
        setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xFF3E4147));
        setColour (juce::Slider::trackColourId,               juce::Colour (0xFF3E4147));
        setColour (juce::Slider::thumbColourId,               juce::Colour (0xFFE1E2E5));
        setColour (juce::Slider::backgroundColourId,          juce::Colour (0xFF1C1D22));

        // ── ComboBox ────────────────────────────────────────────────────────
        setColour (juce::ComboBox::backgroundColourId,   juce::Colour (0xFF24262B));
        setColour (juce::ComboBox::outlineColourId,      juce::Colour (0xFF3E4147));
        setColour (juce::ComboBox::textColourId,         juce::Colour (0xFFE1E2E5));
        setColour (juce::ComboBox::arrowColourId,        juce::Colour (0xFF8C9199));
        setColour (juce::PopupMenu::backgroundColourId,  juce::Colour (0xFF1B1C20));
        setColour (juce::PopupMenu::textColourId,        juce::Colour (0xFF8C9199));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xFF2D3036));
        setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (0xFFFFAA22));
    }

    //==========================================================================
    // Buttons
    //==========================================================================

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto bounds     = button.getLocalBounds().toFloat();
        auto cornerSize = 5.0f;

        juce::Colour c1 = backgroundColour;
        juce::Colour c2 = backgroundColour.darker (0.15f);

        if (button.getToggleState() || shouldDrawButtonAsDown)
        {
            c1 = juce::Colour (0xFFFFB93C);
            c2 = juce::Colour (0xFFFFAA22);
        }
        else if (shouldDrawButtonAsHighlighted)
        {
            c1 = c1.brighter (0.08f);
            c2 = c2.brighter (0.02f);
        }

        juce::ColourGradient grad (c1, 0.0f, 0.0f,
                                   c2, 0.0f, bounds.getHeight(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, cornerSize);

        // Dark hardware border
        g.setColour (juce::Colour (0xFF1A1B1F));
        g.drawRoundedRectangle (bounds.reduced (0.5f), cornerSize, 1.0f);

        // 3D top-edge specular
        g.setColour (juce::Colour (button.getToggleState() ? 0x88FFFFFF : 0x1FFFFFFF));
        g.drawLine (bounds.getX() + 2.0f, bounds.getY() + 1.0f,
                    bounds.getRight() - 2.0f, bounds.getY() + 1.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        juce::Font f (juce::FontOptions ("Consolas",
                      static_cast<float> (juce::jmin (11, buttonHeight / 2)),
                      juce::Font::bold));
        f.setExtraKerningFactor (0.05f);
        return f;
    }

    //==========================================================================
    // Rotary Slider (BPM knob / parameter dials)
    //==========================================================================

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider&) override
    {
        auto bounds    = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
        auto radius    = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centreX   = bounds.getCentreX();
        auto centreY   = bounds.getCentreY();
        auto lineW     = 3.5f;
        auto arcRadius = radius - lineW * 0.5f;

        // 1. Background arc track
        juce::Path bgArc;
        bgArc.addCentredArc (centreX, centreY, arcRadius, arcRadius,
                             0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xFF24262B));
        g.strokePath (bgArc, juce::PathStrokeType (lineW,
                      juce::PathStrokeType::curved,
                      juce::PathStrokeType::butt));

        // 2. Active amber value arc
        auto activeAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        if (activeAngle > rotaryStartAngle)
        {
            juce::Path valArc;
            valArc.addCentredArc (centreX, centreY, arcRadius, arcRadius,
                                  0.0f, rotaryStartAngle, activeAngle, true);
            g.setColour (juce::Colour (0xFFFFAA22));
            g.strokePath (valArc, juce::PathStrokeType (lineW,
                          juce::PathStrokeType::curved,
                          juce::PathStrokeType::rounded));
        }

        // 3. Inner knob cap
        auto knobRadius = radius - 6.0f;
        auto knobRect   = juce::Rectangle<float> (centreX - knobRadius, centreY - knobRadius,
                                                   knobRadius * 2.0f, knobRadius * 2.0f);
        g.setColour (juce::Colour (0xFF1C1D22));
        g.fillEllipse (knobRect);

        g.setColour (juce::Colour (0xFF3E4147));
        g.drawEllipse (knobRect, 1.0f);

        // 4. Amber pointer needle
        juce::Path pointer;
        auto pointerLen = knobRadius * 0.7f;
        pointer.startNewSubPath (centreX, centreY - pointerLen);
        pointer.lineTo          (centreX, centreY - pointerLen * 0.3f);

        g.setColour (juce::Colour (0xFFFFAA22));
        g.strokePath (pointer,
                      juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded),
                      juce::AffineTransform::rotation (activeAngle, centreX, centreY));
    }

    //==========================================================================
    // Linear Slider (Volume / groove tracks)
    //==========================================================================

    void drawLinearSlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        
        // Track height: 10px (border-radius: 5px)
        float trackHeight = 10.0f;
        float trackY = bounds.getCentreY() - trackHeight * 0.5f;
        float trackX = minSliderPos;
        float trackW = maxSliderPos - minSliderPos;
        
        // Background track: gradient from #060508 to #141218
        juce::ColourGradient trackBg (
            juce::Colour (0xFF060508), trackX, trackY,
            juce::Colour (0xFF141218), trackX, trackY + trackHeight, false);
        g.setGradientFill (trackBg);
        g.fillRoundedRectangle (trackX, trackY, trackW, trackHeight, 5.0f);
        
        // Track border: #060508
        g.setColour (juce::Colour (0xFF060508));
        g.drawRoundedRectangle (trackX, trackY, trackW, trackHeight, 5.0f, 1.0f);

        // Progress fill: linear-gradient(90deg,#2a2830,#3a3645)
        if (sliderPos > trackX)
        {
            juce::ColourGradient fillGrad (
                juce::Colour (0xFF2A2830), trackX, trackY,
                juce::Colour (0xFF3A3645), sliderPos, trackY, false);
            g.setGradientFill (fillGrad);
            g.fillRoundedRectangle (trackX, trackY, sliderPos - trackX, trackHeight, 5.0f);
        }

        // Slider Thumb: 48px wide, 26px high, border-radius 7px
        float thumbW = 48.0f;
        float thumbH = 26.0f;
        float thumbX = sliderPos - thumbW * 0.5f;
        float thumbY = bounds.getCentreY() - thumbH * 0.5f;
        auto thumbRect = juce::Rectangle<float> (thumbX, thumbY, thumbW, thumbH);

        // ── Glow (subtle amber/purple glow around the thumb when hovered/dragged) ────
        if (slider.isMouseOverOrDragging())
        {
            // Outer glow layer 1
            g.setColour (juce::Colour (0x1FFFAA22)); // semi-transparent amber glow
            g.fillRoundedRectangle (thumbRect.expanded (5.0f), 10.0f);
            
            // Outer glow layer 2
            g.setColour (juce::Colour (0x0CFFC044));
            g.fillRoundedRectangle (thumbRect.expanded (8.0f), 12.0f);
        }

        // ── Thumb Body (chrome-reflection metallic gradient) ─────────────────────
        juce::ColourGradient thumbGrad (
            juce::Colour (0xFF8C8A94), thumbX, thumbY,
            juce::Colour (0xFF1A191F), thumbX, thumbY + thumbH, false);
        thumbGrad.addColour (0.15f, juce::Colour (0xFF5A5862)); // silver-gray reflection
        thumbGrad.addColour (0.48f, juce::Colour (0xFF3A3840)); // dark band
        thumbGrad.addColour (0.52f, juce::Colour (0xFF6A6872)); // bright shiny peak
        thumbGrad.addColour (0.75f, juce::Colour (0xFF2A282F)); // dark metallic gray
        g.setGradientFill (thumbGrad);
        g.fillRoundedRectangle (thumbRect, 7.0f);

        // Thumb border: 1px solid #0a090c
        g.setColour (juce::Colour (0xFF0A090C));
        g.drawRoundedRectangle (thumbRect, 7.0f, 1.0f);

        // Specular inset highlights (bright white edge highlight on top)
        g.setColour (juce::Colour (0x60FFFFFF));
        g.drawLine (thumbX + 2.0f, thumbY + 1.0f, thumbX + thumbW - 2.0f, thumbY + 1.0f, 1.0f);

        // Grip pattern
        float cx = thumbRect.getCentreX();
        float cy = thumbRect.getCentreY();

        // Left grip line (alpha 0.2)
        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.fillRect (cx - 6.0f, cy - 6.0f, 1.5f, 12.0f);

        // Right grip line (alpha 0.2)
        g.fillRect (cx + 4.5f, cy - 6.0f, 1.5f, 12.0f);

        // Center grip line glow shadow (glowing amber!)
        g.setColour (juce::Colour (0x66FFAA22));
        g.fillRect (cx - 2.0f, cy - 9.0f, 4.0f, 18.0f); // soft amber glow underlay

        // Center grip line core (bright white-amber core!)
        g.setColour (juce::Colour (0xFFFFEECC));
        g.fillRect (cx - 0.75f, cy - 8.0f, 1.5f, 16.0f);
    }

    //==========================================================================
    // Label
    //==========================================================================

    juce::Font getLabelFont (juce::Label& label) override
    {
        return juce::Font (juce::FontOptions ("Consolas", label.getFont().getHeight(),
                                               juce::Font::plain));
    }
};

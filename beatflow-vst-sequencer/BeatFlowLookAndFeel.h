/**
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

    /**
     * @brief Draws sleek, rounded rectangular buttons resembling the Web dashboard components.
     */
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, 
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, 
                               bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        auto cornerSize = 5.0f;

        // Determine correct gradient styles matching the Amber/Orange button sets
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

        // Standard dark hardware borders
        g.setColour (juce::Colour::fromString ("#FF1A1B1F"));
        g.drawRoundedRectangle (bounds.reduced (0.5f), cornerSize, 1.0f);
        
        // Top highlight glare line, giving it a physical 3D relief
        g.setColour (juce::Colour::fromString (button.getToggleState() ? "#88FFFFFF" : "#1FFFFFFF"));
        g.drawLine (bounds.getX() + 2, bounds.getY() + 1, bounds.getWidth() - 2, bounds.getY() + 1, 1.0f);
    }

    /**
     * @brief custom font configuration matching "Space Grotesk" or standard tech typography.
     */
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        juce::Font font ("Consolas", static_cast<float> (juce::jmin (11, buttonHeight / 2)), juce::Font::bold);
        font.setExtraKerningFactor (0.05f);
        return font;
    }

    /**
     * @brief Renders the custom circular rotary dials.
     */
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

        // 1. Draw outer background channel/track
        juce::Path backgroundArc;
        backgroundArc.addCentredArc (toX, toY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour::fromString ("#FF24262B"));
        g.strokePath (backgroundArc, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        // 2. Draw active glowing progression track (matching BPM slider orange highlights)
        auto activeAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        if (activeAngle > rotaryStartAngle)
        {
            juce::Path valueArc;
            valueArc.addCentredArc (toX, toY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, activeAngle, true);
            g.setColour (juce::Colour::fromString ("#FFFFAA22"));
            g.strokePath (valueArc, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 3. Draw inner knob caps
        auto knobRadius = radius - 6.0f;
        g.setColour (juce::Colour::fromString ("#FF1C1D22"));
        g.fillEllipses (juce::Rectangle<float> (toX - knobRadius, toY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f));

        g.setColour (juce::Colour::fromString ("#FF3E4147"));
        g.drawEllipses (juce::Rectangle<float> (toX - knobRadius, toY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f), 1.0f);

        // 4. Pointer marker needle
        juce::Path pointer;
        auto pointerLength = knobRadius * 0.7f;
        pointer.startNewSubPath (toX, toY - pointerLength);
        pointer.lineTo (toX, toY - pointerLength * 0.3f);
        g.setColour (juce::Colour::fromString ("#FFFFAA22"));
        g.strokePath (pointer, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), 
                      juce::AffineTransform::rotation (activeAngle, toX, toY));
    }

    /**
     * @brief Custom linear volume slider drawing matching horizontal web tracks
     */
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        auto trackHeight = 4.0f;

        // Draw track channel
        g.setColour (juce::Colour::fromString ("#FF1C1D22"));
        auto trackY = bounds.getCentreY() - trackHeight * 0.5f;
        g.fillRoundedRectangle (bounds.getX(), trackY, bounds.getWidth(), trackHeight, 2.0f);

        // Draw filled progression
        g.setColour (juce::Colour::fromString ("#FFFFAA22"));
        g.fillRoundedRectangle (bounds.getX(), trackY, sliderPos - bounds.getX(), trackHeight, 2.0f);

        // Draw slider thumb knob
        auto thumbSize = 14.0f;
        auto thumbX = sliderPos - thumbSize * 0.5f;
        auto thumbY = bounds.getCentreY() - thumbSize * 0.5f;
        g.setColour (juce::Colour::fromString ("#FFE1E2E5"));
        g.fillEllipses (juce::Rectangle<float> (thumbX, thumbY, thumbSize, thumbSize));

        g.setColour (juce::Colour::fromString ("#FFFFAA22"));
        g.drawEllipses (juce::Rectangle<float> (thumbX, thumbY, thumbSize, thumbSize), 1.5f);
    }
};

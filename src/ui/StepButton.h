#pragma once
#include <JuceHeader.h>

/** Metallic neumorphic step button — matches index.html exactly */
struct StepButton : public juce::Component
{
    bool  stepActive  = false;
    bool  isPlayhead  = false;
    float velocity    = 0.85f;      // 0-1
    int   instrument  = 0;          // 0=kick 1=snare 2=hihat 3=perc
    bool  isBeatStep  = false;      // beat-grid highlight (steps 4,8,12,16)

    std::function<void()> onToggle;
    std::unique_ptr<juce::Drawable> icon;

    void loadIcon (const char* svg)
    {
        auto xml = juce::XmlDocument::parse (svg);
        if (xml) icon = juce::Drawable::createFromSVG (*xml);
    }

    float dragStartVelocity = 0.85f;
    juce::Point<int> dragStartPos;

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown())
        {
            if (stepActive)
            {
                dragStartVelocity = velocity;
                dragStartPos = e.getScreenPosition();
            }
            return;
        }
        stepActive = !stepActive;
        velocity   = stepActive ? 0.85f : 0.f;
        if (onToggle) onToggle();
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown() && stepActive)
        {
            auto deltaY = dragStartPos.y - e.getScreenPosition().y;
            float deltaVel = (float)deltaY / 150.0f; // 150px covering the full velocity range
            velocity = juce::jlimit (0.05f, 1.0f, dragStartVelocity + deltaVel);
            if (onToggle) onToggle();
            repaint();
        }
    }

    void mouseWheelMove (const juce::MouseEvent&,
                         const juce::MouseWheelDetails& w) override
    {
        if (stepActive)
        {
            velocity = juce::jlimit (0.05f, 1.0f, velocity + (float)w.deltaY * 0.06f);
            if (onToggle) onToggle();
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        const float r = 11.0f;

        //── Button body gradient ─────────────────────────────────────────
        juce::ColourGradient bodyGrad;
        if (isPlayhead)
        {
            // Purple-tinted playing highlight (exact from CSS .step.playing)
            bodyGrad = juce::ColourGradient (
                juce::Colour(0xFF4A4655), 0.f, 0.f,
                juce::Colour(0xFF181520), 0.f, b.getHeight(), false);
        }
        else if (stepActive)
        {
            // .step.on gradient
            bodyGrad = juce::ColourGradient (
                juce::Colour(0xFF686470), 0.f, 0.f,
                juce::Colour(0xFF4E4A58), 0.f, b.getHeight() * 0.25f, false);
            bodyGrad.addColour (0.65, juce::Colour(0xFF3A3644));
            bodyGrad.addColour (1.0,  juce::Colour(0xFF262330));
        }
        else
        {
            // .step base gradient
            bodyGrad = juce::ColourGradient (
                juce::Colour(0xFF3C3A42), 0.f, 0.f,
                juce::Colour(0xFF2A2830), 0.f, b.getHeight() * 0.28f, false);
            bodyGrad.addColour (0.65, juce::Colour(0xFF201E26));
            bodyGrad.addColour (1.0,  juce::Colour(0xFF161419));
        }
        g.setGradientFill (bodyGrad);
        g.fillRoundedRectangle (b, r);

        //── Border ────────────────────────────────────────────────────────
        g.setColour (isPlayhead
            ? juce::Colour (0xFF605880)
            : juce::Colour (0xFF0A090C));
        g.drawRoundedRectangle (b, r, 1.0f);

        //── Top sheen (::before) — white-to-transparent in top 45% ───────
        auto sheenAlpha = stepActive ? 0.20f : 0.07f;
        juce::ColourGradient sheen (juce::Colours::white.withAlpha(sheenAlpha), 0.f, 0.f,
                                     juce::Colours::transparentWhite, 0.f, b.getHeight()*0.45f, false);
        g.saveState();
        juce::Path clipPath;
        clipPath.addRoundedRectangle (b, r);
        g.reduceClipRegion (clipPath);
        g.setGradientFill (sheen);
        g.fillRect (b.withHeight(b.getHeight() * 0.45f));
        g.restoreState();

        //── Playhead glow outline ─────────────────────────────────────────
        if (isPlayhead)
        {
            g.setColour (juce::Colour (0x33A08CFF));
            g.drawRoundedRectangle (b.expanded (1.f), r + 1.f, 2.0f);
        }

        //── SVG icon ─────────────────────────────────────────────────────
        if (icon)
        {
            auto iconB = b.reduced (b.getWidth() * 0.17f);
            iconB.setY (b.getY() + b.getHeight() * 0.12f);
            iconB.setHeight (b.getHeight() * 0.64f);
            float baseAlpha = stepActive ? (0.55f + velocity * 0.45f) : 0.2f;
            icon->drawWithin (g, iconB, juce::RectanglePlacement::centred, baseAlpha);
        }

        //── Active step glow outline ───────────────────────────────────────
        if (stepActive)
        {
            g.setColour (juce::Colour (0x33A08CFF));
            g.drawRoundedRectangle (b.expanded (1.f), r + 1.f, 2.0f);
        }

        //── Velocity bar (bottom, white, scaleX = velocity) ──────────────
        if (stepActive)
        {
            float velW = (b.getWidth() - 4.f) * velocity;
            juce::Colour velCol = juce::Colour (0xFF8C8AFF).withAlpha (0.55f);
            g.setColour (velCol);
            g.fillRoundedRectangle (b.getX() + 2.f,
                                    b.getBottom() - 5.f,
                                    velW, 3.f, 1.5f);
        }
    }
};

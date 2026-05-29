#include "PluginEditor.h"
#include "ui/SequencerLane.h"
#include "ui/ControlBar.h"

static constexpr const char *kTrackNames[4] = {"KICK", "SNARE", "HI-HAT", "PERC"};
static constexpr const char *kWavePaths[4] = {
    "M0,12 L5,12 L8,4 L12,20 L16,2 L20,22 L24,8 L28,16 L32,10 L36,14 L40,12 "
    "L44,12 L48,7 L52,17 L56,12 L60,12 L64,9 L68,15 L72,12 L76,12 L80,12",
    "M0,12 L5,12 L8,6 L12,18 L16,4 L20,20 L24,10 L28,14 L32,8 L36,16 L40,12 "
    "L44,12 L48,5 L52,19 L56,12 L60,12 L64,11 L68,13 L72,12 L76,12 L80,12",
    "M0,12 L4,4 L8,20 L12,4 L16,20 L20,4 L24,20 L28,4 L32,20 L36,4 L40,20 "
    "L44,4 L48,20 L52,4 L56,20 L60,4 L64,20 L68,12 L72,12 L76,12 L80,12",
    "M0,12 L5,12 L9,8 L13,16 L17,6 L21,18 L25,10 L29,14 L33,12 L37,12 L41,9 "
    "L45,15 L49,12 L53,12 L57,8 L61,16 L65,12 L69,12 L73,12 L77,12 L80,12"};

//==============================================================================
BonesAudioProcessorEditor::BonesAudioProcessorEditor (BonesAudioProcessor &p)
    : AudioProcessorEditor (&p), processor (p), dragOutButton (*this), controlBar (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (960, 600);

    // Complexity / Groove sliders (interactive, paint-styled)
    for (auto *s : {&complexitySlider, &grooveSlider})
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setRange (0.0, 100.0, 1.0);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);
    }
    complexitySlider.setValue (processor.getStepMatrix().complexity * 100.0,
                              juce::dontSendNotification);
    grooveSlider.setValue (processor.getStepMatrix().groove * 100.0,
                          juce::dontSendNotification);
    
    complexitySlider.onValueChange = [this] {
        auto& matrix = processor.getStepMatrix();
        matrix.complexity = (float)complexitySlider.getValue() / 100.f;
        processor.getProbabilityEngine().setComplexity (matrix.complexity);
        processor.getProbabilityEngine().mutate (matrix);
        refreshStepGrid();
        repaint();
    };
    
    grooveSlider.onValueChange = [this] {
        auto& matrix = processor.getStepMatrix();
        matrix.groove = (float)grooveSlider.getValue() / 100.f;
        processor.getProbabilityEngine().setGroove (matrix.groove);
        processor.getProbabilityEngine().mutate (matrix);
        refreshStepGrid();
        repaint();
    };

    addAndMakeVisible (dragOutButton);
    addAndMakeVisible (controlBar);

    // Build step grid - load real SVG icons
    const char *svgSrc[4] = {BeatFlowIcons::kick(), BeatFlowIcons::snare(),
                             BeatFlowIcons::hihat(), BeatFlowIcons::perc()};

    for (int lane = 0; lane < 4; ++lane)
    {
        lanes[lane] = std::make_unique<SequencerLaneComponent> (lane, processor);
        addAndMakeVisible (lanes[lane].get());
        for (int s = 0; s < 16; ++s)
        {
            lanes[lane]->loadIconForStep (s, svgSrc[lane]);
        }
    }

    controlBar.onGridChanged = [this] {
        refreshStepGrid();
        repaint();
    };

    refreshStepGrid();
    startTimerHz (30);
}

BonesAudioProcessorEditor::~BonesAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BonesAudioProcessorEditor::refreshStepGrid()
{
    for (int lane = 0; lane < 4; ++lane)
    {
        if (lanes[lane])
        {
            lanes[lane]->setPage (onPageB);
            lanes[lane]->refreshStepStates();
        }
    }
}

void BonesAudioProcessorEditor::timerCallback()
{
    // Follow playhead logic: auto page flip disabled to focus on Page 1
    if (!complexitySlider.isMouseButtonDown())
    {
        double val = processor.getStepMatrix().complexity * 100.0;
        double currentVal = complexitySlider.getValue();
        if (std::abs (currentVal - val) > 0.01)
        {
            double newVal = currentVal + 0.15 * (val - currentVal);
            complexitySlider.setValue (newVal, juce::dontSendNotification);
        }
    }
    
    if (!grooveSlider.isMouseButtonDown())
    {
        double val = processor.getStepMatrix().groove * 100.0;
        double currentVal = grooveSlider.getValue();
        if (std::abs (currentVal - val) > 0.01)
        {
            double newVal = currentVal + 0.15 * (val - currentVal);
            grooveSlider.setValue (newVal, juce::dontSendNotification);
        }
    }

    refreshStepGrid();
    repaint();
}

void BonesAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Body: radial dark background matching index.html
    juce::ColourGradient bg (juce::Colour (0xFF1F1E22), getWidth() * 0.5f, getHeight() * 0.3f,
                             juce::Colour (0xFF0D0C0E), getWidth() * 0.5f, (float)getHeight(), true);
    g.setGradientFill (bg);
    g.fillAll();

    // Plugin card centered inside the window
    auto card = getLocalBounds().reduced (30, 30).toFloat();
    const float cardX = card.getX();
    const float cardY = card.getY();
    const float cardW = card.getWidth();

    juce::ColourGradient cardGrad (juce::Colour (0xFF2A292E), 0.f, cardY,
                                   juce::Colour (0xFF111012), 0.f, card.getBottom(), false);
    cardGrad.addColour (0.45, juce::Colour (0xFF1A191D));
    g.setGradientFill (cardGrad);
    g.fillRoundedRectangle (card, 20.f);
    g.setColour (juce::Colour (0xFF3A3840));
    g.drawRoundedRectangle (card, 20.f, 1.f);

    // Inner sheen line at top
    g.setColour (juce::Colour (0x12FFFFFF));
    g.drawHorizontalLine ((int)cardY + 1, cardX + 20.f, card.getRight() - 20.f);

    //── HEADER ───────────────────────────────────────────────────────────────
    paintHeader (g, card.toNearestInt());

    //── TRAY housing ─────────────────────────────────────────────────────────
    const int trayX = (int)cardX + 20, trayY = (int)cardY + 16 + 76;
    const int trayW = (int)cardW - 40;
    const int trayH = 300;
    juce::ColourGradient trayGrad (juce::Colour (0xFF0E0D10), (float)trayX, (float)trayY,
                                   juce::Colour (0xFF111013), (float)trayX, (float) (trayY + trayH), false);
    trayGrad.addColour (0.6, juce::Colour (0xFF161419));
    g.setGradientFill (trayGrad);
    g.fillRoundedRectangle ((float)trayX, (float)trayY, (float)trayW, (float)trayH, 14.f);
    g.setColour (juce::Colour (0xFF0A090C));
    g.drawRoundedRectangle ((float)trayX, (float)trayY, (float)trayW, (float)trayH, 14.f, 1.f);

    //── Custom Header Controls (PAGE) ──────────────────────────
    auto drawBtn = [&g] (const juce::String& text, float x, float y, float w, float h, bool highlight)
    {
        auto b = juce::Rectangle<float> (x, y, w, h);
        juce::ColourGradient btnGrad;
        if (highlight)
        {
            btnGrad = juce::ColourGradient (juce::Colour (0xFF4A4655), 0.f, y,
                                            juce::Colour (0xFF181520), 0.f, y + h, false);
        }
        else
        {
            btnGrad = juce::ColourGradient (juce::Colour (0xFF2A2830), 0.f, y,
                                            juce::Colour (0xFF1A1820), 0.f, y + h, false);
        }
        g.setGradientFill (btnGrad);
        g.fillRoundedRectangle (b, 4.f);
        g.setColour (juce::Colour (0xFF3A3840));
        g.drawRoundedRectangle (b, 4.f, 1.0f);
        g.setColour (highlight ? juce::Colour (0xFFE8E5E0) : juce::Colour (0xFF908C9C));
        g.setFont (juce::Font (juce::FontOptions ("Inter", 10.f, juce::Font::bold)));
        g.drawText (text, b, juce::Justification::centred);
    };

    drawBtn (onPageB ? "PAGE 2" : "PAGE 1", (float) (trayX + 12), (float) (trayY + 6), 60.f, 22.f, onPageB);

    //── Step markers row ─────────────────────────────────────────────────────
    const float contentX = trayX + 12.f;
    const float labelColW = 190.f;
    const float gap = 4.f;
    const float stepAreaX = contentX + labelColW + gap;
    const float totalStepAreaW = (trayW - 24.f) - labelColW - gap;
    const float stepW = (totalStepAreaW - 15.f * gap) / 16.f;
    const int markerY = trayY + 8;
    
    // Show only beat markers: 4,8,10,12,14,16
    const int shown[] = {3,7,9,11,13,15};
    g.setFont (juce::Font (juce::FontOptions ("Inter", 9.f, juce::Font::bold)));
    int currentPlayStep = (int)processor.getStepMatrix().currentStep;
    for (int s = 0; s < 16; ++s)
    {
        bool show = false;
        for (int x : shown) { if (x == s) { show = true; break; } }
        if (!show) continue;
        int realIdx = s + (onPageB ? 16 : 0);
        bool isCur = processor.getSequencerClock().isPlaying() && (realIdx == currentPlayStep);
        g.setColour (isCur ? juce::Colour (0xFFE8E5E0) : juce::Colour (0xFF50484F));
        g.drawText (juce::String (s + 1), (int) (stepAreaX + s * (stepW + gap)), markerY, (int)stepW, 14,
                    juce::Justification::centred);
    }

    //── Bottom controls section label ─────────────────────────────────────────
    const int ctrlY = trayY + trayH + 24;
    g.setFont (juce::Font (juce::FontOptions ("Inter", 10.f, juce::Font::bold)));
    g.setColour (juce::Colour (0xFF6B6870));

    // Complexity label + value
    g.drawText ("COMPLEXITY", (int)cardX + 28, ctrlY, 150, 16, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xFFC8C4CE));
    g.setFont (juce::Font (juce::FontOptions ("Inter", 13.f, juce::Font::bold)));
    g.drawText (juce::String ((int)complexitySlider.getValue()) + "%",
                (int)cardX + 28 + 290 - 60, ctrlY, 60, 16, juce::Justification::centredRight);

    g.setFont (juce::Font (juce::FontOptions ("Inter", 10.f, juce::Font::bold)));
    g.setColour (juce::Colour (0xFF6B6870));
    g.drawText ("GROOVE", (int)cardX + 346, ctrlY, 150, 16, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xFFC8C4CE));
    g.setFont (juce::Font (juce::FontOptions ("Inter", 13.f, juce::Font::bold)));
    g.drawText (juce::String ((int)grooveSlider.getValue()) + "%",
                (int)cardX + 346 + 290 - 60, ctrlY, 60, 16, juce::Justification::centredRight);
}

void BonesAudioProcessorEditor::paintHeader (juce::Graphics& g, juce::Rectangle<int> card)
{
    const int kTop = card.getY() + 16;
    g.setColour (juce::Colour (0x0AFFFFFF));
    g.drawHorizontalLine (kTop + 64, card.getX() + 32.f, card.getRight() - 32.f);

    // BEATFLOW logo
    juce::AttributedString logo;
    logo.setJustification (juce::Justification::centredLeft);
    logo.append ("BEAT", juce::Font (juce::FontOptions ("Helvetica Neue", 26.f, juce::Font::bold)),
                 juce::Colour (0xFFE8E5E0));
    logo.append ("FLOW", juce::Font (juce::FontOptions ("Helvetica Neue", 26.f, juce::Font::bold)),
                 juce::Colour (0xFF6B6870));
    juce::TextLayout tl;
    tl.createLayout (logo, 200.f);
    tl.draw (g, juce::Rectangle<float> (card.getX() + 32.f, (float) (kTop + 16), 200.f, 40.f));

    // Genre pill
    auto pillX = card.getX() + card.getWidth() / 2.f - 100.f;
    juce::ColourGradient pillGrad (juce::Colour (0xFF302E35), pillX, (float) (kTop + 22),
                                   juce::Colour (0xFF1E1C22), pillX, (float) (kTop + 54), false);
    g.setGradientFill (pillGrad);
    g.fillRoundedRectangle (pillX, (float) (kTop + 22), 200.f, 32.f, 16.f);
    g.setColour (juce::Colour (0xFF48454F));
    g.drawRoundedRectangle (pillX, (float) (kTop + 22), 200.f, 32.f, 16.f, 1.f);
    g.setFont (juce::Font (juce::FontOptions ("Inter", 11.f, juce::Font::plain)));
    g.setColour (juce::Colour (0xFF7A7582));
    g.drawText ("Genre:", pillX + 14, kTop + 22, 50, 32, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions ("Inter", 12.f, juce::Font::bold)));
    g.setColour (juce::Colour (0xFFE8E5E0));
    g.drawText ("MELODIC TRAP", pillX + 64, kTop + 22, 110, 32, juce::Justification::centredLeft);

    // Dropdown arrow
    juce::Path arrow;
    arrow.startNewSubPath (pillX + 172.f, kTop + 34.f);
    arrow.lineTo (pillX + 177.f, kTop + 39.f);
    arrow.lineTo (pillX + 182.f, kTop + 34.f);
    g.setColour (juce::Colour (0xFF7A7582));
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Cloud sync badge
    float cloudBadgeX = card.getRight() - 120.f;
    g.setColour (juce::Colour (0xFFA855F7));
    g.fillEllipse (cloudBadgeX, (float) (kTop + 32), 8.f, 8.f);
    g.setColour (juce::Colour (0x44A855F7));
    g.fillEllipse (cloudBadgeX - 3.f, (float) (kTop + 29), 14.f, 14.f);

    g.setColour (juce::Colour (0xFF6B6870));
    g.setFont (juce::Font (juce::FontOptions ("Helvetica Neue", 10.f, juce::Font::bold)));
    g.drawText ("CLOUD SYNC'D", (int)cloudBadgeX + 16, kTop + 18, 90, 36, juce::Justification::centredLeft);
}

void BonesAudioProcessorEditor::resized()
{
    auto card = getLocalBounds().reduced (30, 30);
    const int cardX = card.getX();
    const int cardY = card.getY();
    const int cardW = card.getWidth();

    const int kTop   = cardY + 16;
    const int trayX  = cardX + 20;
    const int trayY  = kTop + 76;
    const int trayW  = cardW - 40;
    const int trayH  = 300;
    const int laneH  = 56;
    const int laneGap = 8;
    const int lane0Y = trayY + 36;

    for (int lane = 0; lane < 4; ++lane)
    {
        int ly = lane0Y + lane * (laneH + laneGap);
        if (lanes[lane])
        {
            lanes[lane]->setBounds (trayX, ly, trayW, laneH);
        }
    }

    // Controls sit below tray
    const int ctrlY = trayY + trayH + 24;
    complexitySlider.setBounds (cardX + 28, ctrlY + 32, 290, 40);
    grooveSlider.setBounds (cardX + 346, ctrlY + 32, 290, 40);
    dragOutButton.setBounds (card.getRight() - 236, ctrlY + 16, 208, 56);

    // Control bar fits beautifully at the bottom of the card housing
    controlBar.setBounds (cardX + 20, card.getBottom() - 56, cardW - 40, 44);
}

void BonesAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    auto card = getLocalBounds().reduced (30, 30);
    const int cardX = card.getX();
    const int cardY = card.getY();
    const int trayX  = cardX + 20;
    const int trayY  = cardY + 16 + 76;

    // PAGE toggle button hit detection
    if (e.x >= trayX + 12 && e.x <= trayX + 72 && e.y >= trayY + 6 && e.y <= trayY + 28)
    {
        onPageB = !onPageB;
        refreshStepGrid();
        repaint();
    }
}

//==============================================================================
int getLaneIndexAt (int x, int y, juce::Rectangle<int> bounds)
{
    auto card = bounds.reduced (30, 30);
    const int cardX = card.getX();
    const int cardY = card.getY();
    const int trayX  = cardX + 20;
    const int trayY  = cardY + 16 + 76;
    const int trayW  = card.getWidth() - 40;
    const int laneH  = 56;
    const int laneGap = 8;
    const int lane0Y = trayY + 36;

    if (x < trayX || x > trayX + trayW)
        return -1;

    for (int i = 0; i < 4; ++i)
    {
        int ly = lane0Y + i * (laneH + laneGap);
        if (y >= ly && y <= ly + laneH)
            return i;
    }
    return -1;
}

bool BonesAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        juce::File file (f);
        auto ext = file.getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".mp3" || ext == ".m4a" || ext == ".aiff" || ext == ".aif" || ext == ".ogg")
            return true;
    }
    return false;
}

void BonesAudioProcessorEditor::fileDragEnter (const juce::StringArray&, int, int)
{
}

void BonesAudioProcessorEditor::fileDragMove (const juce::StringArray&, int x, int y)
{
    int lane = getLaneIndexAt (x, y, getLocalBounds());
    if (lane != hoveredFileDragLane)
    {
        if (hoveredFileDragLane != -1 && lanes[hoveredFileDragLane])
            lanes[hoveredFileDragLane]->setFileDragHovered (false);
        
        hoveredFileDragLane = lane;
        
        if (hoveredFileDragLane != -1 && lanes[hoveredFileDragLane])
            lanes[hoveredFileDragLane]->setFileDragHovered (true);
    }
}

void BonesAudioProcessorEditor::fileDragExit (const juce::StringArray&)
{
    if (hoveredFileDragLane != -1)
    {
        if (lanes[hoveredFileDragLane])
            lanes[hoveredFileDragLane]->setFileDragHovered (false);
        hoveredFileDragLane = -1;
    }
}

void BonesAudioProcessorEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    int lane = getLaneIndexAt (x, y, getLocalBounds());
    if (hoveredFileDragLane != -1 && lanes[hoveredFileDragLane])
        lanes[hoveredFileDragLane]->setFileDragHovered (false);
    hoveredFileDragLane = -1;
    
    if (lane != -1)
    {
        for (const auto& f : files)
        {
            juce::File file (f);
            auto ext = file.getFileExtension().toLowerCase();
            if (ext == ".wav" || ext == ".mp3" || ext == ".m4a" || ext == ".aiff" || ext == ".aif" || ext == ".ogg")
            {
                if (processor.getSampler().loadSample (lane, file))
                {
                    if (lanes[lane])
                        lanes[lane]->refreshStepStates();
                }
                break;
            }
        }
    }
    repaint();
}

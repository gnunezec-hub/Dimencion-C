#include "PluginEditor.h"

namespace
{
    const juce::Colour yellow (0xfff2c230), cyan (0xff19b5d8), pink (0xffe8318f), lilac (0xffb48ae8);

    juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }
}

DimensionCEditor::DimensionCEditor (DimensionCProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setSize (496, 700);
    setResizable (false, false);

    for (int i = 0; i < 4; ++i)
    {
        auto& b = modeButtons[(size_t) i];
        addAndMakeVisible (b);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1);
        b.onClick = [this, i] { setParam ("mode", (float) i); };
    }
    addAndMakeVisible (foot);
    foot.setClickingTogglesState (true);
    foot.onClick = [this] { setParam ("active", foot.getToggleState() ? 1.0f : 0.0f); };

    startTimerHz (30);
    timerCallback();
}

void DimensionCEditor::setParam (const juce::String& id, float v)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

void DimensionCEditor::timerCallback()
{
    const int mode = juce::jlimit (0, 3, (int) proc.apvts.getRawParameterValue ("mode")->load());
    const bool active = proc.apvts.getRawParameterValue ("active")->load() > 0.5f;
    for (int i = 0; i < 4; ++i)
        if (modeButtons[(size_t) i].getToggleState() != (i == mode))
            modeButtons[(size_t) i].setToggleState (i == mode, juce::dontSendNotification);
    if (foot.getToggleState() != active)
        foot.setToggleState (active, juce::dontSendNotification);
    if (mode != lastMode || active != lastActive)
    {
        lastMode = mode;
        lastActive = active;
        repaint();
    }
}

void DimensionCEditor::resized()
{
    for (int i = 0; i < 4; ++i)
        modeButtons[(size_t) i].setBounds (ox + 60 + 80 * i + 8, oy + 122, 64, 48);
    foot.setBounds (ox + 40, oy + 436, 360, 215);
}

void DimensionCEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff151515));
    g.addTransform (juce::AffineTransform::translation ((float) ox, (float) oy));

    // Seccion superior: borde morado claro + panel negro
    g.setColour (juce::Colour (0xff9b5fd6));
    g.fillRoundedRectangle (30.0f, 0.0f, 380.0f, 240.0f, 16.0f);
    g.setColour (juce::Colour (0xff121212));
    g.fillRoundedRectangle (40.0f, 10.0f, 360.0f, 190.0f, 8.0f);

    // Cuerpo inferior morado oscuro
    const juce::Rectangle<float> body (0.0f, 200.0f, 440.0f, 480.0f);
    g.setColour (juce::Colour (0xff4a1566));
    g.fillRoundedRectangle (body, 26.0f);
    g.setColour (juce::Colour (0xff8e44c4));
    g.drawRoundedRectangle (body.reduced (2.0f), 24.0f, 4.0f);

    {
        juce::Graphics::ScopedSaveState s (g);
        juce::Path clip;
        clip.addRoundedRectangle (body.reduced (4.0f), 22.0f);
        g.reduceClipRegion (clip);
        g.addTransform (juce::AffineTransform::translation (4.0f, 204.0f));

        auto circle = [&] (float cx, float cy, float r, juce::Colour c)
        { g.setColour (c); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r); };
        auto poly = [&] (std::initializer_list<juce::Point<float>> pts, juce::Colour c)
        {
            juce::Path p; bool first = true;
            for (auto pt : pts) { if (first) { p.startNewSubPath (pt); first = false; } else p.lineTo (pt); }
            p.closeSubPath();
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (5.0f, juce::PathStrokeType::mitered));
        };
        auto plus = [&] (float cx, float cy)
        {
            g.setColour (juce::Colours::white);
            g.drawLine (cx - 8, cy, cx + 8, cy, 3.0f);
            g.drawLine (cx, cy - 8, cx, cy + 8, 3.0f);
        };

        // Decoracion estilo Memphis
        circle (90, 165, 46, yellow);  circle (190, 48, 34, yellow);  circle (424, 330, 30, yellow);
        circle (392, 100, 16, cyan);
        poly ({ { 216, 22 }, { 242, 48 }, { 216, 74 }, { 190, 48 } }, cyan);
        poly ({ { 360, 112 }, { 384, 136 }, { 360, 160 }, { 336, 136 } }, cyan);
        poly ({ { 14, 150 }, { 50, 96 }, { 78, 150 } }, pink);
        poly ({ { 352, 222 }, { 396, 178 }, { 420, 222 } }, pink);
        poly ({ { 300, 470 }, { 350, 440 }, { 380, 470 } }, pink);
        plus (128, 92);  plus (30, 428);  plus (404, 428);

        // Pastillas lilas con texto
        g.setColour (lilac);
        g.fillRoundedRectangle (10.0f, 24.0f, 170.0f, 48.0f, 24.0f);
        g.fillRoundedRectangle (252.0f, 24.0f, 170.0f, 48.0f, 24.0f);
        g.fillRoundedRectangle (46.0f, 116.0f, 340.0f, 92.0f, 46.0f);
        g.setColour (juce::Colours::black);
        g.setFont (bold (22.0f));
        g.drawText ("OUTPUT", 62, 24, 110, 48, juce::Justification::centredLeft);
        g.drawText ("INPUT", 268, 24, 100, 48, juce::Justification::centredLeft);
        g.drawArrow (juce::Line<float> (52.0f, 48.0f, 26.0f, 48.0f), 4.0f, 14.0f, 12.0f);
        g.drawArrow (juce::Line<float> (402.0f, 48.0f, 376.0f, 48.0f), 4.0f, 14.0f, 12.0f);
        g.setFont (bold (44.0f));
        g.drawText ("Dimension C", 46, 116, 340, 92, juce::Justification::centred);
    }

    // Conectores laterales
    for (float x : { -22.0f, 438.0f })
    {
        g.setColour (juce::Colour (0xff9a9a9a));
        g.fillRoundedRectangle (x, 232.0f, 24.0f, 56.0f, 4.0f);
        g.setColour (juce::Colour (0xff333333));
        g.drawRoundedRectangle (x, 232.0f, 24.0f, 56.0f, 4.0f, 2.0f);
    }

    // Perilla inferior
    g.setColour (juce::Colour (0xff111111));
    g.fillRoundedRectangle (188.0f, 668.0f, 64.0f, 22.0f, 4.0f);
    g.setColour (juce::Colour (0xff2e2e2e));
    for (int x = 192; x < 248; x += 8) g.fillRect ((float) x, 668.0f, 4.0f, 22.0f);

    // CHECK + LED
    g.setColour (juce::Colour (0xfff2f2f2));
    g.setFont (bold (15.0f));
    g.drawText ("CHECK", 140, 20, 160, 18, juce::Justification::centred);
    if (lastActive)
    {
        g.setColour (juce::Colour (0xffe5352b).withAlpha (0.3f));
        g.fillEllipse (205.0f, 36.0f, 30.0f, 30.0f);
    }
    g.setColour (lastActive ? juce::Colour (0xffe5352b) : juce::Colour (0xff5a1410));
    g.fillEllipse (211.0f, 42.0f, 18.0f, 18.0f);
    g.setColour (juce::Colours::black);
    g.drawEllipse (211.0f, 42.0f, 18.0f, 18.0f, 2.0f);

    // Numeros 1-4 (el modo activo se ilumina en amarillo)
    g.setFont (bold (26.0f));
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (i == lastMode ? yellow : juce::Colour (0xfff2f2f2));
        g.drawText (juce::String (i + 1), 60 + 80 * i, 84, 80, 30, juce::Justification::centred);
    }
}

#pragma once
#include <array>
#include "PluginProcessor.h"

// Boton rectangular negro numerado (el numero se dibuja en el editor, encima del boton)
class ModeButton : public juce::Button
{
public:
    ModeButton() : juce::Button ("mode") {}
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        const bool on = getToggleState();
        g.setColour (on ? juce::Colour (0xff1c1c1c) : juce::Colour (0xff2b2b2b));
        g.fillRoundedRectangle (b, 6.0f);
        g.setColour (on ? juce::Colour (0xff101010) : juce::Colour (0xff5a5a5a));
        g.fillRoundedRectangle (b.withHeight (on ? 3.0f : 7.0f).reduced (2.0f, 0.0f), 3.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (b, 6.0f, 2.0f);
    }
};

// Pedal de pie grande: activa / desactiva el efecto
class FootButton : public juce::Button
{
public:
    FootButton() : juce::Button ("foot") {}
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.5f);
        g.setColour (getToggleState() ? juce::Colour (0xff0d0d0d) : juce::Colour (0xff1a1a1a));
        g.fillRoundedRectangle (b, 14.0f);
        g.setColour (juce::Colour (0xff2a2a2a));
        g.drawRoundedRectangle (b.reduced (6.0f), 10.0f, 1.5f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (b, 14.0f, 3.0f);
    }
};

class DimensionCEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DimensionCEditor (DimensionCProcessor&);
    ~DimensionCEditor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setParam (const juce::String& id, float plainValue);

    DimensionCProcessor& proc;
    std::array<ModeButton, 4> modeButtons;
    FootButton foot;
    bool lastActive = true;
    int lastMode = -1;
    static constexpr int ox = 28, oy = 10;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DimensionCEditor)
};

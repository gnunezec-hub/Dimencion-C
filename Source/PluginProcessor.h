#pragma once
#include <array>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

struct ModePreset { float rateHz; float depthMs; };

class DimensionCProcessor : public juce::AudioProcessor
{
public:
    DimensionCProcessor();
    ~DimensionCProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Dimension C"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Ajusta estos valores de oido: velocidad (Hz) y profundidad (ms) de cada modo
    static constexpr ModePreset presets[4] = { { 0.40f, 0.30f }, { 0.50f, 0.55f }, { 0.65f, 0.80f }, { 0.90f, 1.10f } };
    static constexpr float baseDelayMs = 5.5f;

    struct Voice
    {
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delay { 4096 };
        juce::dsp::IIR::Filter<float> lp;
    };
    std::array<Voice, 2> voices;

    std::atomic<float>* modeParam = nullptr;
    std::atomic<float>* activeParam = nullptr;
    juce::SmoothedValue<float> rateSm, depthSm, mixSm;
    double sr = 44100.0;
    float phase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DimensionCProcessor)
};

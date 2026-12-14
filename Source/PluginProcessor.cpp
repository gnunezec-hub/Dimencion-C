#include "PluginProcessor.h"
#include "PluginEditor.h"

DimensionCProcessor::DimensionCProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    modeParam = apvts.getRawParameterValue ("mode");
    activeParam = apvts.getRawParameterValue ("active");
}

juce::AudioProcessorValueTreeState::ParameterLayout DimensionCProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode",
                                                              juce::StringArray { "1", "2", "3", "4" }, 1));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "active", 1 }, "Active", true));
    return layout;
}

bool DimensionCProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void DimensionCProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 1 };
    for (auto& v : voices)
    {
        v.delay.prepare (spec);
        v.delay.reset();
        v.lp.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 7000.0f, 0.707f);
        v.lp.reset();
    }
    phase = 0.0f;
    const auto& p = presets[juce::jlimit (0, 3, (int) modeParam->load())];
    rateSm.reset (sampleRate, 0.05);
    depthSm.reset (sampleRate, 0.05);
    mixSm.reset (sampleRate, 0.02);
    rateSm.setCurrentAndTargetValue (p.rateHz);
    depthSm.setCurrentAndTargetValue (p.depthMs);
    mixSm.setCurrentAndTargetValue (activeParam->load() > 0.5f ? 1.0f : 0.0f);
}

void DimensionCProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const int mode = juce::jlimit (0, 3, (int) modeParam->load());
    rateSm.setTargetValue (presets[mode].rateHz);
    depthSm.setTargetValue (presets[mode].depthMs);
    mixSm.setTargetValue (activeParam->load() > 0.5f ? 1.0f : 0.0f);
    const float msToSamples = (float) sr * 0.001f;

    for (int n = 0; n < numSamples; ++n)
    {
        phase += rateSm.getNextValue() / (float) sr;
        if (phase >= 1.0f) phase -= 1.0f;
        const float lfo = std::sin (juce::MathConstants<float>::twoPi * phase);
        const float depth = depthSm.getNextValue();
        const float mix = mixSm.getNextValue();

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            const float in = data[n];
            const float sign = (ch == 0) ? 1.0f : -1.0f; // LFO en fase opuesta L/R = ensanchamiento
            auto& v = voices[(size_t) ch];
            v.delay.setDelay ((baseDelayMs + sign * lfo * depth) * msToSamples);
            v.delay.pushSample (0, in);
            float wet = v.delay.popSample (0);
            wet = v.lp.processSample (wet);
            data[n] = in * (1.0f - 0.3f * mix) + wet * 0.5f * mix;
        }
    }
}

juce::AudioProcessorEditor* DimensionCProcessor::createEditor() { return new DimensionCEditor (*this); }

void DimensionCProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DimensionCProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DimensionCProcessor(); }

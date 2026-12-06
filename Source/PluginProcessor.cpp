#include "PluginProcessor.h"
#include "AppInfo.h"
#include "PluginEditor.h"

KetilJTSynthAudioProcessor::KetilJTSynthAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), false)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", param::makeLayout()),
      engine (apvts)
{
}

KetilJTSynthAudioProcessor::~KetilJTSynthAudioProcessor() = default;

void KetilJTSynthAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

void KetilJTSynthAudioProcessor::releaseResources()
{
    engine.reset();
}

void KetilJTSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    engine.process (buffer, midi);
}

void KetilJTSynthAudioProcessor::processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::AudioBuffer<float> floatBuffer (buffer.getNumChannels(), buffer.getNumSamples());
    floatBuffer.clear();
    engine.process (floatBuffer, midi);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* dst = buffer.getWritePointer (ch);
        const auto* src = floatBuffer.getReadPointer (ch);
        for (int i = 0; i < floatBuffer.getNumSamples(); ++i)
            dst[i] = (double) src[i];
    }
}

juce::AudioProcessorEditor* KetilJTSynthAudioProcessor::createEditor()
{
    return new KetilJTSynthAudioProcessorEditor (*this);
}

void KetilJTSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (state.isValid())
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
}

void KetilJTSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KetilJTSynthAudioProcessor();
}

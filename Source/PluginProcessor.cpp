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

void KetilJTSynthAudioProcessor::trackMidiPulse (const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        const auto m = metadata.getMessage();
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (m.isNoteOn())
        {
            notePulse.lastNoteOnMs = now;
            notePulse.heldNotes = notePulse.heldNotes.load() + 1;
        }
        else if (m.isNoteOff())
        {
            notePulse.lastNoteOffMs = now;
            notePulse.heldNotes = juce::jmax (0, notePulse.heldNotes.load() - 1);
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            notePulse.lastNoteOffMs = now;
            notePulse.heldNotes = 0;
        }
    }
}

void KetilJTSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    trackMidiPulse (midi);
    engine.process (buffer, midi);

    // oppdater utgangsnivå for VU-måleren i GUI-en
    double sum = 0.0;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float s = buffer.getSample (ch, i);
            sum += (double) s * s;
        }
    const float rms = (float) std::sqrt (sum / (double) (buffer.getNumChannels() * juce::jmax (1, buffer.getNumSamples())));
    // VU-skala: rødt betyr «veldig høyt nå» (rms*2, rødt fra 0.9); rolig utladning
    outputLevel = std::max (juce::jmin (1.f, rms * 2.0f), outputLevel.load() * 0.985f);
}

void KetilJTSynthAudioProcessor::processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::AudioBuffer<float> floatBuffer (buffer.getNumChannels(), buffer.getNumSamples());
    floatBuffer.clear();
    trackMidiPulse (midi);
    engine.process (floatBuffer, midi);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* dst = buffer.getWritePointer (ch);
        const auto* src = floatBuffer.getReadPointer (ch);
        for (int i = 0; i < floatBuffer.getNumSamples(); ++i)
            dst[i] = (double) src[i];
    }

    double sum = 0.0;
    for (int ch = 0; ch < floatBuffer.getNumChannels(); ++ch)
        for (int i = 0; i < floatBuffer.getNumSamples(); ++i)
        {
            const float s = floatBuffer.getSample (ch, i);
            sum += (double) s * s;
        }
    const float rms = (float) std::sqrt (sum / (double) (floatBuffer.getNumChannels() * juce::jmax (1, floatBuffer.getNumSamples())));
    // VU-skala: rødt betyr «veldig høyt nå» (rms*2, rødt fra 0.9); rolig utladning
    outputLevel = std::max (juce::jmin (1.f, rms * 2.0f), outputLevel.load() * 0.985f);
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

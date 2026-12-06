#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SynthEngine.h"
#include "Params.h"
#include "NotePulse.h"

class KetilJTSynthAudioProcessor : public juce::AudioProcessor
{
public:
    KetilJTSynthAudioProcessor();
    ~KetilJTSynthAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    SynthEngine engine;
    std::atomic<float> outputLevel { 0.f };   // brukes av VU-måleren i GUI-en
    NotePulse notePulse;                       // brukes av ADSR-displayet i GUI-en

private:
    void trackMidiPulse (const juce::MidiBuffer& midi);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KetilJTSynthAudioProcessor)
};

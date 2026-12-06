#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/Widgets.h"
#include "ui/Sections.h"
#include "Presets.h"

class KetilJTSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit KetilJTSynthAudioProcessorEditor (KetilJTSynthAudioProcessor& p);
    ~KetilJTSynthAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    KetilJTSynthAudioProcessor& processor;
    SynthLookAndFeel laf;
    juce::LookAndFeel* oldLaf = nullptr;

    juce::Label presetLabel { {}, "Preset:" };
    juce::ComboBox presetBox;
    juce::TextButton tasksButton { "Oppgaver" };

    VcoSection    vco;
    FilterSection filter;
    AmpSection    amp;
    LfoSection    lfo;
    FxSection     fx;
    MasterSection master;

    TasksPanel tasksPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KetilJTSynthAudioProcessorEditor)
};

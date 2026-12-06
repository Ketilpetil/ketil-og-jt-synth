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
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;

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
    juce::Label hintBar;
    const juce::String defaultHint { UTF8STR ("Pek på en knapp, kontroll eller skjerm — så forklarer jeg hva den gjør, her nede.") };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KetilJTSynthAudioProcessorEditor)
};

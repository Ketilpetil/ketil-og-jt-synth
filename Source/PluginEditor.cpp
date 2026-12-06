#include "PluginEditor.h"
#include "AppInfo.h"

KetilJTSynthAudioProcessorEditor::KetilJTSynthAudioProcessorEditor (KetilJTSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      vco (p.apvts), filter (p.apvts), amp (p.apvts), lfo (p.apvts), fx (p.apvts), master (p.apvts, p.outputLevel)
{
    oldLaf = &juce::LookAndFeel::getDefaultLookAndFeel();
    juce::LookAndFeel::setDefaultLookAndFeel (&laf);
    setLookAndFeel (&laf);

    // plakaten øverst + kontroller
    presetLabel.setFont (juce::Font (juce::FontOptions (13.f)).withStyle (juce::Font::bold));
    presetLabel.setColour (juce::Label::textColourId, palette::plakatText);
    addAndMakeVisible (presetLabel);

    const auto& presets = getFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i)
        presetBox.addItem (presets[i].name, (int) i + 1);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        applyPreset (processor.apvts, presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    tasksButton.onClick = [this]
    {
        tasksPanel.setVisible (! tasksPanel.isVisible());
        if (tasksPanel.isVisible())
        {
            tasksPanel.toFront (true);
            tasksButton.setButtonText ("Lukk oppgaver");
        }
        else
            tasksButton.setButtonText ("Oppgaver");
    };
    addAndMakeVisible (tasksButton);

    addAndMakeVisible (vco);
    addAndMakeVisible (filter);
    addAndMakeVisible (amp);
    addAndMakeVisible (lfo);
    addAndMakeVisible (fx);
    addAndMakeVisible (master);

    tasksPanel.setVisible (false);
    addChildComponent (tasksPanel);

    // forklaringslinje øverst, rett under plakaten
    hintBar.setFont (juce::Font (juce::FontOptions (13.5f)).withStyle (juce::Font::bold));
    hintBar.setColour (juce::Label::textColourId, juce::Colour (0xffffe9c9));
    hintBar.setJustificationType (juce::Justification::centredLeft);
    hintBar.setText (defaultHint, juce::dontSendNotification);
    addAndMakeVisible (hintBar);
    HintManager::instance().showHint = [this] (const juce::String& t)
    {
        hintBar.setText (t.isEmpty() ? defaultHint : t, juce::dontSendNotification);
    };

    setHint (presetBox, UTF8STR ("Preset: ferdige innstillinger med navn som beskriver lyden."));
    setHint (tasksButton, UTF8STR ("Oppgaver: små øvelser med lydmål å prøve ut."));

    // Merk: standalone-versjonen aktiverer automatisk alle MIDI-innganger
    // (se StandalonePluginHolder), så en ekstern MIDI-kontroller virker med én gang.

    setSize (1160, 540);
    setResizable (true, true);
    getConstrainer()->setMinimumSize (940, 470);
}

KetilJTSynthAudioProcessorEditor::~KetilJTSynthAudioProcessorEditor()
{
    HintManager::instance().clear();
    HintManager::instance().showHint = nullptr;
    setLookAndFeel (nullptr);
    juce::LookAndFeel::setDefaultLookAndFeel (oldLaf);
}

void KetilJTSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (palette::panelBg);

    // forklaringslinje rett under plakaten
    auto strip = juce::Rectangle<float> (0.f, 58.f, (float) getWidth(), 30.f);
    g.setColour (juce::Colour (0xff141a24));
    g.fillRect (strip);
    g.setColour (juce::Colour (0xffff7a3d));
    g.fillRect (juce::Rectangle<float> (strip.getX(), strip.getY(), 4.f, strip.getHeight()));

    // plakaten øverst
    auto plakat = getLocalBounds().toFloat().removeFromTop (58.f).reduced (10.f, 6.f);
    juce::ColourGradient grad (palette::plakatBg.brighter (0.12f), plakat.getX(), plakat.getY(),
                                palette::plakatBg.darker (0.18f), plakat.getX(), plakat.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (plakat, 10.f);
    g.setColour (palette::plakatBg.darker (0.35f));
    g.drawRoundedRectangle (plakat, 10.f, 2.5f);

    auto textArea = plakat.reduced (16.f, 0.f);
    g.setColour (palette::plakatText);
    g.setFont (juce::Font (juce::FontOptions (20.f)).withStyle (juce::Font::bold));
    g.drawFittedText (synthDisplayName(), textArea.removeFromTop (28).toNearestInt(),
                      juce::Justification::centredLeft, 1);
    g.setFont (juce::Font (juce::FontOptions (11.f)));
    g.setColour (palette::plakatText.withAlpha (0.9f));
    g.drawFittedText (UTF8STR("en pedagogisk polysynth - lær det grunnleggende, bruk det på hvilken som helst synth"),
                      textArea.toNearestInt(), juce::Justification::centredLeft, 1);
}

void KetilJTSynthAudioProcessorEditor::resized()
{
    auto r = getLocalBounds();

    // kontrollene ligger inne på plakaten, høyre side
    auto top = r.removeFromTop (58);

    // forklaringslinje rett under plakaten
    hintBar.setBounds (r.removeFromTop (30).reduced (12, 2));
    auto right = top.reduced (10, 6).withWidth (400).withX (top.getWidth() - 410);
    tasksButton.setBounds (right.removeFromRight (118).reduced (1));
    right.removeFromRight (6);
    presetBox.setBounds (right.removeFromRight (176).reduced (1));
    right.removeFromRight (6);
    presetLabel.setBounds (right.removeFromLeft (46));

    // seksjonsrad
    r.reduce (8, 6);
    const int gap = 8;
    const int w = (r.getWidth() - gap * 5) / 6;
    // JUNO-60-rekkefølge: Oscillator → LFO → Filter → Forsterker → Effekt → Master
    vco.setBounds    (r.removeFromLeft (w)); r.removeFromLeft (gap);
    lfo.setBounds    (r.removeFromLeft (w)); r.removeFromLeft (gap);
    filter.setBounds (r.removeFromLeft (w)); r.removeFromLeft (gap);
    amp.setBounds    (r.removeFromLeft (w)); r.removeFromLeft (gap);
    fx.setBounds     (r.removeFromLeft (w)); r.removeFromLeft (gap);
    master.setBounds (r.removeFromLeft (w));

    tasksPanel.setBounds (getLocalBounds());
}

#include "Sections.h"
#include "../AppInfo.h"

juce::String fmtPercent (float v) { return juce::String (juce::roundToInt (juce::jlimit (0.f, 1.f, v) * 100.f)) + " %"; }
juce::String fmtHz (float v)
{
    if (v >= 1000.f) return juce::String (v / 1000.f, 1) + " kHz";
    return juce::String (juce::roundToInt (v)) + " Hz";
}
juce::String fmtSecs (float v)
{
    if (v < 0.01f)  return juce::String (juce::roundToInt (v * 1000.f)) + " ms";
    if (v < 1.f)    return juce::String (juce::roundToInt (v * 1000.f)) + " ms";
    return juce::String (v, 2) + " s";
}

static void styleMiniLabel (juce::Label& l)
{
    l.setFont (juce::Font (juce::FontOptions (10.5f)).withStyle (juce::Font::bold));
    l.setColour (juce::Label::textColourId, palette::textSoft);
    l.setJustificationType (juce::Justification::centredLeft);
}

// ---------------------------------------------------------------------------
VcoSection::VcoSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("1 · Oscillator (VCO)"), palette::vcoBg, juce::Colour (0xff4a86c8)),
      waveGroup (apvts, param::oscWave,
                 { { 0, "Sinus" }, { 1, "Triangel" }, { 2, "Sag" }, { 3, "Firkant" } }, true)
{
    styleMiniLabel (waveLabel);
    addAndMakeVisible (waveLabel);
    addAndMakeVisible (waveGroup);
    subAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, param::subOn, subToggle);
    addAndMakeVisible (subToggle);
    subLevel.attach (apvts, param::subLevel);
    addAndMakeVisible (subLevel);
    addAndMakeVisible (ped);
}

void VcoSection::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (28);                       // tittel
    waveLabel.setBounds (r.removeFromTop (16));
    waveGroup.setBounds (r.removeFromTop (52));
    r.removeFromTop (6);
    subToggle.setBounds (r.removeFromTop (26));
    r.removeFromTop (4);
    ped.setBounds (r.removeFromBottom (74));
    subLevel.setBounds (r.withSizeKeepingCentre (90, 86).expanded (6, 0));
}

// ---------------------------------------------------------------------------
FilterSection::FilterSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("2 · Filter"), palette::filterBg, juce::Colour (0xff4d9e57))
{
    cutoff.attach (apvts, param::cutoff);
    reso.attach (apvts, param::reso);
    fEnvAmt.attach (apvts, param::fEnvAmt);
    fA.attach (apvts, param::fAttack);
    fD.attach (apvts, param::fDecay);
    fS.attach (apvts, param::fSustain);
    fR.attach (apvts, param::fRelease);
    addAndMakeVisible (cutoff);
    addAndMakeVisible (reso);
    addAndMakeVisible (fEnvAmt);
    styleMiniLabel (envLabel);
    addAndMakeVisible (envLabel);
    addAndMakeVisible (fA); addAndMakeVisible (fD); addAndMakeVisible (fS); addAndMakeVisible (fR);
    addAndMakeVisible (ped);
}

void FilterSection::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (28);
    ped.setBounds (r.removeFromBottom (92));

    const int kw = (r.getWidth() - 8) / 3;
    cutoff.setBounds  (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 78).expanded (0, 4));
    reso.setBounds    (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 78).expanded (0, 4));
    fEnvAmt.setBounds (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 78).expanded (0, 4));
    r.removeFromTop (6);
    envLabel.setBounds (r.removeFromTop (15));
    const int sw = (r.getWidth() - 12) / 4;
    fA.setBounds (r.removeFromLeft (sw).withSizeKeepingCentre (sw - 2, 66));
    fD.setBounds (r.removeFromLeft (sw).withSizeKeepingCentre (sw - 2, 66));
    r.removeFromLeft (4);
    fS.setBounds (r.removeFromLeft (sw).withSizeKeepingCentre (sw - 2, 66));
    fR.setBounds (r.removeFromLeft (sw).withSizeKeepingCentre (sw - 2, 66));
}

// ---------------------------------------------------------------------------
AmpSection::AmpSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("3 · Forsterker (ADSR)"), palette::ampBg, juce::Colour (0xffc9a227))
{
    aA.attach (apvts, param::aAttack);
    aD.attach (apvts, param::aDecay);
    aS.attach (apvts, param::aSustain);
    aR.attach (apvts, param::aRelease);
    addAndMakeVisible (aA); addAndMakeVisible (aD);
    addAndMakeVisible (aS); addAndMakeVisible (aR);
    addAndMakeVisible (ped);
}

void AmpSection::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (28);
    ped.setBounds (r.removeFromBottom (96));

    auto row1 = r.removeFromTop (r.getHeight() / 2);
    auto row2 = r;
    const int hw = (row1.getWidth() - 6) / 2;
    aA.setBounds (row1.removeFromLeft (hw).withSizeKeepingCentre (hw - 2, 84));
    aD.setBounds (row1.withSizeKeepingCentre (hw - 2, 84));
    aS.setBounds (row2.removeFromLeft (hw).withSizeKeepingCentre (hw - 2, 84));
    aR.setBounds (row2.withSizeKeepingCentre (hw - 2, 84));
}

// ---------------------------------------------------------------------------
LfoSection::LfoSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("4 · LFO"), palette::lfoBg, juce::Colour (0xff8e6cc9)),
      targetGroup (apvts, param::lfoTarget, { { 0, "Pitch" }, { 1, "Filter" }, { 2, "Volum" } }, false),
      waveGroup (apvts, param::lfoWave, { { 0, "Sinus" }, { 1, "Trekant" }, { 2, "Firkant" } }, true)
{
    lfoRate.attach (apvts, param::lfoRate);
    lfoAmt.attach (apvts, param::lfoAmt);
    addAndMakeVisible (lfoRate);
    addAndMakeVisible (lfoAmt);
    styleMiniLabel (targetLabel);
    addAndMakeVisible (targetLabel);
    addAndMakeVisible (targetGroup);
    styleMiniLabel (waveLabel);
    addAndMakeVisible (waveLabel);
    addAndMakeVisible (waveGroup);
    addAndMakeVisible (ped);
}

void LfoSection::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (28);
    ped.setBounds (r.removeFromBottom (92));

    const int kw = (r.getWidth() - 6) / 2;
    lfoRate.setBounds (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 78).expanded (0, 4));
    lfoAmt.setBounds (r.withSizeKeepingCentre (kw - 2, 78).expanded (0, 4));
    r.removeFromTop (6);
    targetLabel.setBounds (r.removeFromTop (15));
    targetGroup.setBounds (r.removeFromTop (26));
    r.removeFromTop (6);
    waveLabel.setBounds (r.removeFromTop (15));
    waveGroup.setBounds (r.removeFromTop (44));
}

// ---------------------------------------------------------------------------
FxSection::FxSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("5 · Effekt"), palette::fxBg, juce::Colour (0xffc96a6a))
{
    chorusAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, param::chorusOn, chorusToggle);
    delayAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, param::delayOn, delayToggle);
    addAndMakeVisible (chorusToggle);
    chorusAmt.attach (apvts, param::chorusAmt);
    addAndMakeVisible (chorusAmt);
    addAndMakeVisible (delayToggle);
    delayAmt.attach (apvts, param::delayAmt);
    delayTime.attach (apvts, param::delayTime);
    delayFb.attach (apvts, param::delayFb);
    addAndMakeVisible (delayAmt); addAndMakeVisible (delayTime); addAndMakeVisible (delayFb);
    addAndMakeVisible (ped);
}

void FxSection::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (28);
    ped.setBounds (r.removeFromBottom (86));

    chorusToggle.setBounds (r.removeFromTop (24));
    r.removeFromTop (2);
    chorusAmt.setBounds (r.removeFromTop (80).withSizeKeepingCentre (96, 78));
    r.removeFromTop (6);
    delayToggle.setBounds (r.removeFromTop (24));
    r.removeFromTop (2);
    const int kw = (r.getWidth() - 8) / 3;
    delayAmt.setBounds  (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 72));
    delayTime.setBounds (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 72));
    delayFb.setBounds   (r.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 72));
}

// ---------------------------------------------------------------------------
MasterSection::MasterSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("6 · Master"), palette::masterBg, juce::Colour (0xff6a6a7a))
{
    masterVol.attach (apvts, param::masterVol);
    addAndMakeVisible (masterVol);
    glideAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, param::glideOn, glideToggle);
    addAndMakeVisible (glideToggle);
    glideTime.attach (apvts, param::glideTime);
    addAndMakeVisible (glideTime);
    addAndMakeVisible (ped);
    hint.setFont (juce::Font (juce::FontOptions (10.5f)).withStyle (juce::Font::italic));
    hint.setColour (juce::Label::textColourId, palette::textSoft);
    hint.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (hint);
}

void MasterSection::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (28);
    ped.setBounds (r.removeFromBottom (86));
    hint.setBounds (r.removeFromBottom (18));
    r.removeFromTop (4);
    masterVol.setBounds (r.removeFromTop (92).withSizeKeepingCentre (104, 90));
    r.removeFromTop (6);
    glideToggle.setBounds (r.removeFromTop (24));
    r.removeFromTop (2);
    glideTime.setBounds (r.withSizeKeepingCentre (96, 72));
}

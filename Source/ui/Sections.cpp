#include "Sections.h"

juce::String fmtPercent (float v) { return juce::String (juce::roundToInt (juce::jlimit (0.f, 1.f, v) * 100.f)) + " %"; }
juce::String fmtNum (float v) { return juce::String (v, 1); }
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
    : SectionPanel (UTF8STR("OSCILLATOR (VCO)"), palette::vcoBg, juce::Colour (0xff4a86c8)),
      waveGroup (apvts, param::oscWave,
                 { { 0, UTF8STR("Sinus") }, { 1, UTF8STR("Triangel") }, { 2, UTF8STR("Sag") }, { 3, UTF8STR("Firkant") } }, true),
      waveDisplay (apvts)
{
    styleMiniLabel (waveLabel);
    addAndMakeVisible (waveLabel);
    addAndMakeVisible (waveGroup);
    addAndMakeVisible (waveDisplay);
    subAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, param::subOn, subToggle);
    addAndMakeVisible (subToggle);
    subLevel.attach (apvts, param::subLevel);
    addAndMakeVisible (subLevel);
    dispW.attach (apvts, param::dispWidth);
    dispS.attach (apvts, param::dispSpeed);
    addAndMakeVisible (dispW);
    addAndMakeVisible (dispS);
    addAndMakeVisible (ped);

    setHint (*this, UTF8STR ("Oscillator (VCO): her bestemmer du hvilken bølgeform lyden får."));
    waveGroup.setHints ({ UTF8STR ("Sinus: den mykeste bølgeformen — en ren, rund tone."),
                         UTF8STR ("Triangel: litt rikere enn sinus, fortsatt myk."),
                         UTF8STR ("Sag: hard og rik — mye brukt til lead og bass."),
                         UTF8STR ("Firkant: hul og skarp — mye brukt til orgel og retro-lyder.") });
    setHint (subToggle, UTF8STR ("Sub-oscillator: samme tone én oktav lavere — gjør bassen tykkere."));
    subLevel.setHint (UTF8STR ("Nivå på sub-oscillatoren (én oktav ned)."));
    dispW.setHint (UTF8STR ("Bredde på bølgeformen i displayet: hvor mange bølger som vises."));
    dispS.setHint (UTF8STR ("Fart på bølgeformen i displayet: hvor fort den ruller bortover."));
    setHint (waveDisplay, UTF8STR ("Viser bølgeformen som lages akkurat nå. Bredde/fart styrer du med knottene under."));
}

void VcoSection::resized()
{
    SectionPanel::resized();
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (24);                       // tittel
    ped.setBounds (r.removeFromBottom (84));

    const int gap = 5;
    const int H = 14 + 46 + 48 + 24 + 80 + 64 + 5 * gap;
    int y = r.getY() + juce::jmax (0, (r.getHeight() - H) / 2);
    auto place = [&] (int h) { juce::Rectangle<int> b (r.getX(), y, r.getWidth(), h); y += h + gap; return b; };

    waveLabel.setBounds (place (14));
    waveGroup.setBounds (place (46));
    waveDisplay.setBounds (place (48));
    subToggle.setBounds (place (24));
    subLevel.setBounds (place (80).withSizeKeepingCentre (84, 78));
    auto r2 = place (64);
    const int kw = (r2.getWidth() - 6) / 2;
    dispW.setBounds (r2.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 62));
    dispS.setBounds (r2.withSizeKeepingCentre (kw - 2, 62));
}

// ---------------------------------------------------------------------------
FilterSection::FilterSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("FILTER (VCF)"), palette::filterBg, juce::Colour (0xff4d9e57)),
      filterDisplay (apvts)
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
    addAndMakeVisible (filterDisplay);
    styleMiniLabel (envLabel);
    addAndMakeVisible (envLabel);
    addAndMakeVisible (fA); addAndMakeVisible (fD); addAndMakeVisible (fS); addAndMakeVisible (fR);
    addAndMakeVisible (ped);

    setHint (*this, UTF8STR ("Filter: fjerner lyse frekvenser fra lyden som oscillatoren lager."));
    cutoff.setHint (UTF8STR ("Cutoff: hvor mye av de lyse frekvensene som slipper gjennom filteret."));
    reso.setHint (UTF8STR ("Resonans: lager en pipe/topp rett ved cutoff-frekvensen."));
    fEnvAmt.setHint (UTF8STR ("Hvor mye filter-ADSR-en skal påvirke cutoff mens tonen klinger."));
    setHint (filterDisplay, UTF8STR ("Filterkurven: grønt viser hva som slipper gjennom. Oransje strek = cutoff."));
    fA.setHint (UTF8STR ("Filter Attack: hvor fort filteret åpner seg når du trykker en tangent."));
    fD.setHint (UTF8STR ("Filter Decay: hvor fort filteret faller ned til sustain etter attack."));
    fS.setHint (UTF8STR ("Filter Sustain: nivået filteret ligger på mens du holder tangenten."));
    fR.setHint (UTF8STR ("Filter Release: hvor fort filteret lukker seg når du slipper tangenten."));
}

void FilterSection::resized()
{
    SectionPanel::resized();
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (24);
    ped.setBounds (r.removeFromBottom (84));

    const int gap = 5;
    const int H = 68 + 48 + 13 + 70 * 2 + 6 + 4 * gap;
    int y = r.getY() + juce::jmax (0, (r.getHeight() - H) / 2);
    auto row = [&] (int h) { juce::Rectangle<int> b (r.getX(), y, r.getWidth(), h); y += h + gap; return b; };

    auto r1 = row (68);
    const int kw = (r1.getWidth() - 8) / 3;
    cutoff.setBounds  (r1.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 66));
    reso.setBounds    (r1.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 66));
    fEnvAmt.setBounds (r1.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 66));
    filterDisplay.setBounds (row (48));
    envLabel.setBounds (row (13));
    // Filter-ADSR i 2x2 med store knapper
    auto r2 = row (70);
    const int sw = (r2.getWidth() - 6) / 2;
    fA.setBounds (r2.removeFromLeft (sw).withSizeKeepingCentre (sw - 2, 68));
    fD.setBounds (r2.withSizeKeepingCentre (sw - 2, 68));
    auto r3 = row (70);
    fS.setBounds (r3.removeFromLeft (sw).withSizeKeepingCentre (sw - 2, 68));
    fR.setBounds (r3.withSizeKeepingCentre (sw - 2, 68));
}

// ---------------------------------------------------------------------------
AmpSection::AmpSection (juce::AudioProcessorValueTreeState& apvts, const NotePulse& pulse)
    : SectionPanel (UTF8STR("FORSTERKER (VCA + ADSR)"), palette::ampBg, juce::Colour (0xffc9a227)),
      adsrDisplay (apvts, pulse)
{
    aA.attach (apvts, param::aAttack);
    aD.attach (apvts, param::aDecay);
    aS.attach (apvts, param::aSustain);
    aR.attach (apvts, param::aRelease);
    addAndMakeVisible (adsrDisplay);
    addAndMakeVisible (aA); addAndMakeVisible (aD);
    addAndMakeVisible (aS); addAndMakeVisible (aR);
    addAndMakeVisible (ped);

    setHint (*this, UTF8STR ("Forsterker (ADSR): styrer hvordan volumet utvikler seg over tid."));
    setHint (adsrDisplay, UTF8STR ("ADSR-grafen: den gule prikken følger med i sanntid når du trykker og slipper tangenter på MIDI-keyboardet."));
    aA.setHint (UTF8STR ("Attack: hvor fort volumet stiger når du trykker ned tangenten."));
    aD.setHint (UTF8STR ("Decay: hvor fort volumet faller etter attack, ned til sustain."));
    aS.setHint (UTF8STR ("Sustain: volumet mens du holder tangenten inne."));
    aR.setHint (UTF8STR ("Release: hvor fort volumet forsvinner når du slipper tangenten."));
}

void AmpSection::resized()
{
    SectionPanel::resized();
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (24);
    ped.setBounds (r.removeFromBottom (96));

    const int gap = 6;
    const int H = 64 + 86 * 2 + 2 * gap;
    int y = r.getY() + juce::jmax (0, (r.getHeight() - H) / 2);
    adsrDisplay.setBounds (juce::Rectangle<int> (r.getX(), y, r.getWidth(), 64));
    y += 64 + gap;
    auto row1 = juce::Rectangle<int> (r.getX(), y, r.getWidth(), 86); y += 86 + gap;
    auto row2 = juce::Rectangle<int> (r.getX(), y, r.getWidth(), 86);
    const int hw = (row1.getWidth() - 6) / 2;
    aA.setBounds (row1.removeFromLeft (hw).withSizeKeepingCentre (hw - 2, 84));
    aD.setBounds (row1.withSizeKeepingCentre (hw - 2, 84));
    aS.setBounds (row2.removeFromLeft (hw).withSizeKeepingCentre (hw - 2, 84));
    aR.setBounds (row2.withSizeKeepingCentre (hw - 2, 84));
}

// ---------------------------------------------------------------------------
LfoSection::LfoSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("LFO"), palette::lfoBg, juce::Colour (0xff8e6cc9)),
      lfoDisplay (apvts),
      targetGroup (apvts, param::lfoTarget, { { 0, UTF8STR("Pitch") }, { 1, UTF8STR("Filter") }, { 2, UTF8STR("Volum") } }, false),
      waveGroup (apvts, param::lfoWave, { { 0, UTF8STR("Sinus") }, { 1, UTF8STR("Trekant") }, { 2, UTF8STR("Firkant") } }, true)
{
    lfoAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, param::lfoOn, lfoToggle);
    addAndMakeVisible (lfoDisplay);
    addAndMakeVisible (lfoToggle);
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

    setHint (*this, UTF8STR ("LFO: en langsom bevegelse som snur på andre knapper (pitch, filter eller volum)."));
    setHint (lfoDisplay, UTF8STR ("Viser LFO-bølgen akkurat nå. Mengde-knappen bestemmer hvor stor svingningen er."));
    setHint (lfoToggle, UTF8STR ("Slår LFO-en helt av eller på."));
    lfoRate.setHint (UTF8STR ("Hastighet: hvor mange svingninger per sekund (Hz)."));
    lfoAmt.setHint (UTF8STR ("Mengde: hvor kraftig LFO-en påvirker målet sitt."));
    targetGroup.setHints ({ UTF8STR ("Pitch: LFO-en lager vibrato — tonen svinger opp og ned som en sangerstemme."),
                            UTF8STR ("Filter: LFO-en åpner og lukker filteret — en «wah»-effekt."),
                            UTF8STR ("Volum: LFO-en skrur volumet opp og ned — tremolo.") });
    waveGroup.setHints ({ UTF8STR ("Sinus: myk, jevn svingning."),
                         UTF8STR ("Trekant: litt skarpere svingning."),
                         UTF8STR ("Firkant: av/på — gir mest tydelig effekt.") });
}

void LfoSection::resized()
{
    SectionPanel::resized();
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (24);
    ped.setBounds (r.removeFromBottom (96));

    const int gap = 5;
    const int H = 50 + 22 + 72 + 13 + 24 + 13 + 42 + 6 * gap;
    int y = r.getY() + juce::jmax (0, (r.getHeight() - H) / 2);
    auto place = [&] (int h) { juce::Rectangle<int> b (r.getX(), y, r.getWidth(), h); y += h + gap; return b; };

    lfoDisplay.setBounds (place (50));
    lfoToggle.setBounds (place (22));
    auto r1 = place (72);
    const int kw = (r1.getWidth() - 6) / 2;
    lfoRate.setBounds (r1.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 70));
    lfoAmt.setBounds (r1.withSizeKeepingCentre (kw - 2, 70));
    targetLabel.setBounds (place (13));
    targetGroup.setBounds (place (24));
    waveLabel.setBounds (place (13));
    waveGroup.setBounds (place (42));
}

// ---------------------------------------------------------------------------
FxSection::FxSection (juce::AudioProcessorValueTreeState& apvts)
    : SectionPanel (UTF8STR("EFFEKT"), palette::fxBg, juce::Colour (0xffc96a6a)),
      echoDisplay (apvts)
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
    addAndMakeVisible (echoDisplay);
    addAndMakeVisible (ped);

    setHint (*this, UTF8STR ("Effekter: behandler lyden etter at den er laget."));
    setHint (chorusToggle, UTF8STR ("Chorus: lyden blir bredere og rikere."));
    chorusAmt.setHint (UTF8STR ("Hvor mye chorus som blandes inn i lyden."));
    setHint (delayToggle, UTF8STR ("Delay: ekko — lyden gjentas etter valgt tid."));
    delayAmt.setHint (UTF8STR ("Hvor mye ekko som skal høres."));
    delayTime.setHint (UTF8STR ("Tid mellom hver ekko."));
    delayFb.setHint (UTF8STR ("Feedback: hvor mange ekkoer som følger etter hverandre."));
    setHint (echoDisplay, UTF8STR ("Viser ekkoene som kommer etter delay-tiden."));
}

void FxSection::resized()
{
    SectionPanel::resized();
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (24);
    ped.setBounds (r.removeFromBottom (88));

    const int gap = 5;
    const int H = 22 + 72 + 22 + 62 + 40 + 4 * gap;
    int y = r.getY() + juce::jmax (0, (r.getHeight() - H) / 2);
    auto place = [&] (int h) { juce::Rectangle<int> b (r.getX(), y, r.getWidth(), h); y += h + gap; return b; };

    chorusToggle.setBounds (place (22));
    chorusAmt.setBounds (place (72).withSizeKeepingCentre (92, 70));
    delayToggle.setBounds (place (22));
    auto r3 = place (62);
    const int kw = (r3.getWidth() - 8) / 3;
    delayAmt.setBounds  (r3.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 60));
    delayTime.setBounds (r3.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 60));
    delayFb.setBounds   (r3.removeFromLeft (kw).withSizeKeepingCentre (kw - 2, 60));
    echoDisplay.setBounds (place (40));
}

// ---------------------------------------------------------------------------
MasterSection::MasterSection (juce::AudioProcessorValueTreeState& apvts, std::atomic<float>& outputLevel)
    : SectionPanel (UTF8STR("MASTER"), palette::masterBg, juce::Colour (0xff6a6a7a)),
      vuMeter (apvts, outputLevel)
{
    masterVol.attach (apvts, param::masterVol);
    addAndMakeVisible (vuMeter);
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

    setHint (*this, UTF8STR ("Master: utgangen på hele synthen — volum og glide."));
    setHint (vuMeter, UTF8STR ("VU-måler: viser hvor høyt synthen spiller akkurat nå. Rødt = veldig høyt - skru ned master-volumet."));
    masterVol.setHint (UTF8STR ("Master-volum: hvor høyt hele synthen låter."));
    setHint (glideToggle, UTF8STR ("Glide: tonene glir mykt over i hverandre i stedet for å hoppe."));
    glideTime.setHint (UTF8STR ("Hvor lang tid glidet mellom to toner skal ta."));
}

void MasterSection::resized()
{
    SectionPanel::resized();
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (24);
    ped.setBounds (r.removeFromBottom (88));
    hint.setBounds (r.removeFromBottom (16));

    const int gap = 5;
    const int H = 92 + 88 + 22 + 60 + 3 * gap;
    int y = r.getY() + juce::jmax (0, (r.getHeight() - H) / 2);
    auto place = [&] (int h) { juce::Rectangle<int> b (r.getX(), y, r.getWidth(), h); y += h + gap; return b; };

    vuMeter.setBounds (place (92).withSizeKeepingCentre (36, 92)); // smal og høy
    masterVol.setBounds (place (88).withSizeKeepingCentre (100, 86));
    glideToggle.setBounds (place (22));
    glideTime.setBounds (place (60).withSizeKeepingCentre (92, 58));
}

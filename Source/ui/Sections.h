#pragma once
#include "Widgets.h"
#include "../AppInfo.h"
#include "../Params.h"

// Felles formaterere for verdiene under knottene
juce::String fmtPercent (float v);
juce::String fmtHz (float v);
juce::String fmtSecs (float v);

// 1 · Oscillator (VCO)
class VcoSection : public SectionPanel
{
public:
    explicit VcoSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    juce::Label waveLabel { {}, UTF8STR("Bølgeform") };
    ParamButtonGroup waveGroup;
    SynthToggle subToggle { UTF8STR("Sub-osc (én oktav ned)") };
    KnobWithLabel subLevel { UTF8STR("Sub-nivå"), fmtPercent };
    PedText ped { "Her lages lyden. Sinus er mykest, sagen er mest hard og rik." };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subAttach;
};

// 2 · Filter
class FilterSection : public SectionPanel
{
public:
    explicit FilterSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    KnobWithLabel cutoff   { "Cutoff",         fmtHz };
    KnobWithLabel reso     { "Resonans",       fmtPercent };
    KnobWithLabel fEnvAmt  { "ADSR-mengde",    fmtPercent };
    juce::Label envLabel   { {}, "Filter-ADSR" };
    KnobWithLabel fA { "Attack",  fmtSecs };
    KnobWithLabel fD { "Decay",   fmtSecs };
    KnobWithLabel fS { "Sustain", fmtPercent };
    KnobWithLabel fR { "Release", fmtSecs };
    PedText ped { UTF8STR("Filteret fjerner lyse frekvenser. Cutoff bestemmer hvor mye som slipper gjennom. " "Prøv: Sett cutoff helt ned, spill en note, og åpne filteret sakte mens tonen klinger.") };
};

// 3 · Forsterker med ADSR
class AmpSection : public SectionPanel
{
public:
    explicit AmpSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    KnobWithLabel aA { "Attack",  fmtSecs };
    KnobWithLabel aD { "Decay",   fmtSecs };
    KnobWithLabel aS { "Sustain", fmtPercent };
    KnobWithLabel aR { "Release", fmtSecs };
    PedText ped { UTF8STR("ADSR bestemmer hvordan volumet utvikler seg fra du trykker til du slipper tangenten. " "Prøv: Sett Attack helt opp for en myk ankomst, og Release helt opp, og spill som en pad.") };
};

// 4 · LFO
class LfoSection : public SectionPanel
{
public:
    explicit LfoSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    KnobWithLabel lfoRate { "Hastighet", fmtHz };
    KnobWithLabel lfoAmt  { "Mengde",    fmtPercent };
    juce::Label targetLabel { {}, UTF8STR("Mål") };
    ParamButtonGroup targetGroup;
    juce::Label waveLabel { {}, "Form" };
    ParamButtonGroup waveGroup;
    PedText ped { UTF8STR("LFO-en er en langsom bevegelse som snur på andre knapper. " "Prøv: Sett mål til pitch, mengde opp, og hør vibratoen som på en sangerstemme.") };
};

// 5 · Effekt
class FxSection : public SectionPanel
{
public:
    explicit FxSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    SynthToggle chorusToggle { "Chorus" };
    KnobWithLabel chorusAmt { "Mengde",   fmtPercent };
    SynthToggle delayToggle  { "Delay" };
    KnobWithLabel delayAmt { "Mengde",    fmtPercent };
    KnobWithLabel delayTime { "Tid",      fmtSecs };
    KnobWithLabel delayFb  { "Feedback",  fmtPercent };
    PedText ped { UTF8STR("Mange synther har effekter innebygget. Effekter forandrer ikke lyden som lages, " "de behandler lyden etterpå.") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusAttach, delayAttach;
};

// 6 · Master
class MasterSection : public SectionPanel
{
public:
    explicit MasterSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    KnobWithLabel masterVol { "Master-volum", fmtPercent };
    SynthToggle glideToggle { "Glide (portamento)" };
    KnobWithLabel glideTime { "Glide-tid", fmtSecs };
    PedText ped { UTF8STR("Master-volum styrer hvor høyt hele synthen låter. " "Glide lar tonene gli mykt over i hverandre.") };
    juce::Label hint { {}, UTF8STR("Spill på et tilkoblet MIDI-keyboard.") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> glideAttach;
};

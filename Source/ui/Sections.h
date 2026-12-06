#pragma once
#include "Widgets.h"
#include "Displays.h"
#include "../Params.h"

// Felles formaterere for verdiene under knottene
juce::String fmtPercent (float v);
juce::String fmtNum (float v);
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
    WaveDisplay waveDisplay;
    SynthToggle subToggle { UTF8STR("Sub-osc (én oktav ned)") };
    KnobWithLabel subLevel { UTF8STR("Sub-nivå"), fmtPercent };
    KnobWithLabel dispW { UTF8STR("Bredde"), fmtNum };
    KnobWithLabel dispS { UTF8STR("Fart"),   fmtNum };
    PedText ped { UTF8STR("Her lages lyden. Sinus er mykest, sagen er mest hard og rik.") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subAttach;
};

// 2 · Filter
class FilterSection : public SectionPanel
{
public:
    explicit FilterSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    KnobWithLabel cutoff   { UTF8STR("Cutoff"),    fmtHz };
    KnobWithLabel reso     { UTF8STR("Resonans"),  fmtPercent };
    KnobWithLabel fEnvAmt  { UTF8STR("Mengde"),    fmtPercent };
    FilterDisplay filterDisplay;
    juce::Label envLabel   { {}, UTF8STR("Filter-ADSR") };
    KnobWithLabel fA { UTF8STR("Attack"),  fmtSecs };
    KnobWithLabel fD { UTF8STR("Decay"),   fmtSecs };
    KnobWithLabel fS { UTF8STR("Sustain"), fmtPercent };
    KnobWithLabel fR { UTF8STR("Release"), fmtSecs };
    PedText ped { UTF8STR("Filteret fjerner lyse frekvenser. Cutoff bestemmer hvor mye som slipper gjennom. " "Prøv: Sett cutoff helt ned, spill en note, og åpne filteret sakte mens tonen klinger.") };
};

// 3 · Forsterker med ADSR
class AmpSection : public SectionPanel
{
public:
    AmpSection (juce::AudioProcessorValueTreeState& apvts, const NotePulse& pulse);
    void resized() override;
private:
    AdsrDisplay adsrDisplay;
    KnobWithLabel aA { UTF8STR("Attack"),  fmtSecs };
    KnobWithLabel aD { UTF8STR("Decay"),   fmtSecs };
    KnobWithLabel aS { UTF8STR("Sustain"), fmtPercent };
    KnobWithLabel aR { UTF8STR("Release"), fmtSecs };
    PedText ped { UTF8STR("ADSR bestemmer hvordan volumet utvikler seg fra du trykker til du slipper tangenten. " "Prøv: Sett Attack helt opp for en myk ankomst, og Release helt opp, og spill som en pad.") };
};

// 4 · LFO
class LfoSection : public SectionPanel
{
public:
    explicit LfoSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    LfoDisplay lfoDisplay;
    SynthToggle lfoToggle { UTF8STR("LFO på") };
    KnobWithLabel lfoRate { UTF8STR("Hastighet"), fmtHz };
    KnobWithLabel lfoAmt  { UTF8STR("Mengde"),    fmtPercent };
    juce::Label targetLabel { {}, UTF8STR("Mål") };
    ParamButtonGroup targetGroup;
    juce::Label waveLabel { {}, UTF8STR("Form") };
    ParamButtonGroup waveGroup;
    PedText ped { UTF8STR("LFO-en er en langsom bevegelse som snur på andre knapper. " "Prøv: Sett mål til pitch, mengde opp, og hør vibratoen som på en sangerstemme.") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lfoAttach;
};

// 5 · Effekt
class FxSection : public SectionPanel
{
public:
    explicit FxSection (juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
private:
    SynthToggle chorusToggle { UTF8STR("Chorus") };
    KnobWithLabel chorusAmt { UTF8STR("Mengde"),   fmtPercent };
    SynthToggle delayToggle  { UTF8STR("Delay") };
    KnobWithLabel delayAmt { UTF8STR("Mengde"),    fmtPercent };
    KnobWithLabel delayTime { UTF8STR("Tid"),      fmtSecs };
    KnobWithLabel delayFb  { UTF8STR("Feedback"),  fmtPercent };
    EchoDisplay echoDisplay;
    PedText ped { UTF8STR("Mange synther har effekter innebygget. Effekter forandrer ikke lyden som lages, " "de behandler lyden etterpå.") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusAttach, delayAttach;
};

// 6 · Master
class MasterSection : public SectionPanel
{
public:
    MasterSection (juce::AudioProcessorValueTreeState& apvts, std::atomic<float>& outputLevel);
    void resized() override;
private:
    VuMeter vuMeter;
    KnobWithLabel masterVol { UTF8STR("Master-volum"), fmtPercent };
    SynthToggle glideToggle { UTF8STR("Glide (portamento)") };
    KnobWithLabel glideTime { UTF8STR("Glide-tid"), fmtSecs };
    PedText ped { UTF8STR("Master-volum styrer hvor høyt hele synthen låter. " "Glide lar tonene gli mykt over i hverandre.") };
    juce::Label hint { {}, UTF8STR("Spill på et tilkoblet MIDI-keyboard.") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> glideAttach;
};

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "AppInfo.h"

// Alle parameter-ID-er og APVTS-layout. Alle parametre er automatiserbare.
namespace param
{
    inline const juce::String oscWave    { "oscWave" };     // 0 sinus, 1 triangel, 2 sag, 3 firkant
    inline const juce::String subOn      { "subOn" };       // bool
    inline const juce::String subLevel   { "subLevel" };    // 0..1
    inline const juce::String cutoff     { "cutoff" };      // Hz, log
    inline const juce::String reso       { "reso" };        // 0..1
    inline const juce::String fEnvAmt    { "fEnvAmt" };     // 0..1 hvor mye filter-ADSR påvirker cutoff
    inline const juce::String fAttack    { "fAttack" };
    inline const juce::String fDecay     { "fDecay" };
    inline const juce::String fSustain   { "fSustain" };
    inline const juce::String fRelease   { "fRelease" };
    inline const juce::String aAttack    { "aAttack" };
    inline const juce::String aDecay     { "aDecay" };
    inline const juce::String aSustain   { "aSustain" };
    inline const juce::String aRelease   { "aRelease" };
    inline const juce::String lfoOn      { "lfoOn" };       // bool
    inline const juce::String lfoRate    { "lfoRate" };     // Hz, log
    inline const juce::String lfoAmt     { "lfoAmt" };      // 0..1
    inline const juce::String lfoWave    { "lfoWave" };     // 0 sinus, 1 trekant, 2 firkant
    inline const juce::String lfoTarget  { "lfoTarget" };   // 0 pitch, 1 filter, 2 volum
    inline const juce::String chorusOn   { "chorusOn" };
    inline const juce::String chorusAmt  { "chorusAmt" };
    inline const juce::String delayOn    { "delayOn" };
    inline const juce::String delayAmt   { "delayAmt" };
    inline const juce::String delayTime  { "delayTime" };   // sekunder, log
    inline const juce::String delayFb    { "delayFb" };     // 0..0.95
    inline const juce::String masterVol  { "masterVol" };   // 0..1
    inline const juce::String dispWidth  { "dispWidth" };   // UI: antall bølger i VCO-display (1..8)
    inline const juce::String dispSpeed  { "dispSpeed" };   // UI: rullefart i VCO-display (0..3)
    inline const juce::String glideOn    { "glideOn" };
    inline const juce::String glideTime  { "glideTime" };   // sekunder, log

    inline juce::NormalisableRange<float> logRange (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        auto addFloat = [&] (const String& id, const String& name,
                             NormalisableRange<float> range, float def,
                             AudioParameterFloatAttributes attrs = {})
        {
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def, attrs));
        };
        auto addInt = [&] (const String& id, const String& name, int lo, int hi, int def)
        {
            layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name,
                                                             lo, hi, def, String()));
        };
        auto addBool = [&] (const String& id, const String& name, bool def)
        {
            layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def, String()));
        };

        // VCO - init: triangel låter enkelt og vakkert
        addInt  (oscWave,  UTF8STR("Bølgeform"),            0, 3, 1);
        addBool (subOn,    UTF8STR("Sub-oscillator på"),    false);
        addFloat(subLevel, UTF8STR("Sub-nivå"),             { 0.f, 1.f }, 0.6f);

        // Filter
        addFloat(cutoff,   "Cutoff",               logRange (20.f, 18000.f, 1200.f), 9000.f);
        addFloat(reso,     "Resonans",             { 0.f, 1.f }, 0.15f);
        addFloat(fEnvAmt,  "Filter-ADSR mengde",   { 0.f, 1.f }, 0.3f);
        addFloat(fAttack,  "Filter Attack",        logRange (0.001f, 10.f, 0.05f), 0.01f);
        addFloat(fDecay,   "Filter Decay",         logRange (0.001f, 10.f, 0.1f),  0.3f);
        addFloat(fSustain, "Filter Sustain",       { 0.f, 1.f }, 0.6f);
        addFloat(fRelease, "Filter Release",       logRange (0.001f, 10.f, 0.1f),  0.4f);

        // Forsterker-ADSR
        addFloat(aAttack,  "Attack",               logRange (0.001f, 10.f, 0.05f), 0.01f);
        addFloat(aDecay,   "Decay",                logRange (0.001f, 10.f, 0.1f),  0.25f);
        addFloat(aSustain, "Sustain",              { 0.f, 1.f }, 0.9f);
        addFloat(aRelease, "Release",              logRange (0.001f, 10.f, 0.1f),  0.35f);

        // LFO
        addBool (lfoOn,    "LFO på",              true);
        addFloat(lfoRate,   "LFO hastighet",       logRange (0.05f, 20.f, 2.f), 5.f);
        addFloat(lfoAmt,    "LFO mengde",          { 0.f, 1.f }, 0.f);
        addInt  (lfoWave,   UTF8STR("LFO bølgeform"),       0, 2, 0);
        addInt  (lfoTarget, UTF8STR("LFO mål"),             0, 2, 0); // 0 pitch, 1 filter, 2 volum

        // Effekter
        addBool (chorusOn,  UTF8STR("Chorus på"),           true);
        addFloat(chorusAmt, "Chorus mengde",       { 0.f, 1.f }, 0.2f);
        addBool (delayOn,   UTF8STR("Delay på"),            false);
        addFloat(delayAmt,  "Delay mengde",        { 0.f, 1.f }, 0.25f);
        addFloat(delayTime, "Delay tid",           logRange (0.05f, 1.f, 0.3f), 0.375f);
        addFloat(delayFb,   "Delay feedback",      { 0.f, 0.95f }, 0.3f);

        // VCO-display (bare GUI)
        addFloat(dispWidth, "Display bredde", { 1.f, 8.f }, 2.f);
        addFloat(dispSpeed, "Display fart",   { 0.f, 3.f }, 0.5f);

        // Master
        addFloat(masterVol, "Master-volum",        { 0.f, 1.f }, 0.8f);
        addBool (glideOn,   UTF8STR("Glide på"),            false);
        addFloat(glideTime, "Glide tid",           logRange (0.001f, 1.f, 0.05f), 0.08f);

        return layout;
    }
}

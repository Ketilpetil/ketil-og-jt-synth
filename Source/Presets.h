#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"

// Fabrikkepresets med pedagogiske navn. Hvert preset er et sett av
// parameter-ID -> verdi (i "ekte" verdi, ikke normalisert 0..1).
struct FactoryPreset
{
    juce::String name;
    std::map<juce::String, float> values;
};

const std::vector<FactoryPreset>& getFactoryPresets();

// Bruk et preset: alle parametre settes og host + GUI får beskjed.
void applyPreset (juce::AudioProcessorValueTreeState& apvts, int presetIndex);

#include "Presets.h"
#include "AppInfo.h"

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets =
    {
        { UTF8STR("Første tone"), {
            { param::oscWave, 1.f },   // triangel
            { param::subOn, 0.f },
            { param::cutoff, 12000.f }, { param::reso, 0.1f }, { param::fEnvAmt, 0.2f },
            { param::fAttack, 0.005f }, { param::fDecay, 0.3f }, { param::fSustain, 0.8f }, { param::fRelease, 0.4f },
            { param::aAttack, 0.005f }, { param::aDecay, 0.2f }, { param::aSustain, 0.9f }, { param::aRelease, 0.3f },
            { param::lfoOn, 0.f }, { param::lfoAmt, 0.f },
            { param::chorusOn, 1.f }, { param::chorusAmt, 0.15f },
            { param::delayOn, 0.f },
            { param::masterVol, 0.8f }, { param::glideOn, 0.f },
        }},
        { "Pad, langsomt", {
            { param::oscWave, 1.f },
            { param::subOn, 0.f },
            { param::cutoff, 6000.f }, { param::reso, 0.1f }, { param::fEnvAmt, 0.25f },
            { param::fAttack, 0.8f }, { param::fDecay, 1.2f }, { param::fSustain, 0.9f }, { param::fRelease, 2.5f },
            { param::aAttack, 1.5f }, { param::aDecay, 0.8f }, { param::aSustain, 0.95f }, { param::aRelease, 3.0f },
            { param::lfoAmt, 0.f },
            { param::chorusOn, 1.f }, { param::chorusAmt, 0.45f },
            { param::delayOn, 1.f }, { param::delayAmt, 0.2f }, { param::delayTime, 0.45f }, { param::delayFb, 0.35f },
            { param::masterVol, 0.75f }, { param::glideOn, 1.f }, { param::glideTime, 0.15f },
        }},
        { "Tykk bass", {
            { param::oscWave, 2.f },   // sag
            { param::subOn, 1.f }, { param::subLevel, 0.8f },
            { param::cutoff, 350.f }, { param::reso, 0.25f }, { param::fEnvAmt, 0.7f },
            { param::fAttack, 0.003f }, { param::fDecay, 0.35f }, { param::fSustain, 0.3f }, { param::fRelease, 0.15f },
            { param::aAttack, 0.004f }, { param::aDecay, 0.3f }, { param::aSustain, 0.85f }, { param::aRelease, 0.12f },
            { param::lfoOn, 0.f }, { param::lfoAmt, 0.f },
            { param::chorusOn, 0.f },
            { param::delayOn, 0.f },
            { param::masterVol, 0.85f }, { param::glideOn, 0.f },
        }},
        { "Sagen og filteret", {
            { param::oscWave, 2.f },   // sag
            { param::subOn, 0.f },
            { param::cutoff, 700.f }, { param::reso, 0.55f }, { param::fEnvAmt, 0.95f },
            { param::fAttack, 0.004f }, { param::fDecay, 0.6f }, { param::fSustain, 0.15f }, { param::fRelease, 0.5f },
            { param::aAttack, 0.01f }, { param::aDecay, 0.25f }, { param::aSustain, 0.9f }, { param::aRelease, 0.4f },
            { param::lfoAmt, 0.f },
            { param::chorusOn, 1.f }, { param::chorusAmt, 0.25f },
            { param::delayOn, 0.f },
            { param::masterVol, 0.8f }, { param::glideOn, 0.f },
        }},
        { "Vibrato-sang", {
            { param::oscWave, 2.f },   // sag
            { param::subOn, 0.f },
            { param::cutoff, 9000.f }, { param::reso, 0.15f }, { param::fEnvAmt, 0.3f },
            { param::fAttack, 0.01f }, { param::fDecay, 0.3f }, { param::fSustain, 0.7f }, { param::fRelease, 0.4f },
            { param::aAttack, 0.35f }, { param::aDecay, 0.3f }, { param::aSustain, 0.95f }, { param::aRelease, 0.6f },
            { param::lfoTarget, 0.f }, { param::lfoWave, 0.f }, { param::lfoRate, 5.5f }, { param::lfoAmt, 0.35f },
            { param::chorusOn, 1.f }, { param::chorusAmt, 0.2f },
            { param::delayOn, 0.f },
            { param::masterVol, 0.8f }, { param::glideOn, 1.f }, { param::glideTime, 0.1f },
        }},
        { "Disko-firkant", {
            { param::oscWave, 3.f },   // firkant
            { param::subOn, 0.f },
            { param::cutoff, 4500.f }, { param::reso, 0.2f }, { param::fEnvAmt, 0.4f },
            { param::fAttack, 0.005f }, { param::fDecay, 0.25f }, { param::fSustain, 0.6f }, { param::fRelease, 0.2f },
            { param::aAttack, 0.005f }, { param::aDecay, 0.2f }, { param::aSustain, 0.9f }, { param::aRelease, 0.15f },
            { param::lfoTarget, 2.f }, { param::lfoWave, 2.f }, { param::lfoRate, 4.5f }, { param::lfoAmt, 0.75f },
            { param::chorusOn, 0.f },
            { param::delayOn, 1.f }, { param::delayAmt, 0.15f }, { param::delayTime, 0.28f }, { param::delayFb, 0.25f },
            { param::masterVol, 0.8f }, { param::glideOn, 0.f },
        }},
    };
    return presets;
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, int presetIndex)
{
    const auto& presets = getFactoryPresets();
    if (presetIndex < 0 || (size_t) presetIndex >= presets.size())
        return;

    for (const auto& [id, value] : presets[(size_t) presetIndex].values)
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
}

#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "../AppInfo.h"
#include "../Params.h"

// Felles LFO-animasjon for displayene (samme formel som i SynthEngine)
class LfoAnimator
{
public:
    // dt i sekunder; returnerer LFO-verdi -1..1
    float update (double dtSeconds, float rateHz, int wave, bool on)
    {
        if (on)
        {
            phase += (double) rateHz * dtSeconds;
            if (phase >= 1.0) phase -= std::floor (phase);
            const float t = (float) phase;
            switch (wave)
            {
                case 1:  lastValue = 4.f * std::abs (t - 0.5f) - 1.f; break;
                case 2:  lastValue = t < 0.5f ? 1.f : -1.f; break;
                default: lastValue = std::sin (t * juce::MathConstants<float>::twoPi); break;
            }
        }
        else
        {
            phase = 0.0;
            lastValue = 0.f;
        }
        return lastValue;
    }
    double currentPhase() const { return phase; }
    float lastValue = 0.f;
private:
    double phase = 0.0;
};

// Hjelpere ---------------------------------------------------------------
float oscWaveValue (float t, int wave);   // samme bølgeformer som i motoren
float paramF (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float fallback);
int   paramI (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, int fallback);
bool  paramB (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, bool fallback);

// VCO: rullende bølgeform + sub-osc; vibrato-wobble når LFO-mål = pitch
class WaveDisplay : public juce::Component, private juce::Timer
{
public:
    explicit WaveDisplay (juce::AudioProcessorValueTreeState& apvts);
    void paint (juce::Graphics& g) override;
    void timerCallback() override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { lastX = e.x; lastY = e.y; }
    void mouseDrag (const juce::MouseEvent& e) override;
private:
    juce::AudioProcessorValueTreeState& apvts;
    LfoAnimator lfo;
    double scroll = 0.0, lastMs = 0.0;
    float cycles = 2.f;    // hvor mange bølger som vises (bredde)
    float speedMul = 0.5f; // rullefart
    int lastX = 0, lastY = 0;
};

// Filter: magnitudekurve (lowpass) med resonans-topp; beveger seg når LFO-mål = filter
class FilterDisplay : public juce::Component, private juce::Timer
{
public:
    explicit FilterDisplay (juce::AudioProcessorValueTreeState& apvts);
    void paint (juce::Graphics& g) override;
    void timerCallback() override { repaint(); }
private:
    juce::AudioProcessorValueTreeState& apvts;
    LfoAnimator lfo;
    double lastMs = 0.0;
};

// Forsterker: ADSR-graf med prikk som løper langs envelopen; pulserer når LFO-mål = volum
class AdsrDisplay : public juce::Component, private juce::Timer
{
public:
    explicit AdsrDisplay (juce::AudioProcessorValueTreeState& apvts);
    void paint (juce::Graphics& g) override;
    void timerCallback() override { repaint(); }
private:
    juce::AudioProcessorValueTreeState& apvts;
    LfoAnimator lfo;
    double anim = 0.0, lastMs = 0.0;
};

// LFO: rullende LFO-bølge; grå/flat når LFO er av
class LfoDisplay : public juce::Component, private juce::Timer
{
public:
    explicit LfoDisplay (juce::AudioProcessorValueTreeState& apvts);
    void paint (juce::Graphics& g) override;
    void timerCallback() override { repaint(); }
private:
    juce::AudioProcessorValueTreeState& apvts;
    LfoAnimator lfo;
    double lastMs = 0.0;
};

// Effekt: ekko-visualisering av delay (sveipende prikk + ekkoer)
class EchoDisplay : public juce::Component, private juce::Timer
{
public:
    explicit EchoDisplay (juce::AudioProcessorValueTreeState& apvts);
    void paint (juce::Graphics& g) override;
    void timerCallback() override { repaint(); }
private:
    juce::AudioProcessorValueTreeState& apvts;
    double anim = 0.0, lastMs = 0.0;
};

// Master: liten VU-måler som viser utgangsnivået akkurat nå
class VuMeter : public juce::Component, private juce::Timer
{
public:
    VuMeter (juce::AudioProcessorValueTreeState& apvts, std::atomic<float>& level);
    void paint (juce::Graphics& g) override;
    void timerCallback() override { repaint(); }
private:
    std::atomic<float>& level;
};

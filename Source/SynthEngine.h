#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"

// ---------------------------------------------------------------------------
// SynthEngine: 12 stemmer (>= 8 kravet), skånsom stemmestjeling, glide,
// global LFO, stereo chorus + delay. Alle kontinuerlige parametre glides
// med SmoothedValue slik at raske endringer ikke klikker.
// ---------------------------------------------------------------------------
class SynthEngine
{
public:
    explicit SynthEngine (juce::AudioProcessorValueTreeState& apvts);

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    void noteOn  (int midiNote, float velocity);
    void noteOff (int midiNote);
    void allNotesOff();
    void setPitchBend (float semitones) noexcept { pitchBend = semitones; }

    template <typename FloatType>
    void process (juce::AudioBuffer<FloatType>& buffer, const juce::MidiBuffer& midiMessages);

private:
    // --- enkel, klikkfri ADSR (lineær i nivå) ---
    struct ADSR
    {
        float attack = 0.01f, decay = 0.25f, sustain = 0.9f, release = 0.35f;
        float value = 0.f;
        float releaseStart = 0.f, releaseStep = 0.f;
        enum Stage { Idle, Attack, Decay, Sustain, Release } stage = Idle;
        double sampleRate = 44100.0;

        void setSampleRate (double sr) { sampleRate = sr; }
        void set (float a, float d, float s, float r)
        {
            attack  = std::max (a, 0.0005f);
            decay   = std::max (d, 0.0005f);
            sustain = juce::jlimit (0.f, 1.f, s);
            release = std::max (r, 0.0005f);
        }
        void noteOn()  { stage = Attack; }
        void noteOff()
        {
            if (stage != Idle)
            {
                stage = Release;
                releaseStart = value;
                releaseStep = releaseStart / (float) (release * sampleRate);
            }
        }
        float process() noexcept
        {
            switch (stage)
            {
                case Idle:    value = 0.f; break;
                case Attack:
                    value += 1.f / (float) (attack * sampleRate);
                    if (value >= 1.f) { value = 1.f; stage = Decay; }
                    break;
                case Decay:
                    value -= (1.f - sustain) / (float) (decay * sampleRate);
                    if (value <= sustain) { value = sustain; stage = Sustain; }
                    break;
                case Sustain: value = sustain; break;
                case Release:
                    value -= releaseStep;
                    if (value <= 0.f) { value = 0.f; stage = Idle; }
                    break;
            }
            return value;
        }
        bool isActive() const noexcept { return stage != Idle; }
    };

    struct Voice
    {
        bool   active = false;
        bool   keyDown = false;
        int    note = 0;
        float  velocity = 0.f;
        float  pitch = 60.f;        // glidende tonehøyde (MIDI-tall)
        float  targetPitch = 60.f;
        float  phase = 0.f;
        float  subPhase = 0.f;
        double startedAt = 0.0;
        ADSR   ampEnv, filtEnv;
        juce::dsp::StateVariableTPTFilter<float> filter1, filter2; // 2 x 12 dB = 24 dB lowpass

        void clear()
        {
            active = false; keyDown = false;
            ampEnv.stage = ADSR::Idle; ampEnv.value = 0.f;
            filtEnv.stage = ADSR::Idle; filtEnv.value = 0.f;
            filter1.reset(); filter2.reset();
        }
    };

    // hurtig tilgang til parametre
    struct P
    {
        juce::AudioParameterInt*   oscWave = nullptr;
        juce::AudioParameterBool*  subOn = nullptr;
        juce::AudioParameterFloat* subLevel = nullptr;
        juce::AudioParameterFloat* cutoff = nullptr;
        juce::AudioParameterFloat* reso = nullptr;
        juce::AudioParameterFloat* fEnvAmt = nullptr;
        juce::AudioParameterFloat* fA = nullptr, * fD = nullptr, * fS = nullptr, * fR = nullptr;
        juce::AudioParameterFloat* aA = nullptr, * aD = nullptr, * aS = nullptr, * aR = nullptr;
        juce::AudioParameterBool*  lfoOn = nullptr;
        juce::AudioParameterFloat* lfoRate = nullptr, * lfoAmt = nullptr;
        juce::AudioParameterInt*   lfoWave = nullptr;
        juce::AudioParameterInt*   lfoTarget = nullptr;
        juce::AudioParameterBool*  chorusOn = nullptr;
        juce::AudioParameterFloat* chorusAmt = nullptr;
        juce::AudioParameterBool*  delayOn = nullptr;
        juce::AudioParameterFloat* delayAmt = nullptr, * delayTime = nullptr, * delayFb = nullptr;
        juce::AudioParameterFloat* masterVol = nullptr;
        juce::AudioParameterBool*  glideOn = nullptr;
        juce::AudioParameterFloat* glideTime = nullptr;
    } p;

    // glattede verdier (én per kontinuerlig parameter)
    struct S
    {
        juce::SmoothedValue<float> subLevel, cutoff, reso, fEnvAmt;
        juce::SmoothedValue<float> lfoRate, lfoAmt, chorusAmt, chorusLevel;
        juce::SmoothedValue<float> delayAmt, delayTime, delayFb, delayLevel;
        juce::SmoothedValue<float> masterVol, glideTime;
    } sm;

    static constexpr int numVoices = 12;
    Voice voices[(size_t) numVoices];

    double sampleRate = 44100.0;
    float  pitchBend = 0.f;
    unsigned long noteCounter = 0;
    float  lastPitch = 60.f;
    bool   hadActiveVoice = false;

    // global LFO
    float lfoPhase = 0.f;
    float chorusPhase = 0.f;

    // effekter (stereo)
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> chorusLine[2], delayLine[2];
    float delayFbState[2] = { 0.f, 0.f };

    Voice* findVoiceToSteal();
    void   renderSamples (juce::AudioBuffer<float>& buffer, int from, int to);
    float  lfoValue (float phase, int wave) const noexcept;
    float  oscSample (float& phase, float freq, int wave) const noexcept;
};

template <typename FloatType>
void SynthEngine::process (juce::AudioBuffer<FloatType>& buffer, const juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    // konverter til float internt (VST3 kan kjøre double)
    juce::AudioBuffer<float> floatBuffer (buffer.getNumChannels(), numSamples);
    floatBuffer.clear();

    int start = 0;
    for (const auto metadata : midiMessages)
    {
        const int pos = juce::jlimit (0, numSamples, metadata.samplePosition);
        if (pos > start)
            renderSamples (floatBuffer, start, pos);

        const auto m = metadata.getMessage();
        if (m.isNoteOn())
            noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())
            setPitchBend ((m.getPitchWheelValue() - 8192) / 8192.f * 2.f); // ±2 semitoner
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            allNotesOff();

        start = pos;
    }
    if (start < numSamples)
        renderSamples (floatBuffer, start, numSamples);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, floatBuffer, ch, 0, numSamples);
}

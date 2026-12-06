#include "SynthEngine.h"

SynthEngine::SynthEngine (juce::AudioProcessorValueTreeState& apvts)
{
    auto getF = [&] (const juce::String& id) { return apvts.getParameter (id); };
    p.oscWave   = dynamic_cast<juce::AudioParameterInt*>   (getF (param::oscWave));
    p.subOn     = dynamic_cast<juce::AudioParameterBool*>  (getF (param::subOn));
    p.subLevel  = dynamic_cast<juce::AudioParameterFloat*> (getF (param::subLevel));
    p.cutoff    = dynamic_cast<juce::AudioParameterFloat*> (getF (param::cutoff));
    p.reso      = dynamic_cast<juce::AudioParameterFloat*> (getF (param::reso));
    p.fEnvAmt   = dynamic_cast<juce::AudioParameterFloat*> (getF (param::fEnvAmt));
    p.fA        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::fAttack));
    p.fD        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::fDecay));
    p.fS        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::fSustain));
    p.fR        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::fRelease));
    p.aA        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::aAttack));
    p.aD        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::aDecay));
    p.aS        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::aSustain));
    p.aR        = dynamic_cast<juce::AudioParameterFloat*> (getF (param::aRelease));
    p.lfoOn     = dynamic_cast<juce::AudioParameterBool*>  (getF (param::lfoOn));
    p.lfoRate   = dynamic_cast<juce::AudioParameterFloat*> (getF (param::lfoRate));
    p.lfoAmt    = dynamic_cast<juce::AudioParameterFloat*> (getF (param::lfoAmt));
    p.lfoWave   = dynamic_cast<juce::AudioParameterInt*>   (getF (param::lfoWave));
    p.lfoTarget = dynamic_cast<juce::AudioParameterInt*>   (getF (param::lfoTarget));
    p.chorusOn  = dynamic_cast<juce::AudioParameterBool*>  (getF (param::chorusOn));
    p.chorusAmt = dynamic_cast<juce::AudioParameterFloat*> (getF (param::chorusAmt));
    p.delayOn   = dynamic_cast<juce::AudioParameterBool*>  (getF (param::delayOn));
    p.delayAmt  = dynamic_cast<juce::AudioParameterFloat*> (getF (param::delayAmt));
    p.delayTime = dynamic_cast<juce::AudioParameterFloat*> (getF (param::delayTime));
    p.delayFb   = dynamic_cast<juce::AudioParameterFloat*> (getF (param::delayFb));
    p.masterVol = dynamic_cast<juce::AudioParameterFloat*> (getF (param::masterVol));
    p.glideOn   = dynamic_cast<juce::AudioParameterBool*>  (getF (param::glideOn));
    p.glideTime = dynamic_cast<juce::AudioParameterFloat*> (getF (param::glideTime));
}

void SynthEngine::prepare (double sr, int maxBlockSize)
{
    sampleRate = sr;
    const float ramp = 0.025f; // ~25 ms parameter-gliding = klikkfritt

    auto initSmooth = [&] (juce::SmoothedValue<float>& s, float r) { s.reset (sr, r); };
    initSmooth (sm.subLevel, ramp); initSmooth (sm.cutoff, ramp); initSmooth (sm.reso, ramp); initSmooth (sm.fEnvAmt, ramp);
    initSmooth (sm.lfoRate, ramp);  initSmooth (sm.lfoAmt, ramp);  initSmooth (sm.chorusAmt, ramp); initSmooth (sm.chorusLevel, 0.01f);
    initSmooth (sm.delayAmt, ramp); initSmooth (sm.delayTime, ramp); initSmooth (sm.delayFb, ramp); initSmooth (sm.delayLevel, 0.01f);
    initSmooth (sm.masterVol, 0.01f); initSmooth (sm.glideTime, 0.01f);

    for (auto& v : voices)
    {
        v.ampEnv.setSampleRate (sr);
        v.filtEnv.setSampleRate (sr);
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlockSize, 1 };
        v.filter1.prepare (spec);
        v.filter2.prepare (spec);
        v.filter1.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        v.filter2.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        v.clear();
    }

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlockSize, 2 };
    for (int ch = 0; ch < 2; ++ch)
    {
        chorusLine[ch].prepare (spec);
        chorusLine[ch].setMaximumDelayInSamples ((int) (0.05 * sr) + 8);
        delayLine[ch].prepare (spec);
        delayLine[ch].setMaximumDelayInSamples ((int) (1.1 * sr) + 8);
        delayLine[ch].reset();
        chorusLine[ch].reset();
        delayFbState[ch] = 0.f;
    }
}

void SynthEngine::reset()
{
    for (auto& v : voices)
        v.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        chorusLine[ch].reset();
        delayLine[ch].reset();
        delayFbState[ch] = 0.f;
    }
    lfoPhase = 0.f;
    chorusPhase = 0.f;
}

SynthEngine::Voice* SynthEngine::findVoiceToSteal()
{
    // 1) helst en ledig stemme
    for (auto& v : voices)
        if (! v.active)
            return &v;

    // 2) ellers den slappeste stemma som allerede er i release (skånsomt for øret)
    Voice* best = &voices[0];
    for (auto& v : voices)
        if (! v.keyDown && v.ampEnv.value < best->ampEnv.value)
            best = &v;

    // 3) ellers den eldste stemma
    if (best->keyDown)
        for (auto& v : voices)
            if (v.startedAt < best->startedAt)
                best = &v;

    return best;
}

void SynthEngine::noteOn (int midiNote, float velocity)
{
    Voice* v = findVoiceToSteal();
    const bool glide = p.glideOn != nullptr && p.glideOn->get();

    v->active = true;
    v->keyDown = true;
    v->note = midiNote;
    v->velocity = velocity;
    v->targetPitch = (float) midiNote;
    // portamento: start fra forrige tone hvis glide er på og noe spilte
    v->pitch = (glide && hadActiveVoice) ? lastPitch : (float) midiNote;
    v->startedAt = (double) ++noteCounter;
    v->ampEnv.noteOn();
    v->filtEnv.noteOn();
    if (v->pitch == v->targetPitch)
        ; // ingen glide nødvendig
    lastPitch = (float) midiNote;
    hadActiveVoice = true;
}

void SynthEngine::noteOff (int midiNote)
{
    for (auto& v : voices)
        if (v.active && v.keyDown && v.note == midiNote)
        {
            v.keyDown = false;
            v.ampEnv.noteOff();
            v.filtEnv.noteOff();
        }

    hadActiveVoice = false;
    for (auto& v : voices)
        if (v.keyDown)
            hadActiveVoice = true;
}

void SynthEngine::allNotesOff()
{
    for (auto& v : voices)
        if (v.active)
        {
            v.keyDown = false;
            v.ampEnv.noteOff();
            v.filtEnv.noteOff();
        }
    hadActiveVoice = false;
}

float SynthEngine::lfoValue (float phase, int wave) const noexcept
{
    const float t = phase - std::floor (phase);
    switch (wave)
    {
        case 1:  return 4.f * std::abs (t - 0.5f) - 1.f;          // trekant
        case 2:  return t < 0.5f ? 1.f : -1.f;                     // firkant
        default: return std::sin (t * juce::MathConstants<float>::twoPi); // sinus
    }
}

float SynthEngine::oscSample (float& phase, float freq, int wave) const noexcept
{
    phase += freq / (float) sampleRate;
    if (phase >= 1.f) phase -= std::floor (phase);
    const float t = phase;
    switch (wave)
    {
        case 0:  return std::sin (t * juce::MathConstants<float>::twoPi);
        case 1:  return 4.f * std::abs (t - 0.5f) - 1.f;
        case 3:  return t < 0.5f ? 1.f : -1.f;
        default: return 2.f * t - 1.f;                              // sag
    }
}

void SynthEngine::renderSamples (juce::AudioBuffer<float>& buffer, int from, int to)
{
    const int numChannels = buffer.getNumChannels();
    if (numChannels == 0)
        return;

    const float sr = (float) sampleRate;

    // les parametre (rått) - brukes direkte der det ikke klikker
    const int   wave        = p.oscWave   != nullptr ? p.oscWave->get()   : 1;
    const bool  subOn       = p.subOn     != nullptr && p.subOn->get();
    const int   lfoWave     = p.lfoWave   != nullptr ? p.lfoWave->get()   : 0;
    const int   lfoTarget   = p.lfoTarget != nullptr ? p.lfoTarget->get() : 0;
    const bool  chorusOn    = p.chorusOn  != nullptr && p.chorusOn->get();
    const bool  delayOn     = p.delayOn   != nullptr && p.delayOn->get();
    const bool  glideOn     = p.glideOn   != nullptr && p.glideOn->get();
    const bool  lfoOn       = p.lfoOn     != nullptr && p.lfoOn->get();
    const float fA = p.fA != nullptr ? p.fA->get() : 0.01f;
    const float fD = p.fD != nullptr ? p.fD->get() : 0.3f;
    const float fS = p.fS != nullptr ? p.fS->get() : 0.6f;
    const float fR = p.fR != nullptr ? p.fR->get() : 0.4f;
    const float aA = p.aA != nullptr ? p.aA->get() : 0.01f;
    const float aD = p.aD != nullptr ? p.aD->get() : 0.25f;
    const float aS = p.aS != nullptr ? p.aS->get() : 0.9f;
    const float aR = p.aR != nullptr ? p.aR->get() : 0.35f;

    for (int i = from; i < to; ++i)
    {
        // --- glidende parametre (per sample, klikkfritt) ---
        const float subLevel  = sm.subLevel.getNextValue();  sm.subLevel.setTargetValue  (p.subLevel  != nullptr ? p.subLevel->get()  : 0.6f);
        const float cutoff    = sm.cutoff.getNextValue();    sm.cutoff.setTargetValue    (p.cutoff    != nullptr ? p.cutoff->get()    : 9000.f);
        const float reso      = sm.reso.getNextValue();      sm.reso.setTargetValue      (p.reso      != nullptr ? p.reso->get()      : 0.15f);
        const float fEnvAmt   = sm.fEnvAmt.getNextValue();    sm.fEnvAmt.setTargetValue   (p.fEnvAmt   != nullptr ? p.fEnvAmt->get()   : 0.3f);
        const float lfoRate   = sm.lfoRate.getNextValue();   sm.lfoRate.setTargetValue   (p.lfoRate   != nullptr ? p.lfoRate->get()   : 5.f);
        const float lfoAmt    = sm.lfoAmt.getNextValue();    sm.lfoAmt.setTargetValue    (p.lfoAmt    != nullptr ? p.lfoAmt->get()    : 0.f);
        const float chorusAmt = sm.chorusAmt.getNextValue(); sm.chorusAmt.setTargetValue (p.chorusAmt != nullptr ? p.chorusAmt->get() : 0.2f);
        const float chorusLv  = sm.chorusLevel.getNextValue(); sm.chorusLevel.setTargetValue (chorusOn ? 1.f : 0.f);
        const float delayAmt  = sm.delayAmt.getNextValue();  sm.delayAmt.setTargetValue  (p.delayAmt  != nullptr ? p.delayAmt->get()  : 0.25f);
        const float delayTime = sm.delayTime.getNextValue(); sm.delayTime.setTargetValue (p.delayTime != nullptr ? p.delayTime->get() : 0.375f);
        const float delayFb   = sm.delayFb.getNextValue();   sm.delayFb.setTargetValue   (p.delayFb   != nullptr ? p.delayFb->get()   : 0.3f);
        const float delayLv   = sm.delayLevel.getNextValue(); sm.delayLevel.setTargetValue (delayOn ? 1.f : 0.f);
        const float masterVol = sm.masterVol.getNextValue(); sm.masterVol.setTargetValue (p.masterVol != nullptr ? p.masterVol->get() : 0.8f);
        const float glideTime = sm.glideTime.getNextValue(); sm.glideTime.setTargetValue (p.glideTime != nullptr ? p.glideTime->get() : 0.08f);

        // --- global LFO (kan slås helt av) ---
        if (lfoOn)
        {
            lfoPhase += lfoRate / sr;
            if (lfoPhase >= 1.f) lfoPhase -= std::floor (lfoPhase);
        }
        const float lfo = lfoOn ? lfoValue (lfoPhase, lfoWave) : 0.f;

        const float lfoPitch  = (lfoTarget == 0) ? lfo * lfoAmt * 2.f : 0.f;   // ±2 semitoner
        const float lfoFilter = (lfoTarget == 1) ? lfo * lfoAmt * 3.f : 0.f;   // ±3 oktaver
        const float lfoVol    = (lfoTarget == 2) ? lfo * lfoAmt : 0.f;

        // --- sum alle stemmer (mono) ---
        float mono = 0.f;
        for (auto& v : voices)
        {
            if (! v.active)
                continue;

            // portamento
            if (glideOn && v.pitch != v.targetPitch)
            {
                const float coef = 1.f - std::exp (-1.f / (std::max (glideTime, 0.0005f) * sr));
                v.pitch += (v.targetPitch - v.pitch) * coef;
                if (std::abs (v.targetPitch - v.pitch) < 0.001f)
                    v.pitch = v.targetPitch;
            }
            else
                v.pitch = v.targetPitch;

            const float note = v.pitch + pitchBend + lfoPitch;
            const float freq = 440.f * std::exp2 ((note - 69.f) / 12.f);

            float s = oscSample (v.phase, freq, wave);
            if (subOn)
            {
                const float subFreq = freq * 0.5f; // én oktav ned
                v.subPhase += subFreq / sr;
                if (v.subPhase >= 1.f) v.subPhase -= std::floor (v.subPhase);
                s += (v.subPhase < 0.5f ? 1.f : -1.f) * subLevel;
            }
            s = std::tanh (s * 0.9f); // myk begrensning

            // filter med egen ADSR + LFO
            v.filtEnv.set (fA, fD, fS, fR);
            const float fEnv = v.filtEnv.process();
            float cut = cutoff * std::exp2 (fEnv * fEnvAmt * 6.f + lfoFilter);
            cut = juce::jlimit (20.f, sr * 0.45f, cut);
            const float damp = juce::jmap (juce::jlimit (0.f, 1.f, reso), 0.7071f, 0.02f); // JUCE TPT: lav verdi = skarp resonans
            v.filter1.setCutoffFrequency (cut);
            v.filter1.setResonance (damp);
            v.filter2.setCutoffFrequency (cut);
            v.filter2.setResonance (damp);
            float y = v.filter1.processSample (0, s);
            y = v.filter2.processSample (0, y);

            // volum-ADSR + velocity + tremolo-LFO
            v.ampEnv.set (aA, aD, aS, aR);
            float g = v.ampEnv.process() * (0.3f + 0.7f * v.velocity);
            if (lfoTarget == 2)
                g *= 1.f - (0.5f - 0.5f * lfoVol); // tremolo
            mono += y * g;

            if (! v.ampEnv.isActive() && ! v.keyDown)
                v.active = false;
        }

        // myk begrensning etter summering: akkorder klipper aldri hardt i verten
        mono = std::tanh (mono * 0.9f);

        // --- effekter (stereo) ---
        chorusPhase += 0.7f / sr;
        if (chorusPhase >= 1.f) chorusPhase -= std::floor (chorusPhase);

        for (int ch = 0; ch < numChannels && ch < 2; ++ch)
        {
            auto* out = buffer.getWritePointer (ch, i);

            // chorus: kort modulert delay
            const float cLfo = std::sin (juce::MathConstants<float>::twoPi * (chorusPhase + 0.25f * ch));
            const float cDelay = 0.012f * sr + 0.006f * sr * (0.5f + 0.5f * cLfo);
            chorusLine[ch].pushSample (0, mono);
            const float chorusTap = chorusLine[ch].popSample (0, cDelay, true);
            float sig = mono * (1.f - 0.5f * chorusAmt * chorusLv) + 0.5f * chorusAmt * chorusLv * chorusTap;

            // delay med feedback (dempet i tilbakemeldingen)
            const float dSamples = juce::jlimit (1.f, 1.05f * sr, delayTime * sr);
            const float tap = delayLine[ch].popSample (0, dSamples, true);
            delayFbState[ch] += 0.35f * (tap - delayFbState[ch]); // ett-polet lowpass i feedback
            delayLine[ch].pushSample (0, sig + delayFbState[ch] * delayFb);
            sig = sig * (1.f - 0.6f * delayAmt * delayLv) + 0.6f * delayAmt * delayLv * tap;

            *out += sig * masterVol;
        }
    }
}

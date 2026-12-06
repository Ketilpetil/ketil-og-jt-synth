#include "Displays.h"

float oscWaveValue (float t, int wave)
{
    switch (wave)
    {
        case 0:  return std::sin (t * juce::MathConstants<float>::twoPi);
        case 1:  return 4.f * std::abs (t - 0.5f) - 1.f;
        case 3:  return t < 0.5f ? 1.f : -1.f;
        default: return 2.f * t - 1.f;
    }
}

float paramF (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float fb)
{
    if (auto* p = apvts.getParameter (id))
        return p->convertFrom0to1 (p->getValue());
    return fb;
}
int paramI (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, int fb)
{
    if (auto* p = apvts.getParameter (id))
        return (int) std::lround (p->convertFrom0to1 (p->getValue()));
    return fb;
}
bool paramB (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, bool fb)
{
    if (auto* p = apvts.getParameter (id))
        return p->getValue() > 0.5f;
    return fb;
}

static double nowMs() { return juce::Time::getMillisecondCounterHiRes(); }
static double dtSince (double& lastMs)
{
    const double now = nowMs();
    const double dt = (now - lastMs) / 1000.0;
    lastMs = now;
    return juce::jlimit (0.0, 0.1, dt);
}

static void displayFrame (juce::Graphics& g, juce::Rectangle<float> b)
{
    g.setColour (juce::Colour (0xff10151d));
    g.fillRoundedRectangle (b, 5.f);
    g.setColour (juce::Colour (0xff93a0b4));
    g.drawRoundedRectangle (b, 5.f, 1.f);
}

// ---------------------------------------------------------------------------
WaveDisplay::WaveDisplay (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    lastMs = nowMs();
    startTimerHz (50);
}

void WaveDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    displayFrame (g, b);

    const int wave      = paramI (apvts, param::oscWave, 1);
    const bool subOn    = paramB (apvts, param::subOn, false);
    const float subLv   = paramF (apvts, param::subLevel, 0.6f);
    const int lfoTarget = paramI (apvts, param::lfoTarget, 0);
    const bool lfoOn    = paramB (apvts, param::lfoOn, true);
    const float lfoRate = paramF (apvts, param::lfoRate, 5.f);
    const float lfoAmt  = paramF (apvts, param::lfoAmt, 0.f);
    const int lfoWave   = paramI (apvts, param::lfoWave, 0);

    const double dt = dtSince (lastMs);
    const float lv = lfo.update (dt, lfoRate, lfoWave, lfoOn);
    const float cycles   = paramF (apvts, param::dispWidth, 2.f);   // bredde (antall bølger)
    const float speedMul = paramF (apvts, param::dispSpeed, 1.f);   // fart
    scroll += dt * speedMul * speedMul * 0.9; // kvadratisk: 0→0, 1→0.9, 2→3.6, 3→8.1 bølger/s

    const float cy = b.getCentreY();
    const float amp = b.getHeight() * 0.36f;

    auto drawWave = [&] (int w, float phaseShift, juce::Colour colour, float thickness)
    {
        juce::Path p;
        const int n = 140;
        for (int i = 0; i <= n; ++i)
        {
            const float x = b.getX() + b.getWidth() * (float) i / (float) n;
            float t = (float) std::fmod (scroll + cycles * (float) i / (float) n + phaseShift, 1.0);
            if (lfoTarget == 0 && lfoOn && lfoAmt > 0.f)
                t = (float) std::fmod (t + lv * lfoAmt * 0.10, 1.0); // vibrato: bølgen vrir seg
            const float y = cy - oscWaveValue (t, w) * amp;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::JointStyle::curved));
    };

    if (subOn)
        drawWave (3, 0.25f, juce::Colours::white.withAlpha (0.25f + 0.45f * subLv), 1.5f);
    drawWave (wave, 0.f, juce::Colour (0xffffb066), 2.2f);
}

// ---------------------------------------------------------------------------
FilterDisplay::FilterDisplay (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    lastMs = nowMs();
    startTimerHz (50);
}

void FilterDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    displayFrame (g, b);

    float cutoff = paramF (apvts, param::cutoff, 9000.f);
    const float reso    = paramF (apvts, param::reso, 0.15f);
    const int lfoTarget = paramI (apvts, param::lfoTarget, 0);
    const bool lfoOn    = paramB (apvts, param::lfoOn, true);
    const float lfoRate = paramF (apvts, param::lfoRate, 5.f);
    const float lfoAmt  = paramF (apvts, param::lfoAmt, 0.f);
    const int lfoWave   = paramI (apvts, param::lfoWave, 0);

    const double dt = dtSince (lastMs);
    lfo.update (dt, lfoRate, lfoWave, lfoOn);
    const float lv = lfo.lastValue;

    if (lfoTarget == 1 && lfoOn)
        cutoff *= std::exp2 (lv * lfoAmt * 3.f); // «wah»: cutoff svinger
    cutoff = juce::jlimit (20.f, 18000.f, cutoff);

    const float fMin = 20.f, fMax = 18000.f;
    auto xOfFreq = [&] (float f) { return b.getX() + b.getWidth() * (float) ((std::log2 (f) - std::log2 (fMin)) / (std::log2 (fMax) - std::log2 (fMin))); };
    auto freqOfX = [&] (float x) { return std::exp2 (std::log2 (fMin) + (x - b.getX()) / b.getWidth() * (std::log2 (fMax) - std::log2 (fMin))); };

    // 24 dB lowpass (to TPT-stadier) + resonans-topp ved cutoff
    juce::Path curve;
    const int n = 160;
    for (int i = 0; i <= n; ++i)
    {
        const float x = b.getX() + b.getWidth() * (float) i / (float) n;
        const float f = freqOfX (x);
        const float r = f / cutoff;
        float mag = 1.f / std::sqrt (1.f + r * r * r * r);   // én 12 dB-stadie
        mag *= mag;                                          // to stadier = 24 dB
        mag *= 1.f + reso * 14.f * std::exp (-std::pow (std::log2 (juce::jmax (0.01f, r)), 2.f) / (2.f * 0.22f));
        float dB = 20.f * std::log10 (juce::jmax (1e-4f, mag));
        dB = juce::jlimit (-48.f, 18.f, dB);
        const float y = b.getBottom() - (dB + 48.f) / 66.f * b.getHeight();
        if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }

    juce::Path fill = curve;
    fill.lineTo (b.getRight(), b.getBottom());
    fill.lineTo (b.getX(), b.getBottom());
    fill.closeSubPath();
    g.setColour (juce::Colour (0x664d9e57));
    g.fillPath (fill);
    g.setColour (juce::Colour (0xff4d9e57));
    g.strokePath (curve, juce::PathStrokeType (2.f));

    // cutoff-markør
    g.setColour (juce::Colour (0xffff7a3d));
    g.drawLine (juce::Line<float> (xOfFreq (cutoff), b.getY(), xOfFreq (cutoff), b.getBottom()), 1.5f);
}

// ---------------------------------------------------------------------------
AdsrDisplay::AdsrDisplay (juce::AudioProcessorValueTreeState& state, const NotePulse& p)
    : apvts (state), pulse (p)
{
    lastMs = nowMs();
    startTimerHz (50);
}

void AdsrDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    displayFrame (g, b);

    const float a = paramF (apvts, param::aAttack, 0.01f);
    const float d = paramF (apvts, param::aDecay, 0.25f);
    const float s = paramF (apvts, param::aSustain, 0.9f);
    const float r = paramF (apvts, param::aRelease, 0.35f);
    const int lfoTarget = paramI (apvts, param::lfoTarget, 0);
    const bool lfoOn    = paramB (apvts, param::lfoOn, true);
    const float lfoRate = paramF (apvts, param::lfoRate, 5.f);
    const float lfoAmt  = paramF (apvts, param::lfoAmt, 0.f);
    const int lfoWave   = paramI (apvts, param::lfoWave, 0);

    const double dt = dtSince (lastMs);
    const float lv = lfo.update (dt, lfoRate, lfoWave, lfoOn);

    // tremolo når LFO-mål = volum: envelopen pulserer i høyden
    float volScale = 1.f;
    if (lfoTarget == 2 && lfoOn)
        volScale = 1.f - (0.5f - 0.5f * lv) * lfoAmt;

    const float hold = 0.8f;   // så lang "hold"-del som tegnes i grafen
    const float T = juce::jmax (0.05f, a + d + hold + r);

    auto envAt = [&] (float t) -> float
    {
        if (t < a) return t / juce::jmax (0.001f, a);
        if (t < a + d) return 1.f - (1.f - s) * (t - a) / juce::jmax (0.001f, d);
        if (t < a + d + hold) return s;
        return s * (1.f - (t - a - d - hold) / juce::jmax (0.001f, r));
    };

    // playhead følger faktiske MIDI-tangenter: attack/decay/sustain mens tangenten holdes,
    // release etter at den slippes
    const double now   = nowMs();
    const double onMs  = pulse.lastNoteOnMs.load();
    const double offMs = pulse.lastNoteOffMs.load();
    const int held     = pulse.heldNotes.load();

    float pt = 0.f, envNow = 0.f;
    if (onMs > 0.0)
    {
        if (held > 0 && onMs >= offMs)
        {
            const float t = (float) ((now - onMs) / 1000.0);
            pt = juce::jmin (t, a + d + hold);
            envNow = juce::jlimit (0.f, 1.f, envAt (pt));
        }
        else
        {
            const float tOff = (float) ((now - offMs) / 1000.0);
            pt = juce::jmin (a + d + hold + tOff, T);
            envNow = juce::jlimit (0.f, 1.f, envAt (pt));
        }
    }

    const float top = b.getY() + 3.f, bottom = b.getBottom() - 3.f;
    auto yOf = [&] (float env) { return bottom - juce::jlimit (0.f, 1.f, env * volScale) * (bottom - top); };
    auto xOf = [&] (float t) { return b.getX() + b.getWidth() * juce::jlimit (0.f, 1.f, t / T); };

    // hele envelopen, dempet
    juce::Path env;
    env.startNewSubPath (xOf (0.f), yOf (0.f));
    env.lineTo (xOf (a), yOf (1.f));
    env.lineTo (xOf (a + d), yOf (s));
    env.lineTo (xOf (a + d + hold), yOf (s));
    env.lineTo (xOf (T), yOf (0.f));
    g.setColour (juce::Colour (0xffc9a227).withAlpha (0.4f));
    g.strokePath (env, juce::PathStrokeType (1.5f));

    if (onMs > 0.0)
    {
        // delen av envelopen som allerede er "spilt" — lys linje frem til playhead
        juce::Path played;
        const int n = 60;
        for (int i = 0; i <= n; ++i)
        {
            const float t = pt * (float) i / (float) n;
            const float x = xOf (t), y = yOf (envAt (t));
            if (i == 0) played.startNewSubPath (x, y); else played.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xffc9a227));
        g.strokePath (played, juce::PathStrokeType (2.2f));

        // playhead-prikk der volumet er akkurat nå
        const float dx = xOf (pt), dy = yOf (envNow);
        g.setColour (juce::Colour (0xffffd75e));
        g.fillEllipse (dx - 4.f, dy - 4.f, 8.f, 8.f);
        g.setColour (juce::Colour (0xff7a5c00));
        g.drawEllipse (dx - 4.f, dy - 4.f, 8.f, 8.f, 1.f);
    }
    else
    {
        g.setColour (juce::Colour (0xff6a6470));
        g.setFont (juce::Font (juce::FontOptions (9.5f)));
        g.drawText (UTF8STR ("Trykk en tangent - så følger prikken med"), b.toNearestInt(), juce::Justification::centred);
    }
}

// ---------------------------------------------------------------------------
LfoDisplay::LfoDisplay (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    lastMs = nowMs();
    startTimerHz (50);
}

void LfoDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    displayFrame (g, b);

    const bool lfoOn    = paramB (apvts, param::lfoOn, true);
    const int lfoWave   = paramI (apvts, param::lfoWave, 0);
    const float lfoRate = paramF (apvts, param::lfoRate, 5.f);
    const float lfoAmt  = paramF (apvts, param::lfoAmt, 0.f);

    const double dt = dtSince (lastMs);
    lfo.update (dt, lfoRate, lfoWave, lfoOn);

    const float cy = b.getCentreY();

    if (! lfoOn)
    {
        g.setColour (juce::Colour (0xff6a6470));
        g.drawLine (juce::Line<float> (b.getX(), cy, b.getRight(), cy), 1.5f);
        g.setFont (juce::Font (juce::FontOptions (9.5f)));
        g.drawText (UTF8STR ("LFO er AV"), b.toNearestInt(), juce::Justification::centred);
        return;
    }

    const float amp = 3.f + lfoAmt * (b.getHeight() * 0.42f);
    const double ph = lfo.currentPhase();
    juce::Path p;
    const int n = 140;
    for (int i = 0; i <= n; ++i)
    {
        const float x = b.getX() + b.getWidth() * (float) i / (float) n;
        const float t = (float) std::fmod (ph + 3.0 * (float) i / (float) n, 1.0);
        float v;
        switch (lfoWave)
        {
            case 1:  v = 4.f * std::abs (t - 0.5f) - 1.f; break;
            case 2:  v = t < 0.5f ? 1.f : -1.f; break;
            default: v = std::sin (t * juce::MathConstants<float>::twoPi); break;
        }
        const float y = cy - v * amp;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (juce::Colour (0xffb48ce0));
    g.strokePath (p, juce::PathStrokeType (2.f));
}

// ---------------------------------------------------------------------------
EchoDisplay::EchoDisplay (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    lastMs = nowMs();
    startTimerHz (50);
}

void EchoDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    displayFrame (g, b);

    const bool delayOn = paramB (apvts, param::delayOn, false);
    const float time   = paramF (apvts, param::delayTime, 0.375f);
    const float amt    = paramF (apvts, param::delayAmt, 0.25f);
    const float fb     = paramF (apvts, param::delayFb, 0.3f);

    const double dt = dtSince (lastMs);
    anim = std::fmod (anim + dt, 1.0); // 0..1 sekund vindu

    const float cy = b.getCentreY();
    g.setColour (juce::Colour (0xff4a4450));
    g.drawLine (juce::Line<float> (b.getX(), cy, b.getRight(), cy), 1.f);

    if (! delayOn)
    {
        g.setColour (juce::Colour (0xff6a6470));
        g.setFont (juce::Font (juce::FontOptions (9.5f)));
        g.drawText (UTF8STR ("Delay er AV"), b.toNearestInt(), juce::Justification::centred);
        return;
    }

    // hoved-prikk sveiper over 1 sekund; ekkoer ligger etter med delayTime-intervall
    auto drawDot = [&] (float tSec, float alpha, float radius)
    {
        const float x = b.getX() + b.getWidth() * juce::jlimit (0.f, 1.f, tSec);
        g.setColour (juce::Colour (0xffff8a8a).withAlpha (alpha * (0.3f + 0.7f * amt)));
        g.fillEllipse (x - radius, cy - radius, radius * 2.f, radius * 2.f);
    };

    float t = (float) anim;
    drawDot (t, 1.f, 4.f);
    for (int k = 1; k <= 4; ++k)
    {
        const float e = t - k * time;
        if (e >= 0.f)
            drawDot (e, std::pow (fb, (float) k), 3.f);
    }
}

// ---------------------------------------------------------------------------
VuMeter::VuMeter (juce::AudioProcessorValueTreeState&, std::atomic<float>& lv) : level (lv)
{
    startTimerHz (50);
}

void VuMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    displayFrame (g, b);

    const float lv = juce::jlimit (0.f, 1.f, level.load());
    const float h = b.getHeight() * lv;
    auto bar = juce::Rectangle<float> (b.getX() + 3.f, b.getBottom() - 3.f - h, b.getWidth() - 6.f, h);
    auto colour = lv > 0.9f  ? juce::Colour (0xffd84f4f)
                 : lv > 0.65f ? juce::Colour (0xffe0b23d)
                              : juce::Colour (0xff6fce62);
    g.setColour (colour);
    if (h > 0.5f)
        g.fillRoundedRectangle (bar, 2.f);
}

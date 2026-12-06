#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_processors/juce_audio_processors.h>

// Palett - rolige, tydelige seksjonsfarger (JUNO-60-aktig panel)
namespace palette
{
    // JUNO-60-inspirert: mørk blågrå metallpanel, hvite rammer/tekster
    inline const juce::Colour panelBg     { 0xff3f4c61 };
    inline const juce::Colour vcoBg       { 0xff465573 };
    inline const juce::Colour filterBg    { 0xff42536b };
    inline const juce::Colour ampBg       { 0xff4a5578 };
    inline const juce::Colour lfoBg       { 0xff44516e };
    inline const juce::Colour fxBg        { 0xff4c4f6e };
    inline const juce::Colour masterBg    { 0xff424e63 };
    inline const juce::Colour plakatBg    { 0xffff7a3d };  // korall/oransje plakat (beholdes)
    inline const juce::Colour plakatText  { 0xffffffff };
    inline const juce::Colour knobBody    { 0xff161c26 };
    inline const juce::Colour knobTrack   { 0xff8494aa };
    inline const juce::Colour textDark    { 0xfff4f7fb };  // lys tekst på mørkt panel
    inline const juce::Colour textSoft    { 0xffc2cbda };
    inline const juce::Colour lineLight   { 0xffdfe6f0 };  // hvite silkscreen-linjer
    inline const juce::Colour buttonBg    { 0xff242d3b };
    inline const juce::Colour buttonOn    { 0xfff4f7fb };
}

// Forklaringslinje: hver kontroll får en egen muslytter (mouseEnter/Exit leveres alltid
// direkte til komponenten under pekeren — også når plugin-en ligger inne i en DAW).
class HintManager
{
public:
    static HintManager& instance() { static HintManager m; return m; }
    std::function<void (const juce::String&)> showHint;   // tom streng = vis default
    void registerComponent (juce::Component& c, const juce::String& text);
    void clear();
private:
    std::map<juce::Component*, std::unique_ptr<juce::MouseListener>> listeners;
};

inline void setHint (juce::Component& c, const juce::String& text)
{
    c.getProperties().set ("hint", text);
    HintManager::instance().registerComponent (c, text);
}
inline juce::String getHint (const juce::Component& c) { return c.getProperties().getWithDefault ("hint", juce::var()).toString(); }

// Tegner et bølgeform-ikon (0 sinus, 1 triangel, 2 sag, 3 firkant)
void drawWaveformIcon (juce::Graphics& g, juce::Rectangle<float> area, int wave, juce::Colour colour);

// LookAndFeel med runde, analoge dreiekontroller
class SynthLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SynthLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& b,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class RotaryKnob : public juce::Slider
{
public:
    explicit RotaryKnob (const juce::String& name);
};

// Rund knob med navn over og verdi under
class KnobWithLabel : public juce::Component, private juce::Slider::Listener
{
public:
    KnobWithLabel (const juce::String& name, std::function<juce::String (float)> format);
    void attach (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId);
    void setHint (const juce::String& text) { ::setHint (*this, text); ::setHint (knob, text); ::setHint (nameLabel, text); ::setHint (valueLabel, text); }
    void setAccent (juce::Colour c) { accent = c; }
    void resized() override;
    void paint (juce::Graphics&) override;
    RotaryKnob knob;

private:
    void sliderValueChanged (juce::Slider*) override;
    juce::Label nameLabel, valueLabel;
    std::function<juce::String (float)> format;
    juce::Colour accent { 0xffff7a3d };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Av/på-knapp i "analog" stil
class SynthToggle : public juce::ToggleButton
{
public:
    explicit SynthToggle (const juce::String& text);
    void paint (juce::Graphics&) override;
};

// Av/på-knapp med bølgeform-ikon (for bølgeformvelger)
class IconToggleButton : public juce::ToggleButton
{
public:
    IconToggleButton (int waveIndex, const juce::String& text);
    void paint (juce::Graphics& g) override;
    int wave;
};

// Knapperad som velger heltallsparameter (bølgeform, LFO-mål, LFO-form)
class ParamButtonGroup : public juce::Component, private juce::Timer
{
public:
    ParamButtonGroup (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                      std::vector<std::pair<int, juce::String>> options, bool drawIcons);
    ~ParamButtonGroup() override { stopTimer(); }
    void resized() override;
    void timerCallback() override;
    void setHints (const std::vector<juce::String>& texts); // én per knapp

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::String paramId;
    bool icons = false;
    std::vector<std::pair<int, juce::String>> options;
    std::vector<std::unique_ptr<juce::ToggleButton>> buttons;
};

// Seksjonspanel med egen bakgrunnsfarge og tittel
class SectionPanel : public juce::Component
{
public:
    SectionPanel (const juce::String& title, juce::Colour bg, juce::Colour accent);
    void paint (juce::Graphics& g) override;
    void resized() override { titleLabel.setBounds (getLocalBounds().removeFromTop (24).reduced (8, 0)); }
    juce::Label titleLabel;
    juce::Colour bgColour, accentColour;
};

// Pedagogisk tekst nederst i en seksjon
class PedText : public juce::Label
{
public:
    explicit PedText (const juce::String& text);
};

// Oppgavepanelet som åpnes med «Oppgaver»-knappen
class TasksPanel : public juce::Component
{
public:
    TasksPanel();
    void paint (juce::Graphics& g) override;
    void resized() override;
    juce::TextButton closeButton { "Lukk oppgaver" };
    std::function<void()> onClose;   // kalles når brukeren lukker panelet

private:
    juce::Rectangle<float> panelRect() const;
    juce::Viewport viewport;
    juce::Component content;
};

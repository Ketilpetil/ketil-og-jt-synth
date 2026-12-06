#include "Widgets.h"
#include "../AppInfo.h"

// ---------------------------------------------------------------------------
class HintMouseListener : public juce::MouseListener
{
public:
    explicit HintMouseListener (juce::String t) : text (std::move (t)) {}
    void mouseEnter (const juce::MouseEvent&) override { if (HintManager::instance().showHint) HintManager::instance().showHint (text); }
    void mouseExit  (const juce::MouseEvent&) override { if (HintManager::instance().showHint) HintManager::instance().showHint ({}); }
private:
    juce::String text;
};

void HintManager::registerComponent (juce::Component& c, const juce::String& text)
{
    auto it = listeners.find (&c);
    if (it != listeners.end())
        c.removeMouseListener (it->second.get());
    auto l = std::make_unique<HintMouseListener> (text);
    c.addMouseListener (l.get(), false);
    listeners[&c] = std::move (l);
}

void HintManager::clear()
{
    for (auto& [c, l] : listeners)
        c->removeMouseListener (l.get());
    listeners.clear();
}

void drawWaveformIcon (juce::Graphics& g, juce::Rectangle<float> area, int wave, juce::Colour colour)
{
    auto r = area.reduced (3.f);
    const float midY = r.getCentreY();
    const float amp  = r.getHeight() * 0.42f;

    juce::Path p;
    const int n = 48;
    for (int i = 0; i <= n; ++i)
    {
        const float t = (float) i / (float) n;
        const float x = r.getX() + t * r.getWidth();
        float y = midY;
        switch (wave)
        {
            case 0: y = midY - std::sin (t * juce::MathConstants<float>::twoPi) * amp; break;
            case 1: y = midY - (4.f * std::abs (t - 0.5f) - 1.f) * amp; break;
            case 3: y = midY - (t < 0.5f ? 1.f : -1.f) * amp; break;
            default: y = midY - (2.f * t - 1.f) * amp; break; // sag
        }
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (2.f, juce::PathStrokeType::JointStyle::curved,
                                            juce::PathStrokeType::EndCapStyle::rounded));
}

// ---------------------------------------------------------------------------
SynthLookAndFeel::SynthLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, palette::plakatBg);
    setColour (juce::ToggleButton::textColourId, palette::textDark);
    setColour (juce::TextButton::buttonColourId, palette::buttonBg);
    setColour (juce::TextButton::textColourOnId, palette::textDark);
    setColour (juce::TextButton::buttonOnColourId, palette::buttonOn);
    setColour (juce::ComboBox::backgroundColourId, palette::buttonBg);
    setColour (juce::ComboBox::outlineColourId, palette::knobTrack);
    setColour (juce::ComboBox::textColourId, palette::textDark);
}

void SynthLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f - 3.f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // kropp
    g.setColour (palette::knobBody);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.f, radius * 2.f);
    g.setColour (juce::Colour (0x55ffffff));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.f, radius * 2.f, 1.5f);

    // spor
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 5.f, radius - 5.f, 0.f, startAngle, endAngle, true);
    g.setColour (palette::knobTrack);
    g.strokePath (track, juce::PathStrokeType (3.f, juce::PathStrokeType::JointStyle::curved,
                                               juce::PathStrokeType::EndCapStyle::rounded));

    // verdi-bue
    if (pos > 0.001f)
    {
        juce::Path val;
        val.addCentredArc (centre.x, centre.y, radius - 5.f, radius - 5.f, 0.f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::JointStyle::curved,
                                                 juce::PathStrokeType::EndCapStyle::rounded));
    }

    // peker (hvit linje, som på JUNO-60). JUCE måler buens vinkler med klokken fra 12-klokken,
    // så punkt på vinkel a = (cx + r*sin a, cy - r*cos a) = (cos(a - pi/2), sin(a - pi/2)).
    // Radiusene klemmes slik at streken aldri krysser sentrum — på små knapper ble
    // indre radius negativ og streken havnet da på motsatt side av buen.
    const float ux = std::cos (angle - juce::MathConstants<float>::halfPi);
    const float uy = std::sin (angle - juce::MathConstants<float>::halfPi);
    const float rTip  = radius - 4.f;
    const float rBase = juce::jmax (2.f, radius - 14.f);
    g.setColour (juce::Colours::white);
    g.drawLine (juce::Line<float> (centre.x + ux * rBase, centre.y + uy * rBase,
                                   centre.x + ux * rTip,  centre.y + uy * rTip), 2.5f);
}

void SynthLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                                         bool highlighted, bool down)
{
    auto bounds = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    g.setColour (on ? palette::buttonOn : palette::buttonBg);
    g.fillRoundedRectangle (bounds, 3.f);
    g.setColour (palette::knobTrack);
    g.drawRoundedRectangle (bounds, 3.f, 1.5f);
    g.setColour (on ? juce::Colour (0xff161c26) : palette::textDark);
    g.setFont (juce::Font (juce::FontOptions (12.f)).withStyle (juce::Font::bold));
    g.drawFittedText (b.getButtonText(), bounds.toNearestInt(), juce::Justification::centred, 1);
}

void SynthLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                             const juce::Colour&, bool highlighted, bool down)
{
    auto bounds = b.getLocalBounds().toFloat().reduced (1.f);
    auto base = b.findColour (juce::TextButton::buttonColourId);
    if (down)             base = base.darker (0.3f);
    else if (highlighted) base = base.brighter (0.18f);
    g.setColour (base);
    g.fillRoundedRectangle (bounds, 3.f);
    g.setColour (palette::knobTrack);
    g.drawRoundedRectangle (bounds, 3.f, 1.5f);
}

// ---------------------------------------------------------------------------
RotaryKnob::RotaryKnob (const juce::String& name) : juce::Slider (name)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setMouseDragSensitivity (150);
    setDoubleClickReturnValue (true, 0.5);
    setWantsKeyboardFocus (false);
}

// ---------------------------------------------------------------------------
KnobWithLabel::KnobWithLabel (const juce::String& name, std::function<juce::String (float)> fmt)
    : knob (name), format (std::move (fmt))
{
    knob.setName (name);
    knob.addListener (this);

    nameLabel.setText (name, juce::dontSendNotification);
    nameLabel.setJustificationType (juce::Justification::centred);
    nameLabel.setColour (juce::Label::textColourId, palette::textDark);
    nameLabel.setFont (juce::Font (juce::FontOptions (11.f)).withStyle (juce::Font::bold));
    addAndMakeVisible (nameLabel);

    valueLabel.setJustificationType (juce::Justification::centred);
    valueLabel.setColour (juce::Label::textColourId, palette::textSoft);
    valueLabel.setFont (juce::Font (juce::FontOptions (10.f)));
    addAndMakeVisible (valueLabel);

    addAndMakeVisible (knob);
}

void KnobWithLabel::attach (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
{
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, knob);
    sliderValueChanged (&knob);
}

void KnobWithLabel::sliderValueChanged (juce::Slider* s)
{
    if (format)
        valueLabel.setText (format (s->getValue()), juce::dontSendNotification);
}

void KnobWithLabel::paint (juce::Graphics&) {}

void KnobWithLabel::resized()
{
    auto r = getLocalBounds();
    nameLabel.setBounds (r.removeFromTop (15));
    valueLabel.setBounds (r.removeFromBottom (14));
    knob.setBounds (r.reduced (2));
}

// ---------------------------------------------------------------------------
SynthToggle::SynthToggle (const juce::String& text) : juce::ToggleButton (text) {}

void SynthToggle::paint (juce::Graphics& g)
{
    getLookAndFeel().drawToggleButton (g, *this, isMouseOver(), isMouseButtonDown());
}

// ---------------------------------------------------------------------------
IconToggleButton::IconToggleButton (int waveIndex, const juce::String& text)
    : juce::ToggleButton (text), wave (waveIndex) {}

void IconToggleButton::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (2.f);
    const bool on = getToggleState();
    g.setColour (on ? palette::buttonOn : palette::buttonBg);
    g.fillRoundedRectangle (bounds, 3.f);
    g.setColour (palette::knobTrack);
    g.drawRoundedRectangle (bounds, 3.f, 1.5f);

    auto iconArea = bounds.removeFromTop (bounds.getHeight() * 0.62f);
    drawWaveformIcon (g, iconArea, wave, on ? juce::Colour (0xff161c26) : palette::textDark);

    g.setColour (on ? juce::Colour (0xff161c26) : palette::textSoft);
    g.setFont (juce::Font (juce::FontOptions (9.5f)).withStyle (juce::Font::bold));
    g.drawFittedText (getButtonText(), bounds.toNearestInt(), juce::Justification::centred, 1);
}

// ---------------------------------------------------------------------------
ParamButtonGroup::ParamButtonGroup (juce::AudioProcessorValueTreeState& state,
                                    const juce::String& id,
                                    std::vector<std::pair<int, juce::String>> opts,
                                    bool drawIcons)
    : apvts (state), paramId (id), icons (drawIcons), options (std::move (opts))
{
    for (auto& [value, text] : options)
    {
        std::unique_ptr<juce::ToggleButton> b;
        if (icons)
            b = std::make_unique<IconToggleButton> (value, text);
        else
            b = std::make_unique<juce::ToggleButton> (text);
        b->setRadioGroupId (7100);
        b->setClickingTogglesState (true);
        b->onClick = [this, value]
        {
            if (auto* p = apvts.getParameter (paramId))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
        };
        b->setName (text);
        buttons.push_back (std::move (b));
        addAndMakeVisible (*buttons.back());
    }
    startTimerHz (20);
    timerCallback();
}

void ParamButtonGroup::setHints (const std::vector<juce::String>& texts)
{
    for (size_t i = 0; i < buttons.size() && i < texts.size(); ++i)
        setHint (*buttons[i], texts[i]);
}

void ParamButtonGroup::timerCallback()
{
    int current = 0;
    if (auto* p = apvts.getParameter (paramId))
        current = (int) std::lround (p->convertFrom0to1 (p->getValue()));
    for (size_t i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState ((int) i == current, juce::dontSendNotification);
}

void ParamButtonGroup::resized()
{
    auto r = getLocalBounds();
    const int n = (int) buttons.size();
    const int gap = 4;
    const int w = (r.getWidth() - gap * (n - 1)) / n;
    for (auto& b : buttons)
    {
        b->setBounds (r.removeFromLeft (w).reduced (0, 1));
        r.removeFromLeft (gap);
    }
}

// ---------------------------------------------------------------------------
SectionPanel::SectionPanel (const juce::String& title, juce::Colour bg, juce::Colour accent)
    : bgColour (bg), accentColour (accent)
{
    titleLabel.setText (title, juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (13.5f)).withStyle (juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, palette::lineLight);
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);
}

void SectionPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (bgColour);
    g.fillRoundedRectangle (r, 6.f);
    // hvit silkscreen-ramme, som på JUNO-60
    g.setColour (palette::lineLight.withAlpha (0.85f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.5f);
    // tittel + hvit understrek
    auto top = r.removeFromTop (24.f);
    g.setColour (palette::lineLight.withAlpha (0.7f));
    g.drawLine (juce::Line<float> (top.getX() + 6.f, top.getBottom() - 1.f, top.getRight() - 6.f, top.getBottom() - 1.f), 1.f);
}

// ---------------------------------------------------------------------------
PedText::PedText (const juce::String& text)
{
    setText (text, juce::dontSendNotification);
    setFont (juce::Font (juce::FontOptions (10.5f)));
    setColour (juce::Label::textColourId, palette::textSoft);
    setJustificationType (juce::Justification::topLeft);
    setMinimumHorizontalScale (0.85f);
}

// ---------------------------------------------------------------------------
TasksPanel::TasksPanel()
{
    closeButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3d6ea5));
    closeButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    closeButton.onClick = [this] { if (onClose) onClose(); };
    setHint (closeButton, UTF8STR ("Lukk oppgavepanelet og gå tilbake til synthen."));
    addAndMakeVisible (closeButton);

    struct Task { juce::String title, text; };
    static const std::vector<Task> tasks =
    {
        { UTF8STR("1 · Første tone"),
          UTF8STR("Oscillatoren lager lyden.\nØvelse: Trykk en tangent på MIDI-keyboardet og velg hver " "bølgeform - sinus, triangel, sag, firkant.\nLydmål: Hør forskjellen på myk sinus og rik, hard sag.") },
        { UTF8STR("2 · Lag en pad"),
          UTF8STR("Lang Attack og lang Release gir myke overganger.\nØvelse: Sett Attack og Release nesten helt opp " "i forsterker-seksjonen, og hold en akkord.\nLydmål: En myk, svellende pad-lyd.") },
        { UTF8STR("3 · Tykk bass"),
          UTF8STR("Sub-oscillatoren lager en oktav under hovedtonen.\nØvelse: Slå på sub-osc, sett cutoff lavt, " "og spill lave toner.\nLydmål: En rund, tykk bass.") },
        { UTF8STR("4 · Filter-sveip"),
          UTF8STR("Filter-ADSR-en åpner filteret mens tonen klinger.\nØvelse: Sett cutoff helt ned, ADSR-mengde helt opp, " "og spill én lang tone.\nLydmål: En lyd som åpner seg som en «wah».") },
        { UTF8STR("5 · Vibrato-sang"),
          UTF8STR("LFO på pitch lager vibrato.\nØvelse: Sett LFO-mål til «Pitch», mengde ca. halvveis, og spill en tone.\n" "Lydmål: Syngende vibrato som på en sangerstemme.") },
        { UTF8STR("6 · Fiolin-aktig"),
          UTF8STR("Sag + vibrato + litt chorus ligner strykere.\nØvelse: Velg sag, LFO-mål «Pitch», og slå chorus på lav mengde.\n" "Lydmål: En lyd som ligner en fiolin.") },
        { UTF8STR("7 · Disko-firkant"),
          UTF8STR("LFO på volum lager pulserende tremolo.\nØvelse: Velg firkant, sett LFO-mål til «Volum» og mengde høyt.\n" "Lydmål: En pulserende disko-lyd.") },
    };

    int y = 8;
    for (const auto& t : tasks)
    {
        auto* title = new juce::Label();
        title->setText (t.title, juce::dontSendNotification);
        title->setFont (juce::Font (juce::FontOptions (13.5f)).withStyle (juce::Font::bold));
        title->setColour (juce::Label::textColourId, juce::Colour (0xffb34a00));
        title->setBounds (12, y, 420, 20);
        content.addAndMakeVisible (title);
        y += 22;

        auto* body = new juce::Label();
        body->setText (t.text, juce::dontSendNotification);
        body->setFont (juce::Font (juce::FontOptions (12.f)));
        body->setColour (juce::Label::textColourId, juce::Colour (0xff2a3240)); // mørk tekst på lyst panel
        body->setJustificationType (juce::Justification::topLeft);
        body->setBounds (12, y, 420, 78);
        content.addAndMakeVisible (body);
        y += 84;
    }
    content.setSize (444, y + 8);

    viewport.setViewedComponent (&content, false);
    addAndMakeVisible (viewport);
}

juce::Rectangle<float> TasksPanel::panelRect() const
{
    return getLocalBounds().toFloat()
        .withSizeKeepingCentre (470.f, juce::jmin (560.f, (float) getHeight() - 12.f))
        .reduced (2.f);
}

void TasksPanel::paint (juce::Graphics& g)
{
    // mørkt bakteppe
    g.fillAll (juce::Colour (0x99000000));
    // selve panelet
    auto r = panelRect();
    g.setColour (juce::Colour (0xfffdf9f2));
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (palette::plakatBg);
    g.drawRoundedRectangle (r, 10.f, 2.5f);

    auto header = r.removeFromTop (44.f);
    g.setColour (palette::plakatBg);
    g.fillRoundedRectangle (header.reduced (2.f).removeFromTop (40.f), 8.f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (17.f)).withStyle (juce::Font::bold));
    g.drawFittedText (UTF8STR("Oppgaver - prøv deg frem!"), header.toNearestInt(), juce::Justification::centred, 1);
}

void TasksPanel::resized()
{
    auto panel = panelRect().toNearestInt();
    closeButton.setBounds (panel.removeFromBottom (40).removeFromRight (140).translated (0, -2));
    panel.removeFromTop (48.f);
    panel.removeFromBottom (52.f);
    viewport.setBounds (panel.reduced (6, 0));
}

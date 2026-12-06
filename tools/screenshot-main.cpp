// Lite verktøy som lager et ekte skjermbilde av synth-GUI-en (brukes til README).
// Bygges kun når -DKETILJT_BUILD_SCREENSHOT_TOOL=ON.
#include <juce_gui_extra/juce_gui_extra.h>
#include "../Source/PluginProcessor.h"
#include "../Source/AppInfo.h"
#include "../Source/ui/Widgets.h"

static void engine_probe (KetilJTSynthAudioProcessor* p, juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    p->processBlock (buf, midi);
}

class ScreenshotApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "SynthScreenshot"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        auto* processor = new KetilJTSynthAudioProcessor();
        processor->prepareToPlay (44100.0, 512);

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor->createEditor());
        editor->setSize (1160, 540);
        {
            int hintCount = 0;
            std::function<void (juce::Component*)> walk = [&] (juce::Component* c)
            {
                if (getHint (*c).isNotEmpty()) ++hintCount;
                for (int i = 0; i < c->getNumChildComponents(); ++i) walk (c->getChildComponent (i));
            };
            walk (editor.get());
            juce::Logger::writeToLog ("Antall komponenter med hint: " + juce::String (hintCount));
        }

        juce::Image img = editor->createComponentSnapshot (editor->getLocalBounds());
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile ("synth-ui.png"));
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat png;
        if (png.writeImageToStream (img, fos))
            juce::Logger::writeToLog ("Skrev " + out.getFullPathName());
        else
            juce::Logger::writeToLog ("Kunne ikke skrive PNG");

        // skjermdump med oppgave-panelet åpent
        std::function<TasksPanel* (juce::Component*)> findTasks = [&] (juce::Component* c) -> TasksPanel*
        {
            if (auto* tp = dynamic_cast<TasksPanel*> (c)) return tp;
            for (int i = 0; i < c->getNumChildComponents(); ++i)
                if (auto* r = findTasks (c->getChildComponent (i))) return r;
            return nullptr;
        };
        if (auto* tp = findTasks (editor.get()))
        {
            tp->setVisible (true);
            juce::Image img2 = editor->createComponentSnapshot (editor->getLocalBounds());
            juce::File out2 (juce::File::getCurrentWorkingDirectory().getChildFile ("synth-tasks.png"));
            juce::FileOutputStream fos2 (out2);
            juce::PNGImageFormat png2;
            if (png2.writeImageToStream (img2, fos2))
                juce::Logger::writeToLog ("Skrev " + out2.getFullPathName());
            tp->setVisible (false);
        }


        // skjermdump mens en tangent holdes inne (ADSR-playhead skal stå i sustain)
        {
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            juce::AudioBuffer<float> buf (2, 512);
            for (int i = 0; i < 30; ++i) { buf.clear(); engine_probe (processor, buf, midi); midi.clear(); }
            juce::Image img3 = editor->createComponentSnapshot (editor->getLocalBounds());
            juce::File out3 (juce::File::getCurrentWorkingDirectory().getChildFile ("synth-adsr.png"));
            juce::FileOutputStream fos3 (out3);
            juce::PNGImageFormat png3;
            if (png3.writeImageToStream (img3, fos3))
                juce::Logger::writeToLog ("Skrev " + out3.getFullPathName());
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            for (int i = 0; i < 4; ++i) { buf.clear(); engine_probe (processor, buf, midi); midi.clear(); }
        }

        // DSP-selvtkjøring: send note-on, render 1 sekund, sjekk at det faktisk låter
        {
            juce::MidiBuffer midi;
            for (int n : { 48, 52, 55, 60, 64, 67, 72, 76 }) // 8-stemmers akkord
                midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
            const int blockSize = 512;
            juce::AudioBuffer<float> buf (2, blockSize);
            double sum = 0.0; int count = 0; float peak = 0.f;
            for (int i = 0; i < 90; ++i) // ~1 sekund ved 44.1 kHz
            {
                buf.clear();
                engine_probe (processor, buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int n = 0; n < blockSize; ++n)
                    {
                        const float s = buf.getSample (ch, n);
                        sum += (double) s * s; ++count;
                        peak = std::max (peak, std::abs (s));
                    }
                midi.clear();
            }
            juce::Logger::writeToLog ("8-stemmers akkord: peak = " + juce::String (peak, 4)
                                      + (peak <= 1.0f ? "  (OK, klipper ikke)" : "  (FEIL: over 1.0!)"));
            for (int n : { 48, 52, 55, 60, 64, 67, 72, 76 })
                midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            for (int i = 0; i < 30; ++i)
            {
                buf.clear();
                engine_probe (processor, buf, midi);
                midi.clear();
            }
            double rms = std::sqrt (sum / (double) count);
            juce::Logger::writeToLog ("DSP-selvtkjøring RMS = " + juce::String (rms, 5) + (rms > 0.001 ? "  (OK, lyd!)" : "  (FEIL: ingen lyd)"));

            // ekko-test: slå på delay, spill kort tone, mål RMS i halen etterpå
            auto setParam = [&] (const juce::String& id, float v)
            {
                if (auto* prm = processor->apvts.getParameter (id))
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            };
            setParam (param::delayOn, 1.f);
            setParam (param::delayAmt, 0.9f);
            setParam (param::delayTime, 0.3f);
            setParam (param::delayFb, 0.6f);
            setParam (param::chorusOn, 0.f);
            juce::MidiBuffer m2;
            m2.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            for (int i = 0; i < 8; ++i) { buf.clear(); engine_probe (processor, buf, m2); m2.clear(); } // kort tone
            m2.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            for (int i = 0; i < 3; ++i) { buf.clear(); engine_probe (processor, buf, m2); m2.clear(); }
            double sum2 = 0.0; int count2 = 0;
            for (int i = 0; i < 60; ++i) // ~0.7 s hale etter at tangenten er sluppet
            {
                buf.clear();
                engine_probe (processor, buf, m2);
                for (int ch = 0; ch < 2; ++ch)
                    for (int n = 0; n < blockSize; ++n) { sum2 += (double) buf.getSample (ch, n) * buf.getSample (ch, n); ++count2; }
            }
            double rms2 = std::sqrt (sum2 / (double) count2);
            juce::Logger::writeToLog ("Ekko-test RMS i hale = " + juce::String (rms2, 5) + (rms2 > 0.005 ? "  (OK, delay/ekko virker!)" : "  (FEIL: ingen ekko)"));
            setParam (param::delayOn, 0.f);
        }

        delete processor;
        quit();
    }

    void shutdown() override {}
};

START_JUCE_APPLICATION (ScreenshotApp)

// Lite verktøy som lager et ekte skjermbilde av synth-GUI-en (brukes til README).
// Bygges kun når -DKETILJT_BUILD_SCREENSHOT_TOOL=ON.
#include <juce_gui_extra/juce_gui_extra.h>
#include "../Source/PluginProcessor.h"
#include "../Source/AppInfo.h"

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
        editor->setSize (1160, 510);

        juce::Image img = editor->createComponentSnapshot (editor->getLocalBounds());
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile ("synth-ui.png"));
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat png;
        if (png.writeImageToStream (img, fos))
            juce::Logger::writeToLog ("Skrev " + out.getFullPathName());
        else
            juce::Logger::writeToLog ("Kunne ikke skrive PNG");


        // DSP-selvtkjøring: send note-on, render 1 sekund, sjekk at det faktisk låter
        {
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, 64, 0.9f), 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, 67, 0.9f), 0);
            const int blockSize = 512;
            juce::AudioBuffer<float> buf (2, blockSize);
            double sum = 0.0; int count = 0;
            for (int i = 0; i < 90; ++i) // ~1 sekund ved 44.1 kHz
            {
                buf.clear();
                engine_probe (processor, buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int n = 0; n < blockSize; ++n) { sum += (double) buf.getSample (ch, n) * buf.getSample (ch, n); ++count; }
                midi.clear();
            }
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            midi.addEvent (juce::MidiMessage::noteOff (1, 64), 0);
            midi.addEvent (juce::MidiMessage::noteOff (1, 67), 0);
            for (int i = 0; i < 30; ++i)
            {
                buf.clear();
                engine_probe (processor, buf, midi);
                midi.clear();
            }
            double rms = std::sqrt (sum / (double) count);
            juce::Logger::writeToLog ("DSP-selvtkjøring RMS = " + juce::String (rms, 5) + (rms > 0.001 ? "  (OK, lyd!)" : "  (FEIL: ingen lyd)"));
        }

        delete processor;
        quit();
    }

    void shutdown() override {}
};

START_JUCE_APPLICATION (ScreenshotApp)

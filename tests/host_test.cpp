// Headless host test: exercises MIDI learn through processBlock, state
// save/restore, and renders the editor to PNG snapshots.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

using namespace juce;

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::cout << "FAIL: " << msg << "\n"; } else std::cout << "ok:   " << msg << "\n"; } while (0)

static void runBlock (MutaverbsProcessor& p, MidiBuffer& midi)
{
    AudioBuffer<float> buf (2, 512);
    buf.clear();
    buf.setSample (0, 0, 0.5f);
    p.processBlock (buf, midi);
}

static void snapshot (Component& c, const String& path)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    File f (path);
    f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat().writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const String outDir = argc > 1 ? argv[1] : "/tmp";

    auto proc = std::make_unique<MutaverbsProcessor>();
    proc->setPlayConfigDetails (2, 2, 48000.0, 512);
    proc->prepareToPlay (48000.0, 512);

    auto& ml = proc->midiLearn;
    auto* decay = proc->state.getParameter ("decay");
    auto* morph = proc->state.getParameter ("morph");
    auto* freeze = proc->state.getParameter ("freeze");

    // --- learn CC 21 on decay
    ml.startLearning (ml.indexOf ("decay"));
    {
        MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, 21, 10), 0);
        runBlock (*proc, m);
    }
    auto map = ml.getMapping (ml.indexOf ("decay"));
    CHECK (map.mapped && map.cc == 21 && map.channel == 1, "decay learned CC21 ch1");
    CHECK (ml.getLearningParam() < 0, "learning cleared after assignment");

    {
        MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, 21, 127), 0);
        runBlock (*proc, m);
    }
    CHECK (std::abs (decay->getValue() - 1.0f) < 1e-4f, "CC21=127 sets decay to 100%");

    {
        MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (2, 21, 0), 0);
        runBlock (*proc, m);
    }
    CHECK (std::abs (decay->getValue() - 1.0f) < 1e-4f, "CC21 on channel 2 ignored");

    // --- learn CC 16 on morph, relative mode, check wrap-around
    ml.startLearning (ml.indexOf ("morph"));
    { MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, 16, 64), 0); runBlock (*proc, m); }
    ml.setMode (ml.indexOf ("morph"), mutaverbs::MidiLearn::Mode::RelativeOffset64);
    morph->setValueNotifyingHost (0.98f);
    { MidiBuffer m; for (int i = 0; i < 8; ++i) m.addEvent (MidiMessage::controllerEvent (1, 16, 65), i); runBlock (*proc, m); }
    CHECK (morph->getValue() < 0.05f, "relative encoder wraps morph past Beads (0.98 -> " + String (morph->getValue(), 3) + ")");
    { MidiBuffer m; for (int i = 0; i < 8; ++i) m.addEvent (MidiMessage::controllerEvent (1, 16, 63), i); runBlock (*proc, m); }
    CHECK (morph->getValue() > 0.95f, "relative encoder wraps backwards (" + String (morph->getValue(), 3) + ")");

    // --- re-learning CC21 on freeze steals it from decay
    ml.startLearning (ml.indexOf ("freeze"));
    { MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, 21, 0), 0); runBlock (*proc, m); }
    CHECK (! ml.getMapping (ml.indexOf ("decay")).mapped, "CC21 removed from decay when re-learned");
    { MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, 21, 100), 0); runBlock (*proc, m); }
    CHECK (freeze->getValue() > 0.5f, "CC21>=64 turns freeze on");
    { MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, 21, 10), 0); runBlock (*proc, m); }

    // --- state round trip
    MemoryBlock state;
    decay->setValueNotifyingHost (0.25f);
    proc->getStateInformation (state);

    auto proc2 = std::make_unique<MutaverbsProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    auto m2 = proc2->midiLearn.getMapping (proc2->midiLearn.indexOf ("morph"));
    CHECK (m2.mapped && m2.cc == 16 && m2.mode == mutaverbs::MidiLearn::Mode::RelativeOffset64, "morph mapping restored with relative mode");
    CHECK (proc2->midiLearn.getMapping (proc2->midiLearn.indexOf ("freeze")).cc == 21, "freeze mapping restored");
    CHECK (std::abs (proc2->state.getParameter ("decay")->getValue() - 0.25f) < 1e-4f, "decay value restored");

    // --- audio sanity: output finite & reverberant
    {
        proc->state.getParameter ("freeze")->setValueNotifyingHost (0.0f);
        AudioBuffer<float> buf (2, 48000); buf.clear(); buf.setSample (0, 0, 1.0f); buf.setSample (1, 0, 1.0f);
        MidiBuffer m;
        for (int i = 0; i < 48000; i += 512)
        {
            AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, i, jmin (512, 48000 - i));
            proc->processBlock (sub, m);
        }
        float tail = buf.getRMSLevel (0, 24000, 24000);
        bool finite = true;
        for (int i = 0; i < 48000; ++i) finite &= std::isfinite (buf.getSample (0, i));
        CHECK (finite && tail > 1e-5f, "processBlock produces a finite reverb tail (rms " + String (tail, 6) + ")");
    }

    // --- render the editor
    proc->state.getParameter ("morph")->setValueNotifyingHost (0.42f);
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc->createEditor());
        snapshot (*ed, outDir + "/mutaverbs_ui.png");

        ml.startLearning (ml.indexOf ("damping"));
        if (auto* e = dynamic_cast<MutaverbsEditor*> (ed.get())) e->repaint();
        snapshot (*ed, outDir + "/mutaverbs_ui_learning.png");
        ml.cancelLearning();
    }

    std::cout << (failures ? "\nFAILURES: " + String (failures) : String ("\nALL HOST TESTS PASSED")) << "\n";
    return failures ? 1 : 0;
}

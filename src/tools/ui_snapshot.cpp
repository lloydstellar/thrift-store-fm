// Renders the plugin editor to a PNG without opening a window, for reviewing
// the UI from the command line: ui-snapshot out.png [voice] [deep|save|random|filteron|keys|update|banktest|filtertest] [scale]

#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <cstdio>

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String out = argc > 1 ? argv[1] : "ui.png";
    PluginProcessor proc;
    if (argc > 2)
    {
        auto* voice = proc.params.getParameter("voice");
        voice->setValueNotifyingHost(voice->convertTo0to1(juce::String(argv[2]).getFloatValue()));
    }
    // run one block so the processor applies parameters and fills its voice mirror
    proc.prepareToPlay(48000.0, 512);
    juce::AudioBuffer<float> buffer(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), 0);
    midi.addEvent(juce::MidiMessage::noteOn(1, 64, (juce::uint8) 100), 0);
    proc.processBlock(buffer, midi);
    proc.flushPendingUpdates(); // the loaded program's switches reach the parameters

    if (argc > 3 && juce::String(argv[3]) == "banktest")
    {
        // exercise the USER bank file: save, rename, move, delete, reload
        proc.saveToUser(5, "my test bass");
        proc.userBank.rename(5, "fm bass 2");
        const int to = proc.userBank.move(5, -1);
        proc.saveToUser(9, "to delete");
        proc.userBank.clear(9);
        UserBank reloaded;
        std::printf("moved to %d, slot 4 = %s, slot 5 = %s, slot 9 = %s, file %s\n", to,
                    reloaded.name(4).toRawUTF8(), reloaded.name(5).toRawUTF8(), reloaded.name(9).toRawUTF8(),
                    UserBank::file().getFullPathName().toRawUTF8());
    }

    if (argc > 3 && juce::String(argv[3]) == "filtertest")
    {
        // every filter type and mode on a held chord: level, peak, finite, CPU
        auto set = [&](const char* id, float v) { auto* p = proc.params.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); };
        for (int type = 0; type < 6; ++type)
            for (int hp = 0; hp < 2; ++hp)
                for (float res : { 0.0f, 0.6f, 1.0f })
                {
                    set("filterType", float(type));
                    set("filterMode", float(hp));
                    set("filterCutoff", hp ? 300.0f : 1500.0f);
                    set("filterResonance", res);
                    proc.prepareToPlay(48000.0, 512);
                    juce::MidiBuffer notes;
                    for (int nn : { 48, 55, 60, 64 })
                        notes.addEvent(juce::MidiMessage::noteOn(1, nn, (juce::uint8) 100), 0);
                    double sum = 0, peak = 0;
                    bool finite = true;
                    long count = 0;
                    const auto t0 = juce::Time::getMillisecondCounterHiRes();
                    for (int b = 0; b < 48000 * 2 / 512; ++b)
                    {
                        juce::MidiBuffer m;
                        if (b == 0) m = notes;
                        buffer.clear();
                        proc.processBlock(buffer, m);
                        if (b < 20) continue;
                        for (int i = 0; i < 512; ++i)
                        {
                            const float s = buffer.getSample(0, i);
                            finite = finite && std::isfinite(s);
                            sum += double(s) * s;
                            peak = std::max(peak, double(std::abs(s)));
                            ++count;
                        }
                    }
                    const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
                    std::printf("type %d %s res %.1f: rms %6.1f dB peak %6.1f dB finite %d  %.0f%% of realtime\n", type, hp ? "HPF" : "LPF", res,
                                juce::Decibels::gainToDecibels(std::sqrt(sum / double(count))), juce::Decibels::gainToDecibels(peak), finite, ms / 20.0);
                    juce::MidiBuffer off;
                    off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
                    proc.processBlock(buffer, off);
                }
        return 0;
    }

    if (argc > 3 && juce::String(argv[3]) == "filteron")
    {
        // the filter module switched on, for screenshots
        auto set = [&](const char* id, float v) { auto* p = proc.params.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); };
        set("filterType", 2.0f);
        set("filterCutoff", 820.0f);
        set("filterResonance", 0.62f);
    }

    if (argc > 3 && juce::String(argv[3]) == "random")
    {
        // press RANDOM and let one audio block take the edits
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buffer(2, 512);
        juce::MidiBuffer midi;
        const auto before = proc.currentVoice();
        proc.randomize();
        proc.processBlock(buffer, midi);
        const auto after = proc.currentVoice();
        int changed = 0;
        for (size_t i = 0; i < sizeof(after.b); ++i)
            changed += before.b[i] != after.b[i];
        std::printf("random: %d bytes changed\n", changed);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
    if (argc > 3 && (juce::String(argv[3]) == "deep" || juce::String(argv[3]) == "random"))
    {
        // click the DEEP EDIT tab of the synth section
        auto* content = editor->getChildComponent(0);
        auto* synth = content->getChildComponent(2);
        synth->mouseDown(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), { 280, 14 }, {}, 1.0f, 0, 0, 0, 0, synth, synth,
                                          juce::Time::getCurrentTime(), { 280, 14 }, juce::Time::getCurrentTime(), 1, false));
    }
    if (argc > 3 && juce::String(argv[3]) == "save")
    {
        // click SAVE in the voice chart, which opens the save dialog
        auto* content = editor->getChildComponent(0);
        auto* chart = content->getChildComponent(1);
        chart->mouseDown(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), { 546, 14 }, {}, 1.0f, 0, 0, 0, 0, chart, chart,
                                          juce::Time::getCurrentTime(), { 546, 14 }, juce::Time::getCurrentTime(), 1, false));
    }
    if (argc > 3 && juce::String(argv[3]) == "keys")
    {
        // hold C3, D#3 and E3 on the on-screen keyboard
        for (int note : { 60, 63, 64 })
            proc.keyboardState.noteOn(1, note, 0.8f);
        static_cast<PluginEditor*>(editor.get())->refreshNow();
    }
    if (argc > 3 && juce::String(argv[3]) == "update")
        static_cast<PluginEditor*>(editor.get())->showUpdate("1.0.2");
    const float scale = argc > 4 ? juce::String(argv[4]).getFloatValue() : 1.0f;
    editor->setSize(juce::roundToInt(PluginEditor::kWidth * scale), juce::roundToInt(PluginEditor::kHeight * scale));
    auto img = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
    juce::FileOutputStream os { juce::File::getCurrentWorkingDirectory().getChildFile(out) };
    os.setPosition(0);
    os.truncate();
    juce::PNGImageFormat().writeImageToStream(img, os);
    return 0;
}

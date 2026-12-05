// Renders the plugin editor to a PNG without opening a window, for reviewing
// the UI from the command line: ui-snapshot out.png [voice] [deep|save|random|banktest] [scale]

#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_gui_extra/juce_gui_extra.h>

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
    const float scale = argc > 4 ? juce::String(argv[4]).getFloatValue() : 1.0f;
    editor->setSize(juce::roundToInt(PluginEditor::kWidth * scale), juce::roundToInt(PluginEditor::kHeight * scale));
    auto img = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
    juce::FileOutputStream os { juce::File::getCurrentWorkingDirectory().getChildFile(out) };
    os.setPosition(0);
    os.truncate();
    juce::PNGImageFormat().writeImageToStream(img, os);
    return 0;
}

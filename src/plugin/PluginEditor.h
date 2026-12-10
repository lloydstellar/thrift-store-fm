#pragma once

#include "PluginProcessor.h"

// The Thrift Store FM window: design B from docs/ui-studies ("Het paneel").
// Everything is laid out on a fixed 960 x 763 canvas, which the editor scales
// to the window size with a fixed aspect ratio.
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kWidth = 960;
    static constexpr int kHeight = 827;

    explicit PluginEditor(PluginProcessor&);
    ~PluginEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // what the timer does (follow the processor, the keyboard state), now:
    // for the snapshot tool, which has no running message loop
    void refreshNow() { timerCallback(); }

    // the update notice as if lloydstellar.nl had this version, for the snapshot tool
    void showUpdate(const juce::String& version);

private:
    void timerCallback() override;

    struct Content;
    std::unique_ptr<Content> content_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};

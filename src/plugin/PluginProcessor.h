#pragma once

#include "Engine.h"
#include "RomData.h"
#include "UserBank.h"
#include "VintageFilter.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>

// Plugin wrapper around pss::Engine.
//
// Programs: 0-99 FACTORY (the instrument's own voices), 100-199 TECHNO/ELECTRO,
// 200-299 USER. The voice works like on the keyboard: selecting a voice copies the preset
// into an edit buffer, and the DIGITAL SYNTHESIZER parameters edit that buffer.
// The processor only reacts to parameter *changes*, so pushing a new voice's
// values back into the panel parameters (on the message thread) does not
// re-apply anything.
class PluginProcessor final : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    PluginProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    static constexpr int kBankSize = 100;
    enum Bank { kFactoryBank, kTechnoBank, kUserBank, kNumBanks };
    static constexpr int kMakeupDb = 13; // brings the chip's level up to that of other instruments; chords stay below 0 dBFS

    int getNumPrograms() override { return kBankSize * kNumBanks; }
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    UserBank userBank;
    juce::AudioProcessorValueTreeState params;

    // Programs across the three banks
    bool programExists(int program) const;
    pss::VoiceRecord programVoice(int program) const;
    juce::String programName(int program) const;
    int programSwitches(int program) const; // bit 0 REVERB, bit 1 PORTAMENTO, bits 2-3 SUB; set when the program loads
    int currentProgramIndex() const;

    // Message thread: store the voice as it is now (with the VIBRATO and
    // SUSTAIN switches as its defaults) in a USER slot and select it.
    void saveToUser(int slot, const juce::String& name);
    void selectProgram(int program);
    void reloadCurrentProgram() { reloadVoice_ = true; }
    // Push queued parameter changes now instead of on the message loop (tools, tests).
    void flushPendingUpdates() { handleUpdateNowIfNeeded(); }

    // Message thread: replace the voice being edited, panel parameters included.
    void applyVoice(const pss::VoiceRecord& v);
    // DEEP EDIT's RANDOM: every byte from a random FACTORY or TECHNO/ELECTRO
    // voice, with the carrier kept audible.
    void randomize();
    // The playing USER voice moved to another slot: point the program there
    // without reloading the voice, so unsaved edits stay.
    void followMovedProgram(int program);

    // Notes played on the editor's keyboard, and notes from the host shown on it.
    juce::MidiKeyboardState keyboardState;

    // Message thread: change one byte of the voice record (the deep edit page)
    // and read the record as the audio thread last applied it.
    void pushVoiceEdit(int index, uint8_t value);
    pss::VoiceRecord currentVoice() const;

private:
    enum PanelParam
    {
        kAttack1, kAttack2, kDecay1, kDecay2, kFreq1, kFreq2, kFeedback, kModLevel, kTotalLevel,
        kNumPanel
    };

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void syncParameters();
    void loadVoice(int index);
    void handleAsyncUpdate() override;
    static int panelValue(const pss::VoiceRecord& v, int p);
    static void setPanelValue(pss::VoiceRecord& v, int p, int value);

    pss::Engine engine_;
    pss::VoiceRecord edit_ {};

    std::array<juce::RangedAudioParameter*, kNumPanel> panelParams_ {};
    juce::RangedAudioParameter* voiceParam_ = nullptr;
    juce::RangedAudioParameter* vibratoParam_ = nullptr;
    juce::RangedAudioParameter* reverbParam_ = nullptr;
    juce::RangedAudioParameter* portamentoParam_ = nullptr;
    juce::RangedAudioParameter* subParam_ = nullptr;
    juce::RangedAudioParameter* sustainParam_ = nullptr;

    // last parameter values the processor has acted on
    int lastVoice_ = -1;
    std::atomic<bool> reloadVoice_ { false }; // set by the editor after saving over the playing slot
    std::atomic<int> followProgram_ { -1 };
    std::array<int, kNumPanel> lastPanel_ {};
    int lastVibrato_ = -1, lastSustain_ = -1, lastReverb_ = -1, lastPortamento_ = -1, lastBend_ = -1, lastTuning_ = 999, lastAnalog_ = -1, lastSub_ = -1;

    // values to push into the parameters on the message thread
    std::atomic<int> pendingVoice_ { -1 };
    std::array<std::atomic<int>, kNumPanel> pendingPanel_ {};
    std::atomic<int> pendingVibrato_ { -1 }, pendingSustain_ { -1 };
    std::atomic<int> pendingReverb_ { -1 }, pendingPortamento_ { -1 }, pendingSub_ { -1 };

    // state restored by setStateInformation, applied on the audio thread
    juce::SpinLock stateLock_;
    bool stateRestored_ = false;
    pss::VoiceRecord restoredEdit_ {};

    juce::SmoothedValue<float> gain_;
    VintageFilter filter_; // after the synth, not part of any voice

    // voice record edits from the editor, applied on the audio thread
    juce::AbstractFifo editFifo_ { 128 };
    std::array<std::pair<uint8_t, uint8_t>, 128> editQueue_ {};
    std::array<std::atomic<uint8_t>, 32> editMirror_ {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};

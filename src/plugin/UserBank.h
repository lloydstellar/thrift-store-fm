#pragma once

#include "RomData.h"

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>

// The USER bank: 100 slots, each INIT until the player saves a voice there.
// Stored as JSON in the user's application data folder, so every instance
// and every project sees the same bank. Changes happen on the message
// thread; voice() may be called from the audio thread.
class UserBank
{
public:
    static constexpr int kSlots = 100;
    static inline const juce::String kInitName { "INIT" };

    UserBank();

    juce::String name(int slot) const;
    pss::VoiceRecord voice(int slot) const;
    int switches(int slot) const; // bit 0 REVERB, bit 1 PORTAMENTO, bits 2-3 SUB
    bool isInit(int slot) const;
    int firstInit() const;

    // Each change reloads the file first, so two plugin instances do not
    // overwrite each other's work, and saves it afterwards.
    void store(int slot, const juce::String& name, const pss::VoiceRecord& v, int switches);
    void rename(int slot, const juce::String& name);
    void clear(int slot);
    int move(int slot, int delta); // returns the slot the voice moved to

    void reload();
    int version() const { return version_.load(); }

    static juce::File file();
    static juce::String cleanName(const juce::String& name);

private:
    void save();

    mutable juce::SpinLock lock_;
    std::array<juce::String, kSlots> names_;
    std::array<pss::VoiceRecord, kSlots> voices_ {};
    std::array<int, kSlots> switches_ {};
    std::atomic<int> version_ { 0 };
};

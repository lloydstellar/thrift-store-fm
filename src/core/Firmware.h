#pragma once

#include "OpuChip.h"
#include "RomData.h"

#include <array>
#include <cstdint>

namespace pss
{
// The part of the PSS-480 firmware that turns notes into OPU register writes,
// rewritten from the disassembly (research/04-firmware). Behaviour follows
// MIDI mode 99 (sound source): 12 voices, oldest note is stolen, notes 24-108.
class Firmware
{
public:
    static constexpr double kTickHz = 100.0; // firmware timer, assumed 10 ms
    static constexpr int kLowestNote = 24;
    static constexpr int kHighestNote = 108;

    explicit Firmware(OpuChip& chip);

    void reset();

    // The edit buffer. Like the hardware, a change is sent to all channels.
    void setVoice(const VoiceRecord& v);
    const VoiceRecord& voice() const { return voice_; }

    void noteOn(int note, int velocity);
    void noteOff(int note);
    void allNotesOff();

    void setVibrato(bool on);          // panel VIBRATO / CC1
    void setSustain(bool on);          // panel SUSTAIN
    void setSustainController(bool on); // CC64, same effect as the panel switch
    void setReverb(bool on);
    void setPitchBend(int value14);    // 0..16383, centre 8192
    void setBendRange(int semitones);
    void setTuning(int steps);         // -16..16 steps of 1/32 semitone

    // Call kTickHz times per second (vibrato delay).
    void tick();
    // Call after each generated chip sample (deferred key-ons).
    void afterSample();

    // Firmware routines, exposed for tests.
    static int keyScale(int note, uint8_t lks);
    static void pitchToBlockFnum(int pitch, int& block, int& fnum); // pitch = note * 32 + fine

private:
    struct Channel
    {
        int note = -1;
        int velocity = 127;
        bool keyed = false;      // key held (or sounding in our allocation sense)
        bool keyBits = false;    // key-on bits currently written to the chip
        bool pendingKeyOn = false;
        uint32_t age = 0;
        int vibratoDelay = 0;    // ticks until PMS/AMS are written
    };

    void writeOp(uint8_t base, int ch, int car, uint8_t data);
    void writeCh(uint8_t base, int ch, uint8_t data);
    void writeKeys(int ch);
    void writeStatic(int ch);
    void writeLevels(int ch);
    void writePitch(int ch);
    void writeLfo(int ch, bool delayDone);
    void writeRelease(int ch, bool sustained);
    int allocate();
    bool sustainActive() const { return sustainPanel_ || sustainCc_; }

    OpuChip& chip_;
    VoiceRecord voice_ {};
    std::array<Channel, OpuChip::kChannels> ch_ {};
    uint32_t ageCounter_ = 0;
    bool vibrato_ = false;
    bool sustainPanel_ = false;
    bool sustainCc_ = false;
    bool reverb_ = false;
    int bendSteps_ = 0;
    int bend7_ = 0;
    int bendRange_ = 2;
    int tuning_ = 0;
};
} // namespace pss

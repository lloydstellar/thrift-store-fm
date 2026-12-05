#pragma once

#include "OpuChip.h"
#include "RomData.h"

#include <array>
#include <cstdint>

namespace pss
{
// The part of the PSS-480 firmware that turns notes into OPU register writes.
// Rebuilt from the disassembly and checked against the original firmware
// running in an emulator (research/04-firmware/tools/fwemu.py). Behaviour
// follows MIDI mode 99 (sound source): 12 voices, notes 24-108, velocity.
class Firmware
{
public:
    // The firmware's timers count FM samples. Timer 3 (745 samples, about
    // 13 ms) runs the vibrato delay; portamento updates about every 7.8 ms.
    static constexpr int kVibratoTickSamples = 745;
    static constexpr int kGlideTickSamples = 449;
    static constexpr int kGlideStep = 12; // fine steps (1/32 semitone) per update at speed 3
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
    void setPortamento(bool on);
    void setPitchBend(int value14);    // 0..16383, centre 8192; only the MSB counts
    void setBendRange(int semitones);  // 12 on the hardware
    void setTuning(int steps);         // -16..16 steps of 1/32 semitone

    // Call once after every generated chip sample.
    void clockSample();

    // Firmware routines, exposed for tests.
    static int keyScale(int note, uint8_t lks);
    static void pitchToBlockFnum(int pitch, int& block, int& fnum); // pitch = note * 32 + fine

private:
    struct Channel
    {
        int note = -1;
        int velocity = 127;
        int pitch = 0;           // current pitch in fine steps (gliding with portamento)
        int target = 0;          // note * 32
        bool keyed = false;      // key held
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
    void writeRelease(int ch, bool sustained, int firstOp = 0);
    void vibratoTick();
    void glideTick();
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
    bool portamento_ = false;
    int lastTarget_ = -1;
    int bendSteps_ = 0;
    int bend7_ = 0;
    int bendRange_ = 12;
    int tuning_ = 0;
    int vibratoCounter_ = 0;
    int glideCounter_ = 0;
};
} // namespace pss

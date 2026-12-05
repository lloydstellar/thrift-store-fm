#pragma once

#include <cstdint>
#include <functional>
#include <memory>

namespace pss
{
// Model of the FM section of the Yamaha YM3420 "OPU" in the PSS-480.
//
// There is no datasheet or die shot of this chip. The register layout follows
// what the PSS-480 firmware writes (research/04-firmware), the sound engine is
// ymfm's FM core with an OPQ/OPZ-style register class. Everything that is a
// guess is listed in docs/opu-model.md.
class OpuChip
{
public:
    static constexpr double kClockHz = 5500000.0; // crystal CR1
    static constexpr int kChannels = 12;

    OpuChip();
    ~OpuChip();

    void reset();

    // Register write as the firmware does it ($0200 + reg).
    void write(uint8_t reg, uint8_t data);

    // Native output rate: clock / 96 (24 operators x 4 clocks).
    double sampleRate() const;

    // Generate n mono samples of the summed FM output, saturated to 16 bits.
    void generate(int32_t* out, int n);

    // What a channel plays right now, for the SUB oscillator: the note's
    // frequency (F-number and block, so portamento and pitch bend are in it,
    // the LFO is not) and the carrier's envelope as a gain (0..1).
    struct VoiceState
    {
        double hz;
        float envelope;
    };
    VoiceState voiceState(int channel) const;

    // The LFO rate register's scale is unknown, so the rate is set directly.
    void setLfoRateHz(double hz);

    // Optional hook that sees every register write (for tests and tools).
    std::function<void(uint8_t reg, uint8_t data)> onWrite;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace pss

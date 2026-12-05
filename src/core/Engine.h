#pragma once

#include "AnalogStage.h"
#include "Firmware.h"
#include "OpuChip.h"
#include "Resampler.h"

#include <cstdint>

namespace pss
{
// The whole instrument: firmware layer, OPU at its native rate, analog stage
// and resampling to the host rate. Mono out (the PSS-480 FM path is mono).
class Engine
{
public:
    Engine();

    void prepare(double hostRate);
    void reset();

    // Channel voice messages; channel is ignored (one patch per instance).
    void handleMidi(uint8_t status, uint8_t data1, uint8_t data2);

    void render(float* out, int numSamples);

    Firmware& firmware() { return firmware_; }
    OpuChip& chip() { return chip_; }
    double chipRate() const { return chip_.sampleRate(); }
    int latencySamples() const;

    void setAnalogStage(bool on) { analog_.setEnabled(on); }

private:
    float nextChipSample();

    OpuChip chip_;
    Firmware firmware_ { chip_ };
    AnalogStage analog_;
    Resampler resampler_;
    double hostRate_ = 48000.0;
    int tickPeriod_ = 573;
    int tickCounter_ = 0;
};
} // namespace pss

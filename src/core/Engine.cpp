#include "Engine.h"

#include <cmath>

namespace pss
{
Engine::Engine()
{
    prepare(48000.0);
}

void Engine::prepare(double hostRate)
{
    hostRate_ = hostRate;
    tickPeriod_ = int(std::lround(chip_.sampleRate() / Firmware::kTickHz));
    analog_.prepare(chip_.sampleRate());
    resampler_.setup(chip_.sampleRate(), hostRate_);
    tickCounter_ = 0;
}

void Engine::reset()
{
    firmware_.allNotesOff();
    analog_.reset();
    resampler_.reset();
}

int Engine::latencySamples() const
{
    return int(std::lround(Resampler::kHalfTaps * hostRate_ / chip_.sampleRate()));
}

void Engine::handleMidi(uint8_t status, uint8_t data1, uint8_t data2)
{
    switch (status & 0xF0)
    {
        case 0x80:
            firmware_.noteOff(data1);
            break;
        case 0x90:
            if (data2 == 0)
                firmware_.noteOff(data1);
            else
                firmware_.noteOn(data1, data2);
            break;
        case 0xB0:
            if (data1 == 1)
                firmware_.setVibrato(data2 >= 64);
            else if (data1 == 64)
                firmware_.setSustainController(data2 >= 64);
            else if (data1 == 120 || data1 == 123)
                firmware_.allNotesOff();
            break;
        case 0xE0:
            firmware_.setPitchBend(data1 | (data2 << 7));
            break;
        default:
            break;
    }
}

float Engine::nextChipSample()
{
    if (++tickCounter_ >= tickPeriod_)
    {
        tickCounter_ = 0;
        firmware_.tick();
    }
    int32_t raw = 0;
    chip_.generate(&raw, 1);
    firmware_.afterSample();
    return analog_.process(float(raw) / 32768.0f);
}

void Engine::render(float* out, int numSamples)
{
    for (int i = 0; i < numSamples; ++i)
    {
        for (int n = resampler_.inputNeeded(); n > 0; --n)
            resampler_.push(nextChipSample());
        out[i] = resampler_.pull();
    }
}
} // namespace pss

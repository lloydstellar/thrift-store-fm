#include "AnalogStage.h"

#include <cmath>

namespace pss
{
namespace
{
constexpr double kPi = 3.14159265358979323846;

double rcCorner(double r, double c)
{
    return 1.0 / (2.0 * kPi * r * c);
}
} // namespace

void AnalogStage::OnePole::setLowpass(double fc, double fs)
{
    const double k = std::tan(kPi * fc / fs);
    const double norm = 1.0 / (1.0 + k);
    b0 = float(k * norm);
    b1 = b0;
    a1 = float((k - 1.0) * norm);
}

void AnalogStage::OnePole::setHighpass(double fc, double fs)
{
    const double k = std::tan(kPi * fc / fs);
    const double norm = 1.0 / (1.0 + k);
    b0 = float(norm);
    b1 = -b0;
    a1 = float((k - 1.0) * norm);
}

void AnalogStage::prepare(double fs)
{
    rcFilter_.setLowpass(rcCorner(2.2e3, 10e-9), fs);      // 7.23 kHz
    couplingIn_.setHighpass(rcCorner(47e3, 1e-6), fs);     // 3.4 Hz
    mixerPole_.setLowpass(rcCorner(47e3, 220e-12), fs);    // 15.4 kHz
    couplingVol_.setHighpass(rcCorner(10e3, 1e-6), fs);    // ~16 Hz
    reset();
}

void AnalogStage::reset()
{
    rcFilter_.reset();
    couplingIn_.reset();
    mixerPole_.reset();
    couplingVol_.reset();
}

float AnalogStage::process(float x)
{
    if (!enabled_)
        return x;
    float y = rcFilter_.process(x);
    y = couplingIn_.process(y);
    y = mixerPole_.process(y);
    y = couplingVol_.process(y);
    return -y; // inverting mixer
}
} // namespace pss

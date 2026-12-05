#include "Resampler.h"

#include <algorithm>
#include <cmath>

namespace pss
{
namespace
{
constexpr double kPi = 3.14159265358979323846;

double besselI0(double x)
{
    double sum = 1.0, term = 1.0;
    for (int k = 1; k < 50; ++k)
    {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum += term;
        if (term < 1e-12 * sum)
            break;
    }
    return sum;
}
} // namespace

void Resampler::setup(double inRate, double outRate)
{
    ratio_ = inRate / outRate;

    // cutoff relative to the input Nyquist frequency; when going down, stay
    // below the output Nyquist frequency
    const double fc = std::min(1.0, 1.0 / ratio_) * 0.92;
    const double beta = 9.0;
    const double i0beta = besselI0(beta);

    table_.assign(size_t(kHalfTaps * kTableRes + 2), 0.0f);
    for (size_t i = 0; i < table_.size(); ++i)
    {
        const double t = double(i) / kTableRes;
        if (t >= kHalfTaps)
            continue;
        const double x = fc * t;
        const double sinc = (x == 0.0) ? 1.0 : std::sin(kPi * x) / (kPi * x);
        const double w = t / kHalfTaps;
        const double window = besselI0(beta * std::sqrt(1.0 - w * w)) / i0beta;
        table_[i] = float(fc * sinc * window);
    }
    reset();
}

void Resampler::reset()
{
    std::fill(std::begin(ring_), std::end(ring_), 0.0f);
    written_ = 0;
    posInt_ = 0;
    posFrac_ = 0.0;
}

int Resampler::inputNeeded() const
{
    const int64_t need = posInt_ + kHalfTaps + 1 - written_;
    return need > 0 ? int(need) : 0;
}

void Resampler::push(float x)
{
    ring_[written_ & (kRingSize - 1)] = x;
    ++written_;
}

float Resampler::kernel(double t) const
{
    t = std::abs(t) * kTableRes;
    const auto i = size_t(t);
    if (i + 1 >= table_.size())
        return 0.0f;
    const float frac = float(t - double(i));
    return table_[i] + frac * (table_[i + 1] - table_[i]);
}

float Resampler::pull()
{
    float sum = 0.0f;
    for (int k = -kHalfTaps + 1; k <= kHalfTaps; ++k)
    {
        const int64_t n = posInt_ + k;
        if (n < 0)
            continue;
        sum += ring_[n & (kRingSize - 1)] * kernel(posFrac_ - k);
    }
    posFrac_ += ratio_;
    const double whole = std::floor(posFrac_);
    posInt_ += int64_t(whole);
    posFrac_ -= whole;
    return sum;
}
} // namespace pss

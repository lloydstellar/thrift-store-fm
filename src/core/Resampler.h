#pragma once

#include <cstdint>
#include <vector>

namespace pss
{
// Streaming windowed-sinc resampler with a pull interface: ask how many input
// samples it needs, push them, then pull one output sample. The latency is a
// constant kHalfTaps input samples.
class Resampler
{
public:
    static constexpr int kHalfTaps = 48;

    void setup(double inRate, double outRate);
    void reset();

    int inputNeeded() const;
    void push(float x);
    float pull();

private:
    static constexpr int kTableRes = 256;
    static constexpr int kRingSize = 256; // power of two, > 2 * kHalfTaps

    float kernel(double t) const;

    double ratio_ = 1.0;
    std::vector<float> table_;
    float ring_[kRingSize] = {};
    int64_t written_ = 0;
    int64_t posInt_ = 0;
    double posFrac_ = 0.0;
};
} // namespace pss

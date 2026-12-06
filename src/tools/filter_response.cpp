// Measures the vintage filter module with sines.
//   pss480-filter-response [cutoff Hz] [resonance 0..1] [sine amplitude] > response.txt
//     the frequency response of every type and mode, for the manual's figure:
//     one line per type, mode and frequency, "type mode hz gain_dB"
//   pss480-filter-response table [sine amplitude] [host rate] [check]
//     the passband loss per resonance step without makeup, as the kLossLp and
//     kLossHp tables in VintageFilter.cpp: lowpass at 4 kHz with 250 Hz,
//     highpass at 250 Hz with 4 kHz. With "check", the makeup is on and what
//     is left should be close to 0 (the Moog takes its makeup before the
//     ladder, so its table needs a pass or two: add what is left)

#include "VintageFilter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{
double rate_ = 48000.0; // host rate; the module runs at 4x inside
constexpr int kBlock = 512;

struct Result
{
    double gainDb;  // the fundamental only, so distortion does not count
    double otherDb; // everything else (distortion, self-oscillation), relative to the input
};

Result measure(int type, bool highpass, float cutoff, float res, double hz, double amp, bool makeup = true)
{
    VintageFilter filter;
    filter.setParameters(type, highpass, cutoff, res);
    filter.setPassbandMakeup(makeup);
    filter.prepare(rate_, kBlock);

    // settle for 0.3 s, then measure a whole number of periods
    const int settle = int(0.3 * rate_);
    const int periods = std::max(4, int(std::ceil(0.1 * hz)));
    const int count = int(std::lround(periods * rate_ / hz));
    std::vector<float> x(size_t((settle + count) / kBlock + 1) * size_t(kBlock));
    for (size_t i = 0; i < x.size(); ++i)
        x[i] = float(amp * std::sin(2.0 * M_PI * hz * double(i) / rate_));
    for (size_t i = 0; i < x.size(); i += size_t(kBlock))
        filter.process(x.data() + i, kBlock);

    double re = 0.0, im = 0.0, power = 0.0;
    for (int i = settle; i < settle + count; ++i)
    {
        const double a = 2.0 * M_PI * hz * double(i) / rate_;
        re += x[size_t(i)] * std::cos(a);
        im += x[size_t(i)] * std::sin(a);
        power += double(x[size_t(i)]) * x[size_t(i)];
    }
    const double fund = 2.0 * std::hypot(re, im) / double(count);
    const double other = std::sqrt(std::max(0.0, power / double(count) - fund * fund / 2.0)) * std::sqrt(2.0);
    return { 20.0 * std::log10(std::max(fund / amp, 1e-6)), 20.0 * std::log10(std::max(other / amp, 1e-6)) };
}
} // namespace

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "table") == 0)
    {
        const double amp = argc > 2 ? std::atof(argv[2]) : 0.2;
        if (argc > 3)
            rate_ = std::atof(argv[3]);
        const bool check = argc > 4 && std::strcmp(argv[4], "check") == 0;
        const char* names[] = { "", "Moog", "TB-303", "SH-101", "Wasp", "MS-20" };
        for (int hp = 0; hp < 2; ++hp)
        {
            std::printf("%s, sine amplitude %.2f (loss, then other partials in brackets)\n", hp ? "highpass" : "lowpass", amp);
            for (int type = VintageFilter::kMoog; type < VintageFilter::kNumTypes; ++type)
            {
                std::printf("%-7s", names[type]);
                for (int step = 0; step <= 10; ++step)
                {
                    const auto r = measure(type, hp != 0, hp ? 250.0f : 4000.0f, float(step) / 10.0f, hp ? 4000.0 : 250.0, amp, check);
                    std::printf(" %6.1f [%4.0f]", r.gainDb, r.otherDb);
                }
                std::printf("\n");
            }
        }
        return 0;
    }

    const float cutoff = argc > 1 ? float(std::atof(argv[1])) : 1000.0f;
    const float res = argc > 2 ? float(std::atof(argv[2])) : 0.5f;
    // 0.2 is about one held note at the module input (after the 13 dB makeup)
    const double amp = argc > 3 ? std::atof(argv[3]) : 0.2;
    for (int type = VintageFilter::kMoog; type < VintageFilter::kNumTypes; ++type)
        for (int hp = 0; hp < 2; ++hp)
            for (int k = 0; k <= 60; ++k)
            {
                const double hz = 20.0 * std::pow(1000.0, k / 60.0);
                std::printf("%d %s %.1f %.2f\n", type, hp ? "hp" : "lp", hz, measure(type, hp != 0, cutoff, res, hz, amp).gainDb);
            }
    return 0;
}

// Measures the frequency response of the vintage filter module with sines, for
// the manual's filter figure:
//   pss480-filter-response [cutoff Hz] [resonance 0..1] [sine amplitude] > response.txt
// Prints one line per type, mode and frequency: "type mode hz gain_dB".

#include "VintageFilter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char** argv)
{
    const float cutoff = argc > 1 ? float(std::atof(argv[1])) : 1000.0f;
    const float res = argc > 2 ? float(std::atof(argv[2])) : 0.5f;
    const double rate = 48000.0;
    const int block = 512;
    // 0.2 is about one held note at the module input (after the 13 dB makeup)
    const double amp = argc > 3 ? std::atof(argv[3]) : 0.2;

    for (int type = VintageFilter::kMoog; type < VintageFilter::kNumTypes; ++type)
        for (int hp = 0; hp < 2; ++hp)
            for (int k = 0; k <= 60; ++k)
            {
                const double hz = 20.0 * std::pow(1000.0, k / 60.0);
                VintageFilter filter;
                filter.setParameters(type, hp != 0, cutoff, res);
                filter.prepare(rate, block);

                // settle for 0.3 s, then measure a whole number of periods
                const int settle = int(0.3 * rate);
                const int periods = std::max(4, int(std::ceil(0.1 * hz)));
                const int measure = int(std::lround(periods * rate / hz));
                std::vector<float> x(size_t((settle + measure) / block + 1) * size_t(block));
                for (size_t i = 0; i < x.size(); ++i)
                    x[i] = float(amp * std::sin(2.0 * M_PI * hz * double(i) / rate));
                for (size_t i = 0; i < x.size(); i += size_t(block))
                    filter.process(x.data() + i, block);

                // amplitude of the fundamental only, so distortion does not count
                double re = 0.0, im = 0.0;
                for (int i = settle; i < settle + measure; ++i)
                {
                    const double a = 2.0 * M_PI * hz * double(i) / rate;
                    re += x[size_t(i)] * std::cos(a);
                    im += x[size_t(i)] * std::sin(a);
                }
                const double gain = 2.0 * std::hypot(re, im) / double(measure) / amp;
                std::printf("%d %s %.1f %.2f\n", type, hp ? "hp" : "lp", hz, 20.0 * std::log10(std::max(gain, 1e-6)));
            }
    return 0;
}

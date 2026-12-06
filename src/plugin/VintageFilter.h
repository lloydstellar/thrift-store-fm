#pragma once

#include <juce_dsp/juce_dsp.h>

#include <memory>

namespace dfl
{
class DiodeLadderFilter;
class MS20Filter;
class WaspFilter;
}
namespace sh101
{
class Vcf;
}
template <class> class HyperionMoogT;
struct HyperionTanhSat;

// The vintage filter module: a separate unit after the synth, like a filter
// pedal in a rack. Not part of the PSS-480 and not stored in voices.
//
// Five circuit models from open-source projects (see third_party/):
//   Moog    transistor ladder, HyperionMoog (MoogLadders, Unlicense)
//   TB-303  diode ladder, jc303 DiodeLadderFilter (AGPL-3.0-or-later)
//   SH-101  IR3109 with the 101's resonance circuit, Mz101 (AGPL-3.0)
//   Wasp    EDP Wasp CMOS-inverter state variable filter, jc303 (AGPL-3.0-or-later)
//   MS-20   Korg35, jc303 MS20Filter (AGPL-3.0-or-later)
// They run oversampled at about 176-192 kHz. OFF passes the signal through a
// delay of the same length, so the plug-in's latency never changes.
class VintageFilter
{
public:
    enum Type { kOff, kMoog, kTb303, kSh101, kWasp, kMs20, kNumTypes };

    VintageFilter();
    ~VintageFilter();

    void prepare(double hostRate, int maxBlock);
    int latencySamples() const;

    // cutoff in Hz, resonance 0..1 (self-oscillation near the top), highpass or lowpass
    void setParameters(int type, bool highpass, float cutoffHz, float resonance);

    void process(float* samples, int n);

    // for measuring the loss tables (pss480-filter-response table)
    void setPassbandMakeup(bool on) { makeupOn_ = on; }

private:
    float tick(float x, float cutoff, float res);
    void resetModels();

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling_;
    std::unique_ptr<HyperionMoogT<HyperionTanhSat>> moog_;
    std::unique_ptr<dfl::DiodeLadderFilter> tb303_;
    std::unique_ptr<sh101::Vcf> sh101_;
    std::unique_ptr<dfl::WaspFilter> wasp_;
    std::unique_ptr<dfl::MS20Filter> ms20_;

    double internalRate_ = 176400.0;
    int type_ = kOff, activeType_ = kOff;
    bool highpass_ = false, activeHighpass_ = false;
    float targetCutoff_ = 2000.0f, targetRes_ = 0.0f;
    float logCutoff_ = 0.0f, res_ = 0.0f, smooth_ = 0.0f;
    int controlCounter_ = 0;
    bool makeupOn_ = true;
    float dcIn_ = 0.0f, dcOut_ = 0.0f, dcCoef_ = 0.9997f;

    // OFF: a plain delay as long as the oversampler's latency
    std::vector<float> delay_;
    size_t delayPos_ = 0;
};

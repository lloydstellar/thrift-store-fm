#include "VintageFilter.h"

#include "HyperionModel.h"
#include "Vcf.h"
#include "dfl_DiodeLadderFilter.h"
#include "dfl_MS20Filter.h"
#include "dfl_ResonanceMap.h"
#include "dfl_WaspFilter.h"

#include <cmath>

namespace
{
// Passband loss of each model per resonance step (0, 0.1 .. 1.0), without
// makeup, measured by "pss480-filter-response table" with a 0.2 sine (about
// one held note at the module input) far inside the passband: lowpass at
// 4 kHz with 250 Hz, highpass at 250 Hz with 4 kHz. The filter adds it back,
// so resonance adds a peak instead of taking away level. Where a model
// self-oscillates at 1.0 the 0.9 value is used. The Moog takes its makeup
// before the ladder (see process), so its values were refined with
// "table 0.2 48000 check". At full level (a 1.0 sine) the Moog comes out
// about 3.5 dB quieter in both modes, the others within 1 dB.
constexpr float kLossLp[VintageFilter::kNumTypes][11] = {
    {},
    { -0.3f, -0.2f, -0.1f, -0.1f, -0.1f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f },        // Moog
    { -1.6f, -4.6f, -7.1f, -9.2f, -11.2f, -13.0f, -14.7f, -16.4f, -18.3f, -20.7f, -24.7f }, // TB-303
    { -0.1f, -1.4f, -2.2f, -2.8f, -3.2f, -3.6f, -3.8f, -4.0f, -4.2f, -4.3f, -4.3f },        // SH-101
    { -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f },        // Wasp
    { -0.1f, -0.1f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f },        // MS-20
};
constexpr float kLossHp[VintageFilter::kNumTypes][11] = {
    {},
    { -0.3f, 2.6f, 4.8f, 6.5f, 7.9f, 9.1f, 10.2f, 11.1f, 11.9f, 12.7f, 13.4f },
    { 0.4f, 0.4f, 0.5f, 0.5f, 0.6f, 0.6f, 0.6f, 0.7f, 0.7f, 0.8f, 1.3f },
    { -0.1f, -0.1f, -0.1f, -0.1f, -0.1f, -0.1f, -0.1f, -0.1f, -0.1f, -0.1f, -0.1f },
    { 5.4f, 5.4f, 5.4f, 5.5f, 5.5f, 5.5f, 5.5f, 5.5f, 5.5f, 5.5f, 5.5f },
    { -1.1f, -1.1f, -1.1f, -1.1f, -1.1f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f },
};

float makeup(int type, bool highpass, float res, bool on)
{
    if (!on)
        return 1.0f;
    const auto& t = highpass ? kLossHp[type] : kLossLp[type];
    const float x = juce::jlimit(0.0f, 1.0f, res) * 10.0f;
    const int i = juce::jmin(9, int(x));
    const float db = t[i] + (t[i + 1] - t[i]) * (x - float(i));
    return juce::Decibels::decibelsToGain(-db);
}

// SH-101: Mz101 runs its loop from k = 0 to about 4 (self-oscillation)
constexpr float kSh101MaxK = 4.2f;
} // namespace

VintageFilter::VintageFilter() = default;
VintageFilter::~VintageFilter() = default;

void VintageFilter::prepare(double hostRate, int maxBlock)
{
    // aim for an internal rate of about 176-192 kHz, as the models were tuned there
    const int stages = hostRate < 50000.0 ? 2 : hostRate < 100000.0 ? 1 : 0;
    oversampling_ = std::make_unique<juce::dsp::Oversampling<float>>(
        1, size_t(stages), juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling_->initProcessing(size_t(juce::jmax(1, maxBlock)));
    internalRate_ = hostRate * double(1 << stages);

    moog_ = std::make_unique<HyperionMoogT<HyperionTanhSat>>(float(internalRate_));
    tb303_ = std::make_unique<dfl::DiodeLadderFilter>();
    sh101_ = std::make_unique<sh101::Vcf>();
    wasp_ = std::make_unique<dfl::WaspFilter>(dfl::WaspFilter::Revision::EDP);
    ms20_ = std::make_unique<dfl::MS20Filter>();
    tb303_->setSampleRate(internalRate_);
    wasp_->setSampleRate(internalRate_);
    ms20_->setSampleRate(internalRate_);
    resetModels();

    delay_.assign(size_t(latencySamples()) + 1, 0.0f);
    delayPos_ = 0;
    logCutoff_ = std::log(targetCutoff_);
    res_ = targetRes_;
    smooth_ = 1.0f - std::exp(-1.0f / (0.02f * float(internalRate_))); // 20 ms glide
    dcCoef_ = 1.0f - float(2.0 * juce::MathConstants<double>::pi * 8.0 / hostRate);
    dcIn_ = dcOut_ = 0.0f;
}

int VintageFilter::latencySamples() const
{
    return oversampling_ ? int(std::lround(oversampling_->getLatencyInSamples())) : 0;
}

void VintageFilter::resetModels()
{
    moog_->Reset();
    tb303_->reset();
    sh101_->reset();
    wasp_->reset();
    ms20_->reset();
}

void VintageFilter::setParameters(int type, bool highpass, float cutoffHz, float resonance)
{
    type_ = juce::jlimit(0, kNumTypes - 1, type);
    highpass_ = highpass;
    targetCutoff_ = juce::jlimit(20.0f, 20000.0f, cutoffHz);
    targetRes_ = juce::jlimit(0.0f, 1.0f, resonance);
}

float VintageFilter::tick(float x, float cutoff, float res)
{
    switch (activeType_)
    {
        case kMoog:
            moog_->Process(&x, 1);
            return x;
        case kTb303:
            return float(tb303_->getSample(x));
        case kSh101:
        {
            const float g = std::tan(juce::MathConstants<float>::pi * juce::jmin(cutoff, 0.45f * float(internalRate_)) / float(internalRate_));
            const float lp = sh101_->process(x, g, res * kSh101MaxK);
            return activeHighpass_ ? sh101_->highpass() : lp;
        }
        case kWasp:
            return float(wasp_->getSample(x));
        case kMs20:
            return float(ms20_->getSample(x));
        default:
            return x;
    }
}

void VintageFilter::process(float* samples, int n)
{
    if (oversampling_ == nullptr || n <= 0)
        return;

    if (type_ != activeType_ || highpass_ != activeHighpass_)
    {
        if (type_ != activeType_)
            resetModels();
        activeType_ = type_;
        activeHighpass_ = highpass_;
        moog_->SetFilterMode(highpass_ ? HyperionMoogT<HyperionTanhSat>::HP4 : HyperionMoogT<HyperionTanhSat>::LP4);
        tb303_->setMode(highpass_ ? 1.0 : 0.0);
        wasp_->setMode(highpass_ ? 1.0 : 0.0);
        ms20_->setMode(highpass_ ? 1.0 : 0.0);
        controlCounter_ = 0;
    }

    if (activeType_ == kOff)
    {
        // same latency as the filter path
        for (int i = 0; i < n; ++i)
        {
            delay_[delayPos_] = samples[i];
            delayPos_ = (delayPos_ + 1) % delay_.size();
            samples[i] = delay_[delayPos_];
        }
        return;
    }

    float* channels[] = { samples };
    juce::dsp::AudioBlock<float> block(channels, 1, size_t(n));
    auto up = oversampling_->processSamplesUp(block);
    float* x = up.getChannelPointer(0);
    const float logTarget = std::log(targetCutoff_);
    float gain = makeup(activeType_, activeHighpass_, res_, makeupOn_);
    for (size_t i = 0; i < up.getNumSamples(); ++i)
    {
        // controls glide at the internal rate; coefficients follow every 8 samples
        logCutoff_ += (logTarget - logCutoff_) * smooth_;
        res_ += (targetRes_ - res_) * smooth_;
        const float cutoff = std::exp(logCutoff_);
        if (controlCounter_-- <= 0)
        {
            controlCounter_ = 8;
            moog_->SetCutoff(cutoff);
            moog_->SetResonance(res_);
            tb303_->setCutoff(cutoff);
            tb303_->setResonance(res_);
            wasp_->setCutoff(cutoff);
            wasp_->setResonance(dfl::resonancePot(dfl::FILTER_WASP, res_));
            ms20_->setCutoff(cutoff);
            ms20_->setResonance(dfl::resonancePot(dfl::FILTER_MS20, res_));
            gain = makeup(activeType_, activeHighpass_, res_, makeupOn_);
        }
        // the Moog gets its makeup before the ladder: its highpass boosts the
        // input with the resonance, which would drive the saturation harder
        const float y = activeType_ == kMoog ? tick(x[i] * gain, cutoff, res_) : tick(x[i], cutoff, res_) * gain;
        x[i] = std::isfinite(y) ? y : 0.0f;
    }
    oversampling_->processSamplesDown(block);

    // the circuit models' asymmetric saturation leaves some DC
    for (int i = 0; i < n; ++i)
    {
        const float in = samples[i];
        dcOut_ = in - dcIn_ + dcCoef_ * dcOut_;
        dcIn_ = in;
        samples[i] = dcOut_;
    }
}

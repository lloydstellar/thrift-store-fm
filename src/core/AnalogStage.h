#pragma once

namespace pss
{
// The analog path between the OPU's TB pin and the HEADPHONES/AUX jack, with
// component values from the PSS-480 schematic (research/03-audio-dac):
//
//   TB -> buffer -> 2.2k / 10n low-pass (7.23 kHz)
//      -> 1u into 47k (3.4 Hz high-pass)
//      -> inverting mixer, 47k // 220p (15.4 kHz low-pass), gain -1
//      -> 1u into the volume pot (about 16 Hz high-pass at mid volume)
//
// The AN7148 power amp and the clipping of the 5 V op-amps are not modelled
// yet: there are no measurements to tune them against.
class AnalogStage
{
public:
    void prepare(double sampleRate);
    void reset();
    void setEnabled(bool on) { enabled_ = on; }

    float process(float x);

private:
    struct OnePole
    {
        // bilinear transform with prewarping
        void setLowpass(double fc, double fs);
        void setHighpass(double fc, double fs);
        float process(float x)
        {
            const float y = b0 * x + b1 * x1 - a1 * y1;
            x1 = x;
            y1 = y;
            return y;
        }
        void reset() { x1 = y1 = 0.0f; }
        float b0 = 1, b1 = 0, a1 = 0, x1 = 0, y1 = 0;
    };

    OnePole rcFilter_, couplingIn_, mixerPole_, couplingVol_;
    bool enabled_ = true;
};
} // namespace pss

// Core checks without a test framework: each CHECK prints and counts failures.

#include "Engine.h"
#include "Firmware.h"
#include "Voice.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
int failures = 0;

#define CHECK(cond, ...)                                  \
    do                                                    \
    {                                                     \
        if (!(cond))                                      \
        {                                                 \
            ++failures;                                   \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            std::printf(__VA_ARGS__);                     \
            std::printf("\n");                            \
        }                                                 \
    } while (0)

// frequency from rising zero crossings, with linear interpolation
double measureFrequency(const std::vector<float>& x, double rate)
{
    double first = -1, last = -1;
    int crossings = 0;
    for (size_t i = 1; i < x.size(); ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double t = double(i - 1) + x[i - 1] / double(x[i - 1] - x[i]);
            if (first < 0)
                first = t;
            last = t;
            ++crossings;
        }
    return crossings > 1 ? (crossings - 1) * rate / (last - first) : 0.0;
}

std::vector<float> renderNote(pss::Engine& e, int note, double seconds, double rate)
{
    e.handleMidi(0x90, uint8_t(note), 127);
    std::vector<float> out(size_t(seconds * rate));
    e.render(out.data(), int(out.size()));
    e.handleMidi(0x80, uint8_t(note), 0);
    return out;
}

void testSampleRate()
{
    pss::OpuChip chip;
    CHECK(std::abs(chip.sampleRate() - 57291.6667) < 0.01, "chip rate %f", chip.sampleRate());
}

void testFirmwareTables()
{
    int block = 0, fnum = 0;
    pss::Firmware::pitchToBlockFnum(69 * 32, block, fnum);
    CHECK(block == 4 && fnum == 4027, "A4 -> block %d fnum %d", block, fnum);
    pss::Firmware::pitchToBlockFnum(108 * 32, block, fnum);
    CHECK(block == 7 && fnum == 2394 * 2, "C8 -> block %d fnum %d", block, fnum);
    CHECK(pss::Firmware::keyScale(24, 0x0F) == 35, "lks low");
    CHECK(pss::Firmware::keyScale(108, 0xF0) == 35, "lks high");
    CHECK(pss::Firmware::keyScale(60, 0x00) == 0, "lks flat");
}

void testSineTuning()
{
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        pss::Engine e;
        e.prepare(rate);
        e.setAnalogStage(false);
        e.firmware().setVoice(pss::rom::kPresets[99]); // Sine Wave
        auto x = renderNote(e, 69, 1.0, rate);
        std::vector<float> tail(x.begin() + x.size() / 4, x.end());
        const double f = measureFrequency(tail, rate);
        CHECK(std::abs(f - 440.0) < 0.5, "A4 at %.0f Hz -> %.3f Hz", rate, f);
    }
}

void testAllPresetsSound()
{
    for (int v = 0; v < pss::rom::kNumPresets; ++v)
    {
        pss::Engine e;
        e.prepare(48000.0);
        e.firmware().setVoice(pss::rom::kPresets[v]);
        auto x = renderNote(e, 60, 0.5, 48000.0);
        double sum = 0;
        bool finite = true;
        for (float s : x)
        {
            finite = finite && std::isfinite(s);
            sum += double(s) * s;
        }
        const double rms = std::sqrt(sum / double(x.size()));
        CHECK(finite, "preset %d produced non-finite samples", v);
        CHECK(rms > 1e-3, "preset %d (%s) is silent, rms %g", v, pss::rom::kPresetNames[v], rms);
        CHECK(rms < 0.5, "preset %d is too loud, rms %g", v, rms);
    }
}

void testSysexRoundTrip()
{
    for (int v = 0; v < pss::rom::kNumPresets; ++v)
    {
        auto syx = pss::voice::toSysex(pss::rom::kPresets[v], 2);
        pss::VoiceRecord back {};
        int bank = -1;
        const bool ok = pss::voice::fromSysex(syx.data(), syx.size(), back, bank);
        bool same = ok && bank == 2;
        for (int i = 0; ok && i < 32; ++i)
            same = same && back.b[i] == pss::rom::kPresets[v].b[i];
        CHECK(same, "sysex round trip preset %d", v);
    }
}

void testVelocityTable()
{
    // values read from the firmware running in the emulator (mode 99)
    CHECK(pss::rom::kVelocityAttenuation[127] == 0, "vel 127");
    CHECK(pss::rom::kVelocityAttenuation[100] == 3, "vel 100");
    CHECK(pss::rom::kVelocityAttenuation[64] == 8, "vel 64");
    CHECK(pss::rom::kVelocityAttenuation[1] == 31, "vel 1");
}

void testBendOctave()
{
    // MSB 127 is exactly one octave up at the hardware range of 12
    pss::Engine e;
    e.prepare(48000.0);
    e.setAnalogStage(false);
    e.firmware().setVoice(pss::rom::kPresets[99]);
    e.handleMidi(0xE0, 0x7F, 0x7F);
    auto x = renderNote(e, 69, 1.0, 48000.0);
    std::vector<float> tail(x.begin() + x.size() / 4, x.end());
    const double f = measureFrequency(tail, 48000.0);
    CHECK(std::abs(f - 880.0) < 1.0, "bend max -> %.3f Hz", f);
}

void testAllocation()
{
    // lowest free channel; a chord fills the gap left by a released note
    pss::OpuChip chip;
    std::vector<int> keyed;
    uint8_t state[6] = {};
    chip.onWrite = [&](uint8_t reg, uint8_t data)
    {
        if (reg != 0x08)
            return;
        const int pair = data & 7;
        if ((data & 0x18) && !(state[pair] & 0x18))
            keyed.push_back(pair * 2);
        if ((data & 0x60) && !(state[pair] & 0x60))
            keyed.push_back(pair * 2 + 1);
        state[pair] = data & 0x78;
    };
    pss::Firmware fw(chip);
    fw.noteOn(60, 100);
    fw.noteOn(62, 100);
    fw.noteOn(64, 100);
    fw.noteOff(62);
    fw.noteOn(65, 100);
    fw.noteOn(67, 100);
    const std::vector<int> expect { 0, 1, 2, 1, 3 };
    CHECK(keyed == expect, "allocation order");
}

void testPolyphony()
{
    // 13 notes: the 13th steals the oldest, so the first note stops
    pss::Engine e;
    e.prepare(48000.0);
    e.setAnalogStage(false);
    e.firmware().setVoice(pss::rom::kPresets[99]);
    for (int n = 0; n < 13; ++n)
        e.handleMidi(0x90, uint8_t(48 + n), 127);
    std::vector<float> x(4800);
    e.render(x.data(), int(x.size()));
    // still sound, nothing crashed; full check would need per-channel access
    double peak = 0;
    for (float s : x)
        peak = std::max(peak, double(std::abs(s)));
    CHECK(peak > 0.1, "12-voice chord peak %f", peak);
}
} // namespace

int main()
{
    testSampleRate();
    testFirmwareTables();
    testSineTuning();
    testAllPresetsSound();
    testSysexRoundTrip();
    testPolyphony();
    testVelocityTable();
    testBendOctave();
    testAllocation();
    if (failures == 0)
        std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}

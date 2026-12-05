#include "Firmware.h"

#include "Voice.h"

#include <algorithm>
#include <cmath>

namespace pss
{
using namespace voice;

namespace
{
// Velocity is a guess: the firmware adds a volume term to the carrier TL at
// note-on (sub_CC54), but where that term comes from in mode 99 is not
// traced yet. One TL step is 0.75 dB, so this spans about 23 dB.
int velocityAttenuation(int velocity)
{
    return (127 - std::clamp(velocity, 1, 127)) >> 2;
}
} // namespace

Firmware::Firmware(OpuChip& chip) : chip_(chip)
{
    voice_ = rom::kPresets[0];
    reset();
}

void Firmware::reset()
{
    ch_ = {};
    ageCounter_ = 0;
    for (int pair = 0; pair < OpuChip::kChannels / 2; ++pair)
        chip_.write(0x08, uint8_t(pair));
    setVoice(voice_);
}

// Operator register: base + slot, slot = (ch >> 1) | (odd << 4) | (carrier << 3)
void Firmware::writeOp(uint8_t base, int ch, int car, uint8_t data)
{
    chip_.write(uint8_t(base + ((ch >> 1) | ((ch & 1) << 4) | (car << 3))), data);
}

// Channel register: base + pair, data bit 7 selects the odd channel
void Firmware::writeCh(uint8_t base, int ch, uint8_t data)
{
    chip_.write(uint8_t(base + (ch >> 1)), uint8_t((data & 0x7F) | ((ch & 1) << 7)));
}

void Firmware::writeKeys(int ch)
{
    const int even = ch & ~1, odd = even + 1;
    uint8_t data = uint8_t(ch >> 1);
    if (ch_[size_t(even)].keyBits)
        data |= 0x18;
    if (odd < OpuChip::kChannels && ch_[size_t(odd)].keyBits)
        data |= 0x60;
    chip_.write(0x08, data);
}

void Firmware::writeStatic(int ch)
{
    const auto& b = voice_.b;
    for (int op = 0; op < 2; ++op)
    {
        writeOp(0x40, ch, op, b[kModDtMul + op]);
        writeOp(0x80, ch, op, b[kModRksAr + op]);
        writeOp(0xA0, ch, op, b[kModAmD1r + op]);
        writeOp(0xC0, ch, op, b[kModWaveD2r + op]);
    }
    writeCh(0x20, ch, uint8_t((b[kFeedback] & 0x38) | 0x40));
    writeRelease(ch, false);
}

void Firmware::writeRelease(int ch, bool sustained)
{
    const auto& b = voice_.b;
    for (int op = 0; op < 2; ++op)
    {
        const uint8_t d1lrr = b[kModD1lRr + op];
        const uint8_t rr = sustained ? (b[kModSrr + op] & 0x0F) : (d1lrr & 0x0F);
        writeOp(0xE0, ch, op, uint8_t((d1lrr & 0xF0) | rr));
    }
}

void Firmware::writeLevels(int ch)
{
    const auto& c = ch_[size_t(ch)];
    if (c.note < 0)
        return;
    const auto& b = voice_.b;
    const int mod = std::clamp((b[kModTl] & 0x7F) + keyScale(c.note, b[kModLks]), 0, 127);
    int car = std::clamp((b[kCarTl] & 0x7F) + keyScale(c.note, b[kCarLks]), 0, 127);
    car = std::min(127, car + velocityAttenuation(c.velocity));
    writeOp(0x60, ch, 0, uint8_t(mod));
    writeOp(0x60, ch, 1, uint8_t(car));
}

void Firmware::writePitch(int ch)
{
    const auto& c = ch_[size_t(ch)];
    if (c.note < 0)
        return;
    const int pitch = std::clamp(c.note * 32 + tuning_ + bendSteps_, 0, 127 * 32 + 31);
    int block = 0, fnum = 0;
    pitchToBlockFnum(pitch, block, fnum);
    const int hi = fnum >> 6;
    writeCh(0x28, ch, uint8_t(hi & 0x1F));
    writeCh(0x30, ch, uint8_t(fnum & 0x3F));
    writeCh(0x38, ch, uint8_t((hi & 0x60) | (block << 2)));
}

// PMS/AMS are written only once the vibrato delay has run out (loop at $43B7)
void Firmware::writeLfo(int ch, bool delayDone)
{
    uint8_t data = 0;
    if (delayDone)
    {
        const uint8_t pmsams = voice_.b[kPmsAms] & 0x73;
        data = uint8_t((vibrato_ ? (pmsams & 0x70) : 0) | (pmsams & 0x03));
    }
    writeCh(0x18, ch, data);
}

int Firmware::allocate()
{
    // a free channel, the one released longest ago; otherwise the oldest note
    int best = -1;
    for (int c = 0; c < OpuChip::kChannels; ++c)
        if (!ch_[size_t(c)].keyed && (best < 0 || ch_[size_t(c)].age < ch_[size_t(best)].age))
            best = c;
    if (best >= 0)
        return best;
    for (int c = 0; c < OpuChip::kChannels; ++c)
        if (best < 0 || ch_[size_t(c)].age < ch_[size_t(best)].age)
            best = c;
    return best;
}

void Firmware::noteOn(int note, int velocity)
{
    if (note < kLowestNote || note > kHighestNote)
        return;
    if (velocity <= 0)
    {
        noteOff(note);
        return;
    }

    const int c = allocate();
    auto& ch = ch_[size_t(c)];

    // a channel that is still keyed needs a key-off first; the key-on follows
    // one sample later so the envelope sees the edge
    const bool retrigger = ch.keyBits;
    if (retrigger)
    {
        ch.keyBits = false;
        writeKeys(c);
    }

    ch.note = note;
    ch.velocity = velocity;
    ch.keyed = true;
    ch.age = ++ageCounter_;
    ch.vibratoDelay = voice_.b[kVibratoDelay] & 0x7F;

    writeRelease(c, false);
    writeLevels(c);
    writePitch(c);
    writeLfo(c, ch.vibratoDelay == 0);
    chip_.setChannelReverb(c, reverb_);

    if (retrigger)
        ch.pendingKeyOn = true;
    else
    {
        ch.keyBits = true;
        writeKeys(c);
    }
}

void Firmware::noteOff(int note)
{
    for (int c = 0; c < OpuChip::kChannels; ++c)
    {
        auto& ch = ch_[size_t(c)];
        if (!ch.keyed || ch.note != note)
            continue;
        ch.keyed = false;
        ch.pendingKeyOn = false;
        writeRelease(c, sustainActive());
        ch.keyBits = false;
        writeKeys(c);
    }
}

void Firmware::allNotesOff()
{
    for (int c = 0; c < OpuChip::kChannels; ++c)
        if (ch_[size_t(c)].keyed)
            noteOff(ch_[size_t(c)].note);
}

void Firmware::afterSample()
{
    for (int c = 0; c < OpuChip::kChannels; ++c)
    {
        auto& ch = ch_[size_t(c)];
        if (ch.pendingKeyOn)
        {
            ch.pendingKeyOn = false;
            ch.keyBits = true;
            writeKeys(c);
        }
    }
}

void Firmware::tick()
{
    for (int c = 0; c < OpuChip::kChannels; ++c)
    {
        auto& ch = ch_[size_t(c)];
        if (ch.vibratoDelay > 0 && --ch.vibratoDelay == 0)
            writeLfo(c, true);
    }
}

void Firmware::setVoice(const VoiceRecord& v)
{
    voice_ = v;
    for (int c = 0; c < OpuChip::kChannels; ++c)
    {
        writeStatic(c);
        writeLevels(c);
        writeLfo(c, ch_[size_t(c)].vibratoDelay == 0);
    }
}

void Firmware::setVibrato(bool on)
{
    vibrato_ = on;
    for (int c = 0; c < OpuChip::kChannels; ++c)
        if (ch_[size_t(c)].vibratoDelay == 0)
            writeLfo(c, true);
}

void Firmware::setSustain(bool on)
{
    sustainPanel_ = on;
}

void Firmware::setSustainController(bool on)
{
    sustainCc_ = on;
}

void Firmware::setReverb(bool on)
{
    reverb_ = on;
    for (int c = 0; c < OpuChip::kChannels; ++c)
        chip_.setChannelReverb(c, on);
}

void Firmware::setPitchBend(int value14)
{
    // mode 99 uses only the 7-bit MSB, and the result lands on the 1/32
    // semitone grid of the F-number table
    bend7_ = std::clamp(value14, 0, 16383) / 128 - 64;
    const int steps = int(std::lround(bend7_ * bendRange_ * 32 / 64.0));
    if (steps == bendSteps_)
        return;
    bendSteps_ = steps;
    for (int c = 0; c < OpuChip::kChannels; ++c)
        writePitch(c);
}

void Firmware::setBendRange(int semitones)
{
    bendRange_ = std::clamp(semitones, 0, 12);
    setPitchBend((bend7_ + 64) * 128);
}

void Firmware::setTuning(int steps)
{
    tuning_ = std::clamp(steps, -16, 16);
    for (int c = 0; c < OpuChip::kChannels; ++c)
        writePitch(c);
}

// sub_CBA1: notes 24..59 use the low curve in pairs of notes, 60 and up the
// high curve, clamped at index 21
int Firmware::keyScale(int note, uint8_t lks)
{
    const int n = note >= 24 ? (note - 24) >> 1 : 0;
    if (n < 18)
        return rom::kLksLow[lks & 0x0F][n];
    return rom::kLksHigh[lks >> 4][std::min(n - 18, 21)];
}

// sub_4256: MIDI note n has block n / 12 - 1; block -1 halves the F-number,
// blocks above 7 double it, and notes from A8 up clamp to block 7 / 0x1F76
void Firmware::pitchToBlockFnum(int pitch, int& block, int& fnum)
{
    const int note = pitch >> 5, fine = pitch & 31;
    int blk = note / 12 - 1;
    const int semi = note % 12;
    const int idx = semi * 32 + fine;
    if (blk < 0)
    {
        fnum = rom::kFnumTable[idx] >> 1;
        block = 0;
        return;
    }
    if (blk >= 9 || (blk == 8 && semi >= 9))
    {
        fnum = 0x1F76;
        block = 7;
        return;
    }
    fnum = rom::kFnumTable[idx];
    while (blk >= 8)
    {
        fnum <<= 1;
        --blk;
    }
    block = blk;
}
} // namespace pss

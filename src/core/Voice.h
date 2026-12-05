#pragma once

#include "RomData.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pss::voice
{
// Byte positions in VoiceRecord (= sysex voice bytes 1..32). Layout from the
// owner's manual, "Exclusive Data Format", and the firmware (sub_C785).
enum Index : int
{
    kModDtMul = 0,   // DT1[7:4] MUL[3:0]
    kCarDtMul = 1,
    kModTl = 2,      // TL[6:0]
    kCarTl = 3,
    kModLks = 4,     // level key scaling: high curve [7:4], low curve [3:0]
    kCarLks = 5,
    kModRksAr = 6,   // RKS[7:6] AR[5:0]
    kCarRksAr = 7,
    kModAmD1r = 8,   // AMEN[7] DT2[6] D1R[5:0]
    kCarAmD1r = 9,
    kModWaveD2r = 10, // waveform[7:6] D2R[5:0]
    kCarWaveD2r = 11,
    kModD1lRr = 12,  // D1L[7:4] RR[3:0]
    kCarD1lRr = 13,
    kFeedback = 14,  // FB[5:3]
    kPmsAms = 15,    // PMS[6:4] AMS[1:0]
    kModSrr = 19,    // sustain release rate [3:0]
    kCarSrr = 20,
    kVibratoDelay = 21, // VDT[6:0]
    kVibSus = 23,    // V[7] S[6]: default vibrato / sustain
};

inline int field(const VoiceRecord& v, int index, int shift, int bits)
{
    return (v.b[index] >> shift) & ((1 << bits) - 1);
}

inline void setField(VoiceRecord& v, int index, int shift, int bits, int value)
{
    const int mask = ((1 << bits) - 1) << shift;
    v.b[index] = uint8_t((v.b[index] & ~mask) | ((value << shift) & mask));
}

// The DIGITAL SYNTHESIZER panel parameters and how they map onto the record.
// DECAY is mapped to D2R: in almost every preset the decay 1 level is 0, so
// D2R is the decay you hear. The real mapping is still unconfirmed.
struct Panel
{
    static int attack(const VoiceRecord& v, int op) { return field(v, op ? kCarRksAr : kModRksAr, 0, 6); }
    static int decay(const VoiceRecord& v, int op) { return field(v, op ? kCarWaveD2r : kModWaveD2r, 0, 6); }
    static int frequency(const VoiceRecord& v, int op) { return field(v, op ? kCarDtMul : kModDtMul, 0, 4); }
    static int feedback(const VoiceRecord& v) { return field(v, kFeedback, 3, 3); }
    static int modLevel(const VoiceRecord& v) { return 99 - std::min(99, field(v, kModTl, 0, 7)); }
    static int totalLevel(const VoiceRecord& v) { return 99 - std::min(99, field(v, kCarTl, 0, 7)); }

    static void setAttack(VoiceRecord& v, int op, int x) { setField(v, op ? kCarRksAr : kModRksAr, 0, 6, x); }
    static void setDecay(VoiceRecord& v, int op, int x) { setField(v, op ? kCarWaveD2r : kModWaveD2r, 0, 6, x); }
    static void setFrequency(VoiceRecord& v, int op, int x) { setField(v, op ? kCarDtMul : kModDtMul, 0, 4, x); }
    static void setFeedback(VoiceRecord& v, int x) { setField(v, kFeedback, 3, 3, x); }
    static void setModLevel(VoiceRecord& v, int x) { setField(v, kModTl, 0, 7, 99 - x); }
    static void setTotalLevel(VoiceRecord& v, int x) { setField(v, kCarTl, 0, 7, 99 - x); }
};

// The INIT voice: a plain sine on the carrier, modulator present but silent,
// so turning up MOD LEVEL brings in FM from a clean start.
VoiceRecord initVoice();

// Sysex voice dump as sent by the PSS-480 (format 00):
// F0 43 76 00 <33 bytes as 66 nibbles, high first> <checksum> F7
std::vector<uint8_t> toSysex(const VoiceRecord& v, int bank);
bool fromSysex(const uint8_t* data, size_t size, VoiceRecord& v, int& bank);
} // namespace pss::voice

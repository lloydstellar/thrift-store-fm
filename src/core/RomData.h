#pragma once

#include <cstdint>

namespace pss
{
// One voice in the layout of the PSS-480 sysex voice record (bytes 1..32 of
// the 33-byte record, without the bank number). The firmware stores its 100
// presets in exactly this format.
struct VoiceRecord
{
    uint8_t b[32];
};

namespace rom
{
constexpr int kNumPresets = 100;

extern const VoiceRecord kPresets[kNumPresets];
extern const char* const kPresetNames[kNumPresets];

// F-number for each semitone (C..B) in 32 fine steps of about 3.1 cents.
extern const uint16_t kFnumTable[384];

// Mode 99: TL steps added to the carrier per MIDI velocity (0..127).
extern const uint8_t kVelocityAttenuation[128];

// Level key scaling: signed TL offsets. kLksLow is used for notes 24..59,
// kLksHigh for notes 60 and up (see Firmware::keyScale).
extern const int8_t kLksLow[16][32];
extern const int8_t kLksHigh[16][32];
} // namespace rom
} // namespace pss

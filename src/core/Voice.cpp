#include "Voice.h"

namespace pss::voice
{
VoiceRecord initVoice()
{
    VoiceRecord v {};
    v.b[kModDtMul] = 0x01;        // MUL 1
    v.b[kCarDtMul] = 0x01;
    v.b[kModTl] = 127;            // no modulation
    v.b[kCarTl] = 0;              // full level
    v.b[kModRksAr] = 63;          // instant attack
    v.b[kCarRksAr] = 63;
    v.b[kModD1lRr] = 0x07;        // D1L 0, RR 7
    v.b[kCarD1lRr] = 0x07;
    v.b[kFeedback] = 0x40;
    v.b[kPmsAms] = 0x20;          // PMS 2, used when VIBRATO is on
    v.b[16] = 0x9F;               // the unused bytes as in the factory voices
    v.b[17] = 0x0B;
    v.b[18] = 0x2E;
    v.b[kModSrr] = 0x04;
    v.b[kCarSrr] = 0x04;
    return v;
}

std::vector<uint8_t> toSysex(const VoiceRecord& v, int bank)
{
    std::vector<uint8_t> out { 0xF0, 0x43, 0x76, 0x00 };
    int sum = 0;
    auto put = [&](uint8_t byte)
    {
        const uint8_t hi = byte >> 4, lo = byte & 0x0F;
        out.push_back(hi);
        out.push_back(lo);
        sum += hi + lo;
    };
    put(uint8_t(bank));
    for (uint8_t byte : v.b)
        put(byte);
    out.push_back(uint8_t(-sum & 0x7F));
    out.push_back(0xF7);
    return out;
}

bool fromSysex(const uint8_t* data, size_t size, VoiceRecord& v, int& bank)
{
    if (size != 72 || data[0] != 0xF0 || data[1] != 0x43 || data[2] != 0x76 || data[3] != 0x00 || data[71] != 0xF7)
        return false;
    int sum = 0;
    uint8_t bytes[33];
    for (int i = 0; i < 33; ++i)
    {
        const uint8_t hi = data[4 + 2 * i], lo = data[5 + 2 * i];
        if (hi > 15 || lo > 15)
            return false;
        bytes[i] = uint8_t((hi << 4) | lo);
        sum += hi + lo;
    }
    if (((sum + data[70]) & 0x7F) != 0)
        return false;
    bank = bytes[0];
    for (int i = 0; i < 32; ++i)
        v.b[i] = bytes[i + 1];
    return true;
}
} // namespace pss::voice

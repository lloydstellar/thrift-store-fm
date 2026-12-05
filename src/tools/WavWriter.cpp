#include "WavWriter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>

namespace pss
{
namespace
{
void put16(std::ofstream& f, uint16_t v)
{
    f.put(char(v & 0xFF)).put(char(v >> 8));
}

void put32(std::ofstream& f, uint32_t v)
{
    put16(f, uint16_t(v & 0xFFFF));
    put16(f, uint16_t(v >> 16));
}
} // namespace

bool writeWav(const std::string& path, const std::vector<float>& samples, int sampleRate)
{
    std::ofstream f(path, std::ios::binary);
    if (!f)
        return false;
    const uint32_t dataBytes = uint32_t(samples.size() * 3);
    f.write("RIFF", 4);
    put32(f, 36 + dataBytes);
    f.write("WAVEfmt ", 8);
    put32(f, 16);
    put16(f, 1); // PCM
    put16(f, 1); // mono
    put32(f, uint32_t(sampleRate));
    put32(f, uint32_t(sampleRate * 3));
    put16(f, 3);
    put16(f, 24);
    f.write("data", 4);
    put32(f, dataBytes);
    for (float s : samples)
    {
        const auto v = int32_t(std::lround(std::clamp(s, -1.0f, 1.0f) * 8388607.0f));
        f.put(char(v & 0xFF)).put(char((v >> 8) & 0xFF)).put(char((v >> 16) & 0xFF));
    }
    return bool(f);
}
} // namespace pss

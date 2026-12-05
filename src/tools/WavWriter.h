#pragma once

#include <string>
#include <vector>

namespace pss
{
// Writes mono 24-bit PCM.
bool writeWav(const std::string& path, const std::vector<float>& samples, int sampleRate);
} // namespace pss

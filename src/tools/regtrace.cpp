// Runs a small MIDI script through the firmware layer and prints the final
// OPU register state. research/04-firmware/tools/compare_firmware.py runs the
// same script through the original firmware in an emulator and compares.
//
// Script lines (stdin):
//   pc N        select preset N (with its default VIBRATO / SUSTAIN, as in mode 99)
//   on N V      note on
//   off N       note off
//   bend MSB    pitch bend, MSB only
//   cc N V      control change
//   wait MS     run the chip for MS milliseconds
//
// Output: one line per register, "rr s vv" (s = odd-channel bit for the
// channel registers 18-3F, otherwise 0), all values hex.

#include "Firmware.h"
#include "OpuChip.h"
#include "Voice.h"

#include <cstdio>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <utility>

int main()
{
    pss::OpuChip chip;
    std::map<std::pair<int, int>, int> regs;
    chip.onWrite = [&](uint8_t reg, uint8_t data)
    {
        if (reg >= 0x18 && reg < 0x40)
            regs[{ reg, data >> 7 }] = data & 0x7F;
        else
            regs[{ reg, 0 }] = data;
    };
    pss::Firmware fw(chip);

    auto run = [&](double ms)
    {
        const int n = int(ms * chip.sampleRate() / 1000.0);
        int32_t s = 0;
        for (int i = 0; i < n; ++i)
        {
            chip.generate(&s, 1);
            fw.clockSample();
        }
    };

    std::string line;
    while (std::getline(std::cin, line))
    {
        std::istringstream in(line);
        std::string cmd;
        int a = 0, b = 0;
        in >> cmd >> a >> b;
        if (cmd == "pc")
        {
            const auto& v = pss::rom::kPresets[a];
            fw.setVoice(v);
            fw.setVibrato(pss::voice::field(v, pss::voice::kVibSus, 7, 1) != 0);
            fw.setSustain(pss::voice::field(v, pss::voice::kVibSus, 6, 1) != 0);
        }
        else if (cmd == "on")
            fw.noteOn(a, b);
        else if (cmd == "off")
            fw.noteOff(a);
        else if (cmd == "bend")
            fw.setPitchBend(a << 7);
        else if (cmd == "cc")
        {
            if (a == 1)
                fw.setVibrato(b >= 64);
            else if (a == 64)
                fw.setSustainController(b >= 64);
        }
        else if (cmd == "wait")
            run(a);
    }
    for (const auto& [key, value] : regs)
        std::printf("%02x %d %02x\n", key.first, key.second, value);
    return 0;
}

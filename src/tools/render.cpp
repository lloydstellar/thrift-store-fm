// Offline renderer: plays a short phrase on one or all presets and writes WAV
// files. Used to listen to the model without a DAW and for A/B comparisons.
//
//   pss480-render --voice 3 --out piano.wav
//   pss480-render --all --out-dir renders/
//   pss480-render --bank techno --all --out-dir renders/
//   pss480-render --hex <64 hex digits> [--reverb] [--portamento] [--sub 0|1|2] --out test.wav
//     renders one voice record, e.g. from make_techno_bank.py --hex
//   options: --rate 48000  --raw (no analog stage)  --note 60

#include "Engine.h"
#include "TechnoBank.h"
#include "Voice.h"
#include "WavWriter.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
bool techno = false; // --bank techno: render the TECHNO/ELECTRO bank instead of the factory voices
bool reverb = false, portamento = false;
int sub = -1; // --sub 0/1/2 overrides the bank's setting
pss::VoiceRecord hexVoice {};
bool useHex = false;

const pss::VoiceRecord& preset(int v)
{
    if (useHex)
        return hexVoice;
    return techno ? pss::techno::kPresets[v] : pss::rom::kPresets[v];
}
const char* presetName(int v) { return techno ? pss::techno::kNames[v] : pss::rom::kPresetNames[v]; }
int presetCount() { return techno ? pss::techno::kCount : pss::rom::kNumPresets; }

struct Event
{
    double time;
    uint8_t status, data1, data2;
};

std::vector<Event> phrase(int root)
{
    std::vector<Event> ev;
    const int arp[] = { 0, 4, 7, 12 };
    double t = 0.1;
    for (int step : arp)
    {
        ev.push_back({ t, 0x90, uint8_t(root + step), 100 });
        ev.push_back({ t + 0.35, 0x80, uint8_t(root + step), 0 });
        t += 0.4;
    }
    for (int step : arp)
        ev.push_back({ t, 0x90, uint8_t(root + step), 100 });
    for (int step : arp)
        ev.push_back({ t + 1.5, 0x80, uint8_t(root + step), 0 });
    ev.push_back({ t + 3.0, 0xFF, 0, 0 }); // end marker
    return ev;
}

std::vector<float> renderVoice(int voiceIndex, double rate, bool raw, int root)
{
    pss::Engine engine;
    engine.prepare(rate);
    engine.setAnalogStage(!raw);
    const auto& v = preset(voiceIndex);
    engine.firmware().setVoice(v);
    engine.firmware().setVibrato(pss::voice::field(v, pss::voice::kVibSus, 7, 1) != 0);
    engine.firmware().setSustain(pss::voice::field(v, pss::voice::kVibSus, 6, 1) != 0);
    const int sw = techno && !useHex ? pss::techno::kSwitches[voiceIndex] : 0;
    engine.firmware().setReverb(reverb || (sw & 1));
    engine.firmware().setPortamento(portamento || (sw & 2));
    engine.setSub(sub >= 0 ? sub : (sw >> 2) & 3);

    std::vector<float> out;
    for (const auto& e : phrase(root))
    {
        const auto until = size_t(e.time * rate);
        if (until > out.size())
        {
            const size_t start = out.size();
            out.resize(until);
            engine.render(out.data() + start, int(until - start));
        }
        if (e.status != 0xFF)
            engine.handleMidi(e.status, e.data1, e.data2);
    }
    return out;
}

std::string fileName(int v)
{
    std::string name = presetName(v);
    for (char& c : name)
        if (c == ' ' || c == '/')
            c = '_';
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d_", v);
    return buf + name + ".wav";
}
} // namespace

int main(int argc, char** argv)
{
    int voiceIndex = 0, root = 60;
    bool all = false, raw = false;
    double rate = 48000.0;
    std::string out = "out.wav", outDir = ".";
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        auto next = [&]() { return (i + 1 < argc) ? std::string(argv[++i]) : std::string(); };
        if (a == "--voice") voiceIndex = std::atoi(next().c_str());
        else if (a == "--all") all = true;
        else if (a == "--raw") raw = true;
        else if (a == "--rate") rate = std::atof(next().c_str());
        else if (a == "--note") root = std::atoi(next().c_str());
        else if (a == "--out") out = next();
        else if (a == "--out-dir") outDir = next();
        else if (a == "--bank") techno = next() == "techno";
        else if (a == "--reverb") reverb = true;
        else if (a == "--portamento") portamento = true;
        else if (a == "--sub") sub = std::atoi(next().c_str());
        else if (a == "--hex")
        {
            const std::string h = next();
            if (h.size() != 64)
                return 1;
            for (int k = 0; k < 32; ++k)
                hexVoice.b[k] = uint8_t(std::stoi(h.substr(size_t(k) * 2, 2), nullptr, 16));
            useHex = true;
        }
        else
        {
            std::fprintf(stderr, "usage: %s [--bank factory|techno] [--voice N | --all | --hex record] [--reverb] [--portamento] [--out file] [--out-dir dir] [--rate hz] [--note n] [--raw]\n", argv[0]);
            return 1;
        }
    }

    if (all)
    {
        for (int v = 0; v < presetCount(); ++v)
        {
            const std::string path = outDir + "/" + fileName(v);
            if (!pss::writeWav(path, renderVoice(v, rate, raw, root), int(rate)))
                return 1;
            std::printf("%s\n", path.c_str());
        }
        return 0;
    }
    if (useHex)
        return pss::writeWav(out, renderVoice(0, rate, raw, root), int(rate)) ? 0 : 1;
    if (voiceIndex < 0 || voiceIndex >= presetCount())
        return 1;
    return pss::writeWav(out, renderVoice(voiceIndex, rate, raw, root), int(rate)) ? 0 : 1;
}

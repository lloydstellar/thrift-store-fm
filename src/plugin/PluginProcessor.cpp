#include "PluginProcessor.h"

#include "PluginEditor.h"
#include "TechnoBank.h"
#include "Voice.h"

#include <cmath>

namespace
{
using pss::voice::Panel;

int paramInt(const juce::RangedAudioParameter* p)
{
    return juce::roundToInt(p->convertFrom0to1(p->getValue()));
}

bool vibratoDefault(const pss::VoiceRecord& v)
{
    return pss::voice::field(v, pss::voice::kVibSus, 7, 1) != 0;
}

bool sustainDefault(const pss::VoiceRecord& v)
{
    return pss::voice::field(v, pss::voice::kVibSus, 6, 1) != 0;
}

const char* const kPanelIds[] = { "attack1", "attack2", "decay1", "decay2", "freq1", "freq2", "feedback", "modLevel", "totalLevel" };
} // namespace

PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "ThriftStoreFM", createLayout())
{
    voiceParam_ = params.getParameter("voice");
    vibratoParam_ = params.getParameter("vibrato");
    sustainParam_ = params.getParameter("sustain");
    reverbParam_ = params.getParameter("reverb");
    portamentoParam_ = params.getParameter("portamento");
    subParam_ = params.getParameter("sub");
    for (int p = 0; p < kNumPanel; ++p)
    {
        panelParams_[size_t(p)] = params.getParameter(kPanelIds[p]);
        pendingPanel_[size_t(p)] = -1;
    }
    lastPanel_.fill(-1);
    for (size_t i = 0; i < sizeof(edit_.b); ++i)
        editMirror_[i].store(pss::rom::kPresets[0].b[i]);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<AudioParameterInt>(ParameterID { "voice", 1 }, "Program", 0, kBankSize * kNumBanks - 1, 0,
        AudioParameterIntAttributes().withStringFromValueFunction([this](int v, int) { return programName(v); })));

    const auto& init = pss::rom::kPresets[0];
    auto addInt = [&](const char* id, const char* name, int lo, int hi, int def)
    { layout.add(std::make_unique<AudioParameterInt>(ParameterID { id, 1 }, name, lo, hi, def)); };
    addInt("attack1", "Attack OP1", 0, 63, Panel::attack(init, 0));
    addInt("attack2", "Attack OP2", 0, 63, Panel::attack(init, 1));
    addInt("decay1", "Decay OP1", 0, 63, Panel::decay(init, 0));
    addInt("decay2", "Decay OP2", 0, 63, Panel::decay(init, 1));
    addInt("freq1", "Frequency OP1", 0, 15, Panel::frequency(init, 0));
    addInt("freq2", "Frequency OP2", 0, 15, Panel::frequency(init, 1));
    addInt("feedback", "Feedback", 0, 7, Panel::feedback(init));
    addInt("modLevel", "Modulation Level", 0, 99, Panel::modLevel(init));
    addInt("totalLevel", "Total Level", 0, 99, Panel::totalLevel(init));

    layout.add(std::make_unique<AudioParameterBool>(ParameterID { "vibrato", 1 }, "Vibrato", vibratoDefault(init)));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID { "sustain", 1 }, "Sustain", sustainDefault(init)));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID { "reverb", 1 }, "Reverb", false));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID { "portamento", 1 }, "Portamento", false));
    // SUB is not on the PSS-480: a sine one or two octaves under each note
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID { "sub", 1 }, "Sub", StringArray { "Off", "-1 oct", "-2 oct" }, 0));
    // the vintage filter module: after the synth, never set by a voice
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID { "filterType", 1 }, "Filter Type",
        StringArray { "Off", "Moog", "TB-303", "SH-101", "Wasp", "MS-20" }, 0));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID { "filterMode", 1 }, "Filter Mode", StringArray { "LPF", "HPF" }, 0));
    {
        // cutoff on a log scale, 20 Hz to 20 kHz
        NormalisableRange<float> range(20.0f, 20000.0f,
            [](float lo, float hi, float x) { return lo * std::pow(hi / lo, x); },
            [](float lo, float hi, float v) { return std::log(v / lo) / std::log(hi / lo); },
            [](float lo, float hi, float v) { return juce::jlimit(lo, hi, v); });
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "filterCutoff", 1 }, "Filter Cutoff", range, 2000.0f,
            AudioParameterFloatAttributes().withLabel("Hz").withStringFromValueFunction([](float v, int)
            { return v < 1000.0f ? String(juce::roundToInt(v)) + " Hz" : String(v / 1000.0f, v < 10000.0f ? 2 : 1) + " kHz"; })));
    }
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "filterResonance", 1 }, "Filter Resonance",
        NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(juce::roundToInt(v * 100.0f)) + "%"; })));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "subLevel", 1 }, "Sub Level",
        NormalisableRange<float>(-24.0f, 6.0f, 0.1f), -6.0f, AudioParameterFloatAttributes().withLabel("dB")));
    addInt("bendRange", "Pitch Bend Range", 0, 12, 12);
    addInt("tuning", "Tuning", -16, 16, 0);
    layout.add(std::make_unique<AudioParameterBool>(ParameterID { "analog", 1 }, "Analog Output Stage", true));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "gain", 1 }, "Output Gain",
        NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel("dB")));
    return layout;
}

int PluginProcessor::panelValue(const pss::VoiceRecord& v, int p)
{
    switch (p)
    {
        case kAttack1: return Panel::attack(v, 0);
        case kAttack2: return Panel::attack(v, 1);
        case kDecay1: return Panel::decay(v, 0);
        case kDecay2: return Panel::decay(v, 1);
        case kFreq1: return Panel::frequency(v, 0);
        case kFreq2: return Panel::frequency(v, 1);
        case kFeedback: return Panel::feedback(v);
        case kModLevel: return Panel::modLevel(v);
        case kTotalLevel: return Panel::totalLevel(v);
        default: return 0;
    }
}

void PluginProcessor::setPanelValue(pss::VoiceRecord& v, int p, int x)
{
    switch (p)
    {
        case kAttack1: Panel::setAttack(v, 0, x); break;
        case kAttack2: Panel::setAttack(v, 1, x); break;
        case kDecay1: Panel::setDecay(v, 0, x); break;
        case kDecay2: Panel::setDecay(v, 1, x); break;
        case kFreq1: Panel::setFrequency(v, 0, x); break;
        case kFreq2: Panel::setFrequency(v, 1, x); break;
        case kFeedback: Panel::setFeedback(v, x); break;
        case kModLevel: Panel::setModLevel(v, x); break;
        case kTotalLevel: Panel::setTotalLevel(v, x); break;
        default: break;
    }
}

void PluginProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine_.prepare(sampleRate);
    engine_.reset();
    filter_.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(engine_.latencySamples() + filter_.latencySamples());
    gain_.reset(sampleRate, 0.02);
    gain_.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(params.getRawParameterValue("gain")->load()));
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

// Called on the audio thread: copy a preset into the edit buffer and queue
// its panel values for the parameters.
bool PluginProcessor::programExists(int program) const
{
    const int bank = program / kBankSize, slot = program % kBankSize;
    if (program < 0 || bank >= kNumBanks)
        return false;
    return bank != kTechnoBank || slot < pss::techno::kCount;
}

pss::VoiceRecord PluginProcessor::programVoice(int program) const
{
    const int bank = program / kBankSize, slot = program % kBankSize;
    if (!programExists(program))
        return pss::voice::initVoice();
    if (bank == kFactoryBank)
        return pss::rom::kPresets[slot];
    if (bank == kTechnoBank)
        return pss::techno::kPresets[slot];
    return userBank.voice(slot);
}

juce::String PluginProcessor::programName(int program) const
{
    const int bank = program / kBankSize, slot = program % kBankSize;
    juce::String name;
    if (!programExists(program))
        name = "-";
    else if (bank == kFactoryBank)
        name = pss::rom::kPresetNames[slot];
    else if (bank == kTechnoBank)
        name = pss::techno::kNames[slot];
    else
        name = userBank.name(slot);
    static const char* const banks[] = { "Factory", "Techno/Electro", "User" };
    return juce::String(banks[juce::jlimit(0, 2, bank)]) + " " + juce::String(slot).paddedLeft('0', 2) + " " + name;
}

int PluginProcessor::programSwitches(int program) const
{
    const int bank = program / kBankSize, slot = program % kBankSize;
    if (!programExists(program) || bank == kFactoryBank)
        return 0;
    if (bank == kTechnoBank)
        return pss::techno::kSwitches[slot];
    return userBank.switches(slot);
}

int PluginProcessor::currentProgramIndex() const
{
    return paramInt(voiceParam_);
}

void PluginProcessor::selectProgram(int program)
{
    if (programExists(program))
        voiceParam_->setValueNotifyingHost(voiceParam_->convertTo0to1(float(program)));
}

void PluginProcessor::followMovedProgram(int program)
{
    followProgram_ = program;
    selectProgram(program);
}

void PluginProcessor::saveToUser(int slot, const juce::String& name)
{
    auto v = currentVoice();
    pss::voice::setField(v, pss::voice::kVibSus, 7, 1, paramInt(vibratoParam_));
    pss::voice::setField(v, pss::voice::kVibSus, 6, 1, paramInt(sustainParam_));
    userBank.store(slot, name, v, paramInt(reverbParam_) | (paramInt(portamentoParam_) << 1) | (paramInt(subParam_) << 2));
    const int program = kUserBank * kBankSize + slot;
    if (currentProgramIndex() == program)
        reloadVoice_ = true; // same slot: reload it so the stored version is what plays
    selectProgram(program);
}

void PluginProcessor::loadVoice(int index)
{
    edit_ = programVoice(index);
    engine_.firmware().setVoice(edit_);
    for (int p = 0; p < kNumPanel; ++p)
        pendingPanel_[size_t(p)] = panelValue(edit_, p);

    const bool vib = vibratoDefault(edit_), sus = sustainDefault(edit_);
    engine_.firmware().setVibrato(vib);
    engine_.firmware().setSustain(sus);
    pendingVibrato_ = vib ? 1 : 0;
    pendingSustain_ = sus ? 1 : 0;

    const int sw = programSwitches(index);
    engine_.firmware().setReverb((sw & 1) != 0);
    engine_.firmware().setPortamento((sw & 2) != 0);
    pendingReverb_ = sw & 1;
    pendingPortamento_ = (sw >> 1) & 1;
    engine_.setSub((sw >> 2) & 3);
    pendingSub_ = (sw >> 2) & 3;
    triggerAsyncUpdate();
}

void PluginProcessor::applyVoice(const pss::VoiceRecord& v)
{
    const auto current = currentVoice();
    for (int b = 0; b < int(sizeof(v.b)); ++b)
        if (v.b[b] != current.b[b])
            pushVoiceEdit(b, v.b[b]);
    // the panel owns some fields; move its parameters along so they agree
    for (int p = 0; p < kNumPanel; ++p)
        panelParams_[size_t(p)]->setValueNotifyingHost(panelParams_[size_t(p)]->convertTo0to1(float(panelValue(v, p))));
}

void PluginProcessor::randomize()
{
    auto& rnd = juce::Random::getSystemRandom();
    const int pool = pss::rom::kNumPresets + pss::techno::kCount;
    auto v = currentVoice();
    for (int b : { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 19, 20, 21 })
    {
        const int pick = rnd.nextInt(pool);
        const auto& src = pick < pss::rom::kNumPresets ? pss::rom::kPresets[pick] : pss::techno::kPresets[pick - pss::rom::kNumPresets];
        v.b[b] = src.b[b];
    }
    // keep it audible and not much louder than the presets
    using namespace pss::voice;
    setField(v, kCarRksAr, 0, 6, juce::jmax(28, field(v, kCarRksAr, 0, 6)));
    setField(v, kCarTl, 0, 7, juce::jlimit(8, 24, field(v, kCarTl, 0, 7)));
    applyVoice(v);
}

void PluginProcessor::syncParameters()
{
    {
        const juce::SpinLock::ScopedTryLockType lock(stateLock_);
        if (lock.isLocked() && stateRestored_)
        {
            stateRestored_ = false;
            edit_ = restoredEdit_;
            engine_.firmware().setVoice(edit_);
            lastVoice_ = paramInt(voiceParam_);
            for (int p = 0; p < kNumPanel; ++p)
                lastPanel_[size_t(p)] = paramInt(panelParams_[size_t(p)]);
            lastVibrato_ = lastSustain_ = lastReverb_ = lastPortamento_ = lastBend_ = lastAnalog_ = -1;
            lastTuning_ = 999;
        }
    }

    const int v = paramInt(voiceParam_);
    // after a MOVE UP/DOWN the parameter catches up with the moved voice; until
    // then keep playing what we have
    const int follow = followProgram_.load();
    const bool holdVoice = follow >= 0 && v != follow;
    if (follow >= 0 && v == follow)
    {
        lastVoice_ = v;
        followProgram_ = -1;
    }
    if (!holdVoice && (v != lastVoice_ || reloadVoice_.exchange(false)))
    {
        lastVoice_ = v;
        loadVoice(v);
        // the panel and switch parameters still hold the old voice's values;
        // treat those as seen so they are not applied to the new voice
        for (int p = 0; p < kNumPanel; ++p)
            lastPanel_[size_t(p)] = paramInt(panelParams_[size_t(p)]);
        lastVibrato_ = paramInt(vibratoParam_);
        lastSustain_ = paramInt(sustainParam_);
        lastReverb_ = paramInt(reverbParam_);
        lastPortamento_ = paramInt(portamentoParam_);
        lastSub_ = paramInt(subParam_);
    }

    bool dirty = false;
    for (int p = 0; p < kNumPanel; ++p)
    {
        const int x = paramInt(panelParams_[size_t(p)]);
        if (x != lastPanel_[size_t(p)])
        {
            lastPanel_[size_t(p)] = x;
            setPanelValue(edit_, p, x);
            dirty = true;
        }
    }
    // byte edits from the deep edit page
    editFifo_.read(editFifo_.getNumReady()).forEach([&](int i)
    {
        const auto [index, value] = editQueue_[size_t(i)];
        if (index < sizeof(edit_.b))
        {
            edit_.b[index] = value;
            dirty = true;
        }
    });
    if (dirty)
        engine_.firmware().setVoice(edit_);
    for (size_t i = 0; i < sizeof(edit_.b); ++i)
        editMirror_[i].store(edit_.b[i], std::memory_order_relaxed);

    auto& fw = engine_.firmware();
    if (const int x = paramInt(vibratoParam_); x != lastVibrato_)
        fw.setVibrato((lastVibrato_ = x) != 0);
    if (const int x = paramInt(sustainParam_); x != lastSustain_)
        fw.setSustain((lastSustain_ = x) != 0);
    if (const int x = paramInt(params.getParameter("reverb")); x != lastReverb_)
        fw.setReverb((lastReverb_ = x) != 0);
    if (const int x = paramInt(params.getParameter("portamento")); x != lastPortamento_)
        fw.setPortamento((lastPortamento_ = x) != 0);
    if (const int x = paramInt(subParam_); x != lastSub_)
        engine_.setSub(lastSub_ = x);
    engine_.setSubLevel(juce::Decibels::decibelsToGain(params.getRawParameterValue("subLevel")->load()));
    if (const int x = paramInt(params.getParameter("bendRange")); x != lastBend_)
        fw.setBendRange(lastBend_ = x);
    if (const int x = paramInt(params.getParameter("tuning")); x != lastTuning_)
        fw.setTuning(lastTuning_ = x);
    if (const int x = paramInt(params.getParameter("analog")); x != lastAnalog_)
        engine_.setAnalogStage((lastAnalog_ = x) != 0);

    gain_.setTargetValue(juce::Decibels::decibelsToGain(params.getRawParameterValue("gain")->load()));
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    syncParameters();

    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    buffer.clear();
    float* out = buffer.getWritePointer(0);

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit(0, n, meta.samplePosition);
        if (t > pos)
        {
            engine_.render(out + pos, t - pos);
            pos = t;
        }
        const auto msg = meta.getMessage();
        if (msg.isProgramChange())
        {
            // program change picks a slot in the bank that is playing now
            const int program = (lastVoice_ / kBankSize) * kBankSize + msg.getProgramChangeNumber();
            if (msg.getProgramChangeNumber() < kBankSize && programExists(program))
            {
                loadVoice(program);
                lastVoice_ = program;
                pendingVoice_ = program;
            }
        }
        else if (meta.numBytes <= 3 && meta.numBytes >= 2 && (meta.data[0] & 0xF0) >= 0x80 && (meta.data[0] & 0xF0) <= 0xE0)
        {
            engine_.handleMidi(meta.data[0], meta.data[1], meta.numBytes == 3 ? meta.data[2] : 0);
        }
    }
    if (pos < n)
        engine_.render(out + pos, n - pos);

    // makeup gain, the vintage filter module, VOLUME, then a soft knee from
    // -3 dBFS so big chords round off instead of clipping hard
    const float makeup = juce::Decibels::decibelsToGain(float(kMakeupDb));
    for (int i = 0; i < n; ++i)
        out[i] *= makeup;
    filter_.setParameters(paramInt(params.getParameter("filterType")), paramInt(params.getParameter("filterMode")) == 1,
                          params.getRawParameterValue("filterCutoff")->load(), params.getRawParameterValue("filterResonance")->load());
    filter_.process(out, n);
    for (int i = 0; i < n; ++i)
    {
        float x = out[i] * gain_.getNextValue();
        const float a = std::abs(x);
        if (a > 0.7f)
            x = std::copysign(0.7f + 0.3f * std::tanh((a - 0.7f) / 0.3f), x);
        out[i] = x;
    }
    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom(ch, 0, buffer, 0, 0, n);
}

void PluginProcessor::handleAsyncUpdate()
{
    auto push = [](juce::RangedAudioParameter* p, int value)
    {
        if (value >= 0)
            p->setValueNotifyingHost(p->convertTo0to1(float(value)));
    };
    push(voiceParam_, pendingVoice_.exchange(-1));
    for (int p = 0; p < kNumPanel; ++p)
        push(panelParams_[size_t(p)], pendingPanel_[size_t(p)].exchange(-1));
    push(vibratoParam_, pendingVibrato_.exchange(-1));
    push(sustainParam_, pendingSustain_.exchange(-1));
    push(reverbParam_, pendingReverb_.exchange(-1));
    push(portamentoParam_, pendingPortamento_.exchange(-1));
    push(subParam_, pendingSub_.exchange(-1));
}

int PluginProcessor::getCurrentProgram()
{
    return paramInt(voiceParam_);
}

void PluginProcessor::setCurrentProgram(int index)
{
    selectProgram(index);
}

const juce::String PluginProcessor::getProgramName(int index)
{
    return programName(index);
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    state.setProperty("editBuffer", juce::String::toHexString(edit_.b, int(sizeof(edit_.b)), 0), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void PluginProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr || !xml->hasTagName(params.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml(*xml);

    pss::VoiceRecord restored = pss::rom::kPresets[0];
    juce::MemoryBlock bytes;
    bytes.loadFromHexString(tree.getProperty("editBuffer").toString());
    if (bytes.getSize() == sizeof(restored.b))
        std::memcpy(restored.b, bytes.getData(), sizeof(restored.b));

    params.replaceState(tree);
    const juce::SpinLock::ScopedLockType lock(stateLock_);
    restoredEdit_ = restored;
    stateRestored_ = true;
    for (size_t i = 0; i < sizeof(restored.b); ++i)
        editMirror_[i].store(restored.b[i]);
}

void PluginProcessor::pushVoiceEdit(int index, uint8_t value)
{
    editFifo_.write(1).forEach([&](int i) { editQueue_[size_t(i)] = { uint8_t(index), value }; });
    editMirror_[size_t(index)].store(value, std::memory_order_relaxed); // show it right away
}

pss::VoiceRecord PluginProcessor::currentVoice() const
{
    pss::VoiceRecord v {};
    for (size_t i = 0; i < sizeof(v.b); ++i)
        v.b[i] = editMirror_[i].load(std::memory_order_relaxed);
    return v;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}

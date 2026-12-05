#include "PluginProcessor.h"

#include "PluginEditor.h"
#include "Voice.h"

namespace
{
using pss::voice::Panel;

juce::String presetLabel(int index)
{
    return juce::String(index).paddedLeft('0', 2) + " " + pss::rom::kPresetNames[index];
}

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

    StringArray names;
    for (int i = 0; i < pss::rom::kNumPresets; ++i)
        names.add(presetLabel(i));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID { "voice", 1 }, "Voice", names, 0));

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
    addInt("bendRange", "Pitch Bend Range", 0, 12, 12);
    addInt("tuning", "Tuning", -16, 16, 0);
    layout.add(std::make_unique<AudioParameterBool>(ParameterID { "analog", 1 }, "Analog Output Stage", true));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID { "gain", 1 }, "Output Gain",
        NormalisableRange<float>(-24.0f, 18.0f, 0.1f), 6.0f, AudioParameterFloatAttributes().withLabel("dB")));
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

void PluginProcessor::prepareToPlay(double sampleRate, int)
{
    engine_.prepare(sampleRate);
    engine_.reset();
    setLatencySamples(engine_.latencySamples());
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
void PluginProcessor::loadVoice(int index)
{
    edit_ = pss::rom::kPresets[index];
    engine_.firmware().setVoice(edit_);
    for (int p = 0; p < kNumPanel; ++p)
        pendingPanel_[size_t(p)] = panelValue(edit_, p);

    const bool vib = vibratoDefault(edit_), sus = sustainDefault(edit_);
    engine_.firmware().setVibrato(vib);
    engine_.firmware().setSustain(sus);
    pendingVibrato_ = vib ? 1 : 0;
    pendingSustain_ = sus ? 1 : 0;
    triggerAsyncUpdate();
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
    if (v != lastVoice_)
    {
        lastVoice_ = v;
        loadVoice(v);
        // the panel and switch parameters still hold the old voice's values;
        // treat those as seen so they are not applied to the new voice
        for (int p = 0; p < kNumPanel; ++p)
            lastPanel_[size_t(p)] = paramInt(panelParams_[size_t(p)]);
        lastVibrato_ = paramInt(vibratoParam_);
        lastSustain_ = paramInt(sustainParam_);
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
            const int pc = msg.getProgramChangeNumber();
            if (pc < pss::rom::kNumPresets)
            {
                loadVoice(pc);
                lastVoice_ = pc;
                pendingVoice_ = pc;
            }
        }
        else if (meta.numBytes <= 3 && meta.numBytes >= 2 && (meta.data[0] & 0xF0) >= 0x80 && (meta.data[0] & 0xF0) <= 0xE0)
        {
            engine_.handleMidi(meta.data[0], meta.data[1], meta.numBytes == 3 ? meta.data[2] : 0);
        }
    }
    if (pos < n)
        engine_.render(out + pos, n - pos);

    for (int i = 0; i < n; ++i)
        out[i] *= gain_.getNextValue();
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
}

int PluginProcessor::getCurrentProgram()
{
    return paramInt(voiceParam_);
}

void PluginProcessor::setCurrentProgram(int index)
{
    if (index >= 0 && index < pss::rom::kNumPresets)
        voiceParam_->setValueNotifyingHost(voiceParam_->convertTo0to1(float(index)));
}

const juce::String PluginProcessor::getProgramName(int index)
{
    return (index >= 0 && index < pss::rom::kNumPresets) ? presetLabel(index) : juce::String();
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

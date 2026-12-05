#include "UserBank.h"

#include "Voice.h"

UserBank::UserBank()
{
    for (int i = 0; i < kSlots; ++i)
    {
        names_[size_t(i)] = kInitName;
        voices_[size_t(i)] = pss::voice::initVoice();
    }
    reload();
}

juce::File UserBank::file()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    dir = dir.getChildFile("Application Support"); // JUCE gives ~/Library on macOS
#endif
    return dir.getChildFile("Lloyd Stellar")
        .getChildFile("Thrift Store FM")
        .getChildFile("User Bank.json");
}

juce::String UserBank::cleanName(const juce::String& name)
{
    auto s = name.trim().toUpperCase().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_.#/+&()!");
    return s.isEmpty() ? kInitName : s.substring(0, 16);
}

juce::String UserBank::name(int slot) const
{
    const juce::SpinLock::ScopedLockType lock(lock_);
    return names_[size_t(juce::jlimit(0, kSlots - 1, slot))];
}

pss::VoiceRecord UserBank::voice(int slot) const
{
    const juce::SpinLock::ScopedLockType lock(lock_);
    return voices_[size_t(juce::jlimit(0, kSlots - 1, slot))];
}

int UserBank::switches(int slot) const
{
    const juce::SpinLock::ScopedLockType lock(lock_);
    return switches_[size_t(juce::jlimit(0, kSlots - 1, slot))];
}

bool UserBank::isInit(int slot) const
{
    return name(slot) == kInitName;
}

int UserBank::firstInit() const
{
    for (int i = 0; i < kSlots; ++i)
        if (isInit(i))
            return i;
    return -1;
}

void UserBank::reload()
{
    const auto json = juce::JSON::parse(file());
    if (auto* slots = json["slots"].getArray())
    {
        const juce::SpinLock::ScopedLockType lock(lock_);
        for (int i = 0; i < juce::jmin(kSlots, slots->size()); ++i)
        {
            const auto& s = (*slots)[i];
            juce::MemoryBlock bytes;
            bytes.loadFromHexString(s["voice"].toString());
            if (bytes.getSize() != sizeof(pss::VoiceRecord::b))
                continue;
            names_[size_t(i)] = cleanName(s["name"].toString());
            switches_[size_t(i)] = (bool(s["reverb"]) ? 1 : 0) | (bool(s["portamento"]) ? 2 : 0) | (juce::jlimit(0, 2, int(s["sub"])) << 2);
            std::memcpy(voices_[size_t(i)].b, bytes.getData(), sizeof(pss::VoiceRecord::b));
        }
    }
    ++version_;
}

void UserBank::save()
{
    juce::Array<juce::var> slots;
    {
        const juce::SpinLock::ScopedLockType lock(lock_);
        for (int i = 0; i < kSlots; ++i)
        {
            auto* s = new juce::DynamicObject();
            s->setProperty("name", names_[size_t(i)]);
            s->setProperty("voice", juce::String::toHexString(voices_[size_t(i)].b, int(sizeof(pss::VoiceRecord::b)), 0));
            s->setProperty("reverb", (switches_[size_t(i)] & 1) != 0);
            s->setProperty("portamento", (switches_[size_t(i)] & 2) != 0);
            s->setProperty("sub", (switches_[size_t(i)] >> 2) & 3);
            slots.add(juce::var(s));
        }
    }
    auto* root = new juce::DynamicObject();
    root->setProperty("format", "Thrift Store FM user bank");
    root->setProperty("version", 1);
    root->setProperty("slots", slots);
    const auto f = file();
    f.getParentDirectory().createDirectory();
    f.replaceWithText(juce::JSON::toString(juce::var(root)));
    ++version_;
}

void UserBank::store(int slot, const juce::String& name, const pss::VoiceRecord& v, int switches)
{
    reload();
    {
        const juce::SpinLock::ScopedLockType lock(lock_);
        names_[size_t(slot)] = cleanName(name);
        voices_[size_t(slot)] = v;
        switches_[size_t(slot)] = switches;
    }
    save();
}

void UserBank::rename(int slot, const juce::String& name)
{
    reload();
    {
        const juce::SpinLock::ScopedLockType lock(lock_);
        names_[size_t(slot)] = cleanName(name);
    }
    save();
}

void UserBank::clear(int slot)
{
    reload();
    {
        const juce::SpinLock::ScopedLockType lock(lock_);
        names_[size_t(slot)] = kInitName;
        voices_[size_t(slot)] = pss::voice::initVoice();
        switches_[size_t(slot)] = 0;
    }
    save();
}

int UserBank::move(int slot, int delta)
{
    const int to = slot + delta;
    if (to < 0 || to >= kSlots)
        return slot;
    reload();
    {
        const juce::SpinLock::ScopedLockType lock(lock_);
        std::swap(names_[size_t(slot)], names_[size_t(to)]);
        std::swap(voices_[size_t(slot)], voices_[size_t(to)]);
        std::swap(switches_[size_t(slot)], switches_[size_t(to)]);
    }
    save();
    return to;
}

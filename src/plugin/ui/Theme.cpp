#include "Theme.h"

#include "BinaryData.h"

namespace theme
{
const char* asset(const char* fileName, int& size)
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        if (juce::String(BinaryData::originalFilenames[i]) == fileName)
            return BinaryData::getNamedResource(BinaryData::namedResourceList[i], size);
    size = 0;
    jassertfalse;
    return nullptr;
}

juce::Image image(const char* fileName)
{
    int size = 0;
    const char* data = asset(fileName, size);
    return data != nullptr ? juce::ImageCache::getFromMemory(data, size) : juce::Image();
}

static juce::Typeface::Ptr load(const char* fileName)
{
    int size = 0;
    const char* data = asset(fileName, size);
    return juce::Typeface::createSystemTypefaceFor(data, size_t(size));
}

Fonts::Fonts()
    : condensedMedium(load("BarlowCondensed-Medium.ttf")),
      condensedSemi(load("BarlowCondensed-SemiBold.ttf")),
      condensedBold(load("BarlowCondensed-Bold.ttf")),
      regular(load("Barlow-Regular.ttf"))
{
}

Fonts& Fonts::get()
{
    static Fonts fonts;
    return fonts;
}

juce::Font Fonts::panel(float height, bool bold) const
{
    return juce::Font(juce::FontOptions(bold ? condensedBold : condensedMedium).withHeight(height));
}

juce::Font Fonts::panelSemi(float height) const
{
    return juce::Font(juce::FontOptions(condensedSemi).withHeight(height));
}

juce::Font Fonts::body(float height) const
{
    return juce::Font(juce::FontOptions(regular).withHeight(height));
}
} // namespace theme

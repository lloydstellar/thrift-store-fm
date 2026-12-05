#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Colours and type of the Thrift Store FM editor. The palette comes from the
// logo: its near-black ground, its blue for everything you can operate or
// that is switched on, and its orange for "the current one".
namespace theme
{
inline const juce::Colour ground { 0xff08090e };
inline const juce::Colour step1 { 0xff0e1017 };
inline const juce::Colour step2 { 0xff141721 };
inline const juce::Colour step3 { 0xff1c202c };
inline const juce::Colour rule { 0xff272c3b };
inline const juce::Colour text { 0xffe8ebf3 };
inline const juce::Colour textDim { 0xff949bb0 };
inline const juce::Colour textFaint { 0xff6b7287 };
inline const juce::Colour chartText { 0xffc9cedc };
inline const juce::Colour blue { 0xff0077f5 };
inline const juce::Colour blueText { 0xff4aa0ff };
inline const juce::Colour orange { 0xffcf731f };
inline const juce::Colour led { 0xffff4b2b };
inline const juce::Colour ledOff { 0xff1f0e0c };
inline const juce::Colour warn { 0xfff0b13a };
inline const juce::Colour egModulator { 0xffaab2c6 };

// Barlow Condensed for panel lettering, Barlow for small running text.
struct Fonts
{
    static Fonts& get();
    juce::Font panel(float height, bool bold = false) const;
    juce::Font panelSemi(float height) const;
    juce::Font body(float height) const;
    juce::Typeface::Ptr panelTypeface() const { return condensedMedium; }

private:
    Fonts();
    juce::Typeface::Ptr condensedMedium, condensedSemi, condensedBold, regular;
};

// BinaryData lookup by original file name (assets/..., fonts/...).
const char* asset(const char* fileName, int& size);
juce::Image image(const char* fileName);
} // namespace theme

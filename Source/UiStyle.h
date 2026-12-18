#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>

// The look shared by the picture and the controls
namespace ui
{
    const juce::Colour back { 0xff0d0e11 }, card { 0xff16181d }, raised { 0xff22252c }, line { 0x14ffffff },
                       ink { 0xfff4f5f7 }, dim { 0xffa0a4af }, track { 0xff343843 }, good { 0xff6fdc8c }, warn { 0xffffc04d }, bad { 0xffff6a5e };

    inline juce::Font font (float size, bool semibold = false)
    {
        static const auto medium = juce::Typeface::createSystemTypefaceFor (BinaryData::UiMedium_ttf, BinaryData::UiMedium_ttfSize);
        static const auto semi   = juce::Typeface::createSystemTypefaceFor (BinaryData::UiSemi_ttf, BinaryData::UiSemi_ttfSize);
       #if JUCE_MAJOR_VERSION >= 8
        return juce::Font (juce::FontOptions (semibold ? semi : medium).withHeight (size));
       #else
        return juce::Font (semibold ? semi : medium).withHeight (size);
       #endif
    }
    inline float textWidth (const juce::Font& f, const juce::String& text)
    {
       #if JUCE_MAJOR_VERSION >= 8
        return juce::GlyphArrangement::getStringWidth (f, text);
       #else
        return f.getStringWidthFloat (text);
       #endif
    }
    inline juce::Colour on (juce::Colour c) { return c.getPerceivedBrightness() > 0.5f ? juce::Colour (0xff0d0e11) : juce::Colours::white; }
}

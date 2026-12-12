#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace auralis
{
namespace Colours
{
    inline const juce::Colour background  { 0xff101317 };
    inline const juce::Colour panel       { 0xff191e24 };
    inline const juce::Colour panelRaised { 0xff202730 };
    inline const juce::Colour border      { 0xff303944 };
    inline const juce::Colour text        { 0xffeef1f4 };
    inline const juce::Colour muted       { 0xff9aa5b1 };
    inline const juce::Colour gold        { 0xffc9ab70 };
    inline const juce::Colour aqua        { 0xff66c6c0 };
    inline const juce::Colour danger      { 0xffe17b78 };
}

class AuralisLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AuralisLookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};
}

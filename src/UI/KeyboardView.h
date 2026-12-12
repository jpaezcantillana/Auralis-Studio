#pragma once
#include "../Audio/AudioEngine.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace auralis
{
class KeyboardView final : public juce::Component
{
public:
    explicit KeyboardView (AudioEngine& engine);
    ~KeyboardView() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    int noteAt (juce::Point<float> position) const;
    bool isBlack (int midiNote) const noexcept;
    void setPressedNote (int note);
    int whiteKeyIndexForNote (int note) const;

    AudioEngine& audio;
    static constexpr int firstNote = 36;
    static constexpr int lastNote = 96;
    int pressedNote = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KeyboardView)
};
}

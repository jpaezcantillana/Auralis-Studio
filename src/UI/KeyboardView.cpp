#include "KeyboardView.h"
#include "Theme.h"

namespace auralis
{
KeyboardView::KeyboardView (AudioEngine& engine) : audio (engine)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

KeyboardView::~KeyboardView()
{
    if (pressedNote >= 0)
        audio.noteOff (pressedNote);
}

bool KeyboardView::isBlack (int midiNote) const noexcept
{
    const int pitch = midiNote % 12;
    return pitch == 1 || pitch == 3 || pitch == 6 || pitch == 8 || pitch == 10;
}

int KeyboardView::whiteKeyIndexForNote (int note) const
{
    int index = 0;
    for (int n = firstNote; n < note; ++n)
        if (! isBlack (n)) ++index;
    return index;
}

void KeyboardView::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour (Colours::panelRaised);
    g.fillRoundedRectangle (area, 10.0f);

    int whiteCount = 0;
    for (int note = firstNote; note <= lastNote; ++note)
        if (! isBlack (note)) ++whiteCount;

    const float whiteWidth = area.getWidth() / static_cast<float> (whiteCount);
    const float keyHeight = area.getHeight();

    // White keys first.
    int whiteIndex = 0;
    for (int note = firstNote; note <= lastNote; ++note)
    {
        if (isBlack (note)) continue;
        auto key = juce::Rectangle<float> (whiteIndex * whiteWidth, 0.0f, whiteWidth, keyHeight);
        const bool active = note == pressedNote || audio.isMidiNoteActive (note);
        g.setColour (active ? Colours::gold.withAlpha (0.55f) : juce::Colour (0xfff0eee7));
        g.fillRoundedRectangle (key.reduced (0.8f, 0.8f), 3.0f);
        g.setColour (juce::Colour (0xffaeb4bb));
        g.drawRoundedRectangle (key.reduced (0.8f, 0.8f), 3.0f, 0.8f);
        if (note % 12 == 0)
        {
            g.setColour (juce::Colour (0xff636c76));
            g.setFont (10.0f);
            g.drawText ("C" + juce::String (note / 12 - 1), key.toNearestInt().reduced (2, 0).withHeight (16),
                        juce::Justification::centredBottom, false);
        }
        ++whiteIndex;
    }

    // Black keys on top, aligned on the boundaries of adjacent white keys.
    const float blackWidth = whiteWidth * 0.62f;
    const float blackHeight = keyHeight * 0.62f;
    for (int note = firstNote; note <= lastNote; ++note)
    {
        if (! isBlack (note)) continue;
        const int precedingWhites = whiteKeyIndexForNote (note);
        const float x = precedingWhites * whiteWidth - blackWidth * 0.5f;
        auto key = juce::Rectangle<float> (x, 0.0f, blackWidth, blackHeight);
        const bool active = note == pressedNote || audio.isMidiNoteActive (note);
        g.setColour (active ? Colours::gold : juce::Colour (0xff22272d));
        g.fillRoundedRectangle (key, 3.5f);
        g.setColour (juce::Colour (0xff080a0d).withAlpha (0.8f));
        g.drawRoundedRectangle (key, 3.5f, 0.8f);
    }
}

int KeyboardView::noteAt (juce::Point<float> position) const
{
    int whiteCount = 0;
    for (int note = firstNote; note <= lastNote; ++note)
        if (! isBlack (note)) ++whiteCount;
    const float whiteWidth = getWidth() / static_cast<float> (whiteCount);
    const float blackWidth = whiteWidth * 0.62f;
    const float blackHeight = getHeight() * 0.62f;

    for (int note = firstNote; note <= lastNote; ++note)
    {
        if (! isBlack (note)) continue;
        const int precedingWhites = whiteKeyIndexForNote (note);
        const float x = precedingWhites * whiteWidth - blackWidth * 0.5f;
        if (juce::Rectangle<float> (x, 0.0f, blackWidth, blackHeight).contains (position))
            return note;
    }

    const int whiteIndex = juce::jlimit (0, whiteCount - 1, static_cast<int> (position.x / whiteWidth));
    int current = 0;
    for (int note = firstNote; note <= lastNote; ++note)
    {
        if (isBlack (note)) continue;
        if (current == whiteIndex) return note;
        ++current;
    }
    return lastNote;
}

void KeyboardView::setPressedNote (int note)
{
    if (note == pressedNote) return;
    if (pressedNote >= 0) audio.noteOff (pressedNote);
    pressedNote = note;
    if (pressedNote >= 0) audio.noteOn (pressedNote, 100);
    repaint();
}

void KeyboardView::mouseDown (const juce::MouseEvent& event)
{
    setPressedNote (noteAt (event.position));
}

void KeyboardView::mouseDrag (const juce::MouseEvent& event)
{
    if (event.position.x >= 0.0f && event.position.x <= getWidth()
        && event.position.y >= 0.0f && event.position.y <= getHeight())
        setPressedNote (noteAt (event.position));
}

void KeyboardView::mouseUp (const juce::MouseEvent&)
{
    setPressedNote (-1);
}

void KeyboardView::mouseExit (const juce::MouseEvent&)
{
    // A drag may leave the component; mouseUp will still release the note.
}
}

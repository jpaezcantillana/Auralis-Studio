#include "Theme.h"

namespace auralis
{
AuralisLookAndFeel::AuralisLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, Colours::background);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::TextButton::textColourOffId, Colours::text);
    setColour (juce::TextButton::textColourOnId, Colours::background);
    setColour (juce::ComboBox::backgroundColourId, Colours::panelRaised);
    setColour (juce::ComboBox::textColourId, Colours::text);
    setColour (juce::ComboBox::outlineColourId, Colours::border);
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxBackgroundColourId, Colours::panelRaised);
    setColour (juce::Slider::thumbColourId, Colours::gold);
    setColour (juce::Slider::trackColourId, Colours::gold.withAlpha (0.65f));
}

void AuralisLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto colour = backgroundColour;
    if (down) colour = colour.brighter (0.15f);
    else if (highlighted) colour = colour.brighter (0.08f);
    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 8.0f);
    if (! button.getToggleState())
    {
        g.setColour (Colours::border.withAlpha (0.8f));
        g.drawRoundedRectangle (bounds, 8.0f, 1.0f);
    }
}

void AuralisLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                         bool, bool)
{
    const auto font = juce::Font (juce::FontOptions (14.0f, juce::Font::plain));
    g.setFont (font);
    g.setColour (button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                           : juce::TextButton::textColourOffId));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (8, 0),
                      juce::Justification::centred, 1);
}
}

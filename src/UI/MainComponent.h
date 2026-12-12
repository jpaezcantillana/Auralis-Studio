#pragma once

#include "../Audio/AudioEngine.h"
#include "../Library/SoundFontLibrary.h"
#include "../Presets/PresetStore.h"
#include "KeyboardView.h"
#include "Theme.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>

namespace auralis
{
class MainComponent final : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;

private:
    friend class SoundFontLoadJob;
    enum class Page { overview, library, mixer, settings };
    void timerCallback() override;
    void showPage (Page page);
    void refreshMidiDevices();
    void refreshSoundFontList();
    void chooseSoundFont();
    void loadSelectedSoundFont();
    void handleSoundFontLoadResult (const juce::File& file, bool success, const juce::String& error);
    void setGraphicsRenderer (int selection);
    void styleLabel (juce::Label& label, float fontSize, bool bold = false);
    void drawCard (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& heading) const;
    juce::Rectangle<int> getContentBounds() const;

    AudioEngine audio;
    SoundFontLibrary soundFonts;
    PresetStore presets;
    AuralisLookAndFeel lookAndFeel;
    KeyboardView keyboard;

    Page currentPage = Page::overview;
    juce::TextButton homeButton { "Overview" }, libraryButton { "Sound Library" },
                     mixerButton { "Mixer" }, settingsButton { "Settings" };
    juce::TextButton addSoundFontButton { "Add SoundFont" }, loadSoundFontButton { "Load selected" },
                     panicButton { "PANIC / STOP" };
    juce::ComboBox instrumentCombo, soundFontCombo, midiCombo, rendererCombo;
    juce::Slider masterVolume, reverbSlider, chorusSlider;
    juce::Label titleLabel, subtitleLabel, midiStateLabel, audioStateLabel, instrumentInfoLabel,
                soundFontInfoLabel, noteInfoLabel, volumeValueLabel, mixerInfoLabel,
                libraryHintLabel, settingsHintLabel, midiLabel, rendererLabel, reverbLabel, chorusLabel;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> audioDeviceSelector;
    juce::StringArray midiIdentifiers;
    std::unique_ptr<juce::FileChooser> fileChooser;
    bool initializedRenderer = false;
    bool soundFontLoading = false;
    int lastKeyboardStateVersion = -1;
    juce::ThreadPool soundFontLoader { 1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
}

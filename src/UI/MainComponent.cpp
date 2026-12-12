#include "MainComponent.h"
#include <algorithm>
#include <utility>

namespace auralis
{
namespace
{
constexpr int sidebarWidth = 190;
constexpr int topBarHeight = 76;

juce::String noteName (int note)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (note < 0) return "—";
    return juce::String (names[note % 12]) + juce::String (note / 12 - 1);
}

void addComboPresetItems (juce::ComboBox& combo, const juce::Array<InstrumentPreset>& presets)
{
    int id = 1;
    for (const auto& preset : presets)
        combo.addItem (preset.name, id++);
}
}

class SoundFontLoadJob final : public juce::ThreadPoolJob
{
public:
    SoundFontLoadJob (MainComponent& component, AudioEngine& engine, juce::File soundFont)
        : juce::ThreadPoolJob ("Auralis SoundFont Loader"), owner (&component), audio (engine), file (std::move (soundFont))
    {
    }

    JobStatus runJob() override
    {
        juce::String error;
        const bool success = audio.loadSoundFont (file, error);
        const auto completedFile = file;
        juce::Component::SafePointer<MainComponent> safeOwner = owner;
        juce::MessageManager::callAsync ([safeOwner, completedFile, success, error]
        {
            if (safeOwner != nullptr)
                safeOwner->handleSoundFontLoadResult (completedFile, success, error);
        });
        return jobHasFinished;
    }

private:
    juce::Component::SafePointer<MainComponent> owner;
    AudioEngine& audio;
    juce::File file;
};

MainComponent::MainComponent()
    : keyboard (audio)
{
    setLookAndFeel (&lookAndFeel);
    setSize (1280, 820);

    titleLabel.setText ("AURALIS STUDIO", juce::dontSendNotification);
    styleLabel (titleLabel, 20.0f, true);
    subtitleLabel.setText ("VIRTUAL INSTRUMENT ENGINE", juce::dontSendNotification);
    subtitleLabel.setColour (juce::Label::textColourId, Colours::muted);
    styleLabel (subtitleLabel, 9.5f, true);

    midiStateLabel.setText ("MIDI  ·  Searching", juce::dontSendNotification);
    audioStateLabel.setText ("AUDIO  ·  Initializing", juce::dontSendNotification);
    noteInfoLabel.setText ("No MIDI notes received yet", juce::dontSendNotification);
    instrumentInfoLabel.setText ("A sampled piano is recommended for a natural acoustic sound.", juce::dontSendNotification);
    soundFontInfoLabel.setText ("No SoundFont loaded · internal test synth active", juce::dontSendNotification);
    libraryHintLabel.setText ("Add a licensed SF2 or SF3 SoundFont. Auralis does not include proprietary Yamaha samples.", juce::dontSendNotification);
    settingsHintLabel.setText ("For playing, start with 48 kHz and a 128- or 256-sample buffer. Lower buffers reduce latency but need more CPU headroom.", juce::dontSendNotification);
    mixerInfoLabel.setText ("Reverb and chorus controls are active when FluidSynth and a SoundFont are loaded.", juce::dontSendNotification);

    for (auto* label : { &midiStateLabel, &audioStateLabel, &noteInfoLabel, &instrumentInfoLabel,
                         &soundFontInfoLabel, &libraryHintLabel, &settingsHintLabel, &mixerInfoLabel,
                         &volumeValueLabel, &midiLabel, &rendererLabel, &reverbLabel, &chorusLabel })
    {
        label->setColour (juce::Label::textColourId, Colours::muted);
        styleLabel (*label, 12.0f);
    }
    libraryHintLabel.setJustificationType (juce::Justification::topLeft);
    settingsHintLabel.setJustificationType (juce::Justification::topLeft);

    for (auto* button : { &homeButton, &libraryButton, &mixerButton, &settingsButton,
                          &addSoundFontButton, &loadSoundFontButton })
    {
        button->setColour (juce::TextButton::buttonColourId, Colours::panelRaised);
        button->setColour (juce::TextButton::buttonOnColourId, Colours::gold);
        addAndMakeVisible (*button);
    }
    panicButton.setColour (juce::TextButton::buttonColourId, Colours::danger.darker (0.75f));
    panicButton.setColour (juce::TextButton::textColourOffId, Colours::text);
    addAndMakeVisible (panicButton);

    for (auto* label : { &titleLabel, &subtitleLabel, &midiStateLabel, &audioStateLabel,
                         &instrumentInfoLabel, &soundFontInfoLabel, &noteInfoLabel,
                         &volumeValueLabel, &mixerInfoLabel, &libraryHintLabel, &settingsHintLabel,
                         &midiLabel, &rendererLabel, &reverbLabel, &chorusLabel })
        addAndMakeVisible (*label);

    addAndMakeVisible (keyboard);
    addComboPresetItems (instrumentCombo, presets.getPresets());
    instrumentCombo.setSelectedId (1, juce::dontSendNotification);
    instrumentCombo.onChange = [this]
    {
        const int index = instrumentCombo.getSelectedId() - 1;
        if (juce::isPositiveAndBelow (index, presets.getPresets().size()))
            audio.setProgram (presets.getPresets().getReference (index).program);
    };
    addAndMakeVisible (instrumentCombo);

    masterVolume.setSliderStyle (juce::Slider::LinearHorizontal);
    masterVolume.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 24);
    masterVolume.setRange (0.0, 1.0, 0.01);
    masterVolume.setValue (audio.getMasterVolume(), juce::dontSendNotification);
    masterVolume.onValueChange = [this] { audio.setMasterVolume (static_cast<float> (masterVolume.getValue())); };
    addAndMakeVisible (masterVolume);

    reverbSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    reverbSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 22);
    reverbSlider.setRange (0.0, 1.0, 0.01);
    reverbSlider.setValue (0.22, juce::dontSendNotification);
    reverbSlider.onDragEnd = [this] { audio.setReverbAmount (static_cast<float> (reverbSlider.getValue())); };
    addAndMakeVisible (reverbSlider);

    chorusSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    chorusSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 22);
    chorusSlider.setRange (0.0, 1.0, 0.01);
    chorusSlider.setValue (0.10, juce::dontSendNotification);
    chorusSlider.onDragEnd = [this] { audio.setChorusAmount (static_cast<float> (chorusSlider.getValue())); };
    addAndMakeVisible (chorusSlider);

    midiLabel.setText ("MIDI INPUT", juce::dontSendNotification);
    rendererLabel.setText ("GRAPHICS RENDERER", juce::dontSendNotification);
    reverbLabel.setText ("REVERB", juce::dontSendNotification);
    chorusLabel.setText ("CHORUS", juce::dontSendNotification);
    addAndMakeVisible (midiCombo);
    addAndMakeVisible (rendererCombo);
    rendererCombo.addItem ("Automatic (JUCE default)", 1);
    rendererCombo.addItem ("Direct2D", 2);
    rendererCombo.addItem ("Software", 3);
    rendererCombo.setSelectedId (1, juce::dontSendNotification);
    rendererCombo.onChange = [this] { setGraphicsRenderer (rendererCombo.getSelectedId()); };

    audioDeviceSelector = std::make_unique<juce::AudioDeviceSelectorComponent> (
        audio.getDeviceManager(), 0, 0, 1, 2, false, false, true, false);
    audioDeviceSelector->setLookAndFeel (&lookAndFeel);
    addChildComponent (*audioDeviceSelector);

    midiCombo.onChange = [this]
    {
        const int selectedId = midiCombo.getSelectedId();
        if (selectedId == 1)
        {
            audio.selectMidiInput ({});
            return;
        }

        const int selected = selectedId - 2;
        if (juce::isPositiveAndBelow (selected, midiIdentifiers.size()))
        {
            if (! audio.selectMidiInput (midiIdentifiers[selected]))
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                    "MIDI input", "No se pudo abrir el dispositivo MIDI seleccionado.");
        }
    };

    addSoundFontButton.onClick = [this] { chooseSoundFont(); };
    loadSoundFontButton.onClick = [this] { loadSelectedSoundFont(); };
    panicButton.onClick = [this] { audio.allNotesOff(); };
    homeButton.onClick = [this] { showPage (Page::overview); };
    libraryButton.onClick = [this] { showPage (Page::library); };
    mixerButton.onClick = [this] { showPage (Page::mixer); };
    settingsButton.onClick = [this] { showPage (Page::settings); };

    refreshMidiDevices();
    refreshSoundFontList();
    showPage (Page::overview);
    startTimerHz (24);
}

MainComponent::~MainComponent()
{
    stopTimer();
    soundFontLoader.removeAllJobs (true, -1);
    if (audioDeviceSelector != nullptr)
        audioDeviceSelector->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainComponent::styleLabel (juce::Label& label, float fontSize, bool bold)
{
    label.setFont (juce::Font (juce::FontOptions (fontSize, bold ? juce::Font::bold : juce::Font::plain)));
    label.setColour (juce::Label::textColourId, Colours::text);
}

void MainComponent::drawCard (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& heading) const
{
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (bounds.toFloat(), 12.0f);
    g.setColour (Colours::border);
    g.drawRoundedRectangle (bounds.toFloat(), 12.0f, 1.0f);
    g.setColour (Colours::muted);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (heading.toUpperCase(), bounds.reduced (16, 12).removeFromTop (16), juce::Justification::centredLeft);
}

juce::Rectangle<int> MainComponent::getContentBounds() const
{
    return getLocalBounds().withTrimmedLeft (sidebarWidth).withTrimmedTop (topBarHeight).reduced (24, 20);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (Colours::background);

    auto sidebar = getLocalBounds().removeFromLeft (sidebarWidth);
    g.setColour (Colours::panel);
    g.fillRect (sidebar);
    g.setColour (Colours::border);
    g.drawLine (static_cast<float> (sidebarWidth), 0.0f, static_cast<float> (sidebarWidth), static_cast<float> (getHeight()), 1.0f);

    g.setColour (Colours::panel);
    g.fillRect (sidebarWidth, 0, getWidth() - sidebarWidth, topBarHeight);
    g.setColour (Colours::border);
    g.drawLine (static_cast<float> (sidebarWidth), static_cast<float> (topBarHeight),
                static_cast<float> (getWidth()), static_cast<float> (topBarHeight), 1.0f);

    g.setColour (Colours::gold);
    g.fillRoundedRectangle (20.0f, 24.0f, 6.0f, 34.0f, 3.0f);

    const auto area = getContentBounds();
    if (currentPage == Page::overview)
    {
        const int gap = 14;
        const int cardWidth = (area.getWidth() - gap * 2) / 3;
        drawCard (g, { area.getX(), area.getY(), cardWidth, 82 }, "MIDI CONNECTION");
        drawCard (g, { area.getX() + cardWidth + gap, area.getY(), cardWidth, 82 }, "AUDIO OUTPUT");
        drawCard (g, { area.getX() + (cardWidth + gap) * 2, area.getY(), cardWidth, 82 }, "ENGINE STATUS");

        const int topY = area.getY() + 98;
        const int mainHeight = 180;
        const int leftWidth = juce::roundToInt (area.getWidth() * 0.57f);
        drawCard (g, { area.getX(), topY, leftWidth, mainHeight }, "CURRENT INSTRUMENT");
        drawCard (g, { area.getX() + leftWidth + gap, topY, area.getWidth() - leftWidth - gap, mainHeight }, "PLAYBACK CONTROL");

        const int keyboardY = topY + mainHeight + 16;
        drawCard (g, { area.getX(), keyboardY, area.getWidth(), 190 }, "ON-SCREEN KEYBOARD  ·  CLICK OR PLAY YOUR MIDI CONTROLLER");
    }
    else if (currentPage == Page::library)
    {
        drawCard (g, { area.getX(), area.getY(), area.getWidth(), 128 }, "SOUND LIBRARY");
        drawCard (g, { area.getX(), area.getY() + 144, area.getWidth(), area.getHeight() - 144 }, "INSTALLED SOUND BANKS");
        const auto files = soundFonts.getFiles();
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        for (int i = 0; i < files.size(); ++i)
        {
            const int rowY = area.getY() + 184 + i * 34;
            if (rowY > area.getBottom() - 24) break;
            g.setColour (Colours::text);
            g.drawText (files.getReference (i).getFileName(), area.getX() + 22, rowY,
                        juce::jmax (180, area.getWidth() - 250), 22, juce::Justification::centredLeft);
            g.setColour (Colours::muted);
            g.drawText (juce::File::descriptionOfSizeInBytes (files.getReference (i).getSize()),
                        area.getRight() - 210, rowY, 185, 22, juce::Justification::centredRight);
        }
        if (files.isEmpty())
        {
            g.setColour (Colours::muted);
            g.drawText ("No SoundFonts added yet.", area.getX() + 22, area.getY() + 190,
                        area.getWidth() - 44, 24, juce::Justification::centredLeft);
        }
    }
    else if (currentPage == Page::mixer)
    {
        drawCard (g, { area.getX(), area.getY(), area.getWidth(), 170 }, "MASTER OUTPUT");
        drawCard (g, { area.getX(), area.getY() + 186, area.getWidth(), 170 }, "GLOBAL EFFECTS");
    }
    else
    {
        drawCard (g, { area.getX(), area.getY(), area.getWidth(), 160 }, "MIDI AND GRAPHICS");
        drawCard (g, { area.getX(), area.getY() + 176, area.getWidth(), area.getHeight() - 176 }, "AUDIO DEVICE SETUP");
    }
}

void MainComponent::resized()
{
    titleLabel.setBounds (38, 18, 145, 28);
    subtitleLabel.setBounds (38, 45, 145, 18);

    const int navX = 16;
    const int navW = sidebarWidth - 32;
    homeButton.setBounds (navX, 112, navW, 42);
    libraryButton.setBounds (navX, 162, navW, 42);
    mixerButton.setBounds (navX, 212, navW, 42);
    settingsButton.setBounds (navX, 262, navW, 42);
    panicButton.setBounds (navX, getHeight() - 66, navW, 42);

    midiStateLabel.setBounds (sidebarWidth + 26, 20, 240, 18);
    audioStateLabel.setBounds (sidebarWidth + 275, 20, 300, 18);

    const auto area = getContentBounds();
    const int gap = 14;
    if (currentPage == Page::overview)
    {
        const int cardWidth = (area.getWidth() - gap * 2) / 3;
        midiStateLabel.setBounds (area.getX() + 16, area.getY() + 31, cardWidth - 28, 26);
        audioStateLabel.setBounds (area.getX() + cardWidth + gap + 16, area.getY() + 31, cardWidth - 28, 26);
        noteInfoLabel.setBounds (area.getX() + (cardWidth + gap) * 2 + 16, area.getY() + 31, cardWidth - 28, 26);

        const int topY = area.getY() + 98;
        const int mainHeight = 180;
        const int leftWidth = juce::roundToInt (area.getWidth() * 0.57f);
        instrumentCombo.setBounds (area.getX() + 18, topY + 54, leftWidth - 36, 34);
        instrumentInfoLabel.setBounds (area.getX() + 18, topY + 101, leftWidth - 36, 48);
        soundFontInfoLabel.setBounds (area.getX() + 18, topY + 146, leftWidth - 36, 24);

        const int controlX = area.getX() + leftWidth + gap + 18;
        const int controlWidth = area.getWidth() - leftWidth - gap - 36;
        volumeValueLabel.setText ("MASTER VOLUME", juce::dontSendNotification);
        volumeValueLabel.setBounds (controlX, topY + 55, controlWidth, 18);
        masterVolume.setBounds (controlX, topY + 80, controlWidth, 34);
        addSoundFontButton.setBounds (controlX, topY + 127, juce::jmin (controlWidth, 156), 34);

        const int keyboardY = topY + mainHeight + 16;
        keyboard.setBounds (area.getX() + 14, keyboardY + 42, area.getWidth() - 28, 132);
        addSoundFontButton.setVisible (true);
        instrumentCombo.setVisible (true);
        masterVolume.setVisible (true);
        keyboard.setVisible (true);
        midiStateLabel.setVisible (true);
        audioStateLabel.setVisible (true);
        noteInfoLabel.setVisible (true);
        instrumentInfoLabel.setVisible (true);
        soundFontInfoLabel.setVisible (true);
        volumeValueLabel.setVisible (true);
        reverbSlider.setVisible (false);
        chorusSlider.setVisible (false);
        reverbLabel.setVisible (false);
        chorusLabel.setVisible (false);
        soundFontCombo.setVisible (false);
        loadSoundFontButton.setVisible (false);
        libraryHintLabel.setVisible (false);
        midiCombo.setVisible (false);
        rendererCombo.setVisible (false);
        midiLabel.setVisible (false);
        rendererLabel.setVisible (false);
        settingsHintLabel.setVisible (false);
        mixerInfoLabel.setVisible (false);
        if (audioDeviceSelector) audioDeviceSelector->setVisible (false);
    }
    else if (currentPage == Page::library)
    {
        addSoundFontButton.setBounds (area.getRight() - 182, area.getY() + 48, 164, 34);
        soundFontCombo.setBounds (area.getX() + 18, area.getY() + 50, juce::jmax (220, area.getWidth() - 386), 32);
        loadSoundFontButton.setBounds (area.getRight() - 342, area.getY() + 48, 146, 34);
        libraryHintLabel.setBounds (area.getX() + 18, area.getY() + 88, area.getWidth() - 36, 32);
        addSoundFontButton.setVisible (true);
        soundFontCombo.setVisible (true);
        loadSoundFontButton.setVisible (true);
        libraryHintLabel.setVisible (true);
        keyboard.setVisible (false);
        instrumentCombo.setVisible (false);
        masterVolume.setVisible (false);
        midiStateLabel.setVisible (false);
        audioStateLabel.setVisible (false);
        noteInfoLabel.setVisible (false);
        instrumentInfoLabel.setVisible (false);
        soundFontInfoLabel.setVisible (false);
        volumeValueLabel.setVisible (false);
        reverbSlider.setVisible (false);
        chorusSlider.setVisible (false);
        reverbLabel.setVisible (false);
        chorusLabel.setVisible (false);
        midiCombo.setVisible (false);
        rendererCombo.setVisible (false);
        midiLabel.setVisible (false);
        rendererLabel.setVisible (false);
        settingsHintLabel.setVisible (false);
        mixerInfoLabel.setVisible (false);
        if (audioDeviceSelector) audioDeviceSelector->setVisible (false);
    }
    else if (currentPage == Page::mixer)
    {
        volumeValueLabel.setText ("MASTER VOLUME", juce::dontSendNotification);
        volumeValueLabel.setBounds (area.getX() + 22, area.getY() + 48, 180, 20);
        masterVolume.setBounds (area.getX() + 22, area.getY() + 78, area.getWidth() - 44, 34);
        const int secondY = area.getY() + 186;
        reverbLabel.setBounds (area.getX() + 24, secondY + 42, 90, 20);
        reverbSlider.setBounds (area.getX() + 24, secondY + 64, area.getWidth() - 48, 30);
        chorusLabel.setBounds (area.getX() + 24, secondY + 98, 90, 20);
        chorusSlider.setBounds (area.getX() + 24, secondY + 120, area.getWidth() - 48, 30);
        mixerInfoLabel.setBounds (area.getX() + 24, secondY + 148, area.getWidth() - 48, 24);
        masterVolume.setVisible (true);
        volumeValueLabel.setVisible (true);
        reverbSlider.setVisible (true);
        chorusSlider.setVisible (true);
        mixerInfoLabel.setVisible (true);
        reverbLabel.setVisible (true);
        chorusLabel.setVisible (true);
        reverbSlider.setEnabled (audio.hasSampleEngine());
        chorusSlider.setEnabled (audio.hasSampleEngine());
        keyboard.setVisible (false);
        instrumentCombo.setVisible (false);
        addSoundFontButton.setVisible (false);
        soundFontCombo.setVisible (false);
        loadSoundFontButton.setVisible (false);
        libraryHintLabel.setVisible (false);
        midiStateLabel.setVisible (false);
        audioStateLabel.setVisible (false);
        noteInfoLabel.setVisible (false);
        instrumentInfoLabel.setVisible (false);
        soundFontInfoLabel.setVisible (false);
        midiCombo.setVisible (false);
        rendererCombo.setVisible (false);
        midiLabel.setVisible (false);
        rendererLabel.setVisible (false);
        settingsHintLabel.setVisible (false);
        if (audioDeviceSelector) audioDeviceSelector->setVisible (false);
    }
    else
    {
        midiLabel.setBounds (area.getX() + 20, area.getY() + 46, 170, 18);
        midiCombo.setBounds (area.getX() + 20, area.getY() + 70, juce::jmin (400, area.getWidth() / 2 - 30), 32);
        rendererLabel.setBounds (area.getX() + area.getWidth() / 2 + 10, area.getY() + 46, 250, 18);
        rendererCombo.setBounds (area.getX() + area.getWidth() / 2 + 10, area.getY() + 70, 280, 32);
        settingsHintLabel.setBounds (area.getX() + 20, area.getY() + 112, area.getWidth() - 40, 32);
        if (audioDeviceSelector)
        {
            audioDeviceSelector->setBounds (area.getX() + 12, area.getY() + 195,
                                            area.getWidth() - 24, area.getHeight() - 210);
            audioDeviceSelector->setVisible (true);
        }
        midiLabel.setVisible (true);
        midiCombo.setVisible (true);
        rendererLabel.setVisible (true);
        rendererCombo.setVisible (true);
        settingsHintLabel.setVisible (true);
        keyboard.setVisible (false);
        instrumentCombo.setVisible (false);
        masterVolume.setVisible (false);
        addSoundFontButton.setVisible (false);
        soundFontCombo.setVisible (false);
        loadSoundFontButton.setVisible (false);
        libraryHintLabel.setVisible (false);
        midiStateLabel.setVisible (false);
        audioStateLabel.setVisible (false);
        noteInfoLabel.setVisible (false);
        instrumentInfoLabel.setVisible (false);
        soundFontInfoLabel.setVisible (false);
        volumeValueLabel.setVisible (false);
        reverbSlider.setVisible (false);
        chorusSlider.setVisible (false);
        reverbLabel.setVisible (false);
        chorusLabel.setVisible (false);
        mixerInfoLabel.setVisible (false);
    }

    // Navigation selection state.
    homeButton.setToggleState (currentPage == Page::overview, juce::dontSendNotification);
    libraryButton.setToggleState (currentPage == Page::library, juce::dontSendNotification);
    mixerButton.setToggleState (currentPage == Page::mixer, juce::dontSendNotification);
    settingsButton.setToggleState (currentPage == Page::settings, juce::dontSendNotification);
    for (auto* button : { &homeButton, &libraryButton, &mixerButton, &settingsButton })
        button->setClickingTogglesState (true);
}

void MainComponent::showPage (Page page)
{
    if (page == Page::settings)
        refreshMidiDevices();
    currentPage = page;
    resized();
    repaint();
}

void MainComponent::refreshMidiDevices()
{
    const auto devices = juce::MidiInput::getAvailableDevices();
    midiCombo.clear (juce::dontSendNotification);
    midiIdentifiers.clear();
    midiCombo.addItem ("Disabled", 1);
    for (const auto& device : devices)
    {
        midiIdentifiers.add (device.identifier);
        midiCombo.addItem (device.name, midiIdentifiers.size() + 1);
    }

    bool found = false;
    // Preserve the exact device endpoint. Several controllers can expose
    // endpoints with the same display name, so compare JUCE identifiers.
    const auto currentIdentifier = audio.getSelectedMidiInputIdentifier();
    for (int i = 0; i < devices.size(); ++i)
        if (devices.getReference (i).identifier == currentIdentifier && currentIdentifier.isNotEmpty())
        {
            midiCombo.setSelectedId (i + 2, juce::dontSendNotification);
            found = true;
            break;
        }
    if (! found && ! devices.isEmpty() && ! audio.isMidiInputDisabledByUser())
    {
        const auto currentIdentifier = midiIdentifiers[0];
        audio.selectMidiInput (currentIdentifier);
        midiCombo.setSelectedId (2, juce::dontSendNotification);
    }
    else if (! found)
        midiCombo.setSelectedId (1, juce::dontSendNotification);
}

void MainComponent::refreshSoundFontList()
{
    soundFontCombo.clear (juce::dontSendNotification);
    const auto files = soundFonts.getFiles();
    for (int i = 0; i < files.size(); ++i)
        soundFontCombo.addItem (files.getReference (i).getFileName(), i + 1);
    if (! files.isEmpty())
        soundFontCombo.setSelectedId (1, juce::dontSendNotification);
    repaint();
}

void MainComponent::chooseSoundFont()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Choose a licensed SoundFont", soundFonts.getStorageDirectory(), "*.sf2;*.sf3");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& chooser)
        {
            const auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                if (soundFonts.addFile (file))
                {
                    refreshSoundFontList();
                    soundFontCombo.setSelectedId (soundFonts.getFiles().size(), juce::dontSendNotification);
                    loadSelectedSoundFont();
                }
                else
                    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                        "SoundFont", "El archivo debe ser un SF2 o SF3 válido.");
            }
        });
}

void MainComponent::loadSelectedSoundFont()
{
    const int index = soundFontCombo.getSelectedId() - 1;
    const auto files = soundFonts.getFiles();
    if (! juce::isPositiveAndBelow (index, files.size()))
        return;

    const auto file = files.getReference (index);
    soundFontLoading = true;
    soundFontInfoLabel.setText ("Loading SoundFont: " + file.getFileName(), juce::dontSendNotification);
    addSoundFontButton.setEnabled (false);
    loadSoundFontButton.setEnabled (false);
    soundFontLoader.addJob (new SoundFontLoadJob (*this, audio, file), true);
}

void MainComponent::handleSoundFontLoadResult (const juce::File& file, bool success, const juce::String& error)
{
    soundFontLoading = false;
    addSoundFontButton.setEnabled (true);
    loadSoundFontButton.setEnabled (true);
    if (! success)
    {
        soundFontInfoLabel.setText ("Could not load: " + file.getFileName(), juce::dontSendNotification);
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "SoundFont load failed", error);
    }
    else
        soundFontInfoLabel.setText ("Loaded: " + audio.getSoundFontName(), juce::dontSendNotification);
    repaint();
}

void MainComponent::setGraphicsRenderer (int selection)
{
#if JUCE_WINDOWS
    if (auto* peer = getPeer())
    {
        if (selection == 1)
            peer->setCurrentRenderingEngine (1); // Automatic: JUCE's preferred Windows renderer.
        else if (selection == 2)
            peer->setCurrentRenderingEngine (1); // JUCE 8 Direct2D.
        else if (selection == 3)
            peer->setCurrentRenderingEngine (0); // JUCE software renderer.
    }
#else
    juce::ignoreUnused (selection);
#endif
}

void MainComponent::parentHierarchyChanged()
{
    if (initializedRenderer)
        return;
    initializedRenderer = true;
#if JUCE_WINDOWS
    if (auto* peer = getPeer())
        peer->setCurrentRenderingEngine (1);
#endif
}

void MainComponent::timerCallback()
{
    const int keyboardVersion = audio.getMidiStateVersion();
    if (currentPage == Page::overview && keyboardVersion != lastKeyboardStateVersion)
    {
        keyboard.repaint();
        lastKeyboardStateVersion = keyboardVersion;
    }

    const auto midiName = audio.getSelectedMidiInputName();
    midiStateLabel.setText (midiName == "No MIDI input selected" ? "MIDI  ·  Not connected" : "MIDI  ·  " + midiName,
                            juce::dontSendNotification);
    audioStateLabel.setText ("AUDIO  ·  " + audio.getAudioDeviceName(), juce::dontSendNotification);

    const int note = audio.getLatestNote();
    if (note >= 0)
        noteInfoLabel.setText ("NOTE  ·  " + noteName (note) + "   /   velocity " + juce::String (audio.getLatestVelocity()),
                               juce::dontSendNotification);
    else
        noteInfoLabel.setText ("NOTES  ·  Waiting for MIDI", juce::dontSendNotification);

    reverbSlider.setEnabled (audio.hasSampleEngine());
    chorusSlider.setEnabled (audio.hasSampleEngine());

    if (! soundFontLoading && audio.hasSampleEngine())
        soundFontInfoLabel.setText ("SOUNDFONT  ·  " + audio.getSoundFontName(), juce::dontSendNotification);
    else if (! soundFontLoading)
        soundFontInfoLabel.setText ("NO SOUNDFONT  ·  built-in test synth", juce::dontSendNotification);

    midiStateLabel.setColour (juce::Label::textColourId,
        midiName == "No MIDI input selected" ? Colours::muted : Colours::aqua);
    audioStateLabel.setColour (juce::Label::textColourId,
        audio.getAudioDeviceName() == "No audio device" ? Colours::danger : Colours::aqua);
}
}

#pragma once
#include <juce_gui_extra/juce_gui_extra.h>

namespace auralis { class MainComponent; }

class AuralisApplication final : public juce::JUCEApplication
{
public:
    AuralisApplication() = default;
    ~AuralisApplication() override;
    const juce::String getApplicationName() override { return "Auralis Studio"; }
    const juce::String getApplicationVersion() override { return AURALIS_VERSION; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise (const juce::String&) override;
    void shutdown() override;
    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted (const juce::String&) override {}

private:
    std::unique_ptr<juce::DocumentWindow> mainWindow;
};

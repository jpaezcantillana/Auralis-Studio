#include "AuralisApplication.h"
#include "../UI/MainComponent.h"

class MainWindow final : public juce::DocumentWindow
{
public:
    MainWindow()
        : DocumentWindow ("Auralis Studio", auralis::Colours::background,
                          DocumentWindow::allButtons, true)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new auralis::MainComponent(), true);
        centreWithSize (1280, 820);
        setResizable (true, true);
        setResizeLimits (960, 680, 1920, 1200);
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

AuralisApplication::~AuralisApplication() = default;

void AuralisApplication::initialise (const juce::String&)
{
    mainWindow = std::make_unique<MainWindow>();
}

void AuralisApplication::shutdown()
{
    mainWindow = nullptr;
}

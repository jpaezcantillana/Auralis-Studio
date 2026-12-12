#pragma once
#include <juce_core/juce_core.h>

namespace auralis
{
struct InstrumentPreset
{
    juce::String name;
    juce::String family;
    int program = 0;
    juce::String description;
};

class PresetStore
{
public:
    PresetStore();
    const juce::Array<InstrumentPreset>& getPresets() const noexcept { return presets; }
    const InstrumentPreset* findByName (const juce::String& name) const;
    void saveUserPreset (const juce::String& name, int program);

private:
    void loadBuiltIns();
    juce::Array<InstrumentPreset> presets;
};
}

#include "PresetStore.h"

namespace auralis
{
PresetStore::PresetStore()
{
    loadBuiltIns();
}

void PresetStore::loadBuiltIns()
{
    presets.add ({ "Concert Grand", "Piano", 0, "Piano acústico General MIDI. La calidad final depende del SoundFont cargado." });
    presets.add ({ "Bright Grand", "Piano", 1, "Piano brillante para pop y acompañamiento." });
    presets.add ({ "Electric Piano 1", "Electric Piano", 4, "Piano eléctrico cálido." });
    presets.add ({ "Electric Piano 2", "Electric Piano", 5, "Piano eléctrico con ataque más brillante." });
    presets.add ({ "DX Electric Piano", "Electric Piano", 5, "Variación eléctrica basada en el programa GM." });
    presets.add ({ "Drawbar Organ", "Organ", 16, "Órgano drawbar." });
    presets.add ({ "Percussive Organ", "Organ", 17, "Órgano percutivo." });
    presets.add ({ "Church Organ", "Organ", 19, "Órgano de iglesia." });
    presets.add ({ "Nylon Guitar", "Guitar", 24, "Guitarra clásica de nylon." });
    presets.add ({ "Steel Guitar", "Guitar", 25, "Guitarra acústica de acero." });
    presets.add ({ "Finger Bass", "Bass", 33, "Bajo eléctrico fingered." });
    presets.add ({ "String Ensemble", "Strings", 48, "Ensemble de cuerdas." });
    presets.add ({ "Slow Strings", "Strings", 49, "Cuerdas suaves para capas." });
    presets.add ({ "Choir Aahs", "Choir", 52, "Coro vocal." });
    presets.add ({ "Warm Pad", "Synth", 89, "Pad cálido." });
}

const InstrumentPreset* PresetStore::findByName (const juce::String& name) const
{
    for (const auto& preset : presets)
        if (preset.name == name)
            return &preset;
    return nullptr;
}

void PresetStore::saveUserPreset (const juce::String& name, int program)
{
    if (name.trim().isEmpty())
        return;
    for (auto& preset : presets)
        if (preset.name.equalsIgnoreCase (name.trim()))
        {
            preset.program = juce::jlimit (0, 127, program);
            preset.family = "User";
            preset.description = "Preset de usuario guardado en esta instalación.";
            return;
        }
    presets.add ({ name.trim(), "User", juce::jlimit (0, 127, program), "Preset de usuario guardado en esta instalación." });
}
}

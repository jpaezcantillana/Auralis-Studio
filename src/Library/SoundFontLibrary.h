#pragma once
#include <juce_core/juce_core.h>

namespace auralis
{
class SoundFontLibrary
{
public:
    SoundFontLibrary();
    juce::Array<juce::File> getFiles() const;
    bool addFile (const juce::File& file);
    void removeFile (int index);
    void save() const;
    juce::File getStorageDirectory() const;

private:
    void load();
    juce::Array<juce::File> files;
    juce::File storageDirectory;
    juce::File indexFile;
};
}

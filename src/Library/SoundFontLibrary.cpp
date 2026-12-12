#include "SoundFontLibrary.h"

namespace auralis
{
SoundFontLibrary::SoundFontLibrary()
{
    const auto appDataDirectory = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                      .getChildFile ("Auralis Studio");
    storageDirectory = appDataDirectory.getChildFile ("SoundFonts");
    storageDirectory.createDirectory();
    indexFile = appDataDirectory.getChildFile ("soundfonts.json");
    load();
}

void SoundFontLibrary::load()
{
    files.clear();
    if (indexFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (indexFile);
        if (auto* array = parsed.getArray())
            for (const auto& item : *array)
            {
                const juce::File file (item.toString());
                if (file.existsAsFile() && (file.hasFileExtension (".sf2") || file.hasFileExtension (".sf3")))
                    files.addIfNotAlreadyThere (file);
            }
    }

    for (const auto& entry : juce::RangedDirectoryIterator (storageDirectory, false,
                                                            "*.sf2;*.sf3",
                                                            juce::File::findFiles))
    {
        const auto file = entry.getFile();
        if (file.existsAsFile())
            files.addIfNotAlreadyThere (file);
    }

    if (! files.isEmpty())
        save();
}

juce::Array<juce::File> SoundFontLibrary::getFiles() const
{
    return files;
}

bool SoundFontLibrary::addFile (const juce::File& file)
{
    if (! file.existsAsFile() || (! file.hasFileExtension (".sf2") && ! file.hasFileExtension (".sf3")))
        return false;
    files.addIfNotAlreadyThere (file);
    save();
    return true;
}

void SoundFontLibrary::removeFile (int index)
{
    if (juce::isPositiveAndBelow (index, files.size()))
    {
        files.remove (index);
        save();
    }
}

void SoundFontLibrary::save() const
{
    juce::Array<juce::var> paths;
    for (const auto& file : files)
        paths.add (file.getFullPathName());
    indexFile.replaceWithText (juce::JSON::toString (juce::var (paths), true));
}

juce::File SoundFontLibrary::getStorageDirectory() const
{
    return storageDirectory;
}
}

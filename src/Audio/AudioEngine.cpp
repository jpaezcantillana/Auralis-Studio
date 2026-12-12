#include "AudioEngine.h"
#include <cmath>
#include <algorithm>

namespace auralis
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr int maxMidiChannel = 16;
}

AudioEngine::AudioEngine()
{
    lastDeviceError = deviceManager.initialise (0, 2, nullptr, true);
    deviceManager.addAudioCallback (this);
    audioCallbackRegistered = true;
    openDefaultMidiInput();
}

AudioEngine::~AudioEngine()
{
    if (midiInput != nullptr)
    {
        midiInput->stop();
        midiInput.reset();
    }

    if (audioCallbackRegistered)
        deviceManager.removeAudioCallback (this);

#if AURALIS_HAS_FLUIDSYNTH
    if (fluidSynth != nullptr)
        delete_fluid_synth (fluidSynth);
    if (fluidSettings != nullptr)
        delete_fluid_settings (fluidSettings);
#endif
}

juce::StringArray AudioEngine::getMidiInputNames() const
{
    juce::StringArray names;
    for (const auto& device : juce::MidiInput::getAvailableDevices())
        names.add (device.name);
    return names;
}

juce::String AudioEngine::getSelectedMidiInputName() const
{
    return selectedMidiName.isNotEmpty() ? selectedMidiName : "No MIDI input selected";
}

juce::String AudioEngine::getSelectedMidiInputIdentifier() const
{
    return selectedMidiIdentifier;
}

bool AudioEngine::selectMidiInput (const juce::String& identifier)
{
    if (midiInput != nullptr)
    {
        midiInput->stop();
        midiInput.reset();
    }

    selectedMidiIdentifier.clear();
    selectedMidiName.clear();
    for (auto& state : midiKeyState)
        state.store (false, std::memory_order_relaxed);
    midiStateVersion.fetch_add (1, std::memory_order_relaxed);
    if (identifier.isEmpty())
    {
        midiInputDisabledByUser = true;
        return true;
    }
    midiInputDisabledByUser = false;

    midiInput = juce::MidiInput::openDevice (identifier, this);
    if (midiInput == nullptr)
        return false;

    selectedMidiIdentifier = identifier;
    for (const auto& device : juce::MidiInput::getAvailableDevices())
        if (device.identifier == identifier)
        {
            selectedMidiName = device.name;
            break;
        }
    midiInput->start();
    return true;
}

void AudioEngine::openDefaultMidiInput()
{
    const auto devices = juce::MidiInput::getAvailableDevices();
    if (! devices.isEmpty())
        selectMidiInput (devices.getFirst().identifier);
}

void AudioEngine::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& message)
{
    const auto* data = message.getRawData();
    const auto size = message.getRawDataSize();
    if (data == nullptr || size < 1)
        return;

    const auto status = static_cast<uint8_t> (data[0]);
    const auto data1 = size > 1 ? static_cast<uint8_t> (data[1]) : uint8_t (0);
    const auto data2 = size > 2 ? static_cast<uint8_t> (data[2]) : uint8_t (0);
    enqueueMidi (hardwareMidiQueue, status, data1, data2);

    const auto type = status & 0xF0;
    if (type == 0x90 && data2 > 0 && data1 < midiKeyState.size())
    {
        midiKeyState[data1].store (true, std::memory_order_relaxed);
        midiStateVersion.fetch_add (1, std::memory_order_relaxed);
        latestNote.store (data1, std::memory_order_relaxed);
        latestVelocity.store (data2, std::memory_order_relaxed);
    }
    else if ((type == 0x80 || (type == 0x90 && data2 == 0)) && data1 < midiKeyState.size())
    {
        midiKeyState[data1].store (false, std::memory_order_relaxed);
        midiStateVersion.fetch_add (1, std::memory_order_relaxed);
    }
    else if (type == 0xB0 && data1 == 123)
    {
        for (auto& state : midiKeyState)
            state.store (false, std::memory_order_relaxed);
        midiStateVersion.fetch_add (1, std::memory_order_relaxed);
    }
}

void AudioEngine::enqueueMidi (MidiEventQueue<2048>& queue, uint8_t status, uint8_t data1, uint8_t data2) noexcept
{
    (void) queue.push ({ status, data1, data2 });
}

void AudioEngine::noteOn (int note, int velocity, int channel) noexcept
{
    if (note < 0 || note > 127 || velocity <= 0)
        return;
    enqueueMidi (uiMidiQueue, static_cast<uint8_t> (0x90 | ((juce::jlimit (1, maxMidiChannel, channel) - 1) & 0x0f)),
                 static_cast<uint8_t> (note), static_cast<uint8_t> (juce::jlimit (1, 127, velocity)));
}

void AudioEngine::noteOff (int note, int channel) noexcept
{
    if (note < 0 || note > 127)
        return;
    enqueueMidi (uiMidiQueue, static_cast<uint8_t> (0x80 | ((juce::jlimit (1, maxMidiChannel, channel) - 1) & 0x0f)),
                 static_cast<uint8_t> (note), 0);
}

void AudioEngine::allNotesOff() noexcept
{
    for (int channel = 0; channel < 16; ++channel)
        enqueueMidi (uiMidiQueue, static_cast<uint8_t> (0xB0 | channel), 123, 0);
    for (auto& state : midiKeyState)
        state.store (false, std::memory_order_relaxed);
    midiStateVersion.fetch_add (1, std::memory_order_relaxed);
}

bool AudioEngine::isMidiNoteActive (int note) const noexcept
{
    return note >= 0 && note < static_cast<int> (midiKeyState.size())
           && midiKeyState[static_cast<std::size_t> (note)].load (std::memory_order_relaxed);
}

void AudioEngine::setMasterVolume (float value) noexcept
{
    masterVolume.store (juce::jlimit (0.0f, 1.0f, value), std::memory_order_relaxed);
}

void AudioEngine::setReverbAmount (float value) noexcept
{
    reverbAmount.store (juce::jlimit (0.0f, 1.0f, value), std::memory_order_relaxed);
#if AURALIS_HAS_FLUIDSYNTH
    const juce::ScopedLock lock (synthConfigurationLock);
    // FluidSynth documents its effect setters as non-real-time-safe. Pause our
    // callback for this short control update instead of touching the synth from
    // the synthesis thread. The lock serialises this update against SoundFont loads.
    if (fluidSynth != nullptr)
    {
        stopAudioCallbackForSafeReconfiguration();
        fluid_synth_set_reverb (fluidSynth, 0.25, 0.0, 80.0, static_cast<double> (reverbAmount.load()));
        resumeAudioCallbackAfterReconfiguration();
    }
#endif
}

void AudioEngine::setChorusAmount (float value) noexcept
{
    chorusAmount.store (juce::jlimit (0.0f, 1.0f, value), std::memory_order_relaxed);
#if AURALIS_HAS_FLUIDSYNTH
    const juce::ScopedLock lock (synthConfigurationLock);
    if (fluidSynth != nullptr)
    {
        stopAudioCallbackForSafeReconfiguration();
        fluid_synth_set_chorus (fluidSynth, 3, static_cast<double> (chorusAmount.load()), 0.30, 8.0, FLUID_CHORUS_MOD_SINE);
        resumeAudioCallbackAfterReconfiguration();
    }
#endif
}

void AudioEngine::setProgram (int program) noexcept
{
    const int safeProgram = juce::jlimit (0, 127, program);
    currentProgram.store (safeProgram, std::memory_order_relaxed);
    enqueueMidi (uiMidiQueue, 0xC0, static_cast<uint8_t> (safeProgram), 0);
}

void AudioEngine::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    if (device != nullptr)
    {
        currentSampleRate.store (device->getCurrentSampleRate());
        currentBufferSize.store (device->getCurrentBufferSizeSamples());
    }
}

void AudioEngine::audioDeviceStopped()
{
}

void AudioEngine::consumeQueuedMidi() noexcept
{
    MidiEvent event;
    while (hardwareMidiQueue.pop (event))
        applyMidiEvent (event);
    while (uiMidiQueue.pop (event))
        applyMidiEvent (event);
}

void AudioEngine::applyMidiEvent (const MidiEvent& event) noexcept
{
    const int type = event.status & 0xF0;
    const int channel = (event.status & 0x0F) + 1;
    const int data1 = event.data1;
    const int data2 = event.data2;

#if AURALIS_HAS_FLUIDSYNTH
    if (fluidSynth != nullptr && sampleEngineReady.load (std::memory_order_relaxed))
    {
        switch (type)
        {
            case 0x80: fluid_synth_noteoff (fluidSynth, channel - 1, data1); break;
            case 0x90:
                if (data2 == 0) fluid_synth_noteoff (fluidSynth, channel - 1, data1);
                else fluid_synth_noteon (fluidSynth, channel - 1, data1, data2);
                break;
            case 0xB0: fluid_synth_cc (fluidSynth, channel - 1, data1, data2); break;
            case 0xC0: fluid_synth_program_change (fluidSynth, channel - 1, data1); break;
            case 0xE0: fluid_synth_pitch_bend (fluidSynth, channel - 1, ((data2 << 7) | data1) - 8192); break;
            default: break;
        }
        return;
    }
#endif

    if (type == 0x90 && data2 > 0)
    {
        Voice* chosen = nullptr;
        for (auto& voice : voices)
            if (! voice.active) { chosen = &voice; break; }
        if (chosen == nullptr)
            chosen = &*std::min_element (voices.begin(), voices.end(), [] (const Voice& a, const Voice& b) { return a.age < b.age; });

        *chosen = {};
        chosen->active = true;
        chosen->note = data1;
        chosen->channel = channel;
        chosen->velocity = static_cast<float> (data2) / 127.0f;
        chosen->age = ++voiceAge;
        latestNote.store (data1, std::memory_order_relaxed);
        latestVelocity.store (data2, std::memory_order_relaxed);
    }
    else if (type == 0x80 || (type == 0x90 && data2 == 0))
    {
        for (auto& voice : voices)
            if (voice.active && voice.note == data1 && voice.channel == channel)
            {
                if (sustainDown[static_cast<std::size_t> (channel - 1)])
                    voice.sustained = true;
                else
                    voice.released = true;
            }
    }
    else if (type == 0xB0 && data1 == 64)
    {
        const bool down = data2 >= 64;
        sustainDown[static_cast<std::size_t> (channel - 1)] = down;
        if (! down)
            for (auto& voice : voices)
                if (voice.active && voice.channel == channel && voice.sustained)
                {
                    voice.sustained = false;
                    voice.released = true;
                }
    }
    else if (type == 0xB0 && data1 == 123)
    {
        for (auto& voice : voices)
            if (voice.active && voice.channel == channel)
                voice.released = true;
    }
    activeVoiceCount.store (static_cast<int> (std::count_if (voices.begin(), voices.end(), [] (const Voice& v) { return v.active; })), std::memory_order_relaxed);
}

void AudioEngine::audioDeviceIOCallbackWithContext (const float* const*, int,
                                                     float* const* outputChannelData,
                                                     int numOutputChannels, int numSamples,
                                                     const juce::AudioIODeviceCallbackContext&)
{
    if (numOutputChannels <= 0 || numSamples <= 0)
        return;

    for (int channel = 0; channel < numOutputChannels; ++channel)
        if (outputChannelData[channel] != nullptr)
            juce::FloatVectorOperations::clear (outputChannelData[channel], numSamples);

    consumeQueuedMidi();

#if AURALIS_HAS_FLUIDSYNTH
    if (fluidSynth != nullptr && sampleEngineReady.load (std::memory_order_relaxed)
        && numSamples <= scratchCapacity)
    {
        if (fluid_synth_write_float (fluidSynth, numSamples, synthLeft.get(), 0, 1,
                                     synthRight.get(), 0, 1) == FLUID_OK)
        {
            const float gain = masterVolume.load (std::memory_order_relaxed);
            for (int channel = 0; channel < numOutputChannels; ++channel)
            {
                auto* destination = outputChannelData[channel];
                if (destination == nullptr)
                    continue;
                const auto* source = (channel == 1 ? synthRight.get() : synthLeft.get());
                for (int sample = 0; sample < numSamples; ++sample)
                    destination[sample] += source[sample] * gain;
            }
        }
        return;
    }
#endif
    renderFallback (outputChannelData, numOutputChannels, numSamples);
}

void AudioEngine::renderFallback (float* const* outputChannelData, int numOutputChannels, int numSamples) noexcept
{
    const double sampleRate = juce::jmax (8000.0, currentSampleRate.load (std::memory_order_relaxed));
    const float master = masterVolume.load (std::memory_order_relaxed);
    const float attack = static_cast<float> (1.0 / (sampleRate * 0.012));
    const float release = static_cast<float> (1.0 / (sampleRate * 0.34));

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float mixed = 0.0f;
        int active = 0;
        for (auto& voice : voices)
        {
            if (! voice.active)
                continue;

            if (voice.released)
                voice.envelope = juce::jmax (0.0f, voice.envelope - release);
            else
                voice.envelope = juce::jmin (1.0f, voice.envelope + attack);

            if (voice.envelope <= 0.0001f && voice.released)
            {
                voice.active = false;
                continue;
            }

            const double frequency = juce::MidiMessage::getMidiNoteInHertz (voice.note);
            const double phaseStep = twoPi * frequency / sampleRate;
            const float fundamental = static_cast<float> (std::sin (voice.phase));
            const float second = static_cast<float> (std::sin (voice.phase * 2.0)) * 0.18f;
            const float third = static_cast<float> (std::sin (voice.phase * 3.0)) * 0.06f;
            mixed += (fundamental + second + third) * voice.envelope * voice.velocity * 0.12f;
            voice.phase += phaseStep;
            if (voice.phase >= twoPi)
                voice.phase -= twoPi;
            ++active;
        }

        const float output = std::tanh (mixed * master * 1.8f);
        for (int channel = 0; channel < numOutputChannels; ++channel)
            if (outputChannelData[channel] != nullptr)
                outputChannelData[channel][sample] = output;
        if ((sample & 31) == 0)
            activeVoiceCount.store (active, std::memory_order_relaxed);
    }
}

void AudioEngine::stopAudioCallbackForSafeReconfiguration()
{
    if (audioCallbackRegistered)
    {
        deviceManager.removeAudioCallback (this);
        audioCallbackRegistered = false;
    }
}

void AudioEngine::resumeAudioCallbackAfterReconfiguration()
{
    if (! audioCallbackRegistered)
    {
        deviceManager.addAudioCallback (this);
        audioCallbackRegistered = true;
    }
}

void AudioEngine::configureSampleEngine (double sampleRate, const juce::File* soundFont, juce::String& errorMessage)
{
#if AURALIS_HAS_FLUIDSYNTH
    if (fluidSynth != nullptr)
    {
        delete_fluid_synth (fluidSynth);
        fluidSynth = nullptr;
    }
    if (fluidSettings != nullptr)
    {
        delete_fluid_settings (fluidSettings);
        fluidSettings = nullptr;
    }

    fluidSettings = new_fluid_settings();
    if (fluidSettings == nullptr)
    {
        errorMessage = "No se pudo crear la configuración de FluidSynth.";
        sampleEngineReady.store (false);
        return;
    }

    fluid_settings_setnum (fluidSettings, "synth.sample-rate", juce::jlimit (22050.0, 96000.0, sampleRate));
    fluid_settings_setnum (fluidSettings, "synth.gain", 0.75);
    fluid_settings_setint (fluidSettings, "synth.polyphony", 128);
    fluid_settings_setint (fluidSettings, "synth.reverb.active", 1);
    fluid_settings_setint (fluidSettings, "synth.chorus.active", 1);
    fluidSynth = new_fluid_synth (fluidSettings);
    if (fluidSynth == nullptr)
    {
        errorMessage = "No se pudo inicializar FluidSynth.";
        sampleEngineReady.store (false);
        return;
    }

    loadedSoundFontId = -1;
    if (soundFont != nullptr && soundFont->existsAsFile())
    {
        loadedSoundFontId = fluid_synth_sfload (fluidSynth, soundFont->getFullPathName().toRawUTF8(), 1);
        if (loadedSoundFontId < 0)
        {
            errorMessage = "FluidSynth no pudo leer este SoundFont. Comprueba que el archivo SF2/SF3 sea válido.";
            sampleEngineReady.store (false);
            return;
        }
    }

    sampleEngineReady.store (loadedSoundFontId >= 0);
    if (loadedSoundFontId >= 0)
    {
        fluid_synth_set_reverb (fluidSynth, 0.25, 0.0, 80.0, static_cast<double> (reverbAmount.load()));
        fluid_synth_set_chorus (fluidSynth, 3, static_cast<double> (chorusAmount.load()), 0.30, 8.0, FLUID_CHORUS_MOD_SINE);
        fluid_synth_program_change (fluidSynth, 0, currentProgram.load());
    }
    const int requestedScratch = juce::jmax (16384, currentBufferSize.load() * 4);
    if (requestedScratch != scratchCapacity)
    {
        synthLeft.malloc (static_cast<std::size_t> (requestedScratch));
        synthRight.malloc (static_cast<std::size_t> (requestedScratch));
        scratchCapacity = requestedScratch;
    }
#else
    juce::ignoreUnused (sampleRate, soundFont);
    errorMessage = "Esta compilación no incluye FluidSynth. Instálalo y vuelve a compilar para habilitar SF2/SF3.";
    sampleEngineReady.store (false);
#endif
}

bool AudioEngine::loadSoundFont (const juce::File& file, juce::String& errorMessage)
{
#if AURALIS_HAS_FLUIDSYNTH
    if (! file.existsAsFile() || (! file.hasFileExtension (".sf2") && ! file.hasFileExtension (".sf3")))
    {
        errorMessage = "Selecciona un archivo .sf2 o .sf3 válido.";
        return false;
    }

    const juce::ScopedLock lock (synthConfigurationLock);
    stopAudioCallbackForSafeReconfiguration();
    configureSampleEngine (currentSampleRate.load(), &file, errorMessage);
    resumeAudioCallbackAfterReconfiguration();

    if (sampleEngineReady.load())
    {
        const juce::ScopedLock nameLock (soundFontNameLock);
        soundFontName = file.getFileName();
        errorMessage.clear();
        return true;
    }
    return false;
#else
    juce::ignoreUnused (file);
    errorMessage = "FluidSynth no está disponible en esta compilación.";
    return false;
#endif
}

juce::String AudioEngine::getSoundFontName() const
{
    const juce::ScopedLock lock (soundFontNameLock);
    return soundFontName;
}

juce::String AudioEngine::getAudioDeviceName() const
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getName();
    return "No audio device";
}

juce::String AudioEngine::getLastDeviceError() const
{
    return deviceManager.getCurrentAudioDevice() != nullptr ? juce::String() : lastDeviceError;
}
}

#pragma once

#include "MidiEventQueue.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <memory>

#if AURALIS_HAS_FLUIDSYNTH
 #include <fluidsynth.h>
#endif

namespace auralis
{
class AudioEngine final : private juce::AudioIODeviceCallback,
                          private juce::MidiInputCallback
{
public:
    AudioEngine();
    ~AudioEngine() override;

    AudioEngine (const AudioEngine&) = delete;
    AudioEngine& operator= (const AudioEngine&) = delete;

    juce::AudioDeviceManager& getDeviceManager() noexcept { return deviceManager; }
    juce::StringArray getMidiInputNames() const;
    juce::String getSelectedMidiInputName() const;
    juce::String getSelectedMidiInputIdentifier() const;
    bool isMidiInputDisabledByUser() const noexcept { return midiInputDisabledByUser; }
    bool selectMidiInput (const juce::String& identifier);

    bool loadSoundFont (const juce::File& file, juce::String& errorMessage);
    bool hasSampleEngine() const noexcept { return sampleEngineReady.load(); }
    juce::String getSoundFontName() const;

    void setMasterVolume (float value) noexcept;
    float getMasterVolume() const noexcept { return masterVolume.load(); }
    void setReverbAmount (float value) noexcept;
    void setChorusAmount (float value) noexcept;
    void setProgram (int program) noexcept;
    void noteOn (int note, int velocity, int channel = 1) noexcept;
    void noteOff (int note, int channel = 1) noexcept;
    void allNotesOff() noexcept;

    int getLatestNote() const noexcept { return latestNote.load(); }
    int getLatestVelocity() const noexcept { return latestVelocity.load(); }
    bool isMidiNoteActive (int note) const noexcept;
    int getMidiStateVersion() const noexcept { return midiStateVersion.load (std::memory_order_relaxed); }
    int getActiveVoiceCount() const noexcept { return activeVoiceCount.load(); }
    double getSampleRate() const noexcept { return currentSampleRate.load(); }
    int getBufferSize() const noexcept { return currentBufferSize.load(); }
    juce::String getAudioDeviceName() const;
    juce::String getLastDeviceError() const;

private:
    struct Voice
    {
        bool active = false;
        bool released = false;
        bool sustained = false;
        int note = 60;
        int channel = 1;
        float velocity = 0.0f;
        float envelope = 0.0f;
        double phase = 0.0;
        uint64_t age = 0;
    };

    void handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message) override;
    void audioDeviceIOCallbackWithContext (const float* const* inputChannelData, int numInputChannels,
                                           float* const* outputChannelData, int numOutputChannels,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    void enqueueMidi (MidiEventQueue<2048>& queue, uint8_t status, uint8_t data1, uint8_t data2) noexcept;
    void consumeQueuedMidi() noexcept;
    void applyMidiEvent (const MidiEvent& event) noexcept;
    void renderFallback (float* const* outputChannelData, int numOutputChannels, int numSamples) noexcept;
    void openDefaultMidiInput();
    void configureSampleEngine (double sampleRate, const juce::File* soundFont, juce::String& errorMessage);
    void stopAudioCallbackForSafeReconfiguration();
    void resumeAudioCallbackAfterReconfiguration();

    juce::AudioDeviceManager deviceManager;
    std::unique_ptr<juce::MidiInput> midiInput;
    juce::String selectedMidiIdentifier;
    juce::String selectedMidiName;
    bool midiInputDisabledByUser = false;
    mutable juce::CriticalSection soundFontNameLock;
    juce::CriticalSection synthConfigurationLock;
    juce::String soundFontName;

    MidiEventQueue<2048> hardwareMidiQueue;
    MidiEventQueue<2048> uiMidiQueue;
    std::array<Voice, 96> voices {};
    std::array<bool, 16> sustainDown {};
    std::array<std::atomic<bool>, 128> midiKeyState {};
    std::atomic<int> midiStateVersion { 0 };
    uint64_t voiceAge = 0;
    std::atomic<float> masterVolume { 0.82f };
    std::atomic<int> latestNote { -1 };
    std::atomic<int> latestVelocity { 0 };
    std::atomic<int> activeVoiceCount { 0 };
    std::atomic<double> currentSampleRate { 44100.0 };
    std::atomic<int> currentBufferSize { 512 };
    std::atomic<bool> sampleEngineReady { false };
    std::atomic<float> reverbAmount { 0.22f };
    std::atomic<float> chorusAmount { 0.10f };
    std::atomic<int> currentProgram { 0 };
    bool audioCallbackRegistered = false;
    juce::String lastDeviceError;

#if AURALIS_HAS_FLUIDSYNTH
    fluid_settings_t* fluidSettings = nullptr;
    fluid_synth_t* fluidSynth = nullptr;
    int loadedSoundFontId = -1;
    juce::HeapBlock<float> synthLeft;
    juce::HeapBlock<float> synthRight;
    int scratchCapacity = 0;
#endif
};
}

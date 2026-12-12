# Auralis Studio — architecture and implementation status

## Product boundary

Auralis Studio is the host application. The MK-908 is a MIDI controller: it sends note and controller events, while the PC and the selected instrument engine generate audio. The quality of sampled instruments is provided by their sample libraries, not by the user-interface layer.

## Implemented modules

### Application and UI

`src/App` owns the JUCE application lifecycle and native desktop window. `src/UI` contains the custom dark interface, status cards, navigation, settings, and the 61-key mouse-playable keyboard. On Windows, JUCE 8 Direct2D is selected for the main peer by default; the Settings selector can switch to the software renderer.

### AudioEngine

`src/Audio/AudioEngine` owns the JUCE `AudioDeviceManager`, MIDI input, and the audio callback. It uses two bounded SPSC MIDI queues: one for hardware input and one for the UI keyboard. The audio callback drains these queues and applies Note On/Off, sustain, all-notes-off, program changes, control changes, and pitch bend.

No disk reads, UI work, or dynamic allocation are intended in the audio callback. The fallback oscillator is a test signal only. When compiled with FluidSynth, a loaded SF2/SF3 is rendered by FluidSynth into preallocated scratch buffers.

SoundFont loading currently removes the Auralis audio callback while the synth is reconfigured, then reattaches it. This avoids mutating the synth while it is actively rendering, at the cost of a short interruption during load. A later production version should replace this pause-based transition with a background-created synth instance and a safe, deferred swap/reclamation mechanism.

### SoundFontLibrary

`src/Library` tracks SoundFont paths in `%APPDATA%\Auralis Studio\soundfonts.json`. It does not copy, download, or distribute samples. Missing files are ignored when the library index is loaded.

### PresetStore

`src/Presets` provides a small starter list of General MIDI programs. The UI maps a selection to a program-change command. Persistent user preset documents, layered states, and effect snapshots are planned but not part of this MVP.

## Real-time communication rules

- Hardware MIDI callback and UI keyboard use distinct SPSC queues.
- The audio callback reads the queues without a mutex.
- The UI updates meters and status labels on a timer; it does not access the synthesizer's internal voice state.
- SoundFont load is currently an explicit stop/reconfigure/resume operation rather than an in-callback disk operation.
- Audio-device changes are managed by JUCE's `AudioDeviceManager`.

## Next milestones

1. **Hardening:** compile in Visual Studio on Windows 10/11, test MIDI reconnection, audio device switches, buffer sizes, panic behaviour, and long sessions.
2. **Instrument libraries:** integrate sfizz behind a dedicated SFZ engine interface; add library scanning and missing-sample diagnostics.
3. **VST3:** implement isolated plugin scanning, plug-in state persistence, processor lifecycle, MIDI routing, and safe audio-thread replacement. A crash-prone plugin scan should not block normal startup.
4. **Musical performance:** add a robust multi-engine voice router for single/layer/split/multi, sustain routing, per-zone transpose/range, channel assignment, and voice budgeting.
5. **Sound editing:** parameter model, per-instrument mixer strips, filters/envelopes, effect bus, metering, and preset serialization.
6. **Recording:** MIDI and stereo WAV recording with background file writing and recovery after interruption.
7. **Diagnostics:** measured CPU, process memory, audio callback load, latency estimates, and soak tests on 8 GB / 16 GB Windows machines.
8. **Release:** automated Windows builds, runtime dependency bundling, signing, installer, user manual, and licence audit.

## Performance claims

The prompt's goals (startup under 2.5 s, idle CPU under 1%, and base working set under 150 MB) are targets, not verified measurements. They must be measured with Release builds on defined Windows hardware. A SoundFont or VST3 may use substantially more memory than the application itself.

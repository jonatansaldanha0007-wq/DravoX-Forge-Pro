# DRAVOX FORGE PRO 2027

Monophonic vocal pitch-correction VST3/Standalone built with JUCE 8.0.6 and a portable C++17 DSP engine.

## Current implementation

- YIN pitch detection, musical scale/key targeting, natural/hard correction, PSOLA, wet/dry, output gain and 50 factory programs.
- Functional APVTS controls for retune, correction amount, fine tune, transpose, flex, humanize, vibrato, tracking, vocal presence/body tone, mix, output, key, scale, enabled notes, Auto-Key, tuning mode and Live/Studio processing.
- Live switches immediately to the lower-latency DSP mode. Studio mode switches after the input is quiet and the host is stopped (or does not provide transport position).
- The pitch display reads a lock-free DSP history; input/output meters read measured audio peaks.
- Audio buffers and DSP work areas are prepared outside `processBlock`; the editor updates on JUCE's message thread.

The Presence and Body controls are broad tonal filters. They are not an independent spectral-envelope/formant shifter. The current engine is monophonic and has not been validated against commercial Auto-Tune/Waves products or real professional vocal sessions.

## Build

Requirements: CMake 3.22+, C++17 toolchain, and JUCE 8.0.6 (fetched by CMake if no local JUCE is provided). On Linux, install JUCE's platform development dependencies, including X11, ALSA, OpenGL, GTK and WebKitGTK.

```sh
cmake -S . -B build -DDRAVOX_BUILD_PLUGIN=ON -DDRAVOX_BUILD_DSP_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Windows x64 can also be built with `BUILD_WINDOWS.ps1`. The release workflow builds Windows x64 and Linux x64 packages from the same tagged commit. Windows/FL Studio compatibility is only claimed after testing the Windows release in that host; this repository's Linux build does not itself establish that compatibility.

Portable DSP tests without JUCE:

```sh
cmake -S . -B build-dsp -DDRAVOX_BUILD_PLUGIN=OFF -DDRAVOX_BUILD_DSP_TESTS=ON
cmake --build build-dsp --parallel
ctest --test-dir build-dsp --output-on-failure
```

## Packages and install

See [INSTALL.md](INSTALL.md) and [SETUP_WINDOWS.md](SETUP_WINDOWS.md). VST3 bundles are installed as complete `.vst3` directories, not by copying only the shared library.

## Tests and known limits

`tests/MixAura` contains DSP regression, long-session, fuzz, stress, and preset validation tests. Synthetic DSP tests do not replace listening tests, DAW plugin validation, or measurements on target hardware. Independent formant shifting, real-vocal evaluation, and FL Studio validation remain outstanding.

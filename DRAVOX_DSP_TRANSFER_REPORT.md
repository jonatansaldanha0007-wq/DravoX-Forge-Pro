# DRAVOX FORGE PRO 2027 — DSP integration and audit

## Signal processing

The plugin uses the portable C++17 engine in `Source/DSP/MixAura/`: YIN/CMND monophonic F0 detection, note targeting, Natural/Hard Tune response, smoothing, TD-PSOLA, aligned dry/wet, bypass and output telemetry. All audio work areas are allocated during preparation. The processor maps host parameters into `EngineParams` in `processBlock`.

Live and Studio select distinct low-latency/high-quality profiles. At 48 kHz, internal fixed latency is approximately 25.0 ms and 34.9 ms, respectively. Live switches immediately; Studio waits for quiet input while stopped, or when transport position is unavailable. Latency notification is handed to the message thread via a timer and atomic pending state.

## Controls, display and presets

- APVTS controls cover enable/bypass, Auto-Key, confirmation, correction mode, Live/Studio, key, 13 scale choices, 12 enabled-note flags, correction amount, retune, fine tune, transpose, flex, humanize, vibrato, tracking, presence/body tone, mix and output.
- Metal-style rotary controls, host-attached selectors/toggles, factory-program selector, Auto-Key confirmation, actual pitch-history traces, and measured input/post-gain output peak meters are implemented in the editor.
- The display reads atomic history written by DSP analysis; it does not synthesize an illustrative pitch curve.
- All 50 JSON factory programs remain in their original order. Static JSON validation confirms names, modes, families and value ranges. The processor maps the available fields to parameters; no DAW-host program/automation session test has been performed.
- The 50 JSON programs are a DRAVOX bank. A separate 48-entry `Presets.h` file is kept only as an upstream regression fixture and is not used as DRAVOX factory programs.

## Honest limitations

- `formant` and `throat` parameter IDs are preserved, but they now control broad presence/body tone filters. This is not independent spectral-envelope or vocal-tract formant shifting.
- The engine is monophonic and TD-PSOLA artifacts have not been evaluated on real vocals.
- The measured internal Live latency (~25 ms at 48 kHz) is not low enough to claim ultra-low-latency live monitoring for all performers; it is not a host round-trip measurement.
- No FL Studio test, real vocal take, Windows local build, multi-instance DAW test, or extended DAW soak test is claimed.
- No claim of parity with Antares/Waves is made.

## Automated verification

- CTest: 14/14 passed on Linux x86-64 with GNU C++ 13.3, Release.
- 172,000 total blocks across the fuzz and 20k/32k stress programs.
- 20,000 parameter combinations.
- DRAVOX JSON validator: 50/50.
- Full engine regression includes pitch accuracy, note targeting, vibrato, Auto-Key, note transitions, 60-second signal stability, regression fixtures and an internal CPU/latency timing report.
- Full robotic regression covers 48 upstream test fixtures over 4 sample rates and both quality profiles.
- Local JUCE 8.0.6 Linux x86-64 VST3 and Standalone artifacts were generated and inspected.

The GitHub release workflow performs Windows x64 and Linux x64 builds, CTest and ZIP verification before publication. This workflow must succeed before the Windows-containing package is described as built.

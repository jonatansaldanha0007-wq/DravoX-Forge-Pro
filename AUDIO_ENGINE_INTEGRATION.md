# Audio engine status and integration notes

The DRAVOX processor currently runs the project-local YIN/TD-PSOLA correction engine. The old proposal to leave pitch correction disabled applied before the DSP transfer and is superseded by this implementation.

## Current choices

- The engine is C++17 and independent of JUCE, so its DSP regression suite runs offline.
- YIN supplies monophonic F0 analysis; the note/scale engine selects targets; TD-PSOLA performs pitch shifting with a latency-aligned dry path.
- Live and Studio use distinct DSP profiles and report different internal latency. The 48 kHz measurements are ~25.0 ms and ~34.9 ms.
- Commercial SDKs such as zplane INTONE are not included. No third-party proprietary SDK or license was copied from the supplied source package.
- Presence and Body are broad tonal shaping controls, not independent formant shifting. Do not market them as such.

## Real-time constraints

- Analysis/shifter buffers are prepared before audio processing.
- No heap allocation is intended in `TuneEngine::process`.
- DSP telemetry uses atomics for the editor; the editor never runs from the audio callback.
- Latency host notification uses an atomic pending value consumed on the message thread.
- Test the plugin on real host buffers and sample rates before changing these guarantees.

## Commercial readiness still requires

Real-vocal listening and artifact evaluation; FL Studio validation; Windows x64 host loading; CPU/dropout and round-trip latency measurements; multiple-instance/long-session testing; independent formant processing if advertised; and review of JUCE, supplied source, image and preset licensing before sale.

See `DRAVOX_DSP_TRANSFER_REPORT.md` and `BUILD_TEST_REPORT.md` for the exact test evidence and limits.

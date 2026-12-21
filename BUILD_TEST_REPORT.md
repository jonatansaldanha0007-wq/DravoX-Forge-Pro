# DRAVOX FORGE PRO 2027 — test report

## Automated run

Latest local run: **14/14 CTest tests passed** on Linux x86-64, GNU C++ 13.3, Release.

Registered checks:

1. Scale masks and rotations.
2. 24-key Auto-Key plus silence.
3. PSOLA boundary/continuity.
4. Invalid parameter and sample-rate sanitization.
5. Live/Studio latency profiles at 44.1, 48, 88.2 and 96 kHz.
6. Live/Studio smoke processing.
7. 120,000-block DSP fuzz run.
8. 20,000-block stress run.
9. 32,000-block stress run.
10. Full synthetic engine regression (pitch, scales, vibrato, note transitions, Auto-Key, 60-second signal, regression fixtures, CPU/latency reporting and a 20,000-case parameter sweep).
11. Robotic-mode regression fixtures across sample rates and both quality profiles.
12. Focused transpose, lock-free pitch history, dry-mix telemetry and tone-control audio-effect checks.
13. Standalone 20,000 parameter combinations.
14. DRAVOX factory JSON validation: 50 presets, unique names, valid ranges and expected Natural/Hard groupings.

The 172,000 total fuzz/stress DSP blocks are the sum of the 120,000 fuzz run and the 20,000/32,000 block stress runs. The 20,000 parameter combinations are counted separately. The Robotic regression uses 48 upstream MixAura fixtures; it is not a substitute for testing all 50 DRAVOX programs sonically. The DRAVOX JSON is validated separately, and individual program loading/host automation was not exercised in a DAW.

## Build evidence

Local JUCE 8.0.6/GNU 13.3 Linux x86-64 Release build produced VST3 and Standalone artifacts. Architecture and local shared-library dependencies were checked. GitHub Actions is configured to build Windows x64 and Linux x64 and run CTest before it creates the tagged release.

## Not executed

- Windows host loading or FL Studio scanning/processing.
- Real vocal listening tests, comparative commercial-product A/B, or recorded artifact evaluation.
- DAW CPU/dropout, multiple plugin instances, automation playback, or extended DAW session soak.
- Windows ZIP assembly/publication until the GitHub workflow succeeds.

Synthetic regression tests and compilation are not evidence of commercial sound quality or host compatibility.

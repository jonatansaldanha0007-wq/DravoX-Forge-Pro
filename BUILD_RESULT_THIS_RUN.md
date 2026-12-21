# DRAVOX FORGE PRO 2027 — local build and test record

## Latest local build

- JUCE 8.0.6, GNU C++ 13.3, Linux x86-64, Release.
- VST3 and Standalone targets built successfully after the audit changes.
- The VST3 bundle contains an x86-64 Linux shared module; `ldd` found no unresolved dependencies in the build container.
- This does not establish Windows or FL Studio compatibility.

## Latest automated DSP run

- CTest: 14/14 passed.
- Included YIN/key/scale/PSOLA checks, sanitization, latency profiles, Live/Studio smoke, fuzz, 20,000- and 32,000-block stress, full engine regression, robotic regression, pitch-history/transpose/tone-control checks, 20,000 parameter combinations, and DRAVOX JSON validation.
- `EngineFuzz100k`: 120,000 DSP blocks.
- Separate stress runs: 20,000 + 32,000 DSP blocks.
- Parameter-combination test: 20,000 cases.
- DRAVOX preset validator: 50/50 entries valid (30 Natural, 20 Hard).

The measured engine latency is about 25.0 ms Live and 34.9 ms Studio at 48 kHz. This is fixed internal latency, not a measured DAW round trip. No real vocal, FL Studio, Windows host, multi-instance or long DAW session validation was performed.

The release workflow is configured to build and test both Windows x64 and Linux x64 from one tag. It publishes only after both platform jobs succeed.
